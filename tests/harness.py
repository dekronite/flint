import fcntl, os, pty, select, shutil, signal, struct, tempfile, termios, time, unittest

import pyte

EXE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "flint")


class Ed:
    def __init__(self, args, exe, cwd, rows=30, cols=100):
        self.screen = pyte.Screen(cols, rows)
        self.stream = pyte.ByteStream(self.screen)
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            fcntl.ioctl(0, termios.TIOCSWINSZ, struct.pack("HHHH", rows, cols, 0, 0))
            os.chdir(cwd)
            os.environ.update(TERM="xterm", FLINT_PLAIN="1")
            os.execv(exe, [exe] + args)
        self.pump(0.3)

    def pump(self, wait=0.15):
        try:
            while select.select([self.fd], [], [], wait)[0]:
                self.stream.feed(os.read(self.fd, 65536))
        except OSError:
            pass  # the editor has exited

    def send(self, *keys):
        for k in keys:
            os.write(self.fd, k.encode())
            self.pump()

    def text(self):
        return "\n".join(line.rstrip() for line in self.screen.display)

    def cursor(self):
        return self.screen.cursor.y, self.screen.cursor.x

    def close(self):
        try:
            os.kill(self.pid, signal.SIGKILL)
            os.waitpid(self.pid, 0)
        except OSError:
            pass


class EditorTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.mkdtemp(prefix="flint-test-")
        self.addCleanup(shutil.rmtree, self.dir)

    def open(self, content=None, name="t.c", **kw):
        self.path = os.path.join(self.dir, name)
        if content is not None:
            with open(self.path, "wb") as f:
                f.write(content.encode())
        ed = Ed([name], EXE, self.dir, **kw)
        self.addCleanup(ed.close)
        return ed

    def saved(self, ed):
        ed.send("\x13")
        with open(self.path, "rb") as f:
            return f.read().decode()
