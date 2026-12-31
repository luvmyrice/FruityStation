# The setup screen

`setup.exe` is a small Windows program that FruityStation runs on the PS5. It downloads FL Studio's Windows installer from
Image-Line's own address, or copies it from a USB stick (`flstudio_win*.exe` in the top folder or in `FruityStation`), checks
the signature and Image-Line's name on it, and hands it to the app. It never unpacks or changes the installer.

- `setup.c`, `build.sh`: the program. `bake_pages.py`: draws the pages in `pages/` (Inter font, Synthia from `art/`).
- The app starts one program at a time: `next.profile` and `then.profile` in `C:\FruityStation` say what comes next (`fruity_session.h` in `app/fixed-profile.patch`).

- **Whose file is it?** Windows' own check, then the certificate chain (DigiCert's key, `digicert_key.h`, or a root the console trusts), then Image-Line's name.
  The chain matters: Wine answers yes for a home-made certificate too, and cracked files with one in the name "Image Line" exist.

## The first start
`make_app.py --store` puts an empty Windows folder into the app (`fruity/`). The app copies it to `/data/fruitystation` on its first
start and gives it its own MachineGuid (`fruity_prepare.h`, in `app/fixed-profile.patch`). It never touches a folder that is there.

**Tested on a PS5 (one console):** the first start, the download from Image-Line, the certificate chain of the real installer, a full
install, the way back to setup and FL Studio, and an installer from a USB stick (before the chain check was added).
**Tested on a PC only:** lost connections, changed, unsigned and home-made files.
