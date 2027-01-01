"""python3 tests/test_all.py  (Linux with gcc for the mock test; clang tools are needed for the delay-load test)"""
import importlib.util, pathlib, shutil, subprocess, sys, tempfile, unittest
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
    def test_session_logic(self):
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); text = (ROOT / "app/fixed-profile.patch").read_text().split("+++ b/native/fruity_session.h\n")[1].split("\ndiff --git")[0]
            (t / "fruity_session.h").write_text("".join(l[1:] + "\n" for l in text.splitlines() if l.startswith("+")))
            subprocess.run(["gcc", "-Wall", "-Werror", "-I", str(t), str(ROOT / "tests/session_test.c"), "-o", str(t / "s")], check=True)
            self.assertEqual(subprocess.run([str(t / "s")], capture_output=True, text=True).stdout, "ok\n")

    def patched_test(self, patch, names, source):
        """Compiles a test against headers that a patch adds."""
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); text = (ROOT / patch).read_text()
            for name in names:
                body = text.split("/" + name + "\n@@", 1)[1].split("\n", 1)[1].split("\ndiff --git", 1)[0]
                (t / name).write_text("".join(l[1:] + "\n" for l in body.split("\n") if l.startswith("+")))
            subprocess.run(["gcc", "-O1", "-w", "-I", str(t), str(ROOT / source), "-o", str(t / "s")], check=True)
            self.assertEqual(subprocess.run([str(t / "s")], capture_output=True, text=True).stdout, "ok\n")

    @unittest.skipUnless(shutil.which("gcc"), "needs gcc")
    def test_wheels(self):
        self.patched_test("app/fixed-profile.patch", ["fruity_radial.h", "fruity_radial_core.h", "fruity_radial_art.h"], "tests/wheels_test.c")

    @unittest.skipUnless(shutil.which("gcc"), "needs gcc")
    def test_keyboard_text(self):
        self.patched_test("app/fixed-profile.patch", ["fruity_text.h"], "tests/text_test.c")

    @unittest.skipUnless(shutil.which("gcc"), "needs gcc")
    def test_see_through_windows(self):
        self.patched_test("runtime/win32u-see-through-windows.patch", ["ps5_compose.h"], "tests/compose_test.c")

    @unittest.skipUnless(shutil.which("gcc"), "needs gcc")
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

    def test_send_to_ps5(self):
        """The whole copy over a server that drops every ninth file, then the refusals."""
        import filecmp; sys.path.insert(0, str(ROOT / "tests")); import ftp_server
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); (t / "ps5/data").mkdir(parents=True); pack = t / "pack"
            for i in range(60):
                f = pack / ["homebrew/FAKE20260/win", "fruitystation/prefixes/fl-studio/drive_c/Program Files/Image-Line/FL Studio 2026", "fruitystation/profiles"][i % 3] / f"d{i % 4}" / f"file {i}.dll"
                f.parent.mkdir(parents=True, exist_ok=True); f.write_bytes(bytes([i]) * (i * 3000))
            srv = ftp_server.start(t / "ps5", 9); port = str(srv.server_address[1])
            run = lambda: subprocess.run([sys.executable, str(ROOT / "app/send_to_ps5.py"), "127.0.0.1", port, "--package", str(pack)], capture_output=True, text=True)
            r = run(); self.assertIn("DONE", r.stdout, r.stderr)
            for f in pack.rglob("*.dll"): self.assertTrue(filecmp.cmp(f, t / "ps5/data" / f.relative_to(pack), shallow=False), f)
            self.assertFalse((t / "ps5/data/fruitystation/.install-in-progress").exists())
            stored = srv.stored; r = run(); self.assertIn("already set up", r.stderr); self.assertEqual(srv.stored, stored)      # never over someone's projects
            (t / "ps5/data/fruitystation/.install-in-progress").write_text("x"); r = run(); self.assertIn("DONE", r.stdout, r.stderr); self.assertLess(srv.stored - stored, 5)   # goes on
            srv.shutdown(); srv.server_close(); self.assertIn("no FTP server", run().stderr)

    def test_clean_test(self):
        """Save, a new install, restore: the first setup comes back byte for byte, and a refusal changes nothing."""
        import os; sys.path.insert(0, str(ROOT / "tests")); import ftp_server
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); home, ps5 = t / "home", t / "ps5"; prefix = ps5 / "data/fruitystation/prefixes/fl-studio"
            song = prefix / "drive_c/users/prospero/Documents/Image-Line/FL Studio/Projects/My song 1/My song 1.flp"
            for f, b in [(song, b"x" * 300000), (ps5 / "data/homebrew/FAKE20260/eboot.bin", b"old"), (home / "FruityStation-Official/a", b"mac"), (home / "Desktop/FruityStation-PS5/a", b"mac")] + \
                    [(prefix / n, n.encode() * 50) for n in ("user.reg", "system.reg", "userdef.reg")]:
                f.parent.mkdir(parents=True, exist_ok=True); f.write_bytes(b)
            tree = lambda: {str(p.relative_to(t)): p.read_bytes() for r in (ps5, home) for p in r.rglob("*") if p.is_file() and "FruityStation-saved" not in str(p) and "-test-" not in str(p)}
            srv = ftp_server.start(ps5); env = dict(os.environ, HOME=str(home)); before = tree()
            run = lambda what: subprocess.run([sys.executable, str(ROOT / "tools/clean_test.py"), what, "127.0.0.1", str(srv.server_address[1])], capture_output=True, text=True, env=env)
            self.assertIn("nothing is saved", run("restore").stderr)
            srv.refuse = "FAKE20260-saved"; self.assertIn("Nothing was changed", run("save").stderr); self.assertEqual(tree(), before); srv.refuse = ""
            r = run("save"); self.assertIn("SAVED", r.stdout, r.stderr); self.assertFalse((ps5 / "data/fruitystation").exists()); self.assertFalse((home / "FruityStation-Official").exists())
            self.assertEqual(sorted(home.glob("FruityStation-saved/backup-*/Image-Line/FL Studio/Projects/My song 1/My song 1.flp"))[-1].read_bytes(), b"x" * 300000)
            self.assertIn("already saved", run("save").stderr)
            for f in (ps5 / "data/fruitystation/new", ps5 / "data/homebrew/FAKE20260/eboot.bin", home / "FruityStation-Official/new"): f.parent.mkdir(parents=True); f.write_bytes(b"new")
            r = run("restore"); self.assertIn("RESTORED", r.stdout, r.stderr); self.assertEqual(tree(), before)
            self.assertTrue(list((ps5 / "data").glob("fruitystation-test-*/new"))); srv.shutdown(); srv.server_close()

    @unittest.skipUnless(shutil.which("gcc"), "needs gcc")
    def test_usb_audio(self):
        """The USB audio engine with a pretend Scarlett."""
        import subprocess, tempfile
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); patch = (ROOT / "app/fixed-profile.patch").read_text().split("+++ b/native/fruity_usb.h\n")[1].split("\ndiff --git")[0]
            (t / "fruity_usb.h").write_text("\n".join(l[1:] for l in patch.splitlines() if l.startswith("+")) + "\n")
            subprocess.run(["cc", "-Wall", "-Wextra", "-Wno-missing-field-initializers", f"-I{t}", str(ROOT / "tests/usb_test.c"), "-o", str(t / "u"), "-lpthread"], check=True)
            self.assertTrue(subprocess.run([str(t / "u")], check=True, capture_output=True, text=True).stdout.endswith("ok\n"))
    def test_crash_report(self):
        """Which sessions count as a crash, and that no name leaves with the report."""
        import subprocess, tempfile
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); text = (ROOT / "app/fixed-profile.patch").read_text(); exe = str(t / "r")
            for h in ("fruity_qr.h", "fruity_report.h"):
                part = text.split(f"+++ b/native/{h}\n")[1].split("\ndiff --git")[0]; (t / h).write_text("\n".join(l[1:] for l in part.splitlines() if l.startswith("+")) + "\n")
            subprocess.run(["cc", "-Wall", "-Wextra", f"-I{t}", str(ROOT / "tests/report_test.c"), "-o", exe], check=True)
            def session(*lines, when=100, n=3, profile="fl-studio"): (t / "logs").mkdir(exist_ok=True); (t / "logs" / f"session-{n}.log").write_text(f"PW_REPORT/1 build=x profile={profile} cycle=0 pid={n} time={when}\n" + "".join(f"REC seq=1 t=1.1 {l}\n" for l in lines))
            def run(): return subprocess.run([exe, "find", str(t / "logs"), str(t)], check=True, capture_output=True, text=True).stdout
            alive = "PW_WINE64 alive tick=158400 sink_calls=1"; memory = "PW_WINE64 memory flexible_free=325632K dmem=1K"; end = "PW_WINE64 session_end reason=wine-exit"
            (t / "usb0").mkdir(); session(alive, end); self.assertEqual(run(), "fine\n")
            session(alive, memory); got = run(); self.assertIn("Closed without saying why | 44 minutes | 318 MB | no error was logged", got); self.assertIn("usb=1", got)
            session("x", when=200, n=4, profile="launcher"); self.assertIn("Closed without", run())                 # the launcher's own log is not a session
            session(alive, end, when=300, n=5); self.assertEqual(run(), "fine\n"); (t / "logs/session-5.log").unlink()
            session(alive, "PW_WINE64 fault signal=0x000000000000000b addr=0x0000000000000010 rip=0x1"); self.assertIn("The app crashed", run()); self.assertIn("signal=0xb addr=0x10", run())
            session(alive, "PW_WINE64 session_end reason=close-timeout"); self.assertIn("FL Studio was stuck", run())
            for f in (t / "usb0").iterdir(): f.unlink()
            session(alive, "WINE 0024:trace:file:open L\"C:\\\\Users\\\\me\\\\Secret Song.flp\"", "WINE 0024:trace:x:y (L\"Secret Song\" 1)", "WINE 0024:warn:win title=Secret Song", "PW_WINE64 pad user=123456789 host=192.168.7.7 at 10.0.0.7:80",
                    "WINE wine: Unhandled page fault on read access to 0000000000000010 at address 0000000140001000 (thread 0024), no debugger"); got = run()
            self.assertIn("FL Studio crashed", got); self.assertIn("Unhandled page fault on read access to 10 at address 140001000 |", got); self.assertIn("issues/new?title=FL+Studio+crashed&body=What+were+you+doing?%0A", got)
            full = next((t / "usb0").glob("FruityStation-report-*.txt")).read_text(); self.assertIn("Unhandled page fault", full)
            for private in ("Secret", "123456789", "192.168", "10.0.0", "Users"): self.assertNotIn(private, full + got)
    def test_asio_test(self):
        """The ASIO helper runs once, and FL Studio's own settings come back after it, on a pretend PS5."""
        import os, subprocess, sys, tempfile; sys.path.insert(0, str(ROOT / "tests")); import ftp_server
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); home = t / "home"; (home / "Desktop").mkdir(parents=True); ps5 = t / "ps5"; prof = ps5 / "data/fruitystation/profiles/fl-studio.profile"; drive = ps5 / "data/fruitystation/prefixes/fl-studio/drive_c"
            prof.parent.mkdir(parents=True); (ps5 / "data/fruitystation/logs").mkdir(); normal = (ROOT / "app/profiles/fl-studio.profile").read_text(); prof.write_text(normal); (drive / "FruityStation").mkdir(parents=True)
            srv = ftp_server.start(ps5); port = str(srv.server_address[1]); env = dict(os.environ, HOME=str(home))
            def run(*a): return subprocess.run([sys.executable, str(ROOT / "tools/asio_test.py"), *a, "127.0.0.1", port], env=env, input="\n" * 9, capture_output=True, text=True)
            self.assertIn("Nothing was changed", run().stderr); self.assertEqual(prof.read_text(), normal)
            dll = drive / "Program Files/Image-Line/FL Studio ASIO/ILWASAPI2ASIO_x64.dll"; dll.parent.mkdir(parents=True); dll.write_bytes(b"MZ")
            for turn in (1, 2): r = run(); self.assertIn("did not run", r.stdout, r.stderr); self.assertIn("executable = C:\\Setup\\asio.exe", prof.read_text()); self.assertEqual((drive / "FruityStation/next.profile").read_text(), normal)
            self.assertTrue((drive / "Setup/asio.exe").read_bytes().startswith(b"MZ")); run("off"); self.assertTrue((drive / "Setup/asio-off").exists()); run(); self.assertFalse((drive / "Setup/asio-off").exists()); srv.shutdown()
    def test_whats_new(self):
        """Every release says what is new in it: the app's page and the release notes name VERSION."""
        number = (ROOT / "VERSION").read_text().strip().split("-")[0]
        self.assertIn(f'{{ "Version", "{number}" }}', (ROOT / "app/fixed-profile.patch").read_text(), "menu_news in fruity_menu.h is about another version"); self.assertIn(number, (ROOT / "docs/release-notes.md").read_text()[:400], "docs/release-notes.md is about another version")
    def test_asio_once(self):
        """The title's own ASIO step: only before FL Studio, only with the driver there, and once."""
        import subprocess, tempfile
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); part = (ROOT / "app/fixed-profile.patch").read_text().split("+++ b/native/fruity_asio.h\n")[1].split("\ndiff --git")[0]
            (t / "fruity_asio.h").write_text("\n".join(l[1:] for l in part.splitlines() if l.startswith("+")) + "\n"); (t / "p/drive_c").mkdir(parents=True)
            subprocess.run(["cc", "-Wall", f"-I{t}", str(ROOT / "tests/asio_test.c"), "-o", str(t / "a")], check=True); self.assertEqual(subprocess.run([str(t / "a"), str(t / "p")], check=True, capture_output=True, text=True).stdout, "ok\n")
            self.assertEqual((t / "p/drive_c/Setup/asio.exe").read_bytes(), (ROOT / "asio/asio.exe").read_bytes())
    def test_menu(self):
        self.patched_test("app/fixed-profile.patch", ["fruity_menu.h", "fruity_menu_art.h", "fruity_qr.h", "fruity_report.h", "fruity_radial_core.h", "fruity_radial_art.h"], "tests/menu_test.c")

class Setup(unittest.TestCase):
    def test_ships_the_real_address(self):
        d = (ROOT / "setup/setup.exe").read_bytes()
        self.assertIn("https://support.image-line.com/redirect/flstudio_win_installer".encode("utf-16le"), d)
        self.assertNotIn("address.txt".encode("utf-16le"), d)   # the rehearsal's own switch
    def test_every_page_has_its_pictures(self):
        import re
        for name, n in re.findall(r'L"(\w+)", (\d)', (ROOT / "setup/pages.h").read_text()):
            self.assertTrue((ROOT / f"setup/pages/{name}.jpg").is_file()); self.assertTrue(n == "0" or (ROOT / f"setup/pages/{name}-on.jpg").is_file())

class FirstStart(unittest.TestCase):
    @unittest.skipUnless(shutil.which("gcc"), "needs gcc")
    def test_prepares_once_and_safely(self):
        with tempfile.TemporaryDirectory() as t:
            t = pathlib.Path(t); body = (ROOT / "app/fixed-profile.patch").read_text().split("+++ b/native/fruity_prepare.h\n")[1].split("\ndiff --git")[0]
            (t / "fruity_prepare.h").write_text("".join(l[1:] + "\n" for l in body.splitlines() if l.startswith("+")))
            subprocess.run(["gcc", "-Wall", "-Werror", "-I", str(t), str(ROOT / "tests/prepare_test.c"), "-o", str(t / "p")], check=True)
            own = t / "app/fruity"; (own / "bottle/drive_c").mkdir(parents=True); reg = b'WINE\n"MachineGuid"="fa987a6b-b623-4930-8517-82ce131087b5"\nend\n'; big = b"x" * 3000000
            (own / "bottle/system.reg").write_bytes(reg); (own / "bottle/drive_c/a b.dll").write_bytes(big); (own / "setup.profile").write_text("setup"); (own / "profiles.lst").write_text("fl-studio.profile")
            (own / "bottle.lst").write_text(f"D drive_c\nF {len(big)} drive_c/a b.dll\nF {len(reg)} system.reg\nEND 2 {len(big) + len(reg)}\n")
            run = lambda *a: subprocess.run([str(t / "p"), *map(str, a)], capture_output=True, text=True); d = t / "data"
            self.assertEqual(run(t / "app", d, 1000000).returncode, 9)                       # switched off in the middle
            self.assertFalse((d / "profiles").exists() or (d / "prefixes/fl-studio").exists())
            self.assertIn("result=1", run(t / "app", d).stdout); made = d / "prefixes/fl-studio"
            now = (made / "system.reg").read_bytes(); self.assertEqual(len(now), len(reg)); self.assertNotEqual(now, reg); self.assertEqual((made / "drive_c/a b.dll").read_bytes(), big)
            self.assertIn("result=0", run(t / "app", d).stdout)
            (own / "bottle/drive_c/a b.dll").write_bytes(big[:-1]); self.assertIn("result=-3", run(t / "app", t / "data2").stdout)   # a damaged package

if __name__ == "__main__": unittest.main()
