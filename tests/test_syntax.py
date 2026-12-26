import os
import unittest

from harness import EXE, Ed, EditorTest

END, DOWN, NEXT = "\x1b[F", "\x1b[B", "\x0e"
KEYWORD, COMMENT, STRING, MATCH = "d787d7", "767676", "87d787", "ffd700"


class Highlighting(EditorTest):
    def coloured(self, ed, y, colour):
        line = ed.screen.buffer[y]
        return "".join(line[x].data for x in range(ed.screen.columns)
                       if line[x].fg == colour)

    def test_multiline_comment_follows_edits(self):
        ed = self.open("/* one\ntwo */\nreturn;\n")
        self.assertEqual(self.coloured(ed, 1, COMMENT), "two */")
        self.assertEqual(self.coloured(ed, 2, KEYWORD), "return")
        ed.send(DOWN, END, "\x7f", "\x7f")
        self.assertEqual(self.coloured(ed, 2, COMMENT), "return;")

    def test_multiline_string(self):
        ed = self.open('x = """a\nif\n"""\nif x:\n', name="t.py")
        self.assertEqual(self.coloured(ed, 1, STRING), "if")
        self.assertEqual(self.coloured(ed, 3, KEYWORD), "if")

    def test_each_buffer_keeps_its_language(self):
        for name, data in (("a.py", "# py\n"), ("b.c", "// c\n# no\n")):
            with open(os.path.join(self.dir, name), "w") as f:
                f.write(data)
        ed = Ed(["a.py", "b.c"], EXE, self.dir)
        self.addCleanup(ed.close)
        self.assertEqual(self.coloured(ed, 0, COMMENT), "# py")
        self.assertIn("python", ed.text())
        ed.send(NEXT)
        self.assertEqual(self.coloured(ed, 0, COMMENT), "// c")
        self.assertNotIn("no", self.coloured(ed, 1, COMMENT))
        ed.send(NEXT)
        self.assertEqual(self.coloured(ed, 0, COMMENT), "# py")

    def test_brackets_in_keys_are_not_matched(self):
        ed = self.open('{"a)": 1}\n', name="t.json")
        self.assertEqual(self.coloured(ed, 0, MATCH), "{}")


if __name__ == "__main__":
    unittest.main()
