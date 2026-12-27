"""The homestead: beds of earth and what stands in them, animals in their sheds, wheels and sails, stoves of the old
kind, water in the house, the dog sled, and the three oldest beasts."""
import math
from lib import *
from items import _haft, _bind, _bowl
from stuff import blade, grip, _arrow, _coat, _cord
from homes import ring, _plaque
from saga import _curl
S, Co, PI = math.sin, math.cos, math.pi; NG = dict(ground=False); SIDE = (-1, 1)
def planks(m, w, d, z0, h, n, c=('wood', 'wood2', 'wood3'), t=.03):
    """a box of boards without a lid"""
    for i in range(n):
        z = z0 + h * (i + .5) / n
        for s in SIDE: m.box((w, t, h / n * .94), (0, s * (d / 2), z), c[i % len(c)], bevel=.006); m.box((t, d, h / n * .94), (s * (w / 2), 0, z), c[(i + 1) % len(c)], bevel=.006)
def soil(m, w, d, z, k=1): m.box((w, d, .05), (0, 0, z), '3a2a1c', bevel=.015, mat='moss'); [m.ico(.05 + .02 * S(i * 3), ((S(i * 2.4) * .46) * w, (Co(i * 1.7) * .42) * d, z + .02), '463322' if i % 2 else '2e2117', (1.4, 1, .6), jitter=.15, mat='moss') for i in range(int(16 * k))]
def pipe(m, pts, r=.035, c='c07a48'): [m.rod(a, b, r, c, seg=9, mat='metal') for a, b in zip(pts, pts[1:])]; [m.ico(r * 1.25, p, c, mat='metal') for p in pts[1:-1]]
def stones(m, r, z, n, c=('stone', 'stone2', 'stone3'), s=.13, sy=1.0, k=.8): [m.ico(s * (1 + .12 * S(i * 5)), (S(a) * r, Co(a) * r * sy, z), c[i % 3], (1.15, .9, k), (0, 0, -math.degrees(a)), jitter=.08) for i, a in enumerate([j * 2 * PI / n + z * 3 for j in range(n)])]
def shingles(m, w, L, ang, at, c=('wooddark', 'wood2', 'bark2'), n=5):
    m.push(at, (ang, 0, 0)); [m.box((w / 7 * .96, L / n * 1.25, .02), ((k - 3) * w / 7, L * ((i + .5) / n - .5), .012 * (i % 2) + .01 * (k % 2)), c[(i * 3 + k) % 3], (2, 0, 1.5 * S(i * 3 + k * 5)), bevel=.004) for i in range(n) for k in range(7)]; m.pop()
# ---------------------------------------------------------------- fire
@model
def feeder(m):
    for x in (-.46, .46):
        for y, h in ((-.26, .5), (.26, 1.25)): m.rod((x, y, 0), (x, y, h), .035, 'wood2', seg=7)
        m.rod((x, -.26, .42), (x, .26, 1.12), .03, 'wood', seg=7); m.rod((x, -.26, .16), (x, .26, .16), .024, 'wood3', seg=6)
    m.push((0, 0, .8), (53, 0, 0)); [m.box((.13, .92, .02), (-.36 + .145 * i, 0, 0), ['wood', 'wood3', 'wood2'][i % 3], bevel=.004) for i in range(6)]; m.pop(); m.rod((-.5, -.3, .5), (.5, -.3, .5), .03, 'irondk', seg=8, mat='metal'); m.rod((.5, -.3, .5), (.6, -.42, .72), .016, 'iron', seg=6, mat='metal'); m.ico(.035, (.6, -.42, .74), 'red')
    return NG
@model
def feeder_log(m): m.log((-.4, 0, 0), (.4, 0, 0), .085, 'bark2', 9); return NG
@model
def kakkel(m):
    m.box((.98, .84, .1), (0, 0, .05), 'stone2', bevel=.02); m.box((.86, .72, .62), (0, 0, .41), '2f6f6a', bevel=.03, mat='paint'); m.box((.94, .8, .07), (0, 0, .75), 'cream', bevel=.02, mat='paint'); m.box((.7, .58, .82), (0, .03, 1.19), '2f6f6a', bevel=.03, mat='paint'); m.box((.8, .68, .08), (0, .03, 1.64), 'cream', bevel=.025, mat='paint'); m.box((.62, .5, .1), (0, .03, 1.73), '2f6f6a', bevel=.03, mat='paint'); m.box((.4, .34, .07), (0, .03, 1.81), 'gold', bevel=.02)
    for z, n, w, y0, d in ((.24, 4, .86, -.362, .2), (.44, 4, .86, -.362, .2), (.62, 4, .86, -.362, .13)):
        for i in range(n):
            if z < .6 and i in (1, 2): continue
            m.box((w / n * .88, .015, d * .86), (-w / 2 + w / n * (i + .5), y0, z), '4a9c92' if (i + int(z * 10)) % 2 else '3a857e', bevel=.006, mat='paint')
    for j in range(4):
        for i in range(3): x, z = -.22 + .22 * i, .9 + .2 * j; m.box((.19, .015, .17), (x, -.262, z), '4a9c92' if (i + j) % 2 else 'cream', bevel=.006, mat='paint'); m.ico(.03, (x, -.272, z), 'cream' if (i + j) % 2 else '2f5d8c', (1, .3, 1)); [m.ico(.014, (x + S(a) * .05, -.272, z + Co(a) * .05), 'gold' if (i + j) % 2 else 'red', (1, .3, 1), sub=0) for a in (0, 1.57, 3.14, 4.71)]
    m.box((.4, .03, .3), (0, -.37, .36), 'irondk', bevel=.01); m.box((.3, .02, .17), (0, -.385, .37), 'ember', glow=.75); [m.box((.012, .03, .19), (-.12 + .06 * i, -.39, .37), 'irondk', bevel=.002) for i in range(5)]; m.ico(.022, (.16, -.4, .44), 'gold'); m.rod((0, .1, 1.8), (0, .1, 2.5), .07, 'irondk', seg=10, mat='metal'); return NG
@model
def longfire(m):
    for i in range(22): a = i * 2 * PI / 22; x, y = S(a), Co(a); m.ico(.15 + .02 * S(i * 7), (x * 1.38 * (1 if abs(x) < .8 else .98), y * .55, .07), ['stone', 'stone2', 'stonedk'][i % 3], (1.2, .95, .8), (0, 0, -math.degrees(a)), jitter=.09)
    m.box((2.4, .72, .05), (0, 0, .03), '1d1714', bevel=.02, mat='moss'); [m.log((-1.05 + .1 * i, -.2 + .13 * i, .14 + .03 * (i % 2)), (1.0 - .12 * i, -.16 + .12 * i, .15 + .03 * (i % 2)), .075, 'bark' if i % 2 else 'wooddark', 8) for i in range(4)]; [m.ico(.06, (-.9 + .2 * i, .1 * S(i * 3), .12), 'ember', jitter=.2, glow=.8) for i in range(10)]
    for x in (-1.5, 1.5): m.rod((x, 0, 0), (x * .97, 0, 1.25), .035, 'wood2', seg=7); m.rod((x * .97, 0, 1.2), (x * .9, .08, 1.36), .025, 'wood2', seg=6); m.rod((x * .97, 0, 1.2), (x * 1.05, -.08, 1.34), .025, 'wood2', seg=6)
    m.rod((-1.6, 0, 1.24), (1.6, 0, 1.24), .026, 'wood3', seg=7); return NG
@model
def saunastove(m):
    m.box((.86, .86, .1), (0, 0, .05), 'stone2', bevel=.02); m.box((.7, .7, .52), (0, 0, .36), 'irondk', bevel=.03, mat='metal'); m.box((.4, .03, .26), (0, -.36, .34), 'iron', bevel=.01); m.box((.3, .02, .14), (0, -.375, .35), 'ember', glow=.8); [m.box((.01, .03, .16), (-.1 + .05 * i, -.38, .35), 'irondk') for i in range(5)]
    for s in SIDE: m.rod((s * .36, -.36, .6), (s * .36, .36, .6), .02, 'iron', seg=6); m.rod((s * .36, s * .36, .6), (s * .36, s * .36, .9), .02, 'iron', seg=6); m.rod((s * .36, -s * .36, .6), (s * .36, -s * .36, .9), .02, 'iron', seg=6)
    for z in (.76, .9): [m.rod(a, b, .014, 'iron', seg=6) for a, b in (((-.36, -.36, z), (.36, -.36, z)), ((.36, -.36, z), (.36, .36, z)), ((.36, .36, z), (-.36, .36, z)), ((-.36, .36, z), (-.36, -.36, z)))]
    [m.ico(.1 + .02 * S(i * 5), (S(i * 2.4) * .26 * math.sqrt((i % 11) / 10), Co(i * 2.4) * .26 * math.sqrt((i % 11) / 10), .7 + .13 * (i // 11)), ['stonedk', 'stone2', 'stone'][i % 3], (1.1, 1, .8), jitter=.08) for i in range(30)]
    m.rod((0, .28, .7), (0, .28, 2.4), .065, 'irondk', seg=10, mat='metal'); m.cyl(.12, .14, .24, (.62, -.22, 0), 'wood3', seg=12); ring(m, .145, .18, .01, 'iron', 14); m.rod((.62, -.22, .16), (.74, -.42, .46), .014, 'wood', seg=6); return NG
@model
def warmbench(m):
    m.box((1.9, .74, .1), (0, 0, .05), 'stone2', bevel=.02); [m.box((.36, .1, .15), (-.75 + .375 * i + (.18 if j % 2 else 0) * (1 if i < 4 else 0), -.32, .17 + .155 * j), ['stone', 'stone2', 'stone3'][(i + j) % 3], (0, 0, S(i * 3 + j)), bevel=.02) for j in range(2) for i in range(5)]; m.box((1.84, .62, .3), (0, .04, .24), 'stone2', bevel=.02); m.box((1.9, .72, .055), (0, 0, .435), 'wood3', bevel=.015); [m.box((.6, .5, .035), (x, .02, .475), c, (0, 0, a), bevel=.015, mat='weave') for x, c, a in ((-.5, 'red', 3), (.46, 'navy', -2))]; [m.box((.03, .5, .037), (x + d, .02, .477), 'cream', bevel=.004, mat='weave') for x in (-.5, .46) for d in (-.2, .2)]
    m.box((1.9, .09, .5), (0, .36, .68), 'cream', bevel=.02, mat='paint'); m.cyl(.085, .085, .06, (.72, .3, .62), 'irondk', (90, 0, 0), seg=12); m.ico(.12, (-.8, .12, .56), 'furlt', (1.1, .8, .7), mat='fur'); return NG
@model
def boiler(m):
    [m.rod((S(a) * .26, Co(a) * .26, 0), (S(a) * .24, Co(a) * .24, .24), .03, 'irondk', seg=7, mat='metal') for a in (.5, 2.6, 4.7)]; m.cyl(.3, .3, .74, (0, 0, .22), 'c07a48', seg=20, mat='metal'); m.ico(.3, (0, 0, .96), 'c07a48', (1, 1, .42), sub=2, mat='metal'); m.ico(.3, (0, 0, .24), 'a5653a', (1, 1, .3), sub=2, mat='metal'); [ring(m, .305, z, .014, 'gold', 20) for z in (.32, .62, .92)]; m.cyl(.07, .05, .1, (0, 0, 1.05), 'gold', seg=10); m.ico(.03, (0, 0, 1.17), 'black')
    m.rod((0, -.28, .4), (0, -.42, .4), .028, 'gold', seg=8); m.rod((0, -.41, .41), (0, -.42, .33), .022, 'gold', seg=8); m.box((.09, .02, .03), (0, -.38, .46), 'gold', bevel=.004); m.cyl(.11, .1, .15, (0, -.42, 0), 'wood3', seg=12); ring(m, .112, .11, .008, 'iron', 12); [m.ico(.012, (S(a) * .3, Co(a) * .3, z), 'gold', sub=0) for z in (.47, .77) for a in [i * PI / 6 for i in range(12)]]; pipe(m, [(.18, .2, .9), (.42, .36, 1.0), (.42, .36, 1.5)], .03, 'irondk'); return NG
@model
def kiln(m):
    m.ico(1.12, (0, 0, .1), '4a3a28', (1, 1, .92), sub=3, jitter=.05, flat=-.1, mat='moss'); [m.ico(.2 + .05 * S(i * 3), (S(i * 2.4) * 1.0 * math.sqrt(1 - ((i % 12) / 13) ** 2), Co(i * 2.4) * 1.0 * math.sqrt(1 - ((i % 12) / 13) ** 2), .12 + .85 * (i % 12) / 13), '5b6a34' if i % 3 else '3c2e20', (1.5, 1.2, .5), jitter=.12, mat='moss') for i in range(34)]; stones(m, 1.12, .06, 20, s=.14)
    m.cyl(.16, .2, .14, (0, 0, 1.0), '1c1512', seg=12, mat='cliff'); m.cyl(.13, .13, .03, (0, 0, 1.12), 'ember', seg=12, glow=.7); [m.box((.2, .12, .16), (S(a) * 1.06, Co(a) * 1.06, .16), '120d0b', (0, 0, -math.degrees(a)), bevel=.03) for a in (PI, .9, -.9)]; [m.box((.13, .1, .08), (S(a) * 1.09, Co(a) * 1.09, .15), 'ember', (0, 0, -math.degrees(a)), glow=.75) for a in (PI, .9, -.9)]; [m.log((1.25, -.5 + .2 * i, .09 + .16 * (i % 2)), (1.25 + .02, .5 + .1 * i - .1, .09 + .16 * (i % 2)), .08, 'bark2', 8) for i in range(3)]; return NG
@model
def pathstone(m): [m.ico(r, (x, y, -.01), c, (1.2, 1, .22), (0, 0, a), jitter=.07, flat=-.04) for x, y, r, c, a in ((-.42, -.4, .34, 'stone', 10), (.36, -.44, .36, 'stone3', 50), (-.02, .06, .33, 'stone2', 90), (-.6, .28, .28, 'stone3', 20), (.56, .3, .32, 'stone', 70), (-.1, .66, .31, 'stone', 30), (.1, -.86, .22, 'stone2', 0))]; [m.ico(.04, (S(i * 2.4) * .8 * math.sqrt(i / 24), Co(i * 2.4) * .8 * math.sqrt(i / 24), .0), 'stone2', jitter=.2) for i in range(24)]; return NG
# ---------------------------------------------------------------- beds and what stands in them
@model
def coldframe(m):
    planks(m, 1.6, 1.0, 0, .3, 2); m.box((1.6, .03, .2), (0, .5, .4), 'wood2', bevel=.006); [m.poly([(s * .8, -.5, .3), (s * .8, .5, .3), (s * .8, .5, .5)], [(0, 1, 2)], 'wood3', two=True) for s in SIDE]; soil(m, 1.52, .92, .22); [m.rod((s * .78, s2 * .48, -.1), (s * .78, s2 * .48, .36 if s2 < 0 else .54), .03, 'wooddark', seg=6) for s in SIDE for s2 in SIDE]
    m.push((0, .5, .52), (52, 0, 0)); [m.box((.035, 1.0, .03), (x, -.5, 0), 'wood3', bevel=.005) for x in (-.79, 0, .79)]; [m.box((1.6, .035, .03), (0, y, 0), 'wood3', bevel=.005) for y in (-.99, -.5, -.01)]; [m.box((.76, .46, .006), (s * .4, y, 0), 'c4dfe8', mat='metal', glow=.12) for s in SIDE for y in (-.255, -.745)]; m.pop(); m.rod((.7, -.1, .3), (.72, .1, .92), .014, 'wood', seg=6); return NG
@model
def planter(m): planks(m, 1.24, .5, .08, .34, 2, ('red2', 'red', 'red2')); [m.box((.07, .07, .5), (sx * .61, sy * .24, .25), 'cream', bevel=.01, mat='paint') for sx in SIDE for sy in SIDE]; soil(m, 1.18, .44, .38, .7); [m.ico(.03, (-.4 + .2 * i, -.268, .25), 'cream', (1, .3, 1)) for i in range(5)]; [m.ico(.016, (-.4 + .2 * i + S(a) * .045, -.27, .25 + Co(a) * .045), 'yellow', (1, .3, 1), sub=0) for i in range(5) for a in (0, 1.57, 3.14, 4.71)]; return NG
@model
def greenhouse(m):
    W, D, H, T = 1.5, 1.1, 1.35, 1.95; [m.box((.3, .2, .24), (x, y, .1), ['stone', 'stone2', 'stone3'][i % 3], bevel=.03) for i, (x, y) in enumerate([(-1.35 + .3 * k, s * D) for k in range(10) for s in SIDE if not (s < 0 and 3 < k < 6)] + [(s * W, -.85 + .3 * k) for k in range(7) for s in SIDE])]
    F = 'cream'; g = lambda a, b, c, d: m.poly([a, b, c, d], [(0, 1, 2, 3)], 'c9e4ec', two=True, mat='metal', glow=.14); r = lambda a, b, w=.022: m.rod(a, b, w, F, seg=6, mat='paint')
    for s in SIDE:
        for i in range(6): x = -W + .6 * i; r((x, s * D, .2), (x, s * D, H)); r((x, s * D, H), (x, 0, T))
        for i in range(5):
            x = -W + .6 * i
            if not (s < 0 and i == 2): g((x, s * D, .2), (x + .6, s * D, .2), (x + .6, s * D, H), (x, s * D, H))
            g((x, s * D, H), (x + .6, s * D, H), (x + .6, 0, T), (x, 0, T))
        r((-W, s * D, H), (W, s * D, H), .03); r((-W, s * D, .22), (W, s * D, .22), .03); r((-W, s * D * .5, (H + T) / 2), (W, s * D * .5, (H + T) / 2)); g((s * W, -D, .2), (s * W, D, .2), (s * W, D, H), (s * W, -D, H)); m.poly([(s * W, -D, H), (s * W, D, H), (s * W, 0, T)], [(0, 1, 2)], 'c9e4ec', two=True, mat='metal', glow=.14); [r((s * W, y, .2), (s * W, y, H + (T - H) * (1 - abs(y) / D))) for y in (-D, -.55, 0, .55, D)]; r((s * W, -D, H), (s * W, D, H))
    r((-W, 0, T), (W, 0, T), .035); [m.extrude([(-.06, 0), (0, .16), (.06, 0)], .03, (s * W, -.015, T), 'red', mat='paint') for s in SIDE]
    for y in (-.62, .1, .72): m.push((0, y, 0)); m.box((2.7, .5 if y > -.6 else .36, .22), (0, 0, .12), 'wood2', bevel=.01); m.box((2.62, .42 if y > -.6 else .28, .05), (0, 0, .24), '3a2a1c', bevel=.012, mat='moss'); m.pop()
    m.cyl(.1, .09, .2, (1.25, -.35, .2), 'iron', seg=10); m.rod((1.25, -.35, .34), (1.05, -.42, .46), .018, 'iron', seg=6); return NG
def _row(n, w): return [(-w / 2 + w * (i + .5) / n, .06 * S(i * 5)) for i in range(n)]
def crop(name, f):
    for i in range(3):
        def g(m, i=i):
            for y in (-.16, .16): [f(m, x, y + d, i, k + (7 if y > 0 else 0)) for k, (x, d) in enumerate(_row(5, 1.16))]
            return NG
        g.__name__ = f'crop_{name}_{i}'; model(g)
def _kale(m, x, y, i, k):
    h = (.05, .16, .3)[i]; [m.rod((x, y, 0), (x + S(a) * h * .55, y + Co(a) * h * .55, h * (.75 + .3 * (j % 2))), .008 + .004 * i, '8fb36a', seg=5) for j, a in enumerate([q * 1.05 + k for q in range(4 + i)])]; [m.ico(.035 + .04 * i, (x + S(a) * h * .7, y + Co(a) * h * .7, h * (.85 + .35 * (j % 2))), ['3f6b3a', '54804a', '2f5a40'][(j + int(k * 2)) % 3], (1, 1, .45), (40 * Co(a), 40 * S(a), 0), jitter=.22, mat='leaf') for j, a in enumerate([q * 1.05 + k for q in range(4 + i)])]
def _turnip(m, x, y, i, k):
    if i: m.ico(.04 + .035 * i, (x, y, .01 + .02 * i), 'e8dcc8', (1, 1, .9)); m.ico(.041 + .035 * i, (x, y, .03 + .025 * i), '9a4a86', (1, 1, .6))
    h = (.06, .17, .28)[i]; [(m.rod((x, y, .04 * i), (x + S(a) * h * .4, y + Co(a) * h * .4, h), .008, '9ab86a', seg=5), m.ico(.03 + .025 * i, (x + S(a) * h * .5, y + Co(a) * h * .5, h * 1.05), '5f9048' if j % 2 else '4c7a3c', (.8, 1.1, .3), (30 * Co(a), 30 * S(a), 0), jitter=.12, mat='leaf')) for j, a in enumerate([q * 1.26 + k for q in range(5)])]
def _barley(m, x, y, i, k):
    c = ('6f9a4a', '8aa84e', 'd8b45a')[i]; h = (.1, .32, .52)[i]
    for j in range(5 + i * 2):
        a = j * 2.4 + k; u, v = x + S(a) * .05, y + Co(a) * .05; t = (u + S(a) * .06 * (i + 1) * .7, v + Co(a) * .06 * (i + 1) * .7, h * (.85 + .2 * S(j * 3))); m.rod((u, v, 0), t, .006, c, seg=4, mat='straw')
        if i: m.rod(t, (t[0] + S(a) * .03, t[1] + Co(a) * .03, t[2] + .09 + .03 * i), .014 + .004 * i, 'e3c26a' if i > 1 else 'a5bc5c', r2=.004, seg=5, mat='straw')
def _herb(m, x, y, i, k):
    h = (.05, .13, .22)[i]; [m.ico(.03 + .022 * i, (x + S(a) * h * .5, y + Co(a) * h * .5, h * (.5 + .4 * (j % 3) / 2)), ['6f8f5a', '86a56a', '5a7a52'][j % 3], (1, 1, .9), jitter=.3, mat='leaf') for j, a in enumerate([q * 1.4 + k for q in range(4 + i * 2)])]
    if i > 1: [m.ico(.014, (x + S(a) * .1, y + Co(a) * .1, h * 1.1 + .02 * S(q)), 'c08ae0' if (q + k) % 2 else 'f4e08a', sub=0) for q, a in enumerate([w * 1.05 for w in range(6)])]
crop('kale', _kale); crop('turnip', _turnip); crop('barley', _barley); crop('herb', _herb)
@model
def mushlog(m): [m.log((x, .32, .02), (x * .72, -.12, 1.0), .11, c, 10) for x, c in ((-.48, 'birch'), (-.16, 'birch'), (.18, 'bark2'), (.5, 'birch'))]; m.rod((-.7, -.04, .84), (.7, -.04, .84), .04, 'wood2', seg=7); [m.rod((s * .66, -.06, 0), (s * .66, -.02, .9), .035, 'wood2', seg=7) for s in SIDE]; [m.ico(.12, (S(i * 2) * .5, .3 + .1 * Co(i), .02), '5b6a34', (1.4, 1, .4), jitter=.15, mat='moss') for i in range(7)]; return NG
@model
def mush_on(m):
    for i in range(16): j = i % 4; t = .2 + .6 * ((i * 7) % 16) / 16; x0 = (-.48, -.16, .18, .5)[j]; x, y, z = x0 * (1 - .28 * t), .32 - .44 * t - .1, 1.0 * t; m.push((x + .05 * S(i * 3), y, z), (20, 0, 20 * S(i * 2))); m.rod((0, .03, -.02), (0, -.03, .0), .012, 'f0e6d0', seg=6); m.ico(.055 + .02 * S(i), (0, -.05, .01), 'e6d6b8' if i % 3 else 'c9b492', (1.25, 1, .38), jitter=.05, mat='skin'); m.pop()
    return NG
@model
def compost(m):
    for i in range(5): z = .1 + .19 * i; [m.box((1.04, .035, .13), (0, s * .5, z), ['wood', 'wood2', 'wooddark'][(i + (s > 0)) % 3], (0, S(i * 3) * 1.5, 0), bevel=.008) for s in SIDE if not (s < 0 and i > 2)]; [m.box((.035, 1.04, .13), (s * .5, 0, z), ['wood2', 'wooddark', 'wood'][(i + (s > 0)) % 3], bevel=.008) for s in SIDE]
    [m.rod((a * .5, b * .5, -.1), (a * .5, b * .5, 1.02 if b > 0 else .72), .035, 'wood2', seg=6) for a in SIDE for b in SIDE]; m.ico(.46, (0, .05, .42), '33251a', (1, 1, .72), jitter=.1, mat='moss'); [m.ico(.07, (S(i * 2.4) * .33 * math.sqrt(i / 18), .05 + Co(i * 2.4) * .33 * math.sqrt(i / 18), .72 - .012 * i), ['6d7a3f', 'd8bd72', '5a3b24', 'c98f4e'][i % 4], (1.5, .8, .4), (0, 0, i * 50), jitter=.2, mat='moss') for i in range(18)]; m.rod((.62, -.3, 0), (.42, -.1, 1.25), .018, 'wood3', seg=6); return NG
# ---------------------------------------------------------------- animals and their houses
@model
def henhouse(m):
    [m.rod((a * .6, b * .42, 0), (a * .6, b * .42, .34), .045, 'wood2', seg=7) for a in SIDE for b in SIDE]; m.box((1.36, 1.0, .06), (0, 0, .34), 'wood2', bevel=.01); [m.box((1.32, .035, .125), (0, s * .47, .43 + .13 * i), ['red', 'red2'][i % 2], bevel=.006, mat='paint') for i in range(5) for s in (1,)]; [m.box((.035, .94, .125), (s * .65, 0, .43 + .13 * i), ['red', 'red2'][i % 2], bevel=.006, mat='paint') for i in range(5) for s in SIDE]
    [m.box((.4, .035, .125), (s * .45, -.47, .43 + .13 * i), ['red', 'red2'][i % 2], bevel=.006, mat='paint') for i in range(5) for s in SIDE]; m.box((.5, .03, .14), (0, -.47, .98), 'red', bevel=.006, mat='paint'); [m.box((.05, .05, .72), (x, -.49, .7), 'white', bevel=.008) for x in (-.27, .27, -.66, .66)]; m.box((.48, .6, .04), (0, -.1, .4), 'straw', bevel=.02); m.box((.5, .02, .54), (0, .2, .66), '1a120d')
    [m.poly([(s * .66, -.47, 1.04), (s * .66, .47, 1.04), (s * .66, 0, 1.42)], [(0, 1, 2)], 'red2', two=True, mat='paint') for s in SIDE]; shingles(m, 1.6, .68, -38, (0, .3, 1.27)); shingles(m, 1.6, .68, 38, (0, -.3, 1.27)); m.rod((-.8, 0, 1.49), (.8, 0, 1.49), .035, 'wooddark', seg=7); m.push((0, -.82, .19), (28, 0, 0)); m.box((.3, .86, .025), (0, 0, 0), 'wood3', bevel=.005); [m.box((.3, .025, .025), (0, -.34 + .12 * i, .02), 'wood2') for i in range(7)]; m.pop(); return NG
@model
def hen(m):
    c, c2 = 'b5683a', '8a4522'; m.ico(.12, (0, .02, .19), c, (.85, 1.25, .95), sub=2, jitter=.015, mat='fur'); m.ico(.075, (0, -.1, .28), c, (.8, .8, 1.3), mat='fur'); m.ico(.045, (0, -.135, .375), c, mat='fur'); m.rod((0, -.17, .372), (0, -.21, .362), .014, 'yellow', r2=.002, seg=5); [m.ico(.017, (0, -.15 + .022 * i, .425 - .004 * i), 'red', (.5, 1, 1.2), sub=0) for i in range(3)]; m.ico(.014, (0, -.165, .345), 'red', (.7, .7, 1.3), sub=0); [m.ico(.008, (s * .038, -.15, .385), 'black', sub=0) for s in SIDE]
    [m.ico(.075, (s * .085, .04, .2), c2, (.45, 1.2, .8), mat='fur') for s in SIDE]; [m.rod((0, .12, .24), (.03 * (i - 2), .25, .36 + .02 * (2 - abs(i - 2))), .022, c2 if i % 2 else '3a2416', r2=.012, seg=5, mat='fur') for i in range(5)]; [(m.rod((s * .04, .02, .1), (s * .045, 0, .01), .009, 'yellow', seg=5), [m.rod((s * .045, 0, .01), (s * .045 + .025 * k, -.045, .004), .006, 'yellow', seg=4) for k in (-1, 0, 1)]) for s in SIDE]; return NG
@model
def goatshed(m):
    [m.rod((a * 1.0, b * .74, -.1), (a * 1.0, b * .74, 1.5 if b < 0 else 1.15), .06, 'wood2', seg=8) for a in SIDE for b in SIDE]; [m.log((-1.05, .74, .1 + .17 * i), (1.05, .74, .1 + .17 * i), .085, 'wood2', 8) for i in range(6)]; [m.log((s * 1.0, -.1, .1 + .17 * i), (s * 1.0, .8, .1 + .17 * i), .08, 'wood', 8) for i in range(6) for s in SIDE]; [m.rod((-1.0, -.74, z), (.2, -.74, z), .035, 'wood3', seg=7) for z in (.35, .68)]; [m.box((.04, .04, .7), (-.7 + .4 * i, -.74, .42), 'wood', bevel=.008) for i in range(3)]
    shingles(m, 2.5, 1.95, -12, (0, 0, 1.42), n=8); m.box((1.9, 1.3, .06), (0, .02, .03), 'straw', bevel=.03); [m.rod((S(i * 2.4) * .8, Co(i * 1.9) * .5, .06), (S(i * 2.4) * .8 + .16 * S(i), Co(i * 1.9) * .5 + .14 * Co(i), .09), .008, 'd8bd72', seg=4, mat='straw') for i in range(26)]; planks(m, .7, .26, .16, .2, 1); [m.ico(.1, (-.24 + .16 * i, 0, .37), 'c2a85e', (1.2, 1, .6), jitter=.2, mat='straw') for i in range(4)]; return NG
@model
def goatkid(m):
    c = 'e6ddcc'; m.ico(.2, (0, .06, .5), c, (.8, 1.5, .85), sub=2, jitter=.015, mat='fur'); m.ico(.12, (0, -.24, .64), c, (.8, .9, 1.3), mat='fur'); m.ico(.09, (0, -.33, .8), c, (.85, 1.1, .95), mat='fur'); m.ico(.06, (0, -.43, .77), 'cream', (.8, 1.2, .8), mat='fur'); m.ico(.016, (0, -.5, .785), '3a2c28'); [m.ico(.014, (s * .068, -.38, .83), 'black', sub=0) for s in SIDE]; [m.rod((s * .07, -.29, .84), (s * .17, -.26, .8), .03, c, r2=.008, seg=6, mat='fur') for s in SIDE]; [m.rod((s * .035, -.29, .88), (s * .06, -.22, .98), .016, '8a7a62', r2=.005, seg=6) for s in SIDE]
    [(m.rod((s * .1, y, .42), (s * .105, y + .01, .06), .035, c, r2=.024, seg=7, mat='fur'), m.cyl(.027, .03, .06, (s * .105, y + .01, 0), '3a3230', seg=7)) for s in SIDE for y in (-.16, .27)]; m.rod((0, .32, .56), (0, .4, .64), .03, c, r2=.012, seg=6, mat='fur'); [m.ico(.07, (S(i * 2) * .1, .12 * i - .1, .62), '9a7a5a', (1, 1.3, .5), mat='fur') for i in range(3)]; return NG
@model
def dogbowl(m): m.log((-.42, 0, .13), (.42, 0, .13), .15, 'bark2', 12); m.box((.7, .2, .07), (0, 0, .25), '2a1c12', bevel=.02); [m.ico(.05, (-.22 + .11 * i, .02 * S(i * 3), .275), 'b5423f' if i % 2 else 'e6dcc6', (1.3, .8, .6), jitter=.1) for i in range(5)]; [m.box((.08, .34, .08), (s * .3, 0, .03), 'wood2', bevel=.01) for s in SIDE]; return NG
# ---------------------------------------------------------------- stores, tools of the yard
@model
def hayrack(m):
    [m.rod((a * .84, b * .84, -.1), (a * .84, b * .84, 1.55), .055, 'wood2', seg=8) for a in SIDE for b in SIDE]; [m.rod((-.84, s * .84, z), (.84, s * .84, z), .035, 'wood3', seg=7) for s in SIDE for z in (.4, 1.4)]; [m.rod((s * .84, -.84, z), (s * .84, .84, z), .035, 'wood3', seg=7) for s in SIDE for z in (.4, 1.4)]; m.ico(.86, (0, 0, .5), 'c9ab5e', (.92, .92, .92), sub=3, jitter=.07, flat=-.45, mat='straw')
    for s in range(4): m.push((0, 0, 0), (0, 0, 90 * s)); m.poly([(-1.08, -1.08, 1.5), (1.08, -1.08, 1.5), (0, 0, 2.25)], [(0, 1, 2)], 'wooddark', two=True); [m.box((2.0 - .5 * i, .03, .2), (0, -1.0 + .25 * i, 1.57 + .18 * i), ['wood2', 'wooddark', 'bark2'][i % 3], (54, 0, 0), bevel=.006) for i in range(4)]; m.pop()
    m.ico(.07, (0, 0, 2.28), 'wood3'); return NG
@model
def woodshed(m):
    [m.rod((a * 1.18, b * .48, -.1), (a * 1.18, b * .48, 1.75 if b < 0 else 1.45), .06, 'wood2', seg=8) for a in SIDE for b in SIDE]; [m.box((2.4, .03, .16), (0, .5, .14 + .18 * i), ['wood', 'wood2', 'wood3'][i % 3], bevel=.006) for i in range(7)]; [m.box((.03, .96, .16), (s * 1.18, 0, .14 + .18 * i), ['wood2', 'wood', 'wood3'][i % 3], bevel=.006) for i in range(7) for s in SIDE]
    for j in range(6):
        for i in range(11): m.log((-1.0 + .2 * i + .03 * S(i * 3 + j), -.4 + .05 * S(i * 5 + j * 3), .1 + .17 * j), (-1.0 + .2 * i, .42, .1 + .17 * j), .085 + .008 * S(i + j * 2), ['bark', 'birch', 'bark2'][(i * 2 + j) % 3], 7)
    shingles(m, 2.8, 1.4, -13, (0, 0, 1.66), n=6); return NG
@model
def rootcellar(m):
    m.ico(1.2, (0, .62, .0), '5b6a34', (1.02, 1.05, .95), sub=3, jitter=.05, flat=-.05, mat='moss'); [m.ico(.24, (S(a) * 1.12, .62 + Co(a) * 1.16, .08), ['stone', 'stone2', 'stone3'][i % 3], (1.1, .9, .8), jitter=.08) for i, a in enumerate([j * .42 - 2.5 for j in range(13)])]
    [m.box((.26, .34, .2), (s * .5, -.8, .12 + .21 * i), ['stone', 'stone2', 'stone3'][(i + (s > 0)) % 3], (0, 0, 2 * S(i * 3)), bevel=.03) for i in range(5) for s in SIDE]; m.box((1.4, .4, .2), (0, -.8, 1.2), 'stone2', bevel=.04); m.box((.72, .07, 1.0), (0, -.72, .56), 'wood2', bevel=.01); [m.box((.012, .08, 1.0), (x, -.725, .56), 'wooddark') for x in (-.18, 0, .18)]; [m.box((.6, .02, .06), (0, -.765, z), 'irondk', bevel=.004) for z in (.26, .86)]; m.ico(.03, (.26, -.79, .56), 'irondk'); [m.card(6, (S(i * 2.4) * .8 * math.sqrt(i / 14), .35 + Co(i * 2.4) * .8 * math.sqrt(i / 14), 1.05 - .4 * i / 14), (S(i), Co(i), 1.4), .22, W=.6, droop=.2) for i in range(14)]; return NG
@model
def scarecrow(m):
    m.rod((0, 0, -.2), (0, 0, 1.72), .035, 'wood2', seg=7); m.rod((-.62, 0, 1.28), (.62, 0, 1.3), .028, 'wood2', seg=7); m.ico(.15, (0, -.01, 1.62), 'd8c49a', (1, .95, 1.1), jitter=.03, mat='weave'); [m.ico(.02, (s * .055, -.145, 1.65), 'black') for s in SIDE]; m.rod((-.05, -.15, 1.56), (.05, -.15, 1.57), .008, 'black', seg=4); m.cyl(.23, .23, .02, (0, 0, 1.71), 'leather2', (6, 4, 0), seg=14); m.cyl(.13, .1, .16, (0, 0, 1.72), 'leather2', (6, 4, 0), seg=12); m.extrude([(-.26, .0), (.24, .04), (.2, .5), (.12, .56), (-.12, .56), (-.2, .5)], .2, (0, .1, .78), 'navy', bevel=.04, mat='weave'); [m.rod((s * .18, 0, 1.29), (s * .54, 0, 1.24), .08, 'navy', r2=.07, seg=8, mat='weave') for s in SIDE]
    [m.rod((s * .54, 0, 1.24), (s * (.68 + .03 * Co(i)), .05 * S(i * 2), 1.2 + .05 * Co(i * 3)), .008, 'straw', seg=4) for s in SIDE for i in range(7)]; [m.rod((.03 * i - .1, 0, .8), (.04 * i - .13, .03 * S(i), .58), .01, 'straw', seg=4) for i in range(7)]; m.rod((S(0) * .1, -.1, 1.36), (.2, -.12, 1.2), .03, 'red', seg=6, mat='weave'); [m.rod((S(a) * .12, Co(a) * .12, 1.42), (S(a + .5) * .12, Co(a + .5) * .12, 1.42), .035, 'red', seg=6, mat='weave') for a in [i * .5 for i in range(13)]]; return NG
@model
def well(m):
    [stones(m, .52, .1 + .17 * j, 13, s=.135) for j in range(4)]; m.cyl(.42, .42, .5, (0, 0, .1), '10161c', seg=16, cap='10161c'); m.cyl(.41, .41, .02, (0, 0, .38), '3a6a80', seg=16, mat='metal'); [m.rod((s * .56, 0, 0), (s * .56, 0, 1.75), .055, 'wood2', seg=8) for s in SIDE]; m.rod((-.7, 0, 1.28), (.72, 0, 1.28), .05, 'wood3', seg=9); [m.rod((-.18 + .05 * i, 0, 1.28), (-.17 + .05 * i, 0, 1.28), .068, 'rope', seg=9) for i in range(8)]; m.rod((.72, 0, 1.28), (.72, -.2, 1.16), .018, 'iron', seg=6); m.rod((.72, -.2, 1.16), (.86, -.2, 1.16), .02, 'wood', seg=6); m.rod((0, -.07, 1.28), (0, -.07, .92), .012, 'rope', seg=5)
    m.cyl(.09, .11, .2, (0, -.07, .7), 'wood3', seg=12); [ring(m, .11 - .01 * (z < .78), z, .008, 'iron', 12) for z in (.74, .86)]; shingles(m, 1.5, .72, -40, (0, .28, 1.86), n=4); shingles(m, 1.5, .72, 40, (0, -.28, 1.86), n=4); m.rod((-.78, 0, 2.1), (.78, 0, 2.1), .035, 'wooddark', seg=7); return NG
@model
def windmill(m):
    [m.rod((a * .85, b * .85, 0), (a * .14, b * .14, 1.5), .07, 'wood2', seg=8) for a in SIDE for b in SIDE]; [m.rod((a, b, .3), (c, d, .3), .04, 'wood', seg=7) for a, b, c, d in ((-.7, -.7, .7, -.7), (.7, -.7, .7, .7), (.7, .7, -.7, .7), (-.7, .7, -.7, -.7))]; stones(m, .9, .05, 14, s=.16); m.box((1.2, 1.5, 1.35), (0, .05, 2.25), 'red2', bevel=.02, mat='paint'); [m.box((1.22, .03, .02), (0, -.71, 1.68 + .17 * i), 'red', mat='paint') for i in range(8)]; [m.box((.06, .06, 1.4), (a * .6, .05 + b * .74, 2.25), 'white', bevel=.01) for a in SIDE for b in SIDE]
    [m.poly([(-.6, .05 + s * .75, 2.92), (.6, .05 + s * .75, 2.92), (0, .05 + s * .75, 3.5)], [(0, 1, 2)], 'red2', two=True, mat='paint') for s in SIDE]; m.push((0, .05, 0), (0, 0, 90)); shingles(m, 1.75, .92, -44, (0, .33, 3.24), n=5); shingles(m, 1.75, .92, 44, (0, -.33, 3.24), n=5); m.pop(); m.box((.34, .04, .4), (0, .8, 2.3), 'wood3', bevel=.01); m.rod((0, .85, 1.9), (0, 2.1, .5), .05, 'wood2', seg=7); [m.rod((-.2, 1.0 + .2 * i, 1.75 - .22 * i), (.2, 1.0 + .2 * i, 1.75 - .22 * i), .02, 'wood3', seg=6) for i in range(5)]; m.rod((0, -.7, 2.75), (0, -1.0, 2.8), .07, 'wooddark', seg=9); return NG
@model
def mill_sails(m): # turns round Y, hub at the origin
    m.cyl(.12, .12, .2, (0, .1, 0), 'wooddark', (90, 0, 0), seg=10)
    for i in range(4):
        m.push((0, 0, 0), (0, 90 * i, 0)); m.rod((0, 0, 0), (0, 0, 2.05), .04, 'wood2', r2=.025, seg=7); [m.rod((.02, 0, .45 + .22 * k), (.42, -.05, .45 + .22 * k), .012, 'wood3', seg=5) for k in range(8)]; [m.rod((x, -.05 * x / .42, .42), (x, -.05 * x / .42, 2.0), .01, 'wood3', seg=5) for x in (.2, .42)]; m.poly([(.03, .005, .45), (.41, -.045, .45), (.41, -.045, 1.7), (.03, .005, 1.95)], [(0, 1, 2, 3)], 'cream', two=True, mat='weave'); m.pop()
    return NG
@model
def sawmill(m):
    [m.rod((x, y, -.2), (x, y, .62), .06, 'wood2', seg=8) for x in (-1.1, 0, 1.1) for y in (-.5, .5)]; [m.log((-1.35, y, .66), (1.35, y, .66), .075, 'wood2', 8) for y in (-.5, .5)]; [m.box((.09, 1.12, .05), (-1.2 + .3 * i, 0, .74), 'wood3', bevel=.008) for i in range(9)]; m.log((-1.15, .02, .9), (.75, .02, .9), .14, 'bark2', 11); [m.box((1.0, .1, .025), (.75, -.34, .8 + .03 * i), ['wood3', 'plank'][i % 2], (0, 0, S(i * 3)), bevel=.004) for i in range(5)]
    [m.rod((.22, s * .4, .74), (.22, s * .4, 1.95), .045, 'wood2', seg=8) for s in SIDE]; m.rod((.22, -.46, 1.93), (.22, .46, 1.93), .05, 'wood', seg=8); m.box((.02, .12, 1.0), (.22, .02, 1.25), 'steel', bevel=.003, mat='metal'); [m.box((.022, .03, .03), (.22, -.05, .8 + .06 * i), 'steel', (45, 0, 0), mat='metal') for i in range(15)]; [m.rod((s * 1.2, -.55, .1), (s * .5, -.55, .62), .035, 'wood', seg=6) for s in SIDE]; m.rod((-.9, .45, .6), (-.9, 1.35, .6), .055, 'wooddark', seg=9); [m.ico(.14, (.2 + .1 * S(i * 3), .1 * Co(i * 3), .02), 'd9b27c', (1.4, 1.2, .4), jitter=.12, mat='straw') for i in range(5)]; return NG
@model
def saw_wheel(m): # turns round Y
    [ring_(m, .72, y) for y in (-.16, .16)]; [m.push((0, 0, 0), (0, 30 * i, 0)) and (m.box((.05, .4, .24), (0, 0, .66), 'wood3', bevel=.008), m.rod((0, 0, 0), (0, 0, .7), .025, 'wood2', seg=6)) and m.pop() for i in range(12)]; m.cyl(.1, .1, .44, (0, .22, 0), 'wooddark', (90, 0, 0), seg=10); return NG
def ring_(m, r, y, n=20): [m.rod((S(a) * r, y, Co(a) * r), (S(a + 2 * PI / n) * r, y, Co(a + 2 * PI / n) * r), .03, 'wood2', seg=6) for a in [i * 2 * PI / n for i in range(n)]]
@model
def brewvat(m): m.cyl(.42, .36, .82, (0, 0, .12), 'wood3', seg=20); [m.box((.008, .02, .8), (S(a) * .405, Co(a) * .405, .52), 'wooddark', (0, 0, -math.degrees(a))) for a in [i * PI / 10 for i in range(20)]]; [ring(m, r, z, .016, 'iron', 20) for r, z in ((.425, .22), (.405, .5), (.385, .8))]; m.cyl(.35, .35, .03, (0, 0, .9), 'c98f3a', seg=20); [m.ico(.06, (S(i * 2.4) * .28 * math.sqrt(i / 12), Co(i * 2.4) * .28 * math.sqrt(i / 12), .93), 'f3e6c6', (1.2, 1.2, .5)) for i in range(12)]; [m.box((.14, .14, .14), (S(a) * .3, Co(a) * .3, .06), 'wood2', bevel=.02) for a in (0, 2.1, 4.2)]; m.rod((0, -.4, .28), (0, -.55, .27), .03, 'wood2', seg=8); m.rod((0, -.5, .24), (0, -.5, .36), .018, 'wood', seg=6); m.rod((.1, .1, .8), (.3, .2, 1.4), .018, 'wood', seg=6); m.cyl(.075, .065, .15, (.2, -.55, 0), 'wood3', seg=10); return NG
@model
def clothesline(m): [(m.rod((s * .85, -.22, 0), (s * .85, 0, 1.45), .028, 'wood2', seg=7), m.rod((s * .85, .22, 0), (s * .85, 0, 1.45), .028, 'wood2', seg=7)) for s in SIDE]; m.rod((-1.0, 0, 1.43), (1.0, 0, 1.43), .024, 'wood3', seg=7); m.extrude([(-.22, 0), (.22, 0), (.24, .5), (.4, .36), (.46, .46), (.24, .66), (-.24, .66), (-.46, .46), (-.4, .36), (-.24, .5)], .05, (-.36, .02, .8), 'red', bevel=.015, mat='weave'); [m.box((.14, .035, .42), (.28 + .2 * i, 0, 1.22), c, bevel=.012, mat='weave') for i, c in enumerate(('cream', 'navy', 'cream'))]; [m.box((.02, .05, .06), (x, 0, 1.45), 'wood', bevel=.004) for x in (-.56, -.16, .28, .48, .68)]; return NG
@model
def watchbell(m): m.rod((-.0, .12, -.2), (0, .12, 2.5), .075, 'wood2', seg=9); m.rod((0, .12, 2.36), (0, -.5, 2.36), .05, 'wood2', seg=8); m.rod((0, .12, 1.95), (0, -.3, 2.34), .035, 'wood', seg=7); m.cyl(.2, .1, .26, (0, -.36, 1.98), 'gold', seg=16); m.cyl(.215, .2, .04, (0, -.36, 1.95), 'gold', seg=16); m.ico(.1, (0, -.36, 2.24), 'gold', (1, 1, .6)); m.ico(.04, (0, -.36, 1.93), 'irondk'); m.rod((0, -.36, 1.93), (0, -.36, 1.15), .01, 'rope', seg=5); m.ico(.03, (0, -.36, 1.14), 'rope'); m.box((.3, .3, .03), (0, 0, 2.62), 'wooddark', (0, 0, 0), bevel=.01); stones(m, .18, .04, 7, s=.09); return NG
@model
def herbrack(m): m.rod((-.62, -.06, 1.86), (.62, -.06, 1.86), .02, 'wood2', seg=7); [m.rod((s * .5, 0, 1.92), (s * .5, -.07, 1.86), .014, 'iron', seg=5) for s in SIDE]; [([m.rod((x, -.06, 1.84), (x + .07 * S(j * 1.3), -.07 + .03 * Co(j), 1.5 - .04 * (j % 3)), .008, c, seg=4, mat='leaf') for j in range(8)], [m.ico(.03, (x + .075 * S(j * 1.3), -.075 + .03 * Co(j), 1.5 - .04 * (j % 3)), c2, jitter=.2, mat='leaf') for j in range(8)], m.ico(.028, (x, -.06, 1.78), 'rope', (1.2, 1.2, .8))) for x, c, c2 in ((-.48, '7a8a4a', 'c08ae0'), (-.24, '6a7a42', 'd8b45a'), (0, '86946a', '86a56a'), (.24, '7a8a4a', 'c3202f'), (.48, '6a7a42', 'c08ae0'))]; return NG
# ---------------------------------------------------------------- water in the house
@model
def sink(m): [m.box((.08, .5, .72), (s * .42, 0, .36), 'wood2', bevel=.01) for s in SIDE]; m.box((.92, .52, .05), (0, 0, .2), 'wood3', bevel=.01); m.box((1.0, .58, .2), (0, 0, .82), 'stone3', bevel=.03); m.box((.76, .38, .05), (0, -.02, .905), '4d5560', bevel=.02); m.box((.7, .34, .02), (0, -.02, .925), '6fa8c0', bevel=.01, mat='metal'); m.box((1.0, .04, .5), (0, .27, 1.15), 'cream', bevel=.01, mat='paint'); [m.box((.15, .012, .15), (-.4 + .16 * i, .245, 1.05 + .16 * j), '2f5d8c' if (i + j) % 2 else 'white', bevel=.004, mat='paint') for i in range(6) for j in range(2)]; pipe(m, [(0, .26, .3), (0, .26, 1.16), (0, .02, 1.22), (0, -.02, 1.1)], .024); m.box((.13, .02, .02), (0, .2, 1.24), 'gold'); m.cyl(.1, .1, .14, (-.24, 0, .23), 'iron', seg=12); m.ico(.05, (.36, -.12, .95), 'e8dcb0', (1.3, 1, .6)); return NG
@model
def shower(m):
    m.cyl(.52, .5, .16, (0, 0, 0), 'wood3', seg=20); [ring(m, .52, z, .014, 'iron', 20) for z in (.05, .12)]; m.cyl(.46, .46, .02, (0, 0, .1), '3a4a52', seg=20); m.box((1.0, .04, 1.9), (0, .5, 1.0), 'cream', bevel=.01, mat='paint'); [m.box((.156, .012, .156), (-.4 + .16 * i, .473, .35 + .16 * j), '3a857e' if (i + j) % 2 else 'white', bevel=.004, mat='paint') for i in range(6) for j in range(9)]
    pipe(m, [(.3, .44, .2), (.3, .44, 2.12), (.05, .3, 2.2), (0, .02, 2.16)], .026); m.cyl(.13, .05, .07, (0, .02, 2.06), 'c07a48', seg=14); [m.rod((S(a) * .5, Co(a) * .5, 2.0), (S(a + .3) * .5, Co(a + .3) * .5, 2.0), .012, 'iron', seg=5) for a in [i * .3 for i in range(21)]]; m.poly([(S(a) * (.5 + .02 * (i % 2)), Co(a) * (.5 + .02 * (i % 2)), z) for i, a in enumerate([1.2 + .13 * k for k in range(11)]) for z in (.5, 1.98)], [(i * 2, i * 2 + 2, i * 2 + 3, i * 2 + 1) for i in range(10)], 'cream', two=True, mat='weave'); [m.ico(.028, (.3 + d, .4, 1.2), c) for d, c in ((-.07, 'red'), (.07, 'blue'))]; return NG
# ---------------------------------------------------------------- the dog sled. The driver stands behind it on the runners; it faces -Y
@model
def dogsled(m):
    for s in SIDE:
        r = [(s * .3, 1.55, .04), (s * .3, -.75, .04), (s * .29, -1.05, .1), (s * .26, -1.25, .28), (s * .16, -1.32, .42)]; [m.rod(a, b, .026, 'wood3', seg=7) for a, b in zip(r, r[1:])]; m.rod((s * .3, 1.55, .012), (s * .3, -.8, .012), .014, 'steel', seg=6, mat='metal'); [m.rod((s * .3, y, .05), (s * .27, y + .02, .3), .022, 'wood2', seg=6) for y in (-.7, -.1, .5, 1.0)]; m.rod((s * .27, -1.1, .3), (s * .27, 1.02, .3), .022, 'wood3', seg=7); h = [(s * .27, 1.0, .3), (s * .28, 1.12, .7), (s * .24, 1.2, 1.02)]; [m.rod(a, b, .022, 'wood2', seg=7) for a, b in zip(h, h[1:])]; m.rod((s * .27, -.95, .3), (s * .28, 1.1, .66), .016, 'wood3', seg=6); [m.box((.1, .34, .02), (s * .3, 1.36, .07), 'leather', bevel=.005)]
    [m.rod((-.27, y, .3), (.27, y, .3), .02, 'wood2', seg=6) for y in (-.9, -.5, -.1, .3, .7, 1.0)]; [m.box((.08, 1.95, .015), (-.2 + .1 * i, .02, .32), ['wood3', 'wood'][i % 2], bevel=.004) for i in range(5)]; m.rod((-.24, 1.2, 1.02), (.24, 1.2, 1.02), .026, 'leather2', seg=8); [m.rod((S(a) * .2, -1.3 + .04, .42 + .0), (S(a + .4) * .2, -1.3 - .04, .42), .018, 'wood3', seg=5) for a in (-1.2, -.8, -.4, 0, .4, .8)]; [m.rod((-.26 + .13 * i, 1.04, .34), (-.26 + .13 * i, 1.14, .84), .01, 'rope', seg=4) for i in range(5)]; m.rod((-.27, 1.13, .84), (.27, 1.13, .84), .014, 'wood2', seg=6); m.box((.5, 1.2, .05), (0, .2, .355), 'furlt', bevel=.03, mat='fur'); m.rod((0, -1.3, .3), (0, -1.7, .32), .012, 'rope', seg=5); return NG
@model
def dogsled_load(m): m.box((.46, .6, .34), (0, -.4, .53), 'wood2', (0, 0, 3), bevel=.02); [m.box((.47, .04, .35), (0, y, .532), 'irondk', (0, 0, 3), bevel=.004) for y in (-.6, -.22)]; m.ico(.24, (0, .22, .56), 'cream', (1, 1.3, .8), sub=2, jitter=.03, mat='weave'); m.cyl(.11, .11, .5, (-.25, .64, .5), 'red', (0, 90, 0), seg=12, mat='knit'); [m.log((-.02 + .13 * i, -.75, .78), (.02 + .12 * i, .3, .8), .055, 'bark2', 7) for i in (-1, 0, 1)]; [m.rod((-.3, y, .34), (0, y, .92), .01, 'rope', seg=4) or m.rod((0, y, .92), (.3, y, .34), .01, 'rope', seg=4) for y in (-.5, -.05, .35)]; return NG
# ---------------------------------------------------------------- in the hand
def _bag(m, c, dot, k=9): m.ico(.17, (0, 0, .13), 'd2b98a', (1, .85, 1), sub=2, jitter=.02, mat='weave'); m.cyl(.07, .1, .07, (0, 0, .25), 'd2b98a', seg=10, mat='weave'); [m.rod((S(a) * .07, Co(a) * .07, .26), (S(a + .7) * .07, Co(a + .7) * .07, .26), .014, 'red', seg=5) for a in [i * .7 for i in range(9)]]; m.box((.13, .01, .1), (0, -.145, .13), 'cream', bevel=.01); m.ico(.035, (0, -.155, .13), dot, (1, .4, 1), jitter=.1, mat='leaf'); [m.ico(.016, (S(i * 2.4) * (.17 + .012 * i), -.05 + Co(i * 2.4) * (.17 + .012 * i), .012), c, (1.2, 1, .8), sub=0) for i in range(k)]
@model
def i_seed_kale(m): _bag(m, '241c1a', '3f6b3a'); return NG
@model
def i_seed_turnip(m): _bag(m, '7a4a2a', '9a4a86'); return NG
@model
def i_seed_barley(m): _bag(m, 'd8b45a', 'd8b45a', 14); return NG
@model
def i_seed_herb(m): _bag(m, '5a4630', 'c08ae0'); return NG
@model
def i_kale(m): m.push((0, 0, 0), scale=1.0); [_kale(m, 0, 0, 2, k) for k in (0, .5)]; m.rod((0, 0, -.06), (0, 0, .08), .03, 'cfe0a8', seg=8); m.pop(); return NG
@model
def i_turnip(m): m.ico(.17, (0, 0, .15), 'efe4d2', (1, 1, .85), sub=2); m.ico(.172, (0, 0, .19), '9a4a86', (1, 1, .66), sub=2); m.rod((0, 0, .04), (.02, 0, -.12), .03, 'efe4d2', r2=.003, seg=7); [(m.rod((0, 0, .28), (S(a) * .1, Co(a) * .1, .5), .012, '9ab86a', seg=5), m.ico(.07, (S(a) * .13, Co(a) * .13, .54), '5f9048' if i % 2 else '4c7a3c', (.8, 1, .4), (30 * Co(a), 30 * S(a), 0), jitter=.14, mat='leaf')) for i, a in enumerate((0, 1.3, 2.6, 3.9, 5.1))]; return NG
@model
def i_barley(m):
    for i in range(11): a = i * 2.4; t = (S(a) * .12, Co(a) * .1, .42 + .05 * S(i)); m.rod((S(a) * .025, Co(a) * .025, -.05), t, .008, 'd8b45a', seg=4, mat='straw'); m.rod(t, (t[0] * 1.35, t[1] * 1.35, t[2] + .18), .024, 'e6c468', r2=.006, seg=6, mat='straw'); [m.rod((t[0] * 1.1, t[1] * 1.1, t[2] + .05 * j), (t[0] * 1.6, t[1] * 1.6, t[2] + .16 + .05 * j), .003, 'f0d88a', seg=3) for j in range(3)]
    [m.rod((S(a) * .035, Co(a) * .035, .14), (S(a + .8) * .035, Co(a + .8) * .035, .14), .012, 'red', seg=5) for a in [i * .8 for i in range(8)]]; return NG
@model
def i_herb(m): [(m.rod((0, 0, 0), (S(a) * .1, Co(a) * .1, .3 + .04 * (i % 3)), .007, '7a9a5a', seg=4), [m.ico(.03, (S(a) * (.04 + .03 * j), Co(a) * (.04 + .03 * j), .1 + .1 * j), '6f8f5a' if j % 2 else '86a56a', (1.3, 1, .6), jitter=.2, mat='leaf') for j in range(3)], m.ico(.028, (S(a) * .11, Co(a) * .11, .34 + .04 * (i % 3)), 'c08ae0' if i % 2 else 'f4e08a', jitter=.2)) for i, a in enumerate([q * .9 for q in range(7)])]; m.ico(.035, (0, 0, .05), 'rope', (1.2, 1.2, .9)); return NG
@model
def i_mushroom(m): [(m.rod((x, y, 0), (x * 1.2, y * 1.2, h), .03 * s, 'f0e6d0', r2=.022 * s, seg=8), m.ico(.1 * s, (x * 1.25, y * 1.25, h + .015), c, (1.2, 1.1, .45), sub=2, jitter=.04, mat='skin')) for x, y, h, s, c in ((0, 0, .2, 1.1, 'c9b492'), (.11, .02, .13, .85, 'e6d6b8'), (-.1, .03, .15, .9, 'd8c4a2'), (.03, -.11, .1, .7, 'e6d6b8'))]; return NG
@model
def i_compost(m): m.ico(.2, (0, 0, .05), '33251a', (1.25, 1, .7), sub=2, jitter=.08, flat=-.04, mat='moss'); [m.ico(.035, (S(i * 2.4) * .2 * math.sqrt(i / 14), Co(i * 2.4) * .16 * math.sqrt(i / 14), .19 - .012 * i), ['4a3624', '6d7a3f', '241a12'][i % 3], jitter=.2, mat='moss') for i in range(14)]; m.rod((.02, 0, .18), (.04, 0, .28), .008, '9ab86a', seg=4); [m.ico(.03, (.04 + s * .03, 0, .295), '6fa04a', (1.3, .7, .4), (0, -25 * s, 0), mat='leaf') for s in SIDE]; return NG
@model
def i_egg(m): [m.rod((S(a) * .2, Co(a) * .17, .03), (S(a + 1) * .2, Co(a + 1) * .17, .06), .014, 'straw', seg=4) for a in [i * .45 for i in range(28)]]; [m.ico(.075, (x, y, .09), c, (.85, .85, 1.12), (0, 24 * x * 9, 0), sub=2) for x, y, c in ((-.08, 0, 'f0e2cc'), (.08, .02, 'e0b48c'), (0, -.09, 'f6ecdc'))]; return NG
@model
def i_milk(m): m.cyl(.13, .15, .24, (0, 0, 0), 'wood3', seg=14); [ring(m, .15, z, .01, 'iron', 14) for z in (.05, .19)]; m.cyl(.122, .122, .02, (0, 0, .235), 'fbf6ea', seg=14); [m.rod((S(a) * .15, 0, .24 + Co(a) * .13), (S(a + .35) * .15, 0, .24 + Co(a + .35) * .13), .009, 'iron', seg=5) for a in [-1.57 + i * .35 for i in range(9)]]; return NG
@model
def i_hen(m): REG['hen'](m); return NG
@model
def i_kid(m): REG['goatkid'](m); return NG
@model
def i_coldwater(m): m.cyl(.11, .11, .26, (0, 0, 0), '9cc8d8', seg=14, mat='metal', glow=.1); m.cyl(.045, .11, .08, (0, 0, .26), '9cc8d8', seg=12, mat='metal'); m.cyl(.045, .045, .07, (0, 0, .33), '9cc8d8', seg=10, mat='metal'); m.cyl(.04, .04, .05, (0, 0, .39), 'd9b27c', seg=8); [m.rod((S(a) * .05, Co(a) * .05, .34), (S(a + .8) * .05, Co(a + .8) * .05, .34), .009, 'rope', seg=5) for a in [i * .8 for i in range(8)]]; return NG
def _dish(m, c, bits): _bowl(m, c); m.cyl(.15, .15, .02, (0, 0, .125), c, seg=16); [m.ico(r, (S(i * 2.4) * .11 * math.sqrt((i + .5) / len(bits)), Co(i * 2.4) * .11 * math.sqrt((i + .5) / len(bits)), .172), q, (1.1, 1, .6), jitter=.1) for i, (q, r) in enumerate(bits)]
@model
def i_turnipmash(m): _dish(m, 'e8a24a', [('f0b45a', .05), ('e8a24a', .055), ('f6c878', .04), ('fff0c0', .03), ('7a4326', .035), ('8a4a2a', .035)]); return NG
@model
def i_omelette(m): m.cyl(.22, .24, .03, (0, 0, 0), 'cream', seg=18); m.extrude([(-.17, -.02), (-.1, .1), (.06, .13), (.17, .03), (.12, -.05), (-.1, -.06)], .05, (0, 0, .03), 'f2c84a', (0, 0, 0), bevel=.02) if False else m.ico(.16, (0, .01, .05), 'f2c84a', (1.15, .72, .3), sub=2, jitter=.03); [m.ico(.02, (S(i * 2.4) * .1, Co(i * 2.4) * .05, .095), ['d99a3a', '5f9048'][i % 2], (1.4, .8, .4)) for i in range(9)]; [m.ico(.022, (.15, -.1 + .03 * i, .04), '6f8f5a', jitter=.3, mat='leaf') for i in range(3)]; return NG
@model
def i_mushsoup(m): _dish(m, 'b89468', [('e6d6b8', .035), ('c9b492', .04), ('e6d6b8', .03), ('6f8f5a', .018), ('c9b492', .035), ('86a56a', .018), ('f0e6d0', .03)]); return NG
@model
def i_kalesoup(m): _dish(m, '9aa45a', [('3f6b3a', .045), ('54804a', .04), ('b5653f', .035), ('efe4d2', .032), ('3f6b3a', .035), ('b5653f', .03), ('54804a', .04)]); return NG
@model
def i_herbtea(m): m.cyl(.12, .1, .16, (0, 0, 0), '3a857e', seg=16, mat='paint'); m.cyl(.105, .105, .01, (0, 0, .15), '9ab04a', seg=16); [m.rod((.12 + .06 * S(a), 0, .085 + .05 * Co(a)), (.12 + .06 * S(a + .5), 0, .085 + .05 * Co(a + .5)), .014, '3a857e', seg=6, mat='paint') for a in [i * .5 for i in range(7)]]; [m.ico(.02, (S(i * 2.1) * .05, Co(i * 2.1) * .05, .165), ['6f8f5a', 'c08ae0', '86a56a'][i % 3], (1.4, .8, .4), jitter=.2) for i in range(5)]; return NG
@model
def i_ale(m): m.cyl(.13, .115, .27, (0, 0, 0), 'wood3', seg=14); [ring(m, .13 - .008 * (z > .15), z, .01, 'iron', 14) for z in (.05, .2)]; [m.ico(.05, (S(i * 2.4) * .08, Co(i * 2.4) * .08, .28), 'fbf2dc', jitter=.05) for i in range(8)]; [m.rod((.13 + .08 * S(a), 0, .13 + .08 * Co(a)), (.13 + .08 * S(a + .5), 0, .13 + .08 * Co(a + .5)), .016, 'wood2', seg=6) for a in [i * .5 for i in range(7)]]; return NG
# ---------------------------------------------------------------- the hound, the gossip, the horse; the one at the roots and the one round the world
@model
def bt_garm(m):
    REG['bt_chain'](m); c = (0, -.5, .72); [m.rod((S(a) * .29, c[1] + Co(a) * .17, c[2] + Co(a) * .25), (S(a) * .4, c[1] - .03 + Co(a) * .22, c[2] + Co(a) * .36), .03, 'irondk', r2=.004, seg=6, mat='metal') for a in [i * PI / 7 for i in range(14)]]; [m.ico(.024, (s * .085, -.72, .955), 'ffb040', glow=.95) for s in SIDE]; [m.rod((.02 + .03 * i, -.62 + .02 * i, .5 - .05 * i), (.05 + .03 * i, -.6 + .02 * i, .45 - .05 * i), .022, 'irondk', seg=6, mat='metal') for i in range(4)]; [m.ico(.05, (S(i * 2.4) * .16, -.52 + .06 * i, .56 - .02 * i), '5a0f0c', (1, 1.4, .5), jitter=.15, mat='fur') for i in range(6)]; return NG
@model
def bt_ratatosk(m): # sized for a squirrel's skull
    m.push((0, -.034, -.02));[m.rod((s * .012, -.128, .148), (s * .013, -.146, .120), .0055, 'f0e2b8', r2=.002, seg=5) for s in SIDE]; _curl(m, [(0, -.1, .185), (0, -.115, .215), (0, -.105, .25)], .008, 'bone'); [m.ico(.0075, (s * .026, -.112, .172), 'ffb050', glow=.95) for s in SIDE]; [m.rod((S(a) * .03, -.085 + Co(a) * .01, .185), (S(a) * .045, -.08, .2 + .008 * Co(a)), .003, 'gold', seg=4) for a in (-1.2, 1.2)]; m.pop(); return NG
@model
def bt_helhest(m): # a skull drawn on a pale horse, and a mane of ice
    m.rod((0, -1.02, 1.74), (0, -1.36, 1.42), .035, 'e6dcc6', r2=.022, seg=6); [(m.ico(.05, (s * .125, -1.09, 1.63), '10181a', (.6, 1, 1)), m.ico(.026, (s * .15, -1.1, 1.63), '90ffe0', glow=.95), m.rod((s * .07, -1.02, 1.78), (s * .12, -.96, 1.98), .03, 'a9cfe6', r2=.004, seg=5, glow=.4)) for s in SIDE]
    for i in range(12): t = i / 11; y, z = -.93 + .62 * t, 1.84 - .3 * t; m.rod((0, y, z - .06), (.05 * S(i * 2.3), y + .13, z + .24 + .07 * S(i * 1.7)), .034, 'c8ecff', r2=.003, seg=5, glow=.35)
    return NG
def _wing(s):
    def f(m):
        b = [(0, 0, 0), (1.1, .1, .1), (2.3, .15, -.1), (3.2, .1, -.5)]; [m.rod((s * a[0], -a[2] * 0 + a[1] * -.0, a[1]), (s * c_[0], 0, c_[1]), .09 - .02 * i, '1d1a16', r2=.07 - .02 * i, seg=8, mat='leather') for i, (a, c_) in enumerate(zip(b, b[1:]))]; tips = [(3.2, 1.0), (2.5, 1.55), (1.7, 1.75), (.8, 1.5), (.1, 1.0)]; root = [(3.0, .0), (2.3, .0), (1.6, .0), (1.0, .0), (.1, .0)]
        [m.rod((s * a[0], a[1], .1), (s * t[0], t[1], .0), .04, '2a251e', r2=.012, seg=6, mat='leather') for a, t in zip(root, tips)]; P = []
        for (a, t) in zip(root, tips): P += [(s * a[0], a[1], .1), (s * (a[0] + t[0]) / 2, (a[1] + t[1]) / 2, .02), (s * t[0], t[1], 0)]
        F = [(i * 3 + j, i * 3 + j + 1, i * 3 + j + 4, i * 3 + j + 3) for i in range(4) for j in range(2)]; m.poly(P, F, '5a3a2a', two=True, mat='leather'); m.rod((s * 3.2, 0, .1), (s * 3.45, -.25, .2), .04, 'bone', r2=.004, seg=6); return NG
    return f
for n_, s_ in (('nid_wingr', 1), ('nid_wingl', 1)): f_ = _wing(s_); f_.__name__ = n_; model(f_)
@model
def nid_head(m):
    c, c2 = '26221c', '14110e'; m.ico(.42, (0, -.2, .1), c, (1.05, 1.35, .8), jitter=.04, mat='bark'); m.ico(.3, (0, -.78, .1), c, (.85, 1.5, .55), jitter=.04, mat='bark'); m.ico(.27, (0, -.66, -.16), '3a2e22', (.8, 1.6, .34), jitter=.03, mat='leather'); [m.ico(.07, (s * .25, -.56, .3), 'd8ff60', (.6, 1.2, .8), glow=.95) for s in SIDE]; [m.rod((s * .27, -.7, .38), (s * .22, -.36, .44), .05, c2, seg=6, mat='bark') for s in SIDE]
    [_curl(m, [(s * .2, 0, .35), (s * .45, .35, .6), (s * .55, .85, .62), (s * .45, 1.2, .82)], .1, '4a3a2a', mat='bark') for s in SIDE]; [_curl(m, [(s * .3, .05, .2), (s * .6, .3, .25), (s * .72, .7, .18)], .07, '4a3a2a', mat='bark') for s in SIDE]; [m.rod((s * (.08 + .06 * (i % 2)), -1.14 + .14 * i, .02), (s * (.08 + .06 * (i % 2)), -1.17 + .14 * i, -.17), .028, 'bone', r2=.003, seg=6) for i in range(6) for s in SIDE]; [m.rod((s * .1, -1.02 + .17 * i, -.14), (s * .11, -1.03 + .17 * i, .02), .02, 'bone', r2=.003, seg=5) for i in range(4) for s in SIDE]; [m.rod((.0 + .08 * S(i * 2), -.8 + .2 * i, .32 + .06 * i), (.05 * S(i * 2), -.62 + .22 * i, .62 + .07 * i), .055, c2, r2=.006, seg=6, mat='bark') for i in range(5)]
    [m.rod((s * .08, -.75, -.3), (s * (.1 + .05 * i), -.6 + .1 * i, -.62 - .05 * i), .02, '4a3a2a', r2=.004, seg=5, mat='bark') for s in SIDE for i in range(3)]; [m.ico(.028, (s * .07, -1.2, .2), 'c8ff50', glow=.6) for s in SIDE]; return NG
@model
def nid_seg(m): m.ico(.5, (0, 0, 0), '26221c', (.9, 1.2, .84), jitter=.045, mat='bark'); m.ico(.42, (0, 0, -.15), '4a3828', (.86, 1.15, .7), jitter=.02, mat='leather'); [m.rod((.06 * S(i * 3), -.3 + .24 * i, .34), (.1 * S(i * 3), -.1 + .24 * i, .72), .065, '14110e', r2=.006, seg=6, mat='bark') for i in range(3)]; [_curl(m, [(s * .38, -.3, .1), (s * .46, 0, .16), (s * .4, .36, .06)], .05, '3a2c1e', mat='bark') for s in SIDE]; [m.ico(.026, (s * .44, -.12 + .2 * i, .02 - .06 * i), 'c8ff50', glow=.75) for s in SIDE for i in range(2)]; [m.ico(.09, (s * .3, .1, .3), '4a5a2a', (1.4, 1.2, .5), jitter=.2, mat='moss') for s in SIDE]; return NG
@model
def nid_tail(m): _curl(m, [(0, -.35, 0), (0, .2, 0), (.05, .7, .02), (-.05, 1.2, .1), (.06, 1.6, .06)], .34, '26221c', mat='bark'); [m.rod((S(a) * .06, .9 + .1 * i, .06), (S(a) * .36, 1.2 + .14 * i, .1 + .2 * Co(a)), .035, '4a3a2a', r2=.004, seg=5, mat='bark') for i, a in enumerate((0, 1.5, 3, 4.5))]; return NG
@model
def mid_head(m):
    c, c2 = '1f4d5c', '12303c'; m.ico(.44, (0, -.2, .08), c, (1.08, 1.4, .74), sub=2, jitter=.025, mat='leather'); m.ico(.32, (0, -.82, .04), c, (.95, 1.45, .56), sub=2, jitter=.02, mat='leather'); m.ico(.31, (0, -.64, -.18), 'c9d8c8', (.92, 1.6, .36), sub=2, mat='leather'); [m.ico(.085, (s * .29, -.56, .24), '8ff0ff', (.6, 1, 1), glow=.95) for s in SIDE]; [m.ico(.036, (s * .335, -.6, .245), 'black', (.6, .5, 1.5)) for s in SIDE]
    for s in SIDE:
        for i in range(5): a = -.5 + .5 * i; m.rod((s * .36, .1, .05), (s * (.8 + .1 * S(i)), .42 + .06 * i, .05 + a * .5), .03, 'c9b98a', r2=.006, seg=5)
        P = [(s * .36, .1, .05)] + [(s * (.8 + .1 * S(i)), .42 + .06 * i, .05 + (-.5 + .5 * i) * .5) for i in range(5)]; m.poly(P, [(0, i + 1, i + 2) for i in range(4)], '3a8a98', two=True, mat='leather'); _curl(m, [(s * .16, -1.2, .1), (s * .4, -1.5, .0), (s * .5, -1.9, -.3)], .035, 'c9b98a')
    P = []; 
    for i in range(7): y = -.7 + .25 * i; P += [(0, y, .3 + .03 * i), (0, y + .12, .62 + .12 * S(i * .6 + .4))]; m.rod(P[-2], P[-1], .026, 'c9b98a', r2=.006, seg=5)
    m.poly(P, [(i * 2, i * 2 + 2, i * 2 + 3, i * 2 + 1) for i in range(6)], '3a8a98', two=True, mat='leather'); [m.rod((s * (.1 + .05 * (i % 2)), -1.24 + .13 * i, -.02), (s * (.1 + .05 * (i % 2)), -1.27 + .13 * i, -.2 - .06 * (i == 1)), .028, 'f4f1ea', r2=.003, seg=6) for i in range(7) for s in SIDE]; [m.ico(.06 + .02 * S(i), (S(i * 2.4) * .3, -.1 + .1 * i, .36 - .02 * i), 'd8d4c4', (1, 1, .6), jitter=.1) for i in range(5)]; return NG
@model
def mid_seg(m):
    m.ico(.5, (0, 0, 0), '1f4d5c', (.94, 1.2, .84), sub=2, jitter=.02, mat='leather'); m.ico(.42, (0, 0, -.15), 'c9d8c8', (.9, 1.16, .72), sub=2, mat='leather'); [m.ico(.1, (S(a) * .4, -.3 + .2 * j, Co(a) * .35), '2f6a78' if (i + j) % 2 else '17404e', (1, 1.2, .5), (0, math.degrees(a), 0), mat='metal') for i, a in enumerate((-1.3, -.8, -.35, .35, .8, 1.3)) for j in range(4)]; P = [(0, -.5, .36), (0, -.42, .68), (0, 0, .4), (0, .08, .78), (0, .5, .36), (0, .56, .66)]; m.poly(P, [(0, 2, 3, 1), (2, 4, 5, 3)], '3a8a98', two=True, mat='leather'); [m.rod(P[i], P[i + 1], .024, 'c9b98a', r2=.005, seg=5) for i in (0, 2, 4)]; [m.ico(.026, (s * .46, y, -.02), '60e0ff', glow=.85) for s in SIDE for y in (-.25, .05, .35)]; [m.ico(.05, (.3, .2, .28), 'd8d4c4', jitter=.12), m.ico(.04, (.36, .1, .22), 'c8c0ac', jitter=.12)]; return NG
@model
def mid_tail(m): _curl(m, [(0, -.35, 0), (0, .2, 0), (0, .7, .02), (0, 1.15, .1)], .34, '1f4d5c', mat='leather'); m.poly([(0, .6, .1), (0, 1.0, .75), (0, 1.75, .95), (0, 1.35, .1), (0, 1.7, -.6), (0, 1.0, -.4)], [(0, 1, 2, 3), (0, 3, 4, 5)], '3a8a98', two=True, mat='leather'); [m.rod((0, .75, .1), p, .025, 'c9b98a', r2=.005, seg=5) for p in ((0, 1.0, .72), (0, 1.72, .92), (0, 1.66, -.56), (0, 1.0, -.38))]; return NG
@model
def i_garmtooth(m): _curl(m, [(0, 0, 0), (.03, 0, .2), (.12, 0, .38), (.26, 0, .48)], .085, 'e6dcc6'); m.ico(.09, (-.01, 0, .0), '5a0f0c', (1.2, 1.1, .6), jitter=.1, mat='leather'); [m.rod((S(a) * .075, Co(a) * .075, .06), (S(a + .7) * .075, Co(a + .7) * .075, .06), .013, 'irondk', seg=5, mat='metal') for a in [i * .7 for i in range(9)]]; m.rod((.02, -.06, .1), (.08, -.05, .3), .008, 'ff5030', seg=4, glow=.8); return NG
@model
def i_rootscale(m): m.extrude([(0, 0), (.17, .1), (.2, .3), (.08, .48), (-.1, .46), (-.2, .28), (-.15, .08)], .045, (0, .02, 0), '26221c', bevel=.015, mat='bark'); [m.rod((-.12 + .02 * i, -.03, .1 + .09 * i), (.13 - .015 * i, -.03, .12 + .09 * i), .008, '5a4630', seg=4) for i in range(4)]; m.rod((0, -.035, .04), (.02, -.035, .42), .012, 'c8ff50', seg=5, glow=.85); return NG
@model
def i_seascale(m): m.ico(.26, (0, 0, .26), '1f4d5c', (1, .2, 1.1), sub=2, jitter=.02, mat='metal'); [m.rod((S(a) * .05, -.05, .06 + Co(a) * .05), (S(a) * .24, -.04, .3 + Co(a) * .2), .008, '8ff0ff', seg=4, glow=.5) for a in (-1.1, -.55, 0, .55, 1.1)]; m.ico(.04, (.14, -.05, .12), 'd8d4c4', jitter=.12); return NG
@model
def i_garmblade(m): grip(m, 'black', 'irondk') if False else None; m.rod((0, 0, -.2), (0, 0, .02), .022, 'leather2', seg=8); m.ico(.04, (0, 0, -.23), 'e6dcc6', jitter=.05); [m.rod((0, 0, .03), (s * .17, 0, .07), .028, 'irondk', r2=.01, seg=7, mat='metal') for s in SIDE]; m.extrude([(-.045, .04), (-.06, .5), (-.035, .85), (0, 1.02), (.035, .85), (.06, .5), (.045, .04)], .022, (0, .011, 0), '2c2a30', bevel=.006, mat='metal'); [m.rod((s * .05, 0, .16 + .13 * i), (s * .1, 0, .24 + .13 * i), .016, 'irondk', r2=.002, seg=5, mat='metal') for i in range(5) for s in SIDE]; m.rod((0, -.016, .08), (0, -.016, .84), .008, 'ff5030', seg=4, glow=.9); return NG
@model
def i_rootbow(m):
    p = [(.1, 0, -.72), (.2, 0, -.5), (.1, 0, -.22), (.0, 0, 0), (.1, 0, .22), (.2, 0, .5), (.1, 0, .72)]; [m.rod(a, b, .026, '3a2c1e', seg=7, mat='bark') for a, b in zip(p, p[1:])]; [m.rod(q, (q[0] + .09 * S(i * 2), .05 * Co(i * 3), q[2] + .08 * Co(i)), .01, '4a3a2a', r2=.002, seg=4, mat='bark') for i, q in enumerate(p)]; [m.ico(.022, (q[0] + .02, 0, q[2] + .05), '6fa04a', (1.4, .6, 1), jitter=.2, mat='leaf') for q in p[1:-1:2]]; m.rod(p[0], (-.08, 0, 0), .004, 'c8ff50', seg=4, glow=.6); m.rod((-.08, 0, 0), p[-1], .004, 'c8ff50', seg=4, glow=.6); _bind(m, 0, 'leather') if False else m.rod((0, 0, -.07), (0, 0, .07), .034, 'leather2', seg=8); return NG
@model
def i_serpentmail(m): _coat(m, '1f4d5c', 'c9b98a', 'leather2'); [m.ico(.045, (x, -.125, z), '2f6a78' if (i + j) % 2 else '3a8a98', (1, .4, 1), mat='metal') for i, x in enumerate((-.14, -.05, .05, .14)) for j, z in enumerate((.22, .31, .4, .49, .58))]; m.ico(.035, (0, -.16, .62), '8ff0ff', glow=.9); return NG
def _tro(k, i, s=1.0):
    def f(m): _plaque(m); m.push((0, -.12, 1.5), (0, 0, 0), s); REG[i](m); m.pop(); [m.rod((S(a) * .27, -.07, 1.66 + Co(a) * .27), (S(a) * .34, -.09, 1.66 + Co(a) * .34), .022, 'gold', r2=.004, seg=6) for a in [q * PI / 8 for q in range(16)]]; return NG
    f.__name__ = 'tr_' + k; model(f)
_tro('garm', 'i_garmtooth', .8); _tro('nidhogg', 'i_rootscale', .75); _tro('midgardsorm', 'i_seascale', .75)
