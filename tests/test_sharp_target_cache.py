from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class SharpTargetCacheTests(unittest.TestCase):
    def test_sharp_target_reuse_and_invalidation(self):
        if not (shutil.which("c++") and shutil.which("sdl2-config")):
            self.skipTest("C++ and SDL required")
        with tempfile.TemporaryDirectory(prefix="fulldex-sharp-cache-") as folder:
            exe = Path(folder) / "sharp_cache"
            flags = subprocess.check_output(["sdl2-config", "--cflags", "--libs"], text=True).split()
            subprocess.run(
                [
                    "c++", "-O1", "-std=c++17",
                    "-I" + str(ROOT / "frontend"),
                    str(ROOT / "tests/test_sharp_target_cache.cpp"),
                    "-o", str(exe),
                ] + flags,
                check=True,
            )
            subprocess.run([str(exe)], check=True, timeout=20)
