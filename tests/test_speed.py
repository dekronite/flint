import os, time, unittest

from harness import EditorTest


def cpu_ticks(pid):
    with open("/proc/%d/stat" % pid) as f:
        fields = f.read().rsplit(")", 1)[1].split()
    return int(fields[11]) + int(fields[12])


def switches(pid):
    with open("/proc/%d/status" % pid) as f:
        for line in f:
            if line.startswith("voluntary_ctxt_switches"):
                return int(line.split()[1])


class Speed(EditorTest):
    def test_idle_editor_does_not_wake(self):
        ed = self.open("x\n")
        time.sleep(0.5)
        before = switches(ed.pid)
        time.sleep(1.0)
        self.assertLessEqual(switches(ed.pid) - before, 2)

    def test_many_rows_survive_edits(self):
        lines = "".join("line %d\n" % i for i in range(3000))
        ed = self.open(lines)
        ed.send("\r", "\r", "\x7f", "a")
        self.assertEqual(self.saved(ed), "\na" + lines)


if __name__ == "__main__":
    unittest.main()
