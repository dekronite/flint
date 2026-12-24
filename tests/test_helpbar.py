import unittest

from harness import EditorTest


class HelpBar(EditorTest):
    def test_editor_bar(self):
        for cols in (100, 60):
            ed = self.open("x\n", cols=cols)
            text = ed.text()
            for label in ("Save", "Quit", "Find", "Undo", "Redo", "Explo"):
                self.assertIn(label, text)
            for label in ("Arrows", "PgUp", "PgDn"):
                self.assertNotIn(label, text)

    def test_prompt_and_explorer_bars(self):
        ed = self.open("x\n")
        ed.send("\x06")
        self.assertIn("Prev Match", ed.text())
        self.assertNotIn("Accept", ed.text())
        ed.send("\x1b", "\x05")
        self.assertIn("Refresh", ed.text())
        self.assertNotIn("Up/Dn", ed.text())


if __name__ == "__main__":
    unittest.main()
