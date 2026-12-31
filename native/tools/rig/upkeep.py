"""What things become when they are worked on: skis with skins, edges and carved tips, sleds with sides and lanterns,
chests with fittings and roses, walls with plaster, carving and shutters."""
import math
import lib
from lib import *
from stuff import _cord
from homes import ring
S, Co, PI = math.sin, math.cos, math.pi; NG = dict(ground=False); SIDE = (-1, 1)
def loft(m, P, r, col, seg=8, r2=None, **kw):
    for i, (a, b) in enumerate(zip(P, P[1:])): q = lambda t: r if r2 is None else r + (r2 - r) * t; m.rod(a, b, q(i / (len(P) - 1)), col, r2=q((i + 1) / (len(P) - 1)), seg=seg, **kw)
# ---------------------------------------------------------------- skis: one, lying along Y with the tip at -Y, its middle where the foot stands
def ski(m, L, w, body, stripe, tip=5, rise=.03, tail=False, mat=None):
    """the blade is a strip of thin slabs that bends up at the tip"""
    n = 14; y0, y1 = L * .44, -L * .56 + .3; prof = lambda t: w * (1 - .16 * S(PI * t))
    for i in range(n): a, b = i / n, (i + 1) / n; t = (a + b) / 2; m.box((prof(t), (y0 - y1) / n * 1.04, .02), (0, y0 + (y1 - y0) * t, -.006), body, bevel=.004, mat=mat)
    p, a = Vector((0, y1, -.006)), 0
    for k in range(tip): a += 8 + 3.2 * k; d = Vector((0, -Co(math.radians(a)), S(math.radians(a)))) * .075; m.box((w * (.86 - .1 * k), .082, .018), p + d / 2, body, (-a, 0, 0), bevel=.005, mat=mat); p += d
    m.box((w * .34, y0 - y1 - .1, .006), (0, (y0 + y1) / 2, .006), stripe, mat='paint')
    if tail: m.box((w * .8, .09, .018), (0, y0 + .04, .006), body, (14, 0, 0), bevel=.005, mat=mat)
    return p
def bind(m, w=.1, col='leather'): m.box((w, .2, .03), (0, .0, .016), 'leather', bevel=.01); m.rod((-.06, -.06, .06), (.06, -.06, .06), .013, col)
@model
def sk_skis(m): ski(m, 1.62, .088, 'red', 'cream'); bind(m); return NG
@model
def sk_longskis(m): p = ski(m, 2.04, .066, 'birch', 'blue', 7, mat='wood'); bind(m, .08); [m.box((.068, .03, .008), (0, y, .006), 'red', mat='paint') for y in (.72, .66, -.6, -.66)]; m.ico(.014, p, 'gold'); return NG
@model
def sk_shortskis(m): ski(m, 1.24, .13, 'green', 'yellow', 5); bind(m, .12); [m.box((.05, .05, .008), (0, y, .007), 'cream', (0, 0, 45), mat='paint') for y in (.4, .3, -.26, -.36)]; return NG
@model
def sk_skadiskis(m):
    p = ski(m, 1.84, .076, 'white', 'ice', 7, mat='metal'); bind(m, .09, 'silver' if 'silver' in C else 'steel'); [m.box((.016, .1, .01), (0, y, .008), 'ice', glow=.75) for y in (.66, .5, .34, -.3, -.46, -.62)]; m.ico(.026, p + Vector((0, 0, .015)), 'ice', glow=.8); return NG
@model
def sk_tarred(m): m.box((.092, 1.22, .008), (0, -.05, -.018), '2a1c14', mat='leather'); [m.box((.094, .02, .01), (0, y, -.012), '2a1c14') for y in (.55, -.62)]; return NG
@model
def sk_glidewax(m): m.box((.092, 1.22, .008), (0, -.05, -.018), 'yellow', mat='metal'); m.cyl(.02, .02, .03, (0, .32, .006), 'yellow', seg=10); m.box((.05, .07, .004), (0, .22, .009), 'red', mat='paint'); return NG
@model
def sk_sealskins(m): m.box((.1, .96, .016), (0, .02, -.02), 'stone2', bevel=.005, mat='fur'); [m.box((.106, .03, .034), (0, y, -.004), 'leather2', bevel=.004) for y in (.44, .22, -.2, -.44)]; [m.ico(.012, (.054, y, .004), 'bone') for y in (.44, -.44)]; return NG
@model
def sk_steeledge(m): [m.box((.008, 1.26, .024), (q * .047, -.05, -.006), 'steel', mat='metal') for q in SIDE]; [m.ico(.006, (q * .052, -.6 + .15 * i, .003), 'iron', sub=0) for q in SIDE for i in range(9)]; return NG
@model
def sk_ashbind(m): P = [(.055 * q, y, z) for q, y, z in ((-1, -.05, .045), (-1.05, .08, .075), (-.6, .16, .1), (.6, .16, .1), (1.05, .08, .075), (1, -.05, .045))]; loft(m, P, .011, 'wood3', 6); m.rod((-.062, -.07, .035), (.062, -.07, .035), .02, 'rope', seg=8); m.rod((-.055, -.02, .1), (.055, -.02, .1), .009, 'leather2'); return NG
@model
def sk_springbind(m):
    m.box((.1, .05, .06), (0, -.13, .035), 'irondk', bevel=.01, mat='metal'); P = [(.058 * q, y, z) for q, y, z in ((-1, -.1, .05), (-1.05, .08, .06), (-.6, .165, .09), (.6, .165, .09), (1.05, .08, .06), (1, -.1, .05))]; loft(m, P, .009, 'steel', 6, mat='metal')
    for q in SIDE: H = [(q * .062 + .014 * S(i * 1.6), .0 + .008 * i, .056 + .014 * Co(i * 1.6)) for i in range(12)]; loft(m, H, .004, 'steel', 4, mat='metal')
    m.box((.03, .05, .02), (0, -.17, .07), 'gold', (20, 0, 0), bevel=.005, mat='metal'); return NG
def _pole(m, tip): m.rod((0, 0, -.95), (0, 0, .13), .0125, 'birch', seg=7, mat='wood'); m.rod((0, 0, -.06), (0, 0, .1), .019, 'leather2', seg=8); m.ico(.021, (0, 0, .14), 'wood3'); _cord(m, [(0, 0, .11), (.05, .02, .02), (.04, .02, -.07), (0, 0, -.02)], .005, 'leather') if False else None; m.rod((0, 0, -.95), (0, 0, -1.02), .009, tip, r2=.002, seg=6)
@model
def sk_poles(m): _pole(m, 'bone'); [m.rod((S(a) * .075, Co(a) * .075, -.86), (S(a + .63) * .075, Co(a + .63) * .075, -.86), .007, 'wood3', seg=5) for a in [i * .628 for i in range(10)]]; [m.rod((0, 0, -.86), (S(a) * .075, Co(a) * .075, -.86), .005, 'leather', seg=4) for a in (0, 1.57, 3.14, 4.71)]; return NG
@model
def sk_ironpoles(m): _pole(m, 'steel'); m.cyl(.018, .016, .1, (0, 0, -.97), 'steel', seg=8, mat='metal'); [m.rod((S(a) * .085, Co(a) * .085, -.84), (S(a + .63) * .085, Co(a + .63) * .085, -.84), .008, 'iron', seg=5, mat='metal') for a in [i * .628 for i in range(10)]]; [m.rod((0, 0, -.84), (S(a) * .085, Co(a) * .085, -.84), .005, 'leather', seg=4) for a in (0, 1.57, 3.14, 4.71)]; [m.cyl(.021, .021, .012, (0, 0, z), 'gold', seg=8, mat='metal') for z in (-.08, .09)]; return NG
def dragon(m, col='wood2', eye='flame'):
    """a ship's head: long neck, open jaw, a curl behind. Looks along -Y, stands on the origin"""
    loft(m, [(0, .06, 0), (0, .02, .1), (0, .0, .2), (0, -.03, .29), (0, -.08, .35)], .045, col, 8, .034, mat='wood'); m.box((.062, .13, .05), (0, -.13, .372), col, (-8, 0, 0), bevel=.016, mat='wood'); m.box((.05, .11, .02), (0, -.125, .325), col, (16, 0, 0), bevel=.007, mat='wood'); [m.ico(.0105, (q * .03, -.1, .393), eye, glow=.6) for q in SIDE]; [m.rod((q * .02, -.155 + .03 * i, .352), (q * .02, -.157 + .03 * i, .334), .005, 'bone', r2=.001, seg=4) for q in SIDE for i in range(3)]
    for q in SIDE: loft(m, [(q * .026, -.05, .39), (q * .04, .0, .43), (q * .035, .045, .425), (q * .03, .05, .4)], .009, 'gold', 5, .004); m.ico(.012, (q * .02, -.195, .385), col)
    [m.rod((0, .055 - .012 * i, .06 + .05 * i), (0, .1 - .014 * i, .085 + .05 * i), .012, 'red', r2=.003, seg=5) for i in range(5)]; loft(m, [(0, -.19, .36), (0, -.22, .345), (0, -.235, .36)], .006, 'red', 5, .002)
@model
def sk_dragontips(m): m.push((0, -.86, .06), (18, 0, 0), .62); dragon(m, 'red2'); m.pop(); return NG
@model
def sk_antlertips(m):
    for q in SIDE: loft(m, [(q * .025, -.76, .02), (q * .035, -.9, .07), (q * .045, -.99, .16), (q * .04, -1.0, .27), (q * .02, -.96, .35)], .013, 'bone', 6, .004); loft(m, [(q * .043, -.97, .14), (q * .075, -1.05, .19)], .008, 'bone', 5, .003); loft(m, [(q * .042, -1.0, .23), (q * .07, -1.06, .3)], .007, 'bone', 5, .002)
    [m.rod((-.045, y, .012 + .1 * abs(y + .78)), (.045, y, .012 + .1 * abs(y + .78)), .012, 'rope', seg=6) for y in (-.76, -.8)]; return NG
# pictures for the pack: the pair, crossed
def pair(m, n):
    for q in SIDE: m.push((q * .05, 0, .04 + .03 * (q > 0)), (0, 0, q * 13), .62); REG[n](m); m.pop()
    return NG
for k in ('longskis', 'shortskis', 'skadiskis'): REG['i_' + k] = (lambda k: lambda m: pair(m, 'sk_' + k))(k)
for k in ('tarred', 'glidewax', 'sealskins', 'steeledge', 'ashbind', 'springbind', 'dragontips', 'antlertips'):
    def pic(m, k=k): m.push((0, 0, .1), (0, 0, 32), (1.7, .5, 1.5) if 'tips' not in k else (1.5, .8, 1.5)); REG['sk_skis'](m); REG['sk_' + k](m); m.pop(); return NG
    REG['m_' + k] = pic
for k in ('poles', 'ironpoles'): REG['m_' + k] = (lambda k: lambda m: ([(m.push((q * .1, 0, .75), (0, q * 14, 0), .7), REG['sk_' + k](m), m.pop()) for q in SIDE], NG)[1])(k)
# ---------------------------------------------------------------- sleds. Each part is drawn for both; a pulk is the short one
def both(fn):
    n = fn.__name__
    for k, big in (('', 0), ('_dog', 1)): REG[n + k] = (lambda big: lambda m: (fn(m, big), NG)[1])(big)
    return fn
XW = lambda big: .27 if big else .37
@both
def sl_sides(m, b):
    w = .28 if b else .38; y0, y1, z0, z1 = (-.92, 1.0, .34, .72) if b else (-.6, .85, .36, .74)
    for q in SIDE:
        n = 9; [m.rod((q * w, y0 + (y1 - y0) * i / n, z0), (q * (w + .035), y0 + (y1 - y0) * i / n, z1), .013, 'wood3', seg=6) for i in range(n + 1)]; [m.rod((q * (w + .03 * j / 5 + (.012 if (i + j) % 2 else -.012)), y0 + (y1 - y0) * i / n, z0 + .04 + (z1 - z0 - .06) * j / 5), (q * (w + .03 * j / 5 + (-.012 if (i + j) % 2 else .012)), y0 + (y1 - y0) * (i + 1) / n, z0 + .04 + (z1 - z0 - .06) * j / 5), .015, 'straw' if j % 2 else 'wood3', seg=5) for i in range(n) for j in range(6)]; m.rod((q * (w + .035), y0 - .03, z1), (q * (w + .035), y1 + .03, z1), .02, 'wood2', seg=7)
    m.rod((-w - .035, y0, z1), (w + .035, y0, z1), .018, 'wood2', seg=7); [m.rod((-w, y0, z0 + .06 * k), (w, y0, z0 + .06 * k), .014, 'straw' if k % 2 else 'wood3', seg=5) for k in range(6)]
@both
def sl_bed(m, b):
    y, z, w = (1.62, .12, .27) if b else (1.1, .33, .37)
    if b: [m.box((.1, .5, .02), (-.2 + .1 * i, 1.72, .31), ['wood3', 'wood'][i % 2], bevel=.004) for i in range(5)]; [m.rod((q * .27, 1.94, .3), (q * .3, 1.94, .04), .02, 'wood2') or m.rod((q * .3, 1.5, .04), (q * .3, 2.0, .04), .026, 'wood3') or m.rod((q * .27, 1.02, .3), (q * .27, 1.98, .3), .02, 'wood3') for q in SIDE]; m.box((.5, .4, .26), (0, 1.74, .46), 'wood2', bevel=.02); m.box((.52, .42, .04), (0, 1.74, .6), 'leather', bevel=.012); [m.box((.03, .43, .27), (q * .14, 1.74, .47), 'leather2') for q in SIDE]
    else: [m.box((.17, .62, .05), (-.27 + .18 * i, 1.2, .32), 'wood' if i % 2 else 'wood3') for i in range(4)]; [m.box((.06, .7, .06), (q * .34, 1.2, .06), 'wood3') or m.rod((q * .34, 1.42, .08), (q * .34, 1.42, .3), .03, 'wooddark') for q in SIDE]; m.box((.7, .46, .3), (0, 1.2, .5), 'wood2', bevel=.02); m.box((.74, .5, .04), (0, 1.2, .67), 'leather', bevel=.012); [m.box((.04, .5, .32), (q * .2, 1.2, .5), 'irondk') for q in SIDE]
@both
def sl_rack(m, b):
    w = .3 if b else .4; Y = (-.8, -.1, .6) if b else (-.5, .1, .7); h = 1.08
    for y in Y: loft(m, [(-w, y, .7), (-w * .98, y, h - .1), (-w * .7, y, h), (w * .7, y, h), (w * .98, y, h - .1), (w, y, .7)], .017, 'wood3', 6)
    [m.rod((x, Y[0] - .05, h + .015), (x, Y[-1] + .05, h + .015), .015, 'wood2', seg=6) for x in (-w * .7, -w * .25, w * .25, w * .7)]; m.cyl(.1, .1, w * 1.7, (-w * .85, Y[0] + .22, h + .11), 'red', (0, 90, 0), seg=12, mat='knit'); m.ico(.17, (0, Y[1] + .18, h + .13), 'cream', (1.2, 1.1, .75), sub=2, jitter=.04, mat='weave'); [m.log((-w * .6 + .1 * i, Y[2] - .3, h + .07 + .08 * (i % 2)), (-w * .6 + .1 * i, Y[2] + .14, h + .07 + .08 * (i % 2)), .05, 'birch', 7) for i in range(4)]; [m.rod((-w * .75, Y[0] + .2 * i, h + .02), (w * .75, Y[0] + .2 * i + .2, h + .2 - .16 * (i % 2)), .006, 'rope', seg=4) for i in range(6)]
@both
def sl_runner(m, b): x, a, c = (.3, 1.55, -.78) if b else (.34, .95, -.74); [m.box((.05, a - c, .02), (q * x, (a + c) / 2, .0 if b else .025), 'iron', mat='metal') or [m.ico(.012, (q * (x + .03), c + .1 + (a - c - .2) * i / 6, .03), 'irondk', sub=0) for i in range(7)] for q in SIDE]
@both
def sl_runner2(m, b):
    x, a, c = (.3, 1.6, -.78) if b else (.34, 1.0, -.74)
    for q in SIDE: m.box((.054, a - c, .026), (q * x, (a + c) / 2, .0 if b else .025), 'white', mat='metal', bevel=.004); loft(m, [(q * x, c, .0 if b else .03), (q * x, c - .2, .06), (q * (x - .02), c - .34, .2)], .024, 'white', 6, .014, mat='metal'); [m.box((.07, .05, .05), (q * x, c + .15 + (a - c - .3) * i / 3, .035), 'gold', bevel=.008, mat='metal') for i in range(4)]
@both
def sl_cover(m, b):
    w = .29 if b else .39; y0, y1 = (-.9, .98) if b else (-.6, .84); n = 9; V, F = [], []
    for i in range(n + 1):
        y = y0 + (y1 - y0) * i / n; h = .2 + .1 * S(PI * i / n) + .035 * S(i * 2.3)
        for j in range(9): t = -1 + j / 4; V.append((t * (w + .03), y, (.68 if b else .7) + h * (1 - t * t) ** .6))
    F = [(i * 9 + j, i * 9 + j + 1, i * 9 + j + 10, i * 9 + j + 9) for i in range(n) for j in range(8)]; m.poly(V, F, 'stonedk', two=True, mat='leather')
    for i in range(1, n): P = [Vector(V[i * 9 + j]) + Vector((0, 0, .012)) for j in range(9)]; i % 2 and loft(m, P, .008, 'rope', 4)
    for q, j in ((-1, 0), (1, 8)): loft(m, [Vector(V[i * 9 + j]) for i in range(n + 1)], .014, 'white', 5, mat='fur')
@both
def sl_lamp(m, b): y, x = (-1.2, 0) if b else (-1.0, .3); z = .4 if b else .34; P = [(x, y, z), (x, y - .02, z + .4), (x, y - .1, z + .62), (x, y - .24, z + .66)]; loft(m, P, .016, 'wood3', 6, .011); m.push((x, y - .24, z + .32), (0, 0, 0), .8); REG['lantern'](m); m.pop()
def sl_furs(m):
    loft(m, [(-.3, .98, .72), (-.33, .96, 1.0), (-.2, .95, 1.14), (.2, .95, 1.14), (.33, .96, 1.0), (.3, .98, .72)], .018, 'wood3', 6); V = [(x * (.3 + .03 * S(z)), .965, .62 + z * .25) for z in range(3) for x in (-1, -.5, 0, .5, 1)]; m.poly(V, [(i * 5 + j, i * 5 + j + 1, i * 5 + j + 6, i * 5 + j + 5) for i in range(2) for j in range(4)], 'hide', two=True, mat='leather'); m.box((.56, .1, .5), (0, 1.17, .8), 'furdk', (-8, 0, 0), bevel=.045, mat='fur'); m.cyl(.055, .055, .56, (-.28, 1.18, 1.07), 'furlt', (0, 90, 0), seg=10, mat='fur'); [m.ico(.05, (q * .25, 1.2, .56), 'furlt', (1, 1, 1.4), jitter=.1, mat='fur') for q in SIDE]; return NG
REG['sl_furs'] = REG['sl_furs_dog'] = sl_furs
def sl_harness(m): m.rod((-.27, -1.02, .36), (.27, -1.02, .36), .02, 'gold', mat='metal'); [ring(m, .034, .0, .008, 'steel', 10) if False else m.ico(.024, (x, -1.3, .32), 'steel', mat='metal') for x in (-.06, .06)]; loft(m, [(-.06, -1.3, .32), (-.02, -1.5, .32), (0, -1.75, .33)], .011, 'leather2', 5); loft(m, [(.06, -1.3, .32), (.02, -1.5, .32), (0, -1.75, .33)], .011, 'leather2', 5); [m.ico(.018, (0, -1.45 - .1 * i, .305), 'gold', mat='metal') for i in range(3)]; _coil(m, (.22, 1.08, .56)); return NG
def _coil(m, p):
    for k in range(3): loft(m, [(p[0] + .015 * k, p[1] + S(a) * .09, p[2] + Co(a) * .11) for a in [i * .5236 for i in range(13)]], .012, 'leather', 5)
REG['sl_harness'] = REG['sl_harness_dog'] = sl_harness
@both
def sl_prow(m, b): m.push((0, -1.27, .36) if b else (0, -1.02, .32), (0, 0, 0), 1.25); dragon(m, 'red2' if b else 'wood2'); m.pop()
import json, os
G = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../data/game.json')))
# ---------------------------------------------------------------- boxes: fittings follow whatever size the box has
def size(n): q = lib.Model('size'); REG[n](q); return q.bounds()
BOX = ('chest', 'seachest', 'ironchest', 'dragonchest', 'storecrate', 'bigcrate', 'foodbox', 'barrel', 'rootcellar', 'cupboard', 'wardrobe', 'dresser')
def rose(m, x, z, y, r):
    """rosemaling: a flower and the scrolls that leave it"""
    [m.ico(r * .42, (x + S(a) * r * .5, y, z + Co(a) * r * .5), 'red', (1, .12, 1), sub=1, mat='paint') for a in [i * 1.2566 for i in range(5)]]; m.ico(r * .26, (x, y - .004, z), 'yellow', (1, .25, 1), sub=1, mat='paint')
    for q in SIDE:
        P = [(x + q * (r * .8 + r * 2.4 * t), y, z + r * 1.1 * S(t * 4.4) * (1 - .3 * t)) for t in [i / 9 for i in range(10)]]; loft(m, P, r * .13, 'cream', 4, r * .04, mat='paint'); [m.ico(r * .2, (P[i][0], y, P[i][2] + r * .26 * (1 if i % 2 else -1)), 'green' if i % 2 else 'yellow', (1.5, .14, .8), sub=0, mat='paint') for i in (2, 4, 6, 8)]
def fitted(n):
    lo, hi = size(n); lx, ly, lz = lo; hx, hy, hz = hi; bx = G['build'][n].get('box', [9, 9]); fx = min(hx, -lx, bx[0] + .03); front = max(ly, -bx[1] - .06); body = hz * (.55 if 'chest' in n else .92)
    def brass(m):
        for sx in SIDE:
            for z in (.06, body): [m.box((.13, .012, .09), (sx * (fx - .05), front - .006, z), 'gold', bevel=.005, mat='metal'), m.box((.012, .13, .09), (sx * (fx + .006), front + .06, z), 'gold', bevel=.005, mat='metal')]; [m.ico(.011, (sx * (fx - .02 - .05 * i), front - .014, z), 'cloud', sub=0, mat='metal') for i in range(2)]
            loft(m, [(sx * (fx + .012), .1, body * .62), (sx * (fx + .05), .08, body * .52), (sx * (fx + .05), -.08, body * .52), (sx * (fx + .012), -.1, body * .62)], .012, 'gold', 6, mat='metal')
        m.cyl(.055, .055, .02, (0, front - .008, body * .9), 'gold', (90, 0, 0), seg=16, mat='metal'); m.box((.02, .02, .045), (0, front - .022, body * .88), 'black'); return NG
    def rosy(m):
        r = min(.075, fx * .16, body * .2); [rose(m, x, body * .52, front - .008, r) for x in ((-fx * .52, fx * .52) if fx > .38 else (0,))]; [m.box((fx * 1.7, .006, .012), (0, front - .006, z), 'yellow', mat='paint') for z in (body * .12, body * .9)]; return NG
    def div(m):
        """labels in little frames along the top: somebody knows where everything lies"""
        w = fx * .42
        for x, col in ((-w * 1.32, 'cream'), (0, 'cream') if 'chest' not in n else (w * .0, None), (w * 1.32, 'cream')):
            if col: m.box((w * .62, .012, .07), (x, front - .008, body * .74), 'wood3', bevel=.006); m.box((w * .5, .008, .046), (x, front - .016, body * .74), col); [m.rod((x - w * .18, front - .021, body * .74 + z), (x + w * (.1 + .08 * q), front - .021, body * .74 + z), .003, 'black', seg=3) for q, z in enumerate((-.009, .009))]
        for q in SIDE: loft(m, [(q * (fx + .008), front + .1, body * .8), (q * (fx + .05), front + .13, body * .7), (q * (fx + .05), front + .3, body * .7), (q * (fx + .008), front + .33, body * .8)], .012, 'rope', 6)
        return NG
    def tray(m):
        """a drawer in the foot of it"""
        h = max(.1, min(.17, body * .3)); m.box((fx * 1.72, .05, h), (0, front - .012, h / 2 + .012), 'wood3', bevel=.01); [m.box((fx * .8, .02, h * .68), (q * fx * .42, front - .042, h / 2 + .012), 'wood', bevel=.008) or loft(m, [(q * fx * .42 - .05, front - .052, h / 2 + .02), (q * fx * .42 - .03, front - .08, h / 2), (q * fx * .42 + .03, front - .08, h / 2), (q * fx * .42 + .05, front - .052, h / 2 + .02)], .008, 'irondk', 5, mat='metal') for q in SIDE]; return NG
    def ice(m):
        k = min(1, fx * 1.6); m.push((0, .06, hz - (.0 if n != 'rootcellar' else .0)), (0, 0, 0), k); [m.box((.24, .2, .16), (-.16 + .3 * i, .02 * i, .07), 'ice', (0, 0, 14 * i - 6), bevel=.025, mat='metal') for i in range(2 if fx > .35 else 1)]; [m.ico(.035, (m.rng.uniform(-.3, .3) * (1 if fx > .35 else .5), m.rng.uniform(-.12, .12), .01), 'straw', (1.4, 1, .4), jitter=.3, mat='straw', sub=0) for _ in range(12)]; m.pop(); return NG
    return dict(bx_brass=brass, bx_rose=rosy, bx_div=div, bx_tray=tray, bx_ice=ice)
def boxes():
    for u in G['upg'].values():
        if str(u.get('model', '')).startswith('bx_'):
            for b in u['for']: REG[u['model'] + '_' + b] = fitted(b)[u['model']]
        elif str(u.get('model', '')).startswith('sl_'): pass
# ---------------------------------------------------------------- walls
HOLE = dict(w=(-.52, .52, .78, 1.78), d=(-.58, .58, -.1, 2.12))
def panes(k):
    """what is left of a wall round its opening: (x0, x1, z0, z1)"""
    if not k: return [(-1, 1, 0, 2.28)]
    a, b, c, d = HOLE[k]; return [q for q in ((-1, a, 0, 2.28), (b, 1, 0, 2.28), (a, b, 0, c), (a, b, d, 2.28)) if q[3] - q[2] > .05]
def _timber(m, k):
    for a, b, c, d in panes(k): m.box((b - a, .05, d - c), ((a + b) / 2, -.185, (c + d) / 2), 'white', mat='paint', vary=.02)
    bar = lambda p, q, w=.09: m.rod((p[0], -.215, p[1]), (q[0], -.215, q[1]), w / 2, 'wooddark', seg=4, mat='wood')
    [m.box((.11, .06, 2.28), (q * .95, -.215, 1.14), 'wooddark', bevel=.006) for q in SIDE]; [m.box((1.79, .06, .11), (0, -.215, z), 'wooddark', bevel=.006) for z in ((.06, 2.22) if k != 'd' else (2.22,))]
    if not k: m.box((1.79, .055, .1), (0, -.212, 1.14), 'wooddark', bevel=.006); m.box((.1, .064, 2.05), (0, -.216, 1.14), 'wooddark', bevel=.006); [bar((q * .06, 1.2), (q * .9, 2.16)) or bar((q * .9, .12), (q * .06, 1.08)) for q in SIDE]
    else:
        a, b, c, d = HOLE[k]; [m.box((.09, .058, 2.2), (x + q * .045, -.214, 1.14), 'wooddark', bevel=.006) for x, q in ((a, -1), (b, 1))]; [bar((q * .64, .14), (q * .9, 1.1), .075) or bar((q * .9, 1.2), (q * .64, 2.16), .075) for q in SIDE]
        if k == 'w': [m.box((1.04, .058, .08), (0, -.214, z), 'wooddark', bevel=.006) for z in (c - .03, d + .03)]; bar((-.45, .12), (0, .7), .07); bar((.45, .12), (0, .7), .07)
    return NG
def _carved(m, k):
    for a, b, c, d in panes(k): n = max(1, round((b - a) / .25)); [m.box(((b - a) / n * .97, .05, d - c), (a + (b - a) * (i + .5) / n, -.185, (c + d) / 2), 'wooddark' if i % 2 else '4c3626', bevel=.008) for i in range(n)]
    def beast(x0, x1, z0, z1, q):
        """a long body that crosses itself, a head at the top biting its own neck"""
        n = 26; w = (x1 - x0) * .36; c = (x0 + x1) / 2; P = [(c + q * w * S(t * 9.4), -.222 - .01 * Co(t * 18.8), z0 + (z1 - z0) * t) for t in [i / n for i in range(n + 1)]]; loft(m, P, .032, 'gold', 6, .022, mat='wood'); Q = [(2 * c - x, y - .006, z) for x, y, z in P]; loft(m, Q, .017, 'red', 5, .01, mat='wood'); h = Vector(P[-1]); m.ico(.05, h, 'gold', (1.4, .6, .9), mat='wood'); m.ico(.01, h + Vector((0, -.035, .015)), 'black', sub=0); m.rod(h + Vector((q * .04, -.01, 0)), h + Vector((q * .13, -.01, -.05)), .018, 'gold', r2=.006, seg=5, mat='wood')
    if not k: [beast(x, x + .62, .14, 2.05, 1 if i % 2 else -1) for i, x in enumerate((-.95, -.31, .33))]
    else: beast(-.97, -.6, .14, 2.05, 1); beast(.6, .97, .14, 2.05, -1)
    [m.box((1.99, .07, .07), (0, -.215, z), 'red2', bevel=.01) for z in ((.05, 2.24) if k != 'd' else (2.24,))]; [m.ico(.022, (-.94 + .134 * i, -.25, 2.24), 'gold', (1, .5, 1), sub=0) for i in range(15)]; return NG
def _birch(m, k):
    for a, b, c, d in panes(k): n = max(1, round((b - a) / .16)); [m.box(((b - a) / n * .985, .028, d - c - .02), (a + (b - a) * (i + .5) / n, -.178, (c + d) / 2), ('woodend', 'bread' if False else 'wood3', 'woodend')[i % 3], bevel=.005, mat='wood', vary=.05) for i in range(n)]
    [m.box((2, .045, .08), (0, -.188, z), 'wood3', bevel=.008) for z in ((.05, 2.22) if k != 'd' else (2.22,))]; k != 'd' and m.box((2, .05, .05), (0, -.19, .74), 'wood3', bevel=.01); return NG
for nm, f in (('timber', _timber), ('carved', _carved), ('birch', _birch)):
    for k in ('', 'd', 'w'): REG[f'up_{nm}' + (f'_{k}' if k else '')] = (lambda f, k: lambda m: f(m, k))(f, k)
def up_shutter(m):
    for q in SIDE:
        m.push((q * .76, -.225, 1.28), (0, 0, q * -4)); [m.box((.145, .03, .92), (-.15 + .15 * i, 0, 0), 'green', bevel=.006, mat='paint') for i in range(3)]; [m.box((.42, .02, .06), (0, -.022, z), 'green', bevel=.005, mat='paint') for z in (-.33, .33)]; [m.ico(.034, (x, -.02, .05), 'glow', (1, .3, 1), glow=.35) for x in (-.022, .022)]; m.box((.042, .012, .042), (0, -.02, .022), 'glow', (0, 45, 0), glow=.35); [m.box((.13, .012, .03), (-q * .17, -.034, z), 'irondk', mat='metal') for z in (-.33, .33)]; m.pop()
    return NG
def up_winbox(m):
    m.box((1.0, .2, .16), (0, -.32, .66), 'wood2', bevel=.012); [m.rod((q * .4, -.2, .5), (q * .4, -.4, .6), .018, 'irondk') for q in SIDE]; R = m.rng
    for i in range(20): x, y = R.uniform(-.44, .44), R.uniform(-.39, -.26); m.ico(R.uniform(.035, .06), (x, y, .76 + R.uniform(0, .04)), ('leaf', 'turf', 'green')[i % 3], jitter=.3, mat='leaf', sub=0); m.ico(.016, (x + R.uniform(-.03, .03), y - .02, .8 + R.uniform(0, .05)), ('berry', 'b06a9a', 'white')[i % 3], sub=0)
    m.cyl(.03, .03, .07, (0, -.34, .76), 'cream', seg=8); m.ico(.016, (0, -.34, .86), 'flame', (1, 1, 1.8), glow=.95); return NG
for n, f in (('up_shutter', up_shutter), ('up_winbox', up_winbox)): REG[n] = REG[n + '_w'] = f
# ---------------------------------------------------------------- things for the outside of a house
@model
def dragonhead(m): m.push((0, -.12, -.1), (0, 0, 0), 1.9); dragon(m, 'wood2'); m.pop(); m.box((.34, .06, .5), (0, .0, .02), 'red2', bevel=.02); [m.ico(.025, (q * .12, -.035, z), 'gold') for q in SIDE for z in (-.16, .2)]; return NG
@model
def wallantern(m): m.box((.12, .03, .26), (0, 0, .1), 'irondk', bevel=.01, mat='metal'); loft(m, [(0, -.02, .16), (0, -.12, .24), (0, -.26, .22), (0, -.28, .16)], .014, 'irondk', 6, .01, mat='metal'); m.push((0, -.28, -.2), (0, 0, 0), .85); REG['lantern'](m); m.pop(); return NG
@model
def hangbasket(m):
    loft(m, [(0, 0, .3), (0, -.16, .38), (0, -.3, .33)], .012, 'irondk', 6, mat='metal'); [m.rod((0, -.3, .33), (S(a) * .14, -.3 + Co(a) * .14, .04), .005, 'rope', seg=4) for a in (0, 2.1, 4.2)]; m.ico(.16, (0, -.3, -.02), 'straw', (1, 1, .7), sub=2, jitter=.02, mat='straw'); R = m.rng
    for i in range(22): a = i * 2.4; r = .15 * math.sqrt(R.random()); m.ico(R.uniform(.035, .055), (S(a) * r, -.3 + Co(a) * r, .07 + R.uniform(-.02, .05)), ('leaf', 'green', 'turf')[i % 3], jitter=.3, mat='leaf', sub=0); i % 2 and m.ico(.017, (S(a) * r * 1.1, -.31 + Co(a) * r * 1.1, .12), ('berry', 'b06a9a', 'white')[i % 3], sub=0)
    return NG
@model
def horseshoe(m): loft(m, [(S(a) * .11, -.02, .02 - Co(a) * .13) for a in [-2.5 + 5.0 * i / 14 for i in range(15)]], .02, 'iron', 6, mat='metal'); [m.ico(.007, (S(a) * .11, -.042, .02 - Co(a) * .13), 'black', sub=0) for a in (-1.9, -1.3, -.7, .7, 1.3, 1.9)]; m.box((.3, .02, .34), (0, .0, .02), 'wood3', bevel=.012); return NG
@model
def windchime(m): loft(m, [(0, 0, .26), (0, -.14, .3), (0, -.24, .26)], .01, 'wood3', 6); m.cyl(.06, .06, .015, (0, -.24, .22), 'wood2', seg=12); [m.rod((S(a) * .045, -.24 + Co(a) * .045, .22), (S(a) * .045, -.24 + Co(a) * .045, .02 - .05 * i), .008, 'bone' if i % 2 else 'steel', seg=6) for i, a in enumerate((0, 1.26, 2.5, 3.77, 5.0))]; m.rod((0, -.24, .22), (0, -.24, -.1), .003, 'rope', seg=4); m.ico(.025, (0, -.24, -.06), 'wood3'); m.box((.05, .004, .09), (0, -.24, -.17), 'red', mat='weave'); return NG
def _tie(m, x, y, z, r=.062, c='wood3'): [m.cyl(r, r, .016, (x, y, z + .02 * i), c, seg=9, rot=(6 - 12 * i, 5, 0)) for i in range(2)]
@model
def fencegate(m):
    """the way through a skigard: a pair of stakes at either side, tied with birch twigs, and the ends of the slanting rails"""
    for s in SIDE:
        for y in (-.07, .08): m.rod((s * .92, y, -.05), (s * .90, y * .8, 1.24 + .05 * (y > 0)), .046, 'wooddark', r2=.036, seg=8, cap='woodend')
        for z in (.3, .72, 1.08): _tie(m, s * .91, 0, z, .115)
        for z in (.2, .52, .84): m.rod((s * 1.03, 0, z + (.06 if s < 0 else .0)), (s * .84, .0, z + .03), .036, 'dead' if z == .52 else 'wood2', seg=7, cap='woodend')
@model
def fencegate_leaf(m):
    """hinge at x=0, opens along +X"""
    for x, h in ((.05, 1.12), (1.47, 1.04)): m.rod((x, 0, .1), (x, 0, h), .042, 'wood', seg=9, cap='woodend')
    for i, (z, c) in enumerate(((.2, 'wood2'), (.44, 'dead'), (.68, 'wood2'), (.92, 'dead'))): m.rod((-.0, -.045, z), (1.53, -.045, z + .012 * (i % 2)), .034, c, r2=.029, seg=8, cap='woodend')
    m.rod((.08, .05, .16), (1.42, .05, .95), .032, 'wood', seg=8, cap='woodend')
    for z in (.2, .44, .68, .92): _tie(m, .05, -.02, z - .01, .074); _tie(m, 1.47, -.02, z - .01, .074)
    for z in (.3, .86): m.cyl(.085, .085, .024, (-.045, 0, z), 'leather', seg=12)
    loft(m, [(1.47 + .11 * S(a), .0, 1.0 + .10 * Co(a)) for a in [i * PI / 6 for i in range(13)]], .013, 'wood3', 7)
for n, p in dict(sk_skis=(('red', 'red2'), ('cream',)), sl_prow=(('wood2',), ('red',)), up_shutter=(('green',), ()), up_shutter_w=(('green',), ()), dragonhead=(('wood2',), ('red2', 'gold'))).items(): lib.PAINT[n] = p
lib.PAINT['fencegate'] = lib.PAINT['fencegate_leaf'] = lib.PAINT['fence']
