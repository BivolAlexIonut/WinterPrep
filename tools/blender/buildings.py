"""Construction kit (2 m grid), crafting stations and decorations."""
import math
from lib import *

# ---------- construction ----------
@model
def floor(m):
    for x in (-.85, 0, .85): m.log((x, -1.0, .02), (x, 1.0, .02), .12, 'wooddark', 6)
    for i in range(8): m.box((1.99, .242, .07), (0, -.875 + .25 * i, .115), ['wood', 'wood3', 'plank'][i % 3], vary=.08)
@model
def floor_stone(m):
    m.box((2, 2, .1), (0, 0, .06), 'stonedk')
    R = m.rng
    for i in range(4):
        for j in range(4):
            m.box((.47 * R.uniform(.88, 1), .47 * R.uniform(.88, 1), .08), (-.75 + .5 * i, -.75 + .5 * j, .115), ['stone', 'stone2', 'stone3'][(i * 3 + j) % 3], (0, 0, R.uniform(-4, 4)), bevel=.02)

LOGS = 8; LR = .15
def _logs(m, x0, x1, rows, z0=0.13, ends=(1, 1)):
    for i in rows:
        z = z0 + i * .285; e = .2 if i % 2 == 0 else .13
        m.rod((x0 - (e if ends[0] else 0), 0, z), (x1 + (e if ends[1] else 0), 0, z), LR + .008, ['wood2', 'wood', 'wood2', 'wooddark'][(i * 5 + int(x0 * 3)) % 4], seg=8, cap='woodend', vary=.06)
        if i: m.box((x1 - x0, .1, .05), ((x0 + x1) / 2, 0, z - .142), 'turf', vary=.1)
@model
def wall(m): _logs(m, -1, 1, range(LOGS))
@model
def wall_cut(m): _logs(m, -1, 1, range(2))
@model
def wall_door(m):
    _logs(m, -1, -.5, range(LOGS - 1), ends=(1, 0)); _logs(m, .5, 1, range(LOGS - 1), ends=(0, 1)); _logs(m, -1, 1, [7])
    for x in (-.5, .5): m.box((.1, .4, 2.02), (x, 0, 1.0), 'red', bevel=.012)
    m.box((1.1, .4, .12), (0, 0, 2.03), 'red', bevel=.012); m.box((1.0, .34, .05), (0, 0, .02), 'wooddark')
@model
def wall_door_cut(m):
    _logs(m, -1, -.5, range(2), ends=(1, 0)); _logs(m, .5, 1, range(2), ends=(0, 1))
    for x in (-.5, .5): m.box((.1, .4, .6), (x, 0, .3), 'red', bevel=.012)
@model
def door(m):
    """origin at hinge (x=0) opening leaf along +X"""
    for i in range(4): m.box((.215, .07, 1.92), (.12 + .222 * i, 0, 1.0), 'red' if i % 2 else 'red2')
    for z in (.4, 1.55): m.box((.86, .1, .12), (.45, 0, z), 'wooddark'); m.box((.4, .115, .05), (.24, 0, z), 'irondk')
    m.rod((.78, -.09, 1.0), (.78, .09, 1.0), .035, 'irondk')
    m.box((.16, .09, .16), (.45, 0, 1.6), 'glow', (0, 45, 0), glow=.5)
@model
def wall_window(m):
    _logs(m, -1, 1, range(3)); _logs(m, -1, -.45, range(3, 6), ends=(1, 0)); _logs(m, .45, 1, range(3, 6), ends=(0, 1)); _logs(m, -1, 1, [6, 7])
    for x in (-.45, .45): m.box((.09, .4, .92), (x, 0, 1.28), 'white', bevel=.01)
    for z in (.84, 1.72): m.box((1.05, .42, .09), (0, 0, z), 'white', bevel=.01)
    m.box((.05, .1, .84), (0, 0, 1.28), 'white'); m.box((.84, .1, .05), (0, 0, 1.28), 'white')
    m.box((.82, .03, .82), (0, 0, 1.28), 'glow', glow=.55, vary=0)
@model
def fence(m):
    for x in (-.8, 0, .8): m.rod((x, -.06, 0), (x + .05, -.05, 1.05), .045, 'wooddark', seg=5); m.rod((x, .08, 0), (x - .02, .06, 1.0), .045, 'wooddark', seg=5)
    for i in range(5): m.rod((-1.05, 0, .15 + .17 * i), (1.0, 0, .42 + .15 * i), .038, 'dead' if i % 2 else 'wood2', seg=5)
@model
def palisade(m):
    for i in range(7):
        x = -.857 + .286 * i; h = 1.9 + m.rng.uniform(-.12, .12)
        m.rod((x, 0, 0), (x, 0, h), .145, 'bark2', seg=7); m.rod((x, 0, h), (x, 0, h + .28), .145, 'woodend', r2=0, seg=7)
    m.rod((-1, .14, 1.3), (1, .14, 1.3), .06, 'wooddark'); m.rod((-1, .14, .5), (1, .14, .5), .06, 'wooddark')

RISE = 1.1
def snowcap(m, w, y0, y1, z0, z1, th=.15, eave=False, sides=False, top=False, nx=10, ny=10, icicles=0):
    """a thick rounded blanket of snow on a slope; edges that meet a neighbour stay flat so tiles join"""
    V, F = [], []; R = m.rng; s0 = R.random() * 40; edge = lambda t: math.sqrt(max(0, 1 - (1 - min(1, t)) ** 2))
    for j in range(ny + 1):
        for i in range(nx + 1):
            u, v = i / nx, j / ny; ov = 0 if sides else .012; x = -(w + ov) + 2 * (w + ov) * u; y = y0 + (y1 - y0 + .012) * v; z = z0 + (z1 - z0) * v; win = min(1, min(u, 1 - u) * 5) * min(1, (v if not eave else 1) * 5) * min(1, (1 - v if not top else 1) * 5); h = th * (1 + .75 * win * noise.noise((x * 1.3 + s0, y * 1.3, 0)) + .2 * win * noise.noise((x * 4 + s0, y * 4, 3)))
            if eave: h *= edge(v * 5 + .05); y -= .07 * (1 - min(1, v * 6)) * (1 + .6 * noise.noise((x * 3 + s0, 0, 0)))
            if sides: h *= edge(min(u, 1 - u) * 9 + .05)
            if top: h *= edge((1 - v) * 9 + .3)
            V.append((x, y, z + h))
    n = nx + 1
    for j in range(ny):
        for i in range(nx): a = j * n + i; F.append((a, a + 1, a + n + 1, a + n))
    def skirt(ids):
        for a, b in zip(ids, ids[1:]): k = len(V); V.extend([(V[a][0], V[a][1], V[a][2] - th * 1.0), (V[b][0], V[b][1], V[b][2] - th * 1.0)]); F.append((b, a, k, k + 1))
    skirt([i for i in range(n)]); skirt([ny * n + i for i in range(nx, -1, -1)]); skirt([j * n for j in range(ny, -1, -1)]); skirt([j * n + nx for j in range(ny + 1)])
    m.poly(V, F, 'snow', vary=.01)
    for i in range(icicles): x = -w * .94 + 1.88 * w * (i + R.random()) / icicles; L = R.uniform(.08, .34); r = .011 + L * .045; m.rod((x, y0 - .045, z0 + .05), (x, y0 - .05, z0 + .05 - L), r, 'ice', r2=.0015, seg=5, mat='plain', vary=.02)
def _slab(m, y0, y1, z0, z1, over_x=0, eave=False, snow=True):
    """boards, birch bark, living turf and a season of snow"""
    w = 1 + over_x
    def pr(d0, d1, c, xw, vary=.05):
        v = [(-xw, y0, z0 + d0), (xw, y0, z0 + d0), (xw, y1, z1 + d0), (-xw, y1, z1 + d0), (-xw, y0, z0 + d1), (xw, y0, z0 + d1), (xw, y1, z1 + d1), (-xw, y1, z1 + d1)]; m.poly(v, [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (2, 3, 7, 6), (1, 2, 6, 5), (3, 0, 4, 7)], c, vary=vary)
    pr(0, .07, 'wood', w); pr(.07, .1, 'barkpine', w * .999); pr(.1, .235, 'turf2', w * .998)
    if eave:
        for i in range(12): x = -w * .95 + 1.9 * w * (i + m.rng.random()) / 12; m.card(6, (x, y0 + .03, z0 + .17), (m.rng.uniform(-.4, .4), -1, .25), m.rng.uniform(.2, .34), W=.94, droop=.3, fold=.03, shade=(.6, .9), rows=2, nrm=Vector((x, y0 + .4, z0 - .4)), crop=.03)
    snowcap(m, w, y0 + (.05 if eave else 0), y1, z0 + .235, z1 + .235, .14, eave, icicles=11 if eave else 0, nx=9, ny=9)
@model
def roof_slope(m): _slab(m, -1, 1, 0, RISE); return dict(ground=False)
@model
def roof_eave(m):
    k = .38; _slab(m, -1 - k, 1, -RISE / 2 * k, RISE, eave=True); m.log((-1, -1 - k, .16 - RISE / 2 * k), (1, -1 - k, .16 - RISE / 2 * k), .09, 'birch'); return dict(ground=False)
@model
def roof_ridge(m):
    _slab(m, -1, 0, 0, RISE / 2); m.push(rot=(0, 0, 180)); _slab(m, -1, 0, 0, RISE / 2); m.pop(); m.rod((-1, 0, RISE / 2 + .27), (1, 0, RISE / 2 + .27), .16, 'snow', seg=7); return dict(ground=False)
@model
def roof_ridge_eave(m):
    k = .38
    for a in (0, 180):
        m.push(rot=(0, 0, a)); _slab(m, -1 - k, 0, -RISE / 2 * k, RISE / 2, eave=True); m.log((-1, -1 - k, .16 - RISE / 2 * k), (1, -1 - k, .16 - RISE / 2 * k), .09, 'birch'); m.pop()
    m.rod((-1, 0, RISE / 2 + .27), (1, 0, RISE / 2 + .27), .16, 'snow', seg=7); return dict(ground=False)
@model
def roof_cap(m):
    """ridge log for where two slopes meet at a cell edge"""
    m.rod((-1, 0, .07), (1, 0, .07), .17, 'snow', seg=7); return dict(ground=False)
def _gable(m, zfun):
    """gable in the YZ plane at x=0, logs along Y, clipped by roof profile zfun(y)"""
    import itertools
    z = .13
    while True:
        ys = [y / 20 - 1 for y in range(41) if zfun(y / 20 - 1) > z + .1]
        if not ys: break
        m.rod((0, ys[0], z), (0, ys[-1], z), LR, 'wood2' if int(z * 10) % 2 else 'wood', seg=8, cap='woodend'); z += .285
    return dict(ground=False)
@model
def gable_slope(m): return _gable(m, lambda y: (y + 1) / 2 * RISE)
@model
def gable_ridge(m): return _gable(m, lambda y: (1 - abs(y)) * RISE / 2)
@model
def gable_fill(m):
    for i in range(4): m.rod((0, -1, .13 + i * .275), (0, 1, .13 + i * .275), LR, 'wood2' if i % 2 else 'wood', seg=8)
    return dict(ground=False)
@model
def bargeboard(m):
    """decorated edge board running up a slope at a gable; joined with roof_slope"""
    m.poly([(-.05, -1, 0), (.05, -1, 0), (.05, 1, RISE), (-.05, 1, RISE), (-.05, -1, .3), (.05, -1, .3), (.05, 1, RISE + .3), (-.05, 1, RISE + .3)],
           [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (2, 3, 7, 6), (1, 2, 6, 5), (3, 0, 4, 7)], 'red'); return dict(ground=False)

# ---------- fire & stations ----------
def _ring(m, r, n, c=('stone', 'stone2', 'stone3'), s=.14):
    for i in range(n):
        a = 2 * math.pi * i / n; m.ico(s * m.rng.uniform(.85, 1.15), (math.cos(a) * r, math.sin(a) * r, s * .35), c[i % 3], (1, 1, .8), jitter=.1)
@model
def campfire(m):
    _ring(m, .5, 10); m.cyl(.42, .36, .05, color='coal', seg=9)
    for i in range(5):
        a = math.radians(72 * i); m.rod((math.cos(a) * .36, math.sin(a) * .36, .05), (-math.cos(a) * .04, -math.sin(a) * .04, .4), .055, 'bark', seg=6, cap='woodend')
@model
def hearth(m):
    """peis: open stone fireplace with chimney against a wall (back at +Y)"""
    R = m.rng
    m.box((1.7, 1.0, .22), (0, 0, .11), 'stone2', bevel=.03)
    for s in (-1, 1):
        for i in range(4): m.box((.34, .72, .26), (s * .62, .12, .35 + .26 * i), ['stone', 'stone3', 'stone2'][(i + (s > 0)) % 3], (0, 0, R.uniform(-2, 2)), bevel=.03)
    for i in range(4): m.box((1.0, .22, .26), (0, .38, .35 + .26 * i), 'stonedk', bevel=.02)
    m.box((1.75, .86, .16), (0, .06, 1.34), 'wooddark', bevel=.02)
    for i in range(3): m.box((1.4 - .22 * i, .74 - .05 * i, .3), (0, .12, 1.56 + .3 * i), ['stone', 'stone2', 'stone3'][i], bevel=.03)
    for i in range(6): m.box((.72, .56, .3), (0, .14, 2.46 + .3 * i), ['stone2', 'stone', 'stone3'][i % 3], (0, 0, R.uniform(-2, 2)), bevel=.03)
    m.box((.86, .7, .1), (0, .14, 4.2), 'stonedk', bevel=.02); m.box((.4, .3, .06), (0, .14, 4.24), 'coal')
    m.log((-.35, -.02, .3), (.35, -.02, .3), .075, 'bark', 6); m.log((-.3, .14, .3), (.32, .12, .3), .075, 'bark', 6); m.log((-.25, .06, .43), (.28, .06, .43), .07, 'birch', 6)
@model
def stove(m):
    """tall cast-iron jotul-style stove"""
    m.box((1.0, .9, .06), (0, 0, .03), 'stone2')
    for x in (-.28, .28):
        for y in (-.18, .22): m.rod((x, y, .05), (x * .9, y * .9, .25), .035, 'irondk')
    m.box((.74, .56, .62), (0, .02, .56), 'irondk', bevel=.03); m.box((.8, .62, .07), (0, .02, .9), 'iron', bevel=.015); m.box((.62, .46, .5), (0, .04, 1.18), 'irondk', bevel=.03); m.box((.7, .54, .07), (0, .04, 1.46), 'iron', bevel=.015)
    m.box((.4, .03, .26), (0, -.27, .56), 'flame2', glow=.75); 
    for x in (-.13, 0, .13): m.box((.03, .05, .3), (x, -.28, .56), 'iron')
    m.cyl(.09, .09, 2.9, (0, .06, 1.48), 'irondk', seg=8); m.cyl(.16, .02, .16, (0, .06, 4.38), 'irondk', seg=8)
    m.cyl(.11, .08, .16, (.14, -.02, .93), 'blue', seg=7) 
@model
def torchpost(m):
    m.log((0, 0, 0), (0, 0, 1.5), .06, 'bark2', 6); m.cyl(.07, .13, .2, (0, 0, 1.45), 'irondk', seg=7); m.cyl(.1, .1, .08, (0, 0, 1.62), 'ember', seg=6, glow=.8)
@model
def workbench(m):
    for i in range(4): m.box((1.6, .19, .09), (0, -.3 + .2 * i, .84), ['wood', 'plank', 'wood3'][i % 3], vary=.08)
    for x in (-.68, .68):
        for y in (-.28, .28): m.box((.12, .12, .8), (x, y, .4), 'wooddark')
    m.box((1.4, .5, .05), (0, 0, .28), 'wood2'); m.box((1.6, .06, .5), (0, .38, 1.12), 'wood2')
    m.rod((-.5, .33, 1.0), (-.5, .33, 1.3), .02, 'wood3'); m.box((.16, .06, .09), (-.5, .33, 1.3), 'iron')
    m.box((.5, .015, .13), (.05, .33, 1.15), 'steel', (0, 8, 0)); m.box((.14, .04, .16), (.36, .33, 1.13), 'wood3')
    m.cyl(.1, .08, .12, (.55, .1, .89), 'red', seg=8); m.log((-.45, -.05, .95), (-.05, -.1, .95), .06, 'birch', 6); m.box((.3, .1, .06), (.25, -.18, .92), 'woodend', (0, 0, 14))
@model
def choppingblock(m):
    m.cyl(.36, .32, .5, color='bark2', seg=9, cap='woodend'); m.push((.05, 0, .5), (0, 28, 20)); m.rod((0, 0, -.02), (.0, 0, .72), .025, 'wood3'); m.box((.24, .05, .14), (.06, 0, .04), 'steel', taper=(.7, 1)); m.pop()
    for i, (x, y, a) in enumerate([(.5, .2, 10), (.45, -.25, 60), (-.5, .1, -30), (-.3, -.45, 15)]): m.push((x, y, .06), (0, 0, a)); m.box((.42, .13, .1), color='woodend' if i % 2 else 'wood3', taper=(1, .4)); m.pop()
@model
def forge(m):
    for i in range(3): m.box((1.5 - .06 * i, 1.1 - .06 * i, .27), (0, 0, .14 + .26 * i), ['stone2', 'stone', 'stone3'][i], bevel=.04)
    m.box((.8, .6, .08), (-.15, -.05, .83), 'coal'); 
    for i in range(7): m.ico(.09, (-.15 + math.cos(i * 2.4) * .22, -.05 + math.sin(i * 2.4) * .16, .88), 'ember' if i % 2 else 'coal', sub=0, glow=.8 if i % 2 else 0)
    m.box((1.1, .5, .7), (-.15, .42, 1.2), 'stone2', bevel=.04, taper=(.6, .8)); m.box((.5, .4, 1.5), (-.15, .42, 2.2), 'stone', bevel=.03)
    m.box((.3, .5, .34), (.62, 0, .98), 'leather', taper=(.5, .8)); m.rod((.62, -.2, 1.1), (.62, -.6, 1.25), .025, 'wood3')
    m.cyl(.2, .17, .4, (.35, -.85, 0), 'bark2', seg=8, cap='woodend'); m.box((.42, .16, .14), (.35, -.85, .5), 'irondk', bevel=.02); m.rod((.55, -.85, .52), (.75, -.85, .54), .06, 'irondk', r2=.01)
@model
def dryingrack(m):
    for s in (-1, 1): m.rod((s * .95, -.45, 0), (s * .85, 0, 1.75), .05, 'bark2'); m.rod((s * .95, .45, 0), (s * .85, 0, 1.75), .05, 'bark2'); m.rod((s * .9, -.3, .6), (s * .9, .3, .6), .035, 'bark2')
    m.rod((-1.1, 0, 1.7), (1.1, 0, 1.7), .05, 'birch'); m.rod((-1.0, -.17, 1.12), (1.0, -.17, 1.12), .035, 'wood2'); m.rod((-1.0, .17, 1.12), (1.0, .17, 1.12), .035, 'wood2')
@model
def dry_fish(m):
    m.extrude([(-.03, 0), (.03, 0), (.09, -.12), (.07, -.3), (.02, -.42), (.08, -.52), (-.08, -.52), (-.02, -.42), (-.07, -.3), (-.09, -.12)], .04, color='dried'); return dict(ground=False)
@model
def dry_meat(m):
    m.extrude([(-.06, 0), (.06, 0), (.08, -.25), (.02, -.42), (-.07, -.3)], .05, color='meat'); return dict(ground=False)
@model
def chest(m):
    m.box((1.0, .58, .42), (0, 0, .25), 'blue', bevel=.02)
    m.cyl(.29, .29, 1.02, (-.51, 0, .46), 'blue', (0, 90, 0), seg=10)
    for x in (-.46, 0, .46): m.box((.07, .61, .45), (x, 0, .25), 'irondk'); m.cyl(.305, .305, .07, (x - .035, 0, .46), 'irondk', (0, 90, 0), seg=10)
    m.box((.14, .06, .16), (0, -.3, .44), 'gold'); 
    for x in (-.24, .24):
        for i in range(6):
            a = i * math.pi / 3; m.ico(.035, (x + math.cos(a) * .07, -.292, .25 + math.sin(a) * .07), 'red' if i % 2 else 'cream', (1, .3, 1), sub=0)
        m.ico(.035, (x, -.295, .25), 'yellow', (1, .3, 1), sub=0)
@model
def bed(m):
    for x in (-.52, .52): m.box((.08, 1.95, .3), (x, 0, .3), 'wood', bevel=.01)
    m.box((1.1, .1, .95), (0, .97, .48), 'wood2', bevel=.02); m.box((1.1, .1, .6), (0, -.97, .3), 'wood2', bevel=.02)
    m.cyl(.16, .16, .1, (0, .93, .74), 'red', (90, 0, 0), seg=8)
    m.mat = 'weave'; m.box((.96, 1.84, .2), (0, 0, .36), 'cream', bevel=.05); m.mat = 'selbu'; m.box((1.0, 1.25, .13), (0, -.28, .48), 'red', bevel=.06); m.mat = 'knit'
    for y in (-.75, -.45, -.15): m.box((1.01, .07, .14), (0, y, .48), 'white', bevel=.02)
    m.mat = 'weave'; m.box((.7, .36, .16), (0, .68, .5), 'white', bevel=.075); m.mat = 'fur'; m.box((1.02, .24, .15), (0, .34, .5), 'furlt', bevel=.06); m.mat = None
@model
def bedroll(m):
    m.box((.8, 1.85, .08), (0, 0, .05), 'hide', bevel=.03); m.box((.72, 1.2, .08), (0, -.25, .1), 'furdk', bevel=.03); m.cyl(.13, .13, .7, (-.35, .75, .15), 'furlt', (0, 90, 0), seg=8)
@model
def sled(m):
    """pulk - cargo sled"""
    for x in (-.34, .34):
        m.box((.06, 1.7, .06), (x, .1, .06), 'wood3'); m.rod((x, -.74, .06), (x * .9, -1.02, .34), .035, 'wood3')
        for y in (-.5, .1, .7): m.rod((x, y, .08), (x, y, .3), .03, 'wooddark')
    for i in range(4): m.box((.17, 1.6, .05), (-.27 + .18 * i, .1, .32), 'wood' if i % 2 else 'wood3')
    m.rod((-.31, -1.02, .34), (.31, -1.02, .34), .035, 'wood3'); m.box((.8, .06, .3), (0, .88, .46), 'red'); m.rod((-.4, -.6, .5), (-.4, .85, .5), .025, 'rope'); m.rod((.4, -.6, .5), (.4, .85, .5), .025, 'rope')
@model
def sled_load(m):
    m.log((-.18, -.55, .45), (-.18, .75, .45), .12, 'bark'); m.log((.12, -.5, .45), (.12, .8, .45), .13, 'birch'); m.box((.5, .5, .26), (0, .3, .66), 'leather', bevel=.06); m.box((.56, .1, .3), (0, .3, .66), 'rope', bevel=.02); return dict(ground=False)
@model
def snare(m):
    m.rod((0, 0, 0), (.05, .05, .75), .03, 'bark2', r2=.015); m.rod((.05, .05, .75), (.4, 0, .5), .015, 'bark2', r2=.01); m.rod((.4, 0, .5), (.4, 0, .28), .008, 'rope')
    for i in range(8):
        a = i * math.pi / 4; b = a + math.pi / 4; m.rod((.4 + .12 * math.cos(a), 0, .16 + .12 * math.sin(a)), (.4 + .12 * math.cos(b), 0, .16 + .12 * math.sin(b)), .008, 'rope', seg=4)
@model
def snare_full(m):
    REG['snare'](m); m.ico(.17, (.42, .05, .1), 'white', (1.5, .8, .7), jitter=.06); m.ico(.08, (.68, .03, .12), 'white'); m.rod((.68, .06, .15), (.8, .2, .13), .025, 'white'); 
@model
def icehole(m):
    m.cyl(.44, .44, .02, (0, 0, .012), 'navy', seg=12, vary=0)
    for i in range(12):
        a = i * math.pi / 6; m.ico(.11, (math.cos(a) * .5, math.sin(a) * .5, .03), 'ice' if i % 3 else 'snow', (1, 1, .6), sub=0, jitter=.2)
    return dict(ground=False)
@model
def varde(m):
    """beacon: stacked timber cone on a cairn"""
    R = m.rng
    for k in range(3):
        n = 11 - 2 * k
        for i in range(n):
            a = 2 * math.pi * i / n + k * .3; r = 1.25 - .28 * k; m.ico(.3, (math.cos(a) * r, math.sin(a) * r, .16 + .32 * k), ['stone', 'stone2', 'stone3'][i % 3], (1.1, 1, .75), (0, 0, math.degrees(a)), jitter=.12)
    m.cyl(1.2, .75, .9, color='stonedk', seg=10)
@model
def varde_wood(m):
    for i in range(9):
        a = 2 * math.pi * i / 9; m.log((math.cos(a) * .72, math.sin(a) * .72, .85), (math.cos(a) * .1, math.sin(a) * .1, 3.0), .1, 'bark2' if i % 2 else 'birch', 6)
    m.cyl(.5, .1, 1.6, (0, 0, .9), 'wooddark', seg=7); return dict(ground=False)

# ---------- decor ----------
@model
def table(m):
    for i in range(3): m.box((1.5, .27, .07), (0, -.28 + .28 * i, .74), ['wood', 'wood3', 'plank'][i])
    for s in (-.55, .55): m.box((.1, .7, .08), (s, 0, .67), 'wooddark'); m.box((.09, .14, .66), (s, .2, .34), 'wood2', (12, 0, 0)); m.box((.09, .14, .66), (s, -.2, .34), 'wood2', (-12, 0, 0))
    m.box((1.1, .06, .08), (0, 0, .3), 'wooddark'); m.box((.44, .82, .012), (0, 0, .782), 'red', vary=0, mat='weave')
    for y in (-.32, .32): m.box((.45, .05, .014), (0, y, .783), 'white')
    m.cyl(.05, .05, .13, (0, 0, .79), 'cream', seg=7); m.ico(.03, (0, 0, .95), 'flame', (1, 1, 1.7), glow=.95)
@model
def chair(m):
    m.box((.48, .44, .06), (0, 0, .39), 'wood', bevel=.014)
    for x in (-.19, .19): m.box((.05, .05, .37), (x, -.17, .185), 'wood2', bevel=.008); m.box((.05, .05, .94), (x, .19, .47), 'wood2', bevel=.008)
    m.box((.42, .04, .22), (0, .2, .8), 'blue', bevel=.018); m.box((.4, .04, .07), (0, .2, .58), 'wood2'); m.box((.36, .03, .04), (0, -.17, .16), 'wood3')
@model
def bench(m):
    m.log((-.75, 0, .27), (.75, 0, .27), .17, 'birch', 8); m.box((1.5, .34, .05), (0, 0, .415), 'woodend', bevel=.012)
    for x in (-.5, .5): m.log((x, -.2, .13), (x, .2, .13), .13, 'bark', 7)
@model
def rockingchair(m):
    REG['chair'](m.push((0, 0, .06))); m.pop()
    for x in (-.2, .2):
        p = [(x, -.45, .12), (x, -.2, .04), (x, .1, .03), (x, .4, .1), (x, .55, .18)]
        for a, b in zip(p, p[1:]): m.rod(a, b, .028, 'wooddark')
        m.rod((x * 1.2, -.18, .72), (x * 1.2, .2, .74), .025, 'wood3'); m.rod((x * 1.2, -.17, .5), (x * 1.2, -.17, .72), .02, 'wood3')
    m.box((.46, .42, .06), (0, 0, .5), 'furlt', bevel=.028, mat='fur'); m.box((.42, .08, .46), (0, .18, .78), 'furlt', bevel=.036, mat='fur')
@model
def rug(m):
    """selburose rug"""
    m.mat = 'knit'; m.box((1.7, 1.15, .02), (0, 0, .012), 'red2', vary=0)
    z = .026; k = .044
    pat = ["....x....x....", "...xxx..xxx...", "..xxxxxxxxxx..", "x..xxxxxxxx..x", "xx..xxxxxx..xx", "xxx..xxxx..xxx", "xxxx..xx..xxxx"]
    pat = pat + pat[::-1]
    for r, row in enumerate(pat):
        for c, ch in enumerate(row):
            if ch == 'x': x, y = (c - 6.5) * k, (r - 6.5) * k; m.poly([(x - k / 2, y - k / 2, z), (x + k / 2, y - k / 2, z), (x + k / 2, y + k / 2, z), (x - k / 2, y + k / 2, z)], [(0, 1, 2, 3)], 'white', vary=0)
    for s in (-1, 1):
        for i in range(9): m.box((.07, .07, .01), (s * .62, (i - 4) * .11, z), 'white', (0, 0, 45), vary=0)
        for i in range(12): m.box((.08, .03, .012), (s * .89, (i - 5.5) * .09, .01), 'cream')
        m.box((.03, 1.05, .01), (s * .75, 0, z), 'navy', vary=0); m.box((.03, 1.05, .01), (s * .5, 0, z), 'navy', vary=0)
    return dict(ao=0)
def _pelt(m, c, c2, s=1):
    pts = [(0, .85), (.22, .7), (.3, .5), (.62, .62), (.7, .42), (.42, .22), (.4, -.25), (.66, -.5), (.6, -.72), (.3, -.56), (.1, -.7), (0, -.95), (-.1, -.7), (-.3, -.56), (-.6, -.72), (-.66, -.5), (-.4, -.25), (-.42, .22), (-.7, .42), (-.62, .62), (-.3, .5), (-.22, .7)]
    m.extrude([(x * s, y * s) for x, y in pts], .035, (0, 0, .02), c, (-90, 0, 0)); m.extrude([(x * s * .55, y * s * .7) for x, y in pts], .02, (0, 0, .045), c2, (-90, 0, 0)); return dict(ao=.2)
@model
def rug_hide(m): return _pelt(m, 'furlt', 'fur')
@model
def rug_bear(m):
    _pelt(m, 'furdk', 'leather2', 1.25); m.ico(.24, (0, -1.1, .16), 'furdk', (1, 1.1, .8), jitter=.04); m.box((.18, .2, .12), (0, -1.32, .12), 'leather', bevel=.03); m.ico(.045, (0, -1.43, .15), 'black')
    for s in (-1, 1): m.ico(.07, (s * .17, -1.0, .33), 'furdk'); m.ico(.025, (s * .1, -1.29, .24), 'black')
@model
def shelf(m):
    """hangs on wall: back plane y=0 facing -Y"""
    for z in (1.15, 1.55): m.box((1.2, .26, .05), (0, -.15, z), 'wood')
    for x in (-.55, .55): m.box((.05, .24, .55), (x, -.14, 1.35), 'wooddark')
    for i, (x, c) in enumerate([(-.4, 'red'), (-.24, 'blue'), (.02, 'cream'), (.2, 'green')]): m.cyl(.06, .05, .13, (x, -.15, 1.575), c, seg=7)
    for i in range(6): m.box((.05, .17, .22 + .03 * (i % 2)), (-.42 + .062 * i, -.14, 1.29), ['red2', 'navy', 'green', 'leather', 'yellow', 'cream'][i])
    m.cyl(.09, .11, .1, (.25, -.15, 1.175), 'iron', seg=8); return dict(ground=False)
@model
def bookshelf(m):
    m.box((1.1, .34, .06), (0, 0, .05), 'wooddark'); 
    for x in (-.52, .52): m.box((.06, .34, 1.7), (x, 0, .86), 'wood2')
    m.box((1.04, .03, 1.65), (0, .15, .86), 'wooddark')
    for k in range(4):
        z = .1 + .42 * k; m.box((1.04, .32, .04), (0, 0, z), 'wood')
        if k == 3: break
        x = -.46
        while x < .42:
            w = m.rng.uniform(.045, .08); h = m.rng.uniform(.22, .32); m.box((w, .2, h), (x + w / 2, -.02, z + .02 + h / 2), m.rng.choice(['red', 'navy', 'green', 'leather', 'yellow', 'cream', 'blue']), (0, m.rng.choice([0, 0, 0, 7]), 0)); x += w + .008
    m.box((1.16, .38, .06), (0, 0, 1.72), 'wood2')
@model
def cupboard(m):
    """rosemaling cupboard"""
    m.box((1.1, .5, 1.7), (0, 0, .88), 'blue', bevel=.02); m.box((1.22, .6, .1), (0, 0, 1.76), 'red', bevel=.02); m.box((1.2, .58, .1), (0, 0, .06), 'red', bevel=.02)
    for x in (-.26, .26):
        for z in (.52, 1.25):
            m.box((.44, .03, .6), (x, -.255, z), 'navy', bevel=.01)
            for i in range(6):
                a = i * math.pi / 3 + .3; m.ico(.06, (x + math.cos(a) * .1, -.272, z + math.sin(a) * .13), 'red' if i % 2 else 'cream', (.8, .2, 1.1), (0, -math.degrees(a), 0), sub=1)
            m.ico(.05, (x, -.28, z), 'yellow', (1, .3, 1)); 
            for s in (-1, 1): m.ico(.05, (x + s * .13, -.272, z - s * .2), 'green', (.6, .2, 1.4), (0, 40 * s, 0))
    for x in (-.03, .03): m.ico(.025, (x, -.28, .9), 'gold')
@model
def antlers(m):
    """wall trophy"""
    m.extrude([(0, -.28), (.2, -.05), (.18, .2), (0, .28), (-.18, .2), (-.2, -.05)], .06, (0, -.03, 1.6), 'wooddark')
    m.box((.14, .14, .16), (0, -.12, 1.62), 'bone', taper=(1.2, 1))
    for s in (-1, 1):
        p = [(s * .06, -.14, 1.7), (s * .32, -.2, 1.86), (s * .44, -.24, 2.12), (s * .36, -.28, 2.38)]
        for a, b in zip(p, p[1:]): m.rod(a, b, .032, 'bone', r2=.026, seg=5)
        m.rod(p[1], (s * .28, -.36, 2.06), .02, 'bone', r2=.006, seg=4); m.rod(p[2], (s * .64, -.26, 2.3), .02, 'bone', r2=.006, seg=4); m.rod(p[2], (s * .3, -.34, 2.22), .018, 'bone', r2=.006, seg=4)
    return dict(ground=False)
@model
def painting(m):
    """fjord landscape"""
    y = -.05
    m.box((.96, .06, .7), (0, -.03, 1.55), 'gold', bevel=.02); m.box((.82, .02, .56), (0, y - .01, 1.55), 'ice', vary=0)
    m.extrude([(-.41, -.08), (-.2, .16), (-.08, .02), (.12, .2), (.41, -.08)], .012, (0, y - .025, 1.55), 'stone2'); m.extrude([(-.27, .08), (-.2, .16), (-.15, .1)], .014, (0, y - .03, 1.55), 'snow'); m.extrude([(.03, .11), (.12, .2), (.2, .12)], .014, (0, y - .03, 1.55), 'snow')
    m.box((.82, .012, .2), (0, y - .03, 1.37), 'blue', vary=0); m.box((.1, .02, .07), (.14, y - .035, 1.47), 'red'); m.extrude([(-.07, 0), (.07, 0), (0, .06)], .02, (.14, y - .035, 1.505), 'irondk'); return dict(ground=False, ao=.2)
@model
def banner(m):
    m.rod((-.4, -.06, 2.0), (.4, -.06, 2.0), .025, 'wood3'); m.extrude([(-.33, -1.15), (0, -.95), (.33, -1.15), (.33, 0), (-.33, 0)], .02, (0, -.06, 1.98), 'navy', mat='weave')
    m.extrude([(-.2, -.5), (0, -.72), (.2, -.5), (0, -.28)], .03, (0, -.062, 1.98), 'white'); m.extrude([(-.12, -.5), (0, -.63), (.12, -.5), (0, -.37)], .036, (0, -.063, 1.98), 'red')
    for z in (-.12, -.9): m.box((.62, .03, .05), (0, -.062, 1.98 + z), 'yellow')
    return dict(ground=False)
@model
def wreath(m):
    for i in range(12):
        a = i * math.pi / 6; [m.card(4 if k else 0, (math.cos(a) * .24, -.07, 1.6 + math.sin(a) * .24), (-math.sin(a) + .5 * k * math.cos(a), -.25, math.cos(a) + .5 * k * math.sin(a)), .24, up=(0, -1, 0), W=.6, droop=0, fold=.15, shade=(.6, 1), rows=2) for k in (-1, 0, 1)]
        if i % 2: m.ico(.035, (math.cos(a) * .24, -.15, 1.6 + math.sin(a) * .24), 'berry')
    m.box((.2, .05, .12), (0, -.13, 1.37), 'red', bevel=.03); return dict(ground=False)
@model
def starlamp(m):
    """paper advent star"""
    for i in range(7):
        a = 2 * math.pi * i / 7; m.push((0, -.12, 1.7), (0, math.degrees(a), 0)); m.cyl(.11, .001, .34, color='glow' if i % 2 else 'flame', seg=4, glow=.75); m.pop()
    m.ico(.13, (0, -.12, 1.7), 'glow', glow=.85); return dict(ground=False)
@model
def candle(m):
    m.cyl(.11, .11, .03, color='iron', seg=8); m.cyl(.045, .04, .22, (0, 0, .03), 'cream', seg=7); m.ico(.035, (0, 0, .3), 'flame', (1, 1, 1.8), glow=.95)
    m.cyl(.035, .03, .14, (.09, .02, .03), 'cream', seg=7); m.ico(.03, (.09, .02, .21), 'flame', (1, 1, 1.8), glow=.95)
@model
def lantern(m):
    m.box((.2, .2, .04), (0, 0, .03), 'irondk'); m.box((.13, .13, .2), (0, 0, .15), 'glow', glow=.8)
    for x in (-.08, .08):
        for y in (-.08, .08): m.rod((x, y, .03), (x, y, .27), .012, 'irondk', seg=4)
    m.cyl(.14, .03, .1, (0, 0, .26), 'irondk', seg=4, rot=(0, 0, 45)); m.rod((-.05, 0, .36), (.05, 0, .42), .01, 'irondk')
@model
def lanternpost(m):
    m.log((0, 0, 0), (0, 0, 1.8), .06, 'wooddark', 6); m.rod((0, 0, 1.7), (0, -.4, 1.7), .035, 'wooddark'); m.push((0, -.36, 1.24)); REG['lantern'](m); m.pop()
@model
def snowlantern(m):
    """snolykt: a pile of snowballs with a light inside"""
    z = .11
    for k in range(5):
        n = [9, 8, 6, 4, 1][k]; r = [.38, .32, .23, .13, 0][k]
        for i in range(n):
            a = 2 * math.pi * i / n + k * .35; m.ico(.115, (math.cos(a) * r, math.sin(a) * r, z), 'snow', jitter=.04)
        z += .165
    m.ico(.15, (0, 0, .22), 'flame', glow=.95); return dict(ao=.35)
@model
def snowman(m):
    m.ico(.46, (0, 0, .38), 'snow', jitter=.03); m.ico(.33, (0, 0, .98), 'snow', jitter=.03); m.ico(.23, (0, 0, 1.42), 'snow', jitter=.03); m.mat = None
    m.cyl(.045, 0, .26, (0, -.2, 1.42), 'cloud', (90, 0, 0), seg=6)
    for s in (-1, 1): m.ico(.028, (s * .08, -.21, 1.5), 'coal'); m.rod((s * .28, 0, 1.05), (s * .75, -.08, 1.3), .02, 'bark2')
    for z in (.85, 1.0, 1.13): m.ico(.028, (0, -.33 + abs(z - .98) * .2, z), 'coal')
    m.cyl(.24, .24, .09, (0, 0, 1.2), 'red', seg=10); m.box((.1, .05, .34), (.12, -.27, 1.06), 'red', (0, 12, 0)); m.cyl(.23, .17, .16, (0, 0, 1.58), 'navy', seg=9); m.ico(.07, (0, 0, 1.78), 'white')
@model
def yuletree(m):
    m.cyl(.3, .24, .28, color='wooddark', seg=8); m.push((0, 0, .2)); 
    for i in range(4):
        [m.card((i + q) % 2, (0, 0, .3 + .42 * i + .2 * (q % 2)), (math.cos(q * .57 + i), math.sin(q * .57 + i), -.12 + .3 * (q % 2)), (.86 - .17 * i) * (1 - .12 * (q % 2)), W=.6, droop=.2, fold=.18, shade=(.42, 1.05), rows=2) for q in range(11)]; m.rod((0, 0, .2 + .42 * i), (0, 0, .65 + .42 * i), .05 - .01 * i, 'bark', seg=6)
        for k in range(5 - i // 2):
            a = k * 2 * math.pi / (5 - i // 2) + i; r = (.72 - .16 * i) * .82; z = .3 + .42 * i
            if (k + i) % 2: m.ico(.055, (math.cos(a) * r, math.sin(a) * r, z), 'berry')
            else: m.cyl(.018, .018, .09, (math.cos(a) * r, math.sin(a) * r, z), 'cream', seg=5); m.ico(.03, (math.cos(a) * r, math.sin(a) * r, z + .13), 'flame', (1, 1, 1.6), glow=.95)
    m.card(0, (0, 0, 1.75), (0, 0, 1), .42, up=(1, 0, 0), droop=0, rows=2); m.card(1, (0, 0, 1.75), (0, 0, 1), .42, up=(0, 1, 0), droop=0, rows=2)
    for i in range(5):
        a = i * 72; m.push((0, 0, 2.2), (0, a, 0)); m.cyl(.05, 0, .16, color='gold', seg=4, glow=.4); m.pop()
    m.pop()
@model
def barrel(m):
    m.cyl(.28, .34, .4, color='wood2', seg=10); m.cyl(.34, .28, .4, (0, 0, .4), 'wood2', seg=10, cap='wood3')
    for z, r in ((.12, .31), (.4, .35), (.66, .315)): m.cyl(r, r, .05, (0, 0, z), 'irondk', seg=10)
@model
def woodpile(m):
    R = m.rng
    for r in range(4):
        for i in range(6 - r % 2): m.log((-.7 + .27 * i + .13 * (r % 2), -.28, .13 + .23 * r), (-.7 + .27 * i + .13 * (r % 2), .28, .13 + .23 * r), .125, R.choice(['bark', 'birch', 'bark2']), 7)
    for x in (-.86, .86): m.log((x, 0, 0), (x, 0, 1.15), .05, 'wooddark', 6)
@model
def skirack(m):
    m.box((1.0, .08, .08), (0, .05, 1.0), 'wood2'); m.box((1.0, .08, .08), (0, .05, .4), 'wood2')
    for x in (-.5, .5): m.box((.07, .07, 1.2), (x, .1, .6), 'wooddark')
    for i, x in enumerate((-.3, -.18, .15, .27)): c = 'red' if i < 2 else 'yellow'; m.box((.09, .025, 1.65), (x, -.02, .84), c, (-4, 0, 0)); m.rod((x, .03, 1.62), (x, -.12, 1.85), .04, c, r2=.01)
@model
def fiddle(m):
    """hardingfele on stand"""
    m.rod((0, .12, 0), (0, .05, .5), .02, 'wooddark'); m.rod((-.2, -.1, 0), (0, .08, .3), .02, 'wooddark'); m.rod((.2, -.1, 0), (0, .08, .3), .02, 'wooddark')
    m.push((0, -.02, .5), (-14, 0, 0)); m.cyl(.15, .15, .06, (0, .03, .0), 'red2', (90, 0, 0), seg=10); m.cyl(.12, .12, .06, (0, .03, .22), 'red2', (90, 0, 0), seg=10); m.box((.17, .06, .16), (0, 0, .11), 'red2'); m.box((.04, .03, .5), (0, -.04, .42), 'black'); m.ico(.04, (0, -.04, .7), 'gold'); m.box((.02, .02, .4), (0, -.045, .15), 'cream'); m.pop()
@model
def spinningwheel(m):
    m.box((.8, .2, .06), (0, 0, .42), 'wood', (0, -8, 0))
    for x, y in ((-.35, 0), (.33, .15), (.33, -.15)): m.rod((x, y, 0), (x * .8, y * .6, .4), .025, 'wood2')
    for i in range(12):
        a = i * math.pi / 6; b = a + math.pi / 6; m.rod((-.18 + .32 * math.cos(a), 0, .85 + .32 * math.sin(a)), (-.18 + .32 * math.cos(b), 0, .85 + .32 * math.sin(b)), .025, 'red', seg=4)
        if i % 2: m.rod((-.18, 0, .85), (-.18 + .32 * math.cos(a), 0, .85 + .32 * math.sin(a)), .012, 'wood3', seg=4)
    m.rod((.3, 0, .4), (.34, 0, .95), .025, 'wood2'); m.ico(.09, (.34, 0, 1.0), 'cream', (1, 1, 1.4), jitter=.08)
@model
def barometer(m):
    m.extrude([(0, -.35), (.1, -.2), (.09, .05), (.18, .15), (.12, .32), (0, .38), (-.12, .32), (-.18, .15), (-.09, .05), (-.1, -.2)], .07, (0, -.04, 1.55), 'wooddark'); m.cyl(.12, .12, .03, (0, -.08, 1.72), 'gold', (90, 0, 0), seg=12); m.cyl(.1, .1, .035, (0, -.08, 1.72), 'white', (90, 0, 0), seg=12); m.box((.015, .01, .1), (.02, -.12, 1.75), 'red', (0, 25, 0)); m.box((.03, .02, .2), (0, -.08, 1.42), 'steel'); return dict(ground=False)
@model
def porridge(m):
    m.cyl(.22, .24, .05, color='stone2', seg=9); m.cyl(.11, .18, .11, (0, 0, .05), 'wood3', seg=9); m.cyl(.165, .12, .05, (0, 0, .15), 'cream', seg=9); m.box((.07, .07, .03), (0, 0, .2), 'yellow'); m.rod((.05, 0, .15), (.24, .08, .28), .015, 'wood2')
@model
def gift(m):
    m.box((.4, .32, .26), (0, 0, .13), 'red', bevel=.02); m.box((.07, .33, .27), (0, 0, .13), 'white'); m.box((.41, .07, .27), (0, 0, .13), 'white'); 
    for s in (-1, 1): m.ico(.07, (s * .06, 0, .31), 'white', (1.2, .7, .7))
@model
def backpack(m):
    m.box((.5, .36, .5), (0, 0, .27), 'leather', bevel=.08); m.box((.52, .38, .14), (0, 0, .5), 'leather2', bevel=.05); m.box((.3, .1, .22), (0, -.2, .2), 'leather2', bevel=.03); m.cyl(.09, .09, .56, (-.28, 0, .64), 'red', (0, 90, 0), seg=8); m.box((.05, .04, .1), (0, -.21, .43), 'gold')
@model
def crate(m):
    m.box((.8, .8, .7), (0, 0, .36), 'wood')
    for x in (-.37, .37):
        for y in (-.37, .37): m.box((.12, .12, .74), (x, y, .37), 'wooddark')
    for z in (.06, .68): 
        for s in (-1, 1): m.box((.74, .05, .1), (0, s * .41, z), 'wooddark'); m.box((.05, .74, .1), (s * .41, 0, z), 'wooddark')
    m.rod((-.3, -.42, .15), (.3, -.42, .6), .035, 'wooddark')
@model
def crate_open(m):
    m.box((.8, .8, .5), (0, 0, .26), 'wood2'); m.box((.68, .68, .02), (0, 0, .515), 'black')
    for x in (-.37, .37):
        for y in (-.37, .37): m.box((.12, .12, .56), (x, y, .28), 'wooddark')
    m.box((.8, .06, .7), (.3, .62, .33), 'wood', (24, 0, 12))
