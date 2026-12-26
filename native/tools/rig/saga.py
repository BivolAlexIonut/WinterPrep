"""What the great beasts wear, throw and leave behind; the runes; and the parts that show on an improved weapon."""
import json, math, os
from lib import *
from items import _haft, _bind
from stuff import blade, grip, _coat
from homes import ring, _plaque
S, Co, PI = math.sin, math.cos, math.pi; G = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../data/game.json'))); NG = dict(ground=False)
RUNES = {k[2:]: v['glow'] for k, v in G['mods'].items() if k.startswith('r_')}; STROKES = G['strokes']
def rune(m, k, c, h, at=(0, 0, 0), w=.085, d=.06, glow=.96):
    """a sign cut in light, standing in the XZ plane, `h` high about its middle"""
    m.push(at)
    for s in STROKES[k]:
        p = [((s[i]) * h * .92, (s[i + 1] - .5) * h) for i in range(0, len(s), 2)]
        for (x0, z0), (x1, z1) in zip(p, p[1:]): L = math.hypot(x1 - x0, z1 - z0); m.box((w * h, d * h, L + w * h * .7), ((x0 + x1) / 2, 0, (z0 + z1) / 2), c, (0, math.degrees(math.atan2(x1 - x0, z1 - z0)), 0), bevel=0, glow=glow)
    m.pop()
# ---------------------------------------------------------------- signs
def _stone(m, c='stone2'): m.ico(.21, (0, 0, .21), c, (.95, .42, 1.12), jitter=.05, mat='stone'); m.ico(.17, (0, -.012, .21), 'stone3', (.95, .42, 1.1), jitter=.03, mat='stone')
@model
def i_runeblank(m): _stone(m)
for _k, _c in RUNES.items():
    def _f(m, k=_k, c=_c): _stone(m); rune(m, k, c, .25, (0, -.092, .215), .13, .14)
    _f.__name__ = 'i_rune_' + _k; model(_f)
    def _g(m, k=_k, c=_c): rune(m, k, c, 1, w=.13, d=.1); return NG
    _g.__name__ = 'rg_' + _k; model(_g)
@model
def i_runesilver(m): [m.cyl(.085, .085, .018, (S(i * 2.4) * .05 * (i % 4), Co(i * 2.4) * .05 * (i % 4), .01 + .019 * i), 'steel' if i % 2 else 'white', (4 * S(i), 5 * Co(i * 2), i * 40), seg=12, mat='metal') for i in range(9)]; [m.cyl(.085, .085, .018, (.17 * S(a), .17 * Co(a), .012), 'steel', (0, 0, 30), seg=12, mat='metal') for a in (0, 1.9, 3.6)]
# ---------------------------------------------------------------- parts that show on what you improve. Radius 1, height 1, about the origin
@model
def gp_grip(m): m.cyl(1, 1, 1, (0, 0, -.5), 'leather', seg=10, mat='leather'); [ring(m, 1.02, -.44 + .125 * i, .05, 'leather2', 10) for i in range(8)]; [m.cyl(1.12, 1.12, .06, (0, 0, z), 'gold', seg=10, mat='metal') for z in (-.54, .48)]; return NG
@model
def gp_long(m): m.cyl(1, .9, 1, (0, 0, -1), 'wooddark', seg=10); m.cyl(1.3, 1.3, .08, (0, 0, -.08), 'gold', seg=10, mat='metal'); m.cyl(1.3, .5, .2, (0, 0, -1.18), 'iron', seg=10); return NG
@model
def gp_band(m): m.cyl(1.12, 1.12, .6, (0, 0, -.3), 'irondk', seg=14, mat='metal'); [m.ico(.17, (S(a) * 1.14, Co(a) * 1.14, 0), 'gold', mat='metal') for a in [i * PI / 4 for i in range(8)]]; return NG
@model
def gp_weight(m): m.cyl(1.25, 1.25, 1, (0, 0, -.5), 'iron', seg=8, mat='metal'); [m.rod((S(a) * 1.1, Co(a) * 1.1, 0), (S(a) * 1.9, Co(a) * 1.9, 0), .3, 'steel', r2=.03, seg=6) for a in [i * PI / 2 + .78 for i in range(4)]]; return NG
@model
def gp_pommel(m): m.ico(1, (0, 0, -.4), 'gold', (1, 1, .85), mat='metal'); m.ico(.5, (0, -.72, -.4), 'red', glow=.5); m.ico(.5, (0, .72, -.4), 'red', glow=.5); m.cyl(.7, .7, .3, (0, 0, .2), 'steel', seg=10); return NG
@model
def gp_barbs(m): [m.rod((s * .5, 0, .2 * i), (s * 1.9, 0, .2 * i - .75), .2, 'bone', r2=.02, seg=6) for s in (-1, 1) for i in (0, 2)]; return NG
@model
def gp_horn(m): m.cyl(1.3, 1.1, 1, (0, 0, -.5), 'bone', seg=8); [ring(m, 1.3, z, .09, 'gold', 8) for z in (-.45, .4)]; return NG
@model
def gp_rim(m): ring(m, 1, 0, .045, 'steel', 28); [m.ico(.05, (S(a), Co(a), 0), 'gold', mat='metal') for a in [i * PI / 6 for i in range(12)]]; return NG
@model
def gp_socket(m): m.cyl(.5, .5, .1, (0, .05, 0), 'black', (90, 0, 0), seg=14); m.push((0, 0, 0), (90, 0, 0)); ring(m, .52, 0, .09, 'gold', 14); m.pop(); return NG
@model
def bench_anvil(m):
    m.cyl(.34, .3, .46, (0, 0, 0), 'wood2', seg=14, cap='woodend') if False else m.log((0, 0, 0), (0, 0, .46), .31, 'wood2'); [m.cyl(.325, .325, .04, (0, 0, z), 'irondk', seg=16, mat='metal') for z in (.08, .36)]; m.box((.42, .26, .08), (0, 0, .5), 'irondk', bevel=.02); m.box((.2, .17, .1), (0, 0, .57), 'irondk', bevel=.03); m.box((.72, .27, .13), (.04, 0, .68), 'iron', bevel=.02); m.box((.72, .272, .012), (.04, 0, .742), 'steel', bevel=.004); m.rod((-.31, 0, .69), (-.62, 0, .72), .085, 'iron', r2=.012, seg=10); m.rod((.3, .06, .74), (.3, .06, .8), .014, 'steel'); return NG
# ---------------------------------------------------------------- weapons and clothes out of old beasts
def _curl(m, p, r, c, **kw): n = len(p) - 1; [m.rod(a, b, r * (1 - i / n), c, r2=max(.003, r * (1 - (i + 1) / n)), seg=9, **kw) for i, (a, b) in enumerate(zip(p, p[1:]))]
@model
def i_fangblade(m): grip(m, 'leather2', .17, 'iron', .04); _curl(m, [(0, 0, .09), (.016, 0, .2), (.05, 0, .32), (.11, 0, .42)], .04, 'bone'); m.cyl(.045, .04, .04, (0, 0, .09), 'steel', seg=10); _bind(m, .02, 'red')
@model
def i_bearpaw(m): _haft(m, .74, 'wooddark', .03); m.ico(.17, (0, 0, .78), 'furdk', (1.15, .95, .9), jitter=.06, mat='fur'); [_curl(m, [(.1, y, .84), (.24, y * 1.2, .84), (.31, y * 1.3, .74)], .036, 'bone') for y in (-.11, -.04, .04, .11)]; m.cyl(.06, .055, .1, (0, 0, .6), 'iron', seg=10); [_bind(m, z, 'leather') for z in (0, .1, .5)]
@model
def i_drownblade(m): grip(m, '2a4a44', .17, 'gold', .0); blade(m, .72, .042, '7f9f96', curve=.07); p = [(.03, 0, .1), (.1, 0, .07), (.115, 0, 0), (.085, 0, -.07), (.01, 0, -.1)]; [m.rod(a, b, .015, 'gold', seg=7) for a, b in zip(p, p[1:])]; [m.ico(.02, (S(i) * .02, -.012, .2 + .09 * i), 'cream', (1, .5, 1), jitter=.1) for i in range(5)]; [m.rod((.0, -.01, .14 + .13 * i), (.03, -.02, .05 + .13 * i), .006, 'turf', seg=4) for i in range(3)]; m.ico(.022, (0, -.03, .1), '7af0d0', glow=.8)
@model
def i_jarlaxe(m): m.rod((0, 0, -.5), (0, 0, .86), .028, 'wooddark', seg=8); [m.extrude([(s * .02, .55), (s * .1, .56), (s * .3, .43), (s * .36, .64), (s * .3, .86), (s * .1, .72), (s * .02, .73)][::s], .04, color='irondk', bevel=.01, mat='metal') for s in (1, -1)]; [m.extrude([(s * .28, .44), (s * .3, .43), (s * .36, .64), (s * .3, .86), (s * .28, .85), (s * .325, .64)][::s], .044, color='white', bevel=.005) for s in (1, -1)]; [ring(m, .04, z, .012, 'steel', 9) for z in (.5, .54, .76, .8)]; m.ico(.03, (0, -.03, .64), '7aa0ff', glow=.75); [_bind(m, z, 'navy') for z in (0, -.12)]
@model
def i_jarlhelm(m): m.ico(.2, (0, 0, .19), '56616f', (1, 1.05, .95), mat='metal'); ring(m, .2, .13, .024, 'steel', 18); [m.rod((S(a) * .2, Co(a) * .2, .14), (S(a) * .2, Co(a) * .2, .3), .016, 'white', r2=.004, seg=6) for a in [i * PI / 5 for i in range(10)]]; m.box((.03, .03, .16), (0, -.21, .09), 'steel', bevel=.008); m.ico(.026, (0, -.21, .2), '7aa0ff', glow=.7)
def _wbow(m, w, h, c, wrap, tips): p = [(0, -.02, -h), (.09 * w, .0, -h * .72), (.15 * w, 0, -h * .3), (.12 * w, 0, 0), (.15 * w, 0, h * .3), (.09 * w, 0, h * .72), (0, -.02, h)]; [m.rod(a, b, .022 if 0 < i < 5 else .015, c, seg=7) for i, (a, b) in enumerate(zip(p, p[1:]))]; m.rod((.12 * w, 0, -.09), (.12 * w, 0, .09), .034, wrap, seg=8); [m.rod(p[i], (-.05 * w, 0, p[i][2] * 1.12), .02, tips, r2=.004, seg=6) for i in (0, 6)]; return p
def _hbow(m, h, c, wrap, tips, extra=None):
    p = [(0, y - .14, z * h) for y, z in ((-.02, -1), (.09, -.7), (.15, -.28), (.13, 0), (.15, .28), (.09, .7), (-.02, 1))]; [m.rod(a, b, .022 if 0 < i < 5 else .015, c, seg=7) for i, (a, b) in enumerate(zip(p, p[1:]))]; m.rod((0, .0, -.09), (0, .0, .09), .032, wrap, seg=8); [m.rod(p[i], (0, p[i][1] - .06, p[i][2] * 1.13), .02, tips, r2=.004, seg=6) for i in (0, 6)]
@model
def i_huldrabow(m): p = _wbow(m, 1, .6, 'bark2', 'green', 'bark'); m.rod(p[0], p[6], .006, 'yellow', seg=4); [m.ico(.03, (.13, -.02, z), 'leaf', (1, .4, 1.4), jitter=.1) for z in (-.3, -.2, .22, .34)]; m.ico(.022, (.14, -.03, .12), 'berry')
@model
def i_huldrabow_held(m): _hbow(m, .6, 'bark2', 'green', 'bark'); [m.ico(.03, (0, .0, z), 'leaf', (.6, 1, 1.4), jitter=.1) for z in (-.3, -.2, .22, .34)]
@model
def i_moonbow(m): p = _wbow(m, 1.15, .72, 'dfe8f2', 'navy', 'ice'); m.rod(p[0], p[6], .005, 'ice', seg=4, glow=.8); m.push((.14, -.03, .2)); [m.rod((S(a) * .05, 0, Co(a) * .05), (S(a + .4) * .05, 0, Co(a + .4) * .05), .014, 'e0ecff', seg=6, glow=.9) for a in [.6 + .4 * i for i in range(9)]]; m.pop()
@model
def i_moonbow_held(m): _hbow(m, .72, 'dfe8f2', 'navy', 'ice'); [m.ico(.02, (0, -.0, z), 'e0ecff', glow=.9) for z in (-.32, -.2, .2, .32)]
@model
def i_ravencloak(m): m.extrude([(-.36, 0), (.36, 0), (.24, .56), (.12, .66), (-.12, .66), (-.24, .56)], .2, color='22222e', mat='fur'); [m.extrude([(-.05, 0), (.05, 0), (.03, .2), (0, .26), (-.03, .2)], .02, (-.27 + .09 * i + (.045 if j % 2 else 0), -.112, .02 + .14 * j), '2d2d40' if (i + j) % 2 else '191922', bevel=.004) for j in range(4) for i in range(7 - (j > 2) * 2)]; m.ico(.15, (0, 0, .66), '20202c', (1.5, 1.1, .7), jitter=.14, mat='fur'); m.ico(.03, (0, -.14, .58), 'b88aff', glow=.8)
def _scales(m, c, c2, rows=6): [m.extrude([(-.04, .07), (.04, .07), (.035, .0), (0, -.035), (-.035, .0)], .018, (-.17 + .068 * i + (.034 if j % 2 else 0), -.115, .1 + .072 * j), c if (i + j) % 3 else c2, bevel=.005, mat='metal') for j in range(rows) for i in range(6 - j % 2)]
@model
def i_scalemail(m): _coat(m, '3f5a44', None, 'leather2', 'leather'); _scales(m, '4f7a55', '2f4a3a')
@model
def i_wyrmpick(m): _haft(m, .74, '2f4a3a', .028); _curl(m, [(0, 0, .72), (.16, 0, .74), (.3, 0, .68), (.4, 0, .56)], .05, '5a8a62', mat='metal'); _curl(m, [(0, 0, .72), (-.14, 0, .73), (-.26, 0, .66)], .05, '5a8a62', mat='metal'); m.box((.1, .1, .12), (0, 0, .72), 'irondk', bevel=.02); [m.ico(.014, (.08 + .07 * i, -.045 + .006 * i, .735 - .015 * i * i), 'a0ff70', glow=.8) for i in range(4)]
@model
def i_wyrmaxe(m): _haft(m, .74, '2f4a3a', .028); m.extrude([(-.07, -.05), (.05, -.05), (.22, -.2), (.31, -.02), (.26, .17), (.05, .05), (-.07, .06)], .046, (0, 0, .65), '4f7a55', mat='metal', bevel=.012); m.extrude([(.2, -.18), (.22, -.2), (.31, -.02), (.26, .17), (.24, .15), (.28, -.02)], .05, (0, 0, .65), 'd8f0c8', bevel=.006); [m.ico(.014, (.05 + .045 * i, -.027, .63 + .02 * (i % 2)), 'a0ff70', glow=.8) for i in range(3)]
@model
def i_fossebow(m):
    import things as t
    t._xbow(m, .44, .88, '2f4f55', 'white', .03, True); [m.rod((0, -.05 - .004 * i, .1 + .09 * i), (.0, -.09, .13 + .09 * i), .012, 'ice', r2=.003, seg=5, glow=.6) for i in range(5)]
@model
def i_dovrehammer(m): _haft(m, .78, 'wooddark', .034); m.box((.46, .24, .25), (0, 0, .82), 'stone2', bevel=.035, mat='cliff'); [m.box((.035, .27, .28), (x, 0, .82), 'gold', bevel=.01) for x in (-.16, .16)]; [m.box((.05, .22, .22), (x, 0, .82), 'stone3', bevel=.02, mat='stone') for x in (-.25, .25)]; rune(m, 'thurisaz', 'ffc050', .15, (0, -.125, .82)); rune(m, 'thurisaz', 'ffc050', .15, (0, .125, .82)); [_bind(m, z, 'leather') for z in (0, .1, -.1)]; m.ico(.05, (0, 0, -.2), 'gold', mat='metal')
@model
def i_krakenspear(m): m.rod((0, 0, -.95), (0, 0, .9), .024, '3a2a3f', seg=8); [_curl(m, [(s * .02, 0, .9), (s * .12, 0, .98), (s * .13, 0, 1.12), (s * .09, 0, 1.28)], .03, 'bone') for s in (-1, 1)]; _curl(m, [(0, 0, .88), (0, 0, 1.1), (0, 0, 1.42)], .042, 'bone'); [m.ico(.026, (S(i * 2.1) * .03, Co(i * 2.1) * .03, .5 + .06 * i), 'ff6a7a' if i % 2 else 'c88aa0', (1, 1, .5), glow=.35) for i in range(6)]; [_bind(m, z, 'red2') for z in (.84, 0)]; ring(m, .04, .88, .014, 'gold', 9)
@model
def i_rimeblade(m): grip(m, 'navy', .19, 'ice', .14); m.extrude([(-.04, .1), (.04, .1), (.05, .5), (.03, .8), (0, 1.0), (-.03, .8), (-.05, .5)], .026, color='bfe4f8', bevel=.01, glow=.25, mat='cliff'); m.extrude([(-.012, .12), (.012, .12), (.012, .7), (0, .86), (-.012, .7)], .03, color='ffffff', glow=.85, bevel=.003); [m.rod((s * .03, 0, .12), (s * .15, 0, .2), .02, 'ice', r2=.004, seg=6, glow=.4) for s in (-1, 1)]
@model
def i_emberaxe(m): m.rod((0, 0, -.5), (0, 0, .88), .03, 'coal', seg=8); [m.extrude([(s * .02, .52), (s * .1, .54), (s * .32, .36), (s * .4, .62), (s * .33, .92), (s * .1, .72), (s * .02, .74)][::s], .05, color='2c2624', bevel=.012, mat='metal') for s in (1, -1)]; [m.extrude([(s * .29, .375), (s * .32, .36), (s * .4, .62), (s * .33, .92), (s * .3, .9), (s * .355, .62)][::s], .054, color='ember', bevel=.005, glow=.85) for s in (1, -1)]; [m.rod((s * .06, -.028, .6 + .05 * i), (s * .24, -.028, .54 + .09 * i), .009, 'flame2', seg=5, glow=.9) for i in range(3) for s in (-1, 1)]; [ring(m, .045, z, .013, 'gold', 9) for z in (.48, .78)]; [_bind(m, z, 'red2') for z in (0, -.12)]
@model
def i_emberplate(m): _coat(m, '2c2624', None, 'leather2', 'metal'); _scales(m, '3a302c', '241c1a'); [m.rod((-.15 + .075 * i, -.128, .12), (-.12 + .06 * i + .02 * S(i * 3), -.13, .5), .007, 'ember', seg=5, glow=.85) for i in range(5)]
@model
def i_fenriclaw(m): grip(m, 'black', .17, 'steel', .07); _curl(m, [(0, 0, .08), (.025, 0, .24), (.075, 0, .4), (.16, 0, .54)], .042, '2a2c36', mat='metal'); m.extrude([(.03, .1), (.04, .1), (.075, .3), (.165, .54), (.06, .3)], .02, color='ff4a40', bevel=.003, glow=.7); m.ico(.024, (0, -.035, .08), 'ff4a40', glow=.8)
@model
def i_dawnblade(m): grip(m, 'cream', .2, 'gold', .16); m.extrude([(-.042, .1), (.042, .1), (.04, .74), (0, 1.02), (-.04, .74)], .022, color='fff2d0', bevel=.008, mat='metal'); m.extrude([(-.013, .12), (.013, .12), (.011, .78), (0, .92), (-.011, .78)], .028, color='ffd070', glow=.92, bevel=.003); m.ico(.036, (0, 0, .1), 'ffd070', glow=.9); [m.rod((0, 0, .1), (S(a) * .12, 0, .1 + Co(a) * .12), .011, 'gold', r2=.003, seg=5) for a in (-1.2, -.7, .7, 1.2)]
@model
def i_wintercrown(m):
    import kin; m.push((0, 0, -1.55)); kin.crown(m); m.pop()
@model
def i_rimemaul(m): m.rod((0, 0, -.3), (0, 0, .62), .035, 'stonedk', seg=8); m.ico(.2, (0, 0, .7), 'ice', (1.5, 1, 1), jitter=.12, mat='cliff', glow=.2); [m.rod((S(a) * .12, Co(a) * .1, .7), (S(a) * .36, Co(a) * .26, .72 + .06 * S(a * 3)), .06, 'ice', r2=.006, seg=6, glow=.35) for a in [i * .9 for i in range(7)]]
@model
def i_embersword(m): grip(m, 'coal', .24, 'irondk', .16); m.extrude([(-.07, .1), (.07, .1), (.09, .6), (.06, .95), (0, 1.2), (-.07, .9), (-.08, .55)], .04, color='241c1a', bevel=.012, mat='metal'); m.extrude([(.05, .12), (.075, .12), (.1, .6), (.065, .97), (0, 1.24), (.055, .92), (.078, .6)], .05, color='ember', glow=.92, bevel=.004); m.extrude([(-.05, .12), (-.055, .92), (0, 1.24), (-.078, .92), (-.095, .55), (-.078, .12)], .05, color='ember', glow=.92, bevel=.004); [m.rod((0, 0, .3 + .16 * i), (.02 * S(i * 2), -.03, .44 + .16 * i), .03, 'flame', r2=.004, seg=5, glow=.95) for i in range(5)]
@model
def i_kingsword(m): grip(m, 'navy', .22, 'steel', .16); m.extrude([(-.05, .1), (.05, .1), (.055, .7), (.035, 1.0), (0, 1.2), (-.035, 1.0), (-.055, .7)], .03, color='d8f2ff', bevel=.01, glow=.35, mat='cliff'); [m.rod((s * .045, 0, .2 + .16 * i), (s * .1, 0, .3 + .16 * i), .018, 'ice', r2=.003, seg=5, glow=.55) for i in range(5) for s in (-1, 1)]; m.ico(.04, (0, -.03, .1), 'c8f4ff', glow=.95)
# ---------------------------------------------------------------- what they leave
@model
def i_alphafang(m): _curl(m, [(-.16, 0, .05), (0, 0, .08), (.13, 0, .18), (.18, 0, .32)], .062, 'bone'); m.cyl(.066, .06, .05, (-.2, 0, .045), 'stone2', (0, 80, 0), seg=10); m.rod((-.2, .02, .06), (-.26, .1, .02), .01, 'leather')
@model
def i_bearheart(m): m.ico(.17, (0, 0, .18), 'red2', (1.05, .8, 1.15), jitter=.06, mat='skin'); m.ico(.1, (-.08, 0, .28), 'red', (1, .9, .9), mat='skin'); [m.rod(a, b, .035, 'red', r2=.028, seg=8) for a, b in (((.02, 0, .32), (.06, .02, .44)), ((-.07, 0, .34), (-.1, 0, .44)))]; [m.rod((S(i) * .1, -.12, .1 + .05 * i), (S(i + 1.4) * .12, -.13, .15 + .05 * i), .008, 'ember', seg=5, glow=.85) for i in range(4)]
@model
def i_drownedgold(m): [m.cyl(.09, .09, .02, (S(i * 2.4) * .06 * (1 + i % 3), Co(i * 2.4) * .06 * (1 + i % 3), .02 + .014 * i), 'gold', (12 * S(i), 14 * Co(i * 2), 0), seg=12, mat='metal') for i in range(11)]; [m.ico(.03, (S(i * 2) * .13, Co(i * 2) * .12, .08), 'cream', (1, 1, .6), jitter=.1) for i in range(4)]; [m.rod((S(i) * .1, Co(i) * .1, .18), (S(i) * .22, Co(i) * .2, .03), .01, 'turf', seg=4) for i in (0, 2, 4)]
@model
def i_barrowsilver(m): [m.box((.24, .08, .06), ((-.05 if i > 2 else .0), -.1 + .1 * (i % 3), .035 + .065 * (i // 3)), 'white', (0, 0, 6 * S(i * 3)), bevel=.012, mat='metal') for i in range(5)]; ring(m, .1, .16, .018, 'steel', 14); m.ico(.03, (.1, -.12, .16), '7aa0ff', glow=.7)
@model
def i_huldrahair(m): p = [(-.24 + .06 * i, .05 * S(i * .9), .06 + .05 * S(i * .45)) for i in range(9)]; [(m.rod((a[0], a[1] + .03 * S(i * 2), a[2] + .02 * Co(i * 2)), (b[0], b[1] + .03 * S(i * 2 + 2), b[2] + .02 * Co(i * 2 + 2)), .032, 'e8b84a', seg=7, mat='fur'), m.rod((a[0], a[1] - .03 * S(i * 2), a[2] - .015 * Co(i * 2)), (b[0], b[1] - .03 * S(i * 2 + 2), b[2] - .015 * Co(i * 2 + 2)), .032, 'd09a30', seg=7, mat='fur')) for i, (a, b) in enumerate(zip(p, p[1:]))]; [m.cyl(.05, .05, .03, (x, .05 * S(i * .9), .06 + .05 * S(i * .45)), 'green', (0, 90, 0), seg=9) for x, i in ((-.25, 0), (.24, 8))]
@model
def i_nightfeather(m): m.push((0, 0, .06), (0, 78, 20)); m.rod((0, 0, -.3), (0, 0, .34), .012, 'b88aff', r2=.004, seg=6, glow=.4); m.extrude([(0, -.18), (.09, -.08), (.11, .1), (.06, .28), (0, .4), (-.05, .28), (-.08, .1), (-.07, -.08)], .012, color='1a1826', bevel=.003); [m.rod((0, -.008, -.1 + .09 * i), (.09, -.008, .0 + .09 * i), .004, '3a3454', seg=4) for i in range(4)]; m.pop()
@model
def i_wyrmscale(m): [m.extrude([(-.12, .14), (0, .19), (.12, .14), (.11, -.02), (0, -.14), (-.11, -.02)], .03, (x, y, z), c, (-70, r, r * 2), bevel=.01, mat='metal') for x, y, z, c, r in ((-.09, .05, .05, '4f7a55', 10), (.1, .02, .09, '3c6348', -14), (0, -.08, .13, '6aa070', 4))]; m.ico(.02, (0, -.12, .17), 'a0ff70', glow=.7)
@model
def i_silverstring(m): [m.rod((S(a) * r, Co(a) * r, .05 + .012 * j), (S(a + .35) * r, Co(a + .35) * r, .05 + .012 * j), .006, 'white', seg=5, glow=.35) for j, r in enumerate((.16, .17, .165, .158)) for a in [i * .35 for i in range(18)]]; m.rod((.16, 0, .06), (.3, -.1, .03), .006, 'white', seg=5, glow=.4); m.ico(.03, (.16, 0, .08), 'gold', mat='metal')
@model
def i_kingsore(m): m.ico(.2, (0, 0, .17), 'stonedk', (1.15, .95, .9), jitter=.14, mat='cliff'); [m.ico(.055, (S(i * 2.4) * .16, Co(i * 2.4) * .14, .12 + .05 * (i % 4)), 'gold', jitter=.18, mat='metal', glow=.25) for i in range(9)]
@model
def i_krakenbeak(m): _curl(m, [(-.12, 0, .1), (.04, 0, .22), (.17, 0, .2), (.24, 0, .06)], .1, '2a2030', mat='metal'); _curl(m, [(-.12, 0, .06), (.03, 0, .03), (.15, 0, .02)], .075, '3a2c40', mat='metal'); m.ico(.1, (-.14, 0, .1), 'ff6a7a', (.7, 1.1, 1), mat='skin')
@model
def i_hrimheart(m): m.ico(.12, (0, 0, .2), 'd8f8ff', glow=.75, jitter=.1); [m.rod((S(a) * .05, Co(a) * .05, .2), (S(a) * .22, Co(a) * .2, .2 + .14 * S(a * 2.3)), .05, 'ice', r2=.006, seg=6, glow=.3) for a in [i * .7 for i in range(9)]]; m.rod((0, 0, .24), (0, 0, .46), .05, 'ice', r2=.006, seg=6, glow=.3)
@model
def i_moonstone(m): m.ico(.17, (0, 0, .18), 'e8f0ff', (1, .85, 1.05), glow=.6, vary=0); ring(m, .175, .12, .018, 'steel', 16); [m.rod((S(a) * .175, Co(a) * .175, .12), (S(a) * .13, Co(a) * .13, .28), .013, 'steel', r2=.005, seg=6) for a in (0, 1.57, 3.14, 4.71)]
@model
def i_emberheart(m): m.ico(.17, (0, 0, .18), '241c1a', (1.05, .9, 1.1), jitter=.1, mat='cliff'); m.ico(.15, (0, 0, .18), 'flame2', (1.02, .9, 1.1), jitter=.2, glow=.95); [m.rod((S(i * 2.4) * .07, Co(i * 2.4) * .06, .28), (S(i * 2.4) * .1, Co(i * 2.4) * .09, .44 + .04 * (i % 2)), .035, 'flame', r2=.004, seg=5, glow=.95) for i in range(5)]
@model
def i_fenrirclaw(m): _curl(m, [(-.2, 0, .06), (-.02, 0, .14), (.14, 0, .28), (.2, 0, .46)], .07, '23252f', mat='metal'); m.cyl(.09, .08, .08, (-.26, 0, .04), 'stonedk', (0, 72, 0), seg=10, mat='fur'); [m.rod((-.1 + .08 * i, -.05 + .01 * i, .12 + .05 * i), (-.05 + .08 * i, -.045 + .01 * i, .17 + .06 * i), .007, 'ff4a40', seg=5, glow=.85) for i in range(4)]
@model
def i_crownshard(m): [m.rod((S(a) * .05, Co(a) * .05, .02), (S(a) * .16, Co(a) * .13, h), .06, 'd8f6ff', r2=.005, seg=6, glow=.55) for a, h in ((0, .5), (1.3, .34), (2.7, .38), (4.1, .3), (5.3, .42))]; m.ico(.06, (0, 0, .08), 'ffffff', glow=.95)
@model
def ritestone(m):
    m.cyl(.62, .54, .34, (0, 0, 0), 'stone2', seg=16, mat='cliff'); m.cyl(.54, .58, .06, (0, 0, .34), 'stone3', seg=16, mat='stone'); m.cyl(.34, .3, .012, (0, 0, .398), 'stonedk', seg=20, mat='stone'); m.cyl(.27, .27, .008, (0, 0, .405), 'black', seg=20)
    for i, k in enumerate(('uruz', 'algiz', 'kenaz', 'isaz', 'raidho', 'tiwaz', 'fehu', 'othala', 'gebo', 'dagaz')): a = i * PI / 5; m.push((S(a) * .585, -Co(a) * .585, .18), (0, 0, math.degrees(a))); rune(m, k, 'ff9a50', .17, (0, 0, 0), .12, .12, .75); m.pop()
    for a in (.8, 2.35, 3.95, 5.5): x, y = S(a) * .47, Co(a) * .47; m.cyl(.035, .03, .1, (x, y, .4), 'cream', seg=9); m.rod((x, y, .5), (x, y, .52), .005, 'black')
    for a in (0, 3.14): m.push((S(a) * .46, Co(a) * .46, .42), (0, 0, math.degrees(a)), .5); m.ico(.12, (0, 0, .1), 'bone', (1, 1.1, .95)); m.box((.1, .08, .07), (0, .08, .02), 'bone', bevel=.02); [m.ico(.034, (s * .05, .1, .1), 'black') for s in (-1, 1)]; m.pop()
@model
def i_ritestone(m): m.push(scale=.55); REG['ritestone'](m); m.pop()
# ---------------------------------------------------------------- worn by those with four legs or too much stone. In the rest pose of their body
@model
def bt_collar(m):
    c = (0, -.5, .72)
    for i in range(16): a = i * PI / 8; b = a + PI / 8; m.rod((S(a) * .235, c[1] + Co(a) * .13, c[2] + Co(a) * .2), (S(b) * .235, c[1] + Co(b) * .13, c[2] + Co(b) * .2), .024, 'leather2', seg=6)
    for i in range(16): a = i * PI / 8; m.rod((S(a) * .24, c[1] + Co(a) * .135, c[2] + Co(a) * .205), (S(a) * .33, c[1] - .02 + Co(a) * .17, c[2] + Co(a) * .29), .024, 'bone', r2=.004, seg=6)
    m.rod((.05, -.69, .93), (.09, -.72, .8), .008, 'red2'); return NG
@model
def bt_spears(m): [(m.rod((x, y, z), (x + dx, y + dy, z + .62), .015, 'wood3', seg=6), m.rod((x + dx * .9, y + dy * .9, z + .54), (x + dx * 1.02, y + dy * 1.02, z + .64), .022, 'red', seg=6)) for x, y, z, dx, dy in ((.17, -.3, 1.25, .2, .12), (-.12, -.1, 1.25, -.24, .2), (.06, .2, 1.2, .1, .36))]; m.rod((-.3, -.25, 1.1), (-.42, -.2, 1.35), .012, 'wood2'); [m.box((.05, .003, .1), (-.42, -.2, 1.35), 'white', (0, 0, a)) for a in (0, 90)]; return NG
@model
def bt_ravencrown(m): [m.rod((S(a) * .05, -.175 + Co(a) * .05, .555), (S(a) * .075, -.175 + Co(a) * .075, .63 + .02 * (i % 2)), .011, '8a6aff', r2=.002, seg=5, glow=.6) for i, a in enumerate([i * PI / 4 for i in range(8)])]; ring_ = [m.rod((S(a) * .053, -.175 + Co(a) * .053, .56), (S(a + .4) * .053, -.175 + Co(a + .4) * .053, .56), .009, 'gold', seg=5) for a in [i * .4 for i in range(16)]]; return NG
@model
def bt_goldcrown(m): 
    c = (0, -.46, 2.62)
    for i in range(18): a = i * PI / 9; b = a + PI / 9; m.rod((S(a) * .3, c[1] + Co(a) * .3, c[2]), (S(b) * .3, c[1] + Co(b) * .3, c[2]), .045, 'gold', seg=7)
    [m.rod((S(a) * .3, c[1] + Co(a) * .3, c[2]), (S(a) * .36, c[1] + Co(a) * .36, c[2] + .26 + .08 * (i % 2)), .05, 'gold', r2=.012, seg=6) for i, a in enumerate([i * PI / 5 for i in range(10)])]; [m.ico(.045, (S(a) * .345, c[1] + Co(a) * .345, c[2] + .02), 'ember' if i % 2 else 'ice', glow=.7) for i, a in enumerate([i * PI / 5 for i in range(10)])]; return NG
@model
def bt_kingbeard(m): [m.rod((S(t) * .22, -.78 - Co(t) * .2, 2.06), (S(t) * .26 + .03 * S(i * 2), -.88 - Co(t) * .22, 1.36 + .2 * abs(t) + .06 * S(i * 3)), .075, 'a9a49a' if i % 2 else '8f8a82', r2=.02, seg=7, mat='fur') for i, t in enumerate([-1.3 + .2 * i for i in range(14)])]; [m.cyl(.06, .06, .05, (S(t) * .25, -.86 - Co(t) * .2, 1.6), 'gold', seg=8) for t in (-.5, 0, .5)]; return NG
@model
def bt_chain(m):
    c = (0, -.5, .72); [m.rod((S(a) * .25, c[1] + Co(a) * .14, c[2] + Co(a) * .21), (S(a + .2) * .25, c[1] + Co(a + .2) * .14, c[2] + Co(a + .2) * .21), .026 if i % 2 else .036, 'iron', seg=6, mat='metal') for i, a in enumerate([i * .2 for i in range(32)])]; [m.rod((.1 + .02 * i, -.56 + .02 * i, .54 - .07 * i), (.115 + .02 * i, -.55 + .02 * i, .48 - .07 * i), .02, 'irondk', seg=6, mat='metal') for i in range(5)]; [m.ico(.03, (s * .062, -.768, .905), 'ff4a40', glow=.95) for s in (-1, 1)]; return NG
@model
def bt_marehorn(m): [_curl(m, [(s * .1, -.94, 1.1), (s * .26, -.86, 1.28), (s * .3, -.9, 1.5), (s * .2, -1.0, 1.68), (s * .12, -1.08, 1.72)], .06, '1c1622', mat='metal') for s in (-1, 1)]; [m.ico(.034, (s * .105, -1.13, .98), 'c060ff', glow=.95) for s in (-1, 1)]; [m.rod((s * .12, -.93, 1.13), (s * .27, -.87, 1.3), .012, 'c060ff', seg=5, glow=.85) for s in (-1, 1)]; return NG
@model
def bt_fiddle(m): m.push((0, 0, 0), (0, 0, 0), .8); REG['fiddle'](m); m.pop(); return NG
# ---------------------------------------------------------------- bodies built of pieces: they face -Y, joined at the origin
@model
def lindorm_head(m):
    c, c2 = '3c6348', '2a4634'; m.ico(.42, (0, -.25, .1), c, (1, 1.35, .72), jitter=.03, mat='leather'); m.ico(.3, (0, -.78, .06), c, (.92, 1.2, .62), jitter=.03, mat='leather'); m.ico(.3, (0, -.62, -.14), '5a7a4a', (.86, 1.35, .38), mat='leather'); [m.ico(.075, (s * .24, -.62, .27), 'f0ff90', (.7, 1, 1), glow=.95) for s in (-1, 1)]; [m.ico(.035, (s * .275, -.67, .275), 'black') for s in (-1, 1)]
    [_curl(m, [(s * .2, -.05, .32), (s * .36, .25, .52), (s * .34, .6, .58)], .085, 'bone') for s in (-1, 1)]; [m.rod((s * (.1 + .05 * (i % 2)), -1.08 + .13 * i, .0), (s * (.1 + .05 * (i % 2)), -1.1 + .13 * i, -.16), .026, 'bone', r2=.004, seg=6) for i in range(5) for s in (-1, 1)]; [m.rod((0, -.7 + .22 * i, .28 + .05 * i), (0, -.56 + .22 * i, .5 + .06 * i), .05, c2, r2=.008, seg=6) for i in range(5)]; [m.ico(.03, (s * .08, -1.12, .14), 'black') for s in (-1, 1)]; [m.extrude([(-.02, 0), (.2, .12), (.32, .02), (.24, -.12), (.02, -.2)] if s > 0 else [(.02, 0), (-.02, -.2), (-.24, -.12), (-.32, .02), (-.2, .12)], .03, (s * .34, .05, .06), '6aa070', (90, 0, 0), bevel=.008) for s in (-1, 1)]; return NG
@model
def lindorm_seg(m): m.ico(.5, (0, 0, 0), '3c6348', (.92, 1.2, .82), jitter=.025, mat='leather'); m.ico(.42, (0, 0, -.14), '7a9a5a', (.86, 1.15, .72), mat='leather'); [m.rod((0, -.25 + .3 * i, .36), (0, -.08 + .3 * i, .64), .06, '2a4634', r2=.008, seg=6) for i in range(2)]; [m.extrude([(-.1, .1), (0, .14), (.1, .1), (.09, -.02), (0, -.1), (-.09, -.02)], .03, (S(a) * .42, -.2 + .28 * j, Co(a) * .36), '4f7a55' if (i + j) % 2 else '35583f', (-80, 0, -math.degrees(a) * .0), bevel=.008, mat='metal') for i, a in enumerate((-1.1, -.55, .55, 1.1)) for j in range(2)]; [m.ico(.028, (s * .43, .05, .02), 'a0ff70', glow=.7) for s in (-1, 1)]; return NG
@model
def lindorm_tail(m): _curl(m, [(0, -.35, 0), (0, .2, 0), (0, .7, .02), (0, 1.15, .1)], .34, '3c6348', mat='leather'); [m.extrude([(0, 0), (.22, .16), (.1, .34), (0, .3)] if s > 0 else [(0, 0), (0, .3), (-.1, .34), (-.22, .16)], .03, (0, .8, .06), '6aa070', (-90, 0, 0), bevel=.008) for s in (-1, 1)]; return NG
@model
def kraken_head(m):
    c, c2 = '6e3a52', '4f2a40'; m.ico(1.35, (0, .1, 1.5), c, (1, 1, 1.35), jitter=.03, mat='skin'); m.ico(1.0, (0, .35, 2.7), c, (.85, .85, 1.2), jitter=.03, mat='skin'); m.ico(1.2, (0, -.1, .6), c2, (1.1, 1.05, .7), jitter=.04, mat='skin'); [(m.ico(.36, (s * .72, -1.02, 1.5), 'ffe070', (1, .6, 1), glow=.9, vary=0), m.box((.09, .1, .5), (s * .74, -1.22, 1.5), 'black', bevel=.03), m.ico(.42, (s * .72, -.94, 1.66), c2, (1.1, .75, .55), mat='skin')) for s in (-1, 1)]; _curl(m, [(0, -1.0, .7), (0, -1.4, .62), (0, -1.55, .35)], .28, '2a2030', mat='metal')
    for i in range(10): a = i * PI / 5; _curl(m, [(S(a) * .9, -Co(a) * .85, .5), (S(a) * 1.7, -Co(a) * 1.65, .35), (S(a + .2) * 2.3, -Co(a + .2) * 2.2, .1), (S(a + .45) * 2.6, -Co(a + .45) * 2.5, .28)], .3, c if i % 2 else c2, mat='skin')
    [m.ico(.1 + .05 * S(i), (S(i * 2.4) * 1.05, .3 + Co(i * 2.4) * .75, 1.9 + .13 * i), 'a05a72', (1, 1, .5), mat='skin') for i in range(12)]; return NG
@model
def kraken_seg(m): m.cyl(.5, .5, 1, (0, 0, -.5), '6e3a52', seg=14, mat='skin'); m.ico(.51, (0, 0, .5), '6e3a52', (1, 1, .4), mat='skin'); [m.cyl(.13, .1, .09, (x, -.44, z), 'e0a0b0', (90, 0, 0), seg=10, mat='skin') for x, z in ((-.17, -.3), (.17, -.05), (-.17, .2), (.17, .42))]; [m.ico(.07, (S(i * 1.7) * .46, .2 + abs(Co(i * 1.7)) * .24, -.4 + .16 * i), '4f2a40', mat='skin') for i in range(6)]; return NG
# ---------------------------------------------------------------- what they throw. Pointing at -Y
@model
def bo_ice(m): m.rod((0, .3, 0), (0, -.45, 0), .09, 'd8f6ff', r2=.004, seg=6, glow=.6); [m.rod((0, .2, 0), (S(a) * .14, .38, Co(a) * .14), .035, 'ice', r2=.004, seg=5, glow=.5) for a in (0, 2.1, 4.2)]; return NG
@model
def bo_fire(m): m.ico(.17, (0, 0, 0), '2c2220', jitter=.15, mat='cliff'); m.ico(.16, (0, 0, 0), 'flame2', jitter=.25, glow=.95); [m.rod((S(a) * .08, .08, Co(a) * .08), (S(a) * .07, .4, Co(a) * .07), .05, 'flame', r2=.004, seg=5, glow=.95) for a in (0, 1.6, 3.1, 4.7)]; return NG
@model
def bo_feather(m): m.extrude([(0, -.4), (.07, -.2), (.08, .1), (0, .4), (-.08, .1), (-.07, -.2)], .02, color='1c1a2c', rot=(90, 0, 0), bevel=.004); m.rod((0, -.42, 0), (0, .42, 0), .012, 'b88aff', seg=5, glow=.7); return NG
@model
def bo_spit(m): m.ico(.16, (0, 0, 0), 'a0ff50', (1, 1.3, 1), jitter=.1, glow=.8); [m.ico(.06, (S(i * 2) * .06, .2 + .08 * i, Co(i * 2) * .06), '80d040', glow=.75) for i in range(3)]; return NG
@model
def bo_note(m): m.ico(.1, (0, 0, -.08), '9fe8ff', (1.3, .5, 1), glow=.9); m.rod((.1, 0, -.06), (.1, 0, .3), .018, '9fe8ff', seg=6, glow=.9); m.extrude([(0, 0), (.14, -.1), (.12, -.02), (.0, .08)], .03, (.1, 0, .24), '9fe8ff', glow=.9); return NG
@model
def bo_wisp(m): m.ico(.13, (0, 0, 0), 'c8fff0', glow=.97); m.ico(.17, (0, .05, 0), '5ad0b0', (1, 1.3, 1), jitter=.2, glow=.7); return NG
@model
def bo_thorn(m): m.rod((0, .35, 0), (0, -.4, 0), .035, 'bark2', r2=.003, seg=6); [m.rod((0, .1 - .16 * i, 0), (S(i * 2.2) * .11, .2 - .16 * i, Co(i * 2.2) * .11), .014, 'leaf', r2=.002, seg=5) for i in range(3)]; return NG
@model
def bo_ink(m): m.ico(.2, (0, 0, 0), '1c1428', (1, 1.2, 1), jitter=.12, mat='skin'); [m.ico(.07, (S(i * 2) * .08, .22 + .1 * i, 0), '2c2040', mat='skin') for i in range(3)]; return NG
@model
def bo_rock(m): m.ico(.26, (0, 0, 0), 'stone2', jitter=.14, mat='cliff'); return NG
@model
def bo_shaft(m): m.rod((0, .55, 0), (0, -.4, 0), .014, 'dfe8f2', seg=6); m.rod((0, -.38, 0), (0, -.58, 0), .035, 'e0ecff', r2=.003, seg=6, glow=.8); [m.box((.09, .16, .006), (0, .48, 0), 'white', (0, a, 0)) for a in (0, 90)]; return NG
@model
def bo_icicle(m): m.rod((0, 0, 1.1), (0, 0, 0), .17, 'c8ecff', r2=.01, seg=7, glow=.35, mat='cliff'); [m.rod((S(a) * .12, Co(a) * .12, 1.05), (S(a) * .13, Co(a) * .13, .5), .07, 'ice', r2=.006, seg=6, glow=.3) for a in (0, 2.1, 4.2)]; return NG
@model
def bo_root(m): [_curl(m, [(S(a) * .5, Co(a) * .5, -.1), (S(a) * .42, Co(a) * .42, .5), (S(a) * .2, Co(a) * .2, .95), (S(a) * .02, Co(a) * .02, 1.2)], .09, 'bark') for a in [i * 1.05 for i in range(6)]]; return NG
@model
def bo_bone(m): [_curl(m, [(S(a) * .3, Co(a) * .3, -.1), (S(a) * .34, Co(a) * .34, .5), (S(a) * .18, Co(a) * .18, 1.0)], .08, 'bone') for a in [i * 1.26 for i in range(5)]]; return NG
# ---------------------------------------------------------------- proof for the wall
def _trophy(name, fn):
    def f(m): _plaque(m); fn(m); return NG
    f.__name__ = 'tr_' + name; model(f)
def _hang(i, s=1.0, z=1.62, y=-.12, rot=(0, 0, 0), dz=0): return lambda m: (m.push((0, y, z), rot, s), m.push((0, 0, -dz)), REG[i](m), m.pop(), m.pop())
_trophy('grabein', lambda m: (REG['trophy_ghost'](m) if False else None, _hang('i_alphafang', 1.7, 1.5, -.12)(m), m.mat, [m.rod((S(a) * .24, -.07, 1.62 + Co(a) * .24), (S(a) * .34, -.09, 1.62 + Co(a) * .34), .03, 'bone', r2=.004, seg=6) for a in [i * PI / 8 for i in range(16)]]))
_trophy('brakar', _hang('i_bearpaw', .95, 1.2, -.14)); _trophy('draugen', lambda m: (_hang('i_drownblade', 1.05, 1.3, -.12, (0, 32, 0))(m), m.ico(.14, (0, -.13, 1.78), '1d2c3b', (1.2, .8, .5), mat='weave'), m.ico(.03, (0, -.25, 1.78), 'gold')))
_trophy('haugbui', lambda m: (_hang('i_jarlhelm', 1.25, 1.5, -.18)(m),)); _trophy('huldra', lambda m: (_hang('i_huldrahair', 1.25, 1.5, -.14)(m), [m.ico(.045, (-.2 + .1 * i, -.14, 1.8 + .04 * S(i * 2)), 'berry' if i % 2 else 'white') for i in range(5)]))
_trophy('nattravn', lambda m: [_hang('i_nightfeather', 1.1, 1.42 + .1 * i, -.1 - .02 * i, (0, 0, -40 + 40 * i))(m) for i in range(3)]); _trophy('lindorm', lambda m: (m.push((0, -.02, 1.55), scale=.55), REG['lindorm_head'](m), m.pop()))
_trophy('fossegrim', lambda m: (m.push((0, -.14, 1.3), (0, 20, 0), .95), REG['fiddle'](m), m.pop(), _hang('i_silverstring', .9, 1.8, -.1, (80, 0, 0))(m))); _trophy('dovregubben', lambda m: (m.push((0, .3, .55), scale=.42), REG['bt_goldcrown'](m), m.pop(), _hang('i_kingsore', .9, 1.38, -.18)(m)))
_trophy('kraken', lambda m: (_hang('i_krakenbeak', 1.4, 1.5, -.18, (0, 0, -60))(m), [_curl(m, [(s * .12, -.1, 1.4), (s * .3, -.18, 1.32), (s * .36, -.2, 1.5)], .06, '6e3a52', mat='skin') for s in (-1, 1)])); _trophy('hrimgrim', _hang('i_hrimheart', 1.15, 1.36, -.2)); _trophy('skadi', lambda m: (_hang('i_moonbow', .8, 1.62, -.12, (0, 90, 0))(m), _hang('i_moonstone', .7, 1.62, -.16)(m)))
_trophy('eldgrim', _hang('i_emberheart', 1.2, 1.36, -.2)); _trophy('fenrir', lambda m: (_hang('i_fenrirclaw', 1.0, 1.42, -.16)(m), _hang('i_fenrirclaw', .8, 1.6, -.14, (0, 30, 0))(m))); _trophy('vinterkongen', _hang('i_wintercrown', 1.15, 1.52, -.22))
