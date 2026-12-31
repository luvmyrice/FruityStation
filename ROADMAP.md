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
- [ ] PS5: Image-Line's installer runs (`tools/installer_test.py`), and the FL Studio it installs opens
- [ ] First start: "Download from Image-Line" (from their own server, checked to be their file) or an installer from USB. Never bundled: their terms do not allow others to offer it.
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
- [ ] Home screen background
