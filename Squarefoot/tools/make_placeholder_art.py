"""
Draws the 25 placeholder growth stages for the Squarefoot creature.

5 forms (egg, sprout, pup, walker, elder) x 5 sizes each = 25 stages.
Writes 128x128 black/white PNGs to art/stage_00.png ... art/stage_24.png
and a preview sheet to art/preview_all_stages.png.

Replace any PNG with your own drawing, then run png_to_header.py.

Needs: pip install pillow
Run from the project folder:  python tools/make_placeholder_art.py
"""
import os
from PIL import Image, ImageDraw

SIZE = 128          # final sprite size on the e-paper
SS = 4              # draw 4x bigger, then shrink, for smooth 1-bit edges
C = SIZE * SS       # canvas size while drawing
LINE = 3 * SS       # outline thickness (3 px on screen)
BLACK, WHITE = 0, 255

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "art")


def ell(d, cx, cy, rx, ry, fill=WHITE, width=LINE):
    d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=fill, outline=BLACK, width=width)


def leaf(d, x, y, length, angle_dir=1, w=None):
    """Simple leaf: a pointed ellipse, leaning left (-1) or right (+1)."""
    import math
    w = w or length * 0.5
    # lens shape: pointed at base and tip. u runs 0 (base) -> 1 (tip)
    pts = []
    for i in range(21):
        u = i / 20
        pts.append((w / 2 * 4 * u * (1 - u), -length * u))
    for i in range(20, -1, -1):
        u = i / 20
        pts.append((-w / 2 * 4 * u * (1 - u), -length * u))
    ang = math.radians(35 * angle_dir)

    def rot(px, py):
        return (x + px * math.cos(ang) - py * math.sin(ang),
                y + px * math.sin(ang) + py * math.cos(ang))

    d.polygon([rot(px, py) for px, py in pts], fill=WHITE, outline=BLACK, width=LINE)
    d.line([rot(0, 0), rot(0, -length * 0.75)], fill=BLACK, width=max(SS, LINE // 2))


def eyes(d, cx, cy, spread, r, sleepy=False):
    for sx in (-1, 1):
        ex = cx + sx * spread
        if sleepy:
            d.arc([ex - r, cy - r, ex + r, cy + r], 200, 340, fill=BLACK, width=LINE)
        else:
            d.ellipse([ex - r, cy - r, ex + r, cy + r], fill=BLACK)
            hr = r * 0.35
            d.ellipse([ex - r * 0.35 - hr, cy - r * 0.4 - hr, ex - r * 0.35 + hr, cy - r * 0.4 + hr],
                      fill=WHITE)


def smile(d, cx, cy, w):
    d.arc([cx - w, cy - w * 0.7, cx + w, cy + w * 0.7], 20, 160, fill=BLACK, width=LINE)


def antler(d, x, y, h, side, branches):
    """Branching antler rising from (x, y). side = -1 left, +1 right."""
    top = (x + side * h * 0.35, y - h)
    d.line([(x, y), top], fill=BLACK, width=LINE + SS)
    for i in range(branches):
        t = 0.35 + 0.5 * i / max(1, branches - 1) if branches > 1 else 0.6
        bx = x + (top[0] - x) * t
        by = y + (top[1] - y) * t
        d.line([(bx, by), (bx + side * h * 0.32, by - h * 0.22)], fill=BLACK, width=LINE)


def feet(d, cx, base, spread, r):
    for sx in (-1, 1):
        ell(d, cx + sx * spread, base, r * 1.2, r * 0.7)


# ---------- the five forms (drawn at full size, centred) ---------------

def draw_egg(d, step):
    cx, cy = C / 2, C * 0.56
    ell(d, cx, cy, C * 0.30, C * 0.38)
    # speckles
    spots = [(-0.05, 0.12, 0.04), (0.14, 0.17, 0.025), (-0.17, 0.05, 0.022)]
    if step < 4:  # top spots make room for the peeking eyes at step 4
        spots += [(-0.12, -0.15, 0.035), (0.10, -0.05, 0.03)]
    for (ox, oy, r) in spots:
        d.ellipse([cx + ox * C - r * C, cy + oy * C - r * C, cx + ox * C + r * C, cy + oy * C + r * C],
                  fill=BLACK)
    # cracks appear as it gets closer to hatching
    if step >= 2:
        pts = [(cx - C * 0.22, cy - C * 0.18), (cx - C * 0.12, cy - C * 0.10),
               (cx - C * 0.05, cy - C * 0.20), (cx + C * 0.04, cy - C * 0.12)]
        if step >= 3:
            pts += [(cx + C * 0.12, cy - C * 0.22), (cx + C * 0.22, cy - C * 0.14)]
        d.line(pts, fill=BLACK, width=LINE, joint="curve")
    if step >= 4:
        eyes(d, cx, cy - C * 0.02, C * 0.08, C * 0.03)   # peeking through


def draw_sprout(d, step):
    cx, cy = C / 2, C * 0.62
    feet(d, cx, cy + C * 0.27, C * 0.13, C * 0.06)
    ell(d, cx, cy, C * 0.33, C * 0.29)
    # stem + leaves on head
    d.line([(cx, cy - C * 0.29), (cx, cy - C * 0.40)], fill=BLACK, width=LINE)
    leaf(d, cx, cy - C * 0.38, C * 0.16, 1)
    if step >= 2:
        leaf(d, cx, cy - C * 0.38, C * 0.14, -1)
    eyes(d, cx, cy - C * 0.03, C * 0.11, C * 0.045)
    smile(d, cx, cy + C * 0.08, C * 0.05)
    if step >= 3:  # blush marks
        for sx in (-1, 1):
            d.line([(cx + sx * C * 0.20, cy + C * 0.06), (cx + sx * C * 0.24, cy + C * 0.03)],
                   fill=BLACK, width=SS * 2)


def draw_pup(d, step):
    cx, cy = C / 2, C * 0.60
    # tail
    d.arc([cx + C * 0.18, cy - C * 0.05, cx + C * 0.45, cy + C * 0.25], 180, 330, fill=BLACK,
          width=LINE * 2)
    feet(d, cx, cy + C * 0.30, C * 0.16, C * 0.065)
    # ears
    for sx in (-1, 1):
        d.polygon([(cx + sx * C * 0.12, cy - C * 0.24), (cx + sx * C * 0.30, cy - C * 0.42),
                   (cx + sx * C * 0.30, cy - C * 0.16)], fill=WHITE, outline=BLACK, width=LINE)
    ell(d, cx, cy, C * 0.34, C * 0.31)
    d.line([(cx, cy - C * 0.31), (cx + C * 0.02, cy - C * 0.42)], fill=BLACK, width=LINE)
    leaf(d, cx + C * 0.02, cy - C * 0.41, C * 0.15, 1)
    leaf(d, cx + C * 0.02, cy - C * 0.41, C * 0.13, -1)
    eyes(d, cx, cy - C * 0.03, C * 0.12, C * 0.05)
    # little nose + mouth
    d.ellipse([cx - C * 0.02, cy + C * 0.05, cx + C * 0.02, cy + C * 0.08], fill=BLACK)
    smile(d, cx, cy + C * 0.10, C * 0.04)
    if step >= 3:  # belly patch
        ell(d, cx, cy + C * 0.18, C * 0.12, C * 0.08, width=SS * 2)


def draw_walker(d, step):
    cx, cy = C / 2, C * 0.60
    # legs
    for sx in (-1, 1):
        d.rounded_rectangle([cx + sx * C * 0.20 - C * 0.06, cy + C * 0.12,
                             cx + sx * C * 0.20 + C * 0.06, cy + C * 0.36],
                            radius=C * 0.04, fill=WHITE, outline=BLACK, width=LINE)
    # tail
    d.arc([cx + C * 0.22, cy - C * 0.15, cx + C * 0.48, cy + C * 0.15], 200, 360, fill=BLACK,
          width=LINE * 2)
    # antlers (behind head)
    antler(d, cx - C * 0.10, cy - C * 0.25, C * 0.22 + step * C * 0.01, -1, 1 + step // 2)
    antler(d, cx + C * 0.10, cy - C * 0.25, C * 0.22 + step * C * 0.01, 1, 1 + step // 2)
    ell(d, cx, cy, C * 0.36, C * 0.29)
    eyes(d, cx, cy - C * 0.05, C * 0.13, C * 0.05)
    d.ellipse([cx - C * 0.025, cy + C * 0.04, cx + C * 0.025, cy + C * 0.075], fill=BLACK)
    smile(d, cx, cy + C * 0.09, C * 0.045)
    # moss tufts on back
    for i in range(2 + step // 2):
        tx = cx - C * 0.25 + i * C * 0.11
        d.arc([tx - C * 0.04, cy - C * 0.33, tx + C * 0.04, cy - C * 0.25], 180, 360,
              fill=BLACK, width=LINE)


def draw_elder(d, step):
    cx, cy = C / 2, C * 0.62
    for sx in (-1, 1):
        d.rounded_rectangle([cx + sx * C * 0.22 - C * 0.065, cy + C * 0.10,
                             cx + sx * C * 0.22 + C * 0.065, cy + C * 0.35],
                            radius=C * 0.04, fill=WHITE, outline=BLACK, width=LINE)
    # big branching antlers with leaves
    for sx in (-1, 1):
        antler(d, cx + sx * C * 0.12, cy - C * 0.24, C * 0.30, sx, 3)
        tip = (cx + sx * C * 0.12 + sx * C * 0.30 * 0.35, cy - C * 0.24 - C * 0.30)
        leaf(d, tip[0], tip[1] + C * 0.02, C * 0.11, sx)
        if step >= 2:
            leaf(d, cx + sx * C * 0.24, cy - C * 0.38, C * 0.09, -sx)
    ell(d, cx, cy, C * 0.38, C * 0.28)
    # wise, sleepy eyes and a beard of moss
    eyes(d, cx, cy - C * 0.06, C * 0.14, C * 0.05, sleepy=True)
    d.ellipse([cx - C * 0.025, cy + C * 0.01, cx + C * 0.025, cy + C * 0.045], fill=BLACK)
    smile(d, cx, cy + C * 0.06, C * 0.04)
    # fluffy chin fur: a row of little scallops
    r = C * 0.035
    for i in range(4):
        x0 = cx - 3 * r + i * 2 * r
        d.arc([x0 - r, cy + C * 0.13 - r, x0 + r, cy + C * 0.13 + r], 0, 180, fill=BLACK, width=LINE)
    if step >= 3:  # flowers on the back
        for fx in (-0.22, 0.20):
            x0, y0 = cx + fx * C, cy - C * 0.24
            for k in range(5):
                import math
                a = k / 5 * math.pi * 2
                ell(d, x0 + math.cos(a) * C * 0.025, y0 + math.sin(a) * C * 0.025, C * 0.018,
                    C * 0.018, width=SS * 2)
            d.ellipse([x0 - C * 0.012, y0 - C * 0.012, x0 + C * 0.012, y0 + C * 0.012], fill=BLACK)
    if step >= 4:  # the crown star: final form
        x0, y0 = cx, cy - C * 0.47
        import math
        pts = []
        for k in range(10):
            r = C * (0.06 if k % 2 == 0 else 0.025)
            a = -math.pi / 2 + k * math.pi / 5
            pts.append((x0 + math.cos(a) * r, y0 + math.sin(a) * r))
        d.polygon(pts, fill=BLACK)


FORMS = [draw_egg, draw_sprout, draw_pup, draw_walker, draw_elder]


def render_stage(stage):
    form, step = divmod(stage, 5)
    # each form starts at 62% size and grows to 100% across its 5 steps
    scale = 0.62 + 0.38 * step / 4
    full = Image.new("L", (C, C), WHITE)
    FORMS[form](ImageDraw.Draw(full), step)
    s = int(C * scale)
    small = full.resize((s, s), Image.LANCZOS)
    canvas = Image.new("L", (C, C), WHITE)
    canvas.paste(small, ((C - s) // 2, C - s))       # stand on the ground line
    out = canvas.resize((SIZE, SIZE), Image.LANCZOS)
    return out.point(lambda v: 0 if v < 150 else 255, "1")


def main():
    os.makedirs(OUT, exist_ok=True)
    sheet = Image.new("1", (SIZE * 5 + 6 * 8, SIZE * 5 + 6 * 8), 1)
    for st in range(25):
        img = render_stage(st)
        img.save(os.path.join(OUT, f"stage_{st:02d}.png"))
        r, c = divmod(st, 5)
        sheet.paste(img, (8 + c * (SIZE + 8), 8 + r * (SIZE + 8)))
    sheet.save(os.path.join(OUT, "preview_all_stages.png"))
    print("Wrote 25 stages and preview to", os.path.normpath(OUT))


if __name__ == "__main__":
    main()
