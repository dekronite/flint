import unittest

from harness import EditorTest

EXPLORER = "\x05"


def click(x, y):
    return "\x1b[<0;%d;%dM\x1b[<0;%d;%dm" % (x + 1, y + 1, x + 1, y + 1)


class Sidebar(EditorTest):
    def opened(self):
        ed = self.open("first\nsecond\nthird\n")
        ed.send(EXPLORER)
        return ed

    def width(self, ed):
        return ed.text().split("\n")[3].index("\u2502")

    def test_text_lines_up_on_every_row(self):
        ed = self.opened()
        lines = ed.text().split("\n")
        columns = [lines[0].index("first"), lines[1].index("second"),
                   lines[2].index("third")]
        self.assertEqual(columns, [self.width(ed) + 1] * 3)

    def test_header_buttons_do_what_they_show(self):
        ed = self.opened()
        start = self.width(ed)

        def button(sign):
            return ed.text().split("\n")[0].index(sign)

        ed.send(click(button("+"), 0))
        self.assertGreater(self.width(ed), start)
        ed.send(click(button("-"), 0))
        self.assertEqual(self.width(ed), start)
        ed.send(click(button("x"), 0))
        self.assertNotIn("EXPLORER", ed.text())


if __name__ == "__main__":
    unittest.main()
