import os
import unittest

from harness import EXE, Ed, EditorTest

EXPLORER, NEXT, CLOSE = "\x05", "\x0e", "\x0b"


def click(x, y):
    return "\x1b[<0;%d;%dM\x1b[<0;%d;%dm" % (x + 1, y + 1, x + 1, y + 1)


class Tabs(EditorTest):
    def files(self, names=("a.txt", "b.txt"), **kw):
        for name in names:
            path = os.path.join(self.dir, name)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w") as f:
                f.write("in " + name + "\n")
        ed = Ed(list(names), EXE, self.dir, **kw)
        self.addCleanup(ed.close)
        return ed

    def line(self, ed, y):
        return ed.text().split("\n")[y]

    def highlighted(self, ed):
        row = ed.screen.buffer[0]
        return "".join(row[x].data for x in range(ed.screen.columns)
                       if row[x].bg == "87afd7").strip()

    def test_one_file_has_no_tab_bar(self):
        ed = self.files(("a.txt",))
        self.assertEqual(self.line(ed, 0), "in a.txt")

    def test_current_and_unsaved_tabs(self):
        ed = self.files()
        self.assertEqual(self.line(ed, 0).split(), ["a.txt", "b.txt"])
        self.assertEqual(self.line(ed, 1), "in a.txt")
        self.assertEqual(self.highlighted(ed), "a.txt")
        ed.send("x")
        self.assertEqual(self.highlighted(ed), "a.txt \u25cf")
        self.assertEqual(ed.cursor(), (1, 1))

    def test_click_switches(self):
        ed = self.files()
        ed.send(click(self.line(ed, 0).index("b.txt"), 0))
        self.assertEqual(self.highlighted(ed), "b.txt")
        self.assertEqual(self.line(ed, 1), "in b.txt")

    def test_bar_goes_away_with_the_second_file(self):
        ed = self.files()
        ed.send(CLOSE)
        self.assertEqual(self.line(ed, 0), "in b.txt")

    def test_beside_the_explorer(self):
        ed = self.files()
        ed.send(EXPLORER)
        self.assertIn("EXPLORER", self.line(ed, 0))
        self.assertEqual(self.line(ed, 0)[29:].split(), ["a.txt", "b.txt"])
        self.assertEqual(self.line(ed, 1)[29:], "in a.txt")
        ed.send(click(self.line(ed, 0).index("b.txt", 29), 0))
        self.assertEqual(self.line(ed, 1)[29:], "in b.txt")

    def test_same_names_show_their_folder(self):
        ed = self.files(("one/x.txt", "two/x.txt"))
        self.assertIn("one/x.txt", self.line(ed, 0))
        self.assertIn("two/x.txt", self.line(ed, 0))

    def test_current_tab_stays_in_view(self):
        ed = self.files(["file%d.txt" % i for i in range(8)], cols=40)
        ed.send(*[NEXT] * 7)
        self.assertEqual(self.highlighted(ed), "file7.txt")


if __name__ == "__main__":
    unittest.main()
