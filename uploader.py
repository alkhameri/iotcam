"""USB bench receiver and durable Cloudinary/PostPeer publishing queue.

Service credentials are read from ignored .env. Nothing publishes unless the
operator runs `bridge --publish` or `process --publish`.
"""
from __future__ import annotations

import argparse
import base64
from contextlib import contextmanager
import hashlib
import io
import json
import os
from pathlib import Path
import re
import sqlite3
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
import uuid
import webbrowser

ROOT = Path(__file__).resolve().parent
MAX_IMAGE = 4 * 1024 * 1024
FILTERS = ("Original", "Rio", "Paris", "New York", "Pixel", "Golden", "Coast", "Rose", "Film", "Dusk", "Edges")


@contextmanager
def worker_lock():
    """OS releases this lock on crashes; a stale lock file does not block restart."""
    path = ROOT / "private/worker.lock"
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("a+b") as handle:
        if not handle.tell():
            handle.write(b"0")
            handle.flush()
        handle.seek(0)
        try:
            if os.name == "nt":
                import msvcrt
                msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(handle.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            raise SetupError("Another queue worker is running") from None
        yield


class SetupError(Exception):
    pass


class ServiceError(Exception):
    """Deliberately excludes remote bodies/headers which may contain secrets."""
    def __init__(self, service, status=0):
        self.status = status
        super().__init__(f"{service}: HTTP {status}" if status else f"{service}: connection/response error")


def config(path=ROOT / ".env"):
    values = {}
    if path.exists():
        for line in path.read_text(encoding="utf-8-sig").splitlines():
            if "=" in line and not line.lstrip().startswith("#"):
                key, value = line.split("=", 1)
                values[key.strip()] = value.strip().strip("\"'")
    for key in ("POSTPEER_API_KEY", "POSTPEER_ACCOUNT_ID", "CLOUDINARY_CLOUD_NAME",
                "CLOUDINARY_API_KEY", "CLOUDINARY_API_SECRET"):
        if key in os.environ:
            values[key] = os.environ[key]
    return values


def required(cfg, name):
    value = cfg.get(name, "")
    if not value or value == "replace_locally":
        raise SetupError(f"Set {name} in the ignored .env file")
    return value


def save_account(account_id):
    path = ROOT / ".env"
    lines = path.read_text(encoding="utf-8-sig").splitlines() if path.exists() else []
    lines = [line for line in lines if not line.startswith("POSTPEER_ACCOUNT_ID=")]
    lines.append("POSTPEER_ACCOUNT_ID=" + account_id)
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        # Never forward service credentials to a redirected origin.
        return None


def request(service, url, headers=None, data=None):
    req = urllib.request.Request(url, headers=headers or {}, data=data)
    try:
        with urllib.request.build_opener(NoRedirect).open(req, timeout=60) as response:
            result = json.load(response)
            if not isinstance(result, dict):
                raise ValueError("Expected JSON object")
            return result
    except urllib.error.HTTPError as exc:
        raise ServiceError(service, exc.code) from None
    except (urllib.error.URLError, TimeoutError, OSError, ValueError):
        raise ServiceError(service) from None


class Services:
    def __init__(self, cfg):
        self.cfg = cfg

    def postpeer(self, path, body=None):
        headers = {"x-access-key": required(self.cfg, "POSTPEER_API_KEY")}
        data = None
        if body is not None:
            headers["Content-Type"] = "application/json"
            data = json.dumps(body).encode()
        return request("PostPeer", "https://api.postpeer.dev/v1/" + path, headers, data)

    def accounts(self):
        body = self.postpeer("connect/integrations")
        return [a for a in body.get("integrations", []) if a.get("platform") == "instagram"]

    def cloud_base(self):
        cloud = required(self.cfg, "CLOUDINARY_CLOUD_NAME")
        if not re.fullmatch(r"[A-Za-z0-9_-]+", cloud):
            raise SetupError("Invalid CLOUDINARY_CLOUD_NAME")
        return "https://api.cloudinary.com/v1_1/" + cloud

    def check_cloud(self):
        pair = required(self.cfg, "CLOUDINARY_API_KEY") + ":" + required(self.cfg, "CLOUDINARY_API_SECRET")
        auth = base64.b64encode(pair.encode()).decode()
        return request("Cloudinary", self.cloud_base() + "/ping", {"Authorization": "Basic " + auth})

    def upload(self, capture_id, jpeg):
        # Same public_id on retries. Never overwrite a published image.
        fields = {"public_id": "iotcam/" + capture_id, "overwrite": "false", "timestamp": str(int(time.time()))}
        signed = "&".join(f"{k}={fields[k]}" for k in sorted(fields))
        fields["signature"] = hashlib.sha1((signed + required(self.cfg, "CLOUDINARY_API_SECRET")).encode()).hexdigest()
        fields["api_key"] = required(self.cfg, "CLOUDINARY_API_KEY")
        boundary = uuid.uuid4().hex
        parts = []
        for key, value in fields.items():
            parts.append(f'--{boundary}\r\nContent-Disposition: form-data; name="{key}"\r\n\r\n{value}\r\n'.encode())
        parts.extend([f'--{boundary}\r\nContent-Disposition: form-data; name="file"; filename="photo.jpg"\r\nContent-Type: image/jpeg\r\n\r\n'.encode(), jpeg,
                      f"\r\n--{boundary}--\r\n".encode()])
        result = request("Cloudinary", self.cloud_base() + "/image/upload",
                         {"Content-Type": "multipart/form-data; boundary=" + boundary}, b"".join(parts))
        url = result.get("secure_url", "")
        if not url.startswith("https://"):
            raise ServiceError("Cloudinary")
        return url


def validate_jpeg(data):
    from PIL import Image
    if not 4 <= len(data) <= MAX_IMAGE:
        raise ValueError("JPEG size outside bounds")
    with Image.open(io.BytesIO(data)) as image:
        if image.format != "JPEG" or not 1 <= image.width * image.height <= 6_000_000:
            raise ValueError("Unsupported image")
        size = image.size
        image.verify()
    # JPEG verify() alone doesn't decode the entropy stream.
    with Image.open(io.BytesIO(data)) as image:
        image.load()
    return size


def validate_capture(meta, original, posting):
    if not re.fullmatch(r"[a-f0-9]{32}", meta.get("id", "")):
        raise ValueError("Invalid capture ID")
    if meta.get("filter") not in FILTERS or meta.get("confirmed") is not True:
        raise ValueError("Capture was not confirmed")
    for name, data in (("original", original), ("posting", posting)):
        if meta.get(name + "_size") != len(data) or meta.get(name + "_sha256") != hashlib.sha256(data).hexdigest():
            raise ValueError("Incomplete or corrupted transfer")
    if validate_jpeg(original) not in ((2592, 1944), (2592, 1936)):
        raise ValueError("Original must be the 5 MP capture")
    if validate_jpeg(posting) != (1080, 810):
        raise ValueError("Posting copy must match the reviewed 1080 x 810 profile")


def publication_result(body):
    post = body.get("post", body)
    status = post.get("status", "pending")
    targets = [p for p in post.get("platforms", []) if p.get("platform") == "instagram"]
    target = targets[0] if len(targets) == 1 else {}
    if status == "published" and (target.get("status") == "published" or target.get("success") is True):
        return "posted"
    if status in ("failed", "partial") or target.get("status") == "failed" or target.get("success") is False:
        return "failed"
    return "pending"


class Queue:
    def __init__(self, path=ROOT / "private/queue.sqlite3"):
        path.parent.mkdir(parents=True, exist_ok=True)
        self.db = sqlite3.connect(path, check_same_thread=False)
        self.lock = threading.RLock()
        self.db.row_factory = sqlite3.Row
        self.db.execute("PRAGMA synchronous=FULL")
        self.db.execute("""CREATE TABLE IF NOT EXISTS captures (
            id TEXT PRIMARY KEY, meta TEXT NOT NULL, original BLOB NOT NULL, posting BLOB NOT NULL,
            caption TEXT NOT NULL, state TEXT NOT NULL DEFAULT 'queued', account TEXT,
            cloud_url TEXT, payload TEXT, post_id TEXT, error TEXT, next_try REAL DEFAULT 0,
            attempts INTEGER DEFAULT 0)""")
        self.db.commit()

    def accept(self, meta, original, posting, caption=""):
        validate_capture(meta, original, posting)
        with self.lock, self.db:
            old = self.db.execute("SELECT meta FROM captures WHERE id=?", (meta["id"],)).fetchone()
            if old:
                if json.loads(old["meta"]) != meta:
                    raise ValueError("Capture ID reused for different content")
            else:
                self.db.execute("INSERT INTO captures(id,meta,original,posting,caption) VALUES(?,?,?,?,?)",
                                (meta["id"], json.dumps(meta, sort_keys=True), original, posting, caption))
        # SQLite FULL commit completes before RECEIVED is sent.
        return meta["id"]

    def row(self, capture_id):
        with self.lock:
            return self.db.execute("SELECT * FROM captures WHERE id=?", (capture_id,)).fetchone()

    def update(self, capture_id, **values):
        allowed = {"state", "account", "cloud_url", "payload", "post_id", "error", "next_try", "attempts"}
        if not set(values) <= allowed:
            raise ValueError("Unknown queue field")
        with self.lock, self.db:
            self.db.execute("UPDATE captures SET " + ",".join(k + "=?" for k in values) + " WHERE id=?",
                            [*values.values(), capture_id])

    def summary(self):
        with self.lock:
            return [dict(r) for r in self.db.execute("SELECT id,state,post_id,error FROM captures ORDER BY rowid")]

    def process_one(self, services):
        with self.lock:
            row = self.db.execute("SELECT * FROM captures WHERE state IN ('queued','pending') AND next_try<=? ORDER BY rowid LIMIT 1", (time.time(),)).fetchone()
        if not row:
            return None
        capture_id = row["id"]
        try:
            account = required(services.cfg, "POSTPEER_ACCOUNT_ID")
            if row["account"] and row["account"] != account:
                raise SetupError("Queued account differs from .env; restore the original account before retrying")
            if not row["account"]:
                if account not in [str(a.get("id")) for a in services.accounts()]:
                    raise SetupError("Selected Instagram integration is no longer connected")
                self.update(capture_id, account=account)
            if row["post_id"]:
                result = services.postpeer("posts/" + urllib.parse.quote(row["post_id"], safe=""))
            else:
                url = row["cloud_url"]
                if not url:
                    url = services.upload(capture_id, row["posting"])
                    self.update(capture_id, cloud_url=url)
                payload = json.loads(row["payload"]) if row["payload"] else {
                    "content": row["caption"], "platforms": [{"platform": "instagram", "accountId": account}],
                    "mediaItems": [{"type": "image", "url": url}], "publishNow": True,
                    "idempotencyKey": "iotcam-" + capture_id}
                # Persist the exact request before first submission, including its idempotency key.
                self.update(capture_id, payload=json.dumps(payload), state="pending")
                result = services.postpeer("posts", payload)
            post_id = result.get("post", result).get("postId") or row["post_id"]
            state = publication_result(result)
            if not post_id:
                raise ServiceError("PostPeer")
            self.update(capture_id, post_id=post_id, state=state, error="Provider reports failed; inspect PostPeer" if state == "failed" else None,
                        next_try=time.time() + 10, attempts=0)
        except SetupError as exc:
            self.update(capture_id, state="paused", error=str(exc))
        except ServiceError as exc:
            state = "paused" if exc.status in (400, 401, 402, 403, 404, 413, 422) else row["state"]
            attempts = row["attempts"] + 1
            self.update(capture_id, state=state, error=str(exc), attempts=attempts, next_try=time.time() + min(300, 2 ** min(attempts, 8)))
        return capture_id


def read_exact(port, size):
    if not 4 <= size <= MAX_IMAGE:
        raise ValueError("Invalid serial image length")
    data = bytearray()
    deadline = time.monotonic() + 90
    while len(data) < size and time.monotonic() < deadline:
        chunk = port.read(min(65536, size - len(data)))
        if chunk:
            data.extend(chunk)
    if len(data) != size:
        raise ValueError("Serial frame timed out; retry the same confirmed capture")
    return bytes(data)


def bridge(queue, services, port_name, publish, caption):
    import serial
    stop = threading.Event()
    def worker():
        while not stop.is_set():
            try:
                queue.process_one(services)
            except Exception:
                print("Queue worker stopped; inspect local disk/configuration. No credentials logged.")
                stop.set()
                return
            stop.wait(1)
    worker_thread = threading.Thread(target=worker, daemon=True)
    if publish:
        worker_thread.start()
    # Avoid the usual DTR/RTS reset when opening the CH343 serial bridge.
    port = serial.Serial(port=None, baudrate=921600, timeout=1, write_timeout=5)
    port.dtr = False
    port.rts = False
    port.port = port_name
    last_capture = None
    sent_state = None
    try:
        port.open()
        print("USB receiver ready; " + ("confirmed captures will publish" if publish else "local queue only"))
        while not stop.is_set():
            line = port.read_until(b"\n", 2048)
            if line.startswith((b"READY ", b"REVIEW ", b"ERROR ", b"DIAG ")):
                # Firmware status only: no JPEG bytes, credentials or service responses.
                print("Device:", line[:160].decode("ascii", errors="replace").strip())
            if line.startswith(b"IOTCAM1 ") and line.endswith(b"\n"):
                try:
                    meta = json.loads(line[8:])
                    original = read_exact(port, meta["original_size"])
                    posting = read_exact(port, meta["posting_size"])
                    last_capture = queue.accept(meta, original, posting, caption)
                    port.write(f"RECEIVED {last_capture}\n".encode())
                    sent_state = None
                    print("Saved confirmed capture", last_capture)
                except (ValueError, KeyError, TypeError, OSError):
                    # Header/binary fragments cannot enqueue a corrupt file.
                    print("Transfer rejected. Press shutter to retry the confirmed capture.")
            if last_capture:
                state = queue.row(last_capture)["state"]
                if state != sent_state and state in ("posted", "failed", "paused"):
                    port.write(f"{state.upper()} {last_capture}\n".encode())
                    sent_state = state
    finally:
        port.close()
        stop.set()
        if publish:
            worker_thread.join(timeout=65)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    check = sub.add_parser("check", help="Read-only authentication and account checks")
    check.add_argument("--save-account", action="store_true", help="Save only if exactly one Instagram integration exists")
    sub.add_parser("connect", help="Open PostPeer's Instagram authorization in the browser")
    sub.add_parser("status")
    resume = sub.add_parser("resume", help="Retry a paused job with the SAME identity; failed provider jobs need manual reconciliation")
    resume.add_argument("id")
    process = sub.add_parser("process")
    process.add_argument("--publish", action="store_true")
    serial_cmd = sub.add_parser("bridge")
    serial_cmd.add_argument("--port", default="COM11")
    serial_cmd.add_argument("--publish", action="store_true")
    serial_cmd.add_argument("--caption", default="")
    args = parser.parse_args()
    cfg = config()
    services = Services(cfg)
    if args.command == "check":
        if services.postpeer("health/auth").get("ok") is not True:
            raise SetupError("PostPeer authentication failed")
        print("PostPeer authentication OK")
        if services.check_cloud().get("status") != "ok":
            raise SetupError("Cloudinary authentication failed")
        print("Cloudinary authentication OK")
        accounts = services.accounts()
        print("Connected Instagram accounts:", len(accounts))
        for account in accounts:
            print(json.dumps({k: account[k] for k in ("id", "username", "displayName", "status") if k in account}))
        if args.save_account:
            if len(accounts) != 1:
                raise SetupError("Connect exactly one intended Instagram account, or select POSTPEER_ACCOUNT_ID locally")
            save_account(str(accounts[0]["id"]))
            print("Saved POSTPEER_ACCOUNT_ID locally")
        return
    if args.command == "connect":
        url = services.postpeer("connect/instagram").get("url", "")
        target = urllib.parse.urlsplit(url)
        if target.scheme != "https" or not any(target.hostname == d or (target.hostname or "").endswith("." + d) for d in ("instagram.com", "facebook.com", "postpeer.dev")):
            raise SetupError("Unexpected authorization destination")
        webbrowser.open(url)
        print("Opened Instagram authorization; finish login in your browser, then run check --save-account")
        return
    queue = Queue()
    if args.command == "status":
        print(json.dumps(queue.summary(), indent=2))
    elif args.command == "resume":
        row = queue.row(args.id)
        if not row or row["state"] != "paused":
            raise SetupError("Only paused jobs can resume; inspect failed jobs in PostPeer")
        queue.update(args.id, state="pending" if row["post_id"] else "queued", next_try=0, error=None)
    elif args.command == "process":
        if not args.publish:
            raise SetupError("Use --publish to process the confirmed queue")
        with worker_lock():
            queue.process_one(services)
        print(json.dumps(queue.summary(), indent=2))
    elif args.command == "bridge":
        with worker_lock():
            bridge(queue, services, args.port, args.publish, args.caption)


if __name__ == "__main__":
    try:
        main()
    except (SetupError, ServiceError, AssertionError) as exc:
        raise SystemExit(str(exc)) from None
    except KeyboardInterrupt:
        pass
