import unittest

from harness import EditorTest


class Smoke(EditorTest):
    def test_open_type_save(self):
        ed = self.open("world\n")
        self.assertIn("world", ed.text())
        ed.send("hello ")
        self.assertEqual(self.saved(ed), "hello world\n")

    def test_resize_redraws(self):
        import fcntl, os, signal, struct, termios
        ed = self.open("abc\n")
        ed.screen.resize(20, 60)
        fcntl.ioctl(ed.fd, termios.TIOCSWINSZ, struct.pack("HHHH", 20, 60, 0, 0))
        os.kill(ed.pid, signal.SIGWINCH)
        ed.pump(0.3)
        self.assertIn("abc", ed.text())
        self.assertIn("Save", ed.text())


if __name__ == "__main__":
    unittest.main()
