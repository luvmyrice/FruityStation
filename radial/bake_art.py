"""Developer step: turns the prototype's slot list into art.h (names, shortcuts, icons, letters).
Needs Pillow, playwright with Chrome, and the Inter font (SIL Open Font License). usage: python3 radial/bake_art.py"""
import io, pathlib, re
from PIL import Image, ImageDraw, ImageFont
from playwright.sync_api import sync_playwright
HERE = pathlib.Path(__file__).resolve().parent
html = (HERE.parent / "prototype/radial-menu.html").read_text()
block = html[html.index("const A={"):html.index("const DEF=")]
acts = re.findall(r"^(\w+):\['([^']+)','([^']+)','([^']+)'\]", block, re.M)
ids = [a[0] for a in acts]
wheels = [re.findall(r"'(\w+)'", w) for w in re.search(r"const DEF=\[\[(.*?)\],\[(.*?)\],\[(.*?)\]\]", html).groups()]
def key(s):
    *mods, k = s.split("+"); m = sum({"Ctrl": 1, "Shift": 2, "Alt": 4}[x] for x in mods)
    return m, 0x20 if k == "Space" else 0x6F + int(k[1:]) if re.fullmatch(r"F\d+", k) else ord(k)
def nums(b): return ",".join(map(str, b))
out = ["/* Made by bake_art.py. Letters: Inter SemiBold, SIL Open Font License 1.1. */", f"enum {{ ACTIONS = {len(acts)}, ICON = 42, FIRST_TOOL = {ids.index('draw')} }};",
       "typedef struct { const char *id, *name, *keys; unsigned char mods, vk; } Action;", "static const Action action[ACTIONS] = {"]
out += ['  {"%s","%s","%s",%d,%d},' % (i, n, k, *key(k)) for i, n, k, _ in acts] + ["};"]
out.append("static const unsigned char default_layout[3][8] = {%s};" % ",".join("{" + nums(ids.index(x) for x in w) + "}" for w in wheels))
with sync_playwright() as p:
    b = p.chromium.launch(executable_path="/usr/bin/google-chrome", args=["--no-sandbox"]); pg = b.new_page(viewport={"width": 42 * len(acts), "height": 42})
    pg.set_content("<body style='margin:0;background:#000;display:flex'>" + "".join(f"<svg width=42 height=42 viewBox='0 0 48 48' fill=none stroke=#fff stroke-width=4.5 stroke-linecap=round stroke-linejoin=round><path d='{a[3]}'/></svg>" for a in acts))
    im = Image.open(io.BytesIO(pg.screenshot())).convert("L"); b.close()
out.append("static const unsigned char icon[ACTIONS][ICON * ICON] = {" + ",\n".join("{" + nums(im.crop((i * 42, 0, i * 42 + 42, 42)).tobytes()) + "}" for i in range(len(acts))) + "};")
out.append("typedef struct { int h, off[96]; unsigned char adv[95], w[95]; const unsigned char *px; } Font;")
for name, size in (("small", 21), ("big", 27)):
    f = ImageFont.truetype("/usr/share/fonts/opentype/inter/Inter-SemiBold.otf", size); h = size + 8; off, adv, w, px = [0], [], [], b""
    for c in map(chr, range(32, 127)):
        cw = max(1, int(f.getlength(c)) + 3); g = Image.new("L", (cw, h)); ImageDraw.Draw(g).text((1, 0), c, 255, f)
        px += g.tobytes(); off.append(len(px)); adv.append(round(f.getlength(c))); w.append(cw)
    out.append(f"static const unsigned char {name}_px[] = {{{nums(px)}}};\nstatic const Font {name} = {{ {h}, {{{nums(off)}}}, {{{nums(adv)}}}, {{{nums(w)}}}, {name}_px }};")
(HERE / "art.h").write_text("\n".join(out) + "\n")
