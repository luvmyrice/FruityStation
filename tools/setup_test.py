#!/usr/bin/env python3
"""Test of the setup screen on the PS5: Synthia, the download from Image-Line, the check, the installer, FL Studio.
It uses the test folder of the installer test (/data/fruitystation/prefixes/setup-test). The FL Studio you use is not touched
and comes back at the end.

usage: python3 tools/setup_test.py <PS5 address> [FTP port]         the whole test, step by step
       python3 tools/setup_test.py back <PS5 address> [FTP port]    only put your normal FL Studio back"""
import ftplib, importlib.util, pathlib, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("installer_test", ROOT / "tools/installer_test.py"); it = importlib.util.module_from_spec(spec); spec.loader.exec_module(it)
die, send = it.die, it.send
HOME, SETUP = it.PREFIX + "/drive_c/FruityStation", it.PREFIX + "/drive_c/Setup"

def edit(text, change): return "".join(f"{k} = {change[k]}\n" if (k := l.split(" = ")[0]) in change else l + "\n" for l in text.splitlines())
def put(f, path, data): send.replace(f, path, data)
def gone(f, path):
    if send.exists(f, path): f.delete(path)
def fl_copies(f):
    base = it.PREFIX + "/drive_c/Program Files/Image-Line"; lines = []
    if not send.there(f, base): return []
    f.cwd(base); f.retrlines("LIST", lines.append)
    return [f"{base}/{l.split(None, 8)[8]}" for l in lines if l[:1] == "d" and "FL Studio" in l]
def prepare(f):
    if not send.there(f, it.PREFIX) or send.exists(f, it.PREFIX + "/.copying"): die("the test folder from the installer test is not on the PS5. Run tools/installer_test.py first.")
    now = it.read(f, it.PROFILE)
    if "prefix = setup-test" not in now: it.KEEP.parent.mkdir(parents=True, exist_ok=True); it.KEEP.write_text(now)
    if not it.KEEP.is_file(): die("your normal settings are not saved on this Mac")
    for folder in (HOME, HOME + "/pages", SETUP):
        if not send.there(f, folder): f.mkd(folder)
    print("Sending the setup screen")
    put(f, HOME + "/setup.exe", (ROOT / "setup/setup.exe").read_bytes())
    for p in sorted((ROOT / "setup/pages").glob("*.jpg")): put(f, f"{HOME}/pages/{p.name}", p.read_bytes())
    base = edit(it.KEEP.read_text(), {"prefix": "setup-test"}); put(f, HOME + "/fl-studio.profile", base.encode())
    for n in ("installing", "ended", "next.profile", "then.profile", "setup.log"): gone(f, f"{HOME}/{n}")
    for n in ("installer.exe", "installer.part", "installer.from"): gone(f, f"{SETUP}/{n}")
    for d in fl_copies(f):   # the installer has to bring its own FL64.exe
        if send.exists(f, d + "/FL64.exe"): gone(f, d + "/FL64-before.exe"); f.rename(d + "/FL64.exe", d + "/FL64-before.exe")
    put(f, it.PROFILE, edit(base, {"executable": "C:\\FruityStation\\setup.exe", "working_directory": "C:\\FruityStation", "architecture": "pe64", "cross": "key:enter", "circle": "key:escape"}).encode())
    if "setup.exe" not in it.read(f, it.PROFILE): die("the settings were not changed on the PS5. Close FruityStation and try again.")
def back(ip, port):
    if not it.KEEP.is_file(): die("nothing to put back")
    f = send.connect(ip, port); put(f, it.PROFILE, it.KEEP.read_bytes())
    for d in fl_copies(f):
        if not send.exists(f, d + "/FL64.exe") and send.exists(f, d + "/FL64-before.exe"): f.rename(d + "/FL64-before.exe", d + "/FL64.exe")
    f.quit(); print("Your normal FL Studio opens again from now on.")
def main(a=None):
    a = a or sys.argv[1:]; only = a[:1] == ["back"]; a = a[1:] if only else a
    if not a: sys.exit(__doc__)
    ip = a[0]; port = int(a[1]) if len(a) > 1 else 2121
    try: f = send.connect(ip, port)
    except OSError as e: die(f"no FTP server at {ip} ({e})")
    if only: f.quit(); back(ip, port); return
    it.wait("Close FruityStation on the PS5 if it is open (Options, Close Game).")
    f.quit(); f = send.connect(ip, port); result = "stopped before the end"
    try:
        prepare(f); f.quit()
        it.wait("1. Open FruityStation. Synthia should be there. Choose Download from Image-Line (D-pad and Cross, or the stick).\n"
                "2. When it says Ready to install, choose Start and go through Image-Line's installer (about 5 minutes, it skips files that are already there).\n"
                "3. After Finish, wait. A black screen with a loading circle for half a minute is normal, then Synthia should come back by herself.\n"
                "4. Choose Open FL Studio. See if it opens and plays, then close FruityStation (Options, Close Game).\n"
                "If something gets stuck, take a photo and close FruityStation.")
        f = send.connect(ip, port); log = it.read(f, HOME + "/setup.log") if send.exists(f, HOME + "/setup.log") else ""; f.quit()
        steps = [("the setup screen opened", "page home"), ("the file from Image-Line arrived", "page check"), ("the signature is Image-Line's", "Image-Line's file=1"), ("the installer was started", "start installer"), ("setup came back and found FL Studio", "page done")]
        for name, mark in steps: print(("  yes  " if mark in log else "  NO   ") + name)
        result = "everything worked" if all(m in log for _, m in steps) else "not everything worked, the logs will show why"
    finally:
        print("\nRESULT: " + result)
        try: back(ip, port)
        except (OSError, SystemExit, ftplib.Error) as e: print(f"Your normal FL Studio was not put back ({e}). When the PS5 answers, run:  python3 tools/setup_test.py back {ip}")
        print("Now get the logs and send me the zip:  bash app/get_logs.sh " + ip)
if __name__ == "__main__": main()
