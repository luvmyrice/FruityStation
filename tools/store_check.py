#!/usr/bin/env python3
"""Last look before a release: builds the store's zip, unpacks it again, and puts exactly that app on your PS5, over the one
that is there. Your projects, license and settings are in another folder and are not touched.

usage: python3 tools/store_check.py <PS5 address> [FTP port]"""
import importlib.util, pathlib, subprocess, sys, tempfile, zipfile
ROOT = pathlib.Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("send_to_ps5", ROOT / "app/send_to_ps5.py"); send = importlib.util.module_from_spec(spec); spec.loader.exec_module(send); die = send.die
APP, TITLE = "/data/homebrew/FAKE20260", "FAKE20260"
def main(a=None):
    a = a or sys.argv[1:]
    if not a: sys.exit(__doc__)
    ip, port = a[0], int(a[1]) if len(a) > 1 else 2121
    try: f = send.connect(ip, port)
    except OSError as e: die(f"no FTP server at {ip} ({e})")
    if not send.there(f, APP): die(f"{APP} is not on the PS5")
    f.quit()
    with tempfile.TemporaryDirectory() as t:
        t = pathlib.Path(t); z = t / (TITLE + ".zip"); print("1/3 Building and packing the store app (a few minutes)")
        if subprocess.run([sys.executable, str(ROOT / "app/make_app.py"), "--store", "--replace", "--out", str(pathlib.Path.home() / "Desktop/FruityStation-Store"), "--zip", str(z)]).returncode: die("the app could not be built")
        print("2/3 Unpacking it again, as the store does")
        with zipfile.ZipFile(z) as h: h.extractall(t / "x")
        app = t / "x" / TITLE; work, small, folders = [], [], []
        for p in [app] + sorted(app.rglob("*")):
            rel = p.relative_to(app).as_posix(); to = APP if p == app else f"{APP}/{rel}"
            if p.is_dir(): folders.append(to)
            elif (rel.startswith("win/") and not rel.endswith("win32u.prx")) or (rel.startswith("fruity/bottle/") and "/FruityStation/" not in rel): work.append((p, to))
            else: small.append((p, to))
        try: input("\nClose FruityStation on the PS5 if it is open (Options, Close Game). Then press Return here: ")
        except EOFError: pass
        print("3/3 Sending it"); send.transfer(send.connect(ip, port), ip, port, work, folders, False)
        f = send.connect(ip, port)
        for p, to in small:   # the parts that change between versions: always sent
            send.replace(f, to, p.read_bytes())
            try: f.voidcmd(f"SITE CHMOD 777 {to}")
            except send.ftplib.error_perm: pass
        f.quit()
    print("DONE. Restart the PS5 and jailbreak it again, so that it notices the new picture and version. Then look:\n"
          "  1. Is Synthia behind FruityStation on the home screen?\n  2. Does FruityStation open your FL Studio as always, with your license?\n  3. Does the welcome screen say the new version?")
if __name__ == "__main__": main()
