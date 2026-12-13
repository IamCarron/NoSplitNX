from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class SwitchLayoutTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which('c++'), 'C++ compiler required')
    def test_switch_layout_and_migration(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'test_switch_layout'
            subprocess.run([
                'c++', '-std=c++17', '-O2', '-UNDEBUG',
                '-I' + str(ROOT / 'frontend'),
                str(ROOT / 'tests/test_switch_layout.cpp'),
                '-o', str(exe),
            ], check=True)
            subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    unittest.main()
