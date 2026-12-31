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
            for want in ("FILE  write and reopen: ok", "REG   HKCU round trip: ok", "128 frames x4: ok", "refused (error 50)", "DONE", "peak=-6000..6000"):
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
            self.assertIn("Z:\\Imp ort\\fruitystation-fonts\\arialbd.ttf -> C:\\windows\\Fonts\\arialbd.ttf", good.stdout)
            self.assertIn("verdanab.ttf : already there", good.stdout)
            self.assertEqual(subprocess.run([str(exe), "x"], capture_output=True).returncode, 1)
    def test_radial_logic(self):
        """The radial menu program against a scripted Windows: controller, keyboard, layout file, other programs in front."""
        with tempfile.TemporaryDirectory() as t:
            exe = pathlib.Path(t) / "mock"
            if subprocess.run(["gcc", "-std=gnu11", "-w", "-fshort-wchar", "-fno-math-errno", str(ROOT / "tests/radial_mock.c"), "-o", str(exe)]).returncode:
                self.skipTest("the mock builds on x86-64 Linux only")
            run = lambda m: subprocess.run([str(exe), m], capture_output=True, text=True).stdout
            a = run("0")
            for line in ("SEND  Mixer = F9\n", "opened: TMixer", "SEND  Save = Ctrl+S", "t260 kept=0", "controller disconnected", "EXIT 0", "SEND  Draw = P\nt610 KEY 12 up\n      Alt was still down"): self.assertIn(line, a)
            self.assertEqual([l[6:] for l in a.split("\n") if l.startswith("SEND")], ["Mixer = F9", "Save = Ctrl+S", "Draw = P", "Select = E", "Draw = P", "Delete = D"])   # cancelled wheels send nothing
            self.assertIn("moved 1027,450", a)                                # a stick that aimed moves the pointer only after it is centred
            self.assertEqual(sorted([l.split(" ", 1)[1].replace("down", "up") for l in a.split("\n") if " KEY " in l and "down" in l] + ["KEY 12 up"]),
                             sorted(l.split(" ", 1)[1] for l in a.split("\n") if " KEY " in l and "up" in l))
            self.assertIn("SEND  Mixer = F9", run("1")); self.assertIn("SEND  Undo = Ctrl+Z", run("2")); self.assertIn("not understood", run("3"))
    def test_make_app(self):
        """The assembler with a small stand-in kit, FL Studio folder and signature fix."""
        import hashlib, subprocess, sys, zipfile
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); app = t / "p/app"
            shutil.copytree(ROOT / "app", app, ignore=shutil.ignore_patterns("__pycache__"))
            for d in ("import/fruitystation-fonts", "runtime"): shutil.copytree(ROOT / d, t / "p" / d)
            (t / "p/probe").mkdir(); shutil.copy(ROOT / "probe/fruitystation-probe.exe", t / "p/probe")
            w, b = "k/playden-kit/runtime/wine-wow64/x/", "k/playden-kit/template/bottle/"
            head = "WINE REGISTRY Version 2\n\n#arch=win64\n"
            files = {w + "lib/wine/x86_64-unix/ntdll.prx": "x", w + "share/wine/nls/locale.nls": "x", b + "system.reg": head, b + "user.reg": head,
                     b + "dosdevices/.pw-symlinks": "c:\t../drive_c\n", b + "drive_c/windows/Fonts/arial.ttf": "kit",
                     "k/playden-kit/titles/any/win/mesa-zink/a": "x", "k/LICENSES/GPL-3.0.txt": "x", "k/SOURCES.md": "x"}
            for a, s in (("x86_64", "system32"), ("i386", "syswow64")):
                files[w + f"lib/wine/{a}-windows/crypt32.dll"] = files[b + f"drive_c/windows/{s}/crypt32.dll"] = "old"
            with zipfile.ZipFile(t / "kit.zip", "w") as z: [z.writestr(n, v) for n, v in files.items()]
            env = app / "versions.env"; text = env.read_text().split("KIT_SHA256=")[0]
            env.write_text(text + "KIT_SHA256=" + hashlib.sha256((t / "kit.zip").read_bytes()).hexdigest() + "\n")
            fix = {a + "-windows/crypt32.dll": b"MZ" + bytes(62) + b"Wine builtin DLL" + a.encode() for a in ("x86_64", "i386")}
            def pack(name, extra=b""):
                with zipfile.ZipFile(t / name, "w") as z:
                    for n, v in fix.items(): z.writestr(n, v + extra)
                    z.writestr("SHA256SUMS", "".join(f"{hashlib.sha256(v).hexdigest()}  {n}\n" for n, v in fix.items()))
            pack("fix.zip"); pack("bad.zip", b"changed")
            imp = t / "imp"; (imp / "FL Studio 2027").mkdir(parents=True); (imp / "FL Studio 2027/FL64.exe").write_text("x")
            (imp / "fruitystation-paths.txt").write_text("M|Shared|FL Studio 2027\\Shared\nW|Root|\nU|Shared|FL Studio 2027\\Shared\n")
            def run(fixname, *more):
                return subprocess.run([sys.executable, app / "make_app.py", "--kit", t / "kit.zip", "--crypt32", t / fixname,
                                       "--import", imp, "--out", t / "out", *more], capture_output=True, text=True)
            self.assertIn("does not match", run("bad.zip").stderr); self.assertFalse((t / "out").exists())
            r = run("fix.zip"); self.assertIn("RESULT: ok", r.stdout, r.stderr)
            self.assertIn("already exists", run("fix.zip").stderr)
            names = [str(p.relative_to(t / "out")) for p in (t / "out").rglob("*")]   # macOS ignores upper and lower case
            self.assertEqual(len(names), len({n.casefold() for n in names}))
            self.assertEqual(run("fix.zip", "--replace").returncode, 0)
            prefix = t / "out/fruitystation/prefixes/fl-studio"; wine = t / "out/homebrew/FAKE20260/win/wine/lib/wine"
            for p, a in ((wine / "x86_64-windows", "x86_64"), (wine / "i386-windows", "i386"),
                         (prefix / "drive_c/windows/system32", "x86_64"), (prefix / "drive_c/windows/syswow64", "i386")):
                self.assertTrue((p / "crypt32.dll").read_bytes().endswith(a.encode()))
            reg = (prefix / "system.reg").read_text()
            self.assertIn('[Software\\\\Image-Line\\\\Shared\\\\Paths] ', reg)
            self.assertIn('"Shared"="C:\\\\Program Files\\\\Image-Line\\\\FL Studio 2027\\\\Shared"\n', reg)
            self.assertIn('[Software\\\\Wow6432Node\\\\Image-Line', reg)
            self.assertIn("Image-Line", (prefix / "user.reg").read_text())
            profile = (t / "out/fruitystation/profiles/fl-studio.profile").read_text()
            self.assertEqual(profile.count("Image-Line\\FL Studio 2027"), 2); self.assertNotIn("2026\\", profile)
            self.assertEqual((prefix / "drive_c/windows/Fonts/arial.ttf").read_text(), "kit")
            self.assertTrue((prefix / "drive_c/windows/Fonts/verdana.ttf").is_file())
            self.assertTrue((t / "out/homebrew/FAKE20260/eboot.bin").stat().st_mode & 0o111)

if __name__ == "__main__": unittest.main()
