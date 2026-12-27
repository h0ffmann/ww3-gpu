import unittest
from scripts.publications import DATA, read, timing


class PublicationTest(unittest.TestCase):
    def setUp(self):
        self.rows = read(DATA / "global-heavy.tsv")

    def test_order_and_adjustment(self):
        cpu, gpu = timing(self.rows[::-1]).values()
        self.assertEqual([round(t, 3) for t in cpu[1]], [1874.284, 1842.329, 1845.114])
        self.assertEqual(gpu[0], gpu[1])

    def test_reject_incomplete(self):
        with self.assertRaises(ValueError):
            timing(self.rows[:-1])

    def test_reject_changes(self):
        for key, value in [("trial", "3"), ("wind_sha256", "0"*64), ("threads", "32"),
                           ("cooling_s", "999"), ("wall_s", "nan")]:
            with self.subTest(key=key), self.assertRaises(ValueError):
                timing([{**self.rows[0], key: value}, *self.rows[1:]])


class ProfileTest(unittest.TestCase):
    def test_reject_invalid_record(self):
        import tempfile
        from pathlib import Path
        from scripts.publication_profile import records
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "case.bin"
            marker = (3).to_bytes(4, "big")
            path.write_bytes(marker + b"abc" + marker)
            self.assertEqual(list(records(path)), [b"abc"])
            path.write_bytes(marker + b"abc" + b"bad!")
            with self.assertRaises(ValueError):
                list(records(path))
