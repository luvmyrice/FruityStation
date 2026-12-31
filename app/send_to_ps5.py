#!/usr/bin/env python3
"""Copies the finished package to a PS5 over FTP. If the connection drops, run it again: it goes on where it stopped.

usage: python3 app/send_to_ps5.py <PS5 address> [FTP port] [--package DIR]

It never writes into a FruityStation that is already set up on the PS5, because that holds your projects and license.
Use app/update_ps5.sh for updates."""
import ftplib, io, os, pathlib, queue, sys, threading, time
MARK = "/data/fruitystation/.install-in-progress"   # there while the first copy is not complete
THREADS = 4

def die(text): sys.exit("STOP: " + text)
def connect(ip, port):
    f = ftplib.FTP(); f.connect(ip, port, timeout=30); f.login(); f.set_pasv(True); f.voidcmd("TYPE I"); f.encoding = "utf-8"
    return f
def there(f, path):
    here = f.pwd()
    try: f.cwd(path)
    except ftplib.error_perm: return False
    f.cwd(here); return True
def exists(f, path):
    try: f.size(path); return True
    except ftplib.error_perm: return False
def replace(f, path, data):
    """Writes a small file. One that the app made on the PS5 can refuse to be overwritten: then it is deleted and written again,
    after a copy next to it has arrived."""
    try: f.storbinary(f"STOR {path}", io.BytesIO(data))
    except ftplib.error_perm:
        f.storbinary(f"STOR {path}.new", io.BytesIO(data)); f.delete(path)
        f.storbinary(f"STOR {path}", io.BytesIO(data)); f.delete(path + ".new")
    try: f.voidcmd(f"SITE CHMOD 666 {path}")
    except ftplib.error_perm: pass

def transfer(f, ip, port, work, folders, mark):
    """Makes the folders and copies the files, four at a time. Closes f."""
    print(f"Making {len(folders)} folders")
    def folder(path):
        try: f.mkd(path)
        except ftplib.error_perm:
            if not there(f, path): die(f"the PS5 refused to make {path}")
        try: f.voidcmd(f"SITE CHMOD 777 {path}")
        except ftplib.all_errors: pass
    if mark:
        folder("/data/fruitystation")
        f.storbinary(f"STOR {MARK}", io.BytesIO(b"copy not complete\n"))
    for path in folders:
        if path != "/data/homebrew" or not there(f, path): folder(path)
    f.quit()
    total = sum(p.stat().st_size for p, _ in work); jobs = queue.Queue(); [jobs.put(w) for w in work]
    state = {"bytes": 0, "files": 0, "failed": []}; lock = threading.Lock()
    def run():
        c = None
        while True:
            try: src, dst = jobs.get_nowait()
            except queue.Empty: break
            size = src.stat().st_size; ok = False; sent = 0
            for attempt in range(4):
                try:
                    if c is None: c = connect(ip, port)
                    try: same = c.size(dst) == size
                    except ftplib.error_perm: same = False
                    if not same:
                        def count(b):
                            with lock: state["bytes"] += len(b)
                        sent = state["bytes"]
                        with open(src, "rb") as h: c.storbinary(f"STOR {dst}", h, 1 << 18, count)
                    else:
                        with lock: state["bytes"] += size
                    try: c.voidcmd(f"SITE CHMOD 777 {dst}")
                    except ftplib.error_perm: pass
                    ok = True; break
                except ftplib.all_errors + (EOFError,):
                    try: c and c.close()
                    except Exception: pass
                    c = None; time.sleep(1 + attempt)
            with lock:
                state["files"] += 1
                if not ok: state["failed"].append(dst)
        try: c and c.quit()
        except Exception: pass
    threads = [threading.Thread(target=run, daemon=True) for _ in range(THREADS)]; [t.start() for t in threads]; began = time.time()
    while any(t.is_alive() for t in threads):
        time.sleep(1); done = min(state["bytes"], total); speed = done / max(1, time.time() - began)
        print(f"\r{done / 1e9:.2f} of {total / 1e9:.2f} GB, {state['files']} of {len(work)} files, {speed / 1e6:.0f} MB/s   ", end="", flush=True)
    print()
    if state["failed"]: die(f"{len(state['failed'])} files were not copied, the first is {state['failed'][0]}. Run this again to go on.")

def main():
    args = [a for a in sys.argv[1:] if a != "--package"]
    package = pathlib.Path.home() / "Desktop/FruityStation-PS5"
    if "--package" in sys.argv: package = pathlib.Path(sys.argv[sys.argv.index("--package") + 1]); args.remove(str(package))
    if not args: die("give the PS5's address, for example 192.168.1.50")
    ip, port = args[0], int(args[1]) if len(args) > 1 else 2121
    if not (package / "homebrew").is_dir() or not (package / "fruitystation").is_dir(): die(f"no finished package in {package}. Run make_app.py first.")
    try: f = connect(ip, port)
    except OSError as e: die(f"no FTP server at {ip} port {port} ({e}). Start the FTP payload on the PS5 and check the address.")
    if there(f, "/data/fruitystation/prefixes/fl-studio") and not exists(f, MARK):
        die("FruityStation is already set up on this PS5, with your projects and license. Nothing was copied. For an update run: bash app/update_ps5.sh " + ip)
    work, folders = [], []
    for part, target in (("homebrew", "/data/homebrew"), ("fruitystation", "/data/fruitystation")):
        for root, dirs, files in os.walk(package / part):
            rel = pathlib.Path(root).relative_to(package / part).as_posix(); base = target if rel == "." else f"{target}/{rel}"
            folders.append(base)
            for n in files: work.append((pathlib.Path(root) / n, f"{base}/{n}"))
    transfer(f, ip, port, work, folders, True)
    f = connect(ip, port)
    # Program files are left out: some PS5 FTP servers report the size of their unpacked form.
    wrong = [d for s, d in work if d.endswith((".dll", ".exe", ".reg", ".nls", ".ttf")) and f.size(d) != s.stat().st_size]
    if wrong: die(f"{wrong[0]} has the wrong size on the PS5. Run this again.")
    f.delete(MARK); f.quit()
    print("DONE. FruityStation is on the PS5.")
if __name__ == "__main__":
    try: main()
    except KeyboardInterrupt: sys.exit("\nStopped. Run it again to go on.")
