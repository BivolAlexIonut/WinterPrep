"""The third wave of animals and the great beasts that do not look like anybody.   fauna.py <out folder> duck eagle draugen ...  (four-legged ones go through quads.py)"""
import inspect, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, '../../../tools/blender')]
import nature, chars as c_, beasts
from lib import *
S, Co, PI = math.sin, math.cos, math.pi; SIDES = (('L', 1), ('R', -1)); quad, _face, _ear, _hooves, _antl = c_.quad, c_._face, c_._ear, c_._hooves, c_._antl
def horn(m, pts, r, c, mat='plain', glow=0): n = len(pts) - 1; [m.rod(a, b, r * (1 - i / n) + .004, c, r2=r * (1 - (i + 1) / n) + .004, seg=9, mat=mat, glow=glow if i == n - 1 else 0) for i, (a, b) in enumerate(zip(pts, pts[1:]))]
def reddeer():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, 'furlt', q0, 1.4, .38, 'black'); _ear(s, y, z, h, c, .95, .24, 1.1, .25); _antl(m, y, z, h, 1.25); s.ell((0, y + h * 1.0, z - h * 1.5), (h * .85, h * .85, h * 1.6), '5a3b24', 'neck', k=h * .5, mat='fur', rough=.018, freq=20, ts=2.2); s.ell((0, b + K * .5, H + K * .15), (K * .45, K * .25, K * .5), 'cream', 'body', k=K * .2, **q0); _hooves(m, 1.0, 1.05, .036, .14)
    return quad('reddeer', 1.0, 1.05, .31, .036, (.5, .34), .14, ('puff', 0, .07, 'cream'), ('8a5534', 'furlt', '5a3b24'), ex, .14, .5, .9)
def sheep():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, '38302a', '2a2420', q0, .95, .42, 'black'); _ear(s, y, z - h * .3, h, '38302a', .7, .22, 1.6, .2)
        for i in range(26): a = i * 2.4; t = (i % 7) / 6; s.ell((S(a) * K * .72, -.36 + .78 * t, H + Co(a) * K * .62 + K * .05), (K * .34, K * .34, K * .34), c, 'body', k=K * .1, rough=K * .06, freq=30, ts=2.4)
        s.ell((0, y + h * .9, z + h * .1), (h * .95, h * .8, h * 1.0), c, 'neck', k=h * .3, **q0); s.ell((0, y + h * .1, z + h * .8), (h * .6, h * .55, h * .4), c, 'head', k=h * .15, **q0); m.bone = 'head'
        for _, q in SIDES: horn(m, [(q * h * .4, y + h * .1, z + h * .75), (q * h * .95, y + h * .5, z + h * .85), (q * h * 1.25, y + h * .55, z + h * .2), (q * h * 1.2, y + h * .05, z - h * .25), (q * h * 1.3, y - h * .35, z + h * .05)], h * .28, 'c8b48c')
    return quad('sheep', .72, .56, .27, .032, (.12, .26), .115, ('puff', 0, .07, 'cream'), ('e2d8c4', 'cream', '38302a'), ex, .12, .42, .75)
def boar():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, c, c2, q0, 1.55, .5, '6a4a42'); _ear(s, y, z, h, c, .8, .34, .5, .2); m.bone = 'head'; m.cyl(h * .34, h * .36, h * .14, (0, y - h * 2.45, z - h * .28), '6a4a42', (90, 0, 0), seg=12, mat='skin')
        for _, q in SIDES: horn(m, [(q * h * .36, y - h * 1.7, z - h * .5), (q * h * .62, y - h * 1.85, z - h * .3), (q * h * .6, y - h * 1.8, z + h * .12)], h * .11, 'bone')
        s.ell((0, -.3, H + K * .55), (K * .5, K * 1.0, K * .5), c, 'body', k=K * .4, **q0)
        for i in range(17): t = i / 16; bo = 'neck' if t < .25 else 'body'; m.bone = bo; yy = -.62 + 1.0 * t; m.rod((S(i * 5) * .02, yy, H + K * (.95 - .3 * t)), (S(i * 3) * .03, yy + .06, H + K * (1.42 - .45 * t)), .022, '1c1612', r2=.004, seg=4, mat='fur')
    return quad('boar', .84, .58, .31, .042, (-.04, .36), .19, ('puff', 0, .03, 'furdk'), ('4a3a2e', '5c4a3a', '241c17'), ex, .13, .42, .75)
def beaver():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, 'furlt', q0, .5, .6); [s.ell((q * h * .7, y + h * .2, z + h * .5), (h * .18, h * .12, h * .18), c, 'head', k=h * .1, **q0) for _, q in SIDES]; m.bone = 'head'; m.box((h * .3, h * .08, h * .34), (0, y - h * 1.35, z - h * .6), 'e0922c', bevel=.004); m.bone = 'tail'; m.extrude([(-.03, 0), (-.085, .1), (-.09, .26), (-.05, .36), (0, .385), (.05, .36), (.09, .26), (.085, .1), (.03, 0)], .035, (0, b + K * .75, H * .55), '2c2624', (-72, 0, 180), bevel=.01, mat='leather')
    return quad('beaver', .4, .19, .165, .03, (.05, .15), .1, ('puff', 0, .05, 'leather2'), ('5a3c26', '7a5a3c', '2c2018'), ex, .085, .36, .6)
def badger():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, 'white', 'white', q0, 1.15, .32); [(s.cap((q * h * .52, y + h * .5, z + h * .5), (q * h * .34, y - h * 1.1, z + h * .02), h * .27, h * .15, '1d1b1a', 'head', k=h * .06, **q0), s.ell((q * h * .66, y + h * .3, z + h * .62), (h * .2, h * .13, h * .2), 'white', 'head', k=h * .08, **q0)) for _, q in SIDES]
    return quad('badger', .46, .235, .15, .038, (.03, .2), .095, ('bushy', .17, .045, 'cream'), ('86837c', '2e2b29', '232120'), ex, .09, .36, .6)
def squirrel():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, 'white', q0, .6, .36); _ear(s, y, z, h, c, 1.0, .2, .3, .05, c); s.cap((0, b + K * .7, H + K * .3), (0, b + K * 1.9, H + K * 2.2), K * .7, K * .95, c, 'tail', k=K * .3, **q0); s.cap((0, b + K * 1.9, H + K * 2.2), (0, b + K * 1.4, H + K * 3.6), K * .95, K * .4, c3, 'tail', k=K * .3, **q0)
    return quad('squirrel', .14, .09, .05, .011, (.06, .05), .045, ('puff', 0, .03, 'a4532a'), ('a4532a', 'white', '7c3a1c'), ex, .03, .24, .36)
def marten():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, 'a88a64', q0, .95, .34); [s.ell((q * h * .56, y + h * .25, z + h * .72), (h * .3, h * .14, h * .34), 'e8cf9a', 'head', k=h * .08, **q0) for _, q in SIDES]; s.ell((0, y + h * 1.3, z - h * .9), (h * .7, h * .8, h * .8), 'f0d489', 'neck', k=h * .4, **q0)
    return quad('marten', .235, .235, .082, .02, (.06, .12), .064, ('bushy', .26, .042, '3a2416'), ('6a4226', '7c5230', '3a2416'), ex, .045, .34, .55)
def goat():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, c, 'cream', q0, 1.15, .4, 'black'); _ear(s, y, z - h * .1, h, c, .8, .2, 1.5, .15); _hooves(m, .74, .6, .034, .1); m.bone = 'head'
        for _, q in SIDES: horn(m, [(q * h * .3, y + h * .05, z + h * .8), (q * h * .5, y + h * .5, z + h * 1.6), (q * h * .75, y + h * 1.3, z + h * 2.0), (q * h * 1.0, y + h * 2.1, z + h * 1.8)], h * .2, '8a7a62')
        for i in range(5): m.rod(((i - 2) * h * .1, y - h * .9, z - h * .55), ((i - 2) * h * .06, y - h * .8, z - h * (1.5 + .2 * (i % 2))), h * .07, 'cream', r2=h * .015, seg=4, mat='fur')
        for i in range(14): a = i * 2.4; s.ell((S(a) * K * .75, -.3 + .6 * (i % 7) / 6, H - K * (.35 + .3 * abs(Co(a)))), (K * .34, K * .3, K * .55), c, 'body', k=K * .14, rough=K * .05, freq=26, ts=2.2)
    return quad('goat', .74, .6, .235, .03, (.13, .28), .115, ('puff', 0, .05, 'cream'), ('d9d2c4', 'cream', '7d7466'), ex, .115, .42, .74)
def fjordhorse():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, c, 'e6d6b4', q0, 1.6, .48, 'black'); _ear(s, y, z, h, c, .7, .2, .35, .05, '3a3028'); s.cap((0, y + h * .5, z - h * .3), (0, -.42, H + K * .45), h * 1.0, K * .85, c, 'neck', k=h * .4, **q0); _hooves(m, 1.1, 1.12, .058, .16, '3a3430'); m.bone = 'head'
        for i in range(34): # the clipped mane: cream outside, black down the middle
            t = i / 33; p = Vector((0, y + h * .35, z + h * .95)).lerp(Vector((0, -.42, H + K * 1.02)), t); m.bone = 'head' if t < .12 else 'neck' if t < .8 else 'chest' if False else 'neck'
            for x, col, u in ((-.03, 'f2e6c8', .10), (0, '2a2420', .14), (.03, 'f2e6c8', .10)): m.rod(p + Vector((x, 0, -.05)), p + Vector((x * 1.4, -.03, u * (.7 + .5 * S(PI * t)))), .021, col, r2=.012, seg=5, mat='fur')
        m.bone = 'tail'; [m.rod((.03 * S(i * 2), b + K * .75, H + K * .35), (.10 * S(i * 2.4), b + K * 1.05 + .08 * Co(i), .42 + .1 * S(i * 1.3)), .034, '2a2420' if i % 3 == 0 else 'efe0bd', r2=.01, seg=5, mat='fur') for i in range(13)]
        s.cap((0, -.55, H + K * .96), (0, .5, H + K * .93), .03, .03, '4a3c30', 'body', k=.03, **q0)
    return quad('fjordhorse', 1.1, 1.12, .385, .056, (.44, .44), .185, ('puff', 0, .08, 'efe0bd'), ('d2b184', 'e6d6b4', '5a4a3a'), ex, .15, .5, .95)
def lemming():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, 'e8c890', q0, .42, .5); s.ell((0, -.01, H + K * .55), (K * .55, K * 1.5, K * .5), '241c18', 'body', k=K * .25, **q0); s.ell((0, y + h * .5, z + h * .45), (h * .75, h * .7, h * .6), '241c18', 'head', k=h * .2, **q0)
    return quad('lemming', .075, .062, .048, .0085, (.012, .018), .036, ('puff', 0, .012, 'c08a4a'), ('c98f45', 'f0d9a6', '241c18'), ex, .026, .24, .4)
def wisent():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, c, '3a2a20', q0, 1.0, .52, 'black'); _ear(s, y, z - h * .1, h, c, .55, .24, 1.5, .1); s.ell((0, -.42, H + K * .75), (.34, .5, .42), '5a3f2a', 'body', k=.2, **q0); s.ell((0, y + h * 1.0, z - h * .4), (h * 1.15, h * 1.1, h * 1.5), '4a3222', 'neck', k=h * .5, **q0); s.ell((0, y + h * .15, z + h * .7), (h * .62, h * .55, h * .4), '3a281c', 'head', k=h * .2, **q0)
        for i in range(9): s.cap((.05 * S(i * 2.3), y + h * (.1 + .16 * i), z - h * (1.0 + .06 * i)), (.07 * S(i * 2.3), y + h * (.12 + .17 * i), z - h * (1.9 + .12 * i)), .075, .03, '3a281c', 'neck' if i > 2 else 'head', k=.04, **q0)
        _hooves(m, 1.2, 1.08, .062, .2); m.bone = 'head'
        for _, q in SIDES: horn(m, [(q * h * .55, y + h * .3, z + h * .72), (q * h * 1.15, y + h * .28, z + h * .85), (q * h * 1.35, y + h * .15, z + h * 1.35), (q * h * 1.12, y + h * .02, z + h * 1.75)], h * .17, '2c2622')
    return quad('wisent', 1.2, 1.08, .47, .062, (.1, .4), .215, ('puff', 0, .07, '3a281c'), ('6b4a30', '3a2a20', '4a3222'), ex, .2, .56, 1.05)
def forestcat():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, c, 'e8dcc8', q0, .5, .4, 'c98a80', iris='a8c04a'); _ear(s, y, z, h, c, .95, .32, .3, .0, 'c4a091'); s.ell((0, y + h * 1.1, z - h * 1.0), (h * 1.05, h * .9, h * 1.15), 'e8dcc8', 'neck', k=h * .4, **q0); m.bone = 'head'
        for _, q in SIDES: m.rod((q * h * .5, y + h * .1, z + h * 1.35), (q * h * .56, y + h * .12, z + h * 1.65), .008, '3a2e26', r2=.001, seg=4, mat='fur'); [m.rod((q * h * .25, y - h * 1.1, z - h * .25), (q * h * 1.2, y - h * .95, z - h * (.4 - .25 * i)), .0022, 'white', seg=3) for i in range(3)]
        for i in range(7): s.cap((-K * .62, -.16 + .06 * i, H + K * .45), (K * .62, -.16 + .06 * i, H + K * .45), .012, .012, '4a3a2e', 'body', k=.018, **q0)
    return quad('forestcat', .3, .27, .098, .02, (.075, .09), .075, ('bushy', .34, .052, '6a5542'), ('8a7259', 'e8dcc8', 'e8dcc8'), ex, .05, .4, .78)
# ---------------------------------------------------------------- the horse in the lake, the elk with a forest on it, the burning ox
def nokk():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, c, c2, q0, 1.75, .44, '2c4a4a'); _ear(s, y, z, h, c, .8, .2, .3, .05, '9fc0c0'); s.cap((0, y + h * .6, z - h * .2), (0, -.5, H + K * .5), h * .85, K * .75, c, 'neck', k=h * .4, **q0); _hooves(m, 1.25, 1.25, .05, .15, '24403c'); m.bone = 'head'
        for _, q in SIDES: m.ico(h * .19, (q * h * .6, y - h * .82, z + h * .22), '7fd8ff', glow=.95)
        for i in range(26):
            t = i / 25; p = Vector((0, y + h * .5, z + h * .9)).lerp(Vector((0, -.28, H + K * .9)), t); q = 1 if i % 2 else -1; m.bone = 'head' if t < .15 else 'neck'; L = .5 + .25 * S(i * 1.7); m.rod(p, p + Vector((q * (.16 + .06 * S(i)), .05, -.12)), .03, '1f5a4a', r2=.024, seg=5, mat='leather'); m.rod(p + Vector((q * (.16 + .06 * S(i)), .05, -.12)), p + Vector((q * (.2 + .08 * S(i)), .1, -.12 - L)), .024, '2e7a58' if i % 3 else '17443a', r2=.006, seg=5, mat='leather')
        m.bone = 'tail'; [m.rod((.03 * S(i * 2), b + K * .6, H + K * .2), (.12 * S(i * 2.4), b + K * 1.1 + .1 * Co(i), .35 + .12 * S(i * 1.3)), .032, '1f5a4a' if i % 2 else '2e7a58', r2=.006, seg=5, mat='leather') for i in range(11)]
        m.bone = 'body'; [m.rod((K * .5 * q, -.3 + .13 * i, H + K * .8), (K * 1.02 * q, -.28 + .13 * i, H - K * (.2 + .5 * abs(S(i * 2)))), .026, '2e7a58' if i % 2 else '17443a', r2=.008, seg=5, mat='leather') for i in range(6) for q in (-1, 1)]; [m.ico(.035, (S(i * 2.4) * K * .84, -.4 + .1 * i, H + Co(i * 2.4) * K * .5), 'e8e2d0', (1, 1, .6), mat='stone') for i in range(9)]
    return quad('nokk', 1.25, 1.25, .36, .05, (.62, .5), .19, ('puff', 0, .08, '1f5a4a'), ('cfe0de', 'a9c6c6', '7fa6a4'), ex, .15, .5, .95)
def skogselg():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, c, c, q0, 1.75, .5, 'leather2'); s.ell((0, y - h * 2.1, z - h * .32), (h * .55, h * .5, h * .48), '4a3828', 'head', k=h * .3, mat='fur', ts=2); _ear(s, y, z, h, c, .85, .22, 1.4, .3); s.ell((0, -.55, H + K * .75), (.34, .5, .3), c, 'body', k=.2, **q0); _hooves(m, 1.5, 1.5, .07, .24); m.bone = 'head'
        for _, q in SIDES: # antlers that never stopped growing
            p = [(q * h * .4, y, z + h * .6), (q * h * 1.7, y + .05, z + h * 1.4), (q * h * 3.0, y + .02, z + h * 2.2), (q * h * 3.9, y - .1, z + h * 3.6)]; [m.rod(a, e, .07 - .014 * i, '6b5236', r2=.056 - .014 * i, seg=8, rough=.12, mat='bark') for i, (a, e) in enumerate(zip(p, p[1:]))]
            for i in range(7): t = .25 + .11 * i; k = min(2, int(t * 3)); a = Vector(p[k]).lerp(Vector(p[k + 1]), t * 3 - k); e = a + Vector((q * .08 * S(i * 2), -.22 + .12 * i, .42 + .12 * S(i * 1.7))); m.rod(a, e, .034, '6b5236', r2=.01, seg=6, mat='bark'); m.card(5, e, (q * .2, -.1, .5), .42, W=.9, droop=.1, fold=.1, shade=(.6, 1.05), rows=1, crop=.12)
            m.ico(h * .17, (q * h * .62, y - h * .75, z + h * .2), 'a8f090', glow=.95); [m.rod((q * h * (1.4 + .5 * i), y + .04, z + h * (1.2 + .35 * i)), (q * h * (1.4 + .5 * i), y + .06, z + h * (.3 + .25 * i)), .022, '8fae7a', r2=.005, seg=4, mat='moss') for i in range(4)]
        m.bone = 'body'; [m.ico(.36 + .1 * S(i * 2), (S(i * 2.4) * K * .5, -.7 + .2 * i, H + K * .82), ['4f6a2c', '5d7a32', '46602a'][i % 3], (1.15, 1, .5), jitter=.12, mat='moss') for i in range(8)]
        for i, (x, yy, k) in enumerate([(-.2, .42, 1.25), (.22, .62, 1.6), (.02, .92, 1.1), (-.32, .82, .9), (.3, .2, .8), (-.05, -.68, .55)]): REG['sapling'](m.push((x, yy, H + K * .92), (-8, x * 20, i * 60), k)); m.pop()
        [m.rod((q * K * .84, -.55 + .16 * i, H + K * .1), (q * K * .8, -.53 + .16 * i, H - K * (1.0 + .3 * S(i * 2))), .05, '8fae7a' if i % 2 else '5d7a32', r2=.01, seg=5, mat='moss') for i in range(8) for q in (-1, 1)]
    return quad('skogselg', 1.5, 1.5, .52, .075, (.42, .6), .22, ('puff', 0, .1, '46602a'), ('55452f', '4a3828', '3a2e20'), ex, .24, .62, 1.15)
def eldokse():
    LV = 'ff7a1c'
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, c, '0f0c0b', q0, 1.1, .52, 'black'); s.ell((0, -.42, H + K * .75), (K * .85, K * .85, K * .6), c, 'body', k=.2, **q0); _hooves(m, 1.15, .92, .08, .22, '0f0c0b'); m.bone = 'head'
        for _, q in SIDES: horn(m, [(q * h * .4, y - h * .2, z + h * .6), (q * h * 1.7, y - h * .4, z + h * .8), (q * h * 2.8, y - h * .9, z + h * .9), (q * h * 3.3, y - h * 1.8, z + h * 1.5), (q * h * 3.0, y - h * 2.5, z + h * 2.4)], .125, '3a302c', 'cliff'); m.ico(.085, (q * h * 3.0, y - h * 2.5, z + h * 2.4), 'ffb040', glow=.95); m.ico(h * .19, (q * h * .62, y - h * .75, z + h * .2), 'ffc050', glow=.95)
        m.bone = 'body'
        for i in range(17): a = i * 2.4; yy = -.62 + 1.2 * i / 16; m.ico(.17 + .05 * S(i), (S(a) * K * .74, yy, H + abs(Co(a)) * K * .8 + .02), '1b1716', (1.2, 1.1, .7), (0, 0, i * 40), jitter=.12, mat='cliff')
        for i in range(9): # what is inside shows
            a = -1.25 + .32 * i; p = [Vector((S(a) * K * (.93 + .05 * S(j * 9)), -.52 + .27 * j + .1 * S(i * 3 + j * 2), H + Co(a) * K * (.95 + .05 * S(j * 5)))) for j in range(5)]; [m.rod(u, v, .024, LV if (i + j) % 3 else 'ffc040', seg=4, glow=.95) for j, (u, v) in enumerate(zip(p, p[1:])) if (i + j) % 4]
        for i in range(8): m.rod((S(i * 2) * .06, -.55 + .14 * i, H + K * 1.05), (S(i * 2) * .1, -.5 + .14 * i, H + K * (1.5 + .3 * S(i * 1.9))), .06, '1b1716', r2=.01, seg=6, mat='cliff')
        for n, q in SIDES:
            for yy, bo in ((-.575, 'F'), (.575, 'H')): m.bone = bo + n; m.rod((q * .22 + q * .075, yy - .03, H * .42), (q * .22 + q * .07, yy - .05, H * .16), .016, LV, seg=4, glow=.95)
    return quad('eldokse', 1.15, .92, .54, .085, (.0, .46), .24, ('bushy', .55, .06, LV), ('221c1a', '141110', '1a1514'), ex, .22, .58, 1.15)
# ---------------------------------------------------------------- birds: the shared bird with another head, or a longer neck
def _bird(name, args, hc, long=0, more=''):
    s = inspect.getsource(beasts.bird).replace("c, 'neck', **q0)", "HC, 'neck', **q0)").replace("c, 'head', **q0)", "HC, 'head', **q0)")
    if long:
        for a, b in (("H + R * 1.15)), tail", f"H + R * {1.15 + long})), tail"), ("(0, -R * 1.0, H + R * 1.05), R * .46, R * .38", f"(0, -R * 1.0, H + R * {1.05 + long}), R * .36, R * .22"), ("H + R * 1.2), (R * .4, R * .46, R * .4)", f"H + R * {1.2 + long}), (R * .32, R * .42, R * .32)"), ("H + R * 1.18), (0, -R * (1.4 + beak), H + R * 1.1)", f"H + R * {1.18 + long}), (0, -R * (1.4 + beak), H + R * {1.08 + long})"), ("H + R * 1.3), 'black'", f"H + R * {1.28 + long}), 'black'")): assert a in s, a; s = s.replace(a, b)
    s = s.replace("m.bone = 'tail';", more + "; m.bone = 'tail';" if more else "m.bone = 'tail';", 1); ns = dict(vars(beasts), HC=hc); exec(s, ns); return ns['bird'](name, *args)
def duck(): return _bird('duck', (.15, ('b4aa9c', '6a4028', '7c7266'), .5, .32, 'gold'), '1f5a44', more="m.bone = 'head'; m.rod((0, -R * 1.38, H + R * 1.17), (0, -R * 2.0, H + R * 1.06), R * .15, 'yellow', r2=R * .11, seg=7)")
def swan(): return _bird('swan', (.25, ('white', 'white', 'white'), .42, .28, 'black'), 'white', 1.75, "m.bone = 'head'; m.rod((0, -R * 1.34, H + R * 2.93), (0, -R * 1.62, H + R * 2.88), R * .14, 'yellow', r2=R * .11, seg=7)")
def grouse(): return _bird('grouse', (.22, ('23282a', '1f4038', '4a382a'), .24, .75), '1c2022', more="m.bone = 'head'; [m.box((R * .05, R * .22, R * .1), (q * R * .32, -R * 1.17, H + R * 1.45), 'red', bevel=.002) for _, q in SIDES]")
def eagle(): return _bird('eagle', (.26, ('5c4632', '6e5640', '3a2d22'), .42, .62, 'gold'), 'd8ccb4', more="m.bone = 'head'; m.rod((0, -R * 1.36, H + R * 1.2), (0, -R * 1.78, H + R * 1.12), R * .17, 'yellow', r2=R * .08, seg=8); m.rod((0, -R * 1.78, H + R * 1.12), (0, -R * 1.86, H + R * .92), R * .08, 'yellow', r2=R * .01, seg=7); m.bone = 'tail'; [m.box((R * .28, R * .7, R * .06), (R * .2 * i, R * 1.75, H - R * .16), 'white', (-6, 0, -9 * i), bevel=.002, mat='fur') for i in (-2, -1, 0, 1, 2)]")
def puffin(): return _bird('puffin', (.15, ('24262c', 'f4f1ea', '1c1e24'), .3, .3, 'ember'), '24262c', more="m.bone = 'head'; [m.ico(R * .36, (q * R * .2, -R * 1.16, H + R * 1.22), 'f4f1ea', (.72, .8, .95), sub=2) for _, q in SIDES]; m.bone = 'body'; m.ico(R * .82, (0, -R * .28, H + R * .0), 'f4f1ea', (.92, .95, .95), sub=2, mat='fur'); m.bone = 'head'; [m.ico(R * .075, (q * R * .42, -R * 1.34, H + R * 1.3), 'black') for _, q in SIDES]; m.rod((0, -R * 1.35, H + R * 1.17), (0, -R * 1.62, H + R * 1.14), R * .24, 'navy', r2=R * .22, seg=8); m.rod((0, -R * 1.6, H + R * 1.14), (0, -R * 2.0, H + R * 1.04), R * .22, 'e0572a', r2=R * .06, seg=8); m.rod((0, -R * 1.6, H + R * 1.14), (0, -R * 1.66, H + R * 1.13), R * .235, 'yellow', seg=8)")
def crane(): return _bird('crane', (.24, ('9aa0a8', '7c838c', 'b4bac0'), .8, .5, 'black'), 'e8e6e0', 1.9, "m.bone = 'head'; m.ico(R * .2, (0, -R * 1.0, H + R * 3.32), 'red', (1, 1.2, .5)); m.rod((0, -R * 1.3, H + R * 3.08), (0, -R * 2.3, H + R * 2.95), R * .1, 'c9b98a', r2=R * .02, seg=7); m.bone = 'neck'; [m.rod((0, -R * (.75 + .06 * i), H + R * (1.25 + .4 * i)), (0, -R * (.8 + .06 * i), H + R * (1.6 + .4 * i)), R * .2, '2c3036', seg=7, mat='fur') for i in range(3)]; m.bone = 'tail'; [m.rod((R * .12 * i, R * 1.0, H + R * .35), (R * .3 * i, R * 1.8, H - R * (.25 + .1 * (i % 2))), R * .11, '5a6068', r2=R * .03, seg=5, mat='fur') for i in (-3, -2, -1, 0, 1, 2, 3)]")
def snowyowl(): return _bird('snowyowl', (.23, ('white', 'white', 'd8d6d0'), .16, .62, 'black'), 'white', more="m.bone = 'head'; [(m.ico(R * .13, (q * R * .2, -R * 1.4, H + R * 1.28), 'yellow', glow=.35), m.ico(R * .07, (q * R * .2, -R * 1.5, H + R * 1.28), 'black')) for _, q in SIDES]; m.bone = 'body'; [m.box((R * .16, R * .03, R * .05), (R * .62 * S(i * 2.4), R * (-.42 + .09 * i), H + R * (.5 + .2 * Co(i * 2.4))), '3a3632', (0, 0, 40 * S(i)), bevel=.001, mat='fur') for i in range(14)]")
# ---------------------------------------------------------------- hulks: the troll's bones under something else
def _hulk(name, c, c2, g, mat, extra, eye):
    s = inspect.getsource(c_.troll).replace("Rig('troll', TB)", f"Rig('{name}', TB)").replace("Model('troll')", f"Model('{name}')").replace("s.mat = 'cliff'; c, c2, g = 'stone2', 'stonedk', 'turf'", f"s.mat = '{mat}'; c, c2, g = '{c}', '{c2}', '{g}'").replace("'flame', glow=.92", f"'{eye}', glow=.95").replace("mat='stone'", f"mat='{mat}'").replace("'stone3'", f"'{c2}'").replace("'stone'", f"'{c}'")
    i = s.index("    for i, (x, y, h) in enumerate([(-.32, .4, .75)"); j = s.index('\n', i); s = s[:i] + s[j + 1:]; s = s.replace("    r.skin(m, ao_dist=.6, ao=.6)", "    EXTRA(m); r.skin(m, ao_dist=.6, ao=.6)"); ns = dict(vars(c_), EXTRA=extra); exec(s, ns); return ns['troll']()
def draugen():
    def ex(m):
        m.bone = 'spine' # half a boat, worn like a shell
        for i in range(7):
            a = -1.15 + .383 * i; p = [Vector((S(a) * (.95 - .1 * j) * [.55, .95, 1.05, .8][j], .52 + Co(a) * .55 * [.7, 1, 1, .6][j], 1.0 + .62 * j)) for j in range(4)]; [m.box((.36, .06, (v - u).length + .08), (u + v) / 2, ['5a4632', '4a3a2a', '66503a'][(i + j) % 3], (math.degrees(math.atan2(-(v - u).y, (v - u).z)) * 1, math.degrees(math.atan2((v - u).x, (v - u).z)), -math.degrees(a)), bevel=.015, mat='wood') for j, (u, v) in enumerate(zip(p, p[1:]))]
        [m.rod((-.85, .55 + .2 * k, 1.15 + .62 * k), (.85, .55 + .2 * k, 1.15 + .62 * k), .045, '3a2c20', seg=7, mat='wood') for k in range(3)]; m.rod((0, .95, .9), (0, 1.05, 3.25), .08, '3a2c20', r2=.05, seg=8, mat='wood'); m.rod((0, 1.05, 3.25), (0, .75, 3.6), .06, '3a2c20', r2=.02, seg=7, mat='wood')
        for i in range(24): a = i * .2618 * 2; b = ['spine', 'armL', 'armR', 'head'][i % 4]; m.bone = b; x = {'spine': S(i) * .7, 'armL': .75 + .15 * S(i), 'armR': -.75 - .15 * S(i), 'head': S(i * 2) * .3}[b]; y = {'spine': -.4 + .1 * Co(i), 'armL': -.2 * Co(i), 'armR': -.2 * Co(i), 'head': -.62 + .25 * abs(S(i))}[b]; z = {'spine': 2.1, 'armL': 2.2, 'armR': 2.2, 'head': 2.55}[b]; L = .7 + .35 * S(i * 1.7); m.rod((x, y, z), (x + .06 * S(i * 3), y - .12, z - L), .045, ['2f6a3c', '4a7a34', '1f4a34'][i % 3], r2=.012, seg=5, mat='leather')
        m.bone = 'spine'; [m.ico(.06 + .03 * S(i), (S(i * 2.4) * .62, -.42 - .1 * abs(Co(i * 2.4)), 1.35 + .06 * i), 'd8d0bc', (1, 1, .8), jitter=.1, mat='stone') for i in range(13)]
        m.bone = 'handR'; m.rod((-.9, -.1, .75), (-.9, -.1, -.35), .055, 'rust', seg=8, mat='metal'); [m.rod((-.9, -.1, -.35), (-.9 + q * .4, -.1, -.05), .055, 'rust', r2=.02, seg=7, mat='metal') for q in (-1, 1)]; m.rod((-1.12, -.1, .6), (-.68, -.1, .6), .035, 'rust', seg=6, mat='metal')
        m.bone = 'foreR'; [m.rod((-.88 + S(i) * .25, -.06 + Co(i) * .25, 1.0 + .06 * i), (-.88 + S(i + 1) * .25, -.06 + Co(i + 1) * .25, 1.06 + .06 * i), .035, 'rust', seg=5, mat='metal') for i in range(9)]
        m.bone = 'head'; m.box((.62, .5, .1), (0, -.55, 2.72), '1d2c3b', (-8, 0, 0), bevel=.04, mat='weave'); m.box((.66, .24, .04), (0, -.86, 2.66), '101820', (-14, 0, 0), bevel=.015, mat='leather'); m.ico(.06, (0, -.82, 2.76), 'gold', mat='metal')
    return _hulk('draugen', '3f6058', '26403c', '3f5a3a', 'leather', ex, '7af0d0')
def myrdraug():
    def ex(m):
        m.bone = 'spine'
        for i, (x, y, h) in enumerate([(-.42, .3, 1.1), (.1, .5, 1.5), (.46, .28, .9)]): m.rod((x, y, 2.3), (x + .15 * S(i * 3), y + .1, 2.3 + h), .05, '3a2e22', r2=.015, seg=6, rough=.15, mat='bark'); [m.rod((x + .06 * k, y, 2.5 + .25 * k), (x + .3 * S(k * 3 + i), y + .2 * Co(k * 2), 2.75 + .3 * k), .02, '3a2e22', r2=.006, seg=4, mat='bark') for k in range(4)]
        [m.ico(.09, (S(i * 2.4) * .6, .15 + .3 * Co(i * 2.4), 2.45 + .03 * i), 'c86a3a', (1, 1, .45), mat='skin') for i in range(7)]
        for i in range(26): b = ['spine', 'foreL', 'foreR', 'head', 'armL', 'armR'][i % 6]; m.bone = b; x = dict(spine=S(i) * .65, foreL=.88 + .12 * S(i), foreR=-.88 - .12 * S(i), head=S(i * 2) * .3, armL=.8, armR=-.8)[b]; y = -.35 if b == 'spine' else -.66 if b == 'head' else .15 * Co(i); z = dict(spine=1.9, foreL=1.4, foreR=1.4, head=2.2, armL=1.95, armR=1.95)[b]; m.rod((x, y, z), (x + .05 * S(i * 3), y - .06, z - .55 - .25 * S(i * 1.7)), .04, ['5a6a2a', '6a5a2a', '3f4a22'][i % 3], r2=.008, seg=4, mat='moss')
        m.bone = 'spine'; m.rod((-.35, -.5, 2.0), (.35, -.55, 1.7), .03, 'rope', seg=5); [m.card(6, (S(i * 2.4) * .6, .2 + .25 * Co(i * 2.4), 2.45), (S(i) * .3, Co(i) * .3, 1), .55, W=.7, droop=.1, fold=.05, shade=(.5, .95), rows=2, crop=.08) for i in range(8)]
    return _hulk('myrdraug', '40382a', '2a2419', '5a6a2a', 'moss', ex, 'a0e060')
QUADS = dict(wisent=wisent, forestcat=forestcat, reddeer=reddeer, sheep=sheep, boar=boar, beaver=beaver, badger=badger, squirrel=squirrel, marten=marten, goat=goat, fjordhorse=fjordhorse, lemming=lemming, nokk=nokk, skogselg=skogselg, eldokse=eldokse); OTHERS = dict(puffin=puffin, crane=crane, duck=duck, swan=swan, grouse=grouse, eagle=eagle, snowyowl=snowyowl, draugen=draugen, myrdraug=myrdraug); c_.ALL.update(QUADS); c_.ALL.update(OTHERS)
if __name__ == '__main__':
    import bpy, lib
    if sys.argv[1] == 'look': # out.png name angle: one creature as it stands
        from sheet import setup_render
        from mathutils import Vector
        lib.PREVIEW = True; reset(); r = c_.ALL[sys.argv[3]](); r.ob.data.pose_position = 'REST'; s = setup_render(420, 420, 16); bpy.ops.mesh.primitive_plane_add(size=200); pts = [q.matrix_world @ v.co for q in r.meshes for v in q.data.vertices]; hi = max(max(abs(p.x), abs(p.y)) for p in pts); zt = max(p.z for p in pts); cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = max(hi * 2.3, zt * 1.35); co = bpy.data.objects.new('c', cam); s.collection.objects.link(co); d = Vector((-.8, -1, .5)).normalized(); co.location = Vector((0, 0, zt * .48)) + d * 60; co.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.clip_end = 200; s.camera = co; s.render.filepath = sys.argv[2]; bpy.ops.render.render(write_still=True)
    else:
        for n in sys.argv[2:]: reset(); bpy.context.scene.render.fps = 24; r = OTHERS[n](); export(f'{sys.argv[1]}/{n}.glb', [r.ob] + r.meshes, anim=True); print('OK', n)
