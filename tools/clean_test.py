#!/usr/bin/env python3
"""Puts your working FruityStation aside, so that a first-time install can be tested, and brings it back.

usage: python3 tools/clean_test.py save <PS5 address> [FTP port]
       python3 tools/clean_test.py restore <PS5 address> [FTP port]

save copies your projects and settings to the Mac, then renames the folders on the PS5 and the Mac.
restore renames them back, and keeps the test install under another name. Nothing is ever deleted."""
import ftplib, json, pathlib, sys, time
HOME = pathlib.Path.home(); KEEP = HOME / "FruityStation-saved"; NOTE = KEEP / "saved.json"
PS5 = [("/data/fruitystation", "/data/fruitystation-saved"), ("/data/homebrew/FAKE20260", "/data/FAKE20260-saved")]
MAC = ["FruityStation-Official", "Desktop/FruityStation-Import", "Desktop/FruityStation-PS5"]
USER = "/data/fruitystation/prefixes/fl-studio"

def die(t): sys.exit("STOP: " + t)
def there(f, p):
    try: f.cwd(p); f.cwd("/"); return True
    except ftplib.error_perm: return False
def listing(f, path):
    lines = []; f.cwd(path); f.retrlines("LIST", lines.append)
    for l in lines:
        part = l.split(None, 8)
        if len(part) == 9 and l[0] in "d-" and part[8] not in (".", ".."): yield l[0] == "d", part[8], int(part[4])
def fetch(f, path, to, total):
    to.mkdir(parents=True, exist_ok=True)
    for folder, name, size in list(listing(f, path)):
        if "/" in name: continue
        if folder: fetch(f, f"{path}/{name}", to / name, total); continue
        with open(to / name, "wb") as h: f.retrbinary(f"RETR {path}/{name}", h.write, 1 << 18)
        if (to / name).stat().st_size != size: die(f"{name} was not copied completely. Nothing was moved. Run this again.")
        total[0] += 1; total[1] += size; print(f"\r  {total[0]} files, {total[1] / 1e6:.0f} MB   ", end="", flush=True)
def swap(f, pairs):
    """Renames every pair, or none."""
    done = []
    for a, b in pairs:
        try: f.rename(a, b); done.append((a, b))
        except ftplib.all_errors as e:
            for x, y in reversed(done): f.rename(y, x)
            die(f"the PS5 would not rename {a} ({e}). Close FruityStation on the PS5 and run this again. Nothing was changed.")

def save(f):
    if NOTE.exists(): die(f"a setup is already saved in {KEEP}. Run restore first.")
    for a, b in PS5:
        if not there(f, a): die(f"{a} is not on the PS5")
        if there(f, b): die(f"{b} is already on the PS5")
    KEEP.mkdir(exist_ok=True); copy = KEEP / time.strftime("backup-%Y-%m-%d-%H%M%S")
    print("1/3 Copying your projects and settings to the Mac"); total = [0, 0]
    docs = f"{USER}/drive_c/users/prospero/Documents/Image-Line"
    if there(f, docs): fetch(f, docs, copy / "Image-Line", total); print()
    else: print("  no Image-Line folder in Documents. It stays on the PS5 with everything else.")
    copy.mkdir(exist_ok=True)
    for n in ("user.reg", "system.reg", "userdef.reg"):   # settings and your license: keep these private
        with open(copy / n, "wb") as h: f.retrbinary(f"RETR {USER}/{n}", h.write)
        if (copy / n).stat().st_size < 100: die(f"{n} was not copied. Nothing was moved.")
    print("2/3 Moving the PS5 folders aside"); swap(f, PS5)
    print("3/3 Moving the Mac folders aside"); moved = []
    NOTE.write_text(json.dumps({"mac": moved}))
    for rel in MAC:
        if (HOME / rel).exists(): (HOME / rel).rename(KEEP / pathlib.Path(rel).name); moved.append(rel); NOTE.write_text(json.dumps({"mac": moved}))
    print(f"\nSAVED. Backup on the Mac: {copy}")
    print("It holds your license, so keep it private. Your working setup is still on the PS5 under another name.")
    print("Now restart the PS5 and jailbreak it again, so that it lets go of the old app folder.")

def restore(f):
    if not NOTE.exists(): die(f"nothing is saved in {KEEP}")
    for a, b in PS5:
        if not there(f, b): die(f"{b} is not on the PS5")
    tag = time.strftime("-test-%H%M%S")
    swap(f, [(a, b.replace("-saved", tag)) for a, b in PS5 if there(f, a)] + [(b, a) for a, b in PS5])
    for rel in json.loads(NOTE.read_text())["mac"]:
        now = HOME / rel; old = KEEP / now.name
        if not old.exists(): continue
        if now.exists(): now.rename(now.with_name(now.name + tag))
        old.rename(now)
    NOTE.unlink()
    print("RESTORED. Your earlier setup is back, and the test install was kept with -test in its name.")
    print("Restart the PS5 and jailbreak it again before you open FruityStation.")

def main():
    if len(sys.argv) < 3 or sys.argv[1] not in ("save", "restore"): sys.exit(__doc__)
    f = ftplib.FTP(); f.encoding = "utf-8"
    try: f.connect(sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 2121, timeout=30); f.login(); f.voidcmd("TYPE I")
    except OSError as e: die(f"no FTP server at {sys.argv[2]} ({e})")
    (save if sys.argv[1] == "save" else restore)(f); f.quit()
if __name__ == "__main__": main()
