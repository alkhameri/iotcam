import hashlib
import io
import json
from pathlib import Path
import tempfile
import unittest

from PIL import Image
import uploader


def jpeg(size, color):
    output = io.BytesIO()
    Image.new("RGB", size, color).save(output, format="JPEG")
    return output.getvalue()


class FakeServices:
    cfg = {"POSTPEER_ACCOUNT_ID": "integration-1"}

    def __init__(self):
        self.calls = []
        self.uploads = []
        self.result = {"status": "publishing", "postId": "post-1", "platforms": [{"platform": "instagram", "success": True}]}
        self.error = None

    def accounts(self):
        return [{"id": "integration-1"}]

    def upload(self, capture_id, data):
        self.uploads.append(data)
        return "https://example.com/post.jpg"

    def postpeer(self, path, body=None):
        self.calls.append((path, body))
        if self.error:
            raise self.error
        return self.result


class QueueTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original = jpeg((2592, 1944), "blue")
        cls.posting = jpeg((1080, 810), "red")
        cls.meta = {"id": "a" * 32, "confirmed": True, "filter": "Rio"}
        for name in ("original", "posting"):
            data = getattr(cls, name)
            cls.meta[name + "_size"] = len(data)
            cls.meta[name + "_sha256"] = hashlib.sha256(data).hexdigest()

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.path = Path(self.temp.name) / "queue.sqlite3"
        self.queue = uploader.Queue(self.path)
        self.services = FakeServices()

    def tearDown(self):
        self.queue.db.close()
        self.temp.cleanup()

    def accept(self):
        return self.queue.accept(self.meta, self.original, self.posting, "Chosen caption")

    def test_unconfirmed_and_corrupt_captures_never_enter_queue(self):
        with self.assertRaises(ValueError):
            self.queue.accept(dict(self.meta, confirmed=False), self.original, self.posting)
        with self.assertRaises(ValueError):
            self.queue.accept(self.meta, self.original, self.posting[:-10])
        self.assertEqual([], self.queue.summary())

    def test_retransmission_durable_and_same_id_cannot_change_filter(self):
        capture_id = self.accept()
        self.queue.db.close()
        self.queue = uploader.Queue(self.path)
        self.assertEqual(self.original, self.queue.row(capture_id)["original"])
        self.accept()
        self.assertEqual(1, len(self.queue.summary()))
        with self.assertRaises(ValueError):
            self.queue.accept(dict(self.meta, filter="Paris"), self.original, self.posting)

    def test_only_posting_copy_uploaded_and_202_is_not_posted(self):
        capture_id = self.accept()
        self.queue.process_one(self.services)
        self.assertEqual([self.posting], self.services.uploads)
        self.assertEqual("pending", self.queue.row(capture_id)["state"])
        self.assertEqual("integration-1", self.services.calls[0][1]["platforms"][0]["accountId"])
        self.assertEqual("Chosen caption", self.services.calls[0][1]["content"])

    def test_timeout_replays_exact_request_after_restart(self):
        capture_id = self.accept()
        self.services.error = uploader.ServiceError("PostPeer")
        self.queue.process_one(self.services)
        first = self.services.calls[-1]
        self.queue.db.close()
        self.queue = uploader.Queue(self.path)
        self.queue.update(capture_id, next_try=0)
        self.services.error = None
        self.queue.process_one(self.services)
        self.assertEqual(first, self.services.calls[-1])
        self.assertEqual(1, len(self.services.uploads))

    def test_known_post_is_polled_and_final_success_is_terminal(self):
        capture_id = self.accept()
        self.queue.process_one(self.services)
        self.queue.update(capture_id, next_try=0)
        self.services.result = {"success": True, "post": {"postId": "post-1", "status": "published", "platforms": [{"platform": "instagram", "status": "published"}]}}
        self.queue.process_one(self.services)
        self.assertEqual(("posts/post-1", None), self.services.calls[-1])
        self.assertEqual("posted", self.queue.row(capture_id)["state"])
        self.assertIsNone(self.queue.process_one(self.services))

    def test_failure_in_successful_http_body_is_terminal(self):
        capture_id = self.accept()
        self.services.result = {"status": "failed", "postId": "post-1", "platforms": [{"platform": "instagram", "success": False}]}
        self.queue.process_one(self.services)
        self.assertEqual("failed", self.queue.row(capture_id)["state"])

    def test_auth_and_quota_pause_without_new_id(self):
        for code in (401, 402, 403):
            capture_id = self.accept()
            self.queue.update(capture_id, state="queued", next_try=0)
            self.services.error = uploader.ServiceError("PostPeer", code)
            self.queue.process_one(self.services)
            self.assertEqual("paused", self.queue.row(capture_id)["state"])
            self.assertEqual("iotcam-" + capture_id, json.loads(self.queue.row(capture_id)["payload"])["idempotencyKey"])

    def test_changing_account_does_not_redirect_queued_publication(self):
        capture_id = self.accept()
        self.queue.update(capture_id, account="old-account")
        self.queue.process_one(self.services)
        self.assertEqual("paused", self.queue.row(capture_id)["state"])
        self.assertEqual([], self.services.uploads)
        self.assertEqual([], self.services.calls)


if __name__ == "__main__":
    unittest.main()
