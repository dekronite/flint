import os
import unittest

from harness import EXE, Ed, EditorTest

QUICK, PREV, SAVE, EXPLORER = "\x10", "\x02", "\x13", "\x05"
DOWN, ESC, ENTER = "\x1b[B", "\x1b", "\r"


class QuickOpen(EditorTest):
    def folder(self, *names, **kw):
        for name in names:
            path = os.path.join(self.dir, name)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w") as f:
                f.write("in " + name + "\n")
        ed = Ed(["."], EXE, self.dir, **kw)
        self.addCleanup(ed.close)
        return ed

    def test_lists_everything_but_git(self):
        ed = self.folder("a.txt", "sub/deep/b.txt", ".env", ".git/config")
        ed.send(QUICK)
        for name in ("a.txt", "sub/deep/b.txt", ".env"):
            self.assertIn(name, ed.text())
        self.assertNotIn("config", ed.text())

    def test_fuzzy_filter_and_open(self):
        ed = self.folder("notes.txt", "src/window.c", "src/wrap.c")
        ed.send(QUICK, *"swin")
        self.assertIn("src/window.c", ed.text())
        self.assertNotIn("wrap.c", ed.text())
        self.assertNotIn("notes.txt", "".join(l[29:] for l in ed.text().split("\n")))
        ed.send(ENTER)
        self.assertIn("in src/window.c", ed.text())

    def test_arrows_choose(self):
        ed = self.folder("a1", "a2")
        ed.send(QUICK, DOWN, ENTER)
        self.assertIn("in a2", ed.text())

    def test_escape_closes(self):
        ed = self.folder("a.txt")
        ed.send(QUICK, "a", ESC)
        self.assertNotIn(" > a", ed.text())
        self.assertNotIn("in a.txt", ed.text())

    def test_no_match(self):
        ed = self.folder("a.txt")
        ed.send(QUICK, *"zz")
        self.assertIn("No matching files", ed.text())
        ed.send(ENTER, ESC)
        self.assertNotIn("No matching files", ed.text())

    def test_previous_buffer_is_ctrl_b(self):
        ed = self.folder("a.txt", "b.txt")
        ed.send(QUICK, *"a.t", ENTER, QUICK, *"b.t", ENTER)
        ed.send(PREV, "x", SAVE)
        with open(os.path.join(self.dir, "a.txt")) as f:
            self.assertEqual(f.read(), "xin a.txt\n")

    def test_console(self):
        ed = self.folder("a.txt", env={"TERM": "linux", "FLINT_PLAIN": None})
        ed.send(QUICK)
        row = next(y for y, l in enumerate(ed.text().split("\n")) if "   a.txt" in l)
        self.assertEqual(ed.screen.buffer[row][ed.screen.columns - 1].bg, "cyan")


if __name__ == "__main__":
    unittest.main()
