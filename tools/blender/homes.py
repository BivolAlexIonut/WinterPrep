"""Second storey, wall coverings, new furniture, storage and the parts that improvements add."""
import math
from lib import *
from buildings import _logs, _pelt, LOGS, LR
S, Co, PI = math.sin, math.cos, math.pi
NG = dict(ground=False)
def ring(m, r, z, t, c, n=18, **k):
    for i in range(n): a, b = i * 2 * PI / n, (i + 1) * 2 * PI / n; m.rod((Co(a) * r, S(a) * r, z), (Co(b) * r, S(b) * r, z), t, c, seg=5, **k)
def legs(m, x, y, h, c='wood2', t=.06, splay=0):
    for a in (-1, 1):
        for b in (-1, 1): m.rod((a * (x + splay), b * (y + splay), 0), (a * x, b * y, h), t * .5, c, r2=t * .62, seg=8)
def knob(m, x, y, z, c='gold', r=.02): m.ico(r, (x, y, z), c)
def book(m, x, y, z, c, h=.2, a=0): m.box((.045, .15, h), (x, y, z + h / 2), c, (0, a, 0), bevel=.005)
# ---------- storeys
@model
def loft(m):
    for x in (-.7, 0, .7): m.box((.16, 2.0, .15), (x, 0, .0), 'wooddark', bevel=.018)
    for i in range(8): m.box((1.99, .242, .06), (0, -.875 + .25 * i, .12), ['wood', 'wood3', 'plank'][i % 3], vary=.09)
    return NG
@model
def floor_plank(m):
    for x in (-.85, 0, .85): m.log((x, -1.0, .02), (x, 1.0, .02), .12, 'wooddark', 6)
    m.box((2, 2, .05), (0, 0, .1), 'wooddark'); n = 8; w = 2 / n
    for i in range(n):
        for j in range(n): m.box((w * .97, w * .97 / 2, .03), (-1 + w * (i + .5), -1 + w * (j + .25), .134) if (i + j) % 2 else (-1 + w * (i + .5) - w / 4, -1 + w * (j + .5), .134), ['wood', 'wood3', 'plank'][(i * 3 + j) % 3], (0, 0, 0 if (i + j) % 2 else 90), vary=.12); (i + j) % 2 and m.box((w * .97, w * .97 / 2, .03), (-1 + w * (i + .5), -1 + w * (j + .75), .134), ['wood3', 'plank', 'wood'][(i + j * 2) % 3], vary=.12) or m.box((w * .97, w * .97 / 2, .03), (-1 + w * (i + .5) + w / 4, -1 + w * (j + .5), .134), ['wood3', 'plank', 'wood'][(i + j * 2) % 3], (0, 0, 90), vary=.12)
@model
def stairs(m):
    """climbs toward -Y: foot at y=+1, top landing at y=-1, 2.45 up"""
    n = 10; H = 2.45
    for i in range(n): z = H * (i + 1) / n; y = 1 - 2 * (i + .5) / n; m.box((1.62, .27, .06), (0, y, z - .03), ['wood', 'wood3', 'plank'][i % 3], bevel=.012, vary=.08); i and m.box((1.56, .03, .2), (0, y + .1, z - .15), 'wood2')
    for s in (-1, 1): m.extrude([(-1.0, 0), (-.72, 0), (1.0, H - .28), (1.0, H + .02), (.9, H + .02), (-1.0, .2)], .07, (s * .84, 0, 0), 'wooddark', (0, 0, -90)); 
    for s in (-1, 1):
        for i in (0, 4, 8): y = .9 - 1.8 * i / 9; z = H * (i + .5) / n; m.box((.06, .06, .86), (s * .86, y, z + .5), 'red', bevel=.012); knob(m, s * .86, y, z + .96, 'red', .045)
        m.rod((s * .86, .92, 1.0), (s * .86, -.72, 1.0 + H * .82), .035, 'red', seg=8)
@model
def railing(m):
    for x in (-.96, 0, .96): m.box((.08, .08, 1.0), (x, 0, .5), 'red', bevel=.014); knob(m, x, 0, 1.03, 'red', .05)
    m.box((2.0, .09, .06), (0, 0, .92), 'wood', bevel=.014); m.box((2.0, .05, .05), (0, 0, .14), 'wood2')
    for i in range(10): x = -.84 + .1866 * i; abs(x) > .06 and m.rod((x, 0, .14), (x, 0, .9), .02, 'wood3', seg=7)
@model
def post(m):
    m.box((.3, .3, .12), (0, 0, .06), 'stone2', bevel=.02); m.cyl(.11, .1, 2.1, (0, 0, .12), 'wood', seg=10); m.box((.42, .24, .14), (0, 0, 2.27), 'wood2', bevel=.03)
    for z in (.5, 1.15, 1.8): m.cyl(.13, .13, .07, (0, 0, z), 'red', seg=12)
    for i in range(7): a = i * .9; m.ico(.035, (Co(a) * .11, S(a) * .11, .72 + .16 * i), 'wooddark', (1.4, 1.4, 1))
@model
def wall_stone(m):
    R = m.rng; m.box((1.98, .24, 2.26), (0, 0, 1.13), 'stonedk')
    for j in range(8):
        x = -1.02 - (.17 if j % 2 else 0)
        while x < .98:
            w = R.uniform(.3, .52); a, b = max(-1.0, x), min(1.0, x + w); x += w
            if b - a > .06: m.box((b - a - .02, .36 + R.uniform(-.03, .03), .27), ((a + b) / 2, 0, .145 + .283 * j), ['stone', 'stone2', 'stone3'][R.randrange(3)], (R.uniform(-1, 1), 0, R.uniform(-1.5, 1.5)), bevel=.024, vary=.1)
@model
def wall_stone_cut(m):
    R = m.rng; m.box((1.98, .24, .54), (0, 0, .27), 'stonedk')
    for j in range(2):
        for i in range(5): m.box((.38, .36, .27), (-.8 + .4 * i, 0, .145 + .283 * j), ['stone', 'stone2', 'stone3'][(i + j) % 3], bevel=.035, vary=.1)
@model
def wall_glass(m):
    _logs(m, -1, 1, range(1)); _logs(m, -1, 1, [7]); _logs(m, -1, -.86, range(1, 7), ends=(1, 0)); _logs(m, .86, 1, range(1, 7), ends=(0, 1))
    for x in (-.84, 0, .84): m.box((.09, .3, 1.86), (x, 0, 1.2), 'white', bevel=.012)
    for z in (.3, 1.56, 2.1): m.box((1.76, .32, .08), (0, 0, z), 'white', bevel=.012)
    for x in (-.42, .42): m.box((.04, .1, 1.24), (x, 0, .94), 'white'); m.box((.8, .1, .04), (x, 0, .94), 'white')
    m.box((1.66, .03, 1.76), (0, 0, 1.2), 'glow', glow=.5, vary=0)
@model
def wall_glass_cut(m): _logs(m, -1, 1, range(1)); m.box((1.76, .32, .08), (0, 0, .3), 'white', bevel=.012)
@model
def wall_arch(m):
    _logs(m, -1, -.7, range(LOGS - 1), ends=(1, 0)); _logs(m, .7, 1, range(LOGS - 1), ends=(0, 1)); _logs(m, -1, 1, [7])
    for s in (-1, 1): m.box((.12, .4, 2.02), (s * .68, 0, 1.01), 'red', bevel=.014); m.extrude([(0, 0), (.42, 0), (.3, -.09), (.12, -.24), (0, -.46)] if s < 0 else [(0, 0), (0, -.46), (-.12, -.24), (-.3, -.09), (-.42, 0)], .16, (s * .62, 0, 2.02), 'red2', bevel=.012)
    m.box((1.48, .4, .1), (0, 0, 2.06), 'red', bevel=.012)
@model
def gate(m):
    for s in (-1, 1): m.rod((s * .9, 0, 0), (s * .9, 0, 2.3), .15, 'bark2', seg=8); m.rod((s * .9, 0, 2.3), (s * .9, 0, 2.6), .15, 'woodend', r2=0, seg=8)
    m.rod((-1, 0, 2.12), (1, 0, 2.12), .09, 'wooddark', seg=8)
@model
def gate_leaf(m):
    """hinge at x=0, opens along +X"""
    for i in range(6): m.rod((.14 + .25 * i, 0, .08), (.14 + .25 * i, 0, 1.92), .115, 'bark2', seg=7, cap='woodend')
    for z in (.5, 1.5): m.box((1.5, .1, .12), (.76, -.12, z), 'wooddark', bevel=.012); m.box((1.5, .02, .05), (.76, -.18, z), 'irondk')
    m.rod((.1, -.13, .55), (1.42, -.13, 1.46), .05, 'wooddark')
@model
def chimney(m):
    """one storey of flue"""
    for i in range(8): m.box((.72, .56, .31), (0, .14, .155 + .306 * i), ['stone2', 'stone', 'stone3'][i % 3], (0, 0, m.rng.uniform(-2, 2)), bevel=.03)
    return NG
@model
def pipe(m): m.cyl(.09, .09, 2.46, (0, .06, 0), 'irondk', seg=8); m.cyl(.11, .11, .05, (0, .06, .1), 'iron', seg=8); return NG
@model
def blanket(m):
    """a sleeper's shape under wool"""
    V, F = [], []; nx, ny = 14, 20
    for j in range(ny + 1):
        for i in range(nx + 1): u, v = i / nx * 2 - 1, j / ny; body = 1 / (1 + (abs(u) * 1.42) ** 6) * (.29 + .05 * S(v * 5.2 + .5)); feet = .13 * math.exp(-((v - .05) / .1) ** 2) / (1 + (abs(u) * 1.9) ** 6); V.append((u * .52, -.94 + 1.26 * v, .5 + body + feet + .012 * noise.noise((u * 3, v * 5, 1)) - .16 * max(0, abs(u) - .82) * 5))
    for j in range(ny):
        for i in range(nx): a = j * (nx + 1) + i; F.append((a, a + 1, a + nx + 2, a + nx + 1))
    m.pt = ('red',); m.poly(V, F, 'red', vary=0, mat='selbu')
    n = nx + 1; k = ny * n; m.poly([(x, y + d, z + e) for i in range(n) for (x, y, z) in [V[k + i]] for d, e in ((-.02, .012), (.1, .015))], [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) for i in range(nx)], 'white', vary=0, mat='weave'); return NG
# ---------- fire and work
@model
def brazier(m):
    for i in range(3): a = i * 2 * PI / 3 + .5; m.rod((Co(a) * .3, S(a) * .3, 0), (Co(a) * .16, S(a) * .16, .52), .02, 'irondk'); m.rod((Co(a) * .16, S(a) * .16, .52), (Co(a) * .34, S(a) * .34, .92), .02, 'irondk')
    m.cyl(.16, .3, .22, (0, 0, .46), 'irondk', seg=12); ring(m, .31, .68, .02, 'iron'); ring(m, .33, .84, .016, 'iron')
    for i in range(12): a = i * PI / 6; m.rod((Co(a) * .3, S(a) * .3, .66), (Co(a) * .34, S(a) * .34, .92), .011, 'irondk', seg=5)
    for i in range(6): a = i * 1.1; m.rod((Co(a) * .2, S(a) * .2, .66), (-Co(a) * .1, -S(a) * .1, .84), .045, 'bark', cap='woodend')
    m.cyl(.26, .22, .05, (0, 0, .64), 'coal', seg=10)
@model
def smokehouse(m):
    m.box((1.36, 1.36, .3), (0, 0, .15), 'stone2', bevel=.04)
    for i in range(6): [m.log((-.72, s * .6, .42 + .24 * i), (.72, s * .6, .42 + .24 * i), .125, 'wooddark', 8) for s in ((-1, 1) if i > 5 else (1,))]; [m.log((s * .6, -.72, .54 + .24 * i), (s * .6, .72, .54 + .24 * i), .125, 'wood2', 8) for s in (-1, 1)]; [m.log((s * .72, -.6, .42 + .24 * i), (s * .36, -.6, .42 + .24 * i), .125, 'wooddark', 8) for s in (-1, 1)]
    m.box((.74, .1, 1.35), (0, -.62, .98), 'wood3', bevel=.015); m.box((.74, .12, .08), (0, -.63, .55), 'irondk'); m.box((.74, .12, .08), (0, -.63, 1.4), 'irondk'); knob(m, .28, -.7, 1.0, 'irondk', .04)
    for s in (-1, 1): m.box((1.75, 1.06, .07), (0, s * .45, 2.12), 'wood', (s * -32, 0, 0)); m.box((1.7, 1.02, .1), (0, s * .45, 2.2), 'turf2', (s * -32, 0, 0)); m.box((1.72, 1.02, .1), (0, s * .45, 2.29), 'snow', (s * -32, 0, 0), bevel=.05)
    m.cyl(.12, .1, .35, (0, 0, 2.35), 'stonedk', seg=8)
def _crate(m, X, Y, Z, n=4, c='wood'):
    m.box((X - .06, Y - .06, Z - .04), (0, 0, Z / 2 + .02), 'wooddark'); h = Z / n
    for i in range(n): z = .02 + h * (i + .5); [m.box((X, .035, h * .92), (0, s * (Y / 2 - .015), z), [c, 'wood3', 'plank'][i % 3], vary=.09) for s in (-1, 1)]; [m.box((.035, Y, h * .92), (s * (X / 2 - .015), 0, z), ['wood3', c, 'plank'][i % 3], vary=.09) for s in (-1, 1)]
    for a in (-1, 1):
        for b in (-1, 1): m.box((.08, .08, Z + .02), (a * (X / 2 - .02), b * (Y / 2 - .02), Z / 2 + .01), 'wood2', bevel=.012)
    k = max(2, round(X / .22)); [m.box((X / k * .94, Y + .04, .035), (-X / 2 + X / k * (i + .5), 0, Z + .03), ['plank', c, 'wood3'][i % 3], vary=.09) for i in range(k)]; [m.box((X * .98, .08, .03), (0, s * Y * .32, Z + .06), 'wood2') for s in (-1, 1)]
@model
def storecrate(m): _crate(m, .82, .82, .66); m.box((.3, .02, .16), (0, -.43, .4), 'cream', mat='weave'); m.rod((-.1, -.445, .4), (.1, -.445, .4), .012, 'red')
@model
def bigcrate(m):
    _crate(m, 1.7, 1.1, .92, 5)
    for x in (-.5, .5): m.box((.09, 1.18, .02), (x, 0, 1.0), 'irondk'); [m.box((.09, .02, .96), (x, s * .575, .49), 'irondk') for s in (-1, 1)]
    m.rod((-.62, -.58, .2), (.62, -.58, .8), .03, 'wood2')
@model
def orebin(m):
    for s in (-1, 1):
        for i in range(3): m.log((-.74, s * .42, .13 + .22 * i), (.74, s * .42, .13 + .22 * i), .11, 'wood2', 7); m.log((s * .64, -.5, .24 + .2 * i), (s * .64, .5, .24 + .2 * i), .1, 'wooddark', 7)
    R = m.rng; [m.ico(R.uniform(.1, .17), (R.uniform(-.48, .48), R.uniform(-.28, .28), .56 + R.uniform(-.05, .08)), ['stone', 'stone2', 'coal', 'ore', 'stone3'][i % 5], (1, 1, .8), jitter=.12) for i in range(18)]; m.box((1.2, .74, .3), (0, 0, .4), 'stonedk')
@model
def foodbox(m):
    m.box((1.0, .62, .5), (0, 0, .36), 'wood', bevel=.02); [m.box((.98, .02, .02), (0, -.316, .2 + .16 * i), 'wooddark') for i in range(3)]; m.box((1.08, .7, .07), (0, 0, .65), 'wood3', (0, 0, 0), bevel=.02); m.box((1.02, .64, .1), (0, 0, .06), 'stone2', bevel=.02); m.box((.12, .04, .1), (0, -.33, .58), 'iron')
    m.cyl(.09, .1, .16, (.3, .1, .69), 'cream', seg=9); m.cyl(.05, .05, .04, (.3, .1, .85), 'red', seg=8); m.cyl(.14, .14, .05, (-.25, .02, .69), 'bread', seg=11); m.ico(.05, (-.02, -.1, .73), 'berry'); m.ico(.05, (.06, -.02, .73), 'berry')
@model
def toolrack(m):
    for x in (-.66, .66): m.box((.08, .1, 1.5), (x, .06, .75), 'wooddark', bevel=.012); m.box((.1, .42, .07), (x, 0, .035), 'wooddark', bevel=.012)
    for z in (.42, 1.02, 1.42): m.box((1.4, .06, .09), (0, .06, z), 'wood', bevel=.01)
    for i in range(6): m.rod((-.55 + .22 * i, .03, 1.42), (-.55 + .22 * i, -.08, 1.46), .014, 'iron', seg=6)
    m.box((1.5, .14, .05), (0, .06, 1.52), 'wood3', bevel=.012)
@model
def wardrobe(m):
    m.box((1.08, .56, 1.86), (0, 0, .98), 'green', bevel=.018); m.box((1.2, .66, .1), (0, 0, 1.94), 'wooddark', bevel=.025); m.box((1.14, .6, .1), (0, 0, .06), 'wooddark', bevel=.02)
    for x in (-.26, .26): m.box((.46, .03, 1.6), (x, -.285, 1.0), 'green', bevel=.008); m.box((.32, .02, .66), (x, -.305, 1.38), 'cream', bevel=.006); m.box((.32, .02, .56), (x, -.305, .62), 'cream', bevel=.006); [m.ico(.045, (x + S(i * 1.257) * .07, -.318, 1.4 + Co(i * 1.257) * .1), 'red' if i % 2 else 'blue', (.8, .2, 1.2)) for i in range(5)]; m.ico(.03, (x, -.32, 1.4), 'yellow', (1, .4, 1))
    for x in (-.035, .035): knob(m, x, -.32, 1.0)
@model
def grindstone(m):
    for s in (-1, 1): m.box((.07, .5, .07), (s * .22, 0, .05), 'wooddark'); [m.rod((s * .22, y, .05), (s * .22, 0, .62), .035, 'wood2') for y in (-.2, .2)]
    m.cyl(.36, .36, .13, (-.065, 0, .6), 'stone3', (0, 90, 0), seg=20); m.rod((-.3, 0, .6), (.34, 0, .6), .022, 'iron'); m.rod((.34, 0, .6), (.34, .13, .72), .018, 'iron'); m.rod((.32, .13, .72), (.46, .13, .72), .024, 'wood3'); m.box((.3, .5, .1), (0, 0, .24), 'wood', taper=(1.2, 1.1))
@model
def loom(m):
    for x in (-.6, .6): m.box((.08, .1, 1.7), (x, .1, .85), 'wood2', bevel=.012); m.box((.09, .6, .08), (x, 0, .04), 'wooddark', bevel=.012); m.rod((x, -.24, .08), (x, .06, .8), .03, 'wood2')
    m.rod((-.66, .1, 1.62), (.66, .1, 1.62), .06, 'wood3', cap='woodend'); m.rod((-.62, .02, .62), (.62, .02, .62), .045, 'wood3'); m.rod((-.62, -.04, 1.12), (.62, -.04, 1.12), .025, 'wood')
    for i in range(23): x = -.48 + .0436 * i; m.rod((x, .06, 1.6), (x, .0, .62), .005, 'cream', seg=4)
    m.box((1.0, .025, .5), (0, .035, 1.33), 'red', mat='weave'); [m.box((1.01, .03, .045), (0, .034, 1.18 + .11 * i), ['white', 'yellow', 'navy'][i % 3], mat='weave') for i in range(4)]
    for i in range(6): m.cyl(.035, .045, .1, (-.45 + .18 * i, 0, .28), 'stone2', seg=7); m.rod((-.45 + .18 * i, 0, .38), (-.45 + .18 * i, 0, .6), .006, 'cream', seg=4)
@model
def fishtrap(m):
    m.cyl(.3, .3, .02, (0, 0, .012), 'navy', seg=12); [m.ico(.09, (Co(i * .63) * .36, S(i * .63) * .36, .03), 'ice' if i % 3 else 'snow', (1, 1, .6), jitter=.2) for i in range(10)]; [m.rod((Co(a) * .5, S(a) * .5, 0), (0, 0, 1.05), .025, 'bark2') for a in (0, 2.1, 4.2)]; m.rod((0, 0, 1.0), (0, 0, .05), .008, 'rope')
@model
def fishtrap_full(m):
    REG['fishtrap'](m); m.push((.0, 0, .62)); [ring(m, r, z, .009, 'wood3', 10) for r, z in ((.13, 0), (.17, -.18), (.13, -.36))]; [m.rod((Co(a) * .13, S(a) * .13, 0), (Co(a) * .13, S(a) * .13, -.36), .007, 'wood3', seg=4) for a in [i * .785 for i in range(8)]]; m.push((0, 0, -.3), (0, 80, 20), .5); REG['i_fish'](m); m.pop(); m.pop()
# ---------- sitting and sleeping
@model
def stool(m): legs(m, .11, .11, .36, 'wood2', .05, .05); m.cyl(.2, .2, .05, (0, 0, .36), 'wood', seg=14); ring(m, .13, .16, .014, 'wood3', 12)
@model
def armchair(m):
    legs(m, .3, .27, .16, 'wooddark', .06); m.box((.74, .68, .16), (0, 0, .22), 'wooddark', bevel=.03); m.mat = 'weave'; m.box((.54, .56, .16), (0, -.05, .36), 'green', bevel=.06); m.box((.62, .17, .66), (0, .28, .66), 'green', (-10, 0, 0), bevel=.07); [m.box((.15, .62, .34), (s * .33, -.02, .42), 'green', bevel=.06) for s in (-1, 1)]; m.mat = 'fur'; m.box((.46, .2, .06), (0, -.02, .45), 'furlt', bevel=.025); m.mat = None; [m.ico(.016, (x, .21 - .02 * z, .62 + .17 * z), 'gold') for x in (-.15, 0, .15) for z in (0, 1)]
@model
def sofa(m):
    [m.box((.08, .08, .14), (a * .8, b * .28, .07), 'wooddark') for a in (-1, 1) for b in (-1, 1)]; m.box((1.76, .72, .16), (0, 0, .2), 'wooddark', bevel=.03); m.mat = 'weave'; [m.box((.76, .58, .17), (s * .385, -.05, .35), 'red', bevel=.06) for s in (-1, 1)]; [m.box((.78, .17, .56), (s * .39, .29, .64), 'red', (-9, 0, 0), bevel=.07) for s in (-1, 1)]; [m.box((.16, .68, .36), (s * .83, -.01, .42), 'red', bevel=.06) for s in (-1, 1)]; m.mat = 'selbu'; m.box((.34, .12, .32), (-.55, .12, .6), 'navy', (-22, 0, 14), bevel=.05); m.mat = 'knit'; m.box((.32, .12, .3), (.52, .12, .59), 'cream', (-20, 0, -12), bevel=.05); m.mat = None
def _mat_(m, w, y0=-.92, y1=.92, z=.36, c='blue', x=0):
    L = y1 - y0; m.mat = 'weave'; m.box((w, L, .2), (x, (y0 + y1) / 2, z), 'cream', bevel=.05); m.mat = 'selbu'; m.box((w + .05, L * .66, .13), (x, y0 + L * .33, z + .12), c, bevel=.06); m.mat = 'knit'; m.box((w + .06, .1, .14), (x, y0 + L * .62, z + .125), 'white', bevel=.03); m.mat = None
@model
def doublebed(m):
    for x in (-.86, .86): m.box((.1, 2.0, .34), (x, 0, .3), 'wood2', bevel=.012)
    m.extrude([(-.92, 0), (.92, 0), (.92, 1.05), (.5, 1.22), (0, 1.3), (-.5, 1.22), (-.92, 1.05)], .1, (0, .99, 0), 'wood'); m.box((1.84, .1, .62), (0, -.99, .31), 'wood', bevel=.02); [m.cyl(.07, .06, 1.35 if y > 0 else .78, (x, y, 0), 'wooddark', seg=9) for x in (-.9, .9) for y in (-.99, .99)]
    for i in range(6): a = i * PI / 3; m.ico(.07, (S(a) * .16, .935, .95 + Co(a) * .16), 'red', (.8, .3, 1.2), (0, math.degrees(a), 0))
    m.ico(.06, (0, .93, .95), 'yellow', (1, .3, 1)); _mat_(m, 1.62); m.mat = 'weave'; [m.box((.66, .38, .17), (s * .4, .7, .5), 'white', bevel=.08) for s in (-1, 1)]; m.mat = 'fur'; m.box((1.5, .3, .1), (0, -.62, .54), 'furlt', bevel=.05); m.mat = None
@model
def bunkbed(m):
    [m.box((.09, .09, 2.0), (x, y, 1.0), 'wood2', bevel=.012) for x in (-.52, .52) for y in (-.94, .94)]
    for z in (0, 1.12):
        [m.box((.07, 1.9, .2), (x, 0, z + .28), 'wood', bevel=.01) for x in (-.52, .52)]; [m.box((1.0, .07, .2), (0, y, z + .28), 'wood3', bevel=.01) for y in (-.95, .95)]; m.push((0, 0, z)); _mat_(m, .9, -.88, .88, .3, 'red' if z else 'navy'); m.mat = 'weave'; m.box((.62, .32, .13), (0, .66, .43), 'white', bevel=.06); m.mat = None; m.pop()
    m.box((.05, 1.0, .06), (.52, .3, 1.72), 'wood'); [m.box((.05, .05, .42), (.52, y, 1.55), 'wood') for y in (-.18, .78)]; [m.rod((.58, -.9, .2 + .25 * i), (.58, -.48, .2 + .25 * i), .022, 'wood3') for i in range(5)]; m.box((.05, .05, 1.5), (.58, -.48, .75), 'wood3')
@model
def bathtub(m):
    n = 22
    for i in range(n): a = 2 * PI * i / n; x, y = Co(a) * .42, S(a) * .72; m.box((.13 + .05 * abs(Co(a)), .05, .62), (x, y, .33), ['wood2', 'wood3', 'wooddark'][i % 3], (0, 0, math.degrees(math.atan2(S(a) / .72, Co(a) / .42)) + 90), vary=.1)
    for z in (.14, .5):
        for i in range(n): a, b = 2 * PI * i / n, 2 * PI * (i + 1) / n; m.rod((Co(a) * .455, S(a) * .755, z), (Co(b) * .455, S(b) * .755, z), .018, 'iron', seg=5)
    V = [(0, 0, .46)] + [(Co(2 * PI * i / n) * .4, S(2 * PI * i / n) * .7, .46) for i in range(n)]; m.poly(V, [(0, i + 1, (i + 1) % n + 1) for i in range(n)], 'ice', vary=0, mat='plain'); m.cyl(.1, .09, .2, (.62, -.3, 0), 'wood3', seg=9); m.box((.3, .2, .05), (.0, .74, .66), 'white', mat='weave', bevel=.02)
# ---------- tables and cabinets
@model
def longtable(m):
    for i in range(4): m.box((2.4, .215, .07), (0, -.325 + .217 * i, .74), ['wood', 'wood3', 'plank', 'wood'][i], bevel=.012, vary=.08)
    for s in (-.95, 0, .95): m.box((.12, .74, .08), (s, 0, .67), 'wooddark', bevel=.012); [m.box((.1, .13, .66), (s, q * .23, .34), 'wood2', (q * 10, 0, 0)) for q in (-1, 1)]
    m.box((2.0, .07, .09), (0, 0, .28), 'wooddark'); m.box((1.9, .34, .012), (0, 0, .782), 'cream', mat='weave'); [m.box((.05, .35, .014), (x, 0, .783), 'red2', mat='weave') for x in (-.9, -.84, .84, .9)]; _dish(m, -.55, 0); _dish(m, .55, 0); m.cyl(.13, .16, .12, (0, 0, .79), 'wood3', seg=11); [m.ico(.05, (S(i) * .07, Co(i) * .07, .92), 'red') for i in range(5)]
def _dish(m, x, y, z=.79): m.cyl(.12, .14, .02, (x, y, z), 'white', seg=14); m.cyl(.045, .04, .09, (x + .17, y + .08, z), 'blue', seg=9)
@model
def desk(m):
    m.box((1.3, .66, .06), (0, 0, .74), 'wood', bevel=.014); [m.box((.36, .58, .66), (s * .44, .01, .36), 'wood2', bevel=.012) for s in (-1, 1)]; [(m.box((.31, .02, .16), (s * .44, -.29, .18 + .21 * i), 'wood3', bevel=.006), knob(m, s * .44, -.31, .18 + .21 * i)) for s in (-1, 1) for i in range(3)]; m.box((.34, .26, .012), (-.02, -.05, .778), 'cream', (0, 0, 7)); [m.box((.24, .014, .004), (-.02 + .004 * i, .03 - .045 * i, .787), 'navy', (0, 0, 7)) for i in range(4)]; m.cyl(.035, .045, .07, (.26, .04, .77), 'navy', seg=8); m.rod((.26, .04, .82), (.36, .1, 1.06), .008, 'white', r2=.02); [book(m, -.5 + .05 * i, .16, .77, ['red', 'green', 'leather', 'blue'][i], .2 + .02 * (i % 2)) for i in range(4)]; m.cyl(.045, .045, .1, (.48, .12, .77), 'cream', seg=8); m.ico(.025, (.48, .12, .9), 'flame', (1, 1, 1.7), glow=.95)
@model
def nightstand(m): m.box((.46, .42, .5), (0, 0, .3), 'wood', bevel=.014); m.box((.52, .48, .05), (0, 0, .57), 'wood3', bevel=.012); [(m.box((.38, .02, .18), (0, -.215, .19 + .22 * i), 'wood2', bevel=.006), knob(m, 0, -.235, .19 + .22 * i)) for i in range(2)]; m.cyl(.07, .07, .015, (.1, 0, .6), 'iron', seg=10); m.cyl(.035, .035, .1, (.1, 0, .61), 'cream', seg=8); m.ico(.024, (.1, 0, .74), 'flame', (1, 1, 1.7), glow=.95); m.box((.14, .19, .04), (-.1, .02, .62), 'red', (0, 0, 14))
@model
def dresser(m):
    m.box((1.08, .5, .84), (0, 0, .48), 'wood', bevel=.016); m.box((1.16, .56, .06), (0, 0, .93), 'wood3', bevel=.014); m.box((1.12, .52, .07), (0, 0, .05), 'wood2', bevel=.012)
    for i in range(3): m.box((.98, .02, .22), (0, -.255, .2 + .26 * i), 'wood2', bevel=.008); [knob(m, x, -.28, .2 + .26 * i) for x in (-.28, .28)]
    m.box((.9, .34, .01), (0, 0, .965), 'white', mat='weave'); m.cyl(.06, .1, .2, (-.3, 0, .97), 'blue', seg=11); [m.rod((-.3, 0, 1.15), (-.3 + S(i * 1.3) * .14, Co(i * 1.3) * .14, 1.42), .008, 'green') for i in range(5)]; [m.ico(.03, (-.3 + S(i * 1.3) * .14, Co(i * 1.3) * .14, 1.43), 'berry') for i in range(5)]; m.box((.2, .03, .26), (.28, .06, 1.09), 'gold', (-10, 0, 0)); m.box((.15, .035, .2), (.28, .058, 1.09), 'cream', (-10, 0, 0))
@model
def kitchen(m):
    m.box((1.7, .6, .78), (0, 0, .42), 'wood', bevel=.014); m.box((1.78, .68, .08), (0, -.01, .85), 'stone3', bevel=.018); [(m.box((.46, .02, .6), (-.56 + .56 * i, -.305, .42), 'wood2', bevel=.008), knob(m, -.4 + .56 * i, -.325, .52, 'iron')) for i in range(3)]; m.box((.44, .36, .02), (-.5, 0, .895), 'iron', bevel=.006); m.box((.36, .28, .02), (-.5, 0, .9), 'black'); m.cyl(.13, .15, .16, (.18, .06, .89), 'iron', seg=12); m.cyl(.16, .16, .02, (.18, .06, 1.05), 'irondk', seg=12); knob(m, .18, .06, 1.08, 'wood3'); m.box((.34, .22, .03), (.58, -.1, .905), 'wood3', (0, 0, 8), bevel=.008); m.push((.56, -.1, .92), (0, 0, 30), .5); REG['i_bread'](m); m.pop(); m.rod((-.8, .28, 1.5), (.8, .28, 1.5), .016, 'iron'); [m.rod((x, .28, .9), (x, .28, 1.5), .02, 'wood2') for x in (-.8, .8)]; [(m.rod((-.5 + .3 * i, .28, 1.5), (-.5 + .3 * i, .26, 1.34), .01, 'iron'), m.cyl(.07, .08, .03, (-.5 + .3 * i, .24, 1.22), 'gold' if i % 2 else 'iron', (78, 0, 0), seg=11)) for i in range(4)]
@model
def washstand(m): legs(m, .27, .17, .72, 'wood2', .05); m.box((.68, .46, .05), (0, 0, .74), 'wood', bevel=.012); m.box((.6, .38, .04), (0, 0, .24), 'wood3'); m.cyl(.12, .2, .12, (0, -.02, .76), 'white', seg=16); m.cyl(.165, .165, .01, (0, -.02, .87), 'ice', seg=16, mat='plain'); m.cyl(.07, .09, .2, (0, .02, .26), 'white', seg=11); m.rod((.32, .18, .76), (.32, .18, 1.3), .018, 'wood2'); m.rod((-.32, .18, .76), (-.32, .18, 1.3), .018, 'wood2'); m.rod((-.34, .18, 1.28), (.34, .18, 1.28), .02, 'wood3'); m.box((.3, .02, .36), (.05, .18, 1.1), 'white', mat='weave'); m.box((.3, .024, .04), (.05, .18, .98), 'red', mat='weave')
@model
def clock(m):
    m.box((.42, .3, 1.2), (0, 0, .72), 'wood', bevel=.014); m.box((.52, .38, .16), (0, 0, .08), 'wood2', bevel=.02); m.box((.54, .38, .5), (0, 0, 1.6), 'wood2', bevel=.016); m.extrude([(-.32, 0), (.32, 0), (.2, .13), (0, .2), (-.2, .13)], .4, (0, 0, 1.85), 'wooddark'); m.cyl(.19, .19, .02, (0, -.19, 1.6), 'gold', (90, 0, 0), seg=22); m.cyl(.165, .165, .025, (0, -.19, 1.6), 'cream', (90, 0, 0), seg=22); [m.box((.014, .006, .035), (S(i * PI / 6) * .14, -.218, 1.6 + Co(i * PI / 6) * .14), 'black', (0, math.degrees(i * PI / 6), 0)) for i in range(12)]; m.box((.016, .008, .1), (.03, -.222, 1.63), 'black', (0, 35, 0)); m.box((.012, .008, .13), (-.05, -.224, 1.64), 'black', (0, -55, 0)); m.box((.24, .02, .8), (0, -.15, .76), 'black'); m.box((.24, .03, .8), (0, -.152, .76), 'glow', glow=.12); m.rod((0, -.17, 1.1), (.03, -.17, .62), .008, 'gold'); m.cyl(.06, .06, .015, (.03, -.165, .56), 'gold', (90, 0, 0), seg=14)
@model
def coatrack(m):
    m.rod((0, 0, .1), (0, 0, 1.75), .032, 'wooddark'); [m.rod((0, 0, .22), (Co(a) * .26, S(a) * .26, .02), .024, 'wooddark') for a in (.3, 2.4, 4.5)]; [m.rod((0, 0, 1.58), (Co(a) * .17, S(a) * .17, 1.72), .016, 'wood3') for a in (0, 1.57, 3.14, 4.71)]; m.extrude([(-.17, 0), (.17, 0), (.1, .7), (-.1, .7)], .12, (-.14, -.02, .86), 'red', mat='weave'); m.push((.17, 0, 1.6), (0, 14, 0), .8); REG['i_woolhat'](m); m.pop(); m.box((.09, .05, .7), (.05, -.14, 1.2), 'navy', mat='knit')
@model
def plant(m):
    m.cyl(.15, .2, .28, (0, 0, 0), 'red', seg=13); m.cyl(.21, .21, .04, (0, 0, .26), 'red', seg=13); m.cyl(.17, .17, .02, (0, 0, .28), 'wooddark', seg=10); m.rod((0, 0, .28), (0, 0, .95), .02, 'bark')
    for i in range(4): [m.card((i + q) % 2, (0, 0, .42 + .15 * i), (Co(q * .9 + i), S(q * .9 + i), .25), .36 - .06 * i, W=.6, droop=.15, fold=.16, shade=(.45, 1), rows=2) for q in range(7)]
    m.card(0, (0, 0, .9), (0, 0, 1), .25, up=(1, 0, 0), droop=0, rows=2)
@model
def basket(m):
    m.cyl(.2, .27, .32, (0, 0, .01), 'straw', seg=16); [ring(m, .205 + .022 * i, .03 + .06 * i, .016, 'rope' if i % 2 else 'straw', 18) for i in range(6)]; ring(m, .28, .34, .024, 'rope'); [m.rod((Co(a) * .26 * k, 0, .34 + S(a) * .26), (Co(a + .4) * .26 * k, 0, .34 + S(a + .4) * .26), .016, 'rope', seg=5) for k in (1,) for a in [i * .4 for i in range(8)]]; [m.ico(.09, (S(i * 2.1) * .12, Co(i * 2.1) * .12, .34), ['red', 'cream', 'blue', 'white'][i % 4], mat='knit') for i in range(5)]
@model
def carving(m):
    m.cyl(.32, .3, .14, (0, 0, 0), 'bark2', seg=12, cap='woodend'); c = 'wood2'; m.ico(.24, (0, .04, .46), c, (1, .9, 1.25), jitter=.05); m.ico(.17, (0, -.02, .86), c, (1, 1, .95), jitter=.05); m.ico(.09, (0, -.17, .82), 'wood3', (.9, 1.1, .8)); m.ico(.03, (0, -.27, .84), 'black'); [(m.ico(.055, (s * .13, .02, 1.02), c), m.ico(.02, (s * .07, -.155, .91), 'black'), m.rod((s * .2, -.04, .62), (s * .17, -.24, .46), .07, c, r2=.055), m.rod((s * .13, -.05, .24), (s * .15, -.18, .16), .1, c, r2=.08)) for s in (-1, 1)]; m.push((0, -.28, .5), (0, 60, 90), .55); REG['i_fish'](m); m.pop()
@model
def globe(m): [m.rod((0, 0, .1), (Co(a) * .2, S(a) * .2, 0), .02, 'wooddark') for a in (.5, 2.6, 4.7)]; m.cyl(.03, .05, .5, (0, 0, .06), 'wood2', seg=9); m.ico(.2, (0, 0, .82), 'blue'); [m.ico(.09, (S(i * 2.4) * .15, Co(i * 2.4) * .15, .82 + .1 * S(i * 1.7)), 'green' if i % 2 else 'yellow', (1.1, 1.1, .8), jitter=.3) for i in range(7)]; [m.rod((S(a) * .235, 0, .82 + Co(a) * .235), (S(a + .3) * .235, 0, .82 + Co(a + .3) * .235), .014, 'gold', seg=5) for a in [i * .3 for i in range(11)]]
@model
def kegs(m):
    def keg(x, z): m.push((x, -.3, z), (-90, 0, 0)); m.cyl(.2, .24, .3, (0, 0, 0), 'wood2', seg=12, cap='wood3'); m.cyl(.24, .2, .3, (0, 0, .3), 'wood2', seg=12, cap='wood3'); [m.cyl(r, r, .035, (0, 0, h), 'irondk', seg=12) for h, r in ((.06, .215), (.24, .245), (.34, .245), (.52, .215))]; m.pop()
    [keg(x, .27) for x in (-.4, .1)]; keg(-.15, .69); keg(.52, .27) if False else None; [m.box((1.2, .07, .07), (-.12, y, .035), 'wooddark') for y in (-.2, .2)]; m.rod((-.15, -.32, .62), (-.15, -.42, .62), .018, 'gold'); m.cyl(.05, .05, .12, (.44, -.1, 0), 'steel', seg=9)
# ---------- rugs
@model
def rug_round(m):
    cs = ['red', 'cream', 'navy', 'red2', 'cream', 'yellow', 'red', 'navy']; [ring(m, .08 + .094 * i, .016, .05, cs[i % 8], 9 + 2 * i, mat='knit') for i in range(8)]; m.cyl(.06, .06, .03, (0, 0, 0), 'red', seg=9, mat='knit'); return dict(ao=0)
@model
def rug_long(m):
    m.mat = 'weave'; m.box((.8, 2.6, .02), (0, 0, .012), 'navy', vary=0); [m.box((.8, .05, .014), (0, y * s, .02), c, vary=0) for s in (-1, 1) for y, c in ((1.2, 'white'), (1.1, 'red'), (1.0, 'white'))]; [m.box((.2, .2, .012), (0, -.8 + .32 * i, .02), 'red' if i % 2 else 'white', (0, 0, 45), vary=0) for i in range(6)]; [m.box((.09, .09, .014), (0, -.8 + .32 * i, .022), 'white' if i % 2 else 'red', (0, 0, 45), vary=0) for i in range(6)]; [m.box((.03, 1.9, .012), (s * .33, 0, .02), 'yellow', vary=0) for s in (-1, 1)]; [m.box((.03, .1, .012), (-.36 + .06 * i, s * 1.34, .008), 'white') for i in range(13) for s in (-1, 1)]; return dict(ao=0)
@model
def rug_polar(m):
    m.mat = 'fur'; _pelt(m, 'white', 'snow', 1.45); m.ico(.26, (0, -1.3, .17), 'white', (1, 1.15, .8), jitter=.04); m.box((.19, .24, .13), (0, -1.54, .12), 'cream', bevel=.03); m.mat = None; m.ico(.045, (0, -1.67, .15), 'black')
    for s in (-1, 1): m.ico(.06, (s * .18, -1.18, .35), 'white', mat='fur'); m.ico(.025, (s * .1, -1.5, .25), 'black')
# ---------- on the walls: back plane y=0, facing -Y
def _frame(m, w, h, z, c='gold'): m.box((w + .14, .05, h + .14), (0, -.03, z), c, bevel=.02); m.box((w, .03, h), (0, -.045, z), 'navy', vary=0)
@model
def painting2(m):
    _frame(m, .86, .58, 1.55); y = -.064
    for i in range(14): x = -.4 + .062 * i; h = .17 + .07 * S(i * .8); m.box((.05, .008, h), (x, y, 1.68 + .05 * S(i * .6)), ['green', 'leaf', 'blue'][i % 3], (0, 8 * S(i), 0), vary=.2, glow=.35, mat='plain')
    m.extrude([(-.43, 0), (.43, 0), (.43, .06), (.22, .17), (.02, .07), (-.18, .2), (-.43, .08)], .014, (0, y, 1.27), 'snow'); [m.ico(.008, (-.38 + .11 * i, y, 1.78 + .03 * (i % 3)), 'white', glow=.6) for i in range(8)]; m.box((.07, .016, .05), (.1, y - .005, 1.33), 'red'); return NG
@model
def painting3(m):
    _frame(m, .8, .58, 1.55, 'wooddark'); y = -.064; m.box((.8, .01, .34), (0, y, 1.67), 'cream', vary=0); m.box((.8, .012, .24), (0, y, 1.38), 'blue', vary=0); m.extrude([(-.24, 0), (.2, 0), (.3, .1), (-.3, .1)], .02, (0, y - .006, 1.42), 'black'); m.box((.3, .02, .07), (-.02, y - .006, 1.55), 'white'); m.box((.07, .022, .16), (0, y - .006, 1.66), 'red'); [m.ico(.05 + .012 * i, (-.06 - .07 * i, y - .004, 1.77 + .02 * i), 'stone3', (1.3, .2, .8)) for i in range(3)]; return NG
@model
def tapestry(m):
    m.rod((-.72, -.07, 2.06), (.72, -.07, 2.06), .025, 'wood3'); m.mat = 'weave'; m.box((1.3, .025, 1.5), (0, -.07, 1.3), 'red2'); [m.box((1.3, .03, .05), (0, -.071, z), c) for z, c in ((1.95, 'yellow'), (1.88, 'navy'), (.72, 'navy'), (.65, 'yellow'))]
    for x, s in ((-.35, 1), (.35, -1)): m.extrude([(-.1, 0), (-.06, 0), (-.05, .16), (.1, .16), (.11, 0), (.15, 0), (.16, .22), (.22, .36), (.15, .38), (.1, .28), (-.12, .28)] if s > 0 else [(-.15, 0), (-.11, 0), (-.1, .16), (.05, .16), (.06, 0), (.1, 0), (.12, .28), (-.1, .28), (-.15, .38), (-.22, .36), (-.16, .22)], .03, (x, -.074, 1.25), 'cream')
    m.box((.05, .034, .5), (0, -.073, 1.35), 'green'); [m.box((.26 - .06 * i, .035, .05), (0, -.074, 1.25 + .11 * i), 'green', bevel=.004) for i in range(4)]; [m.box((.07, .034, .07), (-.5 + .2 * i, -.073, 1.02), 'yellow' if i % 2 else 'white', (0, 45, 0)) for i in range(6)]; [m.box((.03, .02, .1), (-.6 + .1 * i, -.07, .52), 'cream') for i in range(13)]; return NG
@model
def mirror(m): m.extrude([(-.27, -.38), (.27, -.38), (.3, .2), (.16, .42), (0, .5), (-.16, .42), (-.3, .2)], .05, (0, -.03, 1.5), 'wood'); m.extrude([(-.2, -.31), (.2, -.31), (.22, .17), (.11, .33), (0, .38), (-.11, .33), (-.22, .17)], .02, (0, -.055, 1.5), 'ice', mat='metal', vary=0); [m.ico(.035, (S(a) * .29, -.06, 1.52 + Co(a) * .42), 'gold') for a in (-1.2, -.6, 0, .6, 1.2)]; return NG
@model
def curtain(m):
    m.rod((-.72, -.1, 1.96), (.72, -.1, 1.96), .02, 'iron'); [m.ico(.035, (s * .74, -.1, 1.96), 'gold') for s in (-1, 1)]; m.mat = 'weave'; [m.rod((s * (.36 + .055 * i), -.1 - .018 * (i % 2), 1.95), (s * (.46 + .038 * i), -.1 - .018 * (i % 2), .8), .034, ['red', 'red2'][i % 2], seg=7) for s in (-1, 1) for i in range(7)]; [m.rod((-.66 + .11 * i, -.1 - .02 * (i % 2), 1.95), (-.66 + .11 * i, -.1 - .02 * (i % 2), 1.76), .05, ['red2', 'red'][i % 2], seg=7) for i in range(13)]; [m.box((.3, .07, .05), (s * .56, -.11, 1.2), 'yellow') for s in (-1, 1)]; return NG
@model
def garland(m):
    for i in range(16):
        x = -.94 + .125 * i; z = 2.02 - .22 * S(PI * ((x + .94) % .94) / .94); [m.card(4 if k else 0, (x, -.09, z), (.6 * k, -.35, -.35 + .5 * abs(k)), .2, up=(0, -1, 0), W=.6, droop=.05, fold=.12, shade=(.6, 1), rows=2) for k in (-1, 0, 1)]
        if i % 2: m.ico(.032, (x, -.16, z - .03), 'berry')
        elif i % 4 == 0: m.ico(.026, (x, -.17, z + .02), 'flame', glow=.9)
    [m.box((.2, .05, .1), (x, -.13, 2.05), 'red', bevel=.03) for x in (-.94, 0, .94)]; return NG
def _plaque(m, c='wooddark'): m.extrude([(0, -.32), (.24, -.08), (.22, .22), (0, .3), (-.22, .22), (-.24, -.08)], .06, (0, -.03, 1.55), c)
@model
def trophy_wolf(m):
    _plaque(m); m.mat = 'fur'; m.rod((0, -.04, 1.5), (0, -.26, 1.62), .15, 'stone2', r2=.12); m.ico(.14, (0, -.32, 1.66), 'stone2', (1, 1.05, .95)); m.rod((0, -.4, 1.63), (0, -.58, 1.58), .068, 'stone3', r2=.048); [(m.rod((s * .08, -.28, 1.74), (s * .11, -.26, 1.9), .045, 'stone2', r2=.01)) for s in (-1, 1)]; m.mat = None; m.ico(.03, (0, -.6, 1.6), 'black'); [m.ico(.02, (s * .06, -.43, 1.7), 'yellow') for s in (-1, 1)]; return NG
@model
def trophy_moose(m):
    _plaque(m); m.mat = 'fur'; m.rod((0, -.04, 1.45), (0, -.3, 1.6), .18, 'furdk', r2=.13); m.ico(.14, (0, -.36, 1.66), 'furdk', (.95, 1.1, .95)); m.rod((0, -.42, 1.62), (0, -.72, 1.48), .1, 'leather2', r2=.1); m.ico(.11, (0, -.74, 1.46), 'leather2', (1, .9, .9)); [m.rod((s * .1, -.32, 1.72), (s * .25, -.3, 1.76), .045, 'furdk', r2=.012) for s in (-1, 1)]; m.mat = None; [m.ico(.022, (s * .1, -.46, 1.7), 'black') for s in (-1, 1)]
    for s in (-1, 1): m.rod((s * .07, -.34, 1.77), (s * .3, -.32, 1.92), .035, 'bone', seg=7); m.push((s * .3, -.32, 1.92), (0, s * -34, 0)); m.extrude([(-.02, -.08), (.24, -.02), (.42, .05), (.35, .11), (.45, .19), (.32, .22), (.34, .34), (.19, .27), (.08, .32), (0, .16)] if s > 0 else [(.02, -.08), (0, .16), (-.08, .32), (-.19, .27), (-.34, .34), (-.32, .22), (-.45, .19), (-.35, .11), (-.42, .05), (-.24, -.02)], .04, color='bone', rot=(-24, 0, 0), bevel=.012); m.pop()
    return NG
@model
def trophy_bear(m):
    _plaque(m); m.mat = 'fur'; m.rod((0, -.04, 1.5), (0, -.22, 1.58), .19, 'furdk', r2=.17); m.ico(.2, (0, -.3, 1.62), 'furdk'); m.rod((0, -.44, 1.57), (0, -.58, 1.54), .1, 'leather', r2=.075); [m.ico(.06, (s * .14, -.25, 1.79), 'furdk') for s in (-1, 1)]; m.mat = None; m.ico(.036, (0, -.64, 1.57), 'black'); [m.ico(.02, (s * .075, -.46, 1.67), 'black') for s in (-1, 1)]; m.box((.11, .09, .03), (0, -.55, 1.46), 'red2', bevel=.01); return NG
@model
def shieldwall(m):
    for s in (-1, 1): m.push((0, -.05, 1.55), (0, s * 45, 0)); m.rod((0, 0, -.5), (0, 0, .55), .018, 'wood3'); m.extrude([(-.05, -.05), (.05, -.05), (.17, -.13), (.22, -.01), (.18, .11), (.05, .05), (-.05, .06)] if s > 0 else [(.05, -.05), (.05, .06), (-.05, .05), (-.18, .11), (-.22, -.01), (-.17, -.13), (-.05, -.05)], .035, (0, 0, .46), 'steel'); m.pop()
    m.push((0, -.1, 1.55), (90, 0, 0)); _shield(m, .3); m.pop(); return NG
def _shield(m, r, a='red', b='cream', rim='irondk'):
    n = 24
    for q in range(4):
        V = [(0, 0, .035)] + [(Co(q * PI / 2 + i * PI / 12) * r, S(q * PI / 2 + i * PI / 12) * r, 0) for i in range(7)]; m.poly(V, [(0, i + 1, i + 2) for i in range(6)], a if q % 2 else b, vary=.03, mat='wood', two=True)
    [m.rod((Co(2 * PI * i / n) * r, S(2 * PI * i / n) * r, 0), (Co(2 * PI * (i + 1) / n) * r, S(2 * PI * (i + 1) / n) * r, 0), .016, rim, seg=6) for i in range(n)]; m.cyl(r * .3, r * .2, .045, (0, 0, .02), 'iron', seg=14); m.ico(r * .2, (0, 0, .06), 'steel', (1, 1, .7)); [m.ico(.012, (Co(i * PI / 4) * r * .8, S(i * PI / 4) * r * .8, .02), 'steel') for i in range(8)]
@model
def potshelf(m): m.box((1.2, .24, .045), (0, -.14, 1.62), 'wood', bevel=.01); [m.extrude([(0, 0), (0, -.2), (-.18, 0)], .04, (x, -.03, 1.6), 'wooddark', (0, 0, 90)) for x in (-.5, .5)]; m.rod((-.55, -.2, 1.55), (.55, -.2, 1.55), .012, 'iron'); [(m.rod((x, -.2, 1.55), (x, -.2, 1.44), .008, 'iron'), m.cyl(.09, .1, .09, (x, -.2, 1.33), c, seg=12)) for x, c in ((-.38, 'gold'), (-.1, 'iron'), (.2, 'gold'))]; m.rod((.42, -.2, 1.55), (.42, -.2, 1.25), .012, 'wood3'); [m.cyl(.055, .06, .13, (-.45 + .2 * i, -.14, 1.645), ['cream', 'red', 'blue', 'green', 'cream'][i], seg=10) for i in range(5)]; return NG
@model
def coathooks(m): m.box((1.1, .045, .16), (0, -.025, 1.6), 'wood', bevel=.012); [(m.rod((-.42 + .21 * i, -.05, 1.58), (-.42 + .21 * i, -.13, 1.56), .014, 'irondk'), m.rod((-.42 + .21 * i, -.13, 1.56), (-.42 + .21 * i, -.14, 1.62), .014, 'irondk')) for i in range(5)]; m.box((.16, .07, .62), (-.42, -.12, 1.28), 'navy', bevel=.03, mat='knit'); m.box((.3, .1, .7), (.05, -.12, 1.22), 'hide', bevel=.04, taper=(.6, .8)); m.push((.42, -.14, 1.42), scale=.6); REG['i_woolhat'](m); m.pop(); return NG
@model
def wallmap(m):
    m.box((1.0, .015, .7), (0, -.02, 1.5), 'cream', mat='leather', vary=0); y = -.031; m.extrude([(-.46, -.3), (-.1, -.31), (-.16, -.1), (-.02, .02), (-.12, .16), (.02, .31), (-.46, .31)], .008, (0, y, 1.5), 'ice', bevel=0); m.extrude([(.18, -.2), (.34, -.12), (.32, .06), (.2, .02)], .008, (0, y, 1.5), 'ice', bevel=0); [m.extrude([(-.05, 0), (.05, 0), (0, .08)], .009, (x, y, z), 'leather', bevel=0) for x, z in ((.08, 1.68), (.17, 1.72), (.26, 1.67), (.36, 1.7), (.1, 1.3))]; [m.ico(.014, (x, y - .004, z), 'red') for x, z in ((.05, 1.42), (.28, 1.36), (.4, 1.55))]; [m.rod((s * .52, -.02, 1.13), (s * .52, -.02, 1.87), .018, 'wood3') for s in (-1, 1)]; return NG
@model
def sconce(m): m.extrude([(0, -.16), (.07, -.06), (.06, .1), (0, .16), (-.06, .1), (-.07, -.06)], .025, (0, -.015, 1.62), 'irondk'); m.rod((0, -.03, 1.55), (0, -.17, 1.52), .014, 'irondk'); m.cyl(.06, .06, .02, (0, -.18, 1.52), 'iron', seg=10); m.cyl(.03, .028, .13, (0, -.18, 1.54), 'cream', seg=8); m.ico(.026, (0, -.18, 1.71), 'flame', (1, 1, 1.8), glow=.95); return NG
@model
def runeboard(m):
    m.box((1.0, .05, .34), (0, -.03, 1.7), 'wood', bevel=.02); [m.rod((x + a * .08, -.058, 1.7 + b * .1), (x + c * .08, -.058, 1.7 + d * .1), .011, 'gold', seg=5) for x, L in ((-.36, ((-.5, -1, -.5, 1), (-.5, 1, .5, .3), (-.5, .2, .5, -.5))), (-.12, ((-.5, -1, -.5, 1), (-.5, 1, .5, .4), (.5, .4, .5, -1))), (.12, ((0, -1, 0, 1), (0, .2, .6, 1), (0, .2, -.6, 1))), (.36, ((-.5, -1, -.5, 1), (-.5, 1, .5, .5), (.5, .5, -.5, 0), (-.5, 0, .5, -1)))) for a, b, c, d in L]; return NG
# ---------- lights and yard
@model
def candelabra(m):
    m.cyl(.14, .1, .04, (0, 0, 0), 'irondk', seg=12); m.rod((0, 0, .04), (0, 0, 1.2), .018, 'irondk'); [m.ico(.03, (0, 0, z), 'iron') for z in (.35, .75, 1.1)]
    for x, z in ((-.24, 1.16), (0, 1.28), (.24, 1.16)): x and [m.rod((0, 0, 1.0), (x * .8, 0, 1.0), .013, 'irondk'), m.rod((x * .8, 0, 1.0), (x, 0, z), .013, 'irondk')]; m.cyl(.045, .045, .015, (x, 0, z), 'iron', seg=9); m.cyl(.024, .022, .13, (x, 0, z), 'cream', seg=8); m.ico(.024, (x, 0, z + .17), 'flame', (1, 1, 1.8), glow=.95)
@model
def oillamp(m): m.cyl(.12, .18, .09, (0, 0, 0), 'stone2', seg=14); m.cyl(.15, .15, .01, (0, 0, .08), 'yellow', seg=14); m.box((.05, .12, .02), (0, -.17, .085), 'stone2', bevel=.008); m.ico(.04, (0, -.17, .15), 'flame', (1, 1, 1.9), glow=.95)
@model
def chandelier(m):
    z = 1.72; m.rod((0, 0, 2.42), (0, 0, z + .1), .012, 'rope'); ring(m, .4, z, .022, 'irondk'); [m.rod((0, 0, 2.05), (Co(a) * .4, S(a) * .4, z), .008, 'rope', seg=4) for a in (0, 2.09, 4.19)]
    for i in range(6):
        a = i * PI / 3; p = [(Co(a) * .12, S(a) * .12, z - .06), (Co(a) * .36, S(a) * .36, z - .1), (Co(a + .2) * .55, S(a + .2) * .55, z + .04), (Co(a + .3) * .6, S(a + .3) * .6, z + .22)]; [m.rod(u, v, .02 - .004 * k, 'bone', r2=.016 - .004 * k, seg=6) for k, (u, v) in enumerate(zip(p, p[1:]))]; m.rod(p[1], (Co(a - .2) * .5, S(a - .2) * .5, z + .08), .012, 'bone', r2=.004); m.cyl(.03, .03, .012, (Co(a) * .4, S(a) * .4, z + .02), 'iron', seg=8); m.cyl(.018, .017, .09, (Co(a) * .4, S(a) * .4, z + .03), 'cream', seg=7); m.ico(.02, (Co(a) * .4, S(a) * .4, z + .15), 'flame', (1, 1, 1.8), glow=.95)
    return NG
@model
def icelantern(m): m.mat = 'plain'; [m.box((.09, .05, .4), (Co(a) * .16, S(a) * .16, .2), 'ice', (0, 0, math.degrees(a) + 90), bevel=.015, vary=.1) for a in [i * PI / 4 for i in range(8)]]; m.mat = None; m.ico(.09, (0, 0, .16), 'flame', (1, 1, 1.6), glow=.95); m.cyl(.23, .23, .04, (0, 0, 0), 'snow', seg=14); ring(m, .18, .4, .035, 'ice', 12, mat='plain')
@model
def icebear(m):
    m.mat = 'plain'; c = 'ice'; m.box((.9, .6, .16), (0, 0, .08), 'snow', bevel=.05, mat='snow'); m.ico(.27, (0, .12, .56), c, (1, 1.25, .95)); m.ico(.24, (0, -.16, .62), c, (.95, 1.1, 1)); m.ico(.15, (0, -.46, .78), c, (.95, 1.15, .9)); m.rod((0, -.54, .75), (0, -.68, .7), .075, c, r2=.055); [(m.ico(.04, (s * .1, -.4, .92), c), m.rod((s * .16, -.26, .5), (s * .17, -.3, .14), .09, c, r2=.085), m.rod((s * .16, .28, .48), (s * .18, .3, .14), .1, c, r2=.09)) for s in (-1, 1)]
@model
def flagpole(m):
    m.cyl(.16, .13, .14, (0, 0, 0), 'stone2', seg=10); m.cyl(.05, .035, 4.2, (0, 0, .1), 'white', seg=9); m.ico(.07, (0, 0, 4.34), 'gold'); V, F = [], []; n = 12
    for j in (0, 1):
        for i in range(n + 1): x = .06 + i * .09; V.append((x, .05 * S(i * .9) * (i / n), 4.12 - .72 * j - .03 * i / n))
    m.poly(V, [(i, n + 1 + i, n + 2 + i, i + 1) for i in range(n)], 'red', vary=0, mat='weave', two=True)
    for w, c, o in ((.2, 'white', .004), (.1, 'navy', .008)):
        for s in (-1, 1): m.box((1.06, .004, w), (.6, s * (.03 + o), 3.74), c, mat='weave', vary=0); m.box((w, .004, .7), (.42, s * (.03 + o), 3.75), c, mat='weave', vary=0)
    return NG
@model
def sign(m): m.log((0, .03, 0), (0, .03, 1.5), .05, 'wooddark', 7); m.box((.9, .05, .42), (0, -.04, 1.2), 'wood3', bevel=.02); m.box((.82, .02, .34), (0, -.066, 1.2), 'cream', bevel=.008); [m.box((.6 - .14 * (i % 2), .006, .028), (-.02, -.08, 1.29 - .09 * i), 'black') for i in range(3)]; [knob(m, x, -.07, 1.36, 'iron', .014) for x in (-.4, .4)]
@model
def birdtable(m):
    m.log((0, 0, 0), (0, 0, 1.2), .045, 'birch', 7); m.box((.52, .42, .04), (0, 0, 1.22), 'wood', bevel=.01); [m.box((.03, .03, .32), (a * .2, b * .15, 1.4), 'wood2') for a in (-1, 1) for b in (-1, 1)]; [m.box((.62, .32, .03), (0, s * .13, 1.62), 'red', (s * -30, 0, 0)) for s in (-1, 1)]; [m.box((.6, .3, .05), (0, s * .13, 1.66), 'snow', (s * -30, 0, 0), bevel=.02) for s in (-1, 1)]; [m.rod((.3, 0, 1.0), (.3 + .1 * S(i), .1 * Co(i), 1.28), .007, 'straw') for i in range(9)]; [(m.ico(.045, (x, y, 1.29), c, (1, 1.4, 1)), m.ico(.03, (x, y - .05, 1.34), 'black')) for x, y, c in ((-.1, -.05, 'red'), (.12, .05, 'yellow'))]
@model
def doghouse(m):
    m.box((.92, 1.1, .08), (0, 0, .06), 'wooddark'); [m.box((.05, 1.06, .62), (s * .42, 0, .4), 'wood', bevel=.01) for s in (-1, 1)]; m.box((.84, .05, .62), (0, .5, .4), 'wood'); [m.box((.2, .05, .62), (s * .32, -.5, .4), 'wood2') for s in (-1, 1)]; [m.extrude([(-.44, 0), (.44, 0), (0, .36)], .05, (0, y, .7), 'wood3') for y in (-.5, .5)]; [m.box((.68, 1.3, .05), (s * .25, 0, .93), 'red', (0, s * 39, 0)) for s in (-1, 1)]; [m.box((.66, 1.28, .08), (s * .26, 0, .99), 'snow', (0, s * 39, 0), bevel=.035) for s in (-1, 1)]; m.box((.72, .9, .06), (0, 0, .13), 'furlt', mat='fur'); m.push((0, -.55, .82), (0, 0, 0), .5); m.box((.4, .04, .12), (0, 0, 0), 'cream', bevel=.02); m.pop()
# ---------- improvements. Wall overlays face -Y and sit just outside the logs
def _open(kind, x, z): return (kind == 'd' and abs(x) < .56 and z < 2.1) or (kind == 'w' and abs(x) < .52 and .78 < z < 1.78)
def _panel(m, k):
    n = 11
    for i in range(n):
        x = -.91 + .182 * i; c = ['wood', 'wood3', 'plank', 'wood2'][i % 4]
        for a, b in (((0, 2.28),) if not (k and abs(x) < .6) else ((2.1, 2.28),) if k == 'd' else ((0, .8), (1.76, 2.28))): m.box((.176, .035, b - a), (x, -.185, (a + b) / 2), c, vary=.05, bevel=.006)
        if i < n - 1 and not (k and abs(x + .09) < .56): m.box((.05, .02, 2.26), (x + .091, -.206, 1.14), 'wood', bevel=.005)
    m.box((2.0, .05, .1), (0, -.2, .06), 'wood2', bevel=.01); m.box((2.0, .05, .1), (0, -.2, 2.24), 'wood2', bevel=.01); return NG
def _grid(m, k, dz, dx, fn):
    z = dz / 2; j = 0
    while z < 2.28:
        x = -1 + dx / 2 - (dx / 2 if j % 2 else 0)
        while x < 1.02:
            if not _open(k, x, z): fn(max(-1 + dx * .3, min(1 - dx * .3, x)), z, j)
            x += dx
        z += dz; j += 1
    return NG
def _shingle(m, k): return _grid(m, k, .2, .25, lambda x, z, j: m.box((.24, .02, .26), (x, -.19, z), 'birch' if (j * 7 + int(x * 9)) % 3 else 'cream', (-7, 0, m.rng.uniform(-2, 2)), vary=.12, mat='birch'))
def _stoned(m, k): return _grid(m, k, .27, .36, lambda x, z, j: m.box((.35 * m.rng.uniform(.85, 1), .12, .255), (x, -.2, z), ['stone', 'stone2', 'stone3'][m.rng.randrange(3)], (m.rng.uniform(-2, 2), m.rng.uniform(-2, 2), 0), bevel=.025, vary=.12))
def _wool(m, k):
    m.mat = 'weave'; segs = [(-.75, .5, 0, 2.2), (.75, .5, 0, 2.2)] if k else [(-.5, 1.0, 0, 2.2), (.5, 1.0, 0, 2.2)]
    for x, w, a, b in segs: m.box((w * .98, .025, b - a), (x, -.18, (a + b) / 2), 'cream'); [m.box((w * .98, .03, h), (x, -.182, z), c) for z, h, c in ((.3, .06, 'red'), (.4, .03, 'navy'), (1.9, .06, 'red'), (1.8, .03, 'navy'))]; [m.box((.07, .03, .07), (x - w / 2 + .12 + .19 * i, -.183, 1.1), 'red' if i % 2 else 'navy', (0, 45, 0)) for i in range(int(w / .19))]
    k == 'w' and m.box((1.0, .025, .76), (0, -.18, .38), 'cream'); m.mat = None; m.rod((-1, -.2, 2.2), (1, -.2, 2.2), .02, 'wood3'); return NG
def _hides(m, k):
    m.mat = 'fur'
    for x, z, c, s in ([(-.55, 1.2, 'furlt', .95), (.5, 1.15, 'hide', 1.0)] if not k else [(-.78, 1.1, 'furlt', .5), (.78, 1.15, 'hide', .5)]): m.push((x, -.175, z), (-90, 0, 0), (s, 1.15, 1)); pts = [(0, .85), (.22, .8), (.42, .84), (.46, .4), (.42, 0), (.47, -.5), (.4, -.84), (.1, -.8), (-.1, -.86), (-.4, -.8), (-.46, -.4), (-.43, .1), (-.47, .5), (-.42, .84), (-.2, .8)]; m.poly([(a, -b, .0) for a, b in pts] + [(0, 0, -.05)], [((i + 1) % 15, i, 15) for i in range(15)], c, vary=.05, two=True); m.pop()
    m.mat = None; [m.ico(.02, (x, -.22, 2.05), 'irondk') for x in (-.9, -.55, .55, .9)]; return NG
def _moss(m, k):
    for i in range(1, LOGS):
        z = -.012 + .13 + i * .285 - .142 + .012
        for j in range(16):
            x = -.94 + .125 * j
            if not _open(k, x, z): m.ico(.05, (x + m.rng.uniform(-.03, .03), -.135, z), 'turf2' if (i + j) % 3 else 'leaf', (1.5, .7, .62), jitter=.2, vary=.2, mat='moss', sub=0)
    return NG
for nm, f in (('panel', _panel), ('shingle', _shingle), ('stone', _stoned), ('wool', _wool), ('hides', _hides), ('moss', _moss)):
    for k in ('', 'd', 'w'): REG[f'up_{nm}' + (f'_{k}' if k else '')] = (lambda f, k: lambda m: f(m, k))(f, k)
def _brace(m, k):
    if not k: [m.rod((-s * .92, -.2, .08), (s * .92, -.2 - .03 * (s > 0), 2.2), .055, 'wooddark', seg=7, cap='woodend') for s in (-1, 1)]
    [m.box((.12, .09, 2.24), (s * .92, -.21, 1.13), 'wooddark', bevel=.014) for s in (-1, 1)]; m.box((1.96, .09, .12), (0, -.21, 2.2), 'wooddark', bevel=.014); k and [m.rod((s * .9, -.21, 1.65), (s * .58, -.21, 2.16), .045, 'wooddark', seg=6) for s in (-1, 1)]; return NG
def _band(m, k):
    for z in (.42, 1.92 if k != 'd' else 2.18):
        for a, b in (((-1, 1),) if not (k == 'd' and z < 2) else ((-1, -.56), (.56, 1))): m.box((b - a, .02, .1), ((a + b) / 2, -.265, z), 'irondk', bevel=.004); [m.ico(.018, (a + .08 + (b - a - .16) * i / 5, -.28, z), 'steel') for i in range(6)]
    [m.box((.1, .02, 2.2), (s * .92, -.262, 1.13), 'irondk', bevel=.004) for s in (-1, 1)]; return NG
for nm, f in (('brace', _brace), ('band', _band)):
    for k in ('', 'd', 'w'): REG[f'up_{nm}' + (f'_{k}' if k else '')] = (lambda f, k: lambda m: f(m, k))(f, k)
@model
def up_spikes(m): [m.rod((-.88 + .25 * i, -.12, .1), (-.88 + .25 * i + m.rng.uniform(-.06, .06), -.72, .72 + m.rng.uniform(-.08, .08)), .042, 'bark2', r2=.004, seg=7) for i in range(8)]; m.log((-1, -.36, .3), (1, -.36, .3), .05, 'wooddark', 7); return NG
@model
def up_oven(m): m.push((1.05, .12, 0)); m.box((.62, .72, .9), (0, 0, .45), 'stone2', bevel=.04); m.cyl(.31, .31, .62, (-.31, 0, .9), 'stone', (0, 90, 0), seg=14); m.box((.34, .04, .28), (0, -.37, .72), 'irondk', bevel=.01); m.box((.24, .03, .05), (0, -.4, .72), 'flame2', glow=.7); knob(m, .1, -.41, .8, 'iron', .025); m.pop(); return NG
@model
def up_kettle(m): m.rod((-.42, -.36, .95), (.1, -.36, .95), .016, 'irondk'); m.rod((0, -.36, .95), (0, -.36, .84), .008, 'irondk'); m.ico(.11, (0, -.36, .72), 'irondk', (1, 1, .85)); m.cyl(.06, .05, .03, (0, -.36, .8), 'iron', seg=9); m.rod((.08, -.36, .72), (.19, -.36, .8), .02, 'irondk', r2=.012); return NG
@model
def up_tripod(m): [m.rod((Co(a) * .62, S(a) * .62, 0), (0, 0, 1.42), .024, 'bark2') for a in (.5, 2.6, 4.7)]; m.rod((0, 0, 1.36), (0, 0, .86), .008, 'irondk'); m.push((0, .36, .12)); m.ico(.12, (0, -.36, .72), 'irondk', (1, 1, .85)); m.cyl(.06, .05, .03, (0, -.36, .81), 'iron', seg=9); m.rod((.08, -.36, .72), (.2, -.36, .8), .02, 'irondk', r2=.012); m.pop(); return NG
@model
def up_mantel(m):
    m.box((2.0, .5, .1), (0, -.16, 1.46), 'red', bevel=.025); m.box((1.86, .42, .1), (0, -.14, 1.37), 'wooddark', bevel=.02)
    for s in (-1, 1): m.box((.18, .16, 1.12), (s * .86, -.32, .76), 'red', bevel=.02); [m.ico(.05, (s * .86, -.41, .4 + .16 * i), 'gold', (1, .4, 1.2)) for i in range(5)]; m.extrude([(0, 0), (s * .3, .02), (s * .42, .2), (s * .3, .3), (s * .34, .16), (s * .1, .1)][::s], .06, (s * .82, -.2, 1.5), 'red2')
    m.cyl(.04, .04, .12, (-.55, -.18, 1.51), 'cream', seg=8); m.ico(.024, (-.55, -.18, 1.66), 'flame', (1, 1, 1.7), glow=.95); m.cyl(.06, .08, .16, (.5, -.2, 1.51), 'blue', seg=11); m.box((.18, .03, .2), (.05, -.12, 1.61), 'gold', (-10, 0, 0)); return NG
@model
def up_ring(m): [m.box((.3, .14, .5 + .1 * (i % 3)), (Co(a) * .8, S(a) * .8, .22), ['stone', 'stone2', 'stone3'][i % 3], (0, 8 * (i % 2), math.degrees(a) + 90), bevel=.05, vary=.1) for i, a in enumerate([.2 + k * .52 for k in range(9)])]
@model
def up_vise(m): m.box((.16, .12, .14), (-.72, -.34, .96), 'irondk', bevel=.015); m.box((.16, .05, .16), (-.72, -.44, .98), 'iron', bevel=.012); m.rod((-.72, -.44, .95), (-.72, -.6, .95), .016, 'steel'); m.rod((-.8, -.58, .95), (-.64, -.58, .95), .01, 'steel'); m.box((1.5, .05, .42), (0, .4, 1.58), 'wood3', bevel=.01); [(m.rod((x, .36, 1.44), (x, .36, 1.72), .012, 'wood2'), m.box((.05, .02, .14), (x, .355, 1.44), 'steel')) for x in (-.55, -.35, -.15, .05)]; m.push((.4, .34, 1.46), (0, 20, 0), .5); REG['i_hammer'](m); m.pop(); return NG
@model
def up_lamp(m): m.rod((.74, .36, .9), (.74, .36, 1.75), .02, 'irondk'); m.rod((.74, .36, 1.75), (.5, .1, 1.75), .016, 'irondk'); m.push((.5, .1, 1.36)); REG['lantern'](m); m.pop(); return NG
@model
def up_anvil(m): m.push((1.02, -.3, 0)); m.cyl(.24, .2, .46, (0, 0, 0), 'bark2', seg=10, cap='woodend'); m.box((.24, .2, .12), (0, 0, .52), 'steel', bevel=.02); m.box((.52, .19, .13), (0, 0, .65), 'steel', bevel=.018); m.rod((.24, 0, .67), (.48, 0, .69), .075, 'steel', r2=.012); m.push((-.05, 0, .74), (90, 0, 40), .7); REG['i_hammer'](m); m.pop(); m.pop(); return NG
@model
def up_bellows(m): m.push((-1.12, .1, 0)); [m.rod((x, y, 0), (x, y, .72), .03, 'wooddark') for x in (-.2, .2) for y in (-.3, .3)]; m.box((.46, .9, .05), (0, 0, .74), 'wood', bevel=.01); [m.box((.42 - .03 * (i % 2), .8, .07), (0, .02 * i, .8 + .07 * i), 'leather', (4 * i, 0, 0), bevel=.02) for i in range(4)]; m.box((.46, .9, .05), (0, .06, 1.1), 'wood3', (14, 0, 0), bevel=.01); m.rod((.2, 0, .8), (.55, 0, .82), .04, 'irondk', r2=.025); m.rod((0, .5, 1.2), (0, .9, 1.35), .022, 'wood3'); m.pop(); return NG
@model
def up_quench(m): m.push((.1, -.95, 0)); [m.box((.9, .05, .34), (0, s * .2, .2), 'wood2', bevel=.01) for s in (-1, 1)]; [m.box((.05, .4, .34), (s * .43, 0, .2), 'wood', bevel=.01) for s in (-1, 1)]; m.box((.84, .36, .02), (0, 0, .3), 'navy', mat='plain'); [m.box((.03, .46, .36), (x, 0, .2), 'irondk') for x in (-.3, .3)]; m.rod((.2, .05, .2), (.36, .12, .62), .014, 'steel'); m.pop(); return NG
@model
def up_skin(m): m.mat = 'fur'; m.box((.4, .42, .035), (0, -.01, .012), 'white', bevel=.016); m.box((.36, .06, .2), (0, -.21, -.07), 'white', bevel=.025); return NG
@model
def up_rackroof(m): [m.rod((s * .85, 0, 1.7), (s * .85, 0, 2.2), .04, 'bark2') for s in (-1, 1)]; [m.box((2.3, .62, .04), (0, s * .27, 2.16), 'wood', (s * -28, 0, 0)) for s in (-1, 1)]; [m.box((2.26, .58, .05), (0, s * .28, 2.21), 'birch', (s * -28, 0, 0), mat='birch') for s in (-1, 1)]; [m.box((2.24, .56, .09), (0, s * .28, 2.27), 'snow', (s * -28, 0, 0), bevel=.04) for s in (-1, 1)]; return NG
# ---------- things growing and washed ashore
@model
def moss_patch(m): [m.ico(m.rng.uniform(.09, .17), (m.rng.uniform(-.28, .28), m.rng.uniform(-.22, .22), .02), 'turf' if i % 3 else 'leaf', (1.3, 1.2, .55), jitter=.2, vary=.2, mat='moss') for i in range(11)]; m.ico(.16, (.05, .05, .02), 'stone2', (1.4, 1.2, .8), jitter=.15)
@model
def bush_rose(m):
    for i in range(11): a = i * 2.4; h = m.rng.uniform(.6, .95); p = (Co(a) * .28, S(a) * .28, h * .7); q = (Co(a) * .5, S(a) * .5, h * .82); m.rod((Co(a) * .04, S(a) * .04, 0), p, .012, 'leather2', r2=.008, seg=5); m.rod(p, q, .008, 'leather2', r2=.004, seg=4); [m.ico(.03, (q[0] + m.rng.uniform(-.1, .1), q[1] + m.rng.uniform(-.1, .1), q[2] + m.rng.uniform(-.14, .03)), 'berry', (.85, .85, 1.25), vary=.15) for _ in range(3)]
@model
def driftwood(m): m.rod((-.8, .1, .08), (.7, -.12, .1), .09, 'dead', r2=.05, seg=8, rough=.12); m.rod((.1, -.02, .12), (.45, .3, .3), .04, 'dead', r2=.012); m.rod((-.5, -.25, .05), (.35, -.4, .06), .045, 'dead', r2=.03); m.box((.7, .16, .03), (.1, .32, .03), 'wood3', (0, 4, 14)); m.ico(.12, (-.62, -.1, .05), 'turf2', (1.6, 1, .5), jitter=.25, mat='moss')
@model
def amber_wash(m): [m.ico(.06, (S(i * 2.2) * .14, Co(i * 2.2) * .14, .03), 'stone3', jitter=.1) for i in range(7)]; m.ico(.075, (0, 0, .07), 'cloud', (1.2, 1, .8), jitter=.12, glow=.5); m.ico(.045, (.1, .06, .05), 'yellow', jitter=.12, glow=.5)
@model
def old_bones(m):
    [m.rod((-.28 + .14 * i, -.2, .02), (-.26 + .14 * i, -.1, .3 - .03 * i), .018, 'bone', r2=.014) for i in range(4)]; [m.rod((-.26 + .14 * i, -.1, .3 - .03 * i), (-.24 + .14 * i, .16, .24 - .03 * i), .014, 'bone', r2=.006) for i in range(4)]; m.rod((-.4, .12, .05), (.35, .2, .05), .026, 'bone'); m.ico(.09, (.5, -.05, .08), 'bone', (1.4, 1, .9)); m.rod((.58, -.05, .06), (.72, -.08, .04), .04, 'bone', r2=.03); m.rod((.44, .05, .12), (.5, .32, .26), .018, 'bone', r2=.004); m.rod((-.1, -.36, .03), (.25, -.42, .04), .022, 'bone')
