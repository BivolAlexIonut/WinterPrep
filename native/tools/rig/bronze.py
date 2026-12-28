"""What the ground gives and what the old smiths made of it: veins of copper, tin and silver, soapstone, clay and flint;
cups, bowls, bronze and jewellery; the stones and steps that hold a house to a hillside."""
import math
from lib import *
from items import _haft, _bind, _bowl
from stuff import blade, grip, _arrow, _coat, _cord
from homes import ring, _plaque
from nature import _rock, _slab
S, Co, PI = math.sin, math.cos, math.pi; NG = dict(ground=False); SIDE = (-1, 1); ST = ('stone', 'stone2', 'stone3')
COP, COPD, BRO, BROD, TIN, SIL, SILD, GRN, SOAP, SOAPD, CLAY, CLAYD, RAW, FLI, GAR, QUA, GOL = 'c2713e', '8d4a26', 'c09a4a', '8a6a2c', 'c4ccd2', 'e4eaef', '9aa6b0', '4f9d84', '7d8d86', '5d6b66', 'b06a48', '85492f', '94806c', '3b3e47', 'a3143a', 'dbe9f6', 'f0c040'
def turned(m, prof, c, seg=20, at=(0, 0, 0), rot=(0, 0, 0), mat='metal', facecol=None, **k):
    """a vessel thrown on a wheel: (radius, height) from the outside foot up over the lip and down the inside"""
    V = []; F = []; n = len(prof)
    for r, z in prof:
        for i in range(seg): a = i * 2 * PI / seg; V.append((Co(a) * max(r, .0008), S(a) * max(r, .0008), z))
    for j in range(n - 1):
        for i in range(seg): q = (i + 1) % seg; F.append((j * seg + i, j * seg + q, (j + 1) * seg + q, (j + 1) * seg + i))
    F.append(tuple(range(seg))[::-1]); F.append(tuple((n - 1) * seg + i for i in range(seg))); m.push(at, rot); m.poly(V, F, c, mat=mat, vary=.03, **k); m.pop()
def studs(m, r, z, n, c, s=.012, at=(0, 0)): [m.ico(s, (at[0] + Co(a) * r, at[1] + S(a) * r, z), c, sub=0, mat='metal') for a in [i * 2 * PI / n for i in range(n)]]
def ear(m, r, z0, z1, c, t=.014, out=.09, a=0, mat='metal'):
    """a handle on the side of a cup"""
    p = [(r, z1), (r + out * .75, z1 + .005), (r + out, (z0 + z1) / 2), (r + out * .6, z0), (r - .01, z0)]; m.push((0, 0, 0), (0, 0, a)); [m.rod((p[i][0], 0, p[i][1]), (p[i + 1][0], 0, p[i + 1][1]), t, c, seg=7, mat=mat) for i in range(4)]; [m.ico(t * 1.02, (q[0], 0, q[1]), c, mat=mat) for q in p[1:4]]; m.pop()
def cup(m, c, r=.13, h=.24, foot=.75, mat='metal', at=(0, 0, 0), t=.016, waist=0, dark=None, k=1):
    m.push(at, scale=k); turned(m, [(r * foot * .9, 0), (r * foot, .012), (r * (foot + 1) / 2 - waist, h * .45), (r, h - .012), (r * .985, h), (r - t, h - .006), (r * .8 - t - waist, h * .4), (r * .55, .03)], c, 18, mat=mat); m.pop()
def bowl(m, c, r=.23, h=.15, mat='metal', at=(0, 0, 0), t=.018, k=1, seg=22): m.push(at, scale=k); turned(m, [(r * .42, 0), (r * .46, .014), (r * .78, h * .38), (r * .96, h * .78), (r, h), (r - t, h + .003), (r * .9 - t, h * .7), (r * .68 - t, h * .36), (r * .3, .032)], c, seg, mat=mat); m.pop()
def bars(m, c, c2): [m.box((.42, .15, .1), (x, y, z), c2 if i % 2 else c, (0, 0, a), taper=(.86, .7), bevel=.014, mat='metal') for i, (x, y, z, a) in enumerate(((0, -.1, .05, 0), (0, .1, .05, 0), (0, 0, .15, 16)))]
# ---------------------------------------------------------------- what holds a house up
def course(m, off, w=2.0, h=.3):
    n = 5; e = [-w / 2] + [-w / 2 + w * (i + .5 * off + .16 * S(i * 2.3 + off * 4)) / n for i in range(1, n)] + [w / 2]
    for i, (a, b) in enumerate(zip(e, e[1:])): m.box((b - a - .014, .24 + .02 * S(i * 3 + off), h - .012), ((a + b) / 2, .02 + .014 * S(i * 5 + off * 2), h / 2), ['stone', 'stone2', 'stone3', 'stonedk', 'stone2'][(i * 2 + int(off * 3)) % 5], (0, 0, 1.4 * S(i * 4 + off)), bevel=.034, vary=.08)
    m.box((w - .06, .15, h), (0, .05, h / 2), 'stonedk', bevel=.004)
@model
def found_row(m): course(m, 0); return NG
@model
def found_row2(m): course(m, 1); return NG
@model
def found_pile(m): m.ico(.2, (0, 0, .13), 'stone2', (1.1, 1, .78), jitter=.07); m.ico(.12, (.13, -.09, .08), 'stone', (1.1, 1, .8), jitter=.08); m.ico(.1, (-.13, .08, .1), 'stone3', jitter=.08); return NG
def tread(m, w=1.5, d=.36, k=0): m.box((w * .53, d, .13), (-w * .235, -.01, .085), 'stone3', (0, 0, .8), bevel=.028, vary=.08); m.box((w * .46, d * .97, .125), (w * .265, 0, .083), 'stone', (0, 0, -1), bevel=.028, vary=.08); m.box((w * .97, .1, .06), (0, .1, .05), 'stone2', bevel=.01)
@model
def stoop_tread(m): tread(m); return NG
@model
def stoop_fill(m):
    [m.box((.34, .3, .285), (-.53 + .354 * i, .012 * S(i * 3), .148), ['stone2', 'stone', 'stonedk', 'stone3'][i], (0, 0, 1.6 * S(i * 5)), bevel=.035, vary=.08) for i in range(4)]; m.box((1.36, .22, .3), (0, 0, .15), 'stonedk', bevel=.004); return NG
@model
def stoop_post(m): m.rod((0, 0, -.3), (0, 0, .82), .045, 'wood2', seg=9); m.ico(.06, (0, 0, .85), 'wooddark', (1, 1, .8)); [m.cyl(.05, .05, .02, (0, 0, z), 'rope', seg=9) for z in (.7, .725)]; return NG
@model
def steps(m):
    for i in range(3): m.push((0, -.45 + .3 * i, .2 * i), (0, 0, 180)); tread(m); m.pop(); [m.push((0, -.45 + .3 * i, .2 * j - .02), scale=(1, 1, .68)) and (REG['stoop_fill'](m), m.pop()) for j in range(i)]
    [m.push((s * .68, -.45, 0)) and (REG['stoop_post'](m), m.pop()) for s in SIDE]; return NG
# ---------------------------------------------------------------- in the rock
def crust(m, r, n, cols, s=(.07, .15), seed=0, el=(.1, 1.25), mat=None, flat=.55, **k):
    R = m.rng
    for i in range(n):
        a = i * 2.4 + seed; e = R.uniform(*el); p = Vector((Co(a) * Co(e) * 1.04, S(a) * Co(e) * .9, S(e) * .84)) * r * .97 + Vector((0, 0, r * .25)); m.ico(R.uniform(*s), p, cols[i % len(cols)], (1, 1, flat), (0, 90 - math.degrees(e), math.degrees(a)), jitter=.2, vary=.12, mat=mat, **k)
def gems(m, r, n, c, L=(.12, .26), w=.045, seed=0, tip=True, glow=.0, el=(.25, 1.3)):
    R = m.rng
    for i in range(n): a = i * 2.4 + seed; e = R.uniform(*el); d = Vector((Co(a) * Co(e), S(a) * Co(e), S(e))); p = Vector((d.x * 1.0, d.y * .86, d.z * .82)) * r * .93 + Vector((0, 0, r * .25)); l = R.uniform(*L); q = d + Vector((R.uniform(-.4, .4), R.uniform(-.4, .4), R.uniform(-.1, .4))); q.normalize(); t = w * R.uniform(.7, 1.2); m.rod(p - q * .05, p + q * l * .7, t, c, r2=t * .95, seg=4, mat='plain', glow=glow); m.rod(p + q * l * .7, p + q * l, t * .95, c, r2=.003, seg=4, mat='plain', glow=glow)
@model
def rock_copper(m): _rock(m, .8, 'stonedk', (1.05, .9, .85)); crust(m, .8, 22, (GRN, '3b7f74', '6fbf9d', GRN), mat='stone'); crust(m, .82, 10, (COP, 'd68a52'), (.05, .1), 1.1, mat='metal'); m.ico(.26, (.72, .3, .08), 'stone2', (1, 1, .7), jitter=.12); m.ico(.1, (.66, .16, .26), GRN, jitter=.2, mat='stone')
@model
def rock_tin(m): _rock(m, .76, 'stone3', (1.1, .85, .85)); crust(m, .76, 22, ('2c2a2e', '4a3a30', '1f1e22'), (.05, .11), mat='metal'); gems(m, .76, 5, 'e8e6e0', (.06, .12), .03, .6); m.ico(.24, (-.68, -.26, .1), 'stone', (1.1, 1, .7), jitter=.12)
@model
def rock_silver(m):
    _rock(m, .82, 'stonedk', (1.05, .9, .9)); R = m.rng
    for i in range(3): [m.ico(.07, (Co(a) * .86 * Co(.25 + i * .32), S(a) * .76 * Co(.25 + i * .32), .2 + .7 * S(.25 + i * .32)), 'e9e6df', (1.4, 1, .5), (0, 0, math.degrees(a)), jitter=.2, mat='stone') for a in [j * .5 + i for j in range(13)] if S(a * 1.7 + i) > -.25]
    [m.box((s, s, s), (Co(a) * .8 * Co(e), S(a) * .7 * Co(e), .2 + .7 * S(e)), SIL if i % 2 else SILD, (R.uniform(0, 90), R.uniform(0, 90), R.uniform(0, 90)), bevel=.004, mat='metal') for i, (a, e, s) in enumerate([(j * 2.4, R.uniform(.2, 1.2), R.uniform(.07, .13)) for j in range(22)])]
@model
def rock_soap(m): _rock(m, .78, SOAP, (1.15, .95, .72)); m.ico(.42, (-.62, .2, .16), SOAPD, (1.1, 1, .8), jitter=.1, mat='stone'); m.box((.46, .34, .22), (.5, -.5, .1), SOAP, (0, 0, 24), bevel=.03, mat='stone'); [m.cyl(.13, .13, .025, (x, y, z), SOAPD, (rx, 0, rz), seg=16, mat='stone') for x, y, z, rx, rz in ((.12, -.68, .3, 82, 10), (-.3, -.62, .28, 80, -20))]; m.ico(.09, (.1, -.02, .74), 'c9d6cf', (1.6, 1, .4), jitter=.2, mat='stone')
@model
def rock_garnet(m): _rock(m, .74, '6a6a72', (1.1, .9, .8)); crust(m, .74, 9, ('8c8a92', '55545c'), (.08, .15), mat='metal', flat=.25); [m.ico(R_, p, GAR, sub=0, jitter=0, glow=.06, mat='plain') for R_, p in [(m.rng.uniform(.04, .085), Vector((Co(i * 2.4) * Co(e) * 1.06, S(i * 2.4) * Co(e) * .88, S(e) * .82)) * .74 + Vector((0, 0, .18))) for i, e in enumerate([m.rng.uniform(.15, 1.25) for _ in range(17)])]]
@model
def rock_quartz(m): _rock(m, .7, 'stone', (1.1, .9, .7)); m.ico(.4, (0, 0, .42), 'e9eef4', (1.2, 1, .5), jitter=.14, mat='stone'); gems(m, .56, 17, QUA, (.22, .5), .06, glow=.08, el=(.5, 1.45)); gems(m, .74, 6, 'c9b4e4', (.1, .2), .035, 1.3, glow=.06, el=(.15, .7))
@model
def rock_flint(m): _rock(m, .72, 'e6e2d6', (1.15, .9, .75)); crust(m, .72, 11, (FLI, '565a66', '2b2d34'), (.08, .17), flat=.7, mat='plain'); [m.ico(.09, (.62 + .1 * i, -.42 + .2 * i, .06), FLI, (1.3, .9, .6), jitter=.15, mat='plain') for i in range(3)]
@model
def claybank(m): m.ico(.8, (0, 0, .02), 'a08a76', (1.25, .9, .5), sub=3, jitter=.06, flat=-.1, mat='moss'); [m.ico(.2 - .02 * i, (Co(i * 1.9) * .62, S(i * 1.9) * .42, .22 + .03 * i), ['8d7764', 'b09a84', '7c6857'][i % 3], (1.2, 1, .7), jitter=.1, mat='moss') for i in range(6)]; [m.box((.24, .02, .1), (-.2 + .2 * i, -.7 + .05 * i, .2), '7c6857', (24, 0, 8 * i), bevel=.004, mat='moss') for i in range(3)]; [m.card(6, (Co(a) * .8, S(a) * .55, -.02), (Co(a) * .2, S(a) * .2, 1), .5, up=(Co(a), S(a), 0), W=.7, droop=.05, fold=.05, rows=2, nrm=Vector((0, 0, -1)), crop=.05) for a in (1, 1.7, 2.6)]
# ---------------------------------------------------------------- raw things
def lump(m, c, bits, n=7, r=.2, bm='metal', mat='stone', s=.07): m.ico(r, (0, 0, .15), c, (1.1, 1, .85), jitter=.12, mat=mat); [m.ico(s, (Co(i * 2.4) * r * .86, S(i * 2.4) * r * .84, .13 + .055 * (i % 4)), bits[i % len(bits)], jitter=.18, mat=bm) for i in range(n)]
@model
def i_copperore(m): lump(m, 'stonedk', (GRN, '6fbf9d', COP), 9, bm='stone'); m.ico(.06, (.02, -.2, .2), COP, jitter=.15, mat='metal')
@model
def i_tinore(m): lump(m, 'stone3', ('2c2a2e', '4a3a30'), 9)
@model
def i_silverore(m): m.ico(.2, (0, 0, .15), 'stonedk', (1.1, 1, .85), jitter=.12); [m.box((.09, .09, .09), (Co(i * 2.4) * .17, S(i * 2.4) * .16, .14 + .05 * (i % 4)), SIL if i % 2 else SILD, (i * 40, i * 25, i * 70), bevel=.004, mat='metal') for i in range(8)]
@model
def i_soapstone(m): m.box((.4, .3, .2), (0, 0, .1), SOAP, (0, 0, 14), bevel=.035, mat='stone'); m.box((.22, .2, .13), (.05, -.02, .255), SOAPD, (0, 0, -20), bevel=.03, mat='stone')
@model
def i_clay(m): m.ico(.22, (0, 0, .13), RAW, (1.1, 1, .7), jitter=.06, mat='moss'); m.ico(.12, (.1, -.09, .25), 'a59180', (1.1, 1, .7), jitter=.07, mat='moss')
@model
def i_flint(m): m.extrude([(-.2, 0), (.06, -.05), (.22, .08), (.16, .24), (-.02, .3), (-.2, .18)], .1, (0, 0, .06), FLI, (0, 0, 20), bevel=.03, mat='plain'); m.extrude([(-.09, 0), (.1, .03), (.05, .18), (-.06, .16)], .05, (.12, -.16, .02), '6a7080', (14, 0, -20), bevel=.014, mat='plain'); m.ico(.07, (-.16, .06, .22), 'e6e2d6', (1.2, 1, .6), jitter=.1, mat='stone')
@model
def i_garnet(m): m.ico(.17, (0, .02, .1), '6a6a72', (1.3, 1, .6), jitter=.12, mat='stone'); [m.ico(r, p, GAR, sub=0, glow=.12, mat='plain') for r, p in ((.1, (0, -.03, .22)), (.075, (.15, -.06, .16)), (.07, (-.14, -.04, .17)), (.05, (.05, .1, .2)))]
@model
def i_crystal(m): m.ico(.15, (0, 0, .06), 'e9eef4', (1.3, 1, .6), jitter=.14, mat='stone'); [(m.rod(p, q := (p[0] + d[0] * l, p[1] + d[1] * l, p[2] + d[2] * l), t, QUA, r2=t * .95, seg=5, mat='plain', glow=.12), m.rod(q, (q[0] + d[0] * t * 2.4, q[1] + d[1] * t * 2.4, q[2] + d[2] * t * 2.4), t * .95, QUA, r2=.003, seg=5, mat='plain', glow=.12)) for p, d, l, t in (((0, 0, .06), (.05, 0, 1), .26, .06), ((.08, 0, .06), (.5, -.1, .85), .17, .045), ((-.07, 0, .06), (-.45, .1, .88), .19, .042), ((0, -.07, .06), (.05, -.6, .8), .12, .034))]
@model
def i_goldnugget(m): m.ico(.13, (0, 0, .1), GOL, (1.2, .9, .8), jitter=.22, mat='metal'); m.ico(.07, (.13, -.06, .06), 'e2b344', jitter=.22, mat='metal'); m.ico(.05, (-.13, -.07, .04), GOL, jitter=.22, mat='metal')
@model
def i_copper(m): bars(m, COP, 'd68a52')
@model
def i_tinbar(m): bars(m, TIN, 'dde3e8')
@model
def i_bronze(m): bars(m, BRO, 'd4b060')
@model
def i_silver(m): bars(m, SIL, 'f6f9fb'); m.cyl(.035, .035, .006, (0, 0, .2), SILD, seg=12, mat='metal')
@model
def i_mould(m): m.box((.46, .2, .07), (0, -.02, .035), SOAP, bevel=.015, mat='stone'); m.box((.46, .07, .2), (0, .14, .13), SOAPD, (-14, 0, 0), bevel=.015, mat='stone'); m.extrude([(-.18, -.03), (.08, -.035), (.17, 0), (.08, .035), (-.18, .03)], .012, (0, -.02, .072), '33302c', (-90, 0, 0), bevel=.002, mat='plain'); m.extrude([(-.17, -.02), (.08, -.025), (.15, 0), (.08, .025), (-.17, .02)], .006, (0, -.02, .078), BRO, (-90, 0, 0), bevel=.001, mat='metal')
# ---------------------------------------------------------------- vessels
def spirals(m, r, z, n, c, s=.02, mat='paint'): [m.ico(s, (Co(a) * r, S(a) * r, z), c, (1, 1, .5), sub=0, mat=mat) for a in [i * 2 * PI / n for i in range(n)]]
@model
def i_rawcup(m): cup(m, RAW, mat='moss'); return NG
@model
def i_rawbowl(m): bowl(m, RAW, mat='moss'); return NG
JUG = [(.09, 0), (.105, .012), (.17, .12), (.175, .2), (.13, .3), (.075, .37), (.08, .43), (.09, .44), (.07, .44), (.055, .37), (.1, .28)]
@model
def i_rawjug(m): turned(m, JUG, RAW, mat='moss'); ear(m, .1, .2, .39, RAW, .018, .12, mat='moss'); return NG
@model
def i_kuksa(m): bowl(m, 'wood3', .17, .15, 'wood', t=.024); m.extrude([(-.02, -.018), (.14, -.03), (.2, 0), (.14, .03), (-.02, .018)], .07, (.16, 0, .13), 'wood', (0, 0, 0), bevel=.012, mat='wood'); m.cyl(.018, .018, .08, (.29, .04, .13), 'wooddark', (90, 0, 0), seg=9); m.rod((.29, 0, .12), (.33, -.02, .0), .007, 'leather', seg=5); ring(m, .158, .12, .004, 'wooddark', 18); return NG
@model
def i_woodbowl(m): bowl(m, 'wood3', .25, .15, 'wood', t=.026); ring(m, .245, .12, .005, 'wooddark', 20); return NG
@model
def i_claycup(m): cup(m, CLAY, mat='stone'); ear(m, .11, .06, .19, CLAYD, .015, .08, mat='stone'); ring(m, .124, .17, .006, 'cream', 18); ring(m, .112, .1, .005, CLAYD, 18); spirals(m, .121, .137, 11, 'cream', .01); return NG
@model
def i_claybowl(m): bowl(m, CLAY, mat='stone'); ring(m, .224, .125, .006, 'cream', 22); [m.rod((Co(a) * .2, S(a) * .2, .07), (Co(a + .14) * .222, S(a + .14) * .222, .115), .005, 'cream', seg=4) for a in [i * 2 * PI / 22 for i in range(22)]]; return NG
@model
def i_clayjug(m): turned(m, JUG, CLAY, 22, mat='stone'); ear(m, .1, .2, .39, CLAYD, .018, .12, mat='stone'); [ring(m, r, z, .006, 'cream', 22) for r, z in ((.177, .2), (.166, .24))]; spirals(m, .176, .22, 14, 'cream', .011); m.cyl(.05, .042, .05, (0, 0, .42), 'wood3', seg=10); return NG
@model
def i_soapbowl(m): bowl(m, SOAP, .24, .17, 'stone', t=.034); [m.box((.1, .07, .045), (s * .25, 0, .14), SOAPD, bevel=.014, mat='stone') for s in SIDE]; ring(m, .237, .12, .006, SOAPD, 22); return NG
@model
def i_coppercup(m): cup(m, COP, .13, .23, .8); ear(m, .118, .06, .18, COPD, .012, .085); ring(m, .131, .225, .009, 'd68a52', 20, mat='metal'); [m.ico(.012, (Co(i * 2.4) * .117, S(i * 2.4) * .117, .05 + .012 * (i % 11)), COPD, (1, 1, 1), sub=0, mat='metal') for i in range(22)]; return NG
@model
def i_copperbowl(m): bowl(m, COP, .24, .15); ring(m, .24, .15, .009, 'd68a52', 24, mat='metal'); studs(m, .232, .118, 18, 'e6a56c', .011); return NG
@model
def i_copperflask(m): m.push((0, 0, .22), (90, 0, 0)); turned(m, [(.12, -.07), (.19, -.055), (.215, 0), (.19, .055), (.12, .07)], COP, 22); m.pop(); m.push((0, -.072, .22), (90, 0, 0)); [ring(m, r, 0, .006, 'd68a52', 20, mat='metal') for r in (.05, .1)]; m.ico(.024, (0, 0, 0), BRO, mat='metal'); m.pop(); m.cyl(.045, .035, .09, (0, 0, .42), COPD, seg=12, mat='metal'); m.cyl(.034, .04, .05, (0, 0, .5), 'wood3', seg=10); [m.rod((s * .19, 0, .3), (s * .22, 0, .36), .014, BRO, seg=6, mat='metal') for s in SIDE]; p = [(-.22, 0, .36), (-.2, .02, .56), (0, .02, .66), (.2, .02, .56), (.22, 0, .36)]; [m.rod(a, b, .011, 'leather', seg=6) for a, b in zip(p, p[1:])]; return NG
@model
def i_bronzecup(m): turned(m, [(.1, 0), (.105, .012), (.045, .05), (.04, .1), (.11, .16), (.14, .25), (.15, .31), (.136, .31), (.12, .24), (.08, .16)], BRO, 22); ear(m, .125, .17, .28, BROD, .013, .08); [ring(m, r, z, .006, BROD, 20, mat='metal') for r, z in ((.128, .21), (.141, .26))]; m.ico(.05, (0, 0, .075), 'd4b060', (1, 1, .6), mat='metal'); studs(m, .136, .235, 14, 'e8cc84', .01); return NG
@model
def i_silvercup(m): turned(m, [(.11, 0), (.112, .012), (.05, .035), (.025, .09), (.03, .15), (.1, .19), (.135, .27), (.145, .35), (.132, .35), (.115, .26), (.07, .2)], SIL, 24); m.ico(.042, (0, 0, .115), SILD, (1, 1, .8), mat='metal'); [ring(m, r, z, .006, GOL, 22, mat='metal') for r, z in ((.146, .335), (.122, .235))]; [m.ico(.018, (Co(a) * .137, S(a) * .137, .285), GAR, (1, 1, 1.2), glow=.12, mat='plain') for a in [i * PI / 4 for i in range(8)]]; return NG
@model
def i_silverbowl(m): bowl(m, SIL, .24, .15); ring(m, .241, .148, .008, GOL, 24, mat='metal'); [m.rod((Co(a) * .13, S(a) * .13, .03), (Co(a) * .222, S(a) * .222, .11), .007, 'f6f9fb', seg=5, mat='metal') for a in [i * 2 * PI / 20 for i in range(20)]]; m.ico(.03, (0, 0, .04), GOL, (1, 1, .5), mat='metal'); return NG
@model
def i_copperpan(m): m.cyl(.19, .22, .06, (0, 0, .015), COP, seg=22, mat='metal'); m.cyl(.198, .198, .008, (0, 0, .073), COPD, seg=22, mat='metal'); m.rod((.2, 0, .06), (.42, 0, .1), .017, COPD, seg=8, mat='metal'); m.rod((.42, 0, .1), (.62, 0, .13), .022, 'wood2', seg=9); [m.ico(.014, (.2, s * .03, .06), BRO, mat='metal') for s in SIDE]; return NG
# ---------------------------------------------------------------- tools and arms
def flat_axe(m, c, c2, w=1.0): m.extrude([(-.1, -.03), (.06, -.035), (.2 * w, -.13), (.255 * w, -.05), (.265 * w, .02), (.24 * w, .1), (.06, .035), (-.1, .03)], .034, (0, 0, .58), c, bevel=.009, mat='metal'); m.extrude([(.19 * w, -.122), (.2 * w, -.132), (.257 * w, -.05), (.267 * w, .02), (.242 * w, .102), (.225 * w, .09), (.24 * w, .015)], .026, (0, 0, .58), c2, bevel=.003, mat='metal')
@model
def i_copperaxe(m): _haft(m, .68, 'wood2'); flat_axe(m, COP, 'e6a56c', .92); [_bind(m, z, 'leather') for z in (.5, .6)]; return NG
@model
def i_bronzeaxe(m): _haft(m, .7, 'wooddark'); flat_axe(m, BRO, 'ecd392', 1.08); m.cyl(.045, .05, .13, (0, 0, .52), BROD, seg=12, mat='metal'); [ring(m, .05, z, .006, 'ecd392', 12, mat='metal') for z in (.53, .64)]; _bind(m, .05, 'leather'); return NG
def pickhead(m, c, c2, z=.6): m.extrude([(-.37, -.1), (-.1, .05), (.1, .05), (.37, -.1), (.12, .125), (-.12, .125)], .055, (0, 0, z), c, bevel=.014, mat='metal'); [m.extrude([(s * .37, -.1), (s * .27, -.03), (s * .29, .02)][::s], .048, (0, 0, z), c2, bevel=.003, mat='metal') for s in SIDE]
@model
def i_copperpick(m): _haft(m, .68, 'wood2'); pickhead(m, COP, 'e6a56c'); _bind(m, .56, 'leather'); return NG
@model
def i_bronzepick(m): _haft(m, .7, 'wooddark'); pickhead(m, BRO, 'ecd392'); m.cyl(.045, .045, .1, (0, 0, .57), BROD, seg=12, mat='metal'); return NG
@model
def i_flintknife(m): m.cyl(.021, .024, .15, (0, 0, -.09), 'bone', seg=9); [m.cyl(.025, .025, .012, (0, 0, z), 'leather', seg=9) for z in (.0, .02, .04)]; m.extrude([(-.02, .04), (.02, .04), (.034, .12), (.026, .2), (.03, .24), (.005, .34), (-.024, .24), (-.02, .19), (-.03, .12)], .016, (0, 0, 0), FLI, bevel=.006, mat='plain'); return NG
@model
def i_bronzeknife(m): grip(m, 'leather2', .15, BRO, .035); blade(m, .3, .028, BRO, curve=.01); return NG
def leafblade(m, L, w, c, c2, z=.1): m.extrude([(-w * .75, 0), (w * .75, 0), (w * .72, L * .25), (w * 1.12, L * .62), (w * .7, L * .86), (0, L), (-w * .7, L * .86), (-w * 1.12, L * .62), (-w * .72, L * .25)], .016, (0, 0, z), c, bevel=.007, mat='metal'); m.extrude([(-w * .2, 0), (w * .2, 0), (w * .1, L * .88), (-w * .1, L * .88)], .024, (0, 0, z), c2, bevel=.005, mat='metal')
@model
def i_bronzesword(m): m.cyl(.02, .023, .15, (0, 0, -.08), 'wooddark', seg=10); [m.cyl(.026, .026, .012, (0, 0, z), BRO, seg=12, mat='metal') for z in (-.06, -.02, .02)]; m.cyl(.055, .055, .018, (0, 0, -.1), BRO, seg=16, mat='metal'); m.ico(.02, (0, 0, -.115), 'ecd392', mat='metal'); m.extrude([(-.07, .06), (0, .1), (.07, .06), (.06, .13), (-.06, .13)], .036, (0, 0, 0), BRO, bevel=.01, mat='metal'); leafblade(m, .66, .036, 'd4b060', BROD, .12); return NG
@model
def i_bronzespear(m): m.rod((0, 0, -.75), (0, 0, 1.0), .021, 'wood2', seg=8); m.cyl(.034, .022, .16, (0, 0, .9), BRO, seg=12, mat='metal'); leafblade(m, .34, .05, 'd4b060', BROD, 1.03); [ring(m, .036, z, .005, 'ecd392', 12, mat='metal') for z in (.91, .94)]; m.cyl(.018, .026, .08, (0, 0, -.8), BROD, seg=9, mat='metal'); return NG
@model
def i_flintarrow(m): _arrow(m, 'wood3', 'cream'); m.extrude([(-.03, -.015), (0, .008), (.03, -.015), (.012, .06), (0, .11), (-.012, .06)], .012, (0, 0, .34), FLI, bevel=.003, mat='plain'); m.cyl(.015, .015, .03, (0, 0, .32), 'leather', seg=7); return NG
@model
def i_bronzearrow(m): _arrow(m, BRO, 'yellow'); return NG
@model
def i_silverarrow(m): _arrow(m, SIL, 'ice', 'wooddark'); m.ico(.017, (0, 0, .34), 'cfe6ff', glow=.5); return NG
@model
def i_bronzeshield(m):
    m.push((0, 0, 0), (90, 0, 0)); m.cyl(.4, .385, .028, (0, 0, -.014), BRO, seg=32, mat='metal'); [ring(m, r, .018, .008, 'ecd392' if i % 2 else BROD, 32, mat='metal') for i, r in enumerate((.12, .2, .28, .36))]; m.ico(.09, (0, 0, .02), 'd4b060', (1, 1, .7), mat='metal'); studs(m, .16, .018, 16, 'ecd392', .013); studs(m, .24, .018, 24, 'ecd392', .013); studs(m, .32, .018, 32, 'ecd392', .013); m.pop(); return NG
@model
def i_bronzehelm(m):
    m.ico(.21, (0, 0, .14), BRO, (1, 1.08, 1), mat='metal'); ring(m, .212, .08, .018, BROD, 22, mat='metal'); m.box((.03, .45, .03), (0, 0, .345), 'ecd392', bevel=.01, mat='metal'); [m.ico(.034, (s * .085, -.2, .16), 'ecd392', (1, .4, 1), mat='metal') for s in SIDE]; [m.ico(.016, (s * .085, -.215, .16), 'black') for s in SIDE]; m.rod((0, -.2, .15), (0, -.27, .1), .02, 'd4b060', r2=.008, seg=7, mat='metal')
    for s in SIDE: p = [(s * .1, -.02, .32), (s * .24, -.04, .4), (s * .34, -.02, .54), (s * .3, 0, .7), (s * .2, .01, .79)]; [m.rod(a, b, .03 - .006 * i, BRO, r2=.024 - .006 * i, seg=9, mat='metal') for i, (a, b) in enumerate(zip(p, p[1:]))]; m.ico(.018, p[-1], 'ecd392', mat='metal')
    return NG
@model
def i_bronzelur(m):
    p = [(0, 0, -.14), (.02, 0, .0), (.1, .02, .16), (.13, .08, .36), (.02, .13, .56), (-.18, .12, .68), (-.38, .04, .66), (-.5, -.06, .54)]; [m.rod(a, b, .016 + .006 * i, 'd4b060' if i % 2 else BRO, r2=.022 + .006 * i, seg=12, mat='metal') for i, (a, b) in enumerate(zip(p, p[1:]))]; [m.ico(.02 + .006 * i, q, 'ecd392', mat='metal') for i, q in enumerate(p[1:-1])]
    m.push((-.5, -.06, .54), (0, 50, 200)); m.cyl(.13, .13, .012, (0, 0, -.006), BRO, seg=22, mat='metal'); studs(m, .09, .012, 8, 'ecd392', .02); m.cyl(.055, .055, .008, (0, 0, .006), '17120e', seg=14); m.pop(); m.cyl(.026, .014, .05, (0, 0, -.18), 'ecd392', seg=10, mat='metal'); return NG
@model
def i_bronzerod(m): m.rod((0, 0, -.15), (0, 0, 1.2), .018, 'wooddark', r2=.007, seg=6); m.cyl(.05, .05, .05, (.0, -.06, .05), BRO, (0, 90, 0), seg=14, mat='metal'); [m.cyl(.021 - .002 * i, .021 - .002 * i, .02, (0, 0, .1 + .28 * i), BRO, seg=9, mat='metal') for i in range(4)]; m.rod((0, 0, 1.2), (0, -.27, .66), .004, 'cream', seg=3); h = [(0, -.27, .66), (0, -.27, .56), (0, -.24, .52), (0, -.2, .55), (0, -.2, .59)]; [m.rod(a, b, .009, 'd4b060', seg=6, mat='metal') for a, b in zip(h, h[1:])]; return NG
# ---------------------------------------------------------------- worn for luck
@model
def i_copperring(m): ring(m, .15, .16, .026, COP, 26, mat='metal') if False else None; m.push((0, 0, .17), (74, 0, 0)); [m.rod((Co(a) * .15, S(a) * .13, 0), (Co(a + .3) * .15, S(a + .3) * .13, 0), .024, COP if i % 2 else 'd68a52', seg=9, mat='metal') for i, a in enumerate([j * .3 - 1.25 for j in range(19)])]; [m.ico(.034, (Co(a) * .15, S(a) * .13, 0), 'e6a56c', mat='metal') for a in (-1.27, -1.27 + 5.72)]; m.pop(); return NG
@model
def i_bronzetorc(m): [m.rod((S(a) * .21, 0, .26 + Co(a) * .21), (S(a + .26) * .21, 0, .26 + Co(a + .26) * .21), .021, BRO if i % 2 else 'ecd392', seg=8, mat='metal') for i, a in enumerate([j * .26 - 2.75 for j in range(21)])]; [(m.ico(.045, (s * S(2.72) * .22, 0, .26 + Co(2.72) * .22), 'd4b060', mat='metal')) for s in SIDE]; return NG
@model
def i_hammercharm(m): _cord(m); m.box((.17, .035, .07), (0, -.02, -.03), SIL, bevel=.012, mat='metal'); m.extrude([(-.085, -.035), (.085, -.035), (0, -.075)], .03, (0, -.02, -.03), SIL, bevel=.006, mat='metal'); m.box((.04, .03, .1), (0, -.02, .05), SIL, bevel=.01, mat='metal'); m.ico(.022, (0, -.03, .105), SILD, mat='metal'); [m.ico(.008, (.05 * i, -.04, -.03), GOL, sub=0, mat='metal') for i in (-1, 0, 1)]; return NG
@model
def i_garnetbrooch(m): m.push((0, 0, .16), (76, 0, 0)); m.cyl(.16, .155, .025, (0, 0, 0), GOL, seg=26, mat='metal'); ring(m, .155, .028, .008, 'ffe08a', 26, mat='metal'); [m.box((.05, .036, .014), (Co(a) * .115, S(a) * .115, .03), GAR, (0, 0, math.degrees(a) + 90), bevel=.004, glow=.14, mat='plain') for a in [i * PI / 6 for i in range(12)]]; [m.box((.035, .03, .014), (Co(a) * .06, S(a) * .06, .03), 'c41d4a', (0, 0, math.degrees(a) + 90), bevel=.004, glow=.14, mat='plain') for a in [i * PI / 3 for i in range(6)]]; m.ico(.026, (0, 0, .035), SIL, mat='metal'); m.pop(); return NG
@model
def i_crystalcharm(m): _cord(m); m.ico(.068, (0, -.02, .0), QUA, (1, .8, 1.15), glow=.35, mat='plain'); [m.rod((S(a) * .07, -.02 + Co(a) * .055, .055), (S(a) * .015, -.02 + Co(a) * .012, -.09), .007, SIL, seg=5, mat='metal') for a in [i * PI / 2 + .4 for i in range(4)]]; m.cyl(.045, .03, .03, (0, -.02, .06), SIL, seg=11, mat='metal'); return NG
@model
def i_goldbracteate(m): _cord(m); m.push((0, -.02, -.01), (90, 0, 0)); m.cyl(.1, .1, .014, (0, 0, -.004), GOL, seg=26, mat='metal'); [ring(m, r, .012, .006, 'ffe08a', 24, mat='metal') for r in (.094, .072)]; m.ico(.03, (.01, .015, .012), 'ffe08a', (1, 1, .5), mat='metal'); m.rod((-.035, -.03, .012), (.04, -.02, .012), .012, 'ffe08a', seg=6, mat='metal'); m.pop(); m.cyl(.016, .016, .03, (0, -.02, .1), GOL, seg=9, mat='metal'); return NG
# ---------------------------------------------------------------- the smith's and the potter's yard
@model
def smeltpit(m):
    [m.ico(.16, (S(a) * .5, Co(a) * .5, .1), ST[i % 3], (1.15, .9, .85), (0, 0, -math.degrees(a)), jitter=.08) for i, a in enumerate([j * .48 for j in range(13)])]; turned(m, [(.46, 0), (.42, .25), (.3, .52), (.22, .78), (.2, .86), (.14, .86), (.15, .6), (.16, .5)], CLAYD, 20, mat='moss'); [m.ico(.05, (S(i * 2.4) * (.42 - .22 * (i / 14)), Co(i * 2.4) * (.42 - .22 * (i / 14)), .1 + .05 * i), '6b3a26', (1.2, 1, .7), jitter=.2, mat='moss') for i in range(14)]; m.cyl(.145, .145, .02, (0, 0, .6), 'ember', seg=16, glow=.9); [m.ico(.045, (S(i * 2.4) * .07, Co(i * 2.4) * .07, .63), 'coal' if i % 3 else 'ember', jitter=.2, glow=0 if i % 3 else .8) for i in range(9)]
    m.box((.2, .1, .17), (0, -.44, .12), 'ember', bevel=.03, glow=.85); m.box((.26, .1, .05), (0, -.46, .23), 'stonedk', bevel=.015); m.rod((.4, -.16, .16), (.72, -.32, .2), .035, CLAY, seg=9, mat='stone'); m.push((.98, -.44, .24), (0, 0, -26)); m.ico(.24, (0, 0, 0), 'hide', (1.25, .8, .7), jitter=.05, mat='leather'); m.rod((.24, 0, .06), (.42, 0, .18), .024, 'wood2', seg=7); m.box((.2, .26, .025), (.12, 0, .17), 'wood3', (0, -8, 0), bevel=.006); [m.rod((-.26, 0, 0), (-.18, .06 * s, .03), .02, 'rope', seg=5) for s in SIDE]; m.pop()
    m.push((-.66, -.34, 0), (0, 0, 20)); m.box((.3, .2, .07), (0, 0, .035), SOAP, bevel=.012, mat='stone'); m.box((.2, .045, .01), (0, 0, .073), 'ffb45a', bevel=.002, glow=.7); m.pop(); cup(m, CLAYD, .08, .1, mat='stone', at=(-.5, .5, 0)); return NG
@model
def potwheel(m):
    m.cyl(.34, .34, .05, (0, 0, .12), 'wood2', seg=26); m.cyl(.05, .05, .52, (0, 0, .06), 'wooddark', seg=11); m.cyl(.26, .26, .05, (0, 0, .56), 'wood3', seg=26, cap='wood3'); cup(m, RAW, .1, .2, .8, 'moss', (0, 0, .61)); [(m.rod((s * .46, y, 0), (s * .44, y, .7), .035, 'wood2', seg=8)) for s in SIDE for y in (-.26, .3)]; [m.box((.98, .07, .06), (0, y, .52), 'wood', bevel=.01) for y in (-.3, .34)]; m.box((.98, .24, .045), (0, .42, .72), 'wood3', bevel=.012); m.box((.7, .22, .05), (0, .78, .44), 'wood', bevel=.014); [m.rod((s * .28, .78, 0), (s * .26, .78, .42), .028, 'wood2', seg=7) for s in SIDE]
    bowl(m, RAW, .13, .08, 'moss', (-.32, .42, .745)); bowl(m, CLAY, .13, .08, 'stone', (0, .42, .745)); m.push((.3, .42, .745), scale=.5); turned(m, JUG, CLAY, 16, mat='stone'); m.pop(); m.ico(.13, (.52, -.5, .07), RAW, (1.1, 1, .7), jitter=.07, mat='moss'); m.cyl(.1, .12, .15, (-.54, -.48, 0), 'wood3', seg=12); m.cyl(.108, .108, .006, (-.54, -.48, .135), '5f8fae', seg=12); return NG
@model
def pitkiln(m):
    m.ico(.72, (0, 0, -.02), '5a4a38', (1.05, 1.0, .5), sub=3, jitter=.05, flat=-.06, mat='moss'); [m.ico(.14, (S(a) * .74, Co(a) * .72, .06), ST[i % 3], (1.15, .9, .8), (0, 0, -math.degrees(a)), jitter=.08) for i, a in enumerate([j * .4 for j in range(16)])]; m.cyl(.42, .4, .04, (0, 0, .3), '1d1714', seg=20, mat='moss'); [m.log((-.4 + .13 * i, -.3 + .04 * (i % 2), .36), (-.36 + .13 * i, .32, .38), .045, 'bark' if i % 2 else 'bark2', 7) for i in range(7)]; [m.ico(.05, (-.3 + .11 * i, .25 * S(i * 3), .37), 'ember', jitter=.2, glow=.85) for i in range(7)]
    cup(m, CLAY, .11, .18, mat='stone', at=(-.16, -.05, .4)); bowl(m, CLAY, .15, .1, 'stone', (.16, .06, .4)); m.push((.02, .24, .4), (0, 0, 40), .55); turned(m, JUG, CLAYD, 18, mat='stone'); m.pop(); bowl(m, 'cream', .11, .08, 'stone', (.62, -.62, 0)); cup(m, CLAY, .08, .13, mat='stone', at=(.42, -.78, 0)); m.box((.34, .05, .24), (-.6, -.62, .12), 'bark2', (-12, 0, 30), bevel=.01); return NG
def tripod(m, h=1.5, r=.55, c='wood2'):
    for a in (.5, 2.6, 4.7): m.rod((S(a) * r, Co(a) * r, 0), (S(a + PI) * .06, Co(a + PI) * .06, h + .1), .028, c, seg=8)
    [m.cyl(.07, .07, .025, (0, 0, h - .08 + .03 * i), 'rope', seg=10) for i in range(3)]
KET = [(.12, 0), (.24, .05), (.31, .16), (.31, .27), (.27, .34), (.3, .38), (.285, .39), (.255, .34), (.29, .26), (.28, .2)]
@model
def cauldron(m):
    tripod(m); [m.rod((0, 0, z), (0, 0, z - .09), .012, 'irondk', seg=6, mat='metal') for z in (1.4, 1.29, 1.18, 1.07)]; [m.ico(.02, (0, 0, z), 'iron', mat='metal') for z in (1.3, 1.19, 1.08)]; m.push((0, 0, .38)); turned(m, KET, COP, 26); ring(m, .3, .385, .012, 'd68a52', 24, mat='metal'); m.cyl(.27, .27, .01, (0, 0, .29), '9a5a2c', seg=22, mat='plain'); [m.ico(.035, (S(i * 2.4) * .16, Co(i * 2.4) * .16, .3), ['cloud', 'green', 'meat', 'cream'][i % 4], (1, 1, .6), jitter=.1) for i in range(9)]; studs(m, .312, .22, 16, 'e6a56c', .013); p = [(-.3, 0, .36), (-.24, 0, .56), (0, 0, .64), (.24, 0, .56), (.3, 0, .36)]; [m.rod(a, b, .013, COPD, seg=7, mat='metal') for a, b in zip(p, p[1:])]; m.rod((.1, .1, .28), (.26, .2, .56), .014, 'wood3', seg=6); m.pop(); [m.ico(.07, (S(a) * .3, Co(a) * .3, .03), ST[i % 3], jitter=.1) for i, a in enumerate([j * .8 for j in range(8)])]; return NG
@model
def soappot(m):
    [m.ico(.09, (S(a) * .24, Co(a) * .24, .06), ST[i], (1.2, 1, .8), jitter=.08) for i, a in enumerate((.4, 2.5, 4.6))]; m.push((0, 0, .12)); turned(m, [(.2, 0), (.24, .03), (.29, .14), (.3, .26), (.29, .28), (.24, .28), (.24, .2)], SOAP, 22, mat='stone'); [m.box((.12, .09, .05), (s * .32, 0, .22), SOAPD, bevel=.016, mat='stone') for s in SIDE]; ring(m, .3, .2, .008, SOAPD, 22); m.cyl(.245, .245, .01, (0, 0, .215), 'c9a36c', seg=20, mat='plain'); [m.ico(.032, (S(i * 2.4) * .14, Co(i * 2.4) * .14, .225), ['fish2', 'green', 'cloud'][i % 3], (1, 1, .6), jitter=.1) for i in range(7)]; m.rod((.06, .08, .2), (.2, .2, .44), .013, 'wood3', seg=6); m.pop(); return NG
@model
def copperbath(m):
    m.push((0, 0, 0), (0, 0, 0), (1.62, 1, 1)); turned(m, [(.36, 0), (.38, .03), (.4, .22), (.45, .46), (.49, .56), (.5, .58), (.46, .58), (.42, .46), (.37, .2)], COP, 30); m.pop(); m.push((0, 0, .575), (0, 0, 0), (1.62, 1, 1)); [m.rod((Co(a) * .49, S(a) * .49, 0), (Co(a + .21) * .49, S(a + .21) * .49, 0), .02, 'd68a52', seg=7, mat='metal') for a in [i * .2095 for i in range(30)]]; m.pop()
    [m.ico(.016, (Co(a) * .4 * 1.62, S(a) * .405, z), 'e6a56c', sub=0, mat='metal') for z in (.12, .22) for a in [i * PI / 14 for i in range(28)]]; m.box((1.2, .56, .06), (0, 0, .03), 'wooddark', bevel=.02); m.push((0, 0, .46), (0, 0, 0), (1.62, 1, 1)); m.cyl(.415, .415, .01, (0, 0, 0), '8fb9c9', seg=26, mat='plain'); m.pop(); [ear(m, .8, .4, .52, BRO, .018, .09, a) for a in (0, 180)]; m.box((.13, .3, .02), (.1, 0, .6), 'wood3', bevel=.006) if False else None; m.box((.1, 1.08, .025), (-.3, 0, .6), 'wood3', bevel=.008); m.box((.14, .1, .05), (-.3, .1, .635), 'cream', bevel=.015); cup(m, COP, .05, .08, at=(-.3, -.2, .61)); return NG
def flame(m, x, y, z, k=1): m.ico(.024 * k, (x, y, z + .03 * k), 'flame', (1, 1, 1.9), glow=.95); m.ico(.012 * k, (x, y, z + .022 * k), 'fff2c8', (1, 1, 1.6), glow=1)
@model
def claylamp(m): m.push(scale=1.0); turned(m, [(.08, 0), (.09, .012), (.15, .05), (.14, .09), (.1, .1), (.05, .1)], CLAY, 20, mat='stone'); m.rod((0, -.1, .06), (0, -.24, .085), .045, CLAY, r2=.032, seg=9, mat='stone'); ear(m, .11, .04, .1, CLAYD, .014, .08, 90, mat='stone'); ring(m, .12, .092, .006, 'cream', 18); flame(m, 0, -.255, .1, 1.3); m.pop(); return NG
@model
def soaplamp(m):
    m.extrude([(-.3, -.1), (.3, -.1), (.26, .06), (.12, .15), (-.12, .15), (-.26, .06)], .09, (0, .0, .045), SOAP, (-90, 0, 0), bevel=.02, mat='stone') if False else None; m.push((0, .02, 0), scale=(1.35, .8, 1)); turned(m, [(.18, 0), (.2, .02), (.24, .075), (.235, .09), (.2, .09), (.17, .045)], SOAP, 24, mat='stone'); m.cyl(.195, .195, .008, (0, 0, .055), 'e9c988', seg=20, mat='plain'); m.pop(); [m.ico(.025, (-.24 + .06 * i, -.12 - .035 * (1 - ((i - 4) / 4) ** 2), .09), '4a4238', (1.3, .8, .6), jitter=.15, mat='moss') for i in range(9)]; [flame(m, -.21 + .07 * i, -.13 - .03 * (1 - ((i - 3) / 3) ** 2), .1, .85 + .2 * S(i * 2)) for i in range(7)]; [m.ico(.06, (x, y, .02), 'stone2', jitter=.1) for x, y in ((-.24, .14), (.24, .14), (0, -.1))]; return NG
@model
def bronzemirror(m): m.push((0, -.05, 1.55), (90, 0, 0)); m.cyl(.26, .26, .02, (0, 0, -.01), BRO, seg=34, mat='metal'); m.cyl(.215, .215, .008, (0, 0, .008), 'f4e2b0', seg=34, mat='metal'); ring(m, .24, .016, .009, 'ecd392', 32, mat='metal'); studs(m, .24, .02, 20, BROD, .01); m.pop(); m.box((.05, .03, .26), (0, -.05, 1.18), BROD, bevel=.012, mat='metal'); m.ico(.045, (0, -.05, 1.04), BRO, (1, .6, 1), mat='metal'); m.rod((0, -.03, 1.82), (0, -.0, 1.92), .01, 'leather', seg=5); m.ico(.02, (0, -.02, 1.93), 'irondk'); return NG
@model
def bronzebrazier(m):
    for i in range(3): a = i * 2 * PI / 3 + .5; p = [(Co(a) * .36, S(a) * .36, 0), (Co(a) * .24, S(a) * .24, .16), (Co(a) * .26, S(a) * .26, .46), (Co(a) * .34, S(a) * .34, .66)]; [m.rod(u, v, .026, BRO, seg=8, mat='metal') for u, v in zip(p, p[1:])]; m.ico(.045, p[0], BROD, (1.3, 1, .7), mat='metal'); m.ico(.035, p[-1], 'ecd392', mat='metal')
    m.push((0, 0, .48)); turned(m, [(.14, 0), (.28, .05), (.38, .18), (.4, .24), (.37, .24), (.34, .17), (.3, .13)], BRO, 26); ring(m, .4, .24, .014, 'ecd392', 26, mat='metal'); studs(m, .375, .165, 18, 'ecd392', .015); m.cyl(.32, .32, .02, (0, 0, .14), 'coal', seg=18); m.pop(); [m.rod((Co(i * 1.1) * .22, S(i * 1.1) * .22, .66), (-Co(i * 1.1) * .1, -S(i * 1.1) * .1, .84), .042, 'bark', cap='woodend') for i in range(6)]; [m.ico(.045, (S(i * 2.4) * .2, Co(i * 2.4) * .2, .66), 'ember', jitter=.2, glow=.8) for i in range(8)]; return NG
@model
def silvercandle(m):
    turned(m, [(.16, 0), (.165, .02), (.06, .05), (.028, .12), (.03, .3), (.022, .9), (.03, 1.0)], SIL, 20); [m.ico(.042, (0, 0, z), SILD if i % 2 else SIL, (1, 1, .7), mat='metal') for i, z in enumerate((.3, .55, .8, .98))]
    for x, z in ((-.34, 1.2), (-.18, 1.12), (0, 1.26), (.18, 1.12), (.34, 1.2)):
        if x: p = [(0, 0, .92), (x * .6, 0, .84), (x, 0, .96), (x, 0, z)]; [m.rod(a, b, .013, SIL, seg=8, mat='metal') for a, b in zip(p, p[1:])]; [m.ico(.014, q, SIL, mat='metal') for q in p[1:3]]
        else: m.rod((0, 0, 1.0), (0, 0, z), .014, SIL, seg=8, mat='metal')
        m.cyl(.03, .05, .025, (x, 0, z), SIL, seg=14, mat='metal'); m.cyl(.021, .02, .15, (x, 0, z + .025), 'cream', seg=9); flame(m, x, 0, z + .175)
    return NG
def rack(m, z=(1.15, 1.55), w=1.2): [m.box((w, .24, .045), (0, -.14, q), 'wood', bevel=.01) for q in z]; [m.box((.05, .22, .62), (s * (w / 2 - .05), -.13, 1.36), 'wooddark', bevel=.01) for s in SIDE]; m.box((w, .02, .1), (0, -.03, 1.72), 'wood2', bevel=.006)
@model
def cupshelf(m):
    rack(m); [cup(m, CLAY if i % 2 else CLAYD, .06, .11, mat='stone', at=(-.44 + .17 * i, -.14, 1.575)) for i in range(4)]; bowl(m, CLAY, .11, .08, 'stone', (.4, -.14, 1.575)); m.push((-.38, -.14, 1.175), scale=.6); turned(m, JUG, CLAY, 18, mat='stone'); m.pop(); [bowl(m, 'cream' if i % 2 else CLAY, .12, .07, 'stone', (.0, -.14, 1.175 + .045 * i)) for i in range(3)]; m.push((.38, -.14, 1.175), scale=.52); turned(m, JUG, CLAYD, 18, mat='stone'); m.pop(); return NG
@model
def copperrack(m):
    m.box((1.2, .05, .1), (0, -.03, 1.75), 'wooddark', bevel=.01); m.rod((-.56, -.1, 1.7), (.56, -.1, 1.7), .013, 'irondk', seg=7, mat='metal'); [m.rod((s * .56, 0, 1.72), (s * .56, -.1, 1.7), .013, 'irondk', seg=6) for s in SIDE]
    for x, r in ((-.42, .15), (-.08, .12), (.2, .1)): m.rod((x, -.1, 1.7), (x, -.1, 1.6), .007, 'irondk', seg=5); m.rod((x, -.1, 1.62), (x, -.09, 1.42), .013, COPD, seg=7, mat='metal'); m.push((x, -.07, 1.42 - r), (90, 0, 0)); m.cyl(r, r * 1.08, .045, (0, 0, 0), COP, seg=22, mat='metal'); m.cyl(r * .93, r * .93, .004, (0, 0, .045), 'd68a52', seg=22, mat='metal'); m.pop()
    m.rod((.45, -.1, 1.7), (.45, -.1, 1.58), .007, 'irondk', seg=5); m.push((.45, -.1, 1.34)); turned(m, [(r * .38, z * .5) for r, z in KET], COP, 18); p = [(-.11, 0, .18), (0, 0, .27), (.11, 0, .18)]; [m.rod(a, b, .008, COPD, seg=5, mat='metal') for a, b in zip(p, p[1:])]; m.pop(); return NG
@model
def silvershelf(m): rack(m, w=1.0); [(m.push((-.34 + .34 * i, -.14, 1.575), scale=.62), REG['i_silvercup'](m), m.pop()) for i in range(3)]; m.push((-.24, -.08, 1.29), (76, 0, 0), .5); REG['i_silverbowl'](m); m.pop(); m.push((.0, -.14, 1.175), scale=.5); turned(m, JUG, SIL, 20); ear(m, .1, .2, .39, SILD, .016, .12); m.pop(); m.push((.26, -.08, 1.29), (76, 0, 0), .5); REG['i_silverbowl'](m); m.pop(); return NG
@model
def crock(m): turned(m, [(.24, 0), (.26, .02), (.32, .2), (.33, .42), (.28, .56), (.24, .6), (.26, .64), (.24, .64), (.22, .6), (.25, .5)], CLAY, 24, mat='stone'); [ring(m, r, z, .009, 'cream', 24) for r, z in ((.333, .4), (.326, .3))]; [m.rod((Co(a) * .335, S(a) * .335, .315), (Co(a + .13) * .336, S(a + .13) * .336, .385), .007, 'cream', seg=4) for a in [i * PI / 12 for i in range(24)]]; m.cyl(.26, .25, .035, (0, 0, .635), 'wood3', seg=20); m.ico(.04, (0, 0, .69), 'wood2'); [ear(m, .29, .42, .52, CLAYD, .018, .07, a, 'stone') for a in (0, 180)]; return NG
@model
def vase(m):
    turned(m, [(.1, 0), (.11, .015), (.17, .16), (.16, .28), (.08, .4), (.075, .46), (.1, .5), (.08, .5), (.055, .46), (.06, .4)], CLAYD, 22, mat='stone'); [ring(m, r, z, .006, 'cream', 22) for r, z in ((.172, .18), (.168, .24))]; spirals(m, .172, .21, 14, 'cream', .011)
    for i in range(9): a = i * 2.4; q = (S(a) * (.1 + .02 * (i % 3)), Co(a) * (.1 + .02 * (i % 3)), .82 + .07 * S(i * 2)); m.rod((S(a) * .02, Co(a) * .02, .44), q, .005, 'straw', seg=4); [m.ico(.016, (q[0] + .02 * S(j * 2), q[1] + .02 * Co(j * 2), q[2] + .03 * j - .04), ['berry', 'c9b4e4', 'cream'][i % 3], sub=0) for j in range(4)]
    return NG
@model
def laidtable(m):
    REG['longtable'](m) if False else None; [m.box((2.4, .215, .07), (0, -.325 + .217 * i, .74), ['wood', 'wood3', 'plank', 'wood'][i], bevel=.012, vary=.08) for i in range(4)]
    for s in (-.95, 0, .95): m.box((.12, .74, .08), (s, 0, .67), 'wooddark', bevel=.012); [m.box((.1, .13, .66), (s, q * .23, .34), 'wood2', (q * 10, 0, 0)) for q in SIDE]
    m.box((2.0, .07, .09), (0, 0, .28), 'wooddark'); m.box((2.1, .3, .012), (0, 0, .782), 'red2', bevel=.002, mat='weave'); [m.box((.05, .31, .014), (x, 0, .783), 'cream', mat='weave') for x in (-.98, -.9, .9, .98)]
    for x in (-.8, -.27, .27, .8):
        for q in SIDE: bowl(m, COP if (x > 0) == (q > 0) else CLAY, .1, .065, 'metal' if (x > 0) == (q > 0) else 'stone', (x, q * .27, .778)); cup(m, CLAY if (x > 0) == (q > 0) else COP, .042, .085, mat='stone' if (x > 0) == (q > 0) else 'metal', at=(x + .16, q * .24, .778))
    m.push((0, 0, .785), scale=.34); REG['silvercandle'](m); m.pop(); m.push((-.52, 0, .785), scale=.62); turned(m, JUG, COP, 20); ear(m, .1, .2, .39, COPD, .016, .12); m.pop(); bowl(m, SIL, .16, .09, at=(.52, 0, .785)); [m.ico(.045, (.52 + S(i * 2.4) * .07, Co(i * 2.4) * .07, .87 + .02 * (i % 2)), ['red', 'c98f4e', 'berry'][i % 3], jitter=.03) for i in range(6)]; return NG
@model
def sunchariot(m):
    m.box((1.15, .3, .08), (0, 0, .3), 'wooddark', bevel=.02)
    for x in (-.45, -.05, .42):
        for s in SIDE: m.push((x, s * .2, .19), (90, 0, 0)); ring(m, .17, 0, .016, BRO, 22, mat='metal'); [m.rod((0, 0, 0), (Co(a) * .17, S(a) * .17, 0), .01, 'd4b060', seg=6, mat='metal') for a in (0, PI / 2, PI, 3 * PI / 2)]; m.ico(.03, (0, 0, 0), BROD, mat='metal'); m.pop()
    m.push((.24, 0, .78), (90, 0, 0)); m.cyl(.36, .36, .03, (0, 0, -.015), GOL, seg=36, mat='metal'); [ring(m, r, z * .02, .009, 'ffe08a' if i % 2 else 'c08a2a', 30, mat='metal') for z in SIDE for i, r in enumerate((.35, .27, .18, .09))]; [studs(m, r, z * .02, n, 'fff0b0', .014) for z in SIDE for r, n in ((.31, 24), (.225, 16), (.135, 10))]; m.ico(.04, (0, 0, .015), 'fff0b0', (1, 1, .6), mat='metal'); m.pop(); m.rod((.24, 0, .34), (.24, 0, .44), .02, BRO, seg=8, mat='metal')
    m.push((-.42, 0, .34)); [m.rod((x, y, 0), (x + .02, y, .26), .024, BRO, r2=.034, seg=8, mat='metal') for x in (-.13, .14) for y in (-.05, .05)]; m.ico(.1, (0, 0, .34), 'd4b060', (1.9, .85, .85), mat='metal'); m.rod((-.13, 0, .38), (-.25, 0, .6), .065, BRO, r2=.042, seg=10, mat='metal'); m.rod((-.24, 0, .6), (-.38, 0, .52), .045, 'd4b060', r2=.03, seg=9, mat='metal'); [m.rod((-.24, s * .025, .63), (-.23, s * .035, .7), .014, BRO, r2=.003, seg=6, mat='metal') for s in SIDE]; [m.box((.03, .02, .06), (-.13 - .03 * i, 0, .5 + .05 * i), BROD, (0, -25, 0), bevel=.005, mat='metal') for i in range(4)]; m.rod((.18, 0, .36), (.27, 0, .2), .018, BROD, r2=.008, seg=6, mat='metal'); m.pop(); m.rod((-.68, 0, .86), (-.02, 0, .82), .007, GOL, seg=5, mat='metal'); return NG
@model
def lurwall(m): _plaque(m); [(m.push((s * .06, -.1, 1.36), (12, 0, 0), (s * .82, .82, .82)), REG['i_bronzelur'](m), m.pop()) for s in SIDE]; return NG
@model
def petroglyph(m):
    m.hard = 34; m.ico(.72, (0, .1, .55), 'stone2', (.95, .4, 1.25), jitter=.06, flat=-.62); m.ico(.24, (.55, .02, .06), 'stone', jitter=.12); m.ico(.2, (-.56, .0, .05), 'stone3', jitter=.12); R_ = 'c23a24'; y = -.2; f = lambda x, z: (x, y + .1 * (x * x) + .05 * (z - .75) ** 2 - .012, z); L = lambda *p: [m.rod(f(*a), f(*b), .014, R_, seg=5, mat='paint') for a, b in zip(p, p[1:])]
    L((-.36, .62), (-.28, .52), (.22, .52), (.32, .64)); L((-.3, .6), (.26, .6)); [L((-.22 + .1 * i, .6), (-.22 + .1 * i, .71)) for i in range(5)]; L((.32, .64), (.38, .74), (.34, .78)); L((-.36, .62), (-.42, .72)); [L(*[(-.18 + S(a) * r, 1.02 + Co(a) * r) for a in [i * PI / 6 for i in range(13)]]) for r in (.1,)]; L((-.28, 1.02), (-.08, 1.02)); L((-.18, .92), (-.18, 1.12)); L((.1, .94), (.3, .94), (.34, 1.04)); [L((x, .94), (x, .84)) for x in (.12, .17, .25, .3)]; L((.34, 1.04), (.42, 1.02)); L((.34, 1.04), (.3, 1.14)); L((.35, 1.04), (.4, 1.15)); return NG
@model
def soapfigure(m): m.box((.4, .28, .06), (0, 0, .03), SOAPD, bevel=.02, mat='stone'); m.push((0, 0, .06)); m.ico(.15, (.02, 0, .17), SOAP, (1.35, .85, .9), mat='stone'); m.ico(.1, (.06, 0, .27), SOAP, (1.2, .8, .7), mat='stone'); m.ico(.085, (-.2, 0, .2), SOAP, (1.1, .9, .9), mat='stone'); m.rod((-.24, 0, .19), (-.33, 0, .165), .042, SOAP, r2=.03, seg=9, mat='stone'); [m.ico(.025, (-.18, s * .06, .255), SOAPD, mat='stone') for s in SIDE]; [m.rod((x, s * .075, .12), (x - .02, s * .08, 0), .05, SOAP, r2=.045, seg=9, mat='stone') for x in (-.1, .13) for s in SIDE]; m.pop(); return NG
@model
def suncatcher(m):
    m.rod((-.3, -.12, 1.95), (.3, -.12, 1.95), .012, SIL, seg=7, mat='metal'); [m.rod((s * .28, 0, 1.97), (s * .28, -.12, 1.95), .01, 'irondk', seg=5) for s in SIDE]
    for i in range(7): x = -.27 + .09 * i; L = .28 + .2 * S(i * PI / 6); m.rod((x, -.12, 1.95), (x, -.12, 1.95 - L), .003, 'cream', seg=3); c = [QUA, 'c9b4e4', QUA, 'ffd9a0', QUA, 'a8d8e8', QUA][i]; m.push((x, -.12, 1.95 - L - .05)); m.rod((0, 0, 0), (0, 0, .06), .024, c, r2=.002, seg=6, mat='plain', glow=.45); m.rod((0, 0, 0), (0, 0, -.09), .024, c, r2=.002, seg=6, mat='plain', glow=.45); m.pop(); m.ico(.012, (x, -.12, 1.95 - L * .5), GAR if i % 2 else SIL, glow=.2 if i % 2 else 0)
    return NG
@model
def vane_post(m): m.rod((0, 0, -.2), (0, 0, 2.7), .055, 'wood2', r2=.04, seg=10); [m.cyl(.065, .065, .03, (0, 0, z), 'rope', seg=10) for z in (.9, .94)]; m.cyl(.05, .05, .05, (0, 0, 2.66), BROD, seg=12, mat='metal'); m.rod((0, 0, 2.7), (0, 0, 3.35), .014, BRO, seg=8, mat='metal'); m.ico(.035, (0, 0, 3.37), GOL, mat='metal'); [m.ico(.12, (S(a) * .17, Co(a) * .17, .03), ST[i % 3], jitter=.1) for i, a in enumerate([j * 1.05 for j in range(6)])]; return NG
@model
def vane_flag(m):
    p = [(.03, .02), (.62, .2), (.6, .3), (.5, .36), (.52, .46), (.03, .5)]; m.extrude(p, .014, (0, 0, 2.78), GOL, bevel=.003, mat='metal'); m.rod((.03, 0, 3.28), (.55, 0, 3.24), .012, 'ffe08a', seg=6, mat='metal'); q = [(.1, .16), (.24, .3), (.18, .4), (.34, .38), (.46, .27), (.36, .2), (.26, .22)]; [m.rod((a[0], s * .012, 2.78 + a[1]), (b[0], s * .012, 2.78 + b[1]), .012, 'a5653a', seg=5, mat='metal') for s in SIDE for a, b in zip(q, q[1:])]; m.ico(.05, (.56, 0, 3.3), 'ffe08a', (1.4, .5, .9), mat='metal'); [m.rod((.1 + .09 * i, 0, 2.8 + .027 * i), (.12 + .09 * i, 0, 2.66 + .027 * i), .005, 'ffe08a', seg=4, mat='metal') for i in range(6)]; return NG
@model
def weathervane(m): vane_post(m); vane_flag(m); return NG
