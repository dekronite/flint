import unittest

from harness import EditorTest

UP, DOWN, RIGHT, LEFT = "\x1b[A", "\x1b[B", "\x1b[C", "\x1b[D"
S_UP, S_DOWN, S_RIGHT, S_LEFT = "\x1b[1;2A", "\x1b[1;2B", "\x1b[1;2C", "\x1b[1;2D"
S_HOME, S_END, S_PGDN = "\x1b[1;2H", "\x1b[1;2F", "\x1b[6;2~"
ALL, COPY, CUT, PASTE, UNDO, S_TAB = "\x01", "\x03", "\x18", "\x16", "\x1a", "\x1b[Z"
BG = "005f87"


class Selection(EditorTest):
    def marked(self, ed, y):
        line = ed.screen.buffer[y]
        return "".join(line[x].data for x in range(ed.screen.columns) if line[x].bg == BG)

    def test_highlight_and_bar(self):
        ed = self.open("hello\nworld\n")
        ed.send(S_DOWN, S_RIGHT)
        self.assertEqual(self.marked(ed, 0), "hello ")
        self.assertEqual(self.marked(ed, 1), "w")
        self.assertIn("S-Tab Unindent", ed.text())
        ed.send(RIGHT)
        self.assertEqual(self.marked(ed, 0), "")
        self.assertNotIn("Unindent", ed.text())

    def test_type_replaces(self):
        ed = self.open("hello\nworld\n")
        ed.send(RIGHT, S_DOWN, "X")
        self.assertEqual(self.saved(ed), "hXorld\n")
        ed.send(UNDO)
        self.assertEqual(self.saved(ed), "hello\nworld\n")

    def test_utf8_replace_is_one_step(self):
        ed = self.open("abc\n")
        ed.send(S_END, "é")
        self.assertEqual(self.saved(ed), "é\n")
        ed.send(UNDO)
        self.assertEqual(self.saved(ed), "abc\n")

    def test_backspace_delete_and_enter(self):
        ed = self.open("abcdef\n")
        ed.send(S_RIGHT, S_RIGHT, "\x7f")
        self.assertEqual(self.saved(ed), "cdef\n")
        ed.send(S_RIGHT, "\x1b[3~")
        self.assertEqual(self.saved(ed), "def\n")
        ed.send(S_RIGHT, "\r")
        self.assertEqual(self.saved(ed), "\nef\n")

    def test_backwards_and_page(self):
        ed = self.open("one\ntwo\nthree\n")
        ed.send(DOWN, DOWN, S_UP, S_UP, CUT)
        self.assertEqual(self.saved(ed), "three\n")
        ed.send(S_PGDN, "\x7f")
        self.assertEqual(self.saved(ed), "")

    def test_select_all_copy_paste(self):
        ed = self.open("a\nb\n")
        ed.send(ALL, COPY, RIGHT, PASTE)
        self.assertEqual(self.saved(ed), "a\nb\na\nb\n")
        ed.send(ALL, PASTE)
        self.assertEqual(self.saved(ed), "a\nb\n")

    def test_indent_unindent(self):
        ed = self.open("a\nb\nc\n")
        ed.send(S_DOWN, S_DOWN, "\t")
        self.assertEqual(self.saved(ed), "\ta\n\tb\nc\n")
        ed.send(S_TAB)
        self.assertEqual(self.saved(ed), "a\nb\nc\n")

    def test_mouse_drag(self):
        ed = self.open("hello\nworld\n")
        ed.send("\x1b[<0;2;1M", "\x1b[<32;3;2M", "\x1b[<0;3;2m")
        self.assertEqual(self.marked(ed, 0), "ello ")
        self.assertEqual(self.marked(ed, 1), "wo")
        ed.send("-")
        self.assertEqual(self.saved(ed), "h-rld\n")

    def test_click_does_not_select(self):
        ed = self.open("hello\n")
        ed.send("\x1b[<0;3;1M", "\x1b[<0;3;1m", "a", "b")
        self.assertEqual(self.saved(ed), "heabllo\n")

    def test_undo_drops_selection(self):
        ed = self.open("abc\n")
        ed.send("x", S_RIGHT, UNDO, "y")
        self.assertIn("y", self.saved(ed))
        self.assertEqual(len(self.saved(ed)), 5)


if __name__ == "__main__":
    unittest.main()
