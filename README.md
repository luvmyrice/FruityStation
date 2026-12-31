# FruityStation 0.4.2 (experimental)

Unofficial project, not affiliated with Sony or Image-Line. Contains no FL Studio or Sony files. The crypt32 patch and
its test data come from Wine (LGPL-2.1-or-later).

**Status, 30 December 2026**
- Confirmed on a Mac with Wine 11.23: official FL Studio 26.2.3 installs, unlocks and plays; the import folder opens and plays in an empty Wine setup.
- FLEX and Fruity Delay 3 need Arial and Verdana files; with them both open and play. Fruity Delay 3 crashed without them.
- The free substitute fonts also work: in the import folder's test, both plugins opened.
- New: FruityStation as its own PS5 app, without Playden (section 0). It compiles and assembles.
- Not yet run: anything on a PS5, and the GitHub build has not reported a result.

## 0. The standalone PS5 app (new in 0.2.0)
`app/make_app.py` makes the package on your Mac. It takes the PS5 Wine runtime from Playden's kit 0.52 (downloaded once, checked against
the checksum in `app/versions.env`), the FruityStation app in `app/shell`, and FL Studio from your own import folder. No license is copied.

    python3 app/make_app.py --probe      # small test package, no FL Studio
    python3 app/make_app.py              # with FL Studio; needs fruitystation-crypt32 from GitHub in Downloads
    bash app/test_on_mac.sh              # opens the packaged FL Studio in Wine on the Mac, in a copy

On the PS5 (untested): `homebrew/FAKE20260` goes to `/data/homebrew/FAKE20260`, `fruitystation` to `/data/fruitystation`.
`eboot.bin`, `lapy.elf`, `bdj.elf` and every `.prx` need permission 755. The console needs its usual jailbreak setup:
kstuff, the ELF loader on port 9021, and ShadowMountPlus to show the app on the home screen.
Test the probe package first. Both packages use the same two folders on the PS5, so move `/data/fruitystation` away before
copying the other one, and never delete it once it holds your projects. Logs are under `/data/fruitystation/logs`.

Controls: left stick pointer, right stick wheel, Cross left click, Circle right click, R2 middle click, Square space (play/stop),
Triangle F8, d-pad F5/F6/F7/F9, L1 Ctrl, R1 Shift, L2 Alt, Options save, touchpad left undo, touchpad right Escape.
A USB mouse and keyboard should work too. Hold Options + Create for three seconds to close.

Licenses: the finished app as a whole is under GPL-3.0 (`app/LICENSE-GPL-3.0.txt`), and its sources and build steps are in
`app/versions.env`, `app/fixed-profile.patch` and `app/build_shell.sh`. The icon is FruityStation's own mango and FS logo; `art/logo.png` is the full version with the name.

## 0b. Radial menu (new in 0.3.0)
`prototype/radial-menu.html` is the clickable design. `radial/` is the working menu: `core.h` aims and draws it, with no Windows calls,
so the PS5 app can use the same code later; `radial.c` puts it over the real FL Studio in Wine on the Mac.

    bash radial/try_on_mac.sh

Hold L1 for windows, R1 for actions, R2 for tools (or `, \ or ] on the keyboard), aim, let go. A quick tap of R2 goes back to the last tool.
Turn off "Typing keyboard to piano" in FL Studio's toolbar first: Record (R), Pattern / song (L) and the tools are single letters, which play notes while it is on. To use your own layout, save the text from the prototype's
"Copy my layout" as `radial/layout.txt`. The log lists each shortcut and which FL Studio windows it opened or closed, by type, never by title.
Letters in `art.h` are drawn from the Inter font (SIL Open Font License 1.1).

## 1. On your Mac now
Scan the folder of a Windows FL Studio install (macOS FL Studio does not count: it has no .exe or .dll files):

    python3 tools/inspect_fl.py "/path/to/FL Studio 20" --json fl20.json

It lists the Windows DLLs FL Studio needs and the calls the PS5 runtime cannot serve yet.
To see the probe work, open `probe/fruitystation-probe.exe` in Wine or CrossOver, or on any Windows PC. Its log appears beside it.

## 2. Alternative: on the PS5 through Playden
1. Copy the `probe` folder to `/data/playden-import/FruityStation Probe` over FTP.
2. In Playden: Settings > Games > Import games > Look for games. Pick the folder and `fruitystation-probe.exe`.
3. In its Game settings set Graphics = GDI, Window view = Entire desktop, and the Mouse controller preset.
   Leave "Start through a launcher" off, or the child-process test will end the program.
4. Play it. Listen to the four tones, look for the see-through orange window, then press Esc or close it from the PS5 menu.
5. Fetch `fruitystation-probe.log` from the game folder, and Playden's own session log.
   If the probe's log is missing, the folder was not writable. That is a result too.
6. Run it again with Thread turn-taking = On and compare the TIME and TONE lines.

## 2b. Import folder for FL Studio 2026 (updated in 0.0.5)
Run `test_official.sh` first (2c), then `bash import/prepare_import.sh`. It copies the official FL Studio into
`~/Desktop/FruityStation-Import`, lists its folder paths in `fruitystation-paths.txt`, adds `fruitystation-setup.exe` and free fonts,
and tests the result in an empty Wine setup. No license is copied, so trial mode is expected.
On the PS5 (untested): run `fruitystation-setup.exe` once, then `FL Studio 2026/FL64.exe`. The folder holds Image-Line's
files: keep it private.

## 2c. Official FL Studio 2026.2 (new in 0.0.4)
On the Mac: `bash import/test_official.sh "/path/to/installer.exe"`. It downloads Wine 11.23 (checksum verified), installs
FL Studio into `~/FruityStation-Official`, and opens it. Use the Windows installer from your own Image-Line account.

`runtime/prospero-win-crypt32.patch` is for leolobato/prospero-win at revision 3b50b308 (30 December 2026).
On 147b2529, the kit 0.52 source, only the allowlist line needs adding by hand; the rest applies.
Apply it with `git apply prospero-win-crypt32.patch`. It backports Wine 11.21's signature fix and adds crypt32 to the DLLs the kit rebuilds.
Checked: applies, both changed files compile for 64-bit and 32-bit Windows, and the encoder keeps the signer's order.
Not done: a full crypt32.dll or kit build, or any console test. The code is upstream Wine's, LGPL-2.1-or-later.

## 2d. GitHub build (new in 0.1.0)
`.github/workflows/runtime.yml` builds the pinned Wine 11.17 with prospero-win's patches and ours on GitHub's Linux machines.
It then runs `runtime/sigtest.c`: a genuine signed message must be accepted and a changed one rejected. The result is the
artifact `fruitystation-crypt32`. Start it from Actions > Build runtime > Run workflow. The first run stopped before compiling, because prospero-win's PC build did not copy two header files; the patch now adds them.
Never commit FL Studio files, license files or console files. `.gitignore` blocks the usual ones.

## 3. Reading the log
| Line | Pass | If it fails |
|---|---|---|
| FILE, REG | ok | Projects or settings will not save |
| FONT | arialbd, verdana present | Supply fonts you are licensed to use: FLEX is reported to crash without these two |
| DLL | 22 of 22 | Compare with the list from `inspect_fl.py` |
| TIME | average near 1-2 ms | Sequencer and GUI timing at risk |
| TONE | ok **and** sounds clean | Use the smallest clean size as the starting buffer |
| DEV | wave out = 1 | MIDI is expected to be 0: the driver has no MIDI |
| VIEW | see-through window visible | Splash, menus and floating plugin windows at risk |
| PROC | refused | Expected today. "ok" would be news |

## Build and test
    sh probe/build.sh            # clang + lld; Homebrew instructions are in the file
    python3 tests/test_all.py
