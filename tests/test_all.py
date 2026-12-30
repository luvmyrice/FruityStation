"""python3 tests/test_all.py  (Linux with gcc for the mock test; clang tools are needed for the delay-load test)"""
import importlib.util, pathlib, shutil, subprocess, tempfile, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("inspect_fl", ROOT / "tools/inspect_fl.py")
fl = importlib.util.module_from_spec(spec); spec.loader.exec_module(fl)

class Tests(unittest.TestCase):
    def test_probe_imports(self):
        r = fl.scan(ROOT / "probe")
        self.assertEqual(sorted(r["needs"]), ["advapi32.dll", "gdi32.dll", "kernel32.dll", "user32.dll", "winmm.dll"])
        self.assertIn("child process", r["watch"])
        self.assertEqual(r["files"]["fruitystation-probe.exe"]["arch"], "x64")
    def test_bad_files(self):
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); good = (ROOT / "probe/fruitystation-probe.exe").read_bytes()
            (t / "a.dll").write_bytes(b"MZ"); (t / "b.dll").write_bytes(b""); (t / "c.exe").write_bytes(good[:700])
            self.assertEqual(len(fl.scan(t)["skipped"]), 3)
    @unittest.skipUnless(all(map(shutil.which, ("clang", "lld-link", "llvm-dlltool"))), "needs clang and lld")
    def test_delay_loaded(self):
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); run = lambda *a: subprocess.run(a, cwd=t, check=True)
            (t / "s.def").write_text("LIBRARY shell32.dll\nEXPORTS\nShellExecuteW\n")
            (t / "d.c").write_text("__declspec(dllimport) int ShellExecuteW(void); void *__delayLoadHelper2(void *a, void *b) { return a ? b : 0; } int entry(void) { return ShellExecuteW(); }")
            run("llvm-dlltool", "-m", "i386:x86-64", "-d", "s.def", "-l", "s.lib")
            run("clang", "--target=x86_64-pc-windows-msvc", "-c", "d.c", "-o", "d.obj")
            run("lld-link", "/nologo", "/entry:entry", "/subsystem:windows", "/nodefaultlib", "/delayload:shell32.dll", "/out:d.exe", "d.obj", "s.lib")
            self.assertEqual(fl.scan(t)["files"]["d.exe"]["imports"], {"shell32.dll": ["ShellExecuteW"]})
    @unittest.skipUnless(shutil.which("gcc"), "needs gcc")
    def test_probe_logic(self):
        with tempfile.TemporaryDirectory() as t:
            exe = pathlib.Path(t) / "mock"
            built = subprocess.run(["gcc", "-std=gnu11", "-w", "-fshort-wchar", "-pthread", str(ROOT / "tests/host_mock.c"), "-o", str(exe)])
            if built.returncode: self.skipTest("the mock builds on x86-64 Linux only")
            out = subprocess.run([str(exe)], capture_output=True, text=True, timeout=120).stdout
            for want in ("FILE  write and reopen: ok", "REG   HKCU round trip: ok", "750 of 750 blocks, 0 gaps", "refused (error 50)", "DONE", "peak=-6000..6000"):
                self.assertIn(want, out)
    @unittest.skipUnless(shutil.which("gcc"), "needs gcc")
    def test_setup_logic(self):
        with tempfile.TemporaryDirectory() as t:
            exe = pathlib.Path(t) / "mock"
            if subprocess.run(["gcc", "-std=gnu11", "-w", "-fshort-wchar", str(ROOT / "tests/setup_mock.c"), "-o", str(exe)]).returncode:
                self.skipTest("the mock builds on x86-64 Linux only")
            good = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(good.returncode, 0); self.assertIn("Shared DLLs=Z:\\Imp ort\\FL Studio 2026\\Shared", good.stdout)
            self.assertIn("not here, skipped", good.stdout)
            self.assertEqual(subprocess.run([str(exe), "x"], capture_output=True).returncode, 1)
if __name__ == "__main__": unittest.main()
