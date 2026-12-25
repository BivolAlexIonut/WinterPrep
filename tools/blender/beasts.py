"""The second wave of animals. Four-legged ones reuse the shared skeleton in chars.quad; seals and birds have their own."""
import math
from lib import *
from sculpt import Sculpt
S, Co, PI = math.sin, math.cos, math.pi
SIDES = (('L', 1), ('R', -1))
def C_(): import chars; return chars
def polarbear():
    c_ = C_()
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): c_._face(s, m, y, z, h, c, 'cream', q0, 1.15, .38); [s.ell((q * h * .6, y + h * .2, z + h * .72), (h * .2, h * .13, h * .21), c, 'head', k=h * .15, **q0) for _, q in SIDES]; s.ell((0, .42, 1.12), (.38, .44, .3), c, 'body', k=.2, **q0)
    return c_.quad('polarbear', 1.24, .98, .47, .112, (.12, .66), .24, ('puff', 0, .08, 'white'), ('white', 'cream', 'white'), ex, .26, .56, 1.15)
def arcticfox():
    c_ = C_()
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): c_._face(s, m, y, z, h, c, 'white', q0, .8, .3); c_._ear(s, y, z, h, c, .62, .36, .4, .05, 'cream'); s.ell((0, y + h * .9, z - h * .8), (h * .95, h * .85, h * 1.0), 'white', 'neck', k=h * .4, **q0)
    return c_.quad('arcticfox', .4, .3, .125, .023, (.09, .13), .1, ('bushy', .44, .085, 'white'), ('white', 'snow', 'white'), ex, .062, .36, .6)
def roedeer():
    c_ = C_()
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): c_._face(s, m, y, z, h, c, c2, q0, 1.25, .36, 'black'); c_._ear(s, y, z, h, c, 1.15, .3, 1.0, .15); c_._hooves(m, .66, .68, .024, .09); [m.rod((q * h * .3, y + h * .2, z + h * .75), (q * h * .45, y + h * .3, z + h * 1.9), .014, 'bone', r2=.004, seg=6) for _, q in SIDES]
    return c_.quad('roedeer', .66, .68, .2, .024, (.36, .2), .1, ('puff', 0, .07, 'white'), ('hide', 'furlt', 'fur'), ex, .09, .44, .8)
def stoat():
    c_ = C_()
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): c_._face(s, m, y, z, h, c, 'white', q0, .55, .36); [s.ell((q * h * .55, y + h * .2, z + h * .6), (h * .25, h * .14, h * .25), c, 'head', k=h * .15, **q0) for _, q in SIDES]
    return c_.quad('stoat', .22, .085, .042, .011, (.05, .07), .038, ('bushy', .15, .017, 'black'), ('white', 'snow', 'white'), ex, .026, .26, .4)
def otter():
    c_ = C_()
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): c_._face(s, m, y, z, h, c, 'furlt', q0, .5, .55); [s.ell((q * h * .75, y + h * .2, z + h * .35), (h * .16, h * .12, h * .16), c, 'head', k=h * .1, **q0) for _, q in SIDES]; [m.rod((q * h * .3, y - h * 1.1, z - h * .35), (q * h * 1.1, y - h * 1.0, z - h * .45), .003, 'white', seg=3) for _, q in SIDES]
    return c_.quad('otter', .42, .17, .1, .027, (.07, .13), .085, ('bushy', .46, .05, 'furdk'), ('leather2', 'furlt', 'furdk'), ex, .06, .34, .55)
def lynx():
    c_ = C_()
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        c_._face(s, m, y, z, h, c, 'cream', q0, .5, .42, iris='e0a93a'); c_._ear(s, y, z, h, c, .85, .3, .45, .05); [m.rod((q * h * .82, y + h * .24, z + h * 1.35), (q * h * .95, y + h * .26, z + h * 1.85), .012, 'black', r2=.002, seg=5, mat='fur') for _, q in SIDES]; [s.cap((q * h * .7, y - h * .1, z - h * .25), (q * h * .85, y + h * .05, z - h * 1.0), h * .3, h * .1, 'cream', 'head', k=h * .15, **q0) for _, q in SIDES]
        m.bone = 'body'; [m.ico(.02, (q * K * (.86 + .04 * S(i)), -.28 + .07 * i, H + K * .3 * S(i * 1.9)), 'furdk', (.4, 1.2, 1), mat='fur') for i in range(9) for _, q in SIDES]
    return c_.quad('lynx', .64, .58, .185, .05, (.13, .2), .135, ('puff', 0, .055, 'black'), ('fur', 'cream', 'furlt'), ex, .1, .42, .8)
def wolverine():
    c_ = C_()
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): c_._face(s, m, y, z, h, c, 'furdk', q0, .75, .42); [s.ell((q * h * .7, y + h * .15, z + h * .55), (h * .22, h * .14, h * .22), 'furlt', 'head', k=h * .12, **q0) for _, q in SIDES]; [s.cap((q * K * .72, -.2, H + K * .2), (q * K * .7, .3, H + K * .1), K * .24, K * .24, 'furlt', 'body', k=K * .12, **q0) for _, q in SIDES]; s.ell((0, y - h * .2, z + h * .55), (h * .5, h * .35, h * .25), 'furlt', 'head', k=h * .15, **q0)
    return c_.quad('wolverine', .6, .36, .19, .062, (.05, .24), .13, ('bushy', .32, .07, 'furdk'), ('furdk', 'leather2', 'furdk'), ex, .11, .38, .65)
def muskox():
    c_ = C_()
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        c_._face(s, m, y, z, h, c, 'furlt', q0, 1.05, .5, 'black'); s.ell((0, -.42, 1.34), (.4, .42, .26), c, 'body', k=.2, **q0); s.ell((0, y + h * .9, z - h * .7), (h * 1.1, h * 1.0, h * 1.5), c, 'neck', k=h * .5, **q0)
        for i in range(13):
            yy = -.62 + .1 * i
            for _, q in SIDES: s.cap((q * K * .84, yy, H - K * .1), (q * K * .74, yy + .03 * S(i * 2), .3 + .05 * S(i * 3)), .13, .055, c if i % 3 else '3b2d25', 'body', k=.05, **q0)
        m.bone = 'head'
        for _, q in SIDES: p = [(q * h * .12, y - h * .1, z + h * .78), (q * h * .75, y - h * .05, z + h * .7), (q * h * 1.25, y - h * .1, z + h * .05), (q * h * 1.4, y - h * .35, z - h * .45), (q * h * 1.65, y - h * .7, z - h * .3)]; [m.rod(a, b, .07 - .014 * i, 'bone' if i < 3 else 'furdk', r2=.058 - .014 * i, seg=9) for i, (a, b) in enumerate(zip(p, p[1:]))]
        c_._hooves(m, 1.1, .9, .064, .2)
    return c_.quad('muskox', 1.1, .9, .5, .064, (.02, .42), .22, ('puff', 0, .08, 'furdk'), ('furdk', '3f3129', 'furlt'), ex, .2, .58, 1.15)
def dog():
    c_ = C_()
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): c_._face(s, m, y, z, h, c, 'white', q0, .85, .38, iris='6fb4e0'); c_._ear(s, y, z, h, c, .8, .3, .2, .05, 'c4a091'); s.ell((0, y - h * .35, z - h * .1), (h * .62, h * .6, h * .5), 'white', 'head', k=h * .2, **q0); s.ell((0, y + h, z - h * .9), (h * .95, h * .9, h * 1.2), 'white', 'neck', k=h * .4, **q0); m.bone = 'neck'; [m.rod((S(a) * h * 1.02, y + h * 1.0 + Co(a) * h * .9, z - h * .75), (S(a + .42) * h * 1.02, y + h * 1.0 + Co(a + .42) * h * .9, z - h * .75), .02, 'red', seg=6, mat='leather') for a in [i * .42 for i in range(15)]]
    r = c_.quad('dog', .6, .52, .19, .036, (.2, .2), .13, ('bushy', .4, .075, 'white'), ('stone2', 'white', 'white'), ex, .1, .4, .75); return r

# ============================ seals ============================
def pinniped(name, L, R, cols, tusks=0, spots=True):
    c_ = C_(); c, c2, c3 = cols; f = -L * .5; B = dict(root=(None, (0, 0, 0)), body=('root', (0, L * .1, R * .8)), chest=('body', (0, -L * .16, R * .85)), head=('chest', (0, f + R * .25, R * 1.15)), tail=('body', (0, L * .36, R * .5)), fL=('chest', (R * .7, -L * .16, R * .5)), fR=('chest', (-R * .7, -L * .16, R * .5)))
    r = c_.Rig(name, B); m = Model(name); m.hard = 60; s = Sculpt(R * .45); s.mat = 'skin'; q0 = dict(ts=1.1, rough=R * .015, freq=6)
    s.ell((0, 0, R * .84), (R, L * .3, R * .84), c, 'body', **q0); s.ell((0, -L * .2, R * .92), (R * .9, L * .2, R * .86), c, 'chest', **q0); s.cap((0, L * .12, R * .7), (0, L * .42, R * .32), R * .72, R * .24, c, 'tail', **q0); s.ell((0, -L * .1, R * .5), (R * .82, L * .32, R * .46), c2, 'body', k=R * .3, **q0)
    hy, hz, h = f + R * .1, R * 1.34, R * .5; s.cap((0, -L * .28, R * 1.0), (0, hy + h * .3, hz), R * .66, h * .9, c, 'chest', **q0); s.ell((0, hy, hz), (h * .95, h * 1.1, h * .95), c, 'head', k=h * .4, **q0); s.ell((0, hy - h * .85, hz - h * .25), (h * (.62 if not tusks else .95), h * .5, h * (.45 if not tusks else .62)), c2 if not tusks else c3, 'head', k=h * .3, **q0)
    for n, q in SIDES: s.cap((q * R * .75, -L * .16, R * .5), (q * R * 1.4, -L * .06, R * .1), R * .26, R * .12, c3, 'f' + n, k=R * .15, **q0); s.cap((q * R * .1, L * .42, R * .3), (q * R * .55, L * .58, R * .16), R * .17, R * .1, c3, 'tail', k=R * .1, **q0)
    if spots: [(lambda y: (lambda q: s.ell((S(a) * R * .87 * q, y, R * .84 + Co(a) * R * .7 * q), (R * .13, R * (.16 + .06 * (i % 2)), R * .13), '565d66', 'body', k=R * .02, ts=1.1))(math.sqrt(1 - (y / (L * .3)) ** 2)))(-L * .1 + L * .05 * i) for i in range(6) for a in ((-1.0 + .36 * (i % 3)), (.4 + .34 * (i % 3)))]
    s.into(m, 3400 if not tusks else 3800, R * .05, R * .25); m.bone = 'head'; m.ico(h * .16, (0, hy - h * 1.32, hz - h * .08), 'black', (1.2, .7, .8), mat='skin')
    for _, q in SIDES:
        p = (q * h * .5, hy - h * .72, hz + h * .28); m.ico(h * .17, p, 'black', mat='skin'); m.ico(h * .05, (p[0] + q * h * .06, p[1] - h * .13, p[2] + h * .07), 'white', glow=.9); [m.rod((q * h * .3, hy - h * 1.15, hz - h * (.3 + .08 * k)), (q * h * 1.0, hy - h * 1.25, hz - h * (.35 + .16 * k)), h * .014, 'cream', seg=3) for k in range(3)]
        if tusks: m.rod((q * h * .34, hy - h * 1.05, hz - h * .5), (q * h * .4, hy - h * 1.2, hz - h * 1.75), h * .13, 'bone', r2=h * .04, seg=9)
    r.skin(m, ao_dist=R * 1.4, ao=.5); A = r.anim; w = lambda t: S(2 * PI * t)
    A('idle', 4, lambda t: dict(chest=(2 * w(t), 0, 0), head=(3 * w(t), 0, 10 * w(t) * abs(w(t))), tail=(4 * w(t), 0, 0)), 18); A('look', 3, lambda t: dict(chest=(-16, 0, 0), head=(4, 0, 14 * w(t)), body=(-3, 0, 0)), 16); A('sleep', 5, lambda t: dict(chest=(12, 0, 8), head=(20, 0, 12), body=(0, 0, 0, 0, 0, R * .015 * w(t))), 14); A('sit', 3, lambda t: dict(chest=(-16, 0, 0), head=(4, 0, 9 * w(t))), 12); A('sniff', 2, lambda t: dict(chest=(12, 0, 0), head=(16 + 3 * w(t * 2), 0, 8 * w(t))), 14); A('eat', 2, lambda t: dict(chest=(16, 0, 0), head=(18 + 5 * w(t * 2), 0, 4 * w(t))), 14)
    def hump(k): return lambda t: dict(body=(6 * k * w(t), 0, 0, 0, 0, R * .1 * k * max(0, w(t))), chest=(-10 * k * w(t + .1), 0, 0), head=(7 * k * w(t + .1), 0, 0), tail=(12 * k * w(t + .3), 0, 0), fL=(24 * k * w(t + .2), 0, 0), fR=(24 * k * w(t + .2), 0, 0))
    A('walk', 1.1, hump(.8), 14); A('trot', .8, hump(1.1), 14); A('run', .55, hump(1.5), 12); ks = lambda P: (lambda t: next(({b: tuple(x + (y - x) * (lambda u: u * u * (3 - 2 * u))((t - a) / max(1e-6, e - a)) for x, y in zip((list(p.get(b, ())) + [0] * 6)[:6], (list(q.get(b, ())) + [0] * 6)[:6])) for b in set(p) | set(q)}) for (a, p), (e, q) in zip(P, P[1:]) if t <= e + 1e-6))
    up = dict(chest=(-30, 0, 0), head=(-14, 0, 0), body=(-6, 0, 0)); dn = dict(chest=(20, 0, 0), head=(18, 0, 0), body=(4, 0, 0, 0, -L * .14, 0)); A('attack', .9, ks([(0, {}), (.4, up), (.52, up), (.68, dn), (1, {})]), 14); A('howl', 1.6, ks([(0, {}), (.3, up), (.8, dict(up, head=(-22, 0, 6))), (1, {})]), 14); A('die', .9, ks([(0, {}), (1, dict(root=(0, 62, 0, R * .3, 0, R * .1), chest=(16, 0, 10), head=(22, 0, 0)))]), 10); return r
def seal(): return pinniped('seal', 1.55, .32, ('stone3', 'white', 'stone2'))
def walrus(): return pinniped('walrus', 2.7, .68, ('leather', 'hide', 'leather2'), tusks=1, spots=False)

# ============================ birds ============================
def bird(name, R, cols, beak, tail, feet='bone'):
    """body radius R; wings fold along the back and open in flight"""
    c_ = C_(); c, c2, wc = cols; H = R * 1.75; B = dict(root=(None, (0, 0, 0)), body=('root', (0, 0, H)), neck=('body', (0, -R * .7, H + R * .5)), head=('neck', (0, -R * 1.0, H + R * 1.15)), tail=('body', (0, R * 1.1, H)), wingL=('body', (R * .55, -R * .3, H + R * .45)), tipL=('wingL', (R * 1.9, -R * .1, H + R * .45)), wingR=('body', (-R * .55, -R * .3, H + R * .45)), tipR=('wingR', (-R * 1.9, -R * .1, H + R * .45)), legL=('body', (R * .35, 0, H - R * .5)), legR=('body', (-R * .35, 0, H - R * .5)))
    r = c_.Rig(name, B); m = Model(name); m.hard = 60; s = Sculpt(R * .4); s.mat = 'fur'; q0 = dict(ts=3, rough=R * .03, freq=8 / R * .3)
    s.ell((0, 0, H), (R * .82, R * 1.25, R * .84), c, 'body', **q0); s.ell((0, -R * .4, H - R * .1), (R * .7, R * .75, R * .75), c2, 'body', **q0); s.cap((0, -R * .75, H + R * .4), (0, -R * 1.0, H + R * 1.05), R * .46, R * .38, c, 'neck', **q0); s.ell((0, -R * 1.05, H + R * 1.2), (R * .4, R * .46, R * .4), c, 'head', **q0); s.into(m, 1500, R * .085, R * .2); m.bone = 'head'; m.rod((0, -R * 1.4, H + R * 1.18), (0, -R * (1.4 + beak), H + R * 1.1), R * .13, 'black', r2=R * .02, seg=7); [m.ico(R * .075, (q * R * .3, -R * 1.25, H + R * 1.3), 'black', mat='skin') for _, q in SIDES]
    if name == 'ptarmigan': [m.box((R * .05, R * .22, R * .09), (q * R * .29, -R * 1.17, H + R * 1.45), 'red', bevel=.002) for _, q in SIDES]
    m.bone = 'tail'; [m.box((R * .26, R * tail, R * .05), (R * .2 * i, R * (1.1 + tail * .45), H - R * .1), wc if abs(i) < 2 else 'black', (-6, 0, -9 * i), bevel=.002, mat='fur') for i in (-2, -1, 0, 1, 2)]
    for n, q in SIDES:
        m.bone = 'wing' + n; [m.box((R * .5, R * (1.1 - .05 * i), R * .07), (q * R * (.75 + .4 * i), R * .12, H + R * .45), wc, (0, 0, q * 4), bevel=.003, mat='fur') for i in range(3)]; m.bone = 'tip' + n; [m.box((R * .3, R * (1.25 - .12 * i), R * .05), (q * R * (2.0 + .26 * i), R * (.2 + .06 * i), H + R * .45), wc if i < 3 or name != 'ptarmigan' else 'black', (0, 0, q * (6 + 5 * i)), bevel=.002, mat='fur') for i in range(5)]
        m.bone = 'leg' + n; m.rod((q * R * .35, 0, H - R * .5), (q * R * .35, 0, .012), R * .09 if feet != 'white' else R * .17, feet, seg=6, mat='fur' if feet == 'white' else 'skin'); [m.rod((q * R * .35, 0, .012), (q * R * .35 + d * R * .2, -R * .42, .008), R * .055, feet, seg=5) for d in (-1, 0, 1)]
    r.skin(m, ao_dist=R * 1.5, ao=.45); A = r.anim; w = lambda t: S(2 * PI * t); fold = dict(wingL=(0, 100, -12), wingR=(0, -100, 12), tipL=(0, 14, -158), tipR=(0, -14, 158)); fo = lambda d: dict(fold, **d)
    fold.update(wingL=(24, 0, 82, R * .02, -R * .1, -R * .2), wingR=(24, 0, -82, -R * .02, -R * .1, -R * .2), tipL=(0, 0, 168), tipR=(0, 0, -168))
    A('idle', 2.6, lambda t: fo(dict(neck=(3 * w(t), 0, 0), head=(0, 0, 26 * (1 if t > .5 else -1) * min(1, 8 * abs(w(t)))), tail=(3 * w(t * 2), 0, 0))), 22); A('look', 1.8, lambda t: fo(dict(neck=(-16, 0, 0), head=(6, 0, 30 * w(t)))), 16); A('eat', .9, lambda t: fo(dict(body=(24, 0, 0), neck=(48 + 26 * max(0, w(t * 2)), 0, 0), legL=(-24, 0, 0), legR=(-24, 0, 0), tail=(-10, 0, 0))), 16)
    def step(k): return lambda t: fo(dict(body=(0, 5 * k * w(t), 0, 0, 0, R * .06 * abs(w(t))), legL=(-30 * k * w(t), 0, 0), legR=(30 * k * w(t), 0, 0), neck=(9 * k * w(t * 2), 0, 0)))
    A('walk', .5, step(1), 12); A('trot', .34, step(1.2), 10); A('run', .26, step(1.4), 10); A('sniff', 1, lambda t: fo(dict(neck=(40, 0, 0))), 6); A('sit', 2, lambda t: fo(dict(body=(0, 0, 0, 0, 0, -R * .6))), 6); A('sleep', 3, lambda t: fo(dict(body=(0, 0, 0, 0, 0, -R * .6), neck=(10, 0, 120))), 6)
    def fly(t): a = w(t); b = w(t - .12); return dict(body=(-6, 0, 0, 0, 0, -R * .25 * a), wingL=(0, -44 * a, 0), wingR=(0, 44 * a, 0), tipL=(0, -30 * b, 0), tipR=(0, 30 * b, 0), legL=(64, 0, 0), legR=(64, 0, 0), neck=(26, 0, 0), head=(-14, 0, 0), tail=(6, 0, 0))
    A('fly', .2 if name == 'ptarmigan' else .42, fly, 14); A('howl', 1, lambda t: fo(dict(neck=(-12, 0, 0))), 4); A('attack', .6, lambda t: fo(dict(neck=(30 * w(t / 2), 0, 0))), 6)
    A('die', .8, lambda t: fo(dict(root=(0, 96 * min(1, t * 1.6), 0, R * min(1, t * 1.6), 0, R * .3))), 10); return r
def ptarmigan(): return bird('ptarmigan', .13, ('white', 'snow', 'white'), .3, .9, 'white')
def raven(): return bird('raven', .16, ('black', 'coal', 'black'), .62, 1.3, 'black')
MORE = dict(polarbear=polarbear, arcticfox=arcticfox, roedeer=roedeer, stoat=stoat, otter=otter, lynx=lynx, wolverine=wolverine, muskox=muskox, dog=dog, seal=seal, walrus=walrus, ptarmigan=ptarmigan, raven=raven)
