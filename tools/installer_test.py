#!/usr/bin/env python3
"""Test: does Image-Line's own FL Studio installer run on the PS5? It uses a separate, empty Windows folder there
(/data/fruitystation/prefixes/setup-test), so the FL Studio you use is not touched. Close FruityStation before each step.

usage: python3 tools/installer_test.py all   <PS5 address> "<FL Studio Windows installer.exe>"   the whole test, step by step; ends with your normal FL Studio back
or one step at a time:
       python3 tools/installer_test.py start <PS5 address> "<FL Studio Windows installer.exe>"   next start of the app runs the installer
       python3 tools/installer_test.py run   <PS5 address>                                       next start runs the FL Studio it installed
       python3 tools/installer_test.py back  <PS5 address>                                       next start is your normal FL Studio again
Add an FTP port after the address if it is not 2121."""
import ftplib, importlib.util, io, os, pathlib, shutil, struct, sys, tempfile, zipfile
ROOT = pathlib.Path(__file__).resolve().parent.parent
def load(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / "app" / (name + ".py")); m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m); return m
make_app, send = load("make_app"), load("send_to_ps5"); die = make_app.die
PROFILE, PREFIX = "/data/fruitystation/profiles/fl-studio.profile", "/data/fruitystation/prefixes/setup-test"
KEEP = pathlib.Path.home() / "Desktop/FruityStation-installer-test/fl-studio.profile"

def machine(exe):
    """pe32 or pe64, from the program's own header."""
    d = exe.read_bytes()[:4096]
    if d[:2] != b"MZ": die("that is not a Windows installer. The Mac .dmg will not work.")
    at = struct.unpack_from("<I", d, 60)[0]
    kind = struct.unpack_from("<H", d, at + 4)[0] if d[at:at + 4] == b"PE\0\0" else 0
    return {0x14C: "pe32", 0x8664: "pe64"}.get(kind) or die("that Windows program has an unknown type")
def read(f, path):
    b = io.BytesIO(); f.retrbinary(f"RETR {path}", b.write); return b.getvalue().decode()
def profile(f, exe, arch):
    """The normal profile with another program and Windows folder. The normal one is kept on the Mac first."""
    now = read(f, PROFILE)
    if "prefix = setup-test" not in now: KEEP.parent.mkdir(parents=True, exist_ok=True); KEEP.write_text(now)
    if not KEEP.is_file(): die("the normal settings are not saved on this Mac")
    out = []
    for line in KEEP.read_text().splitlines():
        key = line.split(" = ")[0]
        new = {"executable": exe, "working_directory": exe.rsplit("\\", 1)[0], "prefix": "setup-test", "architecture": arch}.get(key)
        out.append(f"{key} = {new}" if new else line)
    f.storbinary(f"STOR {PROFILE}", io.BytesIO(("\n".join(out) + "\n").encode()))
    if "prefix = setup-test" not in read(f, PROFILE): die("the settings were not changed on the PS5. Close FruityStation and try again.")

def wait(text):
    print("\n" + text)
    try: input("Then press Return here: ")
    except EOFError: pass
def every_step(ip, port, exe):
    """start, a look at what was installed, run, and always back."""
    again = [ip, str(port)]; f = send.connect(ip, port); done = send.there(f, PREFIX) and not send.exists(f, PREFIX + "/.copying"); f.quit()
    found = "the installer did not finish"
    try:
        wait("Close FruityStation on the PS5 if it is open (Options, Close Game).")
        if done: print("The test folder is already on the PS5, so it is used again."); profile(send.connect(ip, port), "C:\\Setup\\installer.exe", machine(exe))
        else: main(["start", *again, str(exe)])
        wait("1. Open FruityStation on the PS5 and press Start. FL Studio's installer should open.\n2. Go through it. Keep the default folders, and untick starting FL Studio at the end.\n3. When it finishes, or if it gets stuck, close FruityStation (Options, Close Game).")
        main(["run", *again]); found = "the installer works, FL Studio was installed on the PS5"
        wait("FL Studio was installed! Open FruityStation again: this time it starts that new copy, in trial mode.\nSee if it opens and plays, then close FruityStation.")
    finally:
        print("\nRESULT: " + found)
        try: main(["back", *again])
        except (OSError, SystemExit) as e: print(f"Your normal FL Studio was not put back ({e}). Run this when the PS5 answers:  python3 tools/installer_test.py back {ip}")
        print("Now get the logs and send me the zip:  bash app/get_logs.sh " + ip)
def main(a=None):
    a = a or sys.argv[1:]
    if len(a) < 2 or a[0] not in ("all", "start", "run", "back"): sys.exit(__doc__)
    ip = a[1]; port = int(a[2]) if len(a) > 2 and a[2].isdigit() else 2121; rest = [x for x in a[2:] if not x.isdigit()]
    try: f = send.connect(ip, port)
    except OSError as e: die(f"no FTP server at {ip} ({e})")
    if not send.exists(f, PROFILE): die("FruityStation is not installed on this PS5 yet")
    if a[0] == "all":
        f.quit(); exe = pathlib.Path(rest[0]).expanduser() if rest else die("give the FL Studio Windows installer as well")
        if not exe.is_file(): die(f"{exe} was not found")
        machine(exe); every_step(ip, port, exe); return
    if a[0] == "back":
        if not KEEP.is_file(): die("nothing to put back")
        f.storbinary(f"STOR {PROFILE}", io.BytesIO(KEEP.read_bytes())); f.quit()
        print("DONE. FruityStation opens your normal FL Studio again. The test folder is still on the PS5."); return
    if a[0] == "run":
        base = f"{PREFIX}/drive_c/Program Files/Image-Line"
        if not send.there(f, base): die("the installer left no Image-Line folder.")
        lines = []; f.cwd(base); f.retrlines("LIST", lines.append)
        names = [l.split(None, 8)[8] for l in lines if l[0] == "d" and len(l.split(None, 8)) == 9]
        fl = [n for n in sorted(names) if send.exists(f, f"{base}/{n}/FL64.exe")]
        if not fl: die("there is no FL64.exe in it.")
        profile(f, f"C:\\Program Files\\Image-Line\\{fl[-1]}\\FL64.exe", "pe64"); f.quit()
        print(f"DONE. The next start opens the {fl[-1]} that was installed on the PS5."); return
    if not rest: die("give the FL Studio Windows installer as well")
    exe = pathlib.Path(rest[0]).expanduser(); arch = machine(exe) if exe.is_file() else die(f"{exe} was not found")
    if send.there(f, PREFIX) and not send.exists(f, PREFIX + "/.copying"): die("the test folder is already on the PS5. Rename or delete /data/fruitystation/prefixes/setup-test for a new test.")
    kit = make_app.get_kit(None); fix = make_app.find_crypt32(None) or die("the crypt32 module is missing"); fix = make_app.read_crypt32(fix)
    with tempfile.TemporaryDirectory() as t:
        t = pathlib.Path(t); print("Preparing an empty Windows folder")
        with zipfile.ZipFile(kit) as z: z.extractall(t, [n for n in z.namelist() if "/template/bottle/" in n and ".." not in n])
        bottle = next(t.glob("*/playden-kit/template/bottle")); win = bottle / "drive_c/windows"
        for d, sub in (("x86_64-windows", "system32"), ("i386-windows", "syswow64")): (win / sub / "crypt32.dll").write_bytes(fix[d])
        for ttf in (ROOT / "import/fruitystation-fonts").glob("*.ttf"):
            if not (win / "Fonts" / ttf.name).exists(): shutil.copy(ttf, win / "Fonts")
        make_app.own_machine_id(bottle); (bottle / "drive_c/Setup").mkdir(); shutil.copy(exe, bottle / "drive_c/Setup/installer.exe")
        folders, work = [], []
        for root, dirs, files in os.walk(bottle):
            rel = pathlib.Path(root).relative_to(bottle).as_posix(); base = PREFIX if rel == "." else f"{PREFIX}/{rel}"
            folders.append(base); work += [(pathlib.Path(root) / n, f"{base}/{n}") for n in files]
        if not send.there(f, PREFIX): f.mkd(PREFIX)
        f.storbinary(f"STOR {PREFIX}/.copying", io.BytesIO(b"1")); send.transfer(f, ip, port, work, folders, False)
    f = send.connect(ip, port); f.delete(PREFIX + "/.copying")
    profile(f, "C:\\Setup\\installer.exe", arch); f.quit()
    print(f"DONE ({arch}). Open FruityStation on the PS5: press Start, and FL Studio's installer should be there.")
if __name__ == "__main__": main()
