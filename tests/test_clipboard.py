import unittest

from harness import EditorTest

COPY, CUT, PASTE, UNDO = "\x03", "\x18", "\x16", "\x1a"
DOWN = "\x1b[B"


class Clipboard(EditorTest):
    def test_copy_line(self):
        ed = self.open("one\ntwo\n")
        ed.send(COPY, DOWN, PASTE)
        self.assertEqual(self.saved(ed), "one\none\ntwo\n")

    def test_cut_and_paste_line(self):
        ed = self.open("one\ntwo\nthree\n")
        ed.send(CUT, DOWN, PASTE)
        self.assertEqual(self.saved(ed), "two\none\nthree\n")
        ed.send(UNDO, UNDO)
        self.assertEqual(self.saved(ed), "one\ntwo\nthree\n")

    def test_cut_last_line_and_paste(self):
        ed = self.open("one\n")
        ed.send(CUT, PASTE, PASTE)
        self.assertEqual(self.saved(ed), "one\none\n")


if __name__ == "__main__":
    unittest.main()
