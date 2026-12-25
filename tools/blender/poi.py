"""Landmarks."""
import math
from lib import *

def _planked(m, w, d, h, c, trim='white', z=0, n=None):
    m.box((w, d, h), (0, 0, z + h / 2), c)
    n = n or int(w / .35)
    for s in (-1, 1):
        for i in range(n + 1): m.box((.05, .05, h), (-w / 2 + w * i / n, s * d / 2, z + h / 2), c, vary=.12)
        k = int(d / .35)
        for i in range(k + 1): m.box((.05, .05, h), (s * w / 2, -d / 2 + d * i / k, z + h / 2), c, vary=.12)
        for t in (-1, 1): m.box((.16, .16, h), (s * w / 2, t * d / 2, z + h / 2), trim)
def _roof(m, w, d, h, z, c='stonedk', over=.4, turf=False, trim='white'):
    """ridge along X"""
    from buildings import snowcap
    a = math.atan2(h, d / 2); L = (d / 2 + over) / math.cos(a); W = w / 2 + over
    for s in (-1, 1):
        cy = s * (d / 2 + over) / 2; cz = z + h - (d / 2 + over) / 2 * math.tan(a); m.box((w + over * 2, L, .14), (0, cy, cz + .06), 'turf' if turf else c, (-s * math.degrees(a), 0, 0), vary=0)
        for i in range(5): m.box((w + over * 2 + .02, L / 5 - .02, .05), (0, s * (d / 2 + over) * (i + .5) / 5, z + h - (d / 2 + over) * (i + .5) / 5 * math.tan(a) + .16), ('turf2' if i % 2 else 'turf') if turf else c, (-s * math.degrees(a), 0, 0), vary=.12)
        for t in (-1, 1): m.box((.08, L, .24), (t * W, cy, cz + .08), trim, (-s * math.degrees(a), 0, 0))
        e = d / 2 + over; m.push((0, 0, 0), (0, 0, 0 if s < 0 else 180)); snowcap(m, W - .06, -e, 0, z + h - e * math.tan(a) + .17, z + h + .17, .2, eave=True, sides=True, nx=max(8, int(w * 1.6)), ny=9, icicles=int(w * 2.6)); m.pop()
    m.rod((-W + .08, 0, z + h + .22), (W - .08, 0, z + h + .22), .17, 'snow', seg=7)
def _gab(m, w, d, h, z, c):
    for s in (-1, 1): m.push((s * w / 2, 0, z), (0, 0, 90)); m.extrude([(-d / 2, 0), (d / 2, 0), (0, h)], .1, color=c); m.pop()
def _win(m, x, y, z, rot=0, lit=False, s=.7):
    m.push((x, y, z), (0, 0, rot)); m.box((s + .14, .08, s + .14), color='white'); m.box((s, .1, s), color='glow' if lit else 'navy', glow=.5 if lit else 0, vary=0); m.box((.05, .12, s), color='white'); m.box((s, .12, .05), color='white'); m.pop()

@model
def rorbu(m):
    """red fisherman's cabin on stilts"""
    for x in (-2, 0, 2):
        for y in (-1.5, 1.5): m.rod((x, y, -1.2), (x, y, .4), .12, 'dead')
    m.box((5.4, 5, .16), (0, -.6, .36), 'dead'); m.push((0, 0, .4)); _planked(m, 4.6, 3.4, 2.3, 'red'); _gab(m, 4.6, 3.4, 1.5, 2.3, 'red'); _roof(m, 4.6, 3.4, 1.5, 2.3)
    m.box((.95, .12, 1.9), (.2, -1.74, .95), 'white'); m.box((.8, .14, 1.8), (.2, -1.75, .92), 'navy'); _win(m, -1.3, -1.73, 1.3); _win(m, 1.5, -1.73, 1.3); _win(m, 2.33, 0, 1.3, 90); _win(m, -2.33, 0, 1.3, 90)
    m.box((.5, .5, 1.1), (-1.2, .5, 3.9), 'stone2'); m.pop(); m.box((1.2, .8, .2), (.2, -3.4, .12), 'dead')
@model
def farmhouse(m):
    """abandoned farm, white, part of the roof gone"""
    m.box((7.2, 4.8, .4), (0, 0, .15), 'stone2'); m.push((0, 0, .3)); _planked(m, 6.8, 4.4, 2.6, 'white', 'cream'); _gab(m, 6.8, 4.4, 2.0, 2.6, 'white'); _roof(m, 6.8, 4.4, 2.0, 2.6, 'stone2', trim='cream')
    m.box((1.1, .12, 2.0), (0, -2.24, 1.0), 'cream'); m.box((.9, .14, 1.9), (0, -2.25, .95), 'green'); m.box((1.8, 1.0, .25), (0, -2.8, 0), 'stone')
    for x in (-2.4, -1.3, 1.3, 2.4): _win(m, x, -2.23, 1.4)
    for y in (-1, 1): _win(m, 3.43, y, 1.4, 90); _win(m, -3.43, y, 1.4, 90)
    _win(m, 3.45, 0, 3.4, 90, s=.6); m.box((.6, .6, 1.3), (1.5, 0, 4.7), 'red2'); m.box((1.6, 1.1, .05), (-2.2, 1.5, 4.0), 'black', (-42, 0, 8)); m.pop()
@model
def stabbur(m):
    """storehouse on pillars"""
    for x in (-1.2, 1.2):
        for y in (-1.1, 1.1): m.cyl(.22, .16, .6, (x, y, 0), 'stone', seg=7); m.box((.55, .55, .1), (x, y, .64), 'stone3')
    m.push((0, 0, .7)); 
    for i in range(6): m.rod((-1.5, -1.3, .13 + .27 * i), (1.5, -1.3, .13 + .27 * i), .14, 'wooddark', seg=7, cap='woodend'); m.rod((-1.5, 1.3, .13 + .27 * i), (1.5, 1.3, .13 + .27 * i), .14, 'wooddark', seg=7, cap='woodend'); m.rod((-1.3, -1.5, .2 + .27 * i), (-1.3, 1.5, .2 + .27 * i), .14, 'wooddark', seg=7, cap='woodend'); m.rod((1.3, -1.5, .2 + .27 * i), (1.3, 1.5, .2 + .27 * i), .14, 'wooddark', seg=7, cap='woodend')
    _planked(m, 3.4, 3.4, 1.5, 'wood2', 'wooddark', 1.65); _gab(m, 3.4, 3.4, 1.3, 3.15, 'wood2'); _roof(m, 3.4, 3.4, 1.3, 3.15, turf=True, trim='wooddark'); m.box((.8, .1, 1.4), (0, -1.44, .8), 'red2'); m.pop(); m.box((.9, .8, .3), (0, -2.1, .15), 'stone2')
@model
def stavechurch(m):
    """stave church with stacked roofs and dragon heads"""
    m.box((9, 6.6, .5), (0, 0, .15), 'stone2')
    tiers = [(8.0, 5.6, 1.9, .4, 1.3), (5.8, 3.7, 1.7, 2.7, 1.5), (3.0, 2.3, 1.4, 5.0, 1.3), (1.5, 1.3, 1.2, 7.0, 1.0)]
    for i, (w, d, h, z, rh) in enumerate(tiers):
        _planked(m, w, d, h, 'wooddark', 'leather2', z); _gab(m, w, d, rh, z + h, 'wooddark'); _roof(m, w, d, rh, z + h, 'bark', .45, trim='leather2')
        for s in (-1, 1):
            x = s * (w / 2 + .45); zz = z + h + rh
            p = [(x, 0, zz), (x + s * .35, 0, zz + .35), (x + s * .4, 0, zz + .75), (x + s * .75, 0, zz + .85)]
            for a, b in zip(p, p[1:]): m.rod(a, b, .1, 'leather2', r2=.07, seg=5)
            m.rod(p[2], (x + s * .2, 0, zz + 1.0), .05, 'leather2', r2=.01, seg=4)
    m.cyl(.75, .02, 2.4, (0, 0, 9.0), 'bark', (0, 0, 45), seg=4); m.rod((0, 0, 11.2), (0, 0, 12), .04, 'gold'); m.box((.4, .05, .06), (0, 0, 11.7), 'gold')
    m.box((1.4, .2, 1.9), (0, -2.85, 1.35), 'leather'); m.box((1.1, .24, 1.7), (0, -2.86, 1.25), 'red2'); m.box((1.8, 1.2, .3), (0, -3.6, .15), 'stone')
    m.extrude([(-1.1, 2.2), (0, 3.2), (1.1, 2.2)], .9, (0, -3.0, 0.1), 'bark')
    for x in (-2.6, 2.6): _win(m, x, -2.83, 1.5, s=.45)
@model
def lavvu(m):
    """Sami tent"""
    n = 24; R = 2.3; H = 3.3; m.mat = 'weave'; m.hard = 60
    for i in range(n):
        a, b = 2 * math.pi * i / n - math.pi / 2 + .0, 2 * math.pi * (i + 1) / n - math.pi / 2; k = .12
        c = 'cream' if i // 2 % 2 else 'furlt'
        if i in (0, n - 1): c = 'hide'
        P = lambda a, t: (math.cos(a) * R * (1 - t * (1 - k)), math.sin(a) * R * (1 - t * (1 - k)), H * t)
        m.poly([P(a, 0), P(b, 0), P(b, 1), P(a, 1)], [(0, 1, 2, 3)], c, two=True); m.poly([P(a, .05), P(b, .05), P(b, .11), P(a, .11)], [(0, 1, 2, 3)], 'red'); 
        m.poly([tuple(q * 1.012 if j < 2 else q for j, q in enumerate(P(a, .05))), tuple(q * 1.012 if j < 2 else q for j, q in enumerate(P(b, .05))), tuple(q * 1.012 if j < 2 else q for j, q in enumerate(P(b, .11))), tuple(q * 1.012 if j < 2 else q for j, q in enumerate(P(a, .11)))], [(0, 1, 2, 3)], 'blue' if i // 2 % 2 else 'red')
        if i % 2 == 0: m.rod(P(a, .9), (-math.cos(a) * .35, -math.sin(a) * .35, H + .75), .035, 'birch', seg=5, mat='birch')
@model
def shipwreck(m):
    """iron steamer frozen in the ice, listing"""
    m.push((0, 0, -.3), (0, 10, 0))
    L, W = 9, 2.6; ys = [-L, -L * .8, -L * .5, 0, L * .5, L * .82, L]; ws = [.05, .5, .85, 1, 1, .85, .5]
    V = []; 
    for y, w in zip(ys, ws): V += [(-W * w, y, 2.6 + (.8 if y < -L * .6 else 0)), (-W * w * .7, y, -.4), (W * w * .7, y, -.4), (W * w, y, 2.6 + (.8 if y < -L * .6 else 0))]
    F = []
    for i in range(len(ys) - 1):
        a, b = i * 4, i * 4 + 4; F += [(a, b, b + 1, a + 1), (a + 1, b + 1, b + 2, a + 2), (a + 2, b + 2, b + 3, a + 3)]
    n = len(V) - 4; F += [(n, n + 3, n + 2, n + 1)]
    m.poly(V, F, 'irondk', two=True, vary=.12); m.poly([(x * 1.01, y, z * .35 + .1) for x, y, z in V], [f for i, f in enumerate(F[:-1]) if i % 3 != 1], 'rust', two=True)
    D = [(-W * w * .97, y, 2.0) for y, w in zip(ys, ws)] + [(W * w * .97, y, 2.0) for y, w in zip(ys[::-1], ws[::-1])]; m.poly(D, [tuple(range(len(D)))[::-1]], 'dead')
    m.box((2.8, 4, 1.7), (0, 1.5, 2.85), 'white', vary=.1); m.box((3.2, 4.4, .16), (0, 1.5, 3.75), 'rust'); m.box((2.2, 1.7, 1.4), (0, .5, 4.5), 'white', vary=.1); m.box((2.6, 2.1, .14), (0, .5, 5.25), 'rust')
    for y in (0, 1.2, 2.4): m.box((2.84, .5, .5), (0, y, 3.0), 'navy')
    m.box((1.7, 1.74, .5), (0, .5, 4.7), 'navy'); m.cyl(.62, .56, 2.6, (0, 3.0, 3.6), 'irondk', (6, 0, 0), seg=10); m.cyl(.635, .625, .6, (0, 2.85, 4.9), 'red', (6, 0, 0), seg=10)
    m.rod((0, -5, 2), (0, -5.2, 8), .13, 'wood2', r2=.07); m.rod((-1.6, -5.1, 6), (1.6, -5.1, 6), .06, 'wood2'); m.rod((0, -5.1, 7.6), (0, -8.6, 3.4), .02, 'rope'); m.rod((0, -5.1, 7.6), (0, .4, 5.4), .02, 'rope')
    for i in range(3): m.box((.8, .8, .7), (-.7 + .8 * i, -3.3 + .4 * (i % 2), 2.4), 'wood', (0, 0, 12 * i))
    m.pop()
    for i in range(18):
        a = i * math.pi / 9; m.ico(m.rng.uniform(.4, .9), (math.cos(a) * 3.2, math.sin(a) * 9.6, 0), 'ice' if i % 3 else 'snow', (1.2, 1, .7), (0, 0, i * 40), sub=0, jitter=.25)
    return dict(ao_dist=2)
@model
def rowboat(m):
    m.push((0, 0, .1), (0, 16, 0)); ys = [-2, -1.2, 0, 1.1, 1.8]; ws = [.05, .55, .75, .65, .3]; V = []
    for y, w in zip(ys, ws): V += [(-w, y, .7 + .1 * abs(y) ** 1.5), (-w * .55, y, .05 + .08 * abs(y)), (w * .55, y, .05 + .08 * abs(y)), (w, y, .7 + .1 * abs(y) ** 1.5)]
    F = []
    for i in range(4): a, b = i * 4, i * 4 + 4; F += [(a, b, b + 1, a + 1), (a + 1, b + 1, b + 2, a + 2), (a + 2, b + 2, b + 3, a + 3)]
    F.append((16, 19, 18, 17)); m.poly(V, F, 'wood2', two=True, vary=.12)
    for y in (-.7, .5): m.box((1.25, .25, .05), (0, y, .5), 'wood3')
    m.rod((.3, -1.2, .62), (.5, 1.8, .9), .03, 'wood3'); m.pop(); m.box((.6, .4, .05), (1.3, .6, .05), 'wood2', (0, 0, 30)); m.box((.8, .2, .05), (1.1, -.9, .05), 'wood2', (0, 0, -50))
@model
def minegate(m):
    R = m.rng
    for i in range(16):
        a = math.pi * i / 15; r = 3.0; m.ico(R.uniform(1.0, 1.5), (math.cos(a) * r, .8, math.sin(a) * r * .9), ['stonedk', 'stone2', 'stone'][i % 3], jitter=.14)
    for i in range(7): m.ico(R.uniform(1.3, 2.0), (-3.2 + i * 1.05, 2.4, 1.6 + (3 - abs(3 - i)) * .5), 'stonedk' if i % 2 else 'stone2', jitter=.14)
    m.box((3.6, .6, 3.4), (0, 1.3, 1.6), 'black', vary=0)
    for y in (-.4, .7):
        for s in (-1, 1): m.rod((s * 1.45, y, 0), (s * 1.25, y, 2.7), .16, 'wooddark', cap='woodend')
        m.rod((-1.7, y, 2.75), (1.7, y, 2.75), .18, 'wooddark', cap='woodend')
    for s in (-.4, .4): m.box((.07, 4.2, .07), (s, -1, .06), 'rust')
    for i in range(6): m.box((1.2, .16, .06), (0, -2.8 + .7 * i, .02), 'wooddark')
    m.box((.95, 1.3, .6), (0, -1.6, .55), 'rust', taper=(1.2, 1.1)); [m.ico(.22, (-.2 + .2 * i, -1.8 + .3 * (i % 2), .9), 'ore' if i % 2 else 'coal', jitter=.15) for i in range(4)]
    return dict(ao_dist=2)
@model
def runestone(m):
    m.extrude([(-.6, 0), (.65, 0), (.72, 1.2), (.5, 2.2), (.05, 2.6), (-.45, 2.3), (-.7, 1.1)], .4, color='stone2'); 
    g = 'ice'
    runes = [[(0, -.12, 0, .12), (0, .12, .07, .06), (0, .04, .07, -.02)], [(0, -.12, 0, .12), (-.06, .04, .06, -.04)], [(-.05, -.12, -.05, .12), (.05, -.12, .05, .12), (-.05, .04, .05, -.04)], [(0, -.12, 0, .12), (0, .12, -.07, .04), (0, .12, .07, .04)]]
    for k in range(9):
        z = .45 + (k % 5) * .4; x = -.3 if k < 5 else .3
        for a in runes[k % 4]: m.rod((x + a[0] * 1.3, -.21, z + a[1] * 1.3), (x + a[2] * 1.3, -.21, z + a[3] * 1.3), .018, g, seg=4, glow=.7)
    m.ico(.4, (.7, .3, .0), 'stone', jitter=.12); m.ico(.3, (-.75, -.1, .0), 'stone3', jitter=.12)
@model
def den(m):
    R = m.rng
    for i in range(13): a = math.pi * 2 * i / 13; m.ico(R.uniform(.9, 1.4), (math.cos(a) * 1.9, math.sin(a) * 1.6 + .6, .5), ['stonedk', 'stone2', 'stone'][i % 3], jitter=.14) if not 8.5 < i < 11 else None
    m.ico(2.3, (0, .9, .5), 'stone2', (1, .8, .85), sub=2, jitter=.08); m.ico(1.0, (0, -.85, .5), 'black', (1, .5, .85), vary=0); 
    for i in range(6): m.rod((-1.2 + .45 * i, -1.7, .05), (-1.0 + .5 * i, -1.2, .1), .04, 'bone' if i % 2 else 'bark2')
@model
def hotspring(m):
    m.cyl(2.2, 2.2, .04, (0, 0, .06), 'ice', seg=16, glow=.25, vary=.02)
    for i in range(16): a = i * math.pi / 8; m.ico(m.rng.uniform(.35, .7), (math.cos(a) * 2.4, math.sin(a) * 2.4, .1), ['stone', 'stone2', 'turf', 'stone3'][i % 4], (1.1, 1, .7), (0, 0, i * 30), jitter=.12)
@model
def signpost(m):
    m.log((0, 0, 0), (0, 0, 2.0), .07, 'wooddark', 6); m.extrude([(-.1, -.12), (.7, -.12), (.85, 0), (.7, .12), (-.1, .12)], .05, (0, -.08, 1.7), 'wood3', (0, 0, 10)); m.extrude([(.1, -.12), (-.6, -.12), (-.75, 0), (-.6, .12), (.1, .12)], .05, (0, -.08, 1.38), 'wood', (0, 0, -14))
@model
def hjell(m):
    """big A-frame stockfish rack"""
    for y in (-2.6, 0, 2.6): m.rod((-1.4, y, 0), (.1, y, 3.0), .08, 'dead'); m.rod((1.4, y, 0), (-.1, y, 3.0), .08, 'dead'); m.rod((-.8, y, 1.1), (.8, y, 1.1), .05, 'dead')
    for x, z in ((0, 2.85), (-.55, 1.75), (.55, 1.75)): m.rod((x, -3, z), (x, 3, z), .05, 'dead')
    for i in range(18): m.push(((-.55 if i % 2 else .55), -2.5 + .29 * i, 1.72), (0, 0, 90), 1.3); REG['dry_fish'](m); m.pop()
@model
def mound(m):
    m.ico(3.2, (0, 0, -.4), 'turf', (1.2, 1, .6), sub=2, jitter=.04, flat=-.3); 
    for i in range(14): a = i * math.pi / 7; m.ico(.4, (math.cos(a) * 4.1, math.sin(a) * 3.4, .1), 'stone' if i % 2 else 'stone3', (1, 1, 1.4), jitter=.14)
@model
def trollstone(m):
    """a troll caught by the sun"""
    m.box((1.6, 1.2, 1.7), (0, 0, 1.5), 'stone2', (12, 0, 0), bevel=.3); m.ico(.62, (0, -.6, 2.7), 'stone', (1, 1, .95), jitter=.08); m.cyl(.16, .06, .5, (0, -1.1, 2.7), 'stone3', (80, 0, 0), seg=6)
    for s in (-1, 1): m.rod((s * .8, -.1, 2.1), (s * 1.25, -.7, 1.1), .28, 'stone2', r2=.22, seg=7); m.rod((s * 1.25, -.7, 1.1), (s * .9, -1.3, 2.0), .22, 'stone', r2=.25, seg=7); m.rod((s * .45, .1, .9), (s * .55, -.1, 0), .36, 'stonedk', seg=7); m.ico(.16, (s * .55, -.5, 2.95), 'stone3')
    return dict(ao_dist=1.5)
@model
def footbridge(m):
    for s in (-1, 1): m.log((s * .8, -4, .1), (s * .8, 4, .1), .18, 'bark'); m.rod((s * .95, -4, 1.0), (s * .95, 4, 1.0), .05, 'dead'); [m.rod((s * .95, y, 0), (s * .95, y, 1.05), .05, 'dead') for y in (-3.8, -1.3, 1.3, 3.8)]
    for i in range(27): m.box((1.9, .27, .07), (0, -3.9 + .3 * i, .31), ['dead', 'wood2', 'wooddark'][i % 3], (0, 0, m.rng.uniform(-2, 2)))

# ---------- places of the mountain valleys
@model
def cave(m):
    """an overhang to wait out weather under: walls of rock on three sides, a slab across"""
    R = m.rng; m.hard = 30
    def rock(x, y, z, r, sc, c='stonedk'): m.ico(r, (x, y, z), c, sc, sub=3, jitter=.15, vary=.08, mat='cliff')
    for i, (x, y, z, r, sc) in enumerate([(-2.0, 2.5, 1.0, 1.5, (1.1, .75, 1.3)), (0, 2.8, 1.2, 1.7, (1.2, .7, 1.35)), (2.0, 2.4, 1.0, 1.5, (1.1, .75, 1.25)), (-2.9, .6, .8, 1.15, (.75, 1.5, 1.5)), (2.9, .5, .8, 1.15, (.75, 1.5, 1.45)), (-3.1, -.9, .3, .8, (.9, 1, 1)), (3.1, -1.0, .3, .75, (.9, 1, 1))]): rock(x, y, z, r, sc, ['stonedk', 'stone2'][i % 2])
    rock(0, 1.5, 2.95, 2.5, (1.35, .95, .30)); rock(-1.3, .5, 2.95, 1.5, (1.3, .95, .26), 'stone2'); rock(1.5, .6, 3.05, 1.4, (1.3, .95, .28), 'stonedk')
    for i in range(6): m.rod((-1.9 + i * .75, -.62 + R.uniform(-.1, .2), 2.72), (-1.9 + i * .75, -.62, 2.72 - R.uniform(.3, .75)), .05, 'ice', r2=.006, seg=5)
    for i in range(7): a = i * .9; m.ico(.11, (math.cos(a) * .42, .5 + math.sin(a) * .42, .04), 'stone2', (1, 1, .8), jitter=.14)
    m.box((1.5, .8, .1), (-1.2, 1.5, .05), 'straw', (0, 0, 12), bevel=.03)
@model
def seter(m):
    """a mountain dairy: low log house, turf roof, milk churns"""
    for i in range(7): z = .15 + i * .27; m.log((-2.4, -1.75, z), (2.4, -1.75, z), .15, 'wood2'); m.log((-2.4, 1.75, z), (2.4, 1.75, z), .15, 'wood2'); m.log((-2.2, -2.0, z + .13), (-2.2, 2.0, z + .13), .15, 'wood2'); m.log((2.2, -2.0, z + .13), (2.2, 2.0, z + .13), .15, 'wood2')
    _gab(m, 4.4, 3.5, 1.15, 1.95, 'wood2'); _roof(m, 4.4, 3.5, 1.15, 1.95, 'turf', .5, trim='wooddark'); m.box((.95, .12, 1.45), (-.7, -1.93, .78), 'wooddark'); m.box((.8, .1, 1.3), (-.7, -1.98, .74), 'blue'); _win(m, 1.05, -1.9, 1.15, s=.42); m.box((.5, .5, .9), (1.1, .2, 3.1), 'stone')
    for i, x in enumerate((1.9, 2.3)): m.cyl(.15, .12, .5, (x, -2.35 + .2 * i, .25), 'steel', seg=12); m.cyl(.09, .09, .1, (x, -2.35 + .2 * i, .55), 'iron', seg=10)
    m.box((1.5, .35, .07), (.5, -2.3, .42), 'wood'); m.rod((0, -2.3, 0), (0, -2.3, .4), .05, 'wood2'); m.rod((1, -2.3, 0), (1, -2.3, .4), .05, 'wood2')
@model
def stonering(m):
    R = m.rng; m.hard = 32
    for i in range(9):
        a = i * 2 * math.pi / 9; h = R.uniform(1.3, 2.3); m.push((math.cos(a) * 5.2, math.sin(a) * 5.2, 0), (R.uniform(-7, 7), R.uniform(-7, 7), math.degrees(a) + 90)); m.ico(.5, (0, 0, h * .42), ['stone', 'stone2', 'stonedk'][i % 3], (.95, .5, h * 1.15), sub=3, jitter=.13); m.pop()
    m.ico(.9, (0, 0, .12), 'stone2', (1.3, 1, .4), sub=3, jitter=.1)
@model
def lighthouse(m):
    m.cyl(2.0, 1.75, .7, (0, 0, .3), 'stone2', seg=16, jitter=.04); m.cyl(1.35, .92, 5.6, (0, 0, 3.4), 'white', seg=16); m.cyl(1.17, 1.05, 1.5, (0, 0, 3.6), 'red', seg=16); m.cyl(1.35, 1.35, .14, (0, 0, 6.25), 'irondk', seg=16)
    for i in range(12): a = i * math.pi / 6; m.rod((math.cos(a) * 1.28, math.sin(a) * 1.28, 6.3), (math.cos(a) * 1.28, math.sin(a) * 1.28, 6.85), .02, 'irondk', seg=4); b = a + math.pi / 6; m.rod((math.cos(a) * 1.28, math.sin(a) * 1.28, 6.85), (math.cos(b) * 1.28, math.sin(b) * 1.28, 6.85), .025, 'irondk', seg=4)
    m.cyl(.62, .62, 1.1, (0, 0, 6.9), 'glow', seg=10, glow=.35); 
    for i in range(6): a = i * math.pi / 3; m.rod((math.cos(a) * .68, math.sin(a) * .68, 6.3), (math.cos(a) * .68, math.sin(a) * .68, 7.5), .035, 'red2', seg=4)
    m.cyl(.9, .08, .7, (0, 0, 7.8), 'red2', seg=12); m.ico(.12, (0, 0, 8.2), 'gold'); m.box((.85, .2, 1.6), (0, -1.42, 1.35), 'wooddark'); m.box((.7, .22, 1.45), (0, -1.45, 1.3), 'red2'); m.box((1.4, 1.0, .35), (0, -2.0, .17), 'stone')
    m.box((.35, .1, .5), (0, -1.05, 4.7), 'glow', (4, 0, 0), glow=.2)
