"""Trees, rocks, plants."""
import math
from lib import *

def _spruce(m, h, r, tiers, lean=0):
    R = m.rng
    m.cyl(.17, .09, h * .5, color='bark', seg=6)
    for i in range(tiers):
        t = i / (tiers - 1)
        z = h * (.13 + .72 * t); rr = r * (1 - t) ** .85 + .24; hh = h * .27 * (1 - t * .35)
        seg = 9 if i < tiers - 2 else 7
        bm = bmesh.new()
        tip = bm.verts.new((R.uniform(-.04, .04), R.uniform(-.04, .04), z + hh))
        ring, inner = [], []
        off = R.random() * 6
        for s in range(seg * 2):
            a = off + math.pi * s / seg; k = (1.0 if s % 2 == 0 else .72) * R.uniform(.9, 1.08)
            dz = (-.16 if s % 2 == 0 else .05) * rr * .8
            ring.append(bm.verts.new((math.cos(a) * rr * k, math.sin(a) * rr * k, z + dz)))
        c = bm.verts.new((0, 0, z + hh * .12))
        n = seg * 2
        for s in range(n):
            bm.faces.new((ring[s], ring[(s + 1) % n], tip)); bm.faces.new((ring[(s + 1) % n], ring[s], c))
        bm.normal_update()
        col = ['needle3', 'needle', 'needle2'][min(2, int(t * 3))]
        m._add(bm, Matrix.Identity(4), col, 0, .1)
    return dict(ao=.7, ao_dist=1.1)

@model
def spruce1(m): return _spruce(m, 7.2, 1.75, 6)
@model
def spruce2(m): return _spruce(m, 5.6, 1.5, 5)
@model
def spruce3(m): return _spruce(m, 8.6, 1.9, 7)
@model
def sapling(m):
    return _spruce(m, 2.1, .7, 4)

def _pine(m, h, seed):
    R = m.rng; bend = R.uniform(-.35, .35)
    pts = [Vector((bend * math.sin(i / 4 * 2.4), .2 * math.sin(i), h * i / 4)) for i in range(5)]
    for i in range(4):
        m.rod(pts[i], pts[i + 1], .2 - .035 * i, 'bark2' if i < 2 else 'barkpine', r2=.2 - .035 * (i + 1), seg=7)
    for i in range(6):
        a = i * 2.4 + R.random(); z = h * R.uniform(.55, .95); L = R.uniform(.8, 1.5) * (1.25 - z / h * .6)
        base = pts[3].lerp(pts[4], .0) if z > h * .75 else pts[2].lerp(pts[3], (z / h - .5) * 4)
        base = Vector((base.x, base.y, z)); tip = base + Vector((math.cos(a) * L, math.sin(a) * L, .35))
        m.rod(base, tip, .06, 'barkpine', r2=.03, seg=5)
        m.ico(R.uniform(.62, .85), tip, 'pine' if i % 2 else 'pine2', (1, 1, .52), sub=1, jitter=.16, vary=.1)
    m.ico(.95, pts[4] + Vector((0, 0, .1)), 'pine2', (1, 1, .6), sub=1, jitter=.16, vary=.1)
    return dict(ao=.7, ao_dist=1.2)
@model
def pine1(m): return _pine(m, 6.8, 1)
@model
def pine2(m): return _pine(m, 5.6, 2)

def _birch(m, h):
    R = m.rng; lean = R.uniform(-.3, .3)
    def fc(z0):
        return lambda f: 'birchmark' if R.random() < .16 else None
    pts = [Vector((lean * (i / 5) ** 2 * 1.5, 0, h * i / 5)) for i in range(6)]
    for i in range(5):
        d = pts[i + 1] - pts[i]; q = d.to_track_quat('Z', 'Y').to_euler()
        m.cyl(.13 - .02 * i, .13 - .02 * (i + 1), d.length, pts[i], 'birch', tuple(math.degrees(a) for a in q), seg=6, facecol=fc(i))
        m.cyl(.137 - .02 * i, .135 - .02 * i, .05, pts[i] + d * R.uniform(.3, .7), 'birchmark', tuple(math.degrees(a) for a in q), seg=6)
    for i in range(11):
        a = i * 2.4; t = R.uniform(.42, .98); z = h * t; x = lean * t * t * 1.5
        L = R.uniform(.7, 1.3) * (1.25 - t * .7)
        b = Vector((x, 0, z)); e = b + Vector((math.cos(a) * L, math.sin(a) * L, L * .9))
        m.rod(b, e, .035, 'birchmark', r2=.012, seg=4)
        for k in range(2):
            aa = a + R.uniform(-.9, .9); s = b.lerp(e, R.uniform(.45, .8))
            m.rod(s, s + Vector((math.cos(aa) * L * .5, math.sin(aa) * L * .5, L * .35)), .018, 'birchmark', r2=.006, seg=3)
    return dict(ao=.4)
@model
def birch1(m): return _birch(m, 5.6)
@model
def birch2(m): return _birch(m, 4.6)

@model
def deadtree(m):
    R = m.rng
    m.cyl(.22, .12, 2.6, color='dead', seg=7, jitter=.02); m.cyl(.12, .05, 2.0, (0, 0, 2.6), 'dead', (5, 4, 0), seg=6)
    for i in range(9):
        a = i * 2.4; z = R.uniform(1.2, 4.2); L = R.uniform(.5, 1.2) * (1.3 - z / 5)
        m.rod((0, 0, z), (math.cos(a) * L, math.sin(a) * L, z + R.uniform(-.1, .5)), .05, 'dead', r2=.012, seg=4)
@model
def stump(m):
    m.cyl(.25, .19, .34, color='bark', seg=8, cap='woodend', jitter=.015)
    for i in range(4):
        a = i * 1.6 + .4; m.rod((math.cos(a) * .15, math.sin(a) * .15, .1), (math.cos(a) * .4, math.sin(a) * .4, -.03), .07, 'bark', r2=.03, seg=5)
@model
def log(m):
    m.log((-1.0, 0, .17), (1.0, 0, .17), .17, 'bark', 8)
    m.rod((-.3, .1, .28), (-.36, .22, .42), .035, 'bark', seg=5, cap='woodend')
@model
def bush_juniper(m):
    R = m.rng
    for i in range(9):
        a = i * 2.4; r = R.uniform(.05, .5); m.cyl(R.uniform(.16, .26), .01, R.uniform(.6, 1.1), (math.cos(a) * r, math.sin(a) * r, 0), 'needle2' if i % 2 else 'needle', (math.sin(a) * -r * 40, math.cos(a) * r * 40, 0), seg=6, vary=.1)
def _bush(m, berries, c1, c2, n=16):
    R = m.rng
    for i in range(7):
        a = i * 2.4; r = .12 + .28 * (i % 3) / 2
        m.ico(R.uniform(.2, .3), (math.cos(a) * r, math.sin(a) * r, .17), c1 if i % 2 else c2, (1, 1, .8), sub=1, jitter=.2, vary=.12)
    if berries:
        for i in range(n):
            a = i * 2.39996; r = .1 + .42 * math.sqrt(i / n); z = .42 - r * .45 + R.uniform(0, .05)
            m.ico(.05, (math.cos(a) * r, math.sin(a) * r, z), berries, sub=0 if n > 20 else 1)
@model
def bush_lingon(m): _bush(m, 'berry', 'leaf', 'green')
@model
def bush_lingon_e(m): _bush(m, None, 'leaf', 'green')
@model
def bush_cloud(m): _bush(m, 'cloud', 'turf', 'leaf', 10)
@model
def bush_cloud_e(m): _bush(m, None, 'turf', 'leaf')
@model
def reeds(m):
    R = m.rng
    for i in range(16):
        a = i * 2.4; r = .4 * math.sqrt(i / 16); h = R.uniform(.7, 1.25); p = (math.cos(a) * r, math.sin(a) * r, 0)
        q = (p[0] * 1.5 + R.uniform(-.1, .1), p[1] * 1.5, h); m.rod(p, q, .018, 'straw', r2=.006, seg=3, vary=.12)
        if i % 3 == 0: m.rod((q[0] * .96, q[1] * .96, h - .1), (q[0], q[1], h + .1), .032, 'leather', seg=5)

def _rock(m, r, c, sc=(1, .85, .7), sub=2):
    m.ico(r, (0, 0, r * .25), c, sc, sub=sub, jitter=.09, flat=-r * .3, vary=.07)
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
