import os
import unittest

from harness import EXE, Ed, EditorTest

EXPLORER, OPEN, SAVE, PREV = "\x05", "\x0f", "\x13", "\x10"


class Folder(EditorTest):
    def setUp(self):
        super().setUp()
        os.makedirs(os.path.join(self.dir, "proj", "sub"))
        self.write("proj/a.txt", "inside\n")
        self.write("outside.txt", "outside\n")

    def write(self, name, data):
        with open(os.path.join(self.dir, name), "w") as f:
            f.write(data)

    def read(self, name):
        with open(os.path.join(self.dir, name)) as f:
            return f.read()

    def run_flint(self, *args):
        ed = Ed(list(args), EXE, self.dir)
        self.addCleanup(ed.close)
        return ed

    def line(self, ed, y):
        return ed.text().split("\n")[y]

    def test_folder_is_the_working_directory(self):
        ed = self.run_flint("proj")
        self.assertTrue(self.line(ed, 1).startswith(" proj "))
        ed.send(OPEN, *"a.txt", "\r")
        self.assertIn("inside", ed.text())
        ed.send(OPEN, *"new.txt", "\r", "x", SAVE)
        self.assertEqual(self.read("proj/new.txt"), "x\n")
        self.assertFalse(os.path.exists(os.path.join(self.dir, "new.txt")))

    def test_files_are_named_from_the_launch_folder(self):
        ed = self.run_flint("proj/", "outside.txt", "proj/a.txt")
        ed.send("1", SAVE)
        self.assertEqual(self.read("outside.txt"), "1outside\n")
        ed.send(PREV, "2", SAVE)
        self.assertEqual(self.read("proj/a.txt"), "2inside\n")

    def test_opening_a_folder_keeps_open_files_in_place(self):
        ed = self.run_flint("outside.txt")
        ed.send(OPEN, *"later.txt", "\r", OPEN, *"proj", "\r")
        self.assertTrue(self.line(ed, 1).startswith(" proj "))
        ed.send("\x1b", "b", SAVE, PREV, "a", SAVE)
        self.assertEqual(self.read("later.txt"), "b\n")
        self.assertEqual(self.read("outside.txt"), "aoutside\n")
        self.assertEqual(sorted(os.listdir(os.path.join(self.dir, "proj"))),
                         ["a.txt", "sub"])

    def test_set_root_and_parent_move_the_working_directory(self):
        ed = self.run_flint("proj")
        ed.send("c")
        self.assertTrue(self.line(ed, 1).startswith(" sub "))
        ed.send(OPEN, *"deep.txt", "\r", "d", SAVE)
        self.assertEqual(self.read("proj/sub/deep.txt"), "d\n")
        ed.send(EXPLORER, "u", OPEN, *"a.txt", "\r")
        self.assertIn("inside", ed.text())

    def test_missing_folder_is_reported_not_created(self):
        ed = self.run_flint("nope/")
        self.assertIn("flint: nope/: No such file or directory", ed.text())
        ed = self.run_flint("outside.txt")
        ed.send(OPEN, *"gone/", "\r")
        self.assertIn("Can't open gone/", ed.text())
        self.assertNotIn("2/2", ed.text())
        self.assertFalse(os.path.exists(os.path.join(self.dir, "nope")))


if __name__ == "__main__":
    unittest.main()
