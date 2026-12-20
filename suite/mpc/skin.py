#!/usr/bin/env python3
"""The MPC ports' look, drawn to match the desktop plugins (shared/station: the suite's dark gunmetal panels, Aether's
light theme, Gagaku's lacquer).

  knob_strip(theme, accent, bipolar, size)   a 127-frame film strip of the desktop knob (dark face, coloured value arc
                                             on a recessed track, white pointer)
  page_background(...)                       one touch page: the textured window, a raised panel behind each column of
                                             controls with the desktop's panel header ("- OSCILLATOR 1      HZ-01")

Used by build.py; everything is drawn here (Pillow), nothing is copied from the MPC firmware.
"""
import math, os, random
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..'))
FONTS = os.path.join(REPO, 'shared', 'station', 'fonts')

W, H = 1280, 628
SLOT_X = [23, 343, 663, 983]
SLOT_Y = [45, 196, 346, 497]
SLOT_W, SLOT_H = 278, 107

THEMES = {
    # shared/station/Station.h
    'station': dict(hull=0xff17181b, module=0xff1f2125, moduleLow=0xff15161a, hairline=0xff2e3036, well=0xff08090b,
                    track=0xff2e3036, ink=0xffefede6, dim=0xffa6a49c, faint=0xff7a7872, knobTop=0xff3a3c41,
                    knobBot=0xff16171a, pointer=0xffefede6, speckle=True),
    # Aether's own editor: light, white knobs, orange arcs
    'aether': dict(hull=0xffeceef2, module=0xffffffff, moduleLow=0xfff7f8fa, hairline=0xffdcdfe5, well=0xffe4e7ec,
                   track=0xffe2e5ea, ink=0xff1c1e22, dim=0xff5e626a, faint=0xff8a8f98, knobTop=0xffffffff,
                   knobBot=0xffdfe2e7, pointer=0xff1c1e22, speckle=False),
    # Gagaku: black lacquer, gold leaf
    'gagaku': dict(hull=0xff120a05, module=0xff22150b, moduleLow=0xff140c06, hairline=0xff3d2a17, well=0xff0b0603,
                   track=0xff3a2716, ink=0xfff3ead6, dim=0xffc9b48e, faint=0xff8f7a58, knobTop=0xff3a2414,
                   knobBot=0xff0e0805, pointer=0xffffe1a0, speckle=True),
}


def rgba(c):
    return ((c >> 16) & 255, (c >> 8) & 255, c & 255, (c >> 24) & 255)


def mix(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(4))


def font(name, size):
    return ImageFont.truetype(os.path.join(FONTS, name), size)


# ------------------------------------------------------------------ knobs
def _knob_frame(th, accent, size, value, bipolar, ss=4):
    S = size * ss
    im = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cx = cy = S / 2
    r_out = S * 0.47
    ring_w = S * 0.075
    a0, a1 = 135.0, 405.0                      # 7:30 to 4:30, clockwise (PIL angles: 0 = 3 o'clock, clockwise)
    box = [cx - r_out + ring_w / 2, cy - r_out + ring_w / 2, cx + r_out - ring_w / 2, cy + r_out - ring_w / 2]
    d.arc(box, a0, a1, fill=rgba(th['track']), width=int(ring_w))
    acc = rgba(accent)
    if bipolar:
        mid = (a0 + a1) / 2
        v = a0 + (a1 - a0) * value
        lo, hi = (v, mid) if v < mid else (mid, v)
        if hi - lo > 0.5:
            d.arc(box, lo, hi, fill=acc, width=int(ring_w))
    else:
        v = a0 + (a1 - a0) * value
        if v - a0 > 0.5:
            d.arc(box, a0, v, fill=acc, width=int(ring_w))
    # the knob body: a soft shadow, then a vertical gradient disc with a thin rim
    r_k = S * 0.33
    shadow = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).ellipse([cx - r_k, cy - r_k + S * 0.03, cx + r_k, cy + r_k + S * 0.03], fill=(0, 0, 0, 150))
    shadow = shadow.filter(ImageFilter.GaussianBlur(S * 0.03))
    im.alpha_composite(shadow)
    body = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    top, bot = rgba(th['knobTop']), rgba(th['knobBot'])
    # gradient by masking a linear ramp with a disc
    ramp = Image.new('RGBA', (S, S))
    rd = ImageDraw.Draw(ramp)
    for y in range(S):
        t = min(1.0, max(0.0, (y - (cy - r_k)) / (2 * r_k)))
        rd.line([(0, y), (S, y)], fill=mix(top, bot, t))
    mask = Image.new('L', (S, S), 0)
    ImageDraw.Draw(mask).ellipse([cx - r_k, cy - r_k, cx + r_k, cy + r_k], fill=255)
    body.paste(ramp, (0, 0), mask)
    ImageDraw.Draw(body).ellipse([cx - r_k, cy - r_k, cx + r_k, cy + r_k], outline=rgba(th['hairline']), width=max(1, int(S * 0.012)))
    im.alpha_composite(body)
    # pointer
    ang = math.radians(a0 + (a1 - a0) * value)
    r1, r2 = r_k * 0.35, r_k * 0.86
    d = ImageDraw.Draw(im)
    d.line([(cx + r1 * math.cos(ang), cy + r1 * math.sin(ang)), (cx + r2 * math.cos(ang), cy + r2 * math.sin(ang))],
           fill=rgba(th['pointer']), width=max(2, int(S * 0.04)))
    return im.resize((size, size), Image.LANCZOS)


def knob_strip(theme, accent, bipolar, size, path, frames=127):
    th = THEMES[theme]
    strip = Image.new('RGBA', (size, size * frames), (0, 0, 0, 0))
    for f in range(frames):
        strip.paste(_knob_frame(th, accent, size, f / (frames - 1), bipolar), (0, f * size))
    strip.save(path, optimize=True)


# ------------------------------------------------------------------ pages
def _texture(th, seed):
    im = Image.new('RGBA', (W, H), rgba(th['hull']))
    if th['speckle']:
        rnd = random.Random(seed)
        d = ImageDraw.Draw(im)
        base = rgba(th['hull'])
        for _ in range(900):   # the desktop's flaked-metal speckle
            x, y = rnd.randrange(W), rnd.randrange(H)
            k = rnd.choice((10, 14, 20, 28))
            c = tuple(min(255, base[i] + k) for i in range(3)) + (255,)
            d.point((x, y), fill=c)
        for _ in range(70):
            x, y = rnd.randrange(W), rnd.randrange(H)
            d.ellipse([x, y, x + 1.6, y + 1.6], fill=(255, 255, 255, rnd.randrange(25, 70)))
    return im


def page_background(path, theme, accent, columns, titles, code, first_index, seed=1, display=None):
    """columns: rows used per column (0 = no panel). titles: one per column."""
    th = THEMES[theme]
    im = _texture(th, seed)
    ss = 2
    over = Image.new('RGBA', (W * ss, H * ss), (0, 0, 0, 0))
    d = ImageDraw.Draw(over)
    f_title = font('Orbitron_500Medium.ttf', 15 * ss)
    f_code = font('IBMPlexMono_400Regular.ttf', 13 * ss)
    k = first_index
    for c, rows in enumerate(columns):
        if rows <= 0:
            continue
        x0, x1 = SLOT_X[c] - 13, SLOT_X[c] + SLOT_W + 13
        y0, y1 = 6, SLOT_Y[rows - 1] + SLOT_H + 12
        R = 14
        # drop shadow
        sh = Image.new('RGBA', (W * ss, H * ss), (0, 0, 0, 0))
        ImageDraw.Draw(sh).rounded_rectangle([x0 * ss, (y0 + 4) * ss, x1 * ss, (y1 + 4) * ss], R * ss, fill=(0, 0, 0, 120 if theme != 'aether' else 40))
        over.alpha_composite(sh.filter(ImageFilter.GaussianBlur(5 * ss)))
        # panel gradient
        panel = Image.new('RGBA', (W * ss, H * ss), (0, 0, 0, 0))
        ramp = Image.new('RGBA', ((x1 - x0) * ss, (y1 - y0) * ss))
        rd = ImageDraw.Draw(ramp)
        top, bot = rgba(th['module']), rgba(th['moduleLow'])
        for y in range((y1 - y0) * ss):
            rd.line([(0, y), ((x1 - x0) * ss, y)], fill=mix(top, bot, y / max(1, (y1 - y0) * ss - 1)))
        mask = Image.new('L', ramp.size, 0)
        ImageDraw.Draw(mask).rounded_rectangle([0, 0, ramp.size[0] - 1, ramp.size[1] - 1], R * ss, fill=255)
        panel.paste(ramp, (x0 * ss, y0 * ss), mask)
        pd = ImageDraw.Draw(panel)
        pd.rounded_rectangle([x0 * ss, y0 * ss, x1 * ss, y1 * ss], R * ss, outline=rgba(th['hairline']), width=2)
        # header: accent dash, title in caps, panel code on the right
        ty = (y0 + 20) * ss
        pd.rounded_rectangle([(x0 + 16) * ss, ty - 2 * ss, (x0 + 30) * ss, ty + 2 * ss], 2 * ss, fill=rgba(accent))
        title = (titles[c] if c < len(titles) else '') or ''
        pd.text(((x0 + 40) * ss, ty), title.upper(), font=f_title, fill=rgba(th['dim']), anchor='lm')
        pd.text(((x1 - 16) * ss, ty), f'{code}-{k:02d}', font=f_code, fill=rgba(th['faint']), anchor='rm')
        over.alpha_composite(panel)
        k += 1
    if display:
        sh = Image.new('RGBA', (W * ss, H * ss), (0, 0, 0, 0))
        ImageDraw.Draw(sh).rounded_rectangle([DX * ss, (DY + 4) * ss, (DX + DW) * ss, (DY + DH + 4) * ss], 14 * ss, fill=(0, 0, 0, 120 if theme != 'aether' else 40))
        over.alpha_composite(sh.filter(ImageFilter.GaussianBlur(5 * ss)))
        draw_display_panel(ImageDraw.Draw(over), th, accent, display[0], f'{code}-{k:02d}', ss)
        st = display[1] if len(display) > 1 else None
        if st == 'keyboard':
            draw_keyboard(ImageDraw.Draw(over), ((SX + 24) * ss, (SY + SH - 190) * ss, (SX + SW - 24) * ss, (SY + SH - 40) * ss), ss, accent)
        elif st == 'bars':
            od = ImageDraw.Draw(over)
            n = 32; bx0, by1 = (SX + 26) * ss, (SY + SH - 40) * ss; bw = (SW - 52) * ss / n
            for i in range(n):
                h = (0.25 + 0.75 * abs(math.sin(i * 0.7 + 1.3)) * math.exp(-i / 26)) * 200 * ss
                od.rounded_rectangle([bx0 + i * bw + 2 * ss, by1 - h, bx0 + (i + 1) * bw - 2 * ss, by1], 2 * ss,
                                     fill=rgba(accent)[:3] + (int(120 + 135 * (1 - i / n)),))
        elif st == 'grid':
            _grid(ImageDraw.Draw(over), (SX * ss, SY * ss, (SX + SW) * ss, (SY + SH) * ss), ss, th)
        k += 1
    im.alpha_composite(over.resize((W, H), Image.LANCZOS))
    im.convert('RGB').save(path, optimize=True)
    return k


# ------------------------------------------------------------------ displays (the desktop's centre screens)
# A display fills columns 3-4 (x 663, y 45, 598 x 559 on the touch page) and is a film strip that follows one parameter.
DX, DY, DW, DH = 650, 6, 624, 612          # the display panel over columns 3-4
SX, SY, SW, SH = DX + 16, DY + 42, DW - 32, DH - 58   # its recessed screen: the param-following art goes here


def draw_display_panel(im_draw, th, accent, title, sub, ss):
    """The display's panel and empty screen, part of the page background."""
    d = im_draw
    R = 14 * ss
    d.rounded_rectangle([DX * ss, DY * ss, (DX + DW) * ss, (DY + DH) * ss], R, fill=rgba(th['module']), outline=rgba(th['hairline']), width=2)
    ty = (DY + 20) * ss
    d.rounded_rectangle([(DX + 16) * ss, ty - 2 * ss, (DX + 30) * ss, ty + 2 * ss], 2 * ss, fill=rgba(accent))
    d.text(((DX + 40) * ss, ty), title.upper(), font=font('Orbitron_500Medium.ttf', 15 * ss), fill=rgba(th['dim']), anchor='lm')
    d.text(((DX + DW - 16) * ss, ty), sub.upper(), font=font('IBMPlexMono_400Regular.ttf', 13 * ss), fill=rgba(th['faint']), anchor='rm')
    d.rounded_rectangle([SX * ss, SY * ss, (SX + SW) * ss, (SY + SH) * ss], 10 * ss, fill=rgba(th['well']), outline=rgba(th['hairline']), width=2)


def display_strip(path, theme, accent, frames, draw, h=None, ss=2):
    """frames pictures of the screen (transparent, drawn over the well), one per step of the parameter."""
    th = THEMES[theme]
    h = h or SH
    strip = Image.new('RGBA', (SW, h * frames), (0, 0, 0, 0))
    for f in range(frames):
        t = f / max(1, frames - 1)
        im = Image.new('RGBA', (SW * ss, h * ss), (0, 0, 0, 0))
        draw(im, ImageDraw.Draw(im), (0, 0, SW * ss, h * ss), ss, t, f, th, accent)
        strip.paste(im.resize((SW, h), Image.LANCZOS), (0, f * h))
    strip.save(path, optimize=True)


def _glow_line(im, pts, accent, ss, width=3):
    g = Image.new('RGBA', im.size, (0, 0, 0, 0))
    gd = ImageDraw.Draw(g)
    gd.line(pts, fill=rgba(accent)[:3] + (110,), width=width * 4 * ss, joint='curve')
    g = g.filter(ImageFilter.GaussianBlur(5 * ss))
    im.alpha_composite(g)
    ImageDraw.Draw(im).line(pts, fill=rgba(accent), width=width * ss, joint='curve')


def _grid(d, box, ss, th, cols=4, rows=4):
    x0, y0, x1, y1 = box
    for i in range(1, cols):
        x = x0 + (x1 - x0) * i / cols
        d.line([(x, y0 + 8 * ss), (x, y1 - 8 * ss)], fill=rgba(th['hairline']), width=ss)
    for j in range(1, rows):
        y = y0 + (y1 - y0) * j / rows
        d.line([(x0 + 8 * ss, y), (x1 - 8 * ss, y)], fill=rgba(th['hairline']), width=ss)


def _big_text(d, box, ss, th, accent, label, name, sub=''):
    x0, y0, x1, y1 = box
    d.text((x0 + 26 * ss, y0 + 34 * ss), label.upper(), font=font('Orbitron_500Medium.ttf', 14 * ss), fill=rgba(th['faint']), anchor='lm')
    f = 46
    while f > 20 and font('Orbitron_700Bold.ttf', f * ss).getlength(name) > (x1 - x0) - 52 * ss:
        f -= 2
    d.text((x0 + 26 * ss, y0 + 80 * ss), name, font=font('Orbitron_700Bold.ttf', f * ss), fill=rgba(th['ink']), anchor='lm')
    if sub:
        d.text((x0 + 26 * ss, y0 + 126 * ss), sub, font=font('IBMPlexMono_400Regular.ttf', 15 * ss), fill=rgba(th['dim']), anchor='lm')


def draw_wave_scope(shape_of):
    """A scope like Haze's: shape_of(t) -> function(phase 0..1) -> -1..1."""
    def draw(im, d, box, ss, t, idx, th, accent):
        x0, y0, x1, y1 = box
        _grid(d, box, ss, th)
        f = shape_of(t)
        pts = []
        n = 360
        for i in range(n + 1):
            ph = i / n * 2.0
            pts.append((x0 + 20 * ss + (x1 - x0 - 40 * ss) * i / n, (y0 + y1) / 2 - f(ph % 1.0) * (y1 - y0) * 0.32))
        _glow_line(im, pts, accent, ss)
    return draw


def haze_shape(t):
    """Haze's oscillator morph, sine > triangle > saw > pulse (o1wave 0..3)."""
    v = t * 3
    i = min(2, int(v)); f = v - i
    shapes = [lambda p: math.sin(2 * math.pi * p),
              lambda p: 1 - 4 * abs(p - 0.5) if True else 0,
              lambda p: 2 * p - 1 if p < 0.98 else 1 - (p - 0.98) / 0.02 * 2,
              lambda p: 0.85 if p < 0.5 else -0.85]
    tri = lambda p: 4 * p - 1 if p < 0.5 else 3 - 4 * p
    shapes[1] = lambda p: tri((p + 0.25) % 1.0)
    a, b = shapes[i], shapes[i + 1]
    return lambda p: a(p) * (1 - f) + b(p) * f


def draw_filter_curve(lo, hi):
    """A low-pass response for a cutoff from lo to hi Hz (log)."""
    def draw(im, d, box, ss, t, idx, th, accent):
        x0, y0, x1, y1 = box
        _grid(d, box, ss, th, cols=6, rows=4)
        fc = lo * (hi / lo) ** t
        pts = []
        for i in range(301):
            f = 20 * (20000 / 20) ** (i / 300)
            r = f / fc
            mag = 1 / math.sqrt(1 + r ** 8) * (1 + 0.6 * math.exp(-((math.log(r)) ** 2) / 0.02))
            db = 20 * math.log10(max(1e-4, mag))
            y = y0 + 60 * ss + (-(db) / 48) * (y1 - y0 - 100 * ss)
            pts.append((x0 + 20 * ss + (x1 - x0 - 40 * ss) * i / 300, min(y1 - 20 * ss, y)))
        _glow_line(im, pts, accent, ss)
        lab = f'{fc / 1000:.2f} kHz' if fc >= 1000 else f'{fc:.0f} Hz'
        d.text((x1 - 24 * ss, y0 + 30 * ss), 'CUTOFF ' + lab, font=font('IBMPlexMono_500Medium.ttf', 16 * ss), fill=rgba(th['dim']), anchor='rm')
    return draw


def draw_keyboard(d, box, ss, accent, lit_seed=0):
    kx0, ky0, kx1, ky1 = box
    whites = 22
    w = (kx1 - kx0) / whites
    for i in range(whites):
        lit = (i * 7 + lit_seed * 3) % 11 == 0
        d.rounded_rectangle([kx0 + i * w + ss, ky0, kx0 + (i + 1) * w - ss, ky1], 3 * ss, fill=rgba(accent) if lit else (222, 216, 202, 255))
    for i in range(whites - 1):
        if i % 7 in (2, 6):
            continue
        bx = kx0 + (i + 1) * w - w * 0.3
        d.rounded_rectangle([bx, ky0, bx + w * 0.6, ky0 + (ky1 - ky0) * 0.6], 2 * ss, fill=(20, 20, 22, 255))


def draw_named(names, label, subs=None, keyboard=False, plain=False):
    """A 'now playing' screen: the chosen name big, with a little keyboard or nothing under it."""
    def draw(im, d, box, ss, t, idx, th, accent):
        x0, y0, x1, y1 = box
        _big_text(d, box, ss, th, accent, label, names[idx], (subs[idx] if subs else ''))
        if plain:
            return
        if keyboard:
            draw_keyboard(d, (x0 + 24 * ss, y1 - 190 * ss, x1 - 24 * ss, y1 - 40 * ss), ss, accent, idx)
        else:
            # a level meter of bars, like the desktop's displays
            n = 32
            bx0, by1 = x0 + 26 * ss, y1 - 40 * ss
            bw = (x1 - x0 - 52 * ss) / n
            for i in range(n):
                h = (0.25 + 0.75 * abs(math.sin(i * 0.7 + idx * 1.3)) * math.exp(-i / 26)) * 170 * ss
                d.rounded_rectangle([bx0 + i * bw + 2 * ss, by1 - h, bx0 + (i + 1) * bw - 2 * ss, by1], 2 * ss,
                                    fill=rgba(accent)[:3] + (int(120 + 135 * (1 - i / n)),))
    return draw


def draw_pad_map(roles, layouts):
    """Strike: the sixteen pads as the MPC's 4 x 4 grid (A13-A16 on top), labelled for the chosen Pad Layout."""
    def draw(im, d, box, ss, t, idx, th, accent):
        x0, y0, x1, y1 = box
        d.text((x0 + 26 * ss, y0 + 30 * ss), 'PAD LAYOUT  ' + layouts[idx][0].upper(), font=font('Orbitron_500Medium.ttf', 14 * ss), fill=rgba(th['dim']), anchor='lm')
        gx0, gy0, gx1, gy1 = x0 + 22 * ss, y0 + 56 * ss, x1 - 22 * ss, y1 - 22 * ss
        cw, ch = (gx1 - gx0) / 4, (gy1 - gy0) / 4
        for p in range(16):
            r, c = 3 - p // 4, p % 4
            px0, py0 = gx0 + c * cw + 5 * ss, gy0 + r * ch + 5 * ss
            px1, py1 = px0 + cw - 10 * ss, py0 + ch - 10 * ss
            hot = p in (0, 1, 3)
            d.rounded_rectangle([px0, py0, px1, py1], 9 * ss, fill=rgba(th['module']), outline=rgba(accent) if hot else rgba(th['hairline']), width=2 * ss if hot else ss)
            d.text((px0 + 10 * ss, py0 + 16 * ss), f'A{p + 1:02d}', font=font('IBMPlexMono_500Medium.ttf', 13 * ss), fill=rgba(accent), anchor='lm')
            d.text((px1 - 10 * ss, py0 + 16 * ss), layouts[idx][1][p], font=font('IBMPlexMono_400Regular.ttf', 12 * ss), fill=rgba(th['faint']), anchor='rm')
            d.text((px0 + 10 * ss, py1 - 18 * ss), roles[p], font=font('Orbitron_500Medium.ttf', 13 * ss), fill=rgba(th['ink']), anchor='lm')
    return draw


def draw_pixel_wave(names):
    """Pixel: the console channel's wave, drawn in chunky steps."""
    def wave(name, p):
        if name.startswith('Pulse'):
            duty = {'Pulse 12': 0.125, 'Pulse 25': 0.25, 'Pulse 50': 0.5}[name]
            return 0.8 if p < duty else -0.8
        if name == 'Triangle':
            v = 4 * p - 1 if p < 0.5 else 3 - 4 * p
            return round(v * 7.5) / 7.5 * 0.8
        if name == 'Saw':
            return round((2 * p - 1) * 7.5) / 7.5 * 0.8
        if name == 'Noise':
            return (((int(p * 64) * 1103515245 + 12345) >> 8) % 1000) / 500 - 1
        k = {'Sine': [1], 'Organ': [1, 0.5, 0.33], 'Bell': [1, 0, 0, 0.6, 0, 0.3], 'Reed': [1, 0.7, 0.5, 0.35], 'Hollow': [1, 0, 0.5, 0, 0.3],
             'Growl': [1, 0.8, 0.2, 0.6], 'Metal': [1, 0, 0, 0, 0.7, 0, 0.5]}.get(name, [1])
        v = sum(a * math.sin(2 * math.pi * (i + 1) * p) for i, a in enumerate(k)) / sum(k)
        return round(v * 7.5) / 7.5 * 0.8

    def draw(im, d, box, ss, t, idx, th, accent):
        x0, y0, x1, y1 = box
        _grid(d, box, ss, th, cols=8, rows=4)
        name = names[idx]
        pts = []
        n = 128
        for i in range(n + 1):
            ph = (i // 2 * 2) / n * 2
            pts.append((x0 + 20 * ss + (x1 - x0 - 40 * ss) * i / n, (y0 + y1) / 2 - wave(name, ph % 1.0) * (y1 - y0) * 0.3))
        step = []
        for a, b in zip(pts, pts[1:]):
            step += [a, (b[0], a[1])]
        _glow_line(im, step, accent, ss)
        d.text((x1 - 24 * ss, y0 + 30 * ss), name.upper(), font=font('Orbitron_500Medium.ttf', 16 * ss), fill=rgba(th['dim']), anchor='rm')
    return draw
