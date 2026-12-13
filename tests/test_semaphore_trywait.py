from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class SemaphoreTryWaitTests(unittest.TestCase):
    def test_zero_and_nonzero_timeout_paths(self):
        if not shutil.which("c++"):
            self.skipTest("C++ compiler required")
        with tempfile.TemporaryDirectory(prefix="fulldex-sema-trywait-") as folder:
            exe = Path(folder) / "sema_trywait"
            subprocess.run(
                [
                    "c++", "-O1", "-std=c++17", "-pthread",
                    "-I" + str(ROOT / "melonDS/src"),
                    "-I" + str(ROOT / "frontend"),
                    str(ROOT / "frontend/platform.cpp"),
                    str(ROOT / "tests/test_semaphore_trywait.cpp"),
                    "-o", str(exe),
                ],
                check=True,
            )
            subprocess.run([str(exe)], check=True, timeout=20)
