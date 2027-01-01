#!/usr/bin/env python3
"""The whole thing without a computer, as someone gets it from a store: the PS5 makes its own Windows folder, Synthia
downloads FL Studio, and it opens. The computer only delivers the app and puts your setup aside for the test.

usage: python3 tools/first_start_test.py <PS5 address> [FTP port]         the whole test, step by step
       python3 tools/first_start_test.py back <PS5 address> [FTP port]    only put your own FruityStation back

Your /data/fruitystation is renamed to /data/fruitystation-mine and back. Nothing is deleted."""
import ftplib, importlib.util, pathlib, subprocess, sys, time
ROOT = pathlib.Path(__file__).resolve().parent.parent
def load(name, folder):
    spec = importlib.util.spec_from_file_location(name, ROOT / folder / (name + ".py")); m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m); return m
send = load("send_to_ps5", "app"); die = send.die
STORE = pathlib.Path.home() / "Desktop/FruityStation-Store"
APP, DATA, MINE = "/data/homebrew/FAKE20260", "/data/fruitystation", "/data/fruitystation-mine"
SETUP_LOG = DATA + "/prefixes/fl-studio/drive_c/FruityStation/setup.log"

def wait(text):
    print("\n" + text)
    try: input("Then press Return here: ")
    except EOFError: pass
def text(f, path):
    got = []
    if not send.exists(f, path): return ""
    f.retrbinary(f"RETR {path}", got.append)
    return b"".join(got).decode("utf-8", "replace")
def back(ip, port):
    f = send.connect(ip, port)
    if not send.there(f, MINE): f.quit(); print("Your own FruityStation is in its normal place."); return
    if send.there(f, DATA):
        kept = DATA + time.strftime("-first-start-%H%M%S")
        try: f.rename(DATA, kept)
        except ftplib.error_perm: die("the test folder could not be moved. Close FruityStation on the PS5 (Options, Close Game), then run:  python3 tools/first_start_test.py back " + ip)
        print("The test setup was kept as " + kept)
    f.rename(MINE, DATA); f.quit(); print("Your own FruityStation is back, with your projects and license.")
def main(a=None):
    a = a or sys.argv[1:]; only = a[:1] == ["back"]; a = a[1:] if only else a
    if not a: sys.exit(__doc__)
    ip, port = a[0], int(a[1]) if len(a) > 1 else 2121
    try: f = send.connect(ip, port)
    except OSError as e: die(f"no FTP server at {ip} ({e})")
    if only: f.quit(); back(ip, port); return
    if send.there(f, MINE): die("a test is already running. To put your own FruityStation back:  python3 tools/first_start_test.py back " + ip)
    for path in (APP, DATA): send.there(f, path) or die(f"{path} is not on the PS5")
    f.quit()
    print("1/3 Building the app that needs no computer")
    if subprocess.run([sys.executable, str(ROOT / "app/make_app.py"), "--store", "--replace", "--out", str(STORE)]).returncode: die("the app could not be built. Nothing was changed on the PS5.")
    wait("Close FruityStation on the PS5 if it is open (Options, Close Game).")
    sent = subprocess.run(["bash", str(ROOT / "app/update_ps5.sh"), ip, str(port)], stdout=subprocess.PIPE, text=True); print(sent.stdout.replace("DONE. Open FruityStation on the PS5.\n", "Don't open FruityStation yet."))
    if sent.returncode: die("the app itself was not sent. Nothing else was changed.")
    print("2/3 Sending the new part of the app (about 0.5 GB)")
    own = STORE / "homebrew/FAKE20260/fruity"; work, folders = [], []
    for p in [own] + sorted(own.rglob("*")):
        to = f"{APP}/fruity" + ("" if p == own else "/" + p.relative_to(own).as_posix())
        if p.is_dir(): folders.append(to)
        else: work.append((p, to))
    f = send.connect(ip, port)
    if send.there(f, APP + "/fruity"):   # small files of an earlier build can have the same size
        for n in ("bottle.lst", "setup.profile", "bottle/drive_c/FruityStation/setup.exe", "bottle/drive_c/FruityStation/fl-studio.profile"):
            if send.exists(f, f"{APP}/fruity/{n}"): f.delete(f"{APP}/fruity/{n}")
    send.transfer(f, ip, port, work, folders, False)
    print("3/3 Putting your own FruityStation aside"); f = send.connect(ip, port)
    try: f.rename(DATA, MINE)
    except ftplib.error_perm as e: die(f"the PS5 would not rename {DATA} ({e}). Close FruityStation and run this again. Nothing was changed.")
    f.quit(); result = "stopped before the end"
    try:
        wait("Now your PS5 is like one that never had FruityStation's data. Leave the computer alone and:\n"
             "1. Open FruityStation. Synthia should say \"Setting things up\" with a bar that fills, then \"Hey, I'm Synthia\".\n"
             "2. Choose Download from Image-Line, then Start, and go through the installer. This time it is a full install: about 20 minutes.\n"
             "3. After Finish, wait about half a minute for Synthia, choose Open FL Studio. It loads twice this first time. Press Start and play something (it is the trial).\n"
             "   Press F10, Audio: is FL Studio ASIO in the list, and is it already chosen?\n"
             "4. Close FruityStation (Options, Close Game).\n"
             "If something gets stuck, take a photo and close FruityStation.")
        f = send.connect(ip, port); log = text(f, SETUP_LOG)
        steps = [("the PS5 made its own Windows folder", send.exists(f, DATA + "/prefixes/fl-studio/system.reg") and send.exists(f, DATA + "/profiles/fl-studio.profile")),
                 ("the setup screen opened", "page home" in log), ("the file from Image-Line arrived", "page check" in log), ("it is really Image-Line's", "Image-Line's file=1" in log),
                 ("the installer was started", "start installer" in log), ("setup came back and found FL Studio", "page done" in log),
                 ("FL Studio's ASIO driver was registered", "RESULT: registered" in text(f, DATA + "/prefixes/fl-studio/drive_c/FruityStation/asio.log"))]
        f.quit()
        for name, ok in steps: print(("  yes  " if ok else "  NO   ") + name)
        result = "everything worked, without a computer" if all(ok for _, ok in steps) else "not everything worked, the logs will show why"
        print("\nGetting the logs"); subprocess.run(["bash", str(ROOT / "app/get_logs.sh"), ip, str(port)], stdout=subprocess.DEVNULL)
        zips = sorted((pathlib.Path.home() / "Desktop/FruityStation-PS5-Logs").glob("*.zip")); print(f"Send me this file: {zips[-1]}" if zips else "The logs could not be read.")
    finally:
        print("\nRESULT: " + result)
        try: back(ip, port)
        except (OSError, ftplib.Error) as e: print(f"Your own FruityStation was not put back ({e}). When the PS5 answers, run:  python3 tools/first_start_test.py back {ip}")
if __name__ == "__main__": main()
