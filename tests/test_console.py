import os
import unittest

from harness import EXE, Ed, EditorTest

EXPLORER, QUIT, SPACE, SAVE, COPY, PASTE, FIND = "\x05", "\x11", "\x00", "\x13", "\x03", "\x16", "\x06"
UP, DOWN, RIGHT, LEFT, ESC = "\x1b[A", "\x1b[B", "\x1b[C", "\x1b[D", "\x1b"
LINUX = {"TERM": "linux", "FLINT_PLAIN": None}


class Console(EditorTest):
    def console(self, content="alpha\nbeta\n", **kw):
        return self.open(content, env=LINUX, **kw)

    def cells(self, ed):
        for y in range(ed.screen.lines):
            for x in range(ed.screen.columns):
                yield ed.screen.buffer[y][x]

    def marked(self, ed, y):
        line = ed.screen.buffer[y]
        return "".join(line[x].data for x in range(ed.screen.columns)
                       if line[x].bg == "blue")

    def assert_console_colours(self, ed):
        # pyte names the basic colours and writes 256-colour ones as hex
        hexes = {c for cell in self.cells(ed) for c in (cell.fg, cell.bg)
                 if len(c) == 6 and all(d in "0123456789abcdef" for d in c)
                 and not cell.data.isspace()}
        bright = {"ff5555", "55ff55", "ffff55", "5555ff", "ff55ff", "55ffff",
                  "ffffff", "555555"}
        self.assertEqual(hexes - bright, set())
        names = {"default", "black", "red", "green", "brown", "blue",
                 "magenta", "cyan", "white"}
        self.assertLessEqual({cell.bg for cell in self.cells(ed)}, names)

    def test_colours_and_glyphs(self):
        os.mkdir(os.path.join(self.dir, "folder"))
        ed = self.console('int x = 1; /* "s" */\n')
        ed.send(EXPLORER)
        self.assert_console_colours(ed)
        text = ed.text()
        for glyph in "\u258e\u25b8\u25be\u25cf":
            self.assertNotIn(glyph, text)
        self.assertIn("+ folder", text)
        ed.send("\r")
        self.assertIn("- folder", ed.text())
        cursor_row = next(y for y, l in enumerate(ed.text().split("\n"))
                          if l.startswith(">"))
        self.assertEqual(ed.screen.buffer[cursor_row][3].bg, "blue")

    def test_status_bar_and_selection_are_visible(self):
        ed = self.console()
        bar = next(l for l in ed.screen.buffer.values()
                   if "t.c" in "".join(l[x].data for x in range(100)))
        self.assertEqual({bar[x].bg for x in range(100)} - {"blue", "cyan", "black", "green"}, set())
        ed.send(SPACE, RIGHT, RIGHT)
        self.assertEqual(self.marked(ed, 0), "al")

    def test_mark_extends_until_escape(self):
        ed = self.console()
        ed.send(SPACE, RIGHT, DOWN)
        self.assertEqual(self.marked(ed, 0), "alpha ")
        self.assertEqual(self.marked(ed, 1), "b")
        ed.send(LEFT, UP)
        self.assertEqual(self.marked(ed, 0), "")
        ed.send(RIGHT)
        self.assertEqual(self.marked(ed, 0), "a")
        ed.send(ESC)
        self.assertEqual(self.marked(ed, 0), "")
        ed.send(RIGHT, RIGHT)
        self.assertEqual(self.marked(ed, 0), "")

    def test_copying_ends_the_mark(self):
        ed = self.console()
        ed.send(SPACE, RIGHT, RIGHT, COPY, DOWN)
        self.assertEqual(self.marked(ed, 0), "")
        self.assertEqual(self.marked(ed, 1), "")
        ed.send(PASTE)
        self.assertEqual(self.saved(ed), "alpha\nbealta\n")

    def test_typing_replaces_the_marked_text(self):
        ed = self.console()
        ed.send(SPACE, RIGHT, RIGHT, "X", RIGHT)
        self.assertEqual(self.marked(ed, 0), "")
        self.assertEqual(self.saved(ed), "Xpha\nbeta\n")

    def test_ctrl_space_is_ignored_elsewhere(self):
        ed = self.console()
        ed.send(FIND, SPACE, "bet", "\r", EXPLORER, SPACE, ESC, "Z")
        self.assertEqual(self.saved(ed), "alpha\nZbeta\n")

    def test_help_bar_offers_ctrl_space_on_the_console_only(self):
        self.assertIn("^Space", self.console(cols=110).text())
        self.assertNotIn("^Space", self.open(cols=110).text())

    def test_screen_is_cleared_on_exit(self):
        ed = self.console()
        ed.send(QUIT)
        self.assertEqual(ed.text().strip(), "")

    def test_errors_survive_the_clear(self):
        ed = Ed(["nope/"], EXE, self.dir, env=LINUX)
        self.addCleanup(ed.close)
        self.assertIn("nope/", ed.text())


if __name__ == "__main__":
    unittest.main()
