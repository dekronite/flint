import unittest

from harness import EditorTest

END, DOWN = "\x1b[F", "\x1b[B"


class Brackets(EditorTest):
    def yellow(self, ed):
        cells = []
        for y in range(10):
            for x in range(ed.screen.columns):
                c = ed.screen.buffer[y][x]
                if c.fg == "ffd700":
                    cells.append((y, x))
        return cells

    def test_pair_across_lines(self):
        ed = self.open("f() {\n\tx;\n}\n")
        ed.send(END)
        self.assertEqual(self.yellow(ed), [(0, 4), (2, 0)])
        ed.send(DOWN)
        self.assertEqual(self.yellow(ed), [])

    def test_skips_strings_and_comments(self):
        ed = self.open('( ")" /* ) */ )\n')
        self.assertEqual(self.yellow(ed), [(0, 0), (0, 14)])

    def test_unmatched_and_restored(self):
        ed = self.open("a(\n")
        ed.send(END)
        self.assertEqual(self.yellow(ed), [])


if __name__ == "__main__":
    unittest.main()
