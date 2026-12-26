import unittest

from harness import EditorTest

END, DOWN, UNDO, S_DOWN = "\x1b[F", "\x1b[B", "\x1a", "\x1b[1;2B"


def paste(text):
    return "\x1b[200~" + text + "\x1b[201~"


class Indent(EditorTest):
    def test_after_open_brace_uses_tabs(self):
        ed = self.open("int f() {\n\treturn 0;\n}\n")
        ed.send(END, "\r", "x")
        self.assertEqual(self.saved(ed), "int f() {\n\tx\n\treturn 0;\n}\n")

    def test_follows_spaces(self):
        ed = self.open("void f() {\n    g(\n}\n")
        ed.send(DOWN, END, "\r", "a")
        self.assertEqual(self.saved(ed), "void f() {\n    g(\n        a\n}\n")

    def test_between_braces_and_dedent(self):
        ed = self.open("")
        ed.send(*"if (a) {")
        ed.send("\r", "b", "\r", "}")
        self.assertEqual(self.saved(ed), "if (a) {\n\tb\n}\n")

    def test_enter_between_pair(self):
        ed = self.open("f() {}\n")
        ed.send(END, "\x1b[D", "\r", "x")
        self.assertEqual(self.saved(ed), "f() {\n\tx\n}\n")
        ed.send(UNDO, UNDO)
        self.assertEqual(self.saved(ed), "f() {}\n")

    def test_after_colon(self):
        ed = self.open("def f(x):  # why:\n", name="t.py")
        ed.send(END, "\r", "y")
        self.assertEqual(self.saved(ed), "def f(x):  # why:\n    y\n")

    def test_colon_keeps_existing_width(self):
        ed = self.open("if a:\n  b\nif c:\n", name="t.py")
        ed.send(DOWN, DOWN, END, "\r", "d")
        self.assertEqual(self.saved(ed), "if a:\n  b\nif c:\n  d\n")

    def test_yaml_uses_two_spaces(self):
        ed = self.open("key:\n", name="t.yaml")
        ed.send(END, "\r", "v")
        self.assertEqual(self.saved(ed), "key:\n  v\n")

    def test_brackets_in_other_languages(self):
        ed = self.open("x = [\n", name="t.py")
        ed.send(END, "\r", "1")
        self.assertEqual(self.saved(ed), "x = [\n    1\n")
        ed = self.open("", name="t.js")
        ed.send(*"f({")
        ed.send("\r", "a", "\r", "}")
        self.assertEqual(self.saved(ed), "f({\n\ta\n}\n")

    def test_colon_in_c_does_not_indent(self):
        ed = self.open("a:\n")
        ed.send(END, "\r", "b")
        self.assertEqual(self.saved(ed), "a:\nb\n")

    def test_copies_indent_and_ignores_comments(self):
        ed = self.open("\ta(); // {\n")
        ed.send(END, "\r", "b")
        self.assertEqual(self.saved(ed), "\ta(); // {\n\tb\n")

    def test_other_files_only_copy_indent(self):
        ed = self.open("  key {\n", name="t.txt")
        ed.send(END, "\r", "v")
        self.assertEqual(self.saved(ed), "  key {\n  v\n")

    def test_paste_is_not_reindented(self):
        ed = self.open("")
        ed.send(paste("a {\r\tb\r}\r"))
        self.assertEqual(self.saved(ed), "a {\n\tb\n}\n\n")
        ed.send(UNDO)
        self.assertEqual(self.saved(ed), "")

    def test_paste_replaces_selection(self):
        ed = self.open("one\ntwo\n")
        ed.send(S_DOWN, paste("new "))
        self.assertEqual(self.saved(ed), "new two\n")

    def test_long_paste_is_fast(self):
        import os, time
        ed = self.open("")
        data = paste("x" * 100000).encode()
        start = time.time()
        while data:
            data = data[os.write(ed.fd, data[:1024]):]
            ed.pump(0)
        ed.pump(0.5)
        self.assertLess(time.time() - start, 8)
        self.assertEqual(self.saved(ed), "x" * 100000 + "\n")


if __name__ == "__main__":
    unittest.main()
