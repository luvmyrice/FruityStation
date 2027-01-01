#!/usr/bin/env python3
"""Gives FL Studio on the PS5 its own ASIO driver: needed for recording, and the output Image-Line recommends. Image-Line's
installer leaves the 64-bit driver unregistered on a PS5; the next start of FruityStation finishes that, then opens FL Studio.

usage: python3 tools/asio_test.py <PS5 address> [FTP port]         turn it on, with the steps to try it
       python3 tools/asio_test.py off <PS5 address> [FTP port]     take it away again, if FL Studio gets stuck with it"""
import importlib.util, io, pathlib, subprocess, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("send_to_ps5", ROOT / "app/send_to_ps5.py"); send = importlib.util.module_from_spec(spec); spec.loader.exec_module(send)
PROFILE, DRIVE = "/data/fruitystation/profiles/fl-studio.profile", "/data/fruitystation/prefixes/fl-studio/drive_c"
def read(f, path): b = io.BytesIO(); f.retrbinary("RETR " + path, b.write); return b.getvalue().decode("utf-8", "replace")
def ask(text):
    try: return input("\n" + text + ": ").strip()
    except EOFError: return ""
def main(a=None):
    a = a or sys.argv[1:]; off = a[:1] == ["off"]; a = a[1:] if off else a
    if not a: sys.exit(__doc__)
    ip, port = a[0], int(a[1]) if len(a) > 1 else 2121
    ask("Close FL Studio from its own menu (File, Exit), then press Return here")
    try: f = send.connect(ip, port)
    except OSError as e: send.die(f"no FTP server at {ip} ({e})")
    now, own = read(f, PROFILE), DRIVE + "/FruityStation"
    if "FL64.exe" not in now:
        if not send.exists(f, own + "/next.profile"): send.die("the PS5's settings do not start FL Studio. Nothing was changed.")
        now = read(f, own + "/next.profile")
        if "FL64.exe" not in now: send.die("the PS5's settings do not start FL Studio. Nothing was changed.")
    if not send.exists(f, DRIVE + "/Program Files/Image-Line/FL Studio ASIO/ILWASAPI2ASIO_x64.dll"): send.die("FL Studio's ASIO driver is not on the PS5: it was not installed with FL Studio. Nothing was changed.")
    for folder in (own, DRIVE + "/Setup"):
        if not send.there(f, folder): f.mkd(folder); f.voidcmd("SITE CHMOD 777 " + folder)
    send.replace(f, DRIVE + "/Setup/asio.exe", (ROOT / "asio/asio.exe").read_bytes())
    if send.exists(f, own + "/asio.log"): f.delete(own + "/asio.log")
    if off: send.replace(f, DRIVE + "/Setup/asio-off", b"1")
    elif send.exists(f, DRIVE + "/Setup/asio-off"): f.delete(DRIVE + "/Setup/asio-off")
    helper = []
    for line in now.splitlines():
        key = line.split(" = ")[0]; new = {"executable": r"C:\Setup\asio.exe", "working_directory": r"C:\Setup"}.get(key); helper.append(f"{key} = {new}" if new else line)
    send.replace(f, own + "/next.profile", now.encode()); send.replace(f, PROFILE, ("\n".join(helper) + "\n").encode()); f.quit()
    ask("Open FruityStation on the PS5. It loads once, then again, and opens FL Studio (up to two minutes).\nWhen FL Studio is open, press Return here")
    f = send.connect(ip, port); log = read(f, own + "/asio.log").replace("\r", "") if send.exists(f, own + "/asio.log") else "the helper did not run\n"; f.quit(); print("\n" + log)
    if off: return
    if "RESULT: registered" not in log: print("It did not work. The logs say more:  bash app/get_logs.sh " + ip); return
    answers = [log]
    for name, what, question in (
        ("ASIO SOUND", "In FL Studio: F10, Audio, and choose \"FL Studio ASIO\" as the device. Set the buffer to 512 (Show ASIO panel).\nPlay the \"Time\" demo from the busy part. If FL Studio gets stuck, close it and type  stuck .", "clean,  choppy,  silent  or  stuck"),
        ("RECORDING", "In the ASIO panel, choose the Microphone as the input. Close the settings. In the mixer, click an empty track and\nchoose the input at the top right. Talk or play: does the track's meter move? Record a few seconds and play it back.", "works,  no input  or what you heard")):
        print(f"\n=== {name} ===\n{what}"); answers.append(name + ": " + ask("Type  " + question))
    ask("Close FL Studio from its own menu, then press Return here")
    subprocess.run(["bash", str(ROOT / "app/get_logs.sh"), ip, str(port)], stdout=subprocess.DEVNULL)
    logs = pathlib.Path.home() / "Desktop/FruityStation-PS5-Logs"; folders = sorted(p for p in logs.glob("*") if p.is_dir()) if logs.exists() else []
    if not folders: send.die("the logs could not be fetched. Run:  bash app/get_logs.sh " + ip)
    (folders[-1] / "asio-answers.txt").write_text("\n".join(answers) + "\n"); subprocess.run(["zip", "-qr", f"{folders[-1]}.zip", folders[-1].name], cwd=logs); print(f"\nDONE. The logs are in this file:\n{folders[-1]}.zip")
if __name__ == "__main__": main()
