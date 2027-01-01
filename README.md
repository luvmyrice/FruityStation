# FruityStation 0.7.1 beta

Runs the official Windows version of FL Studio 2026 on a jailbroken PS5. No computer needed: the PS5 downloads FL Studio from Image-Line itself.
**Official FL Studio only. Cracked copies are not supported in any way.**
Unofficial project, not affiliated with Sony or Image-Line. Contains no FL Studio or Sony files.

![Synthia, on FruityStation's setup screen](docs/media/setup.jpg)

## Install
You need a PS5 that is already jailbroken with ShadowMountPlus, about 10 GB of free space, and internet or a USB stick.

1. Get `FAKE20260.zip` from [Releases](https://github.com/luvmyrice/FruityStation/releases), unzip it, and copy the `FAKE20260` folder to `/data/homebrew` on the PS5.
2. Open FruityStation. It prepares itself (about a minute), then Synthia asks where FL Studio comes from:
   - **Download from Image-Line:** about 1 GB, straight from their server.
   - **Use a USB stick:** the Windows installer from [image-line.com](https://www.image-line.com/fl-studio/download) in the top folder of an exFAT stick, with its own name.
3. Image-Line's own installer opens. Keep the folders it suggests. It takes about 20 minutes; after Finish, wait half a minute.
4. Choose Open FL Studio.

Only Image-Line's original file is accepted: its signature, the certificate company behind it and the name on it are all checked.
Everything you make is in `/data/fruitystation`, apart from the app, so a new version never touches it. To update, replace the app folder.

### No license yet? The trial works
FL Studio starts in trial mode, and that is a good way to see if FruityStation suits you. Image-Line's trial has all the features, no time limit,
and it saves and exports. The catch: **it can't reopen a saved project** until you own a license. So finish and export in one sitting, or
unlock it. Projects saved in the trial open again once you do.

### Have a license? Sign in
This is the way to activate: no license files, no folders. On the PS5, in FL Studio:
1. Help > Unlock FL Studio > **Unlock with account**.
2. Type your Image-Line email and password. The PS5's keyboard opens when you click the box; if it doesn't, press the touchpad with two fingers.
3. Enter the code Image-Line emails you.
4. Choose not to restart yet. Press the touchpad, pick Close FL Studio, and open FruityStation again.

Unlocking with a license file was accepted but went back to trial after a restart, so it is not recommended.

### Don't use cracked copies
Use the installer from Image-Line's own site and nothing else. A cracked copy is illegal, can carry malware, and is changed in ways nobody here
can predict, on a console that is already running unofficial software. FruityStation is built and tested with the official files only.
Reports, questions and requests about cracked copies will be closed without help. The trial is free, so there is no need for one.

### Then
In F10 > Audio, choose FL Studio ASIO with a buffer of 512, and turn off
"Typing keyboard to piano". Keep Sony's update servers blocked.

## Status, 31 December 2026
Confirmed on one PS5 (Digital Edition, firmware 14.23), by its owner's tests, recordings and logs:
- FL Studio 26.2.3 opens, plays, saves, reopens and exports; "Unlock with account" works and lasts.
- Mixer, plugin picker, Parametric EQ 2, Effector, Fruity Delay 3, FLEX loading, audio clips, stretching, consolidating to a WAV.
- The three wheels, the touchpad menu, see-through windows without black boxes, closing with a question about unsaved work.
- Clean audio at a 512 sample buffer (11 ms at 48 kHz) with FL Studio ASIO, also in a big demo project that needed 1024 without it. Smaller buffers crackled on the older output and are not tested with ASIO.
- A Focusrite Scarlett Solo (3rd gen) on the PS5's USB: FL Studio plays through it and records from it. Unplugging it brings the sound back to the TV.
- The whole setup without a computer: the first start, the download, the check of the real installer, the install, and FL Studio opening. A USB stick works too.
- The welcome screen, and 44 minutes in one session, most of it idle.
- The PS5's keyboard opens by itself when you click a text box, shows the name that is there, and replaces or erases it.

Boxes for passwords and signing in always start empty.

Not confirmed yet: FL Studio's own Restart button, other consoles, USB mouse and keyboard, other audio interfaces,
third-party plugins, long working sessions, and refusing a fake installer (tested on a PC only). Not working: MIDI keyboards, and "Unlock with file" went back to trial after a restart.

## Controls
Left stick pointer, right stick scroll, Cross click, Circle right click, Square play/stop, Triangle Escape, d-pad arrows, L2 Ctrl, L3 Shift,
R3 Alt, Options save. Hold L1 (windows), R1 (actions) or R2 (tools), aim, let go; Circle cancels, and a quick tap of R2 goes back to the last tool.
Press the touchpad for the menu: help, save, keyboard, close. Close FL Studio there; holding Cross for 3 seconds leaves a stuck FL Studio
without saving. The PS5's keyboard opens when you click a text box, unless you typed on a USB keyboard in the last five minutes. A two-finger
touchpad press opens it too.

# For developers

## The store app
    python3 app/make_app.py --store --zip FAKE20260.zip    # needs the crypt32 module from the GitHub build in Downloads

That is the released file. `setup/` is the setup screen, with its own README. `tools/store_check.py` puts the packed app on a PS5 for a last look,
`tools/first_start_test.py` tests a first start and puts your own setup back, `tools/publish.sh` makes the release, and `tools/submit_store.sh`
proposes it to ProsperoStore. Raise `VERSION` for every release: `app/set_version.py` makes the PS5's version number from it.

## The old way, with a Mac
Until 0.6.5, a Mac installed FL Studio and built the app (`install.sh`). It still works from the 0.6.5 release, and the steps below describe it.

## 0. The separate steps
`app/make_app.py` makes the package on your Mac. It takes the PS5 Wine runtime from Playden's kit 0.52 (downloaded once, checked against
the checksum in `app/versions.env`), the FruityStation app in `app/shell`, and FL Studio from your own import folder. No license is copied.

    python3 app/make_app.py --probe      # small test package, no FL Studio
    python3 app/make_app.py              # with FL Studio; needs the crypt32 module (in the release, or from the GitHub build in Downloads)
    bash app/test_on_mac.sh              # opens the packaged FL Studio in Wine on the Mac, in a copy

On the PS5: `homebrew/FAKE20260` goes to `/data/homebrew/FAKE20260`, `fruitystation` to `/data/fruitystation`.
`bash app/update_ps5.sh <PS5 address>` later sends only FruityStation's own files (`--old-display` undoes the display module), and `bash app/get_logs.sh <PS5 address>` fetches the logs.
`eboot.bin`, `lapy.elf`, `bdj.elf` and every `.prx` need permission 755. The console needs its usual jailbreak setup:
kstuff, the ELF loader on port 9021, and ShadowMountPlus to show the app on the home screen.
Test the probe package first. Both packages use the same two folders on the PS5, so move `/data/fruitystation` away before
copying the other one, and never delete it once it holds your projects. Logs are under `/data/fruitystation/logs`.

USB audio interfaces (`native/fruity_usb.h` in the patch): how the Scarlett Solo is played on a PS5 was learned from [ps5-solobridge](https://github.com/hebiii994/ps5-solobridge) by hebiii994 (GPL-3.0), and recording through the console's USB library from [m8c-ps5](https://github.com/sbauwow/m8c-ps5) by sbauwow (MIT).

Licenses: the finished app as a whole is under GPL-3.0 (`LICENSE`), and its sources and build steps are in
`app/versions.env`, `app/fixed-profile.patch` and `app/build_shell.sh`. The icon is FruityStation's own mango and FS logo; `art/logo.png` is the full version with the name.

The display module `app/runtime/win32u.prx` is Wine's win32u (LGPL-2.1-or-later) from the same sources as the kit, plus
`runtime/win32u-see-through-windows.patch`. `runtime/build_win32u.sh` builds it; without the patch the result is the kit's file, byte for byte.

The welcome screen and menu are `native/fruity_menu.h` in the patch; `menu/bake_menu.py` makes its letters and logo. Each install gets its own
Windows machine ID. `docs/` is the showcase page. `tools/make_release.sh` makes the release zip and a draft release;
`tools/publish.sh` does that, checks the repository's history for private files, and makes it all public.
`tools/clean_test.py` puts a working setup aside on the PS5 and the Mac to test a first-time install, and brings it back.
`tools/installer_test.py` runs Image-Line's own installer on the PS5 in a separate Windows folder, to find out whether a computer is needed at all.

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
On the PS5: run `fruitystation-setup.exe` once, then `FL Studio 2026/FL64.exe`. The folder holds Image-Line's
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
