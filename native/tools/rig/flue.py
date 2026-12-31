"""Where smoke goes: fireplaces without their chimney, and the chimney, pipe, hood and hat the game puts over them as high as the house
asks. A length of chimney or pipe is one metre and is stretched a little to fit."""
import math
import lib
from lib import *
from buildings import _logs
S, Co, PI = math.sin, math.cos, math.pi; NG = dict(ground=False); SIDE = (-1, 1); STONES = ('stone', 'stone2', 'stone3', 'stonedk')
def masonry(m, w, d, z0, z1, rows, y=0, x=0, core='stonedk', seed=0, out=.035, faces='xXyY'):
    """a wall of fitted field stones round a core: each course breaks the joints of the one below"""
    R = m.rng; m.box((w - .05, d - .05, z1 - z0), (x, y, (z0 + z1) / 2), core, mat='stone', vary=.02); h = (z1 - z0) / rows
    for r in range(rows):
        z = z0 + h * (r + .5)
        for f in faces:
            L = d if f in 'xX' else w; at, k = -L / 2, 0; off = .5 if (r + (f in 'xX')) % 2 else 1
            while at < L / 2 - .02:
                q = min(L / 2 - at, L * R.uniform(.3, .46) * (off if k == 0 else 1)); q = L / 2 - at if L / 2 - at - q < L * .16 else q; c = at + q / 2; at += q; k += 1; t = R.uniform(.05, .075); g = .016
                size = (t, q - g, h - g) if f in 'xX' else (q - g, t, h - g); p = dict(x=(x - w / 2 + out / 2, y + c), X=(x + w / 2 - out / 2, y + c), y=(x + c, y - d / 2 + out / 2), Y=(x + c, y + d / 2 - out / 2))[f]
                m.box(size, (*p, z), R.choice(STONES[:3]), (R.uniform(-1.5, 1.5), R.uniform(-1.5, 1.5), R.uniform(-2, 2)), bevel=.02, vary=.12, mat='stone')
@model
def flue_stone(m): masonry(m, .72, .56, 0, 1.0, 4); return NG
@model
def flue_crown(m):
    """the slab every Norwegian chimney wears: it keeps snow out and lets smoke out at the sides"""
    m.box((.86, .7, .07), (0, 0, .035), 'stonedk', bevel=.018, mat='stone'); m.box((.4, .3, .02), (0, 0, .075), 'coal')
    [m.box((.12, .12, .2), (a * .3, b * .22, .17), STONES[(a + b) % 3], (0, 0, 8 * a), bevel=.02, mat='stone', vary=.1) for a in SIDE for b in SIDE]; m.box((.98, .82, .06), (0, 0, .3), 'stone2', (1.2, -1, 2), bevel=.02, mat='stone'); return NG
@model
def flue_pipe(m): m.cyl(.09, .09, 1.0, (0, 0, 0), 'irondk', seg=14, mat='metal'); m.cyl(.099, .099, .05, (0, 0, 0), 'iron', seg=14, mat='metal'); m.box((.012, .02, .96), (0, .09, .5), 'iron', mat='metal'); return NG
@model
def flue_cap(m):
    m.cyl(.1, .1, .05, (0, 0, -.02), 'iron', seg=14, mat='metal'); [m.rod((S(a) * .085, Co(a) * .085, 0), (S(a) * .12, Co(a) * .12, .17), .009, 'iron', seg=5, mat='metal') for a in (.4, 1.97, 3.54, 5.11)]
    m.cyl(.21, .02, .12, (0, 0, .15), 'irondk', seg=16, mat='metal'); m.cyl(.215, .21, .012, (0, 0, .142), 'iron', seg=16, mat='metal'); m.ico(.02, (0, 0, .275), 'iron', mat='metal'); return NG
@model
def flue_collar(m): m.cyl(.3, .12, .26, (0, 0, 0), 'irondk', seg=16, mat='metal'); m.cyl(.125, .115, .05, (0, 0, .25), 'iron', seg=16, mat='metal'); return NG
@model
def flue_hood(m):
    """a hammered hood that hangs over an open fire, one metre across"""
    n = 12; ring = lambda r, z: [(S(i * 2 * PI / n) * r, Co(i * 2 * PI / n) * r, z) for i in range(n)]
    P = [(.5, 0), (.5, .07), (.34, .27), (.2, .45), (.115, .62)]; V = [q for r, z in P for q in ring(r, z)]; F = [(k * n + i, k * n + (i + 1) % n, k * n + n + (i + 1) % n, k * n + n + i) for k in range(4) for i in range(n)]
    m.poly(V, [f[::-1] for f in F], 'irondk', mat='metal'); m.poly([(x * .97, y * .97, z - .008) for x, y, z in V], F, 'coal', mat='metal')
    for i in range(n): a, b = i * 2 * PI / n, (i + 1) * 2 * PI / n; m.rod((S(a) * .5, Co(a) * .5, .0), (S(b) * .5, Co(b) * .5, .0), .014, 'iron', seg=6, mat='metal')
    [m.ico(.014, (S(a) * .505, Co(a) * .505, .045), 'gold', mat='metal') for a in [i * PI / 6 + .26 for i in range(12)]]; [m.rod((S(a) * .42, Co(a) * .42, .17), (S(a) * .30, Co(a) * .30, .66), .007, 'iron', seg=5, mat='metal') for a in (.5, 2.6, 4.7)]; return NG
@model
def hearth(m):
    """peis: an open fireplace of fitted stone, its breast drawn in towards the chimney"""
    R = m.rng; masonry(m, 1.7, 1.0, 0, .24, 1, out=.05); m.box((1.62, .94, .05), (0, 0, .25), 'stone2', bevel=.015, mat='stone')
    for s in SIDE: masonry(m, .36, .74, .26, 1.28, 4, x=s * .62, y=.12)
    m.box((.92, .1, 1.05), (0, .44, .78), 'coal', mat='stone'); [m.box((.88 / (3 + r % 2) - .015, .06, .24), ((i + .5) / (3 + r % 2) * .88 - .44, .385, .38 + .25 * r), 'stonedk', bevel=.012, mat='stone', vary=.15) for r in range(4) for i in range(3 + r % 2)]
    m.box((1.78, .9, .13), (0, .06, 1.345), 'wooddark', bevel=.022); m.box((1.7, .82, .03), (0, .06, 1.27), 'wood2', bevel=.008)
    for i, (w, d) in enumerate(((1.42, .76), (1.18, .7), (.94, .62))): masonry(m, w, d, 1.41 + .3 * i, 1.71 + .3 * i, 1, y=.12 + .008 * i)
    masonry(m, .74, .57, 2.3, 2.5, 1, y=.14)
    m.log((-.35, -.02, .36), (.35, -.02, .36), .075, 'bark', 8); m.log((-.3, .14, .36), (.32, .12, .36), .075, 'bark', 8); m.log((-.25, .06, .49), (.28, .06, .49), .07, 'birch', 8); [m.box((.03, .5, .03), (x, .02, .3), 'irondk', mat='metal') for x in (-.3, .3)]; return NG
@model
def stove(m):
    """tall cast-iron stove; the pipe goes on from the ceiling"""
    m.box((1.0, .9, .06), (0, 0, .03), 'stone2', bevel=.012, mat='stone')
    for x in (-.28, .28):
        for y in (-.18, .22): m.rod((x, y, .05), (x * .9, y * .9, .25), .04, 'irondk', r2=.03, seg=8, mat='metal'); m.ico(.045, (x, y, .08), 'irondk', (1, 1.3, .7), mat='metal')
    m.box((.74, .56, .62), (0, .02, .56), 'irondk', bevel=.03, mat='metal'); m.box((.82, .64, .06), (0, .02, .9), 'iron', bevel=.018, mat='metal'); m.box((.62, .46, .5), (0, .04, 1.18), 'irondk', bevel=.03, mat='metal'); m.box((.7, .54, .06), (0, .04, 1.46), 'iron', bevel=.018, mat='metal')
    m.box((.46, .035, .32), (0, -.265, .56), 'iron', bevel=.012, mat='metal'); m.box((.4, .03, .26), (0, -.275, .56), 'flame2', glow=.75); [m.box((.018, .03, .28), (x, -.292, .56), 'irondk', bevel=.004, mat='metal') for x in (-.15, -.075, 0, .075, .15)]; m.ico(.022, (.19, -.3, .56), 'gold', mat='metal')
    for s in SIDE: m.box((.02, .4, .42), (s * .375, .02, .56), 'iron', bevel=.012, mat='metal'); m.box((.02, .3, .32), (s * .316, .04, 1.18), 'iron', bevel=.012, mat='metal'); [m.ico(.03, (s * .386, .02 + S(a) * .1, .56 + Co(a) * .1), 'irondk', (.4, 1, 1), mat='metal') for a in [k * PI / 3 for k in range(6)]]
    m.box((.4, .02, .3), (0, -.192, 1.18), 'iron', bevel=.01, mat='metal'); [m.ico(.034, (S(a) * .09, -.204, 1.18 + Co(a) * .09), 'irondk', (1, .4, 1), mat='metal') for a in [k * PI / 3 for k in range(6)]]
    m.cyl(.09, .09, 1.02, (0, .06, 1.48), 'irondk', seg=14, mat='metal'); m.cyl(.105, .105, .04, (0, .06, 1.5), 'iron', seg=14, mat='metal'); m.cyl(.11, .08, .16, (.14, -.02, .93), 'blue', seg=12); return NG
@model
def roof_fringe(m):
    """two metres of old grass that hangs out of the turf under the snow; the eave faces -Y"""
    for i in range(17): x = -.97 + 1.94 * (i + m.rng.random()) / 17; m.card(6, (x, -.355, -.09 + m.rng.uniform(-.03, .02)), (m.rng.uniform(-.45, .45), -1, m.rng.uniform(-.35, .1)), m.rng.uniform(.15, .3), W=.8, droop=.42, fold=.05, shade=(.42, .8), rows=2, nrm=Vector((x, 1, -1)), crop=.03)
    return NG
@model
def wall_sill(m):
    """the log between two storeys, where the floor beams rest"""
    m.rod((-1, 0, -.095), (1, 0, -.095), .142, 'wood2', seg=10); return NG
@model
def wall_arch_cut(m):
    """what is left of an arch when the walls are taken down to see in: a stub on either side, and nothing across the way"""
    _logs(m, -1, -.7, range(2), ends=(1, 0)); _logs(m, .7, 1, range(2), ends=(0, 1)); [m.box((.12, .4, .56), (s * .68, 0, .28), 'red', bevel=.014) for s in SIDE]
lib.PAINT['wall_sill'] = lib.PAINT['wall']; lib.PAINT['wall_arch_cut'] = lib.PAINT['wall_arch']
