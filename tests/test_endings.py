import unittest

from harness import EditorTest


class Endings(EditorTest):
    def roundtrip(self, content, expected):
        ed = self.open(content)
        ed.send("Z")
        self.assertEqual(self.saved(ed), expected)

    def test_crlf(self):
        self.roundtrip("a\r\nb\r\n", "Za\r\nb\r\n")

    def test_missing_final_newline(self):
        self.roundtrip("a\nb", "Za\nb")
        self.roundtrip("a\r\nb", "Za\r\nb")

    def test_mixed_endings_are_kept(self):
        self.roundtrip("a\r\nb\nc\r\n", "Za\r\nb\nc\r\n")

    def test_crlf_new_line(self):
        ed = self.open("ab\r\n")
        ed.send("\x1b[C", "\r")
        self.assertEqual(self.saved(ed), "a\r\nb\r\n")


if __name__ == "__main__":
    unittest.main()
