#!/usr/bin/env python3
"""Puts the FruityStation PS5 app together on your computer.

usage: python3 app/make_app.py [--probe] [--replace] [--crypt32 FILE] [--import DIR] [--kit FILE] [--out DIR]

--probe     builds the small test package: the FruityStation probe instead of FL Studio
--replace   deletes the package an earlier run made in the same place
Your FL Studio files are only copied from your own import folder. No license is copied."""
import argparse, hashlib, pathlib, re, shutil, stat, subprocess, sys, tempfile, uuid, zipfile
HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
HOME = pathlib.Path.home()
TITLE, PREFIX = "FAKE20260", "fl-studio"
IL = "C:\\Program Files\\Image-Line"
KEYS = {"M": ("system.reg", "Software\\Image-Line\\Shared\\Paths"),
        "W": ("system.reg", "Software\\Wow6432Node\\Image-Line\\Shared\\Paths"),
        "U": ("user.reg", "Software\\Image-Line\\Shared\\Paths")}

def die(text): sys.exit("STOP: " + text)
def digest(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""): h.update(block)
    return h.hexdigest()
def versions(): return dict(l.split("=", 1) for l in (HERE / "versions.env").read_text().split("\n") if "=" in l and l[0] != "#")

def get_kit(path):
    v = versions()
    if not path:
        path = HOME / "FruityStation-Official" / "playden-kit-0.52.zip"
        path.parent.mkdir(exist_ok=True)
        if not path.exists():
            print("    Downloading the PS5 runtime kit (one time)")
            part = path.with_suffix(".part")
            if subprocess.run(["curl", "-fL", "--retry", "3", "-o", str(part), v["KIT_URL"]]).returncode: die("the kit download failed")
            part.rename(path)
    if digest(path) != v["KIT_SHA256"]: die(f"{path} is damaged or another version. Delete it and run this again.")
    return path

def reg_text(value): return value.replace("\\", "\\\\").replace('"', '\\"')

def add_paths(prefix, lines):
    """Appends only Image-Line's Shared\\Paths keys to the new Windows setup."""
    wanted = {}
    for line in filter(None, (l.strip() for l in lines)):
        kind, name, rel = line.split("|", 2)
        if kind not in KEYS or not name or ".." in rel or ":" in rel: die("bad line in fruitystation-paths.txt: " + line)
        wanted.setdefault(kind, []).append((name, IL + "\\" + rel if rel else IL))
    if not wanted: die("fruitystation-paths.txt is empty")
    for kind, values in wanted.items():
        name, key = KEYS[kind]
        path = prefix / name
        text = path.read_bytes().decode("latin-1")
        head = "[" + key.replace("\\", "\\\\") + "]"
        if head in text: die(f"{name} already has {key}")
        body = "".join(f'"{reg_text(n)}"="{reg_text(v)}"\n' for n, v in values)
        path.write_bytes((text.rstrip("\n") + f"\n\n{head} 1791227726\n{body}").encode("ascii" if text.isascii() else "latin-1"))
    return sum(map(len, wanted.values()))

def own_machine_id(prefix):
    """The kit's Windows folder has one fixed MachineGuid. Every install gets its own, as every Windows PC does."""
    path = prefix / "system.reg"; data = path.read_bytes()
    data, n = re.subn(rb'^"MachineGuid"="[^"\r\n]*"', b'"MachineGuid"="' + str(uuid.uuid4()).encode() + b'"', data, flags=re.M)
    path.write_bytes(data)
    return n

def copy_tree(src, dst):
    """Copies a folder. On a Mac the copy shares disk space with the original."""
    if sys.platform == "darwin" and not dst.exists() and subprocess.run(["cp", "-cR", str(src), str(dst)], stderr=subprocess.DEVNULL).returncode == 0: return
    shutil.copytree(src, dst, dirs_exist_ok=True)

def find_crypt32(given):
    if given: return pathlib.Path(given)
    if (HERE / "runtime/crypt32/SHA256SUMS").is_file(): return HERE / "runtime/crypt32"   # a release holds it
    found = sorted((HOME / "Downloads").glob("fruitystation-crypt32*"), key=lambda p: p.stat().st_mtime)
    return found[-1] if found else None

def read_crypt32(src):
    """The two DLLs of the GitHub build, checked against its SHA256SUMS. src is the zip or its folder."""
    if src.is_dir(): read = lambda n: (src / n).read_bytes()
    else:
        z = zipfile.ZipFile(src); read = z.read
    try: sums = dict(reversed(l.split()) for l in read("SHA256SUMS").decode().splitlines() if l.strip())
    except (KeyError, FileNotFoundError): die(f"{src} is not the fruitystation-crypt32 download")
    out = {}
    for arch in ("x86_64-windows", "i386-windows"):
        name = arch + "/crypt32.dll"; data = read(name)
        if hashlib.sha256(data).hexdigest() != sums.get(name): die(f"{name} does not match SHA256SUMS")
        if data[:2] != b"MZ" or data[64:80] != b"Wine builtin DLL": die(f"{name} is not a Wine library")
        out[arch] = data
    return out

def fl_folder(folder):
    exes = sorted(folder.glob("*/FL64.exe"))
    if not exes: die(f"no FL64.exe in {folder}. Run import/prepare_import.sh first.")
    return exes[-1].parent.name

def main():
    a = argparse.ArgumentParser()
    a.add_argument("--probe", action="store_true"); a.add_argument("--replace", action="store_true")
    a.add_argument("--crypt32"); a.add_argument("--kit"); a.add_argument("--out")
    a.add_argument("--import", dest="source", default=str(HOME / "Desktop/FruityStation-Import"))
    o = a.parse_args()
    out = pathlib.Path(o.out or HOME / "Desktop" / ("FruityStation-PS5-Probe" if o.probe else "FruityStation-PS5"))
    source = pathlib.Path(o.source); marker = out / ".fruitystation"
    if not (HERE / "shell" / TITLE / "eboot.bin").is_file(): die("app/shell is missing")
    if o.probe: crypt = None
    else:
        fl = fl_folder(source)
        crypt = find_crypt32(o.crypt32)
        if not crypt: die("the signature fix from GitHub is not in Downloads (fruitystation-crypt32). FL Studio 2026 will not start without it.\n"
                          "      To build the small test package now, run this again with --probe.")
        crypt = read_crypt32(crypt)
    if out.exists():
        if not (o.replace and marker.is_file()): die(f"{out} already exists. Rename it, or run this again with --replace.")
        shutil.rmtree(out)
    print("1/5 Checking the runtime kit"); kit_zip = get_kit(pathlib.Path(o.kit) if o.kit else None)
    out.mkdir(parents=True); marker.write_text("made by make_app.py\n")
    app, data = out / "homebrew" / TITLE, out / "fruitystation"
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        print("2/5 Unpacking"); top = pathlib.Path(tmp)
        with zipfile.ZipFile(kit_zip) as z:
            for n in z.namelist():
                if n.startswith("/") or ".." in n.split("/"): die("unsafe name in the kit: " + n)
            z.extractall(top)
        base = next(p for p in top.glob("*") if (p / "playden-kit").is_dir()); kit = base / "playden-kit"
        print("3/5 Building the app")
        shutil.copytree(HERE / "shell" / TITLE, app)
        (app / "win").mkdir(exist_ok=True)
        wine = next((kit / "runtime/wine-wow64").iterdir()); shutil.move(str(wine), str(app / "win/wine"))
        display = app / "win/wine/lib/wine/x86_64-unix/win32u.prx"   # ours shows see-through windows: runtime/win32u-see-through-windows.patch
        if display.is_file(): shutil.copy(HERE / "runtime/win32u.prx", display)
        for part in next((kit / "titles").iterdir()).joinpath("win").iterdir(): shutil.move(str(part), str(app / "win" / part.name))
        shutil.copytree(base / "LICENSES", app / "licenses", dirs_exist_ok=True); shutil.copy(base / "SOURCES.md", app / "SOURCES-kit.md")
        for n in ("versions.env", "fixed-profile.patch", "build_shell.sh"): shutil.copy(HERE / n, app / "licenses" / ("fruitystation-" + n))
        shutil.copy(ROOT / "runtime/prospero-win-crypt32.patch", app / "licenses/fruitystation-crypt32.patch")
        for n in ("win32u-see-through-windows.patch", "build_win32u.sh"): shutil.copy(ROOT / "runtime" / n, app / "licenses" / ("fruitystation-" + n.replace("fruitystation-", "")))
        print("4/5 Building the Windows folder")
        prefix = data / "prefixes" / PREFIX; prefix.parent.mkdir(parents=True)
        shutil.move(str(kit / "template/bottle"), str(prefix))
    win = prefix / "drive_c/windows"; shutil.copytree(ROOT / "import/fruitystation-fonts", top := out / ".fonts")
    for f in top.glob("*.ttf"):
        if not (win / "Fonts" / f.name).exists(): shutil.copy(f, win / "Fonts" / f.name)
    shutil.copy(top / "LICENSE-DejaVu.txt", app / "licenses/DejaVu-fonts.txt"); shutil.rmtree(top)
    if crypt:
        for arch, sub in (("x86_64-windows", "system32"), ("i386-windows", "syswow64")):
            for target in (app / "win/wine/lib/wine" / arch, win / sub): (target / "crypt32.dll").write_bytes(crypt[arch])
    tool = prefix / "drive_c/FruityStation"; tool.mkdir(); shutil.copy(ROOT / "probe/fruitystation-probe.exe", tool)
    profile = (HERE / "profiles" / ("probe.profile" if o.probe else "fl-studio.profile")).read_text()
    if not o.probe:
        dest = prefix / "drive_c/Program Files/Image-Line"
        dest.mkdir(parents=True, exist_ok=True)
        for d in sorted(p for p in source.iterdir() if p.is_dir() and p.name != "fruitystation-fonts"): copy_tree(d, dest / d.name)
        own_machine_id(prefix)
        print(f"    {add_paths(prefix, (source / 'fruitystation-paths.txt').read_text().splitlines())} FL Studio folder paths written")
        profile = profile.replace("FL Studio 2026\\", fl + "\\").replace("Image-Line\\FL Studio 2026\n", f"Image-Line\\{fl}\n")
    (data / "profiles").mkdir(); (data / "profiles/fl-studio.profile").write_text(profile); (data / "profiles/profiles.lst").write_text("fl-studio.profile\n")
    print("5/5 Checking the result")
    for p in app.rglob("*"):
        if p.is_file() and p.suffix in (".prx", ".bin", ".elf"): p.chmod(0o755)
    for p in out.rglob(".DS_Store"): p.unlink()
    links = [p for p in out.rglob("*") if p.is_symlink()]
    if links: die(f"{len(links)} links found, which the PS5 cannot store. First: {links[0]}")
    exe = re.search(r"^executable = C:\\(.*)$", profile, re.M).group(1)
    for p in (app / "eboot.bin", app / "win/wine/lib/wine/x86_64-unix/ntdll.prx", app / "win/wine/share/wine/nls/locale.nls",
              prefix / "system.reg", prefix / "dosdevices/.pw-symlinks", prefix / "drive_c" / exe.replace("\\", "/")):
        if not p.is_file(): die(f"{p} is missing")
    size = sum(p.stat().st_size for p in out.rglob("*") if p.is_file())
    print(f"RESULT: ok, {'probe' if o.probe else fl}, {size / 1e9:.1f} GB in {out}")
    print(f"  homebrew/{TITLE}  goes to  /data/homebrew/{TITLE}\n  fruitystation       goes to  /data/fruitystation")

if __name__ == "__main__": main()
