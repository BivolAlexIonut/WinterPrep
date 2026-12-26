"""Those who are nearly people: the bosses that stand on two legs. Sculpted on the human skeleton, so every move fits them."""
import math
from lib import *
from sculpt import Sculpt
S, Co, PI = math.sin, math.cos, math.pi; SIDES = (('L', 1), ('R', -1))
def _ring(m, r, ry, z, w, c, n=16, y0=.005, **kw): p = [(S(i * 2 * PI / n) * r, Co(i * 2 * PI / n) * ry + y0, z) for i in range(n + 1)]; [m.rod(a, b, w, c, seg=6, **kw) for a, b in zip(p, p[1:])]
def _eyes(m, c, y=-.158, z=1.535, x=.064, r=.026): m.bone = 'head'; [m.ico(r, (s * x, y, z), c, (1.15, .6, .85), glow=.96, vary=0) for _, s in SIDES]
def _skull(s, c='bone', c2='3a352f', k=1.0):
    q = dict(mat='plain'); s.bone = 'head'; s.ell((0, .01, 1.56), (.15 * k, .165 * k, .155 * k), c, **q); s.ell((0, -.05, 1.45), (.098 * k, .1, .075), c, **q); s.ell((0, -.085, 1.385), (.074 * k, .066, .034), c, k=.02, **q); s.cap((-.05, -.145, 1.418), (.05, -.145, 1.418), .012, .012, c2, k=.012, sub=True)
    for _, x in SIDES: s.ell((x * .064, -.158, 1.535), (.042, .05, .04), c2, k=.018, sub=True); s.cap((x * .03, -.16, 1.592), (x * .115, -.128, 1.6), .018, .014, c, k=.02, **q); s.ell((x * .098, -.095, 1.482), (.035, .045, .026), c, k=.03, **q)
    s.ell((0, -.168, 1.478), (.02, .03, .03), c2, k=.012, sub=True); s.cap((0, .02, 1.42), (0, .02, 1.24), .05, .062, c, 'spine', k=.03, **q)
def _limbs(s, c, ra=.058, rf=.05, rl=.07, rs=.055, **q):
    for n, x in SIDES: s.cap((x * .23, 0, 1.19), (x * .287, 0, .97), ra * 1.25, ra, c, 'arm' + n, k=.03, **q); s.cap((x * .288, 0, .96), (x * .309, -.004, .75), ra, rf, c, 'fore' + n, k=.03, **q); s.ell((x * .314, -.008, .69), (.044, .052, .064), c, 'hand' + n, k=.02, **q); [s.cap((x * .314 + (i - 1) * .026, -.02, .66), (x * .312 + (i - 1) * .026, -.035, .6), .015, .01, c, 'hand' + n, k=.01, **q) for i in range(3)]; s.cap((x * .1, .005, .76), (x * .112, 0, .42), rl * 1.2, rl, c, 'leg' + n, k=.04, **q); s.cap((x * .113, 0, .41), (x * .117, .012, .1), rl, rs, c, 'shin' + n, k=.03, **q); s.ell((x * .12, -.05, .05), (.055, .115, .05), c, 'shin' + n, k=.03, **q)
def _cape(s, c, c2=None, z1=.42, w=.24, k=.05, **q):
    s.cap((-.14, .13, 1.22), (.14, .13, 1.22), .07, .07, c2 or c, 'spine', k=k, **q)
    for i in range(7): x = (i - 3) / 3; s.cap((x * .15, .15, 1.16), (x * w, .23 + .03 * Co(i * 2.2), z1 + .06 * S(i * 1.9)), .055, .045 + .008 * (i % 2), c, 'spine', k=.045, **q)
def _shards(m, pts, c='ice', glow=.3, bone=None):
    for (x, y, z), (dx, dy, dz), L, r in pts: 
        if bone: m.bone = bone
        d = Vector((dx, dy, dz)).normalized(); a = Vector((x, y, z)); m.rod(a, a + d * L, r, c, r2=.004, seg=6, glow=glow)

def draug(m):
    """the drowned captain: sodden coat, weed for a beard, barnacles"""
    import chars as c
    s = Sculpt(.045); s.mat = 'skin'; q = dict(rough=.006, freq=16, ts=1.6); s.ell((0, 0, 1.12), (.17, .13, .18), '6f8a7e', 'spine', **q); _limbs(s, '6f8a7e', .052, .045, .07, .055, **q); s.into(m, 2600, .015, .03); k = Sculpt(.03); _skull(k, '8fa89a', '18221f'); k.into(m, 1900, .0125, .012); _eyes(m, '7af0d0')
    c.coat_(m, '24384a', None, None, z0=.5, w=1.06, belt='leather2', mat='weave', fl=1.2, rough=.02, ts=1.6, tris=2600); c.boots_(m, 'leather2', '2f4038', .3)
    m.bone = 'spine'; [m.ico(.016, (x * .055, -.158, z), 'gold') for x in (-1, 1) for z in (.98, 1.05, 1.12, 1.19)]
    w = Sculpt(.02); w.mat = 'moss'; w.bone = 'head'; [w.cap((S(a) * .1, -Co(a) * .1 - .03, 1.41), (S(a) * .13 + .015 * S(i * 3), -Co(a) * .13 - .05, 1.16 + .05 * S(i * 2.1)), .026, .009, '3f5a34' if i % 3 else '59702f', k=.014, ts=2.4) for i, a in enumerate([-1.25 + .23 * i for i in range(12)])]; w.into(m, 1500, .0125, .01)
    h = Sculpt(.03); h.bone = 'head'; h.mat = 'weave'; h.ell((0, .01, 1.665), (.185, .19, .07), '1d2c3b'); h.ell((0, .02, 1.72), (.15, .15, .06), '1d2c3b'); h.ell((0, -.16, 1.65), (.11, .08, .018), 'black', k=.012, mat='leather'); h.box((0, 0, 1.56), (.6, .6, .14), 'black', k=.01, sub=True); h.into(m, 1000, .014, .01); m.bone = 'head'; _ring(m, .188, .192, 1.655, .012, 'gold', y0=.01); m.ico(.028, (0, -.188, 1.69), 'gold', (1, .5, 1))
    for i in range(16):
        a = i * 2.4; z = .62 + .042 * i; m.bone = 'hips' if z < .85 else 'spine'; m.ico(.022 + .01 * S(i), (S(a) * .2, Co(a) * .165, z), 'cream' if i % 2 else 'stone3', (1, 1, .7), jitter=.1)
    for i in range(9): a = 1 + i * .55; m.bone = 'spine'; m.rod((S(a) * .2, Co(a) * .16, 1.2 - .02 * i), (S(a) * .23, Co(a) * .2, .82 - .03 * (i % 3)), .012, '4b6a3a', r2=.004, seg=5, mat='moss')

def haugbui(m):
    """the jarl who would not lie down"""
    import chars as c
    s = Sculpt(.03); q = dict(mat='plain'); [s.cap((S(a) * .13, Co(a) * .1, z), (S(a + .5) * .135, Co(a + .5) * .105, z - .012), .017, .017, 'bone', 'spine', k=.012, **q) for z in (.98, 1.04, 1.1, 1.16) for a in [i * .5 for i in range(13)]]; s.cap((0, .07, .8), (0, .07, 1.24), .034, .034, 'bone', 'spine', **q); s.ell((0, .01, .8), (.13, .09, .07), 'bone', 'hips', **q); _limbs(s, 'd8cdb2', .032, .028, .04, .032, **q); s.into(m, 3800, .012, .02)
    k = Sculpt(.03); _skull(k, 'd8cdb2', '1c1a18'); k.into(m, 1900, .0125, .012); _eyes(m, '9ab8ff'); c.coat_(m, '3f4a58', None, None, z0=.56, w=1.12, belt='leather2', mat='metal', fl=1.12, rough=.004, ts=3, sl=.6, tris=2400); f = Sculpt(.03); f.mat = 'fur'; f.bone = 'spine'; [f.ell((S(a) * .2, Co(a) * .13 + .02, 1.24), (.075, .07, .06), 'furdk' if i % 2 else '5a4a3c', rough=.014, freq=24, ts=2.2) for i, a in enumerate([i * .7 for i in range(9)])]; _cape(f, '3a2226', None, .36, .26, rough=.012, freq=14, ts=1.8); f.into(m, 2800, .0165, .03)
    m.bone = 'head'; _ring(m, .165, .178, 1.64, .02, 'c9d2dc', mat='metal'); [m.rod((S(a) * .165, Co(a) * .178 + .005, 1.64), (S(a) * .178, Co(a) * .192 + .005, 1.76 + .03 * (i % 2)), .017, 'c9d2dc', r2=.005, seg=6, mat='metal') for i, a in enumerate([i * PI / 5 for i in range(10)])]; m.ico(.024, (0, -.19, 1.65), '7aa0ff', glow=.8)
    b = Sculpt(.02); b.bone = 'head'; b.mat = 'fur'; [b.cap((S(a) * .085, -Co(a) * .09 - .03, 1.385), (S(a) * .07, -Co(a) * .12 - .05, 1.1 + .06 * abs(a)), .024, .007, 'c8c4ba', k=.012, ts=2.4) for a in [-.9 + .2 * i for i in range(10)]]; b.into(m, 1000, .012, .01); [(setattr(m, 'bone', 'arm' + n), m.ico(.1, (x * .25, 0, 1.22), '56616f', (1, 1, .7), mat='metal'), m.rod((x * .27, 0, 1.26), (x * .33, 0, 1.38), .026, 'steel', r2=.004, seg=6)) for n, x in SIDES]; [(setattr(m, 'bone', 'shin' + n), m.cyl(.058, .066, .22, (x * .117, .008, .16), '56616f', seg=10, mat='metal')) for n, x in SIDES]

def huldra(m):
    """lovely from the front; hollow as an old tree behind"""
    import chars as c
    c.head_(m, 'skin', '8a5a2c', .8, iris='4fb06a', jw=.86, chin=.8, neck=.85); s = Sculpt(.05); s.mat = 'weave'; q = dict(ts=1.4, rough=.006, freq=11); G = '3f6b45'; s.ell((0, -.01, 1.12), (.165, .125, .17), G, 'spine', **q); s.ell((0, 0, .93), (.125, .105, .1), G, 'spine', **q)
    for z0, z1, r0, r1 in ((.9, .55, .13, .23), (.55, .1, .23, .33)): s.cap((0, .01, z0), (0, .02, z1), r0, r1, G, 'hips', k=.05, **q)
    s.box((0, 0, -.06), (1.2, 1.2, .24), G, 'hips', k=.03, sub=True); s.ell((0, .2, 1.1), (.09, .12, .17), '241a12', 'spine', k=.02, sub=True); s.into(m, 4600, .0165, .05); a = Sculpt(.04); a.mat = 'skin'
    for n, x in SIDES: a.cap((x * .185, 0, 1.2), (x * .285, 0, .97), .055, .042, 'skin', 'arm' + n); a.cap((x * .287, 0, .96), (x * .309, -.004, .76), .042, .034, 'skin', 'fore' + n); a.ell((x * .314, -.008, .69), (.032, .04, .055), 'skin', 'hand' + n)
    a.into(m, 1300, .0125, .02); h = Sculpt(.035); h.bone = 'head'; h.mat = 'fur'; H = 'd9a441'; h.ell((0, .03, 1.6), (.172, .175, .14), H, ts=2.4); h.box((0, -.17, 1.5), (.22, .16, .24), H, k=.03, sub=True)
    for i in range(11): t = -1.9 + .38 * i; h.cap((S(t) * .15, Co(t) * .15 + .02, 1.56), (S(t) * .2, abs(Co(t)) * .2 + .05, .9 + .07 * S(i * 2.3)), .05, .02, H, 'spine' if abs(t) < 1.6 else 'head', k=.03, ts=2.4)
    h.into(m, 2600, .0145, .02); m.bone = 'head'; [(m.ico(.028, (S(t) * .172, -Co(t) * .165 + .02, 1.665), col, (1, .6, 1)), m.ico(.012, (S(t) * .185, -Co(t) * .18 + .02, 1.665), 'yellow')) for t, col in ((-1.2, 'white'), (-.6, 'berry'), (0, 'white'), (.6, 'berry'), (1.2, 'white'))]; m.bone = 'spine'
    for i in range(7): t = -.9 + .3 * i; m.rod((S(t) * .09, .1, 1.24 - .02 * i), (S(t) * .11, .13, .96), .012, 'bark', seg=5)
    m.bone = 'hips'; p = [(0, .2, .78), (.03, .36, .6), (.1, .42, .36), (.06, .5, .2)]; [m.rod(u, v, .02, 'fur', seg=7) for u, v in zip(p, p[1:])]; m.ico(.06, (.05, .53, .15), 'furdk', (1, 1, 1.4), jitter=.15, mat='fur')

def fossegrim(m):
    """he plays under the waterfall"""
    import chars as c
    sk = '7fb0b8'; c.head_(m, sk, 'white', 1.1, blush=sk, lip='4a7a84', iris='d8fbff', chin=1.2); s = Sculpt(.05); s.mat = 'skin'; q = dict(ts=1.6, rough=.004, freq=14); s.ell((0, 0, 1.1), (.185, .135, .19), sk, 'spine', **q); s.ell((0, 0, .92), (.15, .12, .12), sk, 'spine', **q); _limbs(s, sk, .06, .05, .08, .06, **q); s.into(m, 3000, .015, .03)
    w = Sculpt(.03); w.mat = 'moss'; [w.cap((S(t) * .16, Co(t) * .125, .9), (S(t) * .22, Co(t) * .18, .5 + .07 * S(i * 2.7)), .04, .018, '2f5a55' if i % 2 else '3f6f5a', 'hips', k=.022, ts=2) for i, t in enumerate([i * .42 for i in range(15)])]; w.into(m, 2000, .0145, .03); h = Sculpt(.03); h.bone = 'head'; h.mat = 'fur'; W = 'dff4f8'; h.ell((0, .03, 1.62), (.165, .165, .12), W, ts=2.4); h.box((0, -.17, 1.52), (.26, .16, .2), W, k=.03, sub=True)
    for i in range(13): t = -2.2 + .37 * i; h.cap((S(t) * .14, Co(t) * .14 + .02, 1.6), (S(t) * .2 + .03 * S(i * 3), Co(t) * .17 + .07, 1.08 + .08 * S(i * 1.7)), .04, .012, W, 'head', k=.025, ts=2.4)
    [h.cap((S(t) * .085, -Co(t) * .09 - .035, 1.4), (S(t) * .11 + .02 * S(i * 2), -Co(t) * .15 - .05, 1.02 + .05 * S(i * 1.3)), .034, .008, W, 'head', k=.018, ts=2.4) for i, t in enumerate([-1.1 + .22 * i for i in range(11)])]; h.into(m, 3000, .013, .012); _eyes(m, 'd8fbff', -.17, r=.018); m.bone = 'spine'; [m.ico(.016, (S(i * 2.4) * .19, Co(i * 2.4) * .14, .95 + .025 * i), 'ice', glow=.5) for i in range(10)]
    m.bone = 'head'; _ring(m, .17, .172, 1.66, .012, '3f6f5a', y0=.02, mat='moss'); [m.rod((S(t) * .17, Co(t) * .17 + .02, 1.66), (S(t) * .22, Co(t) * .22 + .02, 1.78), .014, '59805a', r2=.003, seg=5, mat='leaf') for t in [i * .7 for i in range(9)]]

def _giant(m, sk, dark, crack, glow, belly=1.0):
    s = Sculpt(.07); s.mat = 'cliff'; q = dict(rough=.012, freq=9, ts=1.3); s.ell((0, .01, 1.12), (.27, .2, .22), sk, 'spine', **q); s.ell((0, -.03, .93), (.235 * belly, .2 * belly, .18), sk, 'spine', **q); s.ell((0, .06, 1.27), (.22, .15, .12), sk, 'spine', **q); s.ell((0, .01, .8), (.21, .17, .13), dark, 'hips', **q)
    for n, x in SIDES: s.ell((x * .26, .01, 1.22), (.125, .12, .115), sk, 'arm' + n, **q); s.cap((x * .265, 0, 1.17), (x * .295, 0, .98), .098, .088, sk, 'arm' + n, **q); s.cap((x * .295, 0, .96), (x * .318, -.004, .76), .09, .1, sk, 'fore' + n, **q); s.ell((x * .32, -.01, .68), (.075, .08, .085), dark, 'hand' + n, k=.03, **q); [s.cap((x * .32 + (i - 1) * .045, -.045, .65), (x * .315 + (i - 1) * .04, -.07, .59), .027, .02, dark, 'hand' + n, k=.012, **q) for i in range(3)]; s.cap((x * .115, .005, .76), (x * .12, 0, .44), .13, .105, dark, 'leg' + n, **q); s.cap((x * .12, 0, .42), (x * .122, .012, .12), .1, .1, sk, 'shin' + n, **q); s.ell((x * .125, -.055, .055), (.09, .15, .06), dark, 'shin' + n, k=.03, **q)
    s.ell((0, -.05, 1.5), (.14, .15, .15), sk, 'head', k=.05, **q); s.ell((0, -.13, 1.42), (.11, .08, .07), sk, 'head', k=.04, **q); s.cap((-.11, -.175, 1.565), (.11, -.175, 1.565), .036, .036, dark, 'head', k=.025, **q); s.ell((0, -.2, 1.49), (.036, .045, .04), sk, 'head', k=.02, **q); [s.ell((x * .06, -.185, 1.525), (.032, .035, .022), dark, 'head', k=.012, sub=True) for _, x in SIDES]; s.into(m, 7600, .0185, .035); _eyes(m, glow, -.178, 1.523, .058, .022)
    for i in range(18):
        a = i * 2.4; z = .72 + .036 * i; m.bone = 'hips' if z < .84 else 'spine'; r = .235 if z < 1 else .262; x, y = S(a) * r, Co(a) * r * .76; m.rod((x, y, z), (x * .96 + .03 * S(i * 3), y * .97, z + .07), .011, crack, r2=.004, seg=5, glow=.85) if crack else None
def jotun(m):
    """what is left of the ice"""
    _giant(m, '8fb4cc', '5f86a4', None, 'd8fbff'); b = Sculpt(.025); b.bone = 'head'; b.mat = 'snow'; [b.cap((S(t) * .1, -Co(t) * .1 - .06, 1.42), (S(t) * .12, -Co(t) * .16 - .08, 1.02 + .1 * abs(t) + .04 * S(i * 2)), .04, .01, 'snow', k=.018, ts=2) for i, t in enumerate([-1.3 + .2 * i for i in range(14)])]; b.ell((0, .0, 1.61), (.145, .15, .07), 'snow', ts=2, rough=.01, freq=20); b.into(m, 1900, .0135, .012)
    _shards(m, [((S(a) * .12, Co(a) * .12 - .02, 1.6), (S(a) * .5, Co(a) * .5, 1), .2 + .07 * (i % 2), .034) for i, a in enumerate([i * PI / 5 for i in range(10)])], bone='head'); [_shards(m, [((x * (.22 + .045 * i), .03, 1.29 - .02 * i), (x * (.3 + .25 * i), .15, 1), .22 - .03 * i, .044) for i in range(4)], bone='arm' + n) for n, x in SIDES]; _shards(m, [((.05 * (i % 2) - .025, .19 - .01 * i, 1.28 - .09 * i), (0, 1, .5), .17 - .02 * i, .036) for i in range(5)], bone='spine'); [_shards(m, [((x * .34, .03 * (i - 1), .92 - .06 * i), (x, .3 * (i - 1), .3), .1, .024) for i in range(3)], bone='fore' + n) for n, x in SIDES]
    f = Sculpt(.03); f.mat = 'fur'; [f.cap((S(t) * .2, Co(t) * .16, .82), (S(t) * .23, Co(t) * .19, .58 + .04 * S(i * 2)), .05, .03, 'white' if i % 2 else 'furlt', 'hips', k=.025, rough=.012, freq=24, ts=2.2) for i, t in enumerate([i * .45 for i in range(14)])]; f.into(m, 1700, .0165, .03)
def eldjotun(m):
    """charcoal outside, furnace inside"""
    _giant(m, '2c2624', '1b1817', 'ff7a2e', 'ffd070', .95); h = m; m.bone = 'head'; [m.rod((S(a) * .09, Co(a) * .1 - .02, 1.6), (S(a) * .12 + .04 * S(i * 2.2), Co(a) * .12 + .06, 1.76 + .09 * S(i * 1.7) ** 2), .046, 'flame2' if i % 2 else 'flame', r2=.006, seg=6, glow=.95) for i, a in enumerate([i * .57 for i in range(11)])]; [m.rod((S(t) * .09, -Co(t) * .1 - .07, 1.41), (S(t) * .11, -Co(t) * .15 - .09, 1.18 + .06 * abs(t)), .034, 'ember' if i % 2 else 'flame2', r2=.005, seg=6, glow=.92) for i, t in enumerate([-1.1 + .275 * i for i in range(9)])]
    for n, x in SIDES: m.bone = 'head'; p = [(x * .11, -.04, 1.6), (x * .22, -.02, 1.68), (x * .25, -.08, 1.82)]; [m.rod(a, b, .042 - .014 * i, 'coal', r2=.03 - .014 * i, seg=8) for i, (a, b) in enumerate(zip(p, p[1:]))]; m.bone = 'fore' + n; m.cyl(.112, .108, .1, (x * .312, -.004, .8), 'irondk', seg=12); m.cyl(.114, .114, .016, (x * .311, -.004, .84), 'ember', seg=12, glow=.8); m.bone = 'arm' + n; m.ico(.14, (x * .27, 0, 1.27), 'irondk', (1, 1, .6), jitter=.06, mat='metal')
    f = Sculpt(.03); f.mat = 'leather'; [f.cap((S(t) * .2, Co(t) * .165, .83), (S(t) * .23, Co(t) * .19, .56 + .04 * S(i * 2)), .045, .03, '3a2a22', 'hips', k=.02, ts=2) for i, t in enumerate([i * .45 for i in range(14)])]; f.into(m, 1500, .0165, .03); m.bone = 'hips'; _ring(m, .222, .185, .84, .026, 'gold'); m.ico(.05, (0, -.19, .84), 'ember', glow=.85)

def skadi(m):
    """white furs, black bow, no hurry at all"""
    import chars as c
    c.head_(m, 'e8d9d4', 'dfe8f2', .85, iris='9fd0f0', jw=.88, chin=.9, neck=.85, blush='e6c4c0'); c.legs_(m, 'c8d2de', mat='leather'); c.boots_(m, 'white', 'snow', .32); c.coat_(m, 'dfe6ee', 'snow', 'snow', z0=.56, w=.96, belt='navy', mat='leather', fl=1.14, collar='snow'); c.hands_(m, 'navy', 'snow', 'leather', cm='fur', r=.95); f = Sculpt(.035); f.mat = 'fur'; _cape(f, 'white', 'snow', .3, .25, rough=.014, freq=22, ts=2.2); f.into(m, 2600, .0165, .03)
    h = Sculpt(.03); h.bone = 'head'; h.mat = 'fur'; H = 'e8eef6'; h.ell((0, .03, 1.61), (.168, .17, .13), H, ts=2.4); h.box((0, -.17, 1.51), (.23, .16, .22), H, k=.03, sub=True); [h.cap((x * .12, -.04, 1.5), (x * .15, -.1, 1.02), .04, .022, H, 'head', k=.02, ts=2.4) for _, x in SIDES]; [h.cap((S(t) * .13, .1, 1.56), (S(t) * .12, .17, 1.05), .05, .02, H, 'head', k=.03, ts=2.4) for t in (-1, -.5, 0, .5, 1)]; h.into(m, 2200, .0135, .012); m.bone = 'head'; _ring(m, .172, .175, 1.625, .011, 'c9d8ea', y0=.02, mat='metal'); m.ico(.03, (0, -.165, 1.64), 'ice', (1, .6, 1.3), glow=.85)
    for x in (-1, 1): p = [(x * .13, .03, 1.68), (x * .2, .07, 1.82), (x * .17, .02, 1.96)]; [m.rod(a, b, .02 - .006 * i, 'bone', r2=.014 - .006 * i, seg=7) for i, (a, b) in enumerate(zip(p, p[1:]))]; m.rod(p[1], (x * .29, .0, 1.88), .012, 'bone', r2=.003, seg=6)
    m.bone = 'pack' if False else 'spine'; m.cyl(.06, .055, .42, (.1, .24, .86), 'navy', (0, 16, 0), seg=10, mat='leather'); [m.rod((.2 + .02 * i, .235 + .012 * (i % 2), 1.24), (.225 + .02 * i, .235, 1.36), .008, 'white', seg=5) for i in range(4)]

def vinterkonge(m):
    """the man on the chair of ice"""
    import chars as c
    sk = 'a9c4dc'; c.head_(m, sk, 'snow', 1.15, blush=sk, lip='6f8ea8', iris='ffffff', chin=1.15); _eyes(m, 'c8f4ff', -.172, r=.02); c.legs_(m, '32485f', mat='metal'); c.boots_(m, '4a6680', 'ice', .34, cm='cliff'); c.coat_(m, '4a6885', None, None, z0=.5, w=1.12, belt='navy', mat='metal', fl=1.16, rough=.005, ts=2.6); c.hands_(m, '4a6680', None, 'metal', r=1.15); f = Sculpt(.035); f.mat = 'fur'; _cape(f, '1d3350', 'white', .12, .33, rough=.01, freq=16, ts=1.8); [f.ell((S(a) * .2, Co(a) * .14 + .02, 1.25), (.085, .08, .065), 'white', 'spine', rough=.016, freq=24, ts=2.2) for a in [i * .7 for i in range(9)]]; f.into(m, 3400, .017, .03)
    b = Sculpt(.022); b.bone = 'head'; b.mat = 'fur'; [b.cap((S(t) * .09, -Co(t) * .095 - .035, 1.41), (S(t) * .1, -Co(t) * .16 - .06, .98 + .1 * abs(t)), .036, .008, 'snow', k=.016, ts=2.4) for t in [-1.25 + .19 * i for i in range(14)]]; [b.cap((S(t) * .14, Co(t) * .14 + .02, 1.62), (S(t) * .18, Co(t) * .16 + .05, 1.18), .042, .014, 'snow', k=.022, ts=2.4) for t in [-1.7 + .34 * i for i in range(11)]]; b.into(m, 3000, .0135, .012)
    m.bone = 'head'; _ring(m, .176, .184, 1.65, .026, 'ice', glow=.25, mat='cliff'); _shards(m, [((S(a) * .176, Co(a) * .184 + .005, 1.66), (S(a) * .22, Co(a) * .22, 1), (.36 if i % 2 == 0 else .2) * (1.25 if abs(a - PI) < .2 else 1), .032) for i, a in enumerate([i * PI / 7 + PI for i in range(14)])], glow=.45, bone='head'); [(_shards(m, [((x * (.24 + .04 * i), .01 + .02 * i, 1.25), (x * (.5 + .3 * i), 0, 1), .24 - .05 * i, .04) for i in range(3)], bone='arm' + n), setattr(m, 'bone', 'arm' + n), m.ico(.12, (x * .25, 0, 1.22), '5f86a4', (1, 1, .75), mat='metal')) for n, x in SIDES]; m.bone = 'spine'; m.ico(.05, (0, -.172, 1.12), 'ice', (1, .6, 1.2), glow=.95); [m.rod((0, -.17, 1.12), (S(a) * .13, -.15, 1.12 + Co(a) * .12), .008, 'ice', r2=.003, seg=5, glow=.75) for a in [i * PI / 3 for i in range(6)]]

def ulvhedin(m):
    """a man, once, in a wolf's skin"""
    import chars as c
    c.head_(m, 'skin2', 'leather2', 1.1, jw=1.1, chin=1.15); s = Sculpt(.05); s.mat = 'skin'; q = dict(ts=1.5, rough=.003, freq=12); s.ell((0, 0, 1.12), (.215, .15, .18), 'skin2', 'spine', **q); s.ell((0, -.01, .95), (.165, .135, .13), 'skin2', 'spine', **q)
    for n, x in SIDES: s.cap((x * .21, 0, 1.2), (x * .287, 0, .97), .092, .074, 'skin2', 'arm' + n, **q); s.cap((x * .288, 0, .96), (x * .309, -.004, .76), .074, .055, 'skin2', 'fore' + n, **q); s.ell((x * .066, -.12, 1.16), (.075, .05, .055), 'skin2', 'spine', k=.03, **q)
    s.into(m, 3000, .015, .03); c.hands_(m, 'skin2', 'fur', 'skin', cm='fur'); c.legs_(m, 'leather2', mat='leather'); c.boots_(m, 'leather', 'furdk', .3); f = Sculpt(.035); f.mat = 'fur'; _cape(f, 'stone2', 'stone3', .5, .24, rough=.016, freq=22, ts=2.2); [f.cap((S(t) * .18, Co(t) * .15, .86), (S(t) * .21, Co(t) * .18, .6 + .04 * S(i * 2)), .045, .025, 'stone2' if i % 2 else 'furdk', 'hips', k=.025, rough=.012, freq=24, ts=2.2) for i, t in enumerate([i * .45 for i in range(14)])]; f.into(m, 3000, .0165, .03)
    w = Sculpt(.035); w.bone = 'head'; w.mat = 'fur'; e = dict(rough=.01, freq=22, ts=2.2); w.ell((0, .03, 1.65), (.178, .185, .11), 'stone2', **e); w.cap((0, -.1, 1.7), (0, -.27, 1.665), .085, .05, 'stone3', **e); [w.cap((x * .1, .03, 1.73), (x * .13, .05, 1.86), .045, .012, 'stone2', **e) for _, x in SIDES]; [w.cap((x * .15, .03, 1.62), (x * .15, -.03, 1.32), .05, .035, 'stone2', **e) for _, x in SIDES]; w.box((0, -.12, 1.5), (.26, .2, .24), 'stone2', k=.02, sub=True); w.into(m, 2400, .014, .012); m.bone = 'head'; m.ico(.022, (0, -.315, 1.67), 'black'); [m.ico(.016, (x * .055, -.19, 1.735), 'yellow', glow=.7) for _, x in SIDES]; [m.rod((x * .035, -.26, 1.63), (x * .037, -.27, 1.585), .011, 'bone', r2=.002, seg=5) for _, x in SIDES]; [m.rod((x * .02, -.185, 1.5 - .035 * i), (x * .11, -.15, 1.49 - .04 * i), .008, 'red2', seg=5) for i in range(3) for _, x in SIDES]; m.bone = 'spine'; [m.rod((.02, -.152, 1.2 - .05 * i), (.13, -.13, 1.17 - .06 * i), .01, 'red2', seg=5) for i in range(3)]
def crown(m):
    m.bone = 'head'; _ring(m, .178, .186, 1.665, .024, 'ice', glow=.3, mat='cliff'); _shards(m, [((S(a) * .178, Co(a) * .186 + .005, 1.67), (S(a) * .2, Co(a) * .2, 1), .24 if i % 2 == 0 else .13, .026) for i, a in enumerate([i * PI / 7 + PI for i in range(14)])], glow=.5, bone='head')
KIN = dict(npc_draug=draug, npc_haugbui=haugbui, npc_huldra=huldra, npc_fossegrim=fossegrim, npc_jotun=jotun, npc_eldjotun=eldjotun, npc_skadi=skadi, npc_vinterkonge=vinterkonge, npc_ulvhedin=ulvhedin, hat_crown=crown)
if __name__ == '__main__':
    pass
