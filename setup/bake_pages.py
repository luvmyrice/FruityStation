"""Draws the setup program's pages (pages/<name>.jpg, and <name>-on.jpg with every button chosen) and pages.h.
Needs Pillow and the Inter fonts. usage: python3 setup/bake_pages.py"""
import pathlib, zlib
from PIL import Image, ImageDraw, ImageFont, ImageFilter
HERE = pathlib.Path(__file__).resolve().parent; W, H, S = 1920, 1080, 2
F = "/usr/share/fonts/opentype/inter/"
f = lambda n, s: ImageFont.truetype(F + n + ".otf", s * S)
WH, GR, OR, PK, TL = (246, 244, 255), (190, 180, 214), (255, 170, 50), (255, 45, 160), (98, 226, 230)
X, BY, BH, BW = 110, 590, 92, 640          # buttons: left, top of the first, height with its gap, width
PAGES = {   # title lines, text lines, buttons
 "home": (["Hey, I'm Synthia."], ["Let's get FL Studio on your PS5.", "Use the free trial or sign in with your own license.", "Only Image-Line's official installer works here."], ["Download from Image-Line", "Use a USB stick", "Close"]),
 "download": (["Downloading", "FL Studio"], ["Straight from Image-Line's server. About 1 GB."], ["Cancel"]),
 "check": (["Checking the", "installer"], ["Making sure it's Image-Line's original file."], []),
 "nousb": (["No installer found"], ["Get the Windows installer from image-line.com", "on any computer or phone, copy it to a USB stick,", "and plug it into the PS5. Don't rename or unzip it."], ["Look again", "Back"]),
 "ready": (["Ready to install"], ["Image-Line's own installer opens next.", "Keep the folders it suggests. It takes about", "20 minutes. After Finish, give me half a minute", "and I'll take over again."], ["Start", "Back"]),
 "untested": (["Not tested yet"], ["It's Image-Line's original file, but not a version", "we've tried on a PS5. It may not work yet.", "The version we tested is 26.2.3."], ["Install it anyway", "Back"]),
 "refused": (["I can't use this file"], ["It isn't signed by Image-Line, or it was changed.", "Download FL Studio free from image-line.com.", "The trial works too."], ["Back"]),
 "neterror": (["The download stopped"], ["Check the PS5's internet connection.", "What's already downloaded is kept."], ["Try again", "Back"]),
 "full": (["Not enough space"], ["FL Studio needs about 8 GB free to install.", "Delete something on the PS5 and try again."], ["Try again", "Back"]),
 "done": (["FL Studio is", "installed!"], ["It starts as the free trial. To use your license:", "Help > Unlock FL Studio > Unlock with account.", "Hold L1, R1 or R2 for the wheels."], ["Open FL Studio"]),
 "unfinished": (["The install didn't", "finish"], ["No problem. Run the installer again and it", "carries on with the files that are there."], ["Run the installer again", "Start over"]),
}
def background():
    src = Image.open(HERE.parent / "art/mascot.png").convert("RGB"); src = src.resize((W * S, H * S), Image.LANCZOS); move = 90 * S
    im = src.crop((0, 0, 1, H * S)).resize((W * S, H * S)); im.paste(src, (move, 0))   # a little to the right, clear of the buttons
    fade = Image.new("L", (W * S, 1))
    for x in range(W * S): t = min(1, max(0, (x / S - 420) / 380)); fade.putpixel((x, 0), int(150 * (1 - t * t * (3 - 2 * t))))
    im.paste((5, 3, 22), (0, 0), fade.resize((W * S, H * S)))
    d = ImageDraw.Draw(im); d.text((X * S, 1010 * S), "Unofficial. Not affiliated with Sony or Image-Line.", font=f("Inter-Regular", 20), fill=(150, 140, 178)); return im
def main():
    out = HERE / "pages"; out.mkdir(exist_ok=True); bg = background(); head = []
    logo = Image.open(HERE.parent / "app/icon0.png").convert("RGB").resize((84 * S, 84 * S), Image.LANCZOS); m = Image.new("L", logo.size, 0); ImageDraw.Draw(m).rounded_rectangle((0, 0, 84 * S - 1, 84 * S - 1), 18 * S, fill=255)
    bg.paste(logo, (X * S, 84 * S), m); ImageDraw.Draw(bg).text(((X + 106) * S, 126 * S), "FruityStation", font=f("InterDisplay-Bold", 34), fill=WH, anchor="lm")
    for name, (title, text, buttons) in PAGES.items():
        y = 236 if len(title) == 1 else 212
        im = bg.copy(); d = ImageDraw.Draw(im)
        for l in title: d.text((X * S, y * S), l, font=f("InterDisplay-Bold", 74), fill=WH); y += 84
        y += 20
        for l in text: d.text((X * S, y * S), l, font=f("Inter-Medium", 28), fill=GR); y += 42
        for on in (0, 1):
            p = im.copy(); q = ImageDraw.Draw(p)
            for i, b in enumerate(buttons):
                r = [X * S, (BY + i * BH) * S, (X + BW) * S, (BY + i * BH + 72) * S]
                q.rounded_rectangle(r, 18 * S, fill=OR if on else (34, 22, 62), outline=(255, 214, 140) if on else (84, 62, 130), width=2 * S)
                q.text(((X + 32) * S, (BY + i * BH + 36) * S), b, font=f("InterDisplay-Bold", 30), fill=(30, 14, 40) if on else WH, anchor="lm")
            p.resize((W, H), Image.LANCZOS).save(out / (name + ("-on" if on else "") + ".jpg"), quality=88, subsampling=0)
        head.append(f'    {{ L"{name}", {len(buttons)} }},')
    glyphs = Image.new("L", (95 * 40, 48)); g = ImageDraw.Draw(glyphs); font = ImageFont.truetype(F + "Inter-Medium.otf", 30)
    for i in range(95): g.text((i * 40 + 4, 36), chr(32 + i), font=font, fill=255, anchor="ls")
    glyphs.convert("RGB").save(out / "glyphs.jpg", quality=96, subsampling=0)
    head.append("};\nstatic const unsigned char glyph_width[95] = { " + ", ".join(str(round(font.getlength(chr(32 + i)))) for i in range(95)) + " };\n#if 0")
    # The first start, before Windows runs: drawn by the app itself (native/fruity_prepare.h), as plain pixels
    im = bg.copy(); d = ImageDraw.Draw(im)
    for i, l in enumerate(("Setting things up",)): d.text((X * S, 236 * S), l, font=f("InterDisplay-Bold", 74), fill=WH)
    for i, l in enumerate(("Only the first time. Give me a minute or two,", "and don't close FruityStation.")): d.text((X * S, (340 + i * 42) * S), l, font=f("Inter-Medium", 28), fill=GR)
    d.rectangle((X * S, 474 * S, (X + BW) * S - 1, 486 * S - 1), fill=(34, 22, 62)); im = im.resize((W, H), Image.LANCZOS)
    im.save(HERE / "first-start.jpg", quality=90); r, g, b = im.split()
    (HERE / "first-start.bgra.z").write_bytes(zlib.compress(Image.merge("RGBA", (b, g, r, Image.new("L", im.size, 0))).tobytes(), 9))
    (HERE / "pages.h").write_text("/* Made by bake_pages.py. */\nenum { " + ", ".join("PAGE_" + n.upper() for n in PAGES) + f", PAGES }};\nenum {{ BUTTON_X = {X}, BUTTON_Y = {BY}, BUTTON_STEP = {BH}, BUTTON_W = {BW}, BUTTON_H = 72 }};\nstatic const struct {{ const unsigned short *name; int buttons; }} pages[PAGES] = {{\n" + "\n".join(head) + "\n#endif\n")
main()
