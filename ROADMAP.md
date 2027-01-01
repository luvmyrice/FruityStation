# Roadmap

## Beta checks
- [ ] PS5: the welcome screen, touchpad menu and closing from it
- [ ] PS5: FL Studio's own Restart button
- [x] `install.sh` from an empty Mac folder to a PS5 without FruityStation
- [x] PS5: the PS5's keyboard opens by itself on a text box

## First fix after the beta
- [x] PS5: the keyboard shows the name that is already there, and replaces or erases it
- [ ] Maybe later: FruityStation's own on-screen keyboard, drawn over FL Studio and typing straight into the box

## Next: install without a computer, and ProsperoStore
- [x] PS5: Image-Line's installer runs (`tools/installer_test.py`), and the FL Studio it installs opens and plays a demo project (31 December 2026, 26.2.3; under half an hour)
- [x] PS5: after the installer the setup screen comes back and starts FL Studio
- [x] PS5: check the installer: signed by Image-Line and unchanged; say so when the version is not tested yet
- [ ] Updates never by themselves, and a way back to the last FL Studio that worked
- [x] PS5: first start without a computer, full install and FL Studio (31 December 2026, one console), with Synthia (`art/README.md`) as the background: "Download from Image-Line" (from their own server, checked to be their file) or an installer from USB. Never bundled: their terms do not allow others to offer it.
- [ ] Store package: a zip of the app folder with the Windows runtime, a new contentVersion, a LICENSE file, a public repository

## Then, in this order
1. [ ] Sound devices: the Scarlett Solo as input and output, then DualSense headphones, HDMI and a USB headset. For each: is 512 clean, and how long is the delay?
2. [ ] Smaller buffers without crackling: 256, then 128, then 64. The app hands sound to the PS5 256 samples at a time (5.3 ms), so 64 needs a change there, not only a setting. Goal: the shortest measured delay that stays clean in a real project.
3. [ ] Easier to use: wheels that change with the window, your own wheel, settings in the touchpad menu, FL Studio starting at 512 with "Typing keyboard to piano" off, projects and exports to USB, a cleaner wheel look
4. [ ] Simple third-party plugins: free 64-bit VST3s that need no installer, license app or web page inside, one at a time

## Later
- [ ] MIDI keyboards
- [ ] Pad mode: finger drumming on the DualSense
- [ ] A Windows installer for FruityStation
- [ ] Home screen background: the pictures are in the app, but did not show on the test PS5, where FruityStation was added before they existed (ShadowMountPlus copies them only when it first adds an app; copying them to /user/appmeta by hand was not enough). See if a fresh install shows them.

## Choppy sound in big projects
The demo "Chan Gibbons x Ceebeaats - Time" is choppy at 512 and clean at 1024 (PS5, 31 December 2026), while the title takes every block on time and only about 3.3 of 16 cores are busy. First thing to try: `thread_scheduling = true` under `[runtime]` in the profile, which makes Windows thread priorities count. Untested with FL Studio.


## Agreed on 1 January 2027, in this order
1. [ ] Sound test of 0.7.1 (above)
2. [x] (works on the PS5, 1 January 2027; told apart by the session log's last lines instead of a marker file) Crash reports: each session leaves a marker that a normal exit clears. If it is still there at the next start, "FruityStation closed unexpectedly. Send a report?" with a QR code that opens a filled-in GitHub issue, and the full report saved to USB. Always asks first. No account names, file names, project names or license details in it. No GitHub key in the app. Later, if people use it: one-button send through a small relay
3. [ ] Samples from USB, in the touchpad menu: finds a folder called `Samples` on the stick (or pick any folder), choose what to copy, free space checked first, existing files skipped, continues after an interruption, exFAT. Samples, MIDI, presets and projects only, no programs or plugins. To check: making the folder show up in FL Studio's browser by itself. Later the other way: projects and exports to USB
4. [ ] Looks: Glassy (default), Matte and Modern, for the touchpad menu and all three wheels together, chosen under "Look" and remembered. Short fade and pop when opening and moving. Menu: blur the picture once when it opens. Wheel: blur a small copy a few times a second, and measure that it costs no sound; otherwise Matte becomes the default. If a look fails to draw, Matte takes over. Closing a stuck FL Studio works as before
5. [x] "Follow for updates" in the touchpad menu: a QR code straight to https://www.instagram.com/luvmyrice.fs (works on the PS5). The address is part of the app: if the account's name changes, run `menu/bake_qr.py` again and release an update

## Found on 1 January 2027 (PS5)
- Sound comes out of the Scarlett Solo 3rd gen, in the front USB-C port (0.7.1 test 3). First time.
- `thread_scheduling = true` alone did not fix the "Time" demo: still choppy at 512, on the TV and on the Scarlett.
- FL Studio lists no ASIO device. The installer starts `regsvr32` for the 64-bit driver, and a title cannot start a second program. So everyone has used the older Windows output, which has no inputs. `asio/asio.exe` registers it (`tools/asio_test.py`, untested on a PS5). If it works, the setup screen must do it after every install, and existing installs once
- Logs of that session: 37 minutes through the Scarlett with 0 packet errors, and 3 late blocks from our side. Its inputs carry a live signal. Unplugging and plugging back in works. The crash report read firmware 14.23 and FL Studio 26.2.3, and saved to USB.
- The crackle is made before our part: no silence in the sound we get, every block on time, 2.5 of 16 cores busy on average while playing (3.6 at most). That points at the older Windows output (dsound), which plays old sound again when a block is late, in steps of 10 ms. ASIO avoids it. If ASIO is not clean either, look at FL Studio's own threads next
- [x] ASIO (PS5, 1 January 2027): registered, the "Time" demo is clean at 512 through the Scarlett, and recording from its inputs works. From 0.7.1 test 4 on the title does it by itself before FL Studio's first start (confirmed on a fresh install)

## Before 0.7.1 goes out
1. [x] Fresh install on the PS5 (1 January 2027, test 5): all seven steps, with the ASIO step in it. Installing took 22 minutes
2. [ ] Version text without "test", release notes, `tools/publish.sh`, store
- [x] "What's new" (0.7.1 test 4): shown once after an update and kept in the touchpad menu. Every release must write its own: `menu_news` in `native/fruity_menu.h` and `docs/release-notes.md`; the tests fail when either names another version than `VERSION`
