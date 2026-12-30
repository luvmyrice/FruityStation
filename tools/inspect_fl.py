#!/usr/bin/env python3
"""List what an FL Studio folder needs from Windows, without running any of it.

Python 3.8+, no packages. Usage: python3 inspect_fl.py "/path/to/FL Studio 20" [--json out.json]
Reads every .exe and .dll in the folder: normal and delay-loaded imports, and architecture.
DLLs loaded by name at run time and COM objects are not visible here.
"""
import argparse, json, pathlib, struct, sys

# Where runtime kit 0.52's source shows a gap or a limit (checked 2026-12-30).
WATCH = {
    "child process": ("createprocess", "shellexecute", "winexec"),
    "MIDI (always 0 devices on the PS5)": ("midiin", "midiout"),
    "services": ("openscmanager", "createservice", "startservice"),
    "waveOut/waveIn": ("waveout", "wavein"),
    "DirectSound": ("directsound",),
    "Authenticode check": ("winverifytrust",),
}
MAX = 1 << 16


class PE:
    def __init__(self, path):
        self.data = path.read_bytes()
        d = self.data
        if d[:2] != b"MZ":
            raise ValueError("not a PE file")
        pe = self.u32(0x3C)
        if self.cut(pe, 4) != b"PE\0\0":
            raise ValueError("not a PE file")
        self.machine, count = struct.unpack("<HH", self.cut(pe + 4, 4))
        size, = struct.unpack("<H", self.cut(pe + 20, 2))
        opt = pe + 24
        magic, = struct.unpack("<H", self.cut(opt, 2))
        if magic not in (0x10B, 0x20B):
            raise ValueError("unknown PE header")
        self.wide = magic == 0x20B
        self.base = struct.unpack("<Q", self.cut(opt + 24, 8))[0] if self.wide else self.u32(opt + 28)
        self.dirs = opt + (112 if self.wide else 96)
        self.ndirs = self.u32(self.dirs - 4)
        self.sections = [struct.unpack("<IIII", self.cut(opt + size + i * 40 + 8, 16)) for i in range(count)]

    def cut(self, off, n):
        if off < 0 or off + n > len(self.data):
            raise ValueError("truncated PE file")
        return self.data[off:off + n]

    def u32(self, off):
        return struct.unpack("<I", self.cut(off, 4))[0]

    def at(self, rva):
        for vsize, va, rsize, raw in self.sections:
            if va <= rva < va + max(vsize, rsize) and rva - va < rsize:
                return raw + rva - va
        raise ValueError(f"unmapped address {rva:#x}")

    def text(self, rva):
        off = self.at(rva)
        end = self.data.find(b"\0", off, off + 512)
        if end < 0:
            raise ValueError("unterminated name")
        return self.data[off:end].decode("ascii", "replace")

    def names(self, rva, adjust=0):
        step, flag = (8, 1 << 63) if self.wide else (4, 1 << 31)
        out = []
        for i in range(MAX):
            v = int.from_bytes(self.cut(self.at(rva + i * step), step), "little")
            if not v:
                break
            out.append(f"#{v & 0xFFFF}" if v & flag else self.text(v - adjust + 2))
        return out

    def imports(self):
        found = {}
        def add(dll, names):
            found.setdefault(dll.lower(), []).extend(names)
        if self.ndirs > 1 and self.u32(self.dirs + 8):
            start = self.u32(self.dirs + 8)
            for i in range(MAX):
                ilt, _, _, name, iat = struct.unpack("<5I", self.cut(self.at(start + i * 20), 20))
                if not name:
                    break
                add(self.text(name), self.names(ilt or iat))
        if self.ndirs > 13 and self.u32(self.dirs + 13 * 8):
            start = self.u32(self.dirs + 13 * 8)
            for i in range(MAX):
                attrs, name, _, _, int_, _, _, _ = struct.unpack("<8I", self.cut(self.at(start + i * 32), 32))
                if not name:
                    break
                adjust = 0 if attrs & 1 else self.base  # old linkers store addresses, not offsets
                add(self.text(name - adjust), self.names(int_ - adjust, adjust))
        return found


def scan(folder):
    files, skipped = {}, {}
    for path in sorted(p for p in folder.rglob("*") if p.is_file() and p.suffix.lower() in (".exe", ".dll")):
        rel = path.relative_to(folder).as_posix()
        try:
            pe = PE(path)
            files[rel] = {"arch": {0x8664: "x64", 0x14C: "x86"}.get(pe.machine, hex(pe.machine)), "imports": pe.imports()}
        except (OSError, ValueError, struct.error) as error:
            skipped[rel] = str(error)
    shipped = {pathlib.PurePosixPath(f).name.lower() for f in files}
    needs, watch = {}, {}
    for rel, info in files.items():
        for dll, names in info["imports"].items():
            if dll not in shipped:
                needs.setdefault(dll, set()).add(rel)
            for topic, prefixes in WATCH.items():
                hits = [n for n in names if n.lower().startswith(prefixes)]
                if hits:
                    watch.setdefault(topic, {}).setdefault(rel, []).extend(hits)
    return {"files": files, "skipped": skipped, "needs": {k: sorted(v) for k, v in sorted(needs.items())}, "watch": watch}


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("folder", type=pathlib.Path)
    parser.add_argument("--json", type=pathlib.Path)
    args = parser.parse_args()
    if not args.folder.is_dir():
        parser.error(f"{args.folder} is not a folder")
    result = scan(args.folder)
    arch = [f["arch"] for f in result["files"].values()]
    print(f"{len(arch)} programs and libraries: " + (", ".join(f"{arch.count(a)} {a}" for a in sorted(set(arch))) or "none"))
    for name in ("FL64.exe", "FLEngine_x64.dll"):
        hit = [f for f in result["files"] if pathlib.PurePosixPath(f).name.lower() == name.lower()]
        print(f"  {name}: {hit[0] if hit else 'NOT FOUND'}")
    print("\nWindows DLLs needed from the runtime:")
    for dll, users in result["needs"].items():
        print(f"  {dll:<28} {len(users)} file(s), e.g. {users[0]}")
    print("\nCalls to watch on the PS5:")
    for topic, users in result["watch"].items():
        print(f"  {topic}:")
        for rel, names in users.items():
            print(f"    {rel}: {', '.join(sorted(set(names)))}")
    for rel, why in result["skipped"].items():
        print(f"  skipped {rel}: {why}", file=sys.stderr)
    if args.json:
        args.json.write_text(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
