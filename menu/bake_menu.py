"""Developer step: makes native/fruity_menu_art.h (letters and logo of the touchpad menu).
Needs Pillow and the Inter font (SIL Open Font License). usage: python3 menu/bake_menu.py <output file>"""
import pathlib, sys
from PIL import Image, ImageDraw, ImageFont
ROOT = pathlib.Path(__file__).resolve().parent.parent; INTER = "/usr/share/fonts/opentype/inter/Inter-%s.otf"
def nums(b): return ",".join(map(str, b))
out = ["/* Made by menu/bake_menu.py. Letters: Inter, SIL Open Font License 1.1. Font comes from fruity_radial_art.h. */"]
for name, face, size in (("body", "Regular", 22), ("item", "SemiBold", 26), ("label", "SemiBold", 21), ("title", "Bold", 40)):
    f = ImageFont.truetype(INTER % face, size); h = size + 10; off, adv, w, px = [0], [], [], b""
    for c in map(chr, range(32, 127)):
        cw = max(1, int(f.getlength(c)) + 3); g = Image.new("L", (cw, h)); ImageDraw.Draw(g).text((1, 0), c, 255, f)
        px += g.tobytes(); off.append(len(px)); adv.append(round(f.getlength(c))); w.append(cw)
    out.append(f"static const unsigned char menu_{name}_px[] = {{{nums(px)}}};\nstatic const Font menu_{name} = {{ {h}, {{{nums(off)}}}, {{{nums(adv)}}}, {{{nums(w)}}}, menu_{name}_px }};")
n = 132; im = Image.open(ROOT / "app/icon0.png").convert("RGB").resize((n, n), Image.LANCZOS)
out.append(f"enum {{ MENU_LOGO = {n} }};\nstatic const unsigned char menu_logo[MENU_LOGO * MENU_LOGO * 3] = {{{nums(im.tobytes())}}};")
pathlib.Path(sys.argv[1]).write_text("\n".join(out) + "\n")
