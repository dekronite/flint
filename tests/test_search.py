import re, unittest

from harness import EditorTest

DOWN, UP = "\x1b[B", "\x1b[A"


def pos(ed):
    return re.search(r"(\d+):(\d+)\s+\d+%", ed.text()).group(1, 2)


class Search(EditorTest):
    def test_every_match_forward_and_back(self):
        ed = self.open("ab ab ab\nx\nab\n")
        ed.send("\x06", "a", "b")
        seen = [pos(ed)]
        for _ in range(4):
            ed.send(DOWN)
            seen.append(pos(ed))
        self.assertEqual(seen, [("1", "1"), ("1", "4"), ("1", "7"), ("3", "1"), ("1", "1")])
        ed.send(UP)
        self.assertEqual(pos(ed), ("3", "1"))
        ed.send(UP)
        self.assertEqual(pos(ed), ("1", "7"))

    def test_starts_from_cursor(self):
        ed = self.open("ab ab ab\n")
        ed.send("\x1b[C", "\x06", "ab", "\r")
        self.assertEqual(pos(ed), ("1", "4"))


if __name__ == "__main__":
    unittest.main()
