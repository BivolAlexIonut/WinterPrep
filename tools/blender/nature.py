"""Trees, rocks, plants."""
import math
from lib import *

def _roots(m, r, n, c='bark'):
    for i in range(n):
        a = i * 6.283 / n + m.rng.uniform(-.3, .3); m.rod((math.cos(a) * r * .55, math.sin(a) * r * .55, r * 1.1), (math.cos(a) * r * 1.9, math.sin(a) * r * 1.9, -.07), r * .42, c, r2=r * .14, seg=5)
def _spruce(m, h, r, levels, per=6):
    m.caps = False
    R = m.rng; b = R.uniform(-.12, .12); pts = [Vector((b * math.sin(i * 1.1), b * math.cos(i * 1.4), h * .97 * i / 4)) for i in range(5)]; tr = .19 * h / 7
    for i in range(4): m.rod(pts[i], pts[i + 1], tr * (1 - i * .235), 'bark', r2=tr * (1 - (i + 1) * .235), seg=6, rough=.1)
    _roots(m, tr, 5); at = lambda z: pts[min(3, int(z / h * 4))].lerp(pts[min(4, int(z / h * 4) + 1)], (z / h * 4) % 1)
    for i in range(levels):
        t = i / (levels - 1); z = h * (.1 + .85 * t ** .92); L = r * (1 - t) ** .78 + .2; n = max(3, round(per * (1 - t * .5)))
        if t < .12 and h > 4: L *= .8
        for k in range(n):
            a = 6.283 * (k + .5 * (i % 2)) / n + R.uniform(-.25, .25); el = -.18 + t * .85 + R.uniform(-.1, .1); d = Vector((math.cos(a), math.sin(a), el)); m.card(k % 2, at(z) + Vector((0, 0, R.uniform(-.08, .08))), d, L * R.uniform(.88, 1.12), W=.60, droop=.24 * (1 - t), fold=.2, shade=(.32 + t * .2, .86 + t * .22), rows=1 if t > .7 else 2)
    m.card(0, pts[4] - Vector((0, 0, h * .06)), (0, 0, 1), h * .13, up=(1, 0, 0), W=.5, droop=0, shade=(.8, 1.05), rows=2); m.card(1, pts[4] - Vector((0, 0, h * .06)), (0, 0, 1), h * .13, up=(0, 1, 0), W=.5, droop=0, shade=(.8, 1.05), rows=2)
    return dict(ao=.5, ao_dist=.6)
@model
def spruce1(m): return _spruce(m, 7.4, 1.95, 13)
@model
def spruce2(m): return _spruce(m, 5.6, 1.6, 11)
@model
def spruce3(m): return _spruce(m, 8.9, 2.1, 15)
@model
def sapling(m): return _spruce(m, 2.0, .75, 7, 5)

def _pine(m, h):
    m.caps = False
    R = m.rng; b = R.uniform(-.4, .4); pts = [Vector((b * math.sin(i / 5 * 2.6), .22 * math.sin(i * 1.3), h * i / 5)) for i in range(6)]; r = .2 * h / 6.8
    for i in range(5): m.rod(pts[i], pts[i + 1], r * (1 - .15 * i), 'bark2' if i < 2 else 'barkpine', r2=r * (1 - .15 * (i + 1)), seg=6, rough=.1)
    _roots(m, r, 5, 'bark2')
    def tuft(p, s, up=.5):
        for k in range(7): a = k * 6.283 / 7 + R.random(); e = R.uniform(-.1, .75) + up * .3; m.card(2, p - Vector((0, 0, s * .12)), (math.cos(a), math.sin(a), e), s * R.uniform(.85, 1.1), W=.86, droop=.1, fold=.1, shade=(.5, 1.05), rows=1, nrm=p - Vector((0, 0, s * .5)), crop=.07)
        m.card(2, p, (.05, .05, 1), s * .9, up=(1, 0, 0), W=.86, droop=0, shade=(.6, 1.08), rows=1, nrm=p - Vector((0, 0, s * .5)), crop=.07)
    for i in range(8):
        a = i * 2.4 + R.uniform(-.3, .3); t = .5 + .44 * i / 8; k = t * 5; bp = pts[int(k)].lerp(pts[min(5, int(k) + 1)], k % 1); L = R.uniform(1.0, 1.6) * (1.35 - t * .75); mid = bp + Vector((math.cos(a) * L * .55, math.sin(a) * L * .55, L * .12)); tip = bp + Vector((math.cos(a) * L, math.sin(a) * L, L * .42))
        m.rod(bp, mid, .06, 'barkpine', r2=.045, seg=5); m.rod(mid, tip, .045, 'barkpine', r2=.02, seg=5); tuft(tip, R.uniform(.7, .9))
        if L > .9: q = mid + Vector((math.cos(a + 1) * .42, math.sin(a + 1) * .42, .3)); m.rod(mid, q, .03, 'barkpine', r2=.015, seg=4); tuft(q, R.uniform(.55, .7))
    tuft(pts[5], .95, 1)
    for i in range(3): a = i * 2.1 + 1; z = h * (.22 + .08 * i); m.rod((pts[1].x, pts[1].y, z), (pts[1].x + math.cos(a) * .5, pts[1].y + math.sin(a) * .5, z + .04), .028, 'dead', r2=.008, seg=4)
    return dict(ao=.5, ao_dist=.6)
@model
def pine1(m): return _pine(m, 7.0)
@model
def pine2(m): return _pine(m, 5.7)

def _birch(m, h):
    m.caps = False
    R = m.rng; lean = R.uniform(-.35, .35); P = lambda t: Vector((lean * t * t * 1.5, .1 * math.sin(t * 5), h * t))
    for i in range(6): a, b = P(i / 6), P((i + 1) / 6); m.rod(a, b, .135 - .019 * i, 'birch' if i else 'birch', r2=.135 - .019 * (i + 1), seg=6, rough=.05)
    _roots(m, .12, 4, 'birchmark')
    for i in range(6): t = R.uniform(.12, .6); a = R.random() * 6.28; p = P(t); rr = .135 - .114 * t; m.ico(.045, p + Vector((math.cos(a) * rr, math.sin(a) * rr, 0)), 'birchmark', (1, 1, .55), jitter=.12)
    for i in range(13):
        a = i * 2.4; t = .36 + .62 * i / 13; L = R.uniform(.85, 1.35) * (1.3 - t * .75); b = P(t); e = b + Vector((math.cos(a) * L * .8, math.sin(a) * L * .8, L * .78)); m.rod(b, e, .036, 'birchmark' if t > .55 else 'birch', r2=.014, seg=4)
        for k in range(4): u = .35 + .2 * k; aa = a + (1 if k % 2 else -1) * R.uniform(.3, 1.0); m.card(3, b.lerp(e, u), (math.cos(aa), math.sin(aa), R.uniform(.25, .8)), L * R.uniform(.75, 1.0), W=.78, droop=.16, fold=.05, shade=(.7, 1), rows=1, crop=.11)
    m.card(3, P(.96), (0, 0, 1), .9, up=(1, 0, 0), W=.78, droop=0, rows=2, crop=.11); m.card(3, P(.96), (.2, 0, 1), .9, up=(0, 1, 0), W=.78, droop=0, rows=2, crop=.11)
    return dict(ao=.35)
@model
def birch1(m): return _birch(m, 5.8)
@model
def birch2(m): return _birch(m, 4.7)

@model
def deadtree(m):
    m.caps = False
    R = m.rng; pts = [Vector((0, 0, 0)), Vector((.05, .02, 1.6)), Vector((-.06, .08, 3.0)), Vector((.1, .02, 4.2)), Vector((.05, .1, 4.9))]
    for i in range(4): m.rod(pts[i], pts[i + 1], .23 - .05 * i, 'dead', r2=.23 - .05 * (i + 1), seg=6, rough=.16)
    _roots(m, .22, 5, 'dead')
    for i in range(10):
        a = i * 2.4; z = 1.2 + 3.2 * i / 10; L = R.uniform(.5, 1.15) * (1.35 - z / 5); b = pts[int(z / 1.4)].lerp(pts[min(4, int(z / 1.4) + 1)], (z / 1.4) % 1); e = b + Vector((math.cos(a) * L, math.sin(a) * L, R.uniform(-.05, .45))); m.rod(b, e, .05, 'dead', r2=.012, seg=5)
        for k in range(2): aa = a + (1 if k else -1) * .7; m.card(7, b.lerp(e, .5 + .3 * k), (math.cos(aa), math.sin(aa), .3), L * .8, W=.8, droop=.05, fold=.04, shade=(.8, 1), rows=2, crop=.1)
    m.ico(.1, (.16, -.12, 1.1), 'leather2', (1, .6, 1.2), jitter=.1)
@model
def stump(m):
    m.cyl(.27, .2, .34, color='bark', seg=8, cap='woodend'); _roots(m, .2, 6); m.rod((.1, .08, .33), (.12, .09, .42), .02, 'woodend', r2=.004, seg=4)
@model
def log(m):
    m.log((-1.0, 0, .17), (1.0, 0, .17), .17, 'bark', 8); m.rod((-.3, .1, .28), (-.36, .22, .42), .035, 'bark', seg=5, cap='woodend'); m.rod((.45, -.1, .26), (.5, -.2, .36), .026, 'bark', seg=5, cap='woodend')
@model
def bush_juniper(m):
    R = m.rng
    for i in range(6): a = i * 1.05; m.rod((0, 0, 0), (math.cos(a) * .3, math.sin(a) * .3, .5), .03, 'bark', r2=.01, seg=4)
    for i in range(30): a = i * 2.4; q = i / 30; m.card(4, (math.cos(a) * .1, math.sin(a) * .1, .05), (math.cos(a) * (.18 + q * .75), math.sin(a) * (.18 + q * .75), 1.05 - q * .45), R.uniform(.75, 1.15) * (1.12 - q * .3), W=.5, droop=.05, fold=.12, shade=(.35, 1), rows=2, crop=.2)
def _bush(m, berries, tint, n=16, seed=0):
    R = m.rng
    for i in range(26): a = i * 2.4; q = math.sqrt(i / 26); m.card(5, (math.cos(a) * .08 * q, math.sin(a) * .08 * q, 0), (math.cos(a) * (.2 + q), math.sin(a) * (.2 + q), 1.0 - q * .5), R.uniform(.38, .55), W=.72, droop=.12, fold=.12, shade=(.42 * tint, 1 * tint), rows=2, crop=.12)
    if berries:
        for i in range(n): a = i * 2.39996; r = .06 + .38 * math.sqrt(i / n); m.ico(.036, (math.cos(a) * r, math.sin(a) * r, .47 - r * .42 + R.uniform(0, .05)), berries, sub=1, mat='plain')
@model
def bush_lingon(m): _bush(m, 'berry', 1, 26)
@model
def bush_lingon_e(m): _bush(m, None, .9)
@model
def bush_cloud(m): _bush(m, 'cloud', .82, 14)
@model
def bush_cloud_e(m): _bush(m, None, .74)
@model
def reeds(m):
    R = m.rng
    for i in range(11): a = i * 2.4; r = .3 * math.sqrt(i / 11); m.card(6, (math.cos(a) * r, math.sin(a) * r, -.03), (math.cos(a) * .22, math.sin(a) * .22, 1), R.uniform(.8, 1.2), up=(math.cos(a), math.sin(a), 0), W=.94, droop=.04, fold=.06, shade=(.55, 1.05), rows=2, nrm=Vector((0, 0, -1)), crop=.03)
    for i in range(5): a = i * 1.3; q = (math.cos(a) * .22, math.sin(a) * .22); m.rod((q[0] * .5, q[1] * .5, 0), (q[0], q[1], 1.12), .009, 'straw', seg=4); m.rod((q[0] * .97, q[1] * .97, 1.02), (q[0] * 1.03, q[1] * 1.03, 1.2), .026, 'leather', seg=6)
@model
def tuft(m):
    R = m.rng
    for i in range(5): a = i * 1.257; m.card(6, (math.cos(a) * .05, math.sin(a) * .05, -.03), (math.cos(a) * .16, math.sin(a) * .16, 1), R.uniform(.42, .62), up=(math.cos(a), math.sin(a), 0), W=.7, droop=.05, fold=.04, shade=(.7, 1.1), rows=2, nrm=Vector((0, 0, -2)), crop=.1)
@model
def twigs(m):
    for i, (x, y, a) in enumerate([(0, 0, 20), (.2, .12, 95)]): m.push((x, y, .015), (0, 0, a)); m.rod((-.18, 0, 0), (.2, .02, .012), .009, 'bark2', r2=.004, seg=4); m.pop()
    m.ico(.035, (-.1, .16, .03), 'leather2', (1, 1, 1.5), (80, 0, 30), jitter=.05)
@model
def pebbles(m):
    for i, (x, y, r) in enumerate([(0, 0, .09), (.17, .08, .06), (-.12, .13, .05), (.05, -.16, .07)]): m.ico(r, (x, y, r * .3), ['stone', 'stone2', 'stone3'][i % 3], (1.2, 1, .65), jitter=.07)

def _rock(m, r, c, sc=(1, .85, .7), sub=2):
    m.hard = 34; m.ico(r, (0, 0, r * .25), c, sc, sub=sub, jitter=.17, flat=-r * .3, vary=.07)
@model
def rock1(m): _rock(m, .62, 'stone'); m.ico(.3, (.6, .2, .1), 'stone2', (1, 1, .7), jitter=.12)
@model
def rock2(m): _rock(m, .75, 'stone2', (1.1, .8, .85)); m.ico(.34, (-.6, -.3, .12), 'stone', (1, 1, .8), jitter=.12)
@model
def boulder(m): _rock(m, 1.5, 'stone', (1.1, .95, .95)); m.ico(.6, (1.3, .5, .2), 'stone2', jitter=.12); m.ico(.45, (-1.1, .9, .15), 'stone3', jitter=.12)
def _vein(m, vein, r=.8):
    _rock(m, r, 'stonedk', (1.05, .9, .85))
    R = m.rng
    for i in range(11):
        a = i * 2.4; el = R.uniform(.15, 1.2)
        p = Vector((math.cos(a) * math.cos(el) * 1.05, math.sin(a) * math.cos(el) * .9, math.sin(el) * .85)) * r * .97 + Vector((0, 0, r * .25))
        m.ico(R.uniform(.09, .17), p, vein, sub=0 if i % 2 else 1, jitter=.2, vary=.15)
@model
def rock_iron(m): _vein(m, 'ore')
@model
def rock_coal(m): _vein(m, 'coal')
@model
def pick_stick(m):
    for i, (a, x) in enumerate([(10, -.05), (65, .08), (-35, .02)]):
        m.push(rot=(0, 0, a)); m.rod((-.42 + x, .02 * i, .05 + .04 * i), (.42, 0, .06 + .03 * i), .03, 'bark2', r2=.018, seg=5)
        m.rod((.1, 0, .07 + .03 * i), (.25, .14, .12), .014, 'bark2', r2=.006, seg=4); m.pop()
@model
def pick_stone(m):
    m.ico(.17, (0, 0, .07), 'stone3', (1.2, .9, .7), jitter=.12); m.ico(.12, (.24, .1, .05), 'stone', (1, 1, .7), jitter=.12); m.ico(.1, (.05, -.2, .04), 'stone2', (1.2, 1, .7), jitter=.12)
@model
def mushroom_chaga(m):
    m.log((-.35, 0, .12), (.35, 0, .12), .11, 'birch'); 
    for i in range(3): m.ico(.09, (-.18 + .18 * i, -.09, .17), 'furdk', (1, .8, .8), jitter=.2)
    m.ico(.05, (.0, -.15, .2), 'cloud', jitter=.2)
@model
def snowdrift(m):
    m.ico(1, (0, 0, -.1), 'snow', (1.5, .8, .42), sub=2, jitter=.04, flat=-.05)

# ---------- mountain country
@model
def windfall(m):
    """an old trunk brought down by the wind, root plate still attached"""
    R = m.rng; m.rod((-1.5, 0, .34), (.3, .04, .27), .24, 'bark', r2=.19, seg=9, rough=.12); m.rod((.3, .04, .27), (2.2, -.1, .2), .19, 'bark', r2=.11, seg=9, rough=.12, cap='woodend')
    for i in range(9): a = i * .7; m.rod((-1.5, 0, .36), (-1.72 + R.uniform(-.12, .1), math.cos(a) * R.uniform(.5, .85), .36 + math.sin(a) * R.uniform(.45, .8)), .09, 'bark2', r2=.02, seg=5)
    m.ico(.42, (-1.62, 0, .32), 'leather2', (.35, 1.15, 1.0), sub=2, jitter=.16)
    for i in range(6): x = -.4 + i * .42; a = R.uniform(-.9, .9); m.rod((x, 0, .4), (x + .1, math.sin(a) * .55, .42 + math.cos(a) * .4), .028, 'dead', r2=.008, seg=4)
    for i in range(7): m.ico(.12, (-1.1 + i * .42, R.uniform(-.06, .1), .46 - i * .028), 'turf', (1.5, .8, .3), sub=1, jitter=.2)
@model
def scrub(m):
    """dwarf birch and willow, bare twigs with a few russet leaves"""
    m.caps = False; R = m.rng
    for i in range(7): a = i * .9; m.rod((0, 0, -.03), (math.cos(a) * .24, math.sin(a) * .24, .42), .016, 'birchmark', r2=.006, seg=4)
    for i in range(15): a = i * 2.4; q = math.sqrt(i / 15); m.card(7, (math.cos(a) * .08 * q, math.sin(a) * .08 * q, 0), (math.cos(a) * (.2 + q), math.sin(a) * (.2 + q), 1.05 - q * .3), R.uniform(.55, .85), W=.8, droop=.05, fold=.05, shade=(.75, 1.05), rows=2, crop=.1)
    for i in range(6): a = i * 2.4 + 1; m.card(5, (math.cos(a) * .12, math.sin(a) * .12, .1), (math.cos(a) * .7, math.sin(a) * .7, .9), .3, W=.6, droop=.1, fold=.1, shade=(.6, 1.0), rows=1, crop=.12)
def _slab(m, x, y, h, r, a, c='stonedk'):
    m.hard = 26; R = m.rng; n = 7; lv = 5; V = []; F = []; lean = R.uniform(-.16, .16)
    for k in range(lv):
        t = k / (lv - 1); rr = r * (1 - .52 * t ** 1.6)
        for i in range(n): q = i * 2 * math.pi / n; w = 1 + R.uniform(-.17, .17); V.append((x + math.cos(q + a) * rr * w * 1.15 + lean * t * h, y + math.sin(q + a) * rr * w * .8, -.35 + t * (h + .35) + (R.uniform(-.16, .16) * h * (.3 if k < lv - 1 else .16) if k else 0)))
    for k in range(lv - 1):
        for i in range(n): j = (i + 1) % n; F += [(k * n + i, k * n + j, (k + 1) * n + j, (k + 1) * n + i)]
    top = [V[(lv - 1) * n + i] for i in range(n)]; V.append((sum(v[0] for v in top) / n, sum(v[1] for v in top) / n, max(v[2] for v in top) + r * .16)); F += [((lv - 1) * n + i, (lv - 1) * n + (i + 1) % n, lv * n) for i in range(n)]; m.poly(V, F, c, vary=.08, mat='cliff')
@model
def crag(m):
    """a tooth of bedrock as tall as a house"""
    _slab(m, 0, 0, 3.4, 1.25, .3); _slab(m, 1.0, .5, 2.1, .85, 1.1, 'stone2'); _slab(m, -.95, -.35, 1.5, .8, 2.2, 'stonedk'); m.ico(.42, (.5, -1.15, .12), 'stone2', (1.2, 1, .8), sub=2, jitter=.16); m.ico(.3, (-1.4, .6, .08), 'stone', sub=2, jitter=.16)
@model
def iceblock(m):
    m.hard = 25; R = m.rng
    for i in range(7): a = i * 2.4; r = .5 * math.sqrt(i / 7); h = 1.7 - r * 1.5 + R.uniform(-.2, .3); m.rod((math.cos(a) * r, math.sin(a) * r, -.1), (math.cos(a) * r * 1.7, math.sin(a) * r * 1.7, h), .3 - r * .2, 'ice', r2=.05, seg=6, rough=.18, mat='plain')
