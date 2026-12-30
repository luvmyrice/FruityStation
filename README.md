# FruityStation 0.1.0 (experimental)

Unofficial project, not affiliated with Sony or Image-Line. Contains no FL Studio or Sony files. The crypt32 patch and
its test data come from Wine (LGPL-2.1-or-later).

**Status, 30 December 2026**
- Confirmed on a Mac with Wine 11.23: official FL Studio 26.2.3 installs, unlocks and plays; the import folder opens and plays in an empty Wine setup.
- Not yet run: the probe on Wine or a PS5, the GitHub build, and anything on a PS5.

## 1. On your Mac now
Scan the folder of a Windows FL Studio install (macOS FL Studio does not count: it has no .exe or .dll files):

    python3 tools/inspect_fl.py "/path/to/FL Studio 20" --json fl20.json

It lists the Windows DLLs FL Studio needs and the calls the PS5 runtime cannot serve yet.
To see the probe work, open `probe/fruitystation-probe.exe` in Wine or CrossOver, or on any Windows PC. Its log appears beside it.

## 2. On the PS5, through Playden (no Linux VM needed)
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
`~/Desktop/FruityStation-Import`, lists its folder paths in `fruitystation-paths.txt`, adds `fruitystation-setup.exe`,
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
artifact `fruitystation-crypt32`. Start it from Actions > Build runtime > Run workflow. The first real run is still to come.
Never commit FL Studio files, license files or console files. `.gitignore` blocks the usual ones.

## 3. Reading the log
| Line | Pass | If it fails |
|---|---|---|
| FILE, REG | ok | Projects or settings will not save |
| FONT | arialbd, verdana present | Supply fonts you are licensed to use: FLEX is reported to crash without these two |
| DLL | 22 of 22 | Compare with the list from `inspect_fl.py` |
| TIME | average near 1-2 ms | Sequencer and GUI timing at risk |
| TONE | 0 gaps **and** sounds clean | Use the smallest clean size as the starting buffer |
| DEV | wave out = 1 | MIDI is expected to be 0: the driver has no MIDI |
| VIEW | see-through window visible | Splash, menus and floating plugin windows at risk |
| PROC | refused | Expected today. "ok" would be news |

## Build and test
    sh probe/build.sh            # clang + lld; Homebrew instructions are in the file
    python3 tests/test_all.py
