import os
import unittest

from harness import EXE, Ed, EditorTest

UP, DOWN, RIGHT, LEFT = "\x1b[A", "\x1b[B", "\x1b[C", "\x1b[D"
S_DOWN, S_RIGHT, S_END = "\x1b[1;2B", "\x1b[1;2C", "\x1b[1;2F"
COPY, PASTE, SAVE, UNDO, QUIT = "\x03", "\x16", "\x13", "\x1a", "\x11"
OPEN, NEXT, CLOSE, WINDOW, VIEW = "\x0f", "\x0e", "\x0b", "\x17", "\x14"
BG = "005f87"


def press(x, y):
    return "\x1b[<0;%d;%dM" % (x + 1, y + 1)


def drag(x, y):
    return "\x1b[<32;%d;%dM" % (x + 1, y + 1)


def release(x, y):
    return "\x1b[<0;%d;%dm" % (x + 1, y + 1)


class Layout(EditorTest):
    def files(self, contents, **kw):
        for name, data in contents.items():
            with open(os.path.join(self.dir, name), "wb") as f:
                f.write(data)
        ed = Ed(list(contents), EXE, self.dir, **kw)
        self.addCleanup(ed.close)
        return ed

    def read(self, name):
        with open(os.path.join(self.dir, name), "rb") as f:
            return f.read()

    def marked(self, ed, y, start=0, end=None):
        line = ed.screen.buffer[y]
        end = ed.screen.columns if end is None else end
        return "".join(line[x].data for x in range(start, end) if line[x].bg == BG)

    def line(self, ed, y):
        return ed.text().split("\n")[y]

    def test_line_numbers(self):
        ed = self.files({"a.txt": b"one\ntwo\nthree\n"})
        ed.send(VIEW, "n")
        self.assertTrue(self.line(ed, 0).startswith("  1 one"))
        ed.send(DOWN, DOWN, VIEW, "n")
        self.assertTrue(self.line(ed, 0).startswith("  2 one"))
        self.assertTrue(self.line(ed, 2).startswith("  3 three"))

    def test_buffers_keep_text_endings_and_undo_apart(self):
        ed = self.files({"a.txt": b"crlf\r\nfile", "b.txt": b"lf file\n"})
        ed.send("A", NEXT, "B", NEXT, SAVE, NEXT, SAVE)
        self.assertEqual(self.read("a.txt"), b"Acrlf\r\nfile")
        self.assertEqual(self.read("b.txt"), b"Blf file\n")
        ed.send(UNDO, SAVE)
        self.assertEqual(self.read("b.txt"), b"lf file\n")
        self.assertEqual(self.read("a.txt"), b"Acrlf\r\nfile")

    def test_clipboard_crosses_buffers(self):
        ed = self.files({"a.txt": b"from a\n", "b.txt": b"b\n"})
        ed.send(COPY, NEXT, PASTE, SAVE)
        self.assertEqual(self.read("b.txt"), b"from a\nb\n")

    def test_switching_buffer_drops_the_selection(self):
        ed = self.files({"a.txt": b"aaaa\n", "b.txt": b"bbbb\n"})
        ed.send(S_RIGHT, S_RIGHT, NEXT)
        self.assertEqual(self.marked(ed, 0), "")
        ed.send(RIGHT, "x", SAVE)
        self.assertEqual(self.read("b.txt"), b"bxbbb\n")

    def test_open_close_and_quit_warning(self):
        ed = self.files({"a.txt": b"a\n"})
        with open(os.path.join(self.dir, "c.txt"), "wb") as f:
            f.write(b"see\n")
        ed.send(OPEN, *"c.txt", "\r")
        self.assertIn("2/2 c.txt", ed.text())
        ed.send("z", CLOSE)
        self.assertIn("Close anyway", ed.text())
        ed.send("n", QUIT)
        self.assertIn("unsaved", ed.text())
        ed.send(CLOSE, "y")
        self.assertNotIn("see", ed.text())

    def test_split_windows_share_a_buffer(self):
        ed = self.files({"a.txt": b"alpha\nbeta\n"})
        ed.send(WINDOW, "|", "Z")
        self.assertEqual(self.line(ed, 0).count("Zalpha"), 2)
        ed.send(WINDOW, LEFT, "Y", SAVE)
        self.assertEqual(self.read("a.txt"), b"YZalpha\nbeta\n")
        ed.send(WINDOW, "x")
        self.assertEqual(self.line(ed, 0).count("YZalpha"), 1)

    def test_selection_shows_only_in_the_focused_window(self):
        ed = self.files({"a.txt": b"alpha\nbeta\n"})
        ed.send(WINDOW, "|", S_RIGHT, S_RIGHT)
        self.assertEqual(self.marked(ed, 0), "al")
        self.assertEqual(self.marked(ed, 0, 0, 49), "")
        ed.send(WINDOW, LEFT)
        self.assertEqual(self.marked(ed, 0), "")

    def test_drag_with_line_numbers(self):
        ed = self.files({"a.txt": b"hello\nworld\n"})
        ed.send(VIEW, "n", press(5, 0), drag(6, 1), release(6, 1))
        self.assertEqual(self.marked(ed, 0), "ello ")
        self.assertEqual(self.marked(ed, 1), "wo")
        ed.send("-", SAVE)
        self.assertEqual(self.read("a.txt"), b"h-rld\n")

    def test_drag_in_the_lower_window(self):
        ed = self.files({"a.txt": b"hello\nworld\n"})
        ed.send(WINDOW, "-")
        top = next(i for i, l in enumerate(ed.text().split("\n")) if i and "hello" in l)
        ed.send(press(1, top), drag(2, top + 1), release(2, top + 1))
        self.assertEqual(self.marked(ed, top), "ello ")
        self.assertEqual(self.marked(ed, top + 1), "wo")
        self.assertEqual(self.marked(ed, 0), "")
        ed.send("-", SAVE)
        self.assertEqual(self.read("a.txt"), b"h-rld\n")

    def test_wrap_moves_and_clicks_by_screen_line(self):
        ed = self.files({"a.txt": b"aaaa bbbb cccc ddddd\nnext\n"}, cols=20, rows=16)
        ed.send(VIEW, "w", DOWN)
        self.assertEqual(ed.cursor(), (1, 0))
        ed.send(press(2, 0), "-", press(2, 1), "+", SAVE)
        self.assertEqual(self.read("a.txt"), b"aa-aa bbbb cccc dd+ddd\nnext\n")

    def test_wrap_selection_across_screen_lines(self):
        ed = self.files({"a.txt": b"aaaa bbbb cccc ddddd eeee\nnext\n"}, cols=20, rows=16)
        ed.send(VIEW, "w")
        self.assertEqual(self.line(ed, 0), "aaaa bbbb cccc")
        self.assertEqual(self.line(ed, 1), "ddddd eeee")
        ed.send(S_DOWN, S_DOWN)
        self.assertEqual(self.marked(ed, 0), "aaaa bbbb cccc ")
        self.assertEqual(self.marked(ed, 1), "ddddd eeee ")
        self.assertEqual(self.marked(ed, 2), "")

    def test_drag_on_wrapped_lines(self):
        ed = self.files({"a.txt": b"aaaa bbbb cccc ddddd eeee\nnext\n"}, cols=20, rows=16)
        ed.send(VIEW, "w", press(0, 1), drag(5, 1), release(5, 1))
        self.assertEqual(self.marked(ed, 1), "ddddd")
        ed.send("\x7f", SAVE)
        self.assertEqual(self.read("a.txt"), b"aaaa bbbb cccc  eeee\nnext\n")

    def test_bar_has_no_obvious_keys(self):
        ed = self.files({"a.txt": b"a\n"})
        bar = ed.text()
        for label in ("^O Open", "^K Close", "Buffer", "^W Windows", "^T View"):
            self.assertIn(label, bar)
        for label in ("Arrows", "PgUp", "PgDn", "Enter"):
            self.assertNotIn(label, bar)


if __name__ == "__main__":
    unittest.main()
