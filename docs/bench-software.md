# Bench software

The first transport uses the ESP32's existing USB/CH343 connection to this computer. It is a bench step toward the planned wireless camera. Service keys stay in ignored `.env`, never in firmware. Nothing has been flashed or published yet.

## PC setup

From the repository root in PowerShell:

```powershell
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe uploader.py check
```

Use Python 3.11 or newer (tested on 3.14). To create a new environment, run `python -m venv .venv` first. The supplied keys are already saved; do not overwrite `.env`. A new checkout can copy `.env.example` and fill it locally.

`check` only authenticates and lists Instagram integration IDs/usernames. `connect` opens PostPeer's default Instagram authorization in a browser. After authorization, `check --save-account` saves the ID only if exactly one Instagram integration is present. Multiple accounts require selecting the intended ID in `.env`. The November 24 check found one account and saved its ID locally; actual publishing remains untested.

## Receiver and publisher

These commands will need the matching firmware before the board can send photos:

```powershell
# Receive confirmed photos to local storage; no public image upload or posting.
.\.venv\Scripts\python.exe uploader.py bridge --port COM11

# Receive and automatically publish each photo confirmed with the second shutter press.
.\.venv\Scripts\python.exe uploader.py bridge --port COM11 --publish

# Inspect saved jobs or advance one queued/pending job without the camera attached.
.\.venv\Scripts\python.exe uploader.py status
.\.venv\Scripts\python.exe uploader.py process --publish
```

Only run one receiver/worker at a time. The OS lock releases on exit/crash. Stop the local-only receiver before starting the publisher. `--publish` also processes previously confirmed queued photos. `--caption "..."` on the bridge sets a caption for newly received photos; default is empty. Starting the bridge does not capture or press the shutter.

The local SQLite database `private/queue.sqlite3` contains the original, exact reviewed posting JPEG, immutable capture ID, selected filter, caption and publication state. It commits with `synchronous=FULL` before acknowledging receipt to the camera. It is ignored by Git and contains private photos; back it up locally. Do not delete it to retry a post.

Only the posting copy goes to Cloudinary. The Cloudinary asset ID is stable and overwrite is disabled. The complete PostPeer request, including its account ID and idempotency key, is committed before submission. An uncertain request is replayed with the same payload/key; once `postId` exists, recovery polls that post instead. PostPeer documents project-scoped keys as non-expiring. HTTP 202 alone never means posted. [Create/idempotency documentation](https://www.postpeer.dev/docs/posts/create-post), [result polling](https://www.postpeer.dev/docs/posts/get-post).

Transient service failures retry with bounded backoff. Authentication, missing account, validation or quota errors pause the job. After fixing configuration, `python uploader.py resume CAPTURE_ID` resumes a paused job with its original identity. Provider-reported failed jobs remain failed: inspect PostPeer before requesting a provider retry. The implementation does not automatically create a replacement post or purchase credits. Changing `.env` to another account does not redirect existing jobs.

Posting copies remain hosted after success; Cloudinary cleanup/quota monitoring is still manual. The PC must remain awake and online to publish, and USB must stay connected to receive new photos. Camera PSRAM is volatile: until the PC reports receipt, an interrupted capture is not durable. On-device flash/SD, Wi-Fi provisioning and power management remain unfinished.

## Serial protocol

921600 baud, 8N1, UART0 through the CH343 bridge. Each confirmed transfer begins with `IOTCAM1 ` and a single JSON line (maximum 2048 bytes). Fields: 32-hex `id`, `confirmed: true`, `filter`, `original_size`, `posting_size`, `original_sha256`, `posting_sha256`. Exactly the original bytes then posting bytes follow, then a newline. Limits: 4 MiB per image, original 2592 x 1944 (or the Mega revision's 2592 x 1936), posting 1080 x 810 JPEG.

The receiver verifies lengths, SHA-256 and JPEG decoding before committing. `RECEIVED ID` means stored on PC, not posted. `POSTED ID`, `FAILED ID`, or `PAUSED ID` reports subsequent publishing state. Retrying the same immutable transfer is safe; different content using an existing ID is rejected. No service credentials travel over this serial protocol. A future network receiver needs separate device authentication and transport security.

## Validation

```powershell
.\.venv\Scripts\python.exe -m unittest discover -s tests -v
```

Tests use generated images and fake services: unconfirmed/corrupt transfers, durable restart, duplicate receipt, changed-content rejection, publishing only the posting copy, timeout replay, pending versus posted, provider failure, quota/auth pauses and account changes. Read-only PostPeer and Cloudinary authentication also passed. These checks do not establish physical camera behavior or successful Instagram publication.
