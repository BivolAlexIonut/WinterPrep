"""What grows, lies and floats in the richer valley, the things made of it, and the beasts built of pieces: crab, weaver, mountain."""
import math
from lib import *
from items import _haft, _bind
from stuff import blade, grip, _coat
from homes import ring, _plaque
from saga import rune, _curl, _stone, _trophy, _hang, NG
S, Co, PI = math.sin, math.cos, math.pi
# ---------------------------------------------------------------- plants and ground
@model
def peat(m):
    for i, (x, y, z, a) in enumerate([(0, 0, .09, 8), (.3, .1, .08, -12), (-.28, .06, .08, 20), (.02, .28, .08, 4), (.1, .02, .25, 30), (-.14, .14, .24, -8)]): m.box((.34, .2, .16), (x, y, z), '2e2117' if i % 2 else '3a2a1c', (3 * S(i), 4 * Co(i), a), bevel=.03, mat='weave')
    m.ico(.62, (0, .1, -.12), '33251a', (1.2, 1, .28), jitter=.12); [m.card(6, (S(i * 1.9) * .55, Co(i * 1.9) * .45, -.02), (S(i) * .2, Co(i) * .2, 1), .34, W=.8, droop=.05, fold=.05, shade=(.5, .9), rows=2, crop=.08) for i in range(6)]
@model
def cottongrass(m):
    R = m.rng
    for i in range(6): a = i * 1.05; m.card(6, (Co(a) * .07, S(a) * .07, -.02), (Co(a) * .24, S(a) * .24, 1), R.uniform(.4, .55), W=.6, droop=.08, fold=.05, shade=(.6, 1), rows=2, crop=.08)
    for i in range(9): a = i * 2.4; r = .06 + .16 * math.sqrt(i / 9); h = .42 + .16 * S(i * 1.7); m.rod((Co(a) * r * .4, S(a) * r * .4, 0), (Co(a) * r, S(a) * r, h), .006, 'straw', seg=4); m.ico(.042, (Co(a) * r * 1.03, S(a) * r * 1.03, h + .02), 'white', (1, 1, 1.25), jitter=.14, mat='fur')
@model
def i_shovel(m): m.rod((0, 0, -.42), (0, 0, .56), .019, 'wood2', seg=8); m.rod((-.075, 0, -.42), (.075, 0, -.42), .017, 'wood', seg=7); m.extrude([(-.13, .52), (.13, .52), (.15, .60), (.145, .92), (.11, .97), (-.11, .97), (-.145, .92), (-.15, .60)], .018, (0, .02, 0), 'wood3', bevel=.006, mat='wood'); [m.rod((s * .14, 0, .56), (s * .145, -.02, .93), .014, 'wood', seg=5) for s in (-1, 1)]; [_bind(m, z, 'leather') for z in (.50, .57)]; m.box((.27, .03, .035), (0, .012, .955), 'bone', bevel=.006)
@model
def i_ironshovel(m): m.rod((0, 0, -.42), (0, 0, .60), .019, 'wooddark', seg=8); m.rod((-.075, 0, -.42), (.075, 0, -.42), .017, 'wood2', seg=7); m.extrude([(-.14, .56), (.14, .56), (.155, .64), (.145, .90), (.07, 1.0), (-.07, 1.0), (-.145, .90), (-.155, .64)], .012, (0, .02, 0), 'steel', bevel=.004, mat='metal'); m.rod((0, 0, .5), (0, .01, .74), .03, 'iron', r2=.012, seg=8, mat='metal'); [m.ico(.012, (x, 0, .6), 'gold') for x in (-.05, .05)]; _bind(m, .46, 'leather')
@model
def snowfence(m):
    for x in (-.95, 0, .95): m.rod((x, 0, -.35), (x * 1.01, .06 * S(x * 3), 1.28), .042, 'wood2', r2=.034, seg=7, rough=.08, mat='bark')
    for i in range(6): z = .22 + .19 * i; m.box((2.06, .028, .105), (.02 * S(i * 3), -.05 if i % 2 else .05, z), ['wood', 'wood3', 'wood2'][i % 3], (0, 1.2 * S(i * 2.3), .6 * S(i)), bevel=.008, mat='wood')
    for x in (-.95, .95): m.rod((x, .02, .9), (x, .62, -.05), .03, 'wood2', seg=6, mat='bark')
@model
def snowcave(m):
    m.caps = False; m.ico(1.75, (0, .36, -.05), 'white', (1, 1.08, .86), sub=3, jitter=.05, mat='snow')
    a = [(S(t) * .62, Co(t) * .62) for t in [(-1.45 + 2.9 * i / 10) for i in range(11)]]; [m.box((.24, .5, .22), (x, -1.62, .22 + max(0, z)), 'eef4fb', (0, math.degrees(math.atan2(x, max(.01, z))), 0), bevel=.05, mat='snow') for x, z in a]; m.extrude([(-.5, -.1), (-.5, .3), (-.36, .58), (0, .72), (.36, .58), (.5, .3), (.5, -.1)], .1, (0, -1.68, .02), '0e1626', bevel=.01)
    for i, (x, y) in enumerate([(-1.1, -1.7), (1.15, -1.6), (.95, -2.0), (-1.3, -1.35)]): m.ico(.3 + .06 * S(i * 3), (x, y, .02), 'f2f6fb', (1.2, 1, .6), jitter=.08, mat='snow')
    m.rod((1.2, -1.25, 0), (1.05, -1.1, 1.5), .02, 'wood2', seg=6); m.box((.26, .02, .34), (1.03, -1.09, 1.66), 'wood3', (6, 0, 0), bevel=.01, mat='wood')
def i_snowcave_(m): REG['snowcave'](m.push((0, 0, 0), (0, 0, 24), .2)); m.pop()
@model
def i_snowcave(m): i_snowcave_(m)
@model
def icebreak(m):
    m.caps = False; R = m.rng; n = 13; rim = [(1.02 + .17 * S(i * 2.7) + .1 * S(i * 5.1)) for i in range(n)]; p = [(S(i / n * 2 * PI) * r, Co(i / n * 2 * PI) * r) for i, r in enumerate(rim)]
    m.extrude(p[::-1], .02, (0, 0, .035), '0a2030', (-90, 0, 0), bevel=0, mat='plain')
    for i in range(n): # the broken edge stands up a little, blue in the cut
        (x0, y0), (x1, y1) = p[i], p[(i + 1) % n]; cx, cy = (x0 + x1) / 2, (y0 + y1) / 2; l = math.hypot(x1 - x0, y1 - y0); q = 1.13; m.box((l * 1.05, .2, .09), (cx * q, cy * q, .03 + .02 * S(i * 3)), 'a8d4ea' if i % 3 else 'd6ecf6', (6 * S(i * 1.7), 5 * S(i * 2.3), math.degrees(math.atan2(y1 - y0, x1 - x0))), bevel=.02, mat='plain')
    for i, (x, y, s, a) in enumerate([(.55, .35, .30, 20), (-.5, .5, .26, 70), (-.35, -.62, .28, 130), (.62, -.45, .2, 10)]): m.extrude([(-s, -s * .5), (s * .2, -s * .8), (s, 0), (s * .3, s * .7), (-s * .7, s * .55)], .06, (x, y, .065), 'c4e2f0', (-90 + 5 * S(i * 2), 6 * Co(i * 3), a), bevel=.012, mat='plain')
@model
def cattail(m):
    R = m.rng
    for i in range(12): a = i * 2.4; r = .3 * math.sqrt(i / 12); m.card(6, (Co(a) * r, S(a) * r, -.6), (Co(a) * .16, S(a) * .16, 1), R.uniform(1.5, 2.0), up=(Co(a), S(a), 0), W=.55, droop=.06, fold=.05, shade=(.5, 1), rows=3, crop=.05)
    for i in range(6): a = i * 1.1 + .4; q = (Co(a) * .24, S(a) * .24); h = 1.0 + .2 * S(i * 2); m.rod((q[0] * .5, q[1] * .5, -.6), (q[0], q[1], h), .011, 'straw', seg=4); m.rod((q[0], q[1], h), (q[0] * 1.02, q[1] * 1.02, h + .24), .035, '5a3820', seg=8, mat='fur'); m.rod((q[0] * 1.02, q[1] * 1.02, h + .24), (q[0] * 1.03, q[1] * 1.03, h + .36), .006, 'straw', seg=4)
@model
def willow(m):
    m.caps = False; R = m.rng
    for i in range(11): a = i * 2.4; q = .3 + .5 * math.sqrt(i / 11); p0 = Vector((Co(a) * .08, S(a) * .08, -.03)); p1 = Vector((Co(a) * q * .5, S(a) * q * .5, .6)); p2 = Vector((Co(a) * q, S(a) * q, 1.15 + .25 * S(i))); m.rod(p0, p1, .022, '8a6a3c', r2=.015, seg=5); m.rod(p1, p2, .015, 'a8763c', r2=.005, seg=4)
    for i in range(16): a = i * 2.4 + .3; q = math.sqrt(i / 16); m.card(7, (Co(a) * .1 * q, S(a) * .1 * q, .1), (Co(a) * (.2 + .8 * q), S(a) * (.2 + .8 * q), 1.1), R.uniform(1.0, 1.4), W=.75, droop=.05, fold=.05, shade=(.75, 1.05), rows=2, crop=.1)
@model
def hay(m):
    R = m.rng
    for i in range(20): a = i * 2.4; r = .42 * math.sqrt(i / 20); m.card(6, (Co(a) * r, S(a) * r, -.03), (Co(a) * .3 + .12, S(a) * .3, 1), R.uniform(.55, .85), up=(Co(a), S(a), 0), W=1.0, droop=.14, fold=.06, shade=(.75, 1.25), rows=2, nrm=Vector((0, 0, -1)), crop=.05)
@model
def mussels(m):
    for i in range(9): a = i * 2.4; r = .3 * math.sqrt(i / 9); m.ico(.1, (Co(a) * r, S(a) * r, .05), '2c2a3c' if i % 3 else '4a4660', (1.0, .5, .62), (20 * S(i), 30, i * 50), mat='metal')
    [m.ico(.12, (S(i * 2) * .3, Co(i * 2) * .3, -.02), 'stone2', (1.2, 1, .5), jitter=.06) for i in range(4)]
def _mossy(m, r, c, sc): m.hard = 34; m.ico(r, (0, 0, r * .25), c, sc, sub=2, jitter=.16, flat=-r * .3, vary=.07); [m.ico(r * q, (S(a) * r * .34, Co(a) * r * .3, r * (.25 + sc[2] * .62)), ['4f6a2c', '5d7a32', '46602a'][i % 3], (1.25, 1.1, .42), (0, 0, i * 50), jitter=.1, mat='moss') for i, (a, q) in enumerate([(0, .5), (2.1, .46), (4.2, .44), (5.3, .36), (1.1, .36)])]
@model
def mossrock1(m): _mossy(m, .68, 'stone2', (1.05, .85, .75)); m.ico(.28, (.62, .22, .08), 'stone', (1, 1, .7), jitter=.1)
@model
def mossrock2(m): _mossy(m, .78, 'stonedk', (.9, 1.05, .85)); m.ico(.34, (-.55, -.35, .1), '4f6a2c', (1, 1, .6), jitter=.12, mat='moss'); m.ico(.2, (.6, -.4, .06), 'stone3', jitter=.08)
def _burnt(m, h, n, lean):
    m.caps = False; R = m.rng; c = '17130f'; pts = [Vector((lean * (i / 4) ** 1.6, .04 * S(i * 2), h * i / 4)) for i in range(5)]
    for i in range(4): m.rod(pts[i], pts[i + 1], .21 - .04 * i, c, r2=.21 - .04 * (i + 1), seg=7, rough=.2)
    for i in range(5): a = i * 1.26; m.rod((0, 0, .1), (Co(a) * .36, S(a) * .36, -.06), .08, c, r2=.03, seg=5)
    for i in range(n): a = i * 2.4; z = h * (.35 + .6 * i / n); k = min(3, int(z / h * 4)); b = pts[k].lerp(pts[k + 1], z / h * 4 - k); L = R.uniform(.35, .9) * (1.4 - z / h); m.rod(b, b + Vector((Co(a) * L, S(a) * L, R.uniform(-.1, .3))), .035, c, r2=.008, seg=4)
    [m.ico(.03, (Co(i * 2.1) * .19, S(i * 2.1) * .19, .25 + .22 * i), 'ff6a20', glow=.7) for i in range(3)] if lean > .3 else None
@model
def burnt1(m): _burnt(m, 4.6, 9, .25)
@model
def burnt2(m): _burnt(m, 2.9, 5, .55); m.rod((.5, .1, .1), (1.9, .7, .12), .13, '17130f', r2=.07, seg=6)
@model
def lit_char(m): [m.rod((S(i * 2) * .1, Co(i * 2) * .1, .03), (S(i * 2) * .1 + .26 * Co(i), Co(i * 2) * .1 + .26 * S(i), .04), .025, '15110e', r2=.01, seg=5) for i in range(3)]; m.ico(.09, (.12, -.1, .02), '2a2624', (1.3, 1, .4), jitter=.08)
@model
def lit_moss(m): [m.ico(.13 - .02 * i, (S(i * 2.2) * .14, Co(i * 2.2) * .14, .0), '5a7430' if i % 2 else '49602a', (1.3, 1.1, .42), jitter=.12, mat='moss') for i in range(4)]
@model
def lit_fern(m): [m.card(5, (0, 0, 0), (Co(i * .9), S(i * .9), .7), .42, W=.34, droop=.28, fold=.1, shade=(.55, .95), rows=3, crop=.1) for i in range(7)]
@model
def lit_sedge(m): [m.card(6, (Co(i * 1.05) * .05, S(i * 1.05) * .05, -.02), (Co(i * 1.05) * .35, S(i * 1.05) * .35, 1), .3 + .08 * S(i * 2), W=.62, droop=.16, fold=.05, shade=(.55, .95), rows=2, crop=.1) for i in range(6)]
@model
def lit_straw(m): [m.card(6, (Co(i * 1.05) * .06, S(i * 1.05) * .06, -.02), (Co(i * 1.05) * .25 + .1, S(i * 1.05) * .25, 1), .42 + .1 * S(i * 2), W=.8, droop=.14, fold=.05, shade=(.85, 1.3), rows=2, crop=.08) for i in range(6)]
@model
def lit_stones(m): [m.ico(r, (x, y, r * .25), c, (1.25, 1, .6), (0, 0, i * 40), jitter=.03, mat='stone') for i, (x, y, r, c) in enumerate([(0, 0, .15, 'stone3'), (.22, .1, .1, '8a7468'), (-.17, .14, .09, 'stone'), (.06, -.2, .11, 'stone2'), (-.22, -.1, .07, 'stone3'), (.28, -.14, .06, 'white')])]
@model
def lit_leaves(m):
    for i in range(9): a = i * 2.4; r = .32 * math.sqrt(i / 9); m.push((Co(a) * r, S(a) * r, .012 + .004 * i), (14 * S(i * 3), 12 * Co(i * 2), i * 70)); m.extrude([(0, -.05), (.035, -.01), (.028, .03), (0, .06), (-.028, .03), (-.035, -.01)], .004, color=['b86a1c', '8e3f16', 'd29a34'][i % 3], rot=(90, 0, 0), mat='weave'); m.pop()
# ---------------------------------------------------------------- things
@model
def i_peat(m): [m.box((.3, .16, .12), (.02 * i, .03 * S(i), .07 + .13 * i), '3a2a1c', (0, 0, 12 * i - 10), bevel=.025, mat='weave') for i in range(3)]
@model
def i_mussel(m): [m.ico(.12, (x, y, .08), '2c2a3c', (1.1, .5, .66), (20, 20, a), mat='metal') for x, y, a in ((0, 0, 20), (.16, .08, 80), (-.12, .12, -30))]
@model
def i_cmussel(m): m.cyl(.2, .24, .07, (0, 0, .03), 'wood3', seg=14); [(m.ico(.09, (S(a) * .1, Co(a) * .1, .12), '2c2a3c', (1.1, .5, .5), (40, 0, i * 70), mat='metal'), m.ico(.045, (S(a) * .1, Co(a) * .1, .16), 'e09a4a', (1.2, .8, .7))) for i, a in enumerate((0, 1.6, 3.2, 4.8))]
@model
def i_pearl(m): m.ico(.17, (0, .02, .06), '4a4660', (1.2, 1, .4), mat='metal'); m.ico(.14, (0, .02, .1), 'e6dcec', (1.15, .95, .25), mat='metal'); m.ico(.085, (0, 0, .17), 'fff6f0', sub=2, glow=.35, mat='metal')
@model
def i_sealgrease(m): m.cyl(.15, .17, .2, (0, 0, 0), 'wood2', seg=14); [ring(m, .17, z, .012, 'iron', 14) for z in (.04, .15)]; m.ico(.145, (0, 0, .2), 'f0e2b8', (1, 1, .35), jitter=.02, mat='skin'); m.rod((.05, 0, .2), (.16, .05, .36), .015, 'wood')
@model
def i_pearlcharm(m): [m.rod((S(a) * .15, 0, .28 + Co(a) * .16), (S(a + .3) * .15, 0, .28 + Co(a + .3) * .16), .009, 'leather', seg=5) for a in [i * .3 for i in range(21)]]; m.ico(.06, (0, -.01, .08), 'fff6f0', sub=2, glow=.35, mat='metal'); [m.ico(.032, (s * .08, -.01, .13), 'e6dcec', glow=.2, mat='metal') for s in (-1, 1)]
@model
def i_silk(m): m.rod((-.16, 0, .14), (.16, 0, .14), .035, 'wood3', seg=8); m.rod((-.12, 0, .14), (.12, 0, .14), .1, 'e6f2fa', seg=14, mat='weave'); [m.rod((.1 - .04 * i, -.08, .1), (.14 - .03 * i, -.2 - .03 * i, .01), .006, 'e6f2fa', seg=4) for i in range(4)]
@model
def i_kingshell(m): m.ico(.24, (0, 0, .1), 'b0482c', (1.2, 1, .45), jitter=.03, mat='leather'); [m.rod((S(a) * .2, Co(a) * .16, .16), (S(a) * .34, Co(a) * .27, .28), .032, 'd8794a', r2=.004, seg=6) for a in [i * .9 for i in range(7)]]
@model
def i_stormfeather(m): m.rod((-.24, 0, .06), (.3, 0, .34), .012, 'white', r2=.004, seg=5); m.extrude([(-.2, .0), (-.05, .16), (.2, .3), (.36, .36), (.26, .16), (.05, 0), (-.12, -.06)], .012, (0, .0, .06), 'c8dcec', bevel=.004, mat='fur'); m.extrude([(.16, .2), (.2, .3), (.36, .36), (.26, .16)], .016, (0, 0, .06), '4a5a70', bevel=.004, mat='fur')
@model
def i_mountainheart(m): m.ico(.22, (0, 0, .2), 'stonedk', jitter=.14, mat='cliff'); [m.rod((S(a) * .2, Co(a) * .2, .2 + .1 * S(i * 2)), (S(a + .7) * .21, Co(a + .7) * .21, .22 + .12 * S(i * 2 + 1.5)), .022, 'ffb060', seg=5, glow=.95) for i, a in enumerate([k * .8 for k in range(8)])]
@model
def i_crabshield(m): m.ico(.42, (0, 0, .42), 'b0482c', (1, .24, 1), sub=2, jitter=.02, mat='leather'); [m.rod((S(a) * .34, -.05, .42 + Co(a) * .34), (S(a) * .5, -.1, .42 + Co(a) * .5), .04, 'd8794a', r2=.005, seg=6) for a in [i * PI / 6 for i in range(12)]]; m.ico(.09, (0, -.12, .42), 'steel', (1, .6, 1), mat='metal'); ring_ = [m.rod((S(a) * .24, -.105, .42 + Co(a) * .24), (S(a + .53) * .24, -.105, .42 + Co(a + .53) * .24), .014, 'steel', seg=5, mat='metal') for a in [i * .5236 for i in range(12)]]
@model
def i_divesuit(m): _coat(m, '4a5058', 'stonedk', 'leather'); [m.ico(.09, (x, -.12, z), 'b0482c', (1.3, .4, .8), jitter=.01, mat='leather') for x in (-.11, .11) for z in (.28, .42, .56)]
@model
def i_stormcloak(m): _coat(m, 'c8dcec', 'white', 'navy'); [m.extrude([(0, 0), (.05, -.05), (.04, -.2), (0, -.28), (-.04, -.2), (-.05, -.05)], .012, (x, -.13 - .01 * i, .66 - .12 * i), 'c8dcec' if i % 2 else '5a6c84', bevel=.003, mat='fur') for i in range(4) for x in (-.16, -.06, .05, .15)]
@model
def i_stormspear(m): m.rod((0, 0, -.8), (0, 0, .82), .02, 'e6eef4', seg=8, mat='plain'); m.extrude([(-.02, .78), (-.09, .92), (0, 1.3), (.09, .92), (.02, .78)], .03, color='d8f0ff', bevel=.008, glow=.35); [m.extrude([(0, 0), (s * .1, -.1), (s * .09, -.32), (s * .02, -.2)][::s], .01, (s * .015, 0, .8), 'c8dcec', bevel=.002, mat='fur') for s in (1, -1)]; [_bind(m, z, 'navy') for z in (-.1, .05, .74)]
@model
def i_jutulmaul(m): _haft(m, .86, 'wooddark', .04); m.ico(.3, (0, 0, .96), 'stone2', (1.25, .8, .85), jitter=.09, mat='cliff'); [m.rod((S(a) * .3, -.2 * abs(Co(a)) - .04, .96 + .14 * Co(a * 2)), (S(a + .6) * .3, -.2 * abs(Co(a + .6)) - .04, .96 + .14 * Co(a * 2 + 1)), .018, 'ffb060', seg=5, glow=.95) for a in (-1.2, -.6, 0, .6)]; [ring(m, .05, z, .014, 'iron', 9) for z in (.62, .7)]; m.ico(.14, (.05, .1, 1.16), '4f6a2c', (1.3, 1, .5), jitter=.1, mat='fur')
@model
def i_stoneplate(m): _coat(m, 'stonedk', 'iron', 'leather2'); [m.box((.15, .07, .12), (x, -.13, z), 'stone2', (0, 4 * S(x * 40 + z * 20), 0), bevel=.03, mat='cliff') for x in (-.13, .03, .17) for z in (.24, .39, .54)]; m.ico(.045, (.02, -.18, .47), 'ffb060', glow=.95)
# ---------------------------------------------------------------- the king crab: body at the origin, legs of pieces one metre long up +Z
RED, RED2, BEL = 'a8402a', '7c2c20', 'd9a77c'
@model
def crab_body(m):
    m.ico(1.5, (0, .15, .1), RED, (1.12, .98, .5), sub=2, jitter=.05, mat='leather'); m.ico(1.38, (0, .1, -.12), BEL, (1.06, .95, .36), sub=2, jitter=.03, mat='leather'); m.ico(.7, (0, -1.05, .12), RED2, (1.1, .7, .55), jitter=.04, mat='leather')
    for i in range(26): a = i * 2.4; r = 1.25 * math.sqrt(i / 26); z = .72 * math.sqrt(max(0, 1 - (r / 1.55) ** 2)) + .08; p = Vector((S(a) * r * 1.1, .15 + Co(a) * r * .95, z)); n = Vector((S(a) * r * .5, Co(a) * r * .5, 1)).normalized(); m.rod(p, p + n * (.28 + .1 * S(i)), .085, 'd8794a', r2=.008, seg=6)
    for i in range(12): a = i * PI / 6 + .26; m.rod((S(a) * 1.5, .15 + Co(a) * 1.3, .1), (S(a) * 1.9, .15 + Co(a) * 1.65, .22), .11, 'd8794a', r2=.01, seg=6)
    for s in (-1, 1): m.rod((s * .34, -1.35, .3), (s * .46, -1.62, .62), .07, RED2, seg=7); m.ico(.14, (s * .47, -1.65, .7), 'ffd890', glow=.95); m.ico(.06, (s * .48, -1.77, .72), 'black'); _curl(m, [(s * .2, -1.45, .1), (s * .4, -2.1, .5), (s * .7, -2.9, .7)], .035, 'd8794a'); [m.rod((s * (.1 + .1 * k), -1.45, .0), (s * (.08 + .1 * k), -1.62, -.22), .05, BEL, r2=.02, seg=5) for k in range(3)]
    m.ico(.5, (.2, .6, .62), '4a6a4a', (1.2, 1, .3), jitter=.12, mat='fur'); [m.rod((S(i) * .4 + .2, .6 + Co(i) * .3, .66), (S(i) * .8 + .2, .75 + Co(i) * .7, .1), .03, '3f5a3a', r2=.01, seg=4) for i in range(5)]; return NG
def _segm(m, c, c2, r0, r1, sp): m.rod((0, 0, 0), (0, 0, 1), r0, c, r2=r1, seg=9, mat='leather'); m.ico(r0 * 1.12, (0, 0, 0), c2, mat='leather'); [m.rod((S(i * 2.4) * r0 * .8, Co(i * 2.4) * r0 * .8, .15 + .14 * i), (S(i * 2.4) * r0 * 1.9, Co(i * 2.4) * r0 * 1.9, .2 + .14 * i), r0 * .22, sp, r2=.004, seg=5) for i in range(6)]
@model
def crab_leg(m): _segm(m, RED, RED2, .15, .12, 'd8794a'); return NG
@model
def crab_foot(m): _segm(m, RED, RED2, .12, .015, 'd8794a'); return NG
@model
def crab_claw(m): m.ico(.4, (0, 0, .32), RED, (.72, .9, 1.25), sub=2, jitter=.03, mat='leather'); _curl(m, [(0, .16, .6), (0, .3, .95), (0, .16, 1.32), (0, -.06, 1.5)], .17, RED, mat='leather'); [m.ico(.05, (0, .16 - .05 * i, .86 + .13 * i), BEL) for i in range(4)]; [m.rod((S(i * 1.3) * .26, .1 + Co(i * 1.3) * .3, .3), (S(i * 1.3) * .42, .1 + Co(i * 1.3) * .5, .36), .06, 'd8794a', r2=.006, seg=5) for i in range(5)]; return NG
@model
def crab_pinch(m): _curl(m, [(0, -.02, 0), (0, -.24, .34), (0, -.2, .68), (0, .02, .9)], .13, RED2, mat='leather'); [m.ico(.045, (0, -.13 + .03 * i, .26 + .14 * i), BEL) for i in range(4)]; return NG
# ---------------------------------------------------------------- the ice weaver
@model
def spider_body(m):
    c, c2 = '3c5064', '2a3848'; m.ico(.95, (0, 1.05, .25), c, (1, 1.25, .92), sub=2, jitter=.04, mat='fur'); m.ico(.62, (0, -.25, .05), c2, (1, 1.1, .75), sub=2, jitter=.03, mat='fur'); m.ico(.4, (0, -.85, .05), c, (1.05, .9, .9), jitter=.03, mat='fur')
    [m.ico(r, (s * x, -1.16 + abs(x) * .3, z), '90d8ff', glow=.95) for s in (-1, 1) for x, z, r in ((.1, .16, .085), (.24, .2, .06), (.13, .32, .05), (.3, .04, .045))]; [(_curl(m, [(s * .16, -1.1, -.12), (s * .22, -1.36, -.22), (s * .12, -1.4, -.5)], .09, '16202a', mat='metal')) for s in (-1, 1)]
    for i in range(15): a = i * 2.4; r = .75 * math.sqrt(i / 15); p = Vector((S(a) * r, 1.05 + Co(a) * r * 1.25, .25 + .85 * math.sqrt(max(0, 1 - r * r)))); n = Vector((S(a) * r, Co(a) * r, .8)).normalized(); m.rod(p, p + n * (.35 + .2 * S(i * 1.7)), .09, 'bfe8ff', r2=.005, seg=5, glow=.3)
    [m.rod((0, 1.0 - .2 * i, 1.12 - .05 * i * i), (0, .9 - .2 * i, 1.13 - .05 * i * i), .05, 'e6f6ff', seg=5, glow=.4) for i in range(4)]; return NG
@model
def spider_leg(m): m.rod((0, 0, 0), (0, 0, 1), .09, '2a3848', r2=.065, seg=8, mat='fur'); m.ico(.1, (0, 0, 0), '3c5064', mat='fur'); [m.rod((0, -.05, .2 + .2 * i), (0, -.2, .3 + .2 * i), .025, 'bfe8ff', r2=.003, seg=4, glow=.3) for i in range(4)]; return NG
@model
def spider_foot(m): m.rod((0, 0, 0), (0, 0, .7), .065, '3c5064', r2=.035, seg=7, mat='fur'); m.rod((0, 0, .7), (0, 0, 1), .035, 'bfe8ff', r2=.004, seg=6, glow=.3); return NG
# ---------------------------------------------------------------- the mountain that got up
ST, ST2, ST3 = 'stone2', 'stonedk', 'stone'
def _rocks(m, L, mat='cliff'): [m.ico(r, p, [ST, ST2, ST3][i % 3], sc, (0, 0, i * 47), jitter=.11, vary=.08, mat=mat) for i, (p, r, sc) in enumerate(L)]
@model
def jutul_torso(m):
    m.hard = 34; _rocks(m, [((0, 0, .5), 1.7, (1.1, .9, .7)), ((0, .1, 1.9), 1.9, (1.15, .95, .85)), ((0, .25, 3.5), 2.3, (1.35, .95, .8)), ((1.7, .2, 4.2), 1.35, (1, 1, .9)), ((-1.7, .2, 4.2), 1.35, (1, 1, .9)), ((0, .9, 4.6), 1.6, (1.3, 1, .75)), ((.9, -.75, 2.9), 1.0, (1, .7, 1)), ((-.9, -.75, 2.9), 1.0, (1, .7, 1)), ((.6, -.9, 1.5), .8, (1, .7, 1)), ((-.7, -.85, 1.6), .75, (1, .7, 1))])
    m.ico(.62, (0, -1.45, 2.75), 'ffb060', (1, .6, 1.2), jitter=.1, glow=.95); [m.rod((S(a) * .5, -1.62 + .1 * abs(S(a)), 2.75 + Co(a) * .55), (S(a) * 1.35, -1.35 + .55 * abs(S(a)), 2.75 + Co(a) * 1.35), .07, 'ff9a40', r2=.02, seg=5, glow=.95) for a in (.4, 1.3, 2.2, 3.2, 4.1, 5.2)]
    for i, (x, y, z, r) in enumerate([(0, .9, 5.55, 1.5), (1.8, .3, 5.2, 1.1), (-1.8, .3, 5.2, 1.1), (.9, 1.5, 4.9, 1.0), (-1, 1.5, 4.8, 1.0)]): m.ico(r, (x, y, z), '4f6a2c', (1.1, 1, .36), jitter=.12, mat='moss')
    for i, (x, y, z, k) in enumerate([(-.7, 1.2, 5.6, 1.7), (.5, 1.5, 5.6, 2.2), (1.9, .5, 5.4, 1.5), (-1.9, .6, 5.4, 1.9), (0, .7, 5.8, 1.3)]): REG['sapling'](m.push((x, y, z), (-6, x * 5, i * 70), k)); m.pop()
    return NG
@model
def jutul_head(m):
    m.hard = 34; _rocks(m, [((0, 0, .7), 1.0, (1.05, 1, .95)), ((0, -.5, .35), .72, (1.1, .8, .6)), ((0, -.72, 1.12), .5, (1.7, .6, .42)), ((0, -1.0, .72), .34, (.7, 1, 1.2)), ((.85, 0, .8), .35, (.5, .8, 1)), ((-.85, 0, .8), .35, (.5, .8, 1))]); [m.ico(.17, (s * .4, -.88, .9), 'ffb060', glow=.95) for s in (-1, 1)]
    m.ico(.95, (0, .15, 1.5), '4f6a2c', (1.05, 1, .4), jitter=.12, mat='moss'); [m.rod((.12 * i, -.98 - .02 * abs(i), .2), (.16 * i, -1.0, -.75 - .25 * S(i * 1.3 + 2)), .12, '6a7a4a', r2=.02, seg=5, mat='fur') for i in range(-4, 5)]; [(REG['sapling'](m.push((x, .2, 1.6), (0, x * 12, 60 * i), k)), m.pop()) for i, (x, k) in enumerate([(-.4, 1.1), (.35, 1.4)])]; return NG
@model
def jutul_limb(m): m.hard = 34; _rocks(m, [((0, 0, .12), .5, (.95, .95, .5)), ((.04, 0, .42), .52, (1, .95, .5)), ((-.03, .04, .72), .47, (1, 1, .48)), ((0, 0, .96), .4, (1, 1, .4))]); m.ico(.3, (.2, .3, .5), '4f6a2c', (1, .7, .6), jitter=.1, mat='fur'); return NG
@model
def jutul_hand(m): m.hard = 34; _rocks(m, [((0, 0, .55), .95, (1.05, .8, .85))]); [m.rod((-.62 + .4 * i, -.35, .95), (-.7 + .45 * i, -.75, 1.5), .26, [ST, ST3][i % 2], r2=.2, seg=7, rough=.15, mat='cliff') for i in range(4)]; m.rod((.8, -.1, .4), (1.2, -.6, .9), .27, ST2, r2=.2, seg=7, rough=.15, mat='cliff'); return NG
@model
def jutul_foot(m): m.hard = 34; _rocks(m, [((0, -.1, .45), 1.05, (1, 1.35, .6)), ((0, .4, .8), .7, (1, 1, .8))]); [m.ico(.36, (-.6 + .4 * i, -1.35, .24), ST3, (1, 1.1, .8), jitter=.06, mat='cliff') for i in range(4)]; m.ico(.6, (0, .1, 1.0), 'snow', (1.2, 1.2, .35), jitter=.08); return NG
# ---------------------------------------------------------------- she who rides the forest
@model
def bt_huldra(m):
    x, y, z = 0, .1, 2.02; g = '2f6a3c'; m.rod((x, y, z - .12), (x, y - .02, z + .2), .15, g, r2=.1, seg=12, mat='weave'); m.ico(.24, (x, y - .05, z - .14), g, (1.25, 1.2, .7), jitter=.04, mat='weave'); m.rod((x, y - .02, z + .2), (x, y - .03, z + .42), .1, g, r2=.12, seg=12, mat='weave'); m.rod((x, y - .03, z + .42), (x, y - .04, z + .54), .035, 'skin', seg=8); m.ico(.095, (x, y - .06, z + .62), 'skin', (1, 1.05, 1.2), sub=2); m.ico(.108, (x, y - .02, z + .65), 'e6b84a', (1.05, 1, 1.12), sub=2, mat='fur')
    [m.rod((x + .035 * i, y + .05, z + .66), (x + .055 * i, y + .12, z + .02), .03, 'e6b84a', r2=.012, seg=6, mat='fur') for i in range(-3, 4)]; [(m.rod((x + s * .12, y - .03, z + .38), (x + s * .24, y - .2, z + .16), .032, g, r2=.026, seg=7, mat='weave'), m.rod((x + s * .24, y - .2, z + .16), (x + s * .1, y - .42, z + .12), .024, 'skin', r2=.018, seg=6), m.rod((x + s * .12, y - .08, z - .18), (x + s * .5, y - .2, z - .4), .075, g, r2=.05, seg=8, mat='weave'), m.rod((x + s * .5, y - .2, z - .4), (x + s * .52, y - .12, z - .78), .042, 'skin', r2=.03, seg=7), m.ico(.013, (x + s * .035, y - .155, z + .64), 'a8f090', glow=.95)) for s in (-1, 1)]
    [m.ico(.02, (x + S(a) * .1, y - .03 + -Co(a) * .1, z + .72), 'red' if i % 2 else 'white') for i, a in enumerate([k * .8 for k in range(8)])]; _curl(m, [(x, y + .12, z - .1), (x + .1, y + .4, z - .2), (x + .25, y + .55, z - .5)], .03, 'hide', mat='fur'); return NG
# ---------------------------------------------------------------- proof
_trophy('kongekrabbe', lambda m: (m.push((-.1, -.12, 1.3), (90, 0, 0), .42), REG['crab_claw'](m), m.pop(), _hang('i_kingshell', 1.0, 1.72, -.12)(m))); _trophy('hraesvelg', lambda m: [_hang('i_stormfeather', 1.15, 1.36 + .12 * i, -.1 - .02 * i, (0, 30 * i - 30, 0))(m) for i in range(3)]); _trophy('jutul', _hang('i_mountainheart', 1.3, 1.36, -.24))
