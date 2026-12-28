"""Saunas that open for whoever sits in them, fires and stoves of more kinds, and weapons that come home when thrown.
A sauna is two models: the house itself, and `_lid`, the front and the roof, which is taken away in the close-up."""
import math
from lib import *
from items import _haft, _bind
from stuff import blade, grip
from homes import ring
from bronze import turned, studs
S, Co, PI = math.sin, math.cos, math.pi; NG = dict(ground=False); SIDE = (-1, 1); ST = ('stone', 'stone2', 'stone3', 'stonedk')
IRON, BRO, SIL, RUNE = '4a4f57', 'b98a3c', 'dfe5ea', 'c9a24a'
# ---------------------------------------------------------------- thrown, and home again
def axehead(m, pts, z, c='steel', d=.05, edge=None):
    m.extrude(pts, d, (0, 0, z), c, bevel=.012, mat='metal')
    if edge: m.extrude(edge, d * .62, (0, 0, z), 'white', bevel=.004, mat='metal')
def wrap(m, a, b, n, c='leather', r=.028): [m.cyl(r, r, (b - a) / n * .82, (0, 0, a + (b - a) * i / n), c if i % 2 else 'leather2', seg=9) for i in range(n)]
def bent(m, L, c, r=.022, k=.05, z0=-.16):
    p = [(k * S(PI * i / 7) - k * .3, 0, z0 + (L - z0) * i / 7) for i in range(8)]; [m.rod(a, b, r, c, seg=9) for a, b in zip(p, p[1:])]; m.ico(r * 1.35, p[0], c); return p
@model
def i_hookaxe(m):
    bent(m, .56, 'wood3'); wrap(m, -.12, .1, 6); axehead(m, [(-.07, -.05), (.06, -.07), (.17, -.2), (.26, -.12), (.27, .08), (.17, .15), (.06, .05), (-.07, .05)], .5, 'steel', .045, [(.205, -.17), (.26, -.12), (.27, .08), (.21, .125), (.235, -.02)])
    m.box((.075, .062, .11), (.0, 0, .5), 'irondk', bevel=.012, mat='metal'); [m.cyl(.034, .034, .02, (.012, 0, z), BRO, seg=10, mat='metal') for z in (.42, .58)]; m.extrude([(-.07, -.03), (-.14, -.0), (-.07, .03)], .03, (0, 0, .5), 'irondk', bevel=.006, mat='metal'); [m.card and m.rod((-.02, .0, -.17), (-.05 - .02 * i, .01 * i, -.29), .006, ('white', 'red')[i % 2], r2=.012, seg=5) for i in range(3)]
@model
def i_ravenaxe(m):
    bent(m, .62, 'black', .023, .06); wrap(m, -.12, .12, 7, 'navy'); P = [(-.06, -.05), (.07, -.06), (.15, -.23), (.27, -.27), (.24, -.12), (.33, -.02), (.25, .06), (.29, .2), (.15, .17), (.06, .06), (-.06, .06)]
    axehead(m, P, .55, IRON, .05, [(.27, -.27), (.24, -.12), (.33, -.02), (.25, .06), (.29, .2), (.23, .14), (.2, .05), (.255, -.02), (.19, -.11), (.22, -.21)])
    for f in (-1, 1): m.ico(.02, (.1, f * .028, .56), 'ice', (1, .4, 1), glow=.85); [m.box((.1, .008, .011), (.17, f * .028, .47 + .035 * i), 'ice', (0, 24 - 12 * i, 0), glow=.55, bevel=.002) for i in range(4)]
    m.extrude([(-.05, -.04), (-.13, -.05), (-.24, .02), (-.13, .045), (-.05, .05)], .034, (0, 0, .55), IRON, bevel=.008, mat='metal'); m.ico(.013, (-.12, -.02, .56), 'red', glow=.7); m.ico(.013, (-.12, .02, .56), 'red', glow=.7); [m.cyl(.034, .034, .022, (.014, 0, z), SIL, seg=10, mat='metal') for z in (.46, .64, .2)]
    [m.extrude([(-.012, 0), (.012, 0), (.02, -.1), (0, -.16), (-.02, -.1)], .006, (-.02 + .03 * i, .0, -.16), 'black', (0, 14 - 14 * i, 0)) for i in range(3)]
@model
def i_homehammer(m):
    m.cyl(.026, .024, .5, (0, 0, -.1), 'wood3', seg=9); wrap(m, -.08, .16, 7); m.box((.3, .13, .13), (0, 0, .44), 'steel', bevel=.026, mat='metal'); [m.box((.05, .152, .152), (s * .135, 0, .44), 'iron', bevel=.016, mat='metal') for s in SIDE]; m.box((.09, .14, .14), (0, 0, .44), BRO, bevel=.01, mat='metal'); m.ico(.034, (0, 0, .53), 'irondk', (1, 1, .6)); ring(m, .045, -.14, .008, 'iron', 12); [m.rod((0, 0, -.14), (.02 * S(a), .02 * Co(a), -.3), .01, 'leather', r2=.006, seg=5) for a in (0, 2.1, 4.2)]
    for f in (-1, 1): [m.box((.05, .007, .01), (x, f * .068, .44 + z), 'black', (0, r, 0), bevel=.001) for x, z, r in ((-.075, .02, 50), (-.075, -.02, -50), (.075, .02, -50), (.075, -.02, 50))]
@model
def i_thunderer(m):
    m.cyl(.03, .026, .46, (0, 0, -.12), IRON, seg=10, mat='metal'); wrap(m, -.1, .16, 8, 'navy', .035); P = [(-.2, -.085), (-.15, -.11), (.15, -.11), (.2, -.085), (.225, 0), (.2, .085), (.15, .11), (-.15, .11), (-.2, .085), (-.225, 0)]; m.extrude(P, .19, (0, 0, .46), IRON, bevel=.022, mat='metal')
    [m.box((.028, .205, .2), (s * .115, 0, .46), RUNE, bevel=.008, mat='metal') for s in SIDE]; m.box((.12, .207, .13), (0, 0, .46), '2c3038', bevel=.012, mat='metal'); m.extrude([(-.07, 0), (.07, 0), (0, .1)], .1, (0, 0, .565), IRON, bevel=.012, mat='metal'); ring(m, .042, .36, .012, RUNE, 14); ring(m, .05, -.17, .012, RUNE, 14)
    for f in (-1, 1):
        q = [(-.045, .5), (.0, .47), (-.018, .46), (.045, .42)]; [m.rod((a[0], f * .107, a[1]), (b[0], f * .107, b[1]), .008, '9fdcff', seg=5, glow=.95) for a, b in zip(q, q[1:])]; [m.ico(.014, (s * .17, f * .097, .46 + z), 'ffb648', glow=.75) for s in SIDE for z in (-.045, .045)]
    m.ico(.032, (0, 0, -.15), 'ffb648', glow=.7)
# ---------------------------------------------------------------- for the hand
@model
def i_beardaxe(m): _haft(m, .72, 'wooddark', .023); wrap(m, -.08, .12, 6); axehead(m, [(-.06, -.045), (.05, -.05), (.12, -.07), (.13, -.27), (.24, -.29), (.27, -.1), (.25, .1), (.12, .055), (.05, .05), (-.06, .05)], .64, 'steel', .044, [(.2, -.283), (.24, -.29), (.27, -.1), (.25, .1), (.215, .087), (.23, -.1)]); m.box((.07, .06, .13), (0, 0, .64), 'irondk', bevel=.012, mat='metal'); [m.cyl(.034, .034, .018, (0, 0, z), BRO, seg=10, mat='metal') for z in (.54, .73, .3)]
@model
def i_atgeir(m): m.rod((0, 0, -.8), (0, 0, .82), .021, 'wooddark', seg=9); m.cyl(.034, .026, .2, (0, 0, .72), IRON, seg=10, mat='metal'); m.extrude([(-.03, 0), (.045, 0), (.088, .16), (.085, .4), (.02, .66), (-.02, .5), (-.028, .2)], .022, (0, 0, .9), 'steel', bevel=.008, mat='metal'); m.extrude([(.055, .04), (.088, .16), (.085, .4), (.02, .66), (.012, .6), (.06, .38), (.062, .17)], .014, (0, 0, .9), 'white', bevel=.003, mat='metal'); m.extrude([(-.02, .06), (-.13, .02), (-.05, .15)], .02, (0, 0, .9), 'steel', bevel=.006, mat='metal'); [m.cyl(.036, .036, .02, (0, 0, z), BRO, seg=10, mat='metal') for z in (.74, .9)]; wrap(m, -.12, .16, 7); wrap(m, .4, .56, 4); m.cyl(.026, .006, .1, (0, 0, -.89), 'iron', seg=8)
@model
def i_ulfberht(m):
    m.cyl(.021, .024, .19, (0, 0, -.095), 'leather2', seg=10); [m.cyl(.0255, .0255, .008, (0, 0, -.08 + .032 * i), SIL, seg=10, mat='metal') for i in range(6)]
    for i, (x, r) in enumerate(((-.04, .026), (-.02, .032), (0, .036), (.02, .032), (.04, .026))): m.ico(r, (x, 0, -.128), SIL, (.72, .8, 1), mat='metal')
    m.box((.11, .044, .022), (0, 0, -.108), 'irondk', bevel=.008, mat='metal'); m.extrude([(-.1, 0), (.1, 0), (.092, .034), (-.092, .034)], .05, (0, 0, .098), IRON, bevel=.01, mat='metal'); [m.box((.012, .053, .02), (-.075 + .03 * i, 0, .115), SIL, bevel=.002, mat='metal') for i in range(6)]
    m.extrude([(-.039, 0), (.039, 0), (.034, .56), (.019, .74), (0, .82), (-.019, .74), (-.034, .56)], .019, (0, 0, .13), 'steel', bevel=.008, mat='metal'); m.extrude([(-.012, .01), (.012, .01), (.009, .6), (-.009, .6)], .0215, (0, 0, .13), '8b939c', bevel=.002, mat='metal')
@model
def i_repeater(m):
    m.box((.06, .07, .62), (0, 0, .12), 'wooddark', bevel=.016); m.box((.07, .12, .2), (0, .035, -.2), 'wooddark', bevel=.022); z = .4; p = [(-.32, 0, z - .15), (-.21, 0, z - .04), (0, 0, z), (.21, 0, z - .04), (.32, 0, z - .15)]; [m.rod(a, b, .02, 'steel', seg=8, mat='metal') for a, b in zip(p, p[1:])]; [m.rod(p[i], (0, -.03, .14), .005, 'cream', seg=4) for i in (0, 4)]
    m.box((.075, .15, .24), (0, -.11, .2), 'wood3', bevel=.012); m.box((.085, .02, .25), (0, -.19, .2), IRON, bevel=.006, mat='metal'); [m.box((.083, .155, .018), (0, -.11, q), BRO, bevel=.004, mat='metal') for q in (.1, .3)]; [m.rod((x, -.19, .1), (x, -.19, .27), .007, 'wood', seg=5) for x in (-.02, .005, .028)]
    m.rod((.045, 0, .02), (.12, .02, .1), .013, 'iron', seg=7); m.rod((.12, .02, .1), (.13, .03, -.1), .015, 'iron', seg=7); m.ico(.026, (.13, .03, -.12), 'wood3'); m.rod((0, .04, 0), (0, .11, -.05), .01, 'irondk'); m.box((.066, .02, .2), (0, .035, .2), BRO, bevel=.004, mat='metal')
@model
def i_warflail(m):
    _haft(m, .5, 'wooddark', .026); wrap(m, -.1, .14, 7); m.cyl(.036, .032, .08, (0, 0, .46), IRON, seg=10, mat='metal'); m.ico(.034, (0, 0, .55), IRON)
    for i in range(3): m.push((.035 + .05 * i, 0, .575 + .028 * i), (90 * (i % 2), 42, 0)); ring(m, .03, 0, .009, 'iron', 10); m.pop()
    c = (.23, 0, .69); m.ico(.092, c, 'steel', sub=2, mat='metal'); m.cyl(.095, .095, .022, (c[0], 0, c[2] - .011), BRO, seg=18, mat='metal'); [m.ico(.02, (c[0] + S(a) * .092 * Co(e), Co(a) * .092 * Co(e), c[2] + .092 * S(e)), 'white', sub=1, mat='metal') for e, n in ((.62, 6), (-.62, 6)) for a in [k * 2 * PI / n for k in range(n)]]
@model
def i_birchwhisk(m):
    m.cyl(.024, .028, .2, (0, 0, -.14), 'birch', seg=9); [m.cyl(.034, .034, .014, (0, 0, z), 'rope', seg=9) for z in (.0, .022, .044)]; R = m.rng
    for i in range(22): a = i * 2.4; r = .05 + .1 * math.sqrt(i / 22); q = (S(a) * r, Co(a) * r, .34 + .1 * R.random()); m.rod((S(a) * .014, Co(a) * .014, .05), q, .005, 'bark2', seg=4); [m.ico(.03, (q[0] * (.55 + .2 * k) + R.uniform(-.02, .02), q[1] * (.55 + .2 * k) + R.uniform(-.02, .02), .14 + .095 * k + R.uniform(-.02, .03)), ('green', '6b8a45', '557a3a')[(i + k) % 3], (.75, .2, 1.1), (R.uniform(-50, 50), 0, math.degrees(-a)), sub=1) for k in range(3)]
# ---------------------------------------------------------------- what a smith adds. All are fitted to the width of the weapon where they sit
@model
def gp_collar(m): m.cyl(1.1, 1.1, .8, (0, 0, -.4), BRO, seg=20, mat='metal'); [m.cyl(1.17, 1.17, .14, (0, 0, z), 'd8b566', seg=20, mat='metal') for z in (-.47, .33)]; return NG
@model
def gp_strap(m): m.cyl(1.1, 1.1, .7, (0, 0, -.35), 'irondk', seg=20, mat='metal'); [m.cyl(1.17, 1.17, .12, (0, 0, z), 'steel', seg=20, mat='metal') for z in (-.42, .3)]; [m.ico(.13, (S(a) * 1.12, Co(a) * 1.12, 0), 'd8b566', (1, 1, 1), sub=1, mat='metal') for a in [i * PI / 4 for i in range(8)]]; return NG
@model
def gp_lobes(m): [m.ico(r, (x, 0, -.5), 'd8b566', (.8, .8, 1), sub=2, mat='metal') for x, r in ((-1.15, .62), (-.6, .8), (0, .92), (.6, .8), (1.15, .62))]; m.box((2.9, 1.1, .42), (0, 0, .02), 'irondk', bevel=.14, mat='metal'); [m.box((.13, 1.14, .44), (-1.05 + .525 * i, 0, .02), SIL, bevel=.03, mat='metal') for i in range(5)]; return NG
# ---------------------------------------------------------------- fires
def embers(m, r, z, n=10, k=1): [m.ico(.05 * k, (S(i * 2.4) * r * math.sqrt(i / n), Co(i * 2.4) * r * math.sqrt(i / n), z), 'ember', jitter=.2, glow=.8) for i in range(n)]
def pipe(m, x, y, z0, z1=2.5, r=.065): m.rod((x, y, z0), (x, y, z1), r, 'irondk', seg=12, mat='metal'); [m.cyl(r * 1.22, r * 1.22, .035, (x, y, z), 'iron', seg=12, mat='metal') for z in (z0 + .02, (z0 + z1) / 2)]
def firedoor(m, x, y, z, w, h, glow=.75, bars=4): m.box((w, .035, h), (x, y, z), 'irondk', bevel=.01, mat='metal'); m.box((w * .74, .02, h * .56), (x, y - .016, z), 'ember', glow=glow); [m.box((.012, .03, h * .62), (x - w * .3 + w * .6 * i / max(1, bars - 1), y - .02, z), 'irondk', bevel=.002, mat='metal') for i in range(bars)]; m.ico(.02, (x + w * .42, y - .035, z), 'gold', mat='metal')
@model
def firering(m):
    for j in range(2):
        for i in range(13): a = (i + .5 * j) * 2 * PI / 13; m.ico(.135 - .012 * j + .015 * S(i * 7), (S(a) * (.55 - .03 * j), Co(a) * (.55 - .03 * j), .07 + .15 * j), ST[(i * 2 + j) % 4], (1.15, .85, .82), (0, 0, -math.degrees(a)), jitter=.09)
    m.cyl(.46, .46, .05, (0, 0, .02), '1d1714', seg=16, mat='moss'); [m.log((S(a) * .34, Co(a) * .34, .08), (-S(a) * .03, -Co(a) * .03, .34), .055, 'bark' if i % 2 else 'wooddark', 8) for i, a in enumerate([k * 2 * PI / 6 for k in range(6)])]; embers(m, .3, .09, 14); return NG
@model
def logcandle(m):
    m.cyl(.21, .2, .84, (0, 0, 0), 'bark', seg=16, cap='woodend', jitter=.02); [m.box((.4, .035, .5), (0, 0, .6), '17110e', (0, 0, r), bevel=.002, mat='moss') for r in (0, 60, 120)]
    for i in range(6): a = math.radians(30 * (2 * i + 1)); m.box((.05, .012, .34), (S(a + PI / 6) * .205, Co(a + PI / 6) * .205, .63), 'ember', (0, 0, -math.degrees(a + PI / 6)), glow=.75, bevel=.002)
    embers(m, .13, .84, 8, .8); [m.ico(.05, (S(a) * .25, Co(a) * .25, .03), 'bark2', (1.6, .5, .4), (0, 0, a * 50), jitter=.2) for a in (.4, 2.2, 3.9, 5.3)]; return NG
@model
def rocketstove(m):
    c = 'b9835c'; d = '9a6844'; turned(m, [(.24, 0), (.25, .05), (.2, .2), (.185, .5), (.2, .68), (.215, .73), (.13, .74), (.115, .6), (.11, .3)], c, 22, mat='stone'); m.push((0, -.16, .17), (90, 0, 0)); turned(m, [(.13, 0), (.12, .02), (.115, .16), (.13, .2), (.085, .2), (.08, .02)], d, 18, mat='stone'); m.pop(); m.cyl(.105, .105, .02, (0, 0, .58), 'ember', seg=14, glow=.9); m.ico(.05, (0, -.34, .17), 'ember', glow=.75)
    [m.rod((-.03 + .02 * i, -.2, .13 + .012 * i), (-.06 + .04 * i, -.62, .1 + .02 * (i % 2)), .013, ('bark2', 'wood3', 'bark')[i % 3], seg=6) for i in range(5)]; [m.box((.05, .04, .05), (S(a) * .165, Co(a) * .165, .76), 'stone2', (0, 0, -math.degrees(a)), bevel=.01) for a in (0, 2.1, 4.2)]; [m.cyl(.196, .196, .012, (0, 0, z), 'cream', seg=22, mat='stone') for z in (.4, .47)]; [m.ico(.012, (S(a) * .195, Co(a) * .195, .435), 'red', (1, 1, 1), sub=0) for a in [i * PI / 6 for i in range(12)]]; return NG
def blocks(m, w, d, z0, z1, rows, n, cols, y=0, x=0, gap=.012):
    for j in range(rows):
        h = (z1 - z0) / rows; off = .5 * (j % 2)
        e = [-w / 2] + [-w / 2 + w * (i + off) / n for i in range(0 if off else 1, n)] + [w / 2]
        for i, (a, b) in enumerate(zip(e, e[1:])):
            if b - a > .02: m.box((b - a - gap, d, h - gap), (x + (a + b) / 2, y, z0 + h * (j + .5)), cols[(i * 2 + j * 3) % len(cols)], bevel=.016, vary=.05, mat='stone')
SO = ('8a9a93', '7d8d86', '95a49c', '84948d')
@model
def soapstove(m):
    m.box((1.0, .88, .1), (0, 0, .05), 'stonedk', bevel=.02); blocks(m, .94, .8, .1, .96, 4, 3, SO); m.box((.9, .76, .8), (0, 0, .55), '55625c', bevel=.01, mat='stone'); m.box((1.02, .88, .1), (0, 0, 1.03), '95a49c', bevel=.03, mat='stone'); blocks(m, .6, .4, 1.08, 1.9, 4, 2, SO, y=.2); m.box((.56, .36, .8), (0, .2, 1.48), '55625c', bevel=.01, mat='stone'); m.box((.7, .5, .08), (0, .2, 1.94), '95a49c', bevel=.025, mat='stone'); pipe(m, 0, .2, 1.96, 2.5)
    firedoor(m, 0, -.41, .58, .42, .36); m.box((.4, .02, .09), (0, -.415, .27), 'irondk', bevel=.006, mat='metal'); m.ico(.018, (0, -.435, .27), 'gold')
    for x in (-.32, .32): [m.rod((x + .05 * S(a), -.404, .72 + .05 * Co(a)), (x + .05 * S(a + .8), -.404, .72 + .05 * Co(a + .8)), .007, '4e5b55', seg=4) for a in [k * .785 for k in range(8)]]; [m.rod((x, -.404, .72), (x + .045 * S(a), -.404, .72 + .045 * Co(a)), .006, '4e5b55', seg=4) for a in [k * PI / 3 for k in range(6)]]
    return NG
def moose(m, x, z, k, s):
    """a moose in relief, on the side of the stove that faces +x or -x"""
    m.push((x, 0, z), (0, 0, 90 if s > 0 else -90), k); P = [(-.3, .1), (-.24, .17), (-.05, .19), (.08, .24), (.2, .18), (.3, .08), (.27, .03), (.17, .07), (.1, .0), (.1, -.24), (.05, -.24), (.03, -.02), (-.16, -.03), (-.2, -.24), (-.25, -.24), (-.26, 0)]; m.extrude(P, .05, color='4a4f57', bevel=.012, mat='metal'); m.extrude([(.12, .2), (.02, .3), (.0, .4), (.07, .34), (.1, .43), (.15, .34), (.2, .42), (.22, .32), (.29, .36), (.24, .25), (.19, .19)], .045, color='5a6069', bevel=.008, mat='metal'); m.pop()
@model
def boxstove(m):
    [m.rod((x, y, 0), (x * .84, y * .9, .2), .028, 'irondk', r2=.036, seg=8, mat='metal') for x in (-.27, .27) for y in (-.4, .4)]; m.box((.54, 1.0, .5), (0, 0, .44), '2b2e34', bevel=.03, mat='metal'); m.box((.62, 1.08, .045), (0, 0, .71), '3a3e45', bevel=.014, mat='metal'); m.box((.6, 1.05, .04), (0, 0, .19), '3a3e45', bevel=.012, mat='metal'); [m.cyl(.13, .13, .014, (0, y, .732), '1f2126', seg=20, mat='metal') for y in (.16, -.2)]; [ring(m, .13, .742, .006, 'iron', 20, (0, y)) if False else None for y in ()]
    firedoor(m, 0, -.512, .45, .36, .3); m.box((.5, .16, .03), (0, -.58, .2), 'irondk', bevel=.008, mat='metal')
    for s in SIDE: m.box((.012, .8, .36), (s * .272, 0, .45), '34383f', bevel=.004, mat='metal'); moose(m, s * .276, .42, .8, s); [m.box((.02, .82, .016), (s * .276, 0, z), 'gold', bevel=.003, mat='metal') for z in (.27, .635)]
    pipe(m, 0, .38, .73); return NG
@model
def cookstove(m):
    [m.rod((x, y, 0), (x * .94, y * .9, .16), .03, 'irondk', r2=.04, seg=8, mat='metal') for x in (-.62, .62) for y in (-.32, .32)]; m.box((1.36, .78, .7), (0, 0, .5), '2b2e34', bevel=.025, mat='metal'); m.box((1.46, .86, .05), (0, 0, .885), '41464e', bevel=.014, mat='metal'); m.box((1.42, .06, .28), (0, .4, 1.04), '34383f', bevel=.012, mat='metal'); m.box((1.46, .2, .035), (0, .34, 1.2), '41464e', bevel=.01, mat='metal')
    for x, y in ((-.44, -.1), (-.12, .1), (.1, -.14), (-.44, .16), (.42, .06)): m.cyl(.135, .135, .012, (x, y, .91), '1c1e22', seg=20, mat='metal'); m.cyl(.075, .075, .016, (x, y, .911), '30343a', seg=16, mat='metal')
    m.box((.62, .035, .42), (-.3, -.4, .5), '34383f', bevel=.014, mat='metal'); m.box((.5, .03, .3), (-.3, -.41, .5), '2b2e34', bevel=.01, mat='metal'); m.rod((-.52, -.45, .68), (-.08, -.45, .68), .012, 'gold', seg=8, mat='metal'); [m.rod((x, -.41, .68), (x, -.45, .68), .01, 'gold', seg=6, mat='metal') for x in (-.52, -.08)]; m.ico(.05, (-.3, -.425, .5), 'gold', (1, .25, 1), mat='metal'); [m.rod((-.3, -.43, .5), (-.3 + S(a) * .09, -.43, .5 + Co(a) * .09), .007, 'gold', seg=5) for a in [k * PI / 4 for k in range(8)]]
    firedoor(m, .4, -.4, .6, .34, .24); m.box((.34, .03, .14), (.4, -.4, .33), '34383f', bevel=.01, mat='metal'); m.ico(.02, (.4, -.425, .33), 'gold'); m.rod((-.72, -.49, .84), (.72, -.49, .84), .015, 'c07a48', seg=9, mat='metal'); [m.rod((x, -.42, .86), (x, -.49, .84), .012, 'c07a48', seg=6, mat='metal') for x in (-.7, 0, .7)]
    m.box((.2, .02, .26), (.16, -.5, .72), 'red', bevel=.006, mat='weave'); [m.box((.2, .022, .02), (.16, -.5, z), 'cream', bevel=.002, mat='weave') for z in (.64, .8)]; turned(m, [(.0, 1.22), (.07, 1.22), (.085, 1.27), (.075, 1.34), (.05, 1.36), (.04, 1.36)], 'c07a48', 16, (-.5, .32, 0)); pipe(m, .42, .3, 1.2, 2.5, .075); return NG
@model
def cornerhearth(m):
    w = 'e9e4d8'; m.box((1.24, 1.16, .34), (0, .0, .17), 'stone2', bevel=.03); m.box((1.3, 1.22, .07), (0, 0, .37), 'stonedk', bevel=.02); m.box((1.06, .16, .9), (0, .44, .85), w, bevel=.04, mat='plain'); m.box((.16, .9, .9), (.48, .06, .85), w, bevel=.04, mat='plain'); m.box((.9, .05, .7), (-.02, .345, .76), '3a302b', bevel=.01, mat='stone'); m.box((.05, .74, .7), (.385, .02, .76), '3a302b', bevel=.01, mat='stone'); m.cyl(.065, .075, .8, (-.46, -.4, .4), w, seg=12, mat='plain'); [m.cyl(.1, .1, .05, (-.46, -.4, z), 'stone3', seg=12) for z in (.4, 1.14)]
    L = [(-.57, .57, -.53, .53, 1.2), (-.54, .57, -.5, .53, 1.34), (-.4, .57, -.36, .53, 1.58), (-.2, .57, -.16, .53, 1.84), (-.02, .565, .02, .525, 2.1), (.03, .56, .06, .52, 2.52)]; V = [q for x0, x1, y0, y1, z in L for q in ((x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z))]; m.poly(V, [(4 * i + j, 4 * i + (j + 1) % 4, 4 * i + 4 + (j + 1) % 4, 4 * i + 4 + j) for i in range(5) for j in range(4)] + [(20, 21, 22, 23)], w, mat='plain'); m.box((.62, .56, .07), (.295, .29, 2.5), 'stone3', bevel=.02)
    m.box((1.24, 1.16, .05), (0, 0, 1.2), 'wooddark', bevel=.014); [m.log((-.28 + .07 * i, .12 - .05 * i, .45 + .05 * (i % 2)), (.26 - .05 * i, -.12 + .1 * i, .46 + .06 * (i % 2)), .05, 'bark' if i % 2 else 'wooddark', 8) for i in range(4)]; embers(m, .26, .42, 12, .8); [m.box((.1, .012, .1), (-.4 + .2 * i, -.565, .24), ('blue', 'red')[i % 2], (0, 45, 0), bevel=.004, mat='paint') for i in range(5)]; m.cyl(.06, .05, .12, (.44, -.44, 1.225), 'b06a48', seg=12, mat='stone'); return NG
@model
def bonfire(m):
    m.cyl(.95, .95, .05, (0, 0, .01), '1d1714', seg=20, mat='moss'); R = m.rng
    for j, (n, r, z, t, L) in enumerate(((9, .82, 0, .16, 2.1), (8, .62, .1, .12, 2.5), (6, .4, .2, .06, 2.75))):
        for i in range(n): a = (i + .4 * j) * 2 * PI / n; m.log((S(a) * r, Co(a) * r, z), (S(a) * t - .04 * Co(a), Co(a) * t + .04 * S(a), L), .075 - .008 * j, ('bark', 'wooddark', 'bark2', 'wood2')[(i + j) % 4], 8)
    [m.rod((S(a) * .75, Co(a) * .75, .05), (S(a + .9) * .2, Co(a + .9) * .2, 1.0 + .3 * R.random()), .018, 'bark2', seg=5) for a in [i * .42 for i in range(15)]]; embers(m, .6, .1, 22, 1.4)
    for i in range(16): a = i * 2 * PI / 16; m.ico(.12 + .02 * S(i * 7), (S(a) * 1.0, Co(a) * 1.0, .05), ST[i % 4], (1.15, .9, .8), (0, 0, -math.degrees(a)), jitter=.1)
    return NG
def dragon(m, k=1, c='6b4a30', c2=BRO):
    """a ship's dragon, looking toward -y"""
    p = [(0, .02, 0), (0, -.1, .1), (0, -.16, .24), (0, -.13, .38), (0, -.2, .48)]; [m.rod(a, b, .042 * k, c, r2=.04 * k, seg=9, mat='metal') for a, b in zip(p, p[1:])]; [m.ico(.042 * k, q, c, mat='metal') for q in p]; m.box((.075 * k, .16, .06), (0, -.27, .485), c, (12, 0, 0), taper=(.8, .8), bevel=.016, mat='metal'); m.box((.055 * k, .12, .022), (0, -.26, .435), c, (24, 0, 0), bevel=.008, mat='metal'); [m.ico(.014, (s * .036, -.225, .51), 'ffb648', glow=.9) for s in SIDE]; [m.rod((s * .025, -.18, .51), (s * .045, -.07, .6), .012, c2, r2=.003, seg=6, mat='metal') for s in SIDE]; [m.rod((0, -.12 - .02 * i, .16 + .09 * i), (0, -.06 - .02 * i, .2 + .09 * i), .012, c2, r2=.003, seg=5, mat='metal') for i in range(4)]; [m.rod((s * .02, -.34, .465), (s * .02, -.345, .43), .006, 'white', r2=.001, seg=4) for s in SIDE]
@model
def dragonfire(m):
    turned(m, [(.05, .7), (.2, .72), (.36, .82), (.42, .92), (.435, .96), (.395, .96), (.34, .86), (.05, .78)], BRO, 26); [m.cyl(.425, .425, .02, (0, 0, .9), 'd8b566', seg=26, mat='metal')]; studs(m, .425, .91, 16, 'irondk', .016)
    for a in (0, 120, 240): m.push((0, 0, 0), (0, 0, a + 60)); q = [(0, -.2, .74), (0, -.34, .5), (0, -.24, .26), (0, -.36, .03)]; [m.rod(b, c, .03, IRON, seg=8, mat='metal') for b, c in zip(q, q[1:])]; m.ico(.045, q[-1], IRON, (1, 1.4, .7), mat='metal'); m.ico(.036, q[1], BRO, mat='metal'); m.pop()
    for a in (90, -90): m.push((0, 0, .72), (0, 0, a)); m.push((0, -.3, 0)); dragon(m, 1.1, IRON); m.pop(); m.pop()
    embers(m, .3, .9, 16); [m.log((-.22 + .1 * i, -.1 + .08 * i, .94), (.2 - .05 * i, .06, .99), .04, 'wooddark', 7) for i in range(3)]; return NG
@model
def firebasket(m):
    m.rod((0, .36, -.3), (0, .36, 2.0), .055, 'wood2', seg=9); m.rod((0, .4, 1.92), (0, -.06, 1.95), .04, 'wood2', seg=8); m.rod((0, .36, 1.45), (0, .06, 1.93), .03, 'wood2', seg=7); [m.cyl(.062, .062, .02, (0, .36, z), 'rope', seg=9) for z in (1.88, 1.91, 1.4)]; [m.rod((0, 0, 1.94), (S(a) * .17, Co(a) * .17, 1.52), .008, 'iron', seg=5, mat='metal') for a in (0, 2.1, 4.2)]
    [ring(m, r, z, .012, 'irondk', 16) for r, z in ((.18, 1.52), (.165, 1.42), (.1, 1.3))]
    for i in range(10): a = i * 2 * PI / 10; q = [(S(a) * .1, Co(a) * .1, 1.3), (S(a) * .165, Co(a) * .165, 1.42), (S(a) * .18, Co(a) * .18, 1.54)]; [m.rod(b, c, .009, 'irondk', seg=5, mat='metal') for b, c in zip(q, q[1:])]
    embers(m, .1, 1.38, 9, .8); [m.log((-.1 + .06 * i, -.06, 1.42), (.08, .05 * i - .03, 1.47), .026, 'wooddark', 6) for i in range(3)]; return NG
# ---------------------------------------------------------------- saunas. The front looks toward -y
def heap(m, x, y, z, r, n, k=.1, hot=True): [m.ico(k + .02 * S(i * 5), (x + S(i * 2.4) * r * math.sqrt((i % 11) / 10), y + Co(i * 2.4) * r * math.sqrt((i % 11) / 10), z + k * 1.25 * (i // 11)), ST[(i * 3) % 4], (1.1, 1, .8), jitter=.08) for i in range(n)]
def ovn(m, x, y, w=.5, h=.52, pz=2.7, pipe_=True):
    m.box((w + .16, w + .16, .07), (x, y, .055), 'stone2', bevel=.02); m.box((w, w, h), (x, y, .09 + h / 2), '2b2e34', bevel=.03, mat='metal'); firedoor(m, x, y - w / 2 - .01, .09 + h * .48, w * .62, h * .5, .8, 4); [m.rod((x + a * w * .5, y + b * w * .5, .09 + h), (x + a * w * .5, y + b * w * .5, .09 + h + .22), .014, 'iron', seg=6, mat='metal') for a in SIDE for b in SIDE]
    for z in (.1, .21): q = [(-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1)]; [m.rod((x + a[0] * w * .5, y + a[1] * w * .5, .09 + h + z), (x + b[0] * w * .5, y + b[1] * w * .5, .09 + h + z), .011, 'iron', seg=6, mat='metal') for a, b in zip(q, q[1:])]
    heap(m, x, y, .09 + h + .06, w * .4, 22, w * .17); pipe_ and pipe(m, x, y + w * .3, .09 + h, pz, .055)
def bucket(m, x, y, z=.05, k=1): turned(m, [(.0, 0), (.1 * k, 0), (.125 * k, .2 * k), (.112 * k, .2 * k), (.09 * k, .03)], 'wood3', 16, (x, y, z), mat='wood'); [ring_at(m, x, y, z + h * k, r * k) for h, r in ((.05, .108), (.15, .121))]; m.cyl(.106 * k, .106 * k, .01, (x, y, z + .15 * k), '9cc4d8', seg=16, mat='plain'); p = [(x - .118 * k, y, z + .19 * k), (x - .08 * k, y, z + .31 * k), (x + .08 * k, y, z + .31 * k), (x + .118 * k, y, z + .19 * k)]; [m.rod(a, b, .008, 'iron', seg=5) for a, b in zip(p, p[1:])]
def ring_at(m, x, y, z, r, c='iron', t=.007): m.push((x, y, z)); ring(m, r, 0, t, c, 16); m.pop()
def slats(m, x0, x1, y0, y1, z, n, c='wood3', legs=True, along='x'):
    if along == 'x': [m.box((x1 - x0, (y1 - y0) / n * .86, .045), ((x0 + x1) / 2, y0 + (y1 - y0) * (i + .5) / n, z - .022), c, bevel=.01) for i in range(n)]
    else: [m.box(((x1 - x0) / n * .86, y1 - y0, .045), (x0 + (x1 - x0) * (i + .5) / n, (y0 + y1) / 2, z - .022), c, bevel=.01) for i in range(n)]
    if legs: [m.box((.06, .06, z - .08), (x, y, .05 + (z - .08) / 2), 'wood2', bevel=.01) for x in (x0 + .06, x1 - .06) for y in (y0 + .06, y1 - .06)]
def wall(m, a, b, rows, r, cols, z0=.12, ext=.12, along='x', at=0):
    for j in range(rows):
        z = z0 + r * 1.86 * j; c = cols[j % len(cols)]
        m.log(((a - ext, at, z) if along == 'x' else (at, a - ext, z)), ((b + ext, at, z) if along == 'x' else (at, b + ext, z)), r, c, 9)
def gable(m, w, y, z0, h, r, cols):
    n = int(h / (r * 1.86)); [m.log((-w * (1 - (j + .4) / n), y, z0 + r * 1.86 * j), (w * (1 - (j + .4) / n), y, z0 + r * 1.86 * j), r, cols[j % len(cols)], 9) for j in range(n)]
LOGS = ('wood2', 'wood3', 'wood2', 'wood'); DARK = ('4d3828', '58412f', '443123')
def hut(m, W, D, rows, r, logs, floor='wood3'):
    m.box((2 * W + .1, 2 * D + .1, .1), (0, 0, .02), 'stonedk', bevel=.02); [m.box((2 * W - .1, 2 * D / 9 * .93, .04), (0, -D + 2 * D * (i + .5) / 9, .075), floor, bevel=.008) for i in range(9)]; wall(m, -W, W, rows, r, logs, at=D - .02); [wall(m, -D, D, rows, r, logs, z0=.12 + r * .93, along='y', at=s * (W - .02)) for s in SIDE]
def whisk_on_wall(m, x, y, z): m.push((x, y, z), (180, 0, 0)); m.cyl(.018, .02, .16, (0, 0, -.1), 'birch', seg=8); [m.ico(.05, (S(i * 2.4) * .06 * (i / 9), 0, .1 + .03 * i), ('green', '6b8a45')[i % 2], (.8, .35, 1.1), jitter=.15) for i in range(9)]; m.pop(); m.ico(.012, (x, y, z + .1), 'iron')
def towels(m, x, y, z, c='red'): m.box((.3, .02, .5), (x, y, z), c, bevel=.006, mat='weave'); [m.box((.3, .024, .025), (x, y, z + d), 'cream', bevel=.003, mat='weave') for d in (-.18, -.13, .17)]
def lampglow(m, x, y, z): m.box((.12, .1, .16), (x, y, z), 'glow', bevel=.01, glow=.8); [m.box((.14, .12, .02), (x, y, z + s * .09), 'irondk', bevel=.004, mat='metal') for s in SIDE]
def slope(m, W, L, z0, zt, c, n=9, turf=False, y0=0):
    """two sides of a roof, the ridge along x"""
    a = math.atan2(zt - z0, W); l = math.hypot(W, zt - z0)
    for s in SIDE:
        m.push((0, y0 + s * W / 2, (z0 + zt) / 2), (-s * math.degrees(a), 0, 0)); [m.box((2 * L / n * .95, l + .06, .05), (-L + 2 * L * (i + .5) / n, 0, 0), c if i % 2 else 'wood2', bevel=.01) for i in range(n)]
        if turf: m.box((2 * L - .06, l, .14), (0, 0, .09), 'turf', bevel=.05); [m.ico(.09, (-L + .1 + R_(i) * (2 * L - .2), -l / 2 + R_(i + 50) * l, .16), ('turf', 'turf2', 'straw')[i % 3], (1.2, 1.1, .5), jitter=.2) for i in range(26)]; [m.box((2 * L, .07, .12), (0, -s * (l / 2) if False else (l / 2 if s > 0 else -l / 2), .08), 'wood2', bevel=.015)]
        m.pop()
    m.log((-L - .03, y0, zt + .05), (L + .03, y0, zt + .05), .06, 'wood2', 9)
def R_(i): x = S(i * 127.1 + 3.7) * 43758.5453; return x - math.floor(x)
@model
def saunahut(m):
    W, D = 1.25, 1.05; hut(m, W, D, 9, .105, LOGS); slats(m, -W + .1, W - .1, .4, D - .12, .62, 4); slats(m, -W + .1, -.62, -.5, .4, .62, 4, along='y'); slats(m, -.55, W - .1, .05, .38, .34, 3); [m.box((2 * W - .3, .03, .1), (0, D - .14, z), 'wood3', bevel=.01) for z in (.86, 1.02)]
    ovn(m, .82, -.5, .5, .5, 2.86); [m.box((.03, .5, .5), (W - .15, -.5, .5), 'stone3', bevel=.01)]; bucket(m, .3, -.62, .1); whisk_on_wall(m, -.4, D - .15, 1.5); whisk_on_wall(m, -.56, D - .15, 1.46); towels(m, .5, D - .15, 1.42); lampglow(m, -1.0, D - .2, 1.55); m.cyl(.09, .09, .025, (0, D - .13, 1.6), 'cream', (90, 0, 0), seg=16); m.rod((0, D - .165, 1.6), (.045, D - .165, 1.65), .006, 'red', seg=4); gable(m, D, 0, 0, .01, .1, LOGS) if False else None; return NG
@model
def saunahut_lid(m):
    W, D = 1.25, 1.05; r = .105
    for j in range(9):
        z = .12 + r * 1.86 * j; c = LOGS[j % 4]
        if j < 8: m.log((-W - .12, -D + .02, z), (-.36, -D + .02, z), r, c, 9); m.log((.36, -D + .02, z), (W + .12, -D + .02, z), r, c, 9) if not 3 <= j <= 5 else (m.log((.36, -D + .02, z), (.55, -D + .02, z), r, c, 9), m.log((1.02, -D + .02, z), (W + .12, -D + .02, z), r, c, 9))
        else: m.log((-W - .12, -D + .02, z), (W + .12, -D + .02, z), r, c, 9)
    [m.box((.14, .05, 1.56), (-.21 + .14 * i, -D, .87), ('wood', 'wood3')[i % 2], bevel=.01) for i in range(4)]; [m.box((.56, .06, .07), (0, -D - .03, z), 'wood2', bevel=.01) for z in (.42, 1.3)]; m.rod((.2, -D - .04, .82), (.2, -D - .1, .82), .012, 'iron', seg=6); m.rod((.2, -D - .1, .74), (.2, -D - .1, .9), .014, 'wood', seg=7); [m.box((.07, .16, 1.62), (s * .33, -D, .88), 'red', bevel=.012, mat='paint') for s in SIDE]; m.box((.74, .17, .08), (0, -D, 1.72), 'red', bevel=.012, mat='paint')
    m.box((.42, .04, .46), (.785, -D, .87), 'glow', glow=.72, bevel=.004); [m.box((.03, .08, .5), (.785 + x, -D - .02, .87), 'white', bevel=.006, mat='paint') for x in (-.23, 0, .23)]; [m.box((.5, .08, .035), (.785, -D - .02, .87 + z), 'white', bevel=.006, mat='paint') for z in (-.24, 0, .24)]
    for s in SIDE:
        for j in range(4): k = 1 - (j + .5) / 4.6; m.log((s * (W - .02), -D * k, 1.95 + r * 1.86 * j), (s * (W - .02), D * k, 1.95 + r * 1.86 * j), r, LOGS[j % 4], 9)
    slope(m, D + .3, W + .28, 1.86, 2.78, 'wood3', 11, True); [m.box((.05, .1, 1.6), (s * (W + .3), t * .62, 2.36), 'red', (t * -34.5 + (0), 0, 0), bevel=.01, mat='paint') for s in SIDE for t in ()]; return NG
@model
def smokesauna(m):
    W, D = 1.35, 1.15; hut(m, W, D, 9, .108, DARK, '5a4534'); slats(m, -W + .1, W - .1, .45, D - .12, .62, 4, '6b5340'); slats(m, -W + .1, -.7, -.5, .45, .62, 4, '6b5340', along='y'); slats(m, -.6, W - .1, .08, .42, .34, 3, '6b5340')
    for j in range(4):
        for i in range(10): a = i * 2 * PI / 10 + j * .3; k = .46 - .06 * j; m.ico(.15, (.84 + S(a) * k, -.52 + Co(a) * k * .95, .12 + .17 * j), ('stonedk', '3c4147', 'stone2')[(i + j) % 3], (1.1, 1, .85), jitter=.12)
    heap(m, .84, -.52, .72, .34, 30, .11); m.box((.3, .06, .3), (.84, -1.0, .27), 'ember', glow=.75); m.ico(.16, (.84, -1.02, .46), 'stonedk', (1.5, .8, .6), jitter=.1); m.cyl(.22, .22, .02, (.84, -.52, .7), 'ember', seg=16, glow=.55)
    bucket(m, .2, -.6, .1, 1.15); whisk_on_wall(m, -.2, D - .16, 1.5); whisk_on_wall(m, -.4, D - .16, 1.52); towels(m, .7, D - .16, 1.42, 'cream'); lampglow(m, -1.08, D - .22, 1.5); return NG
@model
def smokesauna_lid(m):
    W, D = 1.35, 1.15; r = .108
    for j in range(9):
        z = .12 + r * 1.86 * j; c = DARK[j % 3]
        if j < 7: m.log((-W - .12, -D + .02, z), (-.34, -D + .02, z), r, c, 9); m.log((.34, -D + .02, z), (W + .12, -D + .02, z), r, c, 9)
        else: m.log((-W - .12, -D + .02, z), (W + .12, -D + .02, z), r, c, 9)
    [m.box((.155, .05, 1.36), (-.232 + .155 * i, -D, .77), ('4a3728', '574232')[i % 2], bevel=.01) for i in range(4)]; [m.box((.6, .06, .07), (0, -D - .03, z), '3a2a1e', bevel=.01) for z in (.4, 1.16)]; m.rod((.2, -D - .09, .68), (.2, -D - .09, .84), .015, 'wood', seg=7); m.box((.26, .05, .13), (-.8, -D - .09, 1.5), '15110f', bevel=.01, mat='moss'); m.ico(.12, (-.8, -D - .1, 1.66), '1d1815', (1.6, .3, .9), jitter=.2)
    for s in SIDE:
        for j in range(4): k = 1 - (j + .5) / 4.6; m.log((s * (W - .02), -D * k, 1.98 + r * 1.86 * j), (s * (W - .02), D * k, 1.98 + r * 1.86 * j), r, DARK[j % 3], 9)
    slope(m, D + .34, W + .3, 1.88, 2.86, '4d3828', 11, True); return NG
def staves(m, R, L, a0, a1, n, y0=None, cols=('wood3', 'wood', 'wood2')):
    y0 = -L if y0 is None else y0
    for i in range(n):
        a = a0 + (a1 - a0) * (i + .5) / n; w = R * abs(a1 - a0) / n * 1.05; m.box((w, L - y0, .055), (S(a) * R, (L + y0) / 2, R + .16 - Co(a) * R), cols[i % 3], (0, -math.degrees(a) if False else math.degrees(-a), 0), bevel=.01)
def hoop(m, R, y, a0, a1, n=20): p = [(S(a0 + (a1 - a0) * i / n) * R, y, 1.16 - Co(a0 + (a1 - a0) * i / n) * R) for i in range(n + 1)]; [m.rod(a, b, .02, 'irondk', seg=6, mat='metal') for a, b in zip(p, p[1:])]
@model
def barrelsauna(m):
    R, L = 1.0, 1.25; H = 1.95; staves(m, R, L, -H, H, 27); [hoop(m, R + .04, y, -H, H) for y in (-.95, 0, .95)]
    [m.box((2.1, .22, .16), (0, y, .07), 'wood2', bevel=.03) for y in (-.8, .8)]; [m.box((.17, .05, 2 * math.sqrt(max(.01, .95 - ((i - 5.5) * .17) ** 2))), ((i - 5.5) * .17, L - .05, 1.16), ('wood3', 'wood')[i % 2], bevel=.01) for i in range(12)]; m.box((1.0, 2 * L - .1, .05), (0, 0, .3), 'wood3', bevel=.01)
    for s in SIDE: slats(m, s * .62 - .22, s * .62 + .22, -L + .15, L - .35, .54, 3, legs=False, along='y')
    ovn(m, 0, .78, .42, .42, 2.5); m.push((0, 0, .2)); m.pop(); bucket(m, 0, -.2, .33, .9); whisk_on_wall(m, .5, L - .1, 1.5); lampglow(m, -.55, L - .14, 1.5); return NG
@model
def barrelsauna_lid(m):
    R, L = 1.0, 1.25; H = 1.95; staves(m, R, L, H, 2 * PI - H, 17); [hoop(m, R + .04, y, H, 2 * PI - H) for y in (-.95, 0, .95)]
    for i in range(12):
        x = (i - 5.5) * .17; h = math.sqrt(max(.01, .95 - x * x))
        if abs(x) > .34: m.box((.17, .05, 2 * h), (x, -L + .06, 1.16), ('wood3', 'wood')[i % 2], bevel=.01)
        else: m.box((.17, .05, h - .78), (x, -L + .06, 1.16 + .78 + (h - .78) / 2), 'wood3', bevel=.01); m.box((.17, .04, 1.5), (x, -L + .02, 1.12), ('wood', 'wood2')[i % 2], bevel=.01)
    m.box((.4, .05, .42), (0, -L - .01, 1.45), 'glow', glow=.72, bevel=.01); [m.box(q, (x, -L - .03, z), 'wood2', bevel=.008) for q, x, z in (((.48, .05, .05), 0, 1.23), ((.48, .05, .05), 0, 1.67), ((.05, .05, .48), -.22, 1.45), ((.05, .05, .48), .22, 1.45), ((.03, .05, .42), 0, 1.45))]; m.rod((.27, -L - .06, 1.0), (.27, -L - .06, 1.2), .014, 'wood3', seg=7); [m.box((2.0 - .14 * i, .3, .06), (0, -L - .16 - .0 * i, .26 - .1 * i), 'wood2', bevel=.012) for i in range(1)]; return NG
def cloth(m, a, b, top, k=.92, c='cream', n=4):
    """a sheet between two poles that lean together at the top"""
    for i in range(n):
        u, v = i / n, (i + 1) / n; q = lambda s, t: tuple((a[j] + (b[j] - a[j]) * s) * (1 - t * k) + top[j] * t * k for j in range(3)); m.poly([q(u, 0), q(v, 0), q(v, 1), q(u, 1)], [(0, 1, 2, 3)], (c, 'e4d6ba')[i % 2], two=True, mat='weave')
TP = [(-.92, .92, 0), (.92, .92, 0), (.92, -.92, 0), (-.92, -.92, 0)]; TOPP = (0, 0, 2.5)
@model
def tentsauna(m):
    [m.rod(p, (p[0] * -.08, p[1] * -.08, 2.68), .032, 'wood2', seg=8) for p in TP]; [cloth(m, a, b, TOPP) for a, b in ((TP[0], TP[1]), (TP[1], TP[2]), (TP[3], TP[0]))]; m.box((1.7, 1.7, .04), (0, 0, .03), 'straw', bevel=.01); m.box((1.5, 1.2, .03), (0, .12, .055), 'furdk', bevel=.02, mat='fur')
    for x in (-.42, .42): m.log((x - .26, .42, .24), (x + .26, .42, .24), .15, 'wood2', 10); m.box((.46, .3, .04), (x, .42, .4), 'fur', bevel=.015, mat='fur')
    ovn(m, .44, -.36, .34, .34, 2.3); bucket(m, -.05, -.45, .06, .85); [m.rod((S(a) * .1, Co(a) * .1, 2.36), (S(a + 1) * .1, Co(a + 1) * .1, 2.4), .012, 'rope', seg=5) for a in [i * .7 for i in range(9)]]; lampglow(m, -.6, .5, .5); return NG
@model
def tentsauna_lid(m):
    a, b = TP[2], TP[3]; q = lambda s, t: tuple((a[j] + (b[j] - a[j]) * s) * (1 - t * .92) + TOPP[j] * t * .92 for j in range(3))
    for s0, s1 in ((0, .3), (.7, 1)): m.poly([q(s0, 0), q(s1, 0), q(s1, 1), q(s0, 1)], [(0, 1, 2, 3)], 'cream', two=True, mat='weave')
    m.poly([q(.3, .62), q(.7, .62), q(.7, 1), q(.3, 1)], [(0, 1, 2, 3)], 'e4d6ba', two=True, mat='weave'); r = lambda s, t: tuple(np * (1.012 if j < 2 else 1) for j, np in enumerate(q(s, t))); m.poly([r(.27, 0), r(.73, 0), r(.73, .66), r(.27, .66)], [(0, 1, 2, 3)], 'd9c79f', two=True, mat='weave'); [m.rod(r(s, 0), r(s, .66), .012, 'rope', seg=5) for s in (.27, .73)]; return NG
@model
def sa_ladle(m): m.rod((0, 0, 0), (0, 0, .5), .011, 'wood3', seg=7); turned(m, [(.0, -.05), (.05, -.045), (.062, .0), (.052, .0), (.04, -.03)], 'c07a48', 14, (0, 0, -.02)); return NG
