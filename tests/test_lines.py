import unittest

from harness import EditorTest

GOTO, COMMENT, UNDO, MOVE_UP, MOVE_DOWN = "\x07", "\x1f", "\x1a", "\x15", "\x04"
DOWN, END, ENTER = "\x1b[B", "\x1b[F", "\r"
S_DOWN, ALT_UP, ALT_DOWN = "\x1b[1;2B", "\x1b[1;3A", "\x1b[1;3B"


class Lines(EditorTest):
    def test_go_to_line_and_column(self):
        ed = self.open("".join("row%d\n" % i for i in range(1, 101)))
        ed.send(GOTO, *"80:2", ENTER, "X")
        self.assertIn("rXow80", ed.text())
        self.assertGreater(ed.cursor()[0], 5)

    def test_go_past_the_end(self):
        ed = self.open("a\nb\n")
        ed.send(GOTO, *"99", ENTER, "X")
        self.assertEqual(self.saved(ed), "a\nXb\n")

    def test_comment_and_uncomment_a_selection(self):
        text = "if x:\n    y\n\n    z\n"
        ed = self.open(text, name="t.py")
        ed.send(S_DOWN, S_DOWN, S_DOWN, "\x1b[1;2F", COMMENT)
        self.assertEqual(self.saved(ed), "# if x:\n#     y\n\n#     z\n")
        ed.send(COMMENT)
        self.assertEqual(self.saved(ed), text)

    def test_comment_keeps_indent_and_undoes_at_once(self):
        ed = self.open("\ta();\n\tb();\n")
        ed.send(S_DOWN, S_DOWN, COMMENT)
        self.assertEqual(self.saved(ed), "\t// a();\n\t// b();\n")
        ed.send(UNDO)
        self.assertEqual(self.saved(ed), "\ta();\n\tb();\n")

    def test_block_comment_language(self):
        ed = self.open("<p>hi</p>\n", name="t.html")
        ed.send(COMMENT)
        self.assertEqual(self.saved(ed), "<!-- <p>hi</p> -->\n")
        ed.send(COMMENT)
        self.assertEqual(self.saved(ed), "<p>hi</p>\n")

    def test_no_comment_marker(self):
        ed = self.open("a\n", name="t.txt")
        ed.send(COMMENT)
        self.assertIn("No comment marker", ed.text())

    def test_move_line_both_ways(self):
        for up, down in ((MOVE_UP, MOVE_DOWN), (ALT_UP, ALT_DOWN),
                         ("\x1b\x1b[A", "\x1b\x1b[B")):
            ed = self.open("a\nb\nc\n")
            ed.send(down)
            self.assertEqual(self.saved(ed), "b\na\nc\n")
            ed.send(up, up)
            self.assertEqual(self.saved(ed), "a\nb\nc\n")

    def test_move_selection_and_undo(self):
        ed = self.open("a\nb\nc\nd\n")
        ed.send(DOWN, S_DOWN, S_DOWN, MOVE_DOWN)
        self.assertEqual(self.saved(ed), "a\nd\nb\nc\n")
        ed.send(MOVE_UP, MOVE_UP)
        self.assertEqual(self.saved(ed), "b\nc\na\nd\n")
        ed.send(UNDO)
        self.assertEqual(self.saved(ed), "a\nb\nc\nd\n")

    def test_on_the_console(self):
        ed = self.open("a\nb\n", env={"TERM": "linux", "FLINT_PLAIN": None})
        ed.send(COMMENT, MOVE_DOWN)
        self.assertEqual(self.saved(ed), "b\n// a\n")


if __name__ == "__main__":
    unittest.main()
