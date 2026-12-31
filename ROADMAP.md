# Roadmap

Order agreed on 30 December 2026: tests first, polish after.

## Now: tests
- [ ] GitHub build of `crypt32.dll` (first run failed on two missing header files, fixed in 0.4.2)
- [ ] Full app package, opened on the Mac with `app/test_on_mac.sh`
- [ ] Mac: every slot of the three wheels does what it says
- [ ] PS5: probe package (sound, timing, windows, controller)
- [ ] PS5: FL Studio opens, plays, saves and reopens a project

## Next: needed for a controller
- [ ] FL Studio starts with "Typing keyboard to piano" off. It is no use with a controller and turns R, L and the tool letters into notes.
      To find out: where FL Studio keeps the setting (compare its settings before and after the button is clicked).
- [ ] The wheels inside the PS5 app, using `radial/core.h`
- [ ] Projects, Exports and Samples folders; export to USB

## Backburner: polish, after the tests
- [ ] Own boot screen every time the app starts: basic controller guide, tips, hints and FAQ. One press skips it.
- [ ] Cleaner, more modern look for the radial menu
- [ ] Home screen art, loading screen, settings (sound delay, pointer speed, layout), clear error messages
