"""Cover = the game's own title screen lockup (LIVE badge, title, tagline) on the ink-navy background.
Run from the repo root: python docs/art/cover/title/make_title_cover.py
Palette from docs/ART.md; fonts Bungee + Nunito (OFL) from RawAssets/fonts."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ROOT = Path(__file__).resolve().parents[4]
FONTS = ROOT / "RawAssets" / "fonts"
OUT = Path(__file__).resolve().parent
W, H = 1260, 1000
BG, CREAM, LIVE, KEY = "#1C223F", "#FFF6E5", "#FF5A3C", "#FFE3B0"

bungee = lambda s: ImageFont.truetype(str(FONTS / "Bungee-Regular.ttf"), s)
nunito = lambda s: ImageFont.truetype(str(FONTS / "Nunito-Bold.ttf"), s)


def centered(d, y, text, font, fill):
    w = d.textlength(text, font=font)
    d.text(((W - w) / 2, y), text, font=font, fill=fill)


# Background: real in-game recon shot (HUD and editor chrome cropped out), darkened behind the text.
SRC = ROOT / "docs" / "art" / "shots" / "2026-11-15" / "recon_city_no_hud.png"  # 1920x1080, no HUD
CROP = (280, 0, 1641, 1080)  # 1.26 aspect, centred on the avenue; no upscale needed
city = Image.open(SRC).convert("RGB").crop(CROP).resize((W, H), Image.LANCZOS)
navy = Image.new("RGB", (W, H), BG)
mask = Image.new("L", (W, H))
md = ImageDraw.Draw(mask)
for y in range(H):  # strong in the text band, lighter at the top/bottom edges so the city shows
    t = 1 - abs(y - 520) / 520
    md.line([(0, y), (W, y)], fill=int(255 * (0.12 + 0.56 * min(1, t * 1.6))))
img = Image.composite(navy, city, mask)
d = ImageDraw.Draw(img)

# LIVE badge
bf = bungee(64)
bw = d.textlength("LIVE", font=bf)
pad_x, pad_y = 44, 20
bx0, by0 = (W - bw) / 2 - pad_x, 250
d.rounded_rectangle((bx0, by0, bx0 + bw + 2 * pad_x, by0 + 64 + 2 * pad_y + 14), radius=18, fill=LIVE)
d.text((bx0 + pad_x, by0 + pad_y), "LIVE", font=bf, fill=CREAM)

# Title (hard offset shadow in LIVE red for pop at thumbnail size)
size = 200
while d.textlength("LIVE AT NINE", font=bungee(size)) > 1020:  # fit with side margins
    size -= 4
tf = bungee(size)
tw = d.textlength("LIVE AT NINE", font=tf)
tx, ty = (W - tw) / 2, 430
d.text((tx + 8, ty + 8), "LIVE AT NINE", font=tf, fill=LIVE)
d.text((tx, ty), "LIVE AT NINE", font=tf, fill=CREAM)

# Tagline
tg = nunito(50)
SUB = "A DIRECTOR'S CUT"  # same line as the title screen
sf = bungee(54)
for dx, dy in ((4, 4), (-2, 3), (2, -2)):
    ImageDraw.Draw(img).text(((W - d.textlength(SUB, font=sf)) / 2 + dx, 668 + dy), SUB, font=sf, fill=BG)
centered(d, 668, SUB, sf, KEY)
for dx, dy in ((4, 4), (-2, 3), (2, -2)):  # ink shadow keeps the tagline readable over the city
    sh = ImageDraw.Draw(img)
    for y, t in ((755, "Edit the news."), (820, "The city becomes what you air.")):
        sh.text(((W - d.textlength(t, font=tg)) / 2 + dx, y + dy), t, font=tg, fill=BG)
centered(d, 755, "Edit the news.", tg, KEY)
centered(d, 820, "The city becomes what you air.", tg, KEY)

img.save(OUT / "cover_city_1260x1000.png")
img.resize((630, 500), Image.LANCZOS).save(OUT / "cover_city_630x500.png")
img.resize((315, 250), Image.LANCZOS).save(OUT / "cover_city_thumb_315x250.png")
print("ok", OUT)
