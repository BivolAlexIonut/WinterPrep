"""Tents, weapons, wreckage and trophies only the C++ version has.
usage: things.py <out folder>            models.glb and an icon sheet with the new pictures added
       things.py sheet <out.png> [names] a look at them"""
import json, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); BL = os.path.join(HERE, '../../../tools/blender'); sys.path[:0] = [HERE, BL]
import lib
from lib import *
import stone
import nature, buildings, items, homes, stuff
from items import _haft, _bind, _bowl
from stuff import blade, grip, _arrow, _coat, _cord
from homes import ring, _plaque
OLD = set(REG); S, Co, PI = math.sin, math.cos, math.pi; NG = dict(ground=False)
# ---------------------------------------------------------------- weapons: grip at the origin, business end up
@model
def i_machete(m): grip(m, 'wood2', .17, 'iron', .03); m.extrude([(-.026, .08), (.028, .08), (.05, .34), (.062, .5), (.03, .58), (-.03, .5), (-.03, .3)], .016, color='steel', bevel=.006); m.extrude([(.03, .1), (.034, .1), (.066, .5), (.034, .582), (.026, .57), (.05, .48)], .019, color='white', bevel=.004); [m.ico(.009, (0, -.022, z), 'gold') for z in (-.05, .02)]
@model
def i_cutlass(m): grip(m, 'black', .17, 'gold', .0); blade(m, .66, .036, 'steel', curve=.06); p = [(.03, 0, .1), (.09, 0, .07), (.105, 0, 0), (.08, 0, -.07), (.01, 0, -.1)]; [m.rod(a, b, .014, 'gold', seg=7) for a, b in zip(p, p[1:])]; m.extrude([(-.05, .085), (.07, .085), (.09, .1), (-.04, .105)], .07, color='gold', bevel=.01)
@model
def i_halberd(m): m.rod((0, 0, -.85), (0, 0, 1.12), .024, 'wooddark', seg=8); m.extrude([(.0, .92), (.1, .9), (.27, .78), (.33, .96), (.3, 1.16), (.1, 1.06), (0, 1.08)], .034, color='steel', bevel=.01); m.extrude([(.25, .79), (.27, .78), (.33, .96), (.3, 1.16), (.28, 1.15), (.3, .96)], .038, color='white', bevel=.006); m.extrude([(0, .96), (0, 1.04), (-.2, .93)], .03, color='steel', bevel=.008); m.extrude([(-.035, 1.08), (.035, 1.08), (.045, 1.2), (0, 1.5), (-.045, 1.2)], .026, color='white', bevel=.008); [_bind(m, z, 'red') for z in (.84, 0)]; m.cyl(.03, .012, .08, (0, 0, -.92), 'iron', seg=7)
@model
def i_warhammer(m): _haft(m, .56, 'wooddark', .024); m.box((.13, .1, .1), (.07, 0, .54), 'steel', bevel=.018); m.box((.03, .12, .12), (.145, 0, .54), 'white', bevel=.01); m.rod((-.01, 0, .54), (-.2, 0, .5), .038, 'steel', r2=.004, seg=6); m.rod((0, 0, .58), (0, 0, .7), .022, 'steel', r2=.004, seg=6); [_bind(m, z, 'leather') for z in (0, .08)]
def _xbow(m, w, L, stock, steel, r=.02, crank=False):
    m.box((.055, .06, L), (0, 0, L * .22), stock, bevel=.014); m.box((.065, .1, .18), (0, .03, -L * .26), stock, bevel=.02); z = L * .7; p = [(-w, 0, z - w * .45), (-w * .66, 0, z - w * .14), (0, 0, z), (w * .66, 0, z - w * .14), (w, 0, z - w * .45)]; [m.rod(a, b, r, steel, seg=7) for a, b in zip(p, p[1:])]; [m.rod(p[i], (0, -.03, L * .2), .005, 'cream', seg=4) for i in (0, 4)]; m.rod((0, .04, 0), (0, .11, -.05), .01, 'irondk'); m.rod((0, -.042, L * .14), (0, -.042, L * .74), .009, 'wood3'); m.cyl(.018, .001, .06, (0, -.042, L * .73), 'steel', seg=5)
    if crank: m.cyl(.05, .05, .05, (-.025, .03, -L * .3), 'iron', (0, 90, 0), seg=10); m.rod((.04, .03, -L * .3), (.04, .03, -L * .42), .011, 'iron'); m.rod((.04, .03, -L * .42), (.1, .03, -L * .42), .015, 'wood3'); ring(m, .06, L * .78, .01, 'iron', 10); m.box((.075, .02, .2), (0, -.02, L * .3), 'gold', bevel=.006)
@model
def i_handbow(m): _xbow(m, .22, .46, 'wood2', 'iron', .015)
@model
def i_arbalest(m): _xbow(m, .46, .92, 'wooddark', 'white', .03, True)
@model
def i_steelbolt(m): _arrow(m, 'white', 'navy', 'irondk', .2)
@model
def i_firebolt(m): _arrow(m, 'steel', 'red', 'wood3', .2); m.ico(.045, (0, 0, .15), 'flame2', (1, 1, 1.5), glow=.85, jitter=.12)
@model
def i_throwknife(m): m.extrude([(-.018, -.14), (.018, -.14), (.018, -.02), (.034, 0), (.026, .16), (0, .24), (-.026, .16), (-.034, 0), (-.018, -.02)], .014, color='steel', bevel=.005); ring(m, .02, -.16, .006, 'iron', 8); m.box((.04, .018, .08), (0, 0, -.08), 'red', bevel=.005)
@model
def i_javelin(m): m.rod((0, 0, -.6), (0, 0, .62), .016, 'wood3', seg=7); m.extrude([(-.03, .02), (0, 0), (.03, .02), (0, .24)], .02, (0, 0, .6), 'steel'); _bind(m, .55, 'red'); _bind(m, 0, 'leather'); [m.box((.05, .005, .12), (.028 * S(a), .028 * Co(a), -.5), 'white', (0, 0, -math.degrees(a) + 90)) for a in (0, 2.1, 4.2)]
@model
def i_firepot(m): m.ico(.13, (0, 0, .13), 'rust', (1, 1, .95), mat='stone'); m.cyl(.06, .07, .06, (0, 0, .23), 'rust', seg=10, mat='stone'); m.cyl(.05, .035, .08, (0, 0, .27), 'cream', seg=8); m.ico(.05, (0, 0, .38), 'flame2', (1, 1, 1.6), glow=.92, jitter=.15); [m.rod((S(a) * .128, Co(a) * .128, .15), (S(a + .5) * .128, Co(a + .5) * .128, .15), .012, 'rope') for a in [i * .5 for i in range(13)]]
@model
def i_flaregun(m): m.box((.05, .2, .075), (0, .09, -.035), 'wooddark', (18, 0, 0), bevel=.02); m.cyl(.036, .04, .3, (0, -.03, .02), 'iron', seg=12); m.cyl(.048, .048, .035, (0, -.03, .3), 'gold', seg=12); m.box((.056, .075, .12), (0, -.02, .04), 'steel', bevel=.014); m.rod((0, .03, .07), (0, .085, .05), .009, 'gold'); m.rod((0, .085, .05), (0, .08, -.0), .009, 'gold'); m.cyl(.03, .03, .012, (0, -.03, .325), 'red', seg=12)
@model
def i_flare(m): [(m.cyl(.034, .034, .2, (x, y, 0), c, seg=9), m.cyl(.036, .036, .03, (x, y, .02), 'gold', seg=9), m.cyl(.034, .012, .03, (x, y, .2), 'cream', seg=9)) for x, y, c in ((-.045, 0, 'red'), (.045, .01, 'red2'), (0, -.07, 'red'))]
@model
def i_starblade(m): grip(m, 'navy', .19, 'steel', .13); m.extrude([(-.036, .1), (.036, .1), (.034, .7), (0, .95), (-.034, .7)], .02, color='irondk', bevel=.007); m.extrude([(-.01, .12), (.01, .12), (.008, .72), (0, .84), (-.008, .72)], .024, color='ice', glow=.75, bevel=.003); m.ico(.03, (0, -.02, .1), 'ice', glow=.8)
@model
def i_staraxe(m): _haft(m, .74, 'navy'); m.extrude([(-.07, -.05), (.05, -.05), (.2, -.19), (.29, -.02), (.24, .15), (.05, .05), (-.07, .06)], .045, (0, 0, .65), 'irondk', mat='metal'); m.extrude([(.18, -.17), (.2, -.19), (.29, -.02), (.24, .15), (.22, .13), (.26, -.02)], .05, (0, 0, .65), 'ice', glow=.7); [m.ico(.012, (.06 + .04 * i, -.024, .64 + .02 * (i % 2)), 'ice', glow=.8) for i in range(3)]
@model
def i_icefang(m): grip(m, 'bone', .17, 'gold', .05); p = [(0, 0, .09), (.012, 0, .22), (.045, 0, .36), (.1, 0, .5)]; [m.rod(a, b, .036 - .01 * k, 'bone', r2=.026 - .009 * k, seg=9) for k, (a, b) in enumerate(zip(p, p[1:]))]; m.cyl(.042, .038, .03, (0, 0, .1), 'gold', seg=10)
def _bare(m, p, r, c):
    [m.rod(a, b, r(i), c, seg=7) for i, (a, b) in enumerate(zip(p, p[1:]))]
@model
def i_bow_held(m): p = [(0, y - .13, z) for y, z in ((-.02, -.62), (.1, -.42), (.15, -.15), (.13, 0), (.15, .15), (.1, .42), (-.02, .62))]; _bare(m, p, lambda i: .02 if 0 < i < 5 else .014, 'wood2'); m.rod((0, .01, -.09), (0, .01, .09), .03, 'leather', seg=8)
@model
def i_longbow_held(m): p = [(0, y - .15, z) for y, z in ((-.0, -.72), (.09, -.55), (.14, -.3), (.15, 0), (.14, .3), (.09, .55), (0, .72))]; _bare(m, p, lambda i: .014 + .009 * (1 - abs(i - 2.5) / 3), 'wooddark'); m.rod((0, .0, -.1), (0, .0, .1), .032, 'red', seg=8); [m.rod(p[i], (0, p[i][1] - .02, p[i][2] * 1.05), .018, 'bone') for i in (0, 6)]
# ---------------------------------------------------------------- goods
@model
def i_canvas(m): m.cyl(.11, .11, .56, (-.28, .02, .11), 'cream', (0, 90, 0), seg=12, mat='weave'); m.box((.54, .34, .02), (0, -.17, .012), 'cream', mat='weave'); [m.cyl(.114, .114, .025, (x, .02, .11), 'rope', (0, 90, 0), seg=12) for x in (-.16, .14)]
@model
def i_stariron(m): m.ico(.19, (0, 0, .15), 'irondk', (1.1, .95, .85), jitter=.13, mat='metal'); [m.ico(.05, (S(i * 2.4) * .15, Co(i * 2.4) * .14, .12 + .06 * (i % 3)), 'ice', jitter=.15, glow=.8) for i in range(6)]; m.ico(.08, (.24, -.08, .06), 'irondk', jitter=.15, mat='metal')
@model
def i_ghostpelt(m): m.push(scale=.42); m.mat = 'fur'; buildings._pelt(m, 'snow', 'white'); m.mat = None; m.pop(); [m.ico(.02, (S(i * 2.4) * .24, Co(i * 2.4) * .3, .07), 'ice', glow=.6) for i in range(5)]
@model
def i_kingantler(m): m.push((0, 0, .08), (0, -20, 0)); m.rod((-.3, 0, 0), (-.05, 0, .1), .045, 'bone', seg=8); m.extrude([(-.08, .04), (.14, -.02), (.34, .04), (.3, .12), (.44, .2), (.3, .25), (.34, .4), (.17, .34), (.06, .44), (-.02, .24)], .05, color='bone', bevel=.015); m.pop(); m.cyl(.05, .05, .04, (-.3, 0, .04), 'gold', (0, 70, 0), seg=9)
@model
def i_kingclaw(m): p = [(-.2, 0, .06), (-.02, 0, .1), (.14, 0, .2), (.22, 0, .36)]; [m.rod(a, b, .06 - .015 * k, 'bone', r2=.046 - .015 * k, seg=9) for k, (a, b) in enumerate(zip(p, p[1:]))]; m.cyl(.064, .062, .05, (-.24, 0, .055), 'gold', (0, 78, 0), seg=10)
@model
def i_snowshoes(m):
    for s in (-1, 1):
        q = [(s * .13 + Co(a) * .1, S(a) * .27 - (.05 if S(a) < 0 else 0), .03) for a in [i * PI / 8 for i in range(17)]]; [m.rod(a, b, .014, 'wood3', seg=6) for a, b in zip(q, q[1:])]; [m.rod((s * .13 - .09, y, .03), (s * .13 + .09, y, .03), .006, 'rope', seg=4) for y in (-.18, -.09, 0, .09, .18)]; [m.rod((s * .13 + x, -.24, .03), (s * .13 + x, .2, .03), .006, 'rope', seg=4) for x in (-.04, .04)]; m.box((.09, .14, .03), (s * .13, 0, .045), 'leather', bevel=.01)
@model
def i_mail(m): _coat(m, 'stone2', None, 'leather2', 'metal'); [m.ico(.014, (-.15 + .06 * i, -.112, .14 + .06 * j), 'steel') for i in range(6) for j in range(7)]
@model
def i_ghostcloak(m): m.extrude([(-.36, 0), (.36, 0), (.24, .56), (.12, .66), (-.12, .66), (-.24, .56)], .22, color='snow', mat='fur'); m.ico(.18, (0, 0, .66), 'white', (1.4, 1.1, .7), jitter=.12, mat='fur'); m.ico(.035, (0, -.14, .58), 'ice', glow=.7)
@model
def i_spyglass(m): m.push((-.24, 0, .1), (0, 72, 0)); m.cyl(.06, .06, .2, (0, 0, 0), 'leather2', seg=12); m.cyl(.05, .05, .18, (0, 0, .18), 'gold', seg=12); m.cyl(.04, .04, .16, (0, 0, .34), 'gold', seg=12); [m.cyl(r, r, .025, (0, 0, z), 'yellow', seg=12, mat='metal') for r, z in ((.068, 0), (.066, .18), (.056, .34), (.05, .48))]; m.pop()
@model
def i_striker(m): m.push((0, 0, .03), (0, 0, 24)); m.extrude([(-.16, 0), (.16, 0), (.19, .06), (.13, .05), (-.13, .05), (-.19, .06)], .03, (0, 0, .0), 'irondk', (-90, 0, 0)); m.pop(); m.ico(.08, (.06, -.13, .06), 'stonedk', (1.3, .9, .7), jitter=.12); [m.ico(.012, (.02 + S(i * 2.4) * .07, -.03 + Co(i * 2.4) * .05, .12 + .02 * i), 'flame', glow=.95) for i in range(5)]
@model
def i_thermos(m): m.cyl(.075, .08, .3, (0, 0, 0), 'green', seg=14, mat='paint'); m.cyl(.082, .082, .025, (0, 0, .02), 'steel', seg=14); m.cyl(.08, .05, .05, (0, 0, .3), 'steel', seg=14); m.cyl(.055, .05, .08, (0, 0, .35), 'red', seg=12, mat='paint'); m.rod((.08, 0, .06), (.12, 0, .16), .009, 'leather'); m.rod((.12, 0, .16), (.08, 0, .27), .009, 'leather')
@model
def i_pemmican(m): [m.box((.26, .13, .07), (0, -.08 + .1 * i, .04 + .06 * i), 'cooked', (0, 0, 8 * i), bevel=.02) for i in range(3)]; [m.ico(.016, (S(i * 2.4) * .1, Co(i * 2.4) * .1 + .02, .13 + .03 * (i % 2)), 'berry') for i in range(8)]; m.box((.3, .2, .012), (0, 0, .004), 'cream', (0, 0, 14))
@model
def i_hardtack(m): [(m.box((.2, .2, .035), (.03 * i, -.02 * i, .025 + .04 * i), 'bread', (0, 0, 17 * i), bevel=.012), [m.ico(.008, (.03 * i - .05 + .05 * a, -.02 * i - .05 + .05 * b, .045 + .04 * i), 'leather') for a in range(3) for b in range(3)] if i == 3 else None) for i in range(4)]
@model
def i_chocolate(m): m.box((.34, .2, .035), (0, 0, .03), 'leather2', (0, 0, 12), bevel=.008); m.push((0, 0, .05), (0, 0, 12)); [m.box((.07, .07, .02), (-.12 + .08 * i, -.045 + .09 * j, 0), 'cooked', bevel=.008) for i in range(4) for j in range(2)]; m.box((.16, .22, .05), (.12, 0, -.012), 'red', bevel=.008, mat='paint'); m.box((.1, .225, .052), (.12, 0, -.012), 'gold', bevel=.006); m.pop()
def _roll(m, c, r=.14, l=.62, strap='leather'): m.cyl(r, r, l, (-l / 2, 0, r), c, (0, 90, 0), seg=14, mat='weave'); [m.cyl(r + .006, r + .006, .035, (x, 0, r), strap, (0, 90, 0), seg=14) for x in (-l * .3, l * .27)]
@model
def i_tent(m): _roll(m, 'cream', .15); [m.rod((-.4, -.17 - .035 * i, .03 + .01 * i), (.4, -.17 - .035 * i, .03), .016, 'wood3') for i in range(3)]
@model
def i_bigtent(m): _roll(m, 'hide', .2, .78); m.cyl(.206, .206, .1, (-.05, 0, .2), 'red', (0, 90, 0), seg=14, mat='weave'); [m.rod((-.5, .24 + .04 * i, .03), (.5, .24 + .04 * i, .03 + .02 * i), .02, 'wood2') for i in range(3)]
@model
def i_campstove(m): REG['campstove'](m)
@model
def i_sleepbag(m): _roll(m, 'navy', .16, .5, 'rope'); m.ico(.1, (.27, 0, .16), 'red', (.3, 1.2, 1.2), mat='weave')
@model
def i_campstool(m): m.push((0, 0, .06), (0, 80, 0)); REG['campstool'](m); m.pop()
@model
def i_fieldkit(m): m.box((.6, .36, .2), (0, 0, .1), 'wood2', bevel=.02); m.box((.62, .38, .03), (0, 0, .215), 'wood3', bevel=.01); [m.box((.05, .02, .07), (x, -.19, .2), 'gold', bevel=.006) for x in (-.18, .18)]; m.rod((-.09, -.2, .12), (.09, -.2, .12), .012, 'leather'); m.push((-.05, 0, .26), (0, 90, 20)); m.rod((0, 0, -.16), (0, 0, .16), .014, 'wood3'); m.box((.1, .05, .05), (0, 0, .16), 'iron', bevel=.008); m.pop()
@model
def i_camplamp(m): m.push(scale=1.25); buildings.lantern(m) if hasattr(buildings, 'lantern') else REG['lantern'](m); m.pop()
@model
def i_windbreak(m): _roll(m, 'green', .13, .7); [m.rod((-.42, .16 + .04 * i, .03), (.42, .16 + .04 * i, .03), .017, 'wood2') for i in range(2)]
@model
def i_trailflag(m): [(m.rod((-.08 + .08 * i, 0, 0), (-.12 + .12 * i, 0, .66), .011, 'wood3'), m.poly([(-.115 + .115 * i, -.02 * i, .48), (.12 + .115 * i, -.02 * i, .55), (-.115 + .115 * i, -.02 * i, .64)], [(0, 1, 2)], 'red', two=True, mat='weave')) for i in range(3)]
@model
def i_beartrap(m): REG['beartrap_shut'](m)
# ---------------------------------------------------------------- camp
def _cloth(m, V, F, c='cream'): m.poly(V, F, c, two=True, mat='weave')
@model
def tent(m):
    """ridge tent, door to the front (-Y)"""
    w, h, f, b = .82, 1.18, -1.2, 1.2; n = 5
    for s in (-1, 1):
        V = []; F = []
        for j in range(n + 1):
            y = f + (b - f) * j / n
            for i in range(5): t = i / 4; V.append((s * (w * t ** .92), y, h * (1 - t) - .07 * S(PI * t) - .035 * S(PI * j / n) * (1 - t) + .02))
        for j in range(n):
            for i in range(4): a = j * 5 + i; q = (a, a + 1, a + 6, a + 5); F.append(q if s < 0 else q[::-1])
        _cloth(m, V, F); m.rod((s * w, f, .03), (s * w, b, .03), .014, 'rope'); [(m.rod((s * w, y, .03), (s * (w + .22), y, .015), .007, 'rope'), m.rod((s * (w + .22), y, .1), (s * (w + .24), y, -.05), .014, 'wood2')) for y in (f + .1, 0, b - .1)]
    _cloth(m, [(-w * .97, b - .02, .02), (w * .97, b - .02, .02), (0, b - .02, h - .02)], [(0, 1, 2)]); _cloth(m, [(-w * .97, f + .03, .02), (-.2, f - .1, .02), (-.05, f + .02, h - .08)], [(0, 1, 2)]); _cloth(m, [(w * .97, f + .03, .02), (.0, f + .02, h - .08), (.42, f - .24, .02)], [(0, 1, 2)]); [m.rod((0, y, 0), (0, y, h + .09), .022, 'wood2', cap='woodend') for y in (f + .02, b - .02)]; m.rod((0, f - .02, h), (0, b + .02, h), .018, 'wood2'); [m.rod((0, y, h), (0, y + d, .02), .007, 'rope') for y, d in ((f, -.7), (b, .7))]
    m.box((1.2, 2.1, .05), (0, 0, .03), 'red', bevel=.02, mat='weave'); m.box((.6, 1.7, .08), (0, .05, .08), 'furlt', bevel=.03); m.extrude([(-.06, 0), (.06, 0), (.0, .16)], .012, (0, f - .04, h - .04), 'red', mat='weave'); return NG
def _lavvu(m, a0, a1, cloth='hide'):
    R, H = 2.42, 2.9; n = 28
    for i in range(n):
        q0, q1 = 2 * PI * i / n, 2 * PI * (i + 1) / n; mid = (q0 + q1) / 2; front = abs((mid - PI + PI) % (2 * PI) - PI) < .36  # the door looks to -Y
        if front or not (a0 <= math.degrees(mid) < a1): continue
        V = []; k = 6
        for j in range(k + 1):
            t = j / k; r = R * (1 - t) ** .96 + .2 * t; z = H * .9 * t + .02
            for q, e in ((q0, 0), (mid, -.045 * S(PI * min(1, t + .1))), (q1, 0)): V.append((S(q) * (r + e), -Co(q) * (r + e), z))
        F = [q for j in range(k) for q in ((j * 3, j * 3 + 1, j * 3 + 4, j * 3 + 3), (j * 3 + 1, j * 3 + 2, j * 3 + 5, j * 3 + 4))]; _cloth(m, V, F, cloth)
        for z0, z1, c in ((.3, .42, 'red'), (.46, .5, 'yellow')): t0, t1 = z0 / (H * .9), z1 / (H * .9); W = [(S(q) * (R * (1 - t) ** .96 + .2 * t + .012), -Co(q) * (R * (1 - t) ** .96 + .2 * t + .012), H * .9 * t + .02) for t in (t0, t1) for q in (q0, q1)]; m.poly(W, [(0, 1, 3, 2)], c, two=True, mat='weave')
    for i in range(10): q = 2 * PI * (i + .5) / 10; m.rod((S(q) * (R - .06), -Co(q) * (R - .06), 0), (-S(q) * .14, Co(q) * .14, H + .22), .034, 'wood2', r2=.024, cap='woodend')
@model
def bigtent(m):
    _lavvu(m, 0, 360); [m.rod((S(q) * 2.4, -Co(q) * 2.4, .05), (S(q) * 2.62, -Co(q) * 2.62, -.02), .02, 'wood2') for q in [i * .449 for i in range(14)] if abs((q + PI) % (2 * PI) - PI) > .4]; REG['bigtent_floor'](m)
    for s in (-1, 1): _cloth(m, [(s * .82, -2.24, .02), (s * 1.25, -2.62, .02), (s * .16, -.62, 2.3)], [(0, 1, 2) if s > 0 else (0, 2, 1)], 'hide')
    return NG
@model
def bigtent_floor(m): m.cyl(2.32, 2.32, .03, (0, 0, 0), 'furdk', seg=28, mat='weave'); [m.box((.7, 1.5, .05), (S(q) * 1.5, -Co(q) * 1.5, .05), c, (0, 0, -math.degrees(q)), bevel=.03, mat='fur') for q, c in ((1.9, 'furlt'), (3.14, 'fur'), (4.38, 'furlt'))]; ring(m, .42, .03, .05, 'stone3', 14) if False else [m.ico(.09, (S(i * .7) * .42, Co(i * .7) * .42, .05), 'stone', jitter=.12) for i in range(9)]; return NG
@model
def bigtent_open(m): _lavvu(m, 105, 255); REG['bigtent_floor'](m); return NG
@model
def campstove(m): m.box((.44, .4, .26), (0, 0, .3), 'irondk', bevel=.03); m.box((.48, .44, .03), (0, 0, .44), 'iron', bevel=.01); m.box((.24, .02, .15), (0, -.205, .3), 'iron', bevel=.01); m.box((.16, .012, .06), (0, -.217, .3), 'ember', glow=.85); m.ico(.016, (.08, -.23, .35), 'gold'); [m.rod((x * .17, y * .15, .2), (x * .24, y * .22, 0), .017, 'iron') for x in (-1, 1) for y in (-1, 1)]; m.cyl(.055, .055, 1.15, (0, .1, .45), 'iron', seg=10); m.cyl(.085, .05, .06, (0, .1, 1.6), 'irondk', seg=10); m.cyl(.09, .1, .1, (-.1, -.06, .455), 'steel', seg=12); m.rod((-.18, -.06, .53), (-.02, -.06, .53), .008, 'iron')
@model
def sleepbag(m): m.extrude([(-.34, -.9), (.34, -.9), (.4, .3), (.36, .8), (.2, .96), (-.2, .96), (-.36, .8), (-.4, .3)], .15, (0, 0, .08), 'navy', (-90, 0, 0), mat='weave', bevel=.04); [m.box((.74 - .06 * abs(i - 2), .03, .03), (0, -.62 + .3 * i, .155), 'blue', bevel=.01, mat='weave') for i in range(4)]; m.box((.5, .28, .12), (0, .74, .17), 'cream', bevel=.05, mat='weave'); m.box((.62, .1, .05), (0, .46, .165), 'red', bevel=.02, mat='weave'); return NG
@model
def campstool(m): [(m.rod((s * .2, y, 0), (-s * .2, y, .4), .016, 'wood3')) for s in (-1, 1) for y in (-.16, .16)]; [m.rod((x * .2, -.18, .4), (x * .2, .18, .4), .016, 'wood3') for x in (-1, 1)]; m.box((.42, .36, .025), (0, 0, .395), 'green', bevel=.012, mat='weave')
@model
def fieldkit(m): m.box((1.24, .6, .05), (0, 0, .78), 'wood3', bevel=.012); [m.rod((sx * .5, -.24, 0), (sx * .5, .24, .76), .022, 'wood2') for sx in (-1, 1)]; [m.rod((sx * .54, .24, 0), (sx * .54, -.24, .76), .022, 'wood2') for sx in (-1, 1)]; m.rod((-.52, 0, .38), (.52, 0, .38), .016, 'wood2'); m.box((1.1, .03, .34), (0, .27, .98), 'wood2', bevel=.01); [m.rod((-.42 + .2 * i, .24, 1.05), (-.42 + .2 * i, .24, .88), .013, c) for i, c in enumerate(('wood3', 'red', 'wood3', 'navy', 'wood3'))]; [m.box((.09, .03, .05), (-.42 + .2 * i, .235, 1.07), 'steel', bevel=.008) for i in range(5)]; m.box((.14, .2, .1), (.46, -.1, .85), 'iron', bevel=.015); m.rod((.46, -.24, .85), (.46, -.3, .85), .016, 'steel'); m.box((.34, .22, .012), (-.2, -.08, .81), 'cream', (0, 0, 8)); m.push((-.1, -.05, .84), (0, 90, 30)); m.rod((0, 0, -.12), (0, 0, .14), .013, 'wood3'); m.box((.09, .045, .045), (0, 0, .14), 'iron', bevel=.008); m.pop()
@model
def camplamp(m): m.rod((0, 0, 0), (0, 0, 1.9), .02, 'wood2', cap='woodend'); m.rod((0, 0, 1.8), (0, -.24, 1.86), .013, 'iron'); m.rod((0, -.24, 1.86), (0, -.24, 1.74), .006, 'iron'); m.push((0, -.24, 1.44)); REG['lantern'](m); m.pop(); [m.rod((0, 0, 1.1), (S(a) * .5, Co(a) * .5, .02), .006, 'rope') for a in (.3, 2.4, 4.5)]
@model
def windbreak(m):
    n = 8; V = []; F = []
    for i in range(n + 1):
        x = -1.2 + 2.4 * i / n
        for j in range(5): z = .04 + 1.3 * j / 4; V.append((x, .13 * S(PI * i / n) * S(PI * (j + .6) / 5) + .02, z - .05 * S(PI * i / n) * (j == 4)))
    for i in range(n):
        for j in range(4): a = i * 5 + j; F.append((a, a + 5, a + 6, a + 1))
    _cloth(m, V, F, 'green'); [m.rod((x, 0, -.1), (x * 1.02, .0, 1.5), .026, 'wood2', cap='woodend') for x in (-1.2, 0, 1.2)]; [(m.rod((x, 0, 1.38), (x * 1.1, .85, .02), .008, 'rope'), m.rod((x * 1.1, .85, .1), (x * 1.1, .88, -.05), .015, 'wood2')) for x in (-1.2, 1.2)]
@model
def trailflag(m): m.rod((0, 0, -.15), (0, 0, 1.75), .018, 'wood3', cap='woodend'); m.poly([(0, 0, 1.7), (.0, 0, 1.34), (.26, .03, 1.44), (.26, .03, 1.62), (.55, -.02, 1.53)], [(0, 1, 2, 3), (3, 2, 4)], 'red', two=True, mat='weave'); [m.ico(.09, (S(a) * .12, Co(a) * .12, .03), 'stone', jitter=.14) for a in (0, 1.6, 3.1, 4.7)]
def _jaws(m, up):
    m.box((.1, .7, .03), (0, 0, .03), 'irondk', bevel=.01); m.cyl(.13, .13, .02, (0, 0, .05), 'iron', seg=12)
    for s in (-1, 1):
        p = [(s * (.30 * S(a)) * (1 - up) + s * .02, -Co(a) * .3, .05 + .30 * S(a) * up) for a in [i * PI / 8 for i in range(9)]]; [m.rod(a, b, .014, 'iron', seg=6) for a, b in zip(p, p[1:])]
        for q in p[1:8]: m.rod(q, (q[0] - s * .06 * up * 1.1, q[1], q[2] + (.075 if not up else .02)), .011, 'steel', r2=.002, seg=5)
    ring(m, .04, .0, .009, 'iron', 8) if False else None; [m.rod((0, .36 + .07 * i, .03), (.02 * (-1) ** i, .43 + .07 * i, .03), .012, 'iron') for i in range(5)]
@model
def beartrap(m): _jaws(m, 0); [m.ico(.1, (S(i * 1.3) * .32, Co(i * 1.3) * .34, .0), 'snow', (1, 1, .4)) for i in range(5)]
@model
def beartrap_shut(m): _jaws(m, 1)
@model
def board(m): [m.log((x, 0, 0), (x, 0, 1.75), .06, 'wood2') for x in (-.68, .68)]; m.box((1.3, .06, .86), (0, 0, 1.12), 'wood3', bevel=.015); m.extrude([(-.92, 0), (0, .3), (.92, 0), (.86, -.06), (0, .22), (-.86, -.06)], .36, (0, 0, 1.68), 'red', mat='paint'); [(m.box((w, .008, h), (x, -.036, z), c, (0, r, 0)), m.ico(.016, (x, -.045, z + h * .42), 'red')) for x, z, w, h, r, c in ((-.4, 1.22, .3, .36, 4, 'cream'), (.0, 1.26, .26, .3, -5, 'white'), (.38, 1.18, .28, .4, 3, 'cream'), (-.12, .9, .34, .2, 2, 'white'), (.36, .86, .2, .18, -6, 'yellow'))]; [m.box((.18, .01, .008), (-.4, -.042, 1.3 - .05 * i), 'black', (0, 4, 0)) for i in range(4)]
@model
def radio(m): m.box((.64, .42, .06), (0, 0, .62), 'wood2', bevel=.012); [m.rod((x * .26, y * .16, 0), (x * .26, y * .16, .6), .022, 'wood2') for x in (-1, 1) for y in (-1, 1)]; m.box((.46, .26, .28), (0, .02, .79), 'wooddark', bevel=.03); [m.cyl(.045, .045, .02, (x, -.115, .82), 'gold', (90, 0, 0), seg=14) for x in (-.13, .0)]; m.box((.12, .012, .12), (.14, -.112, .82), 'cream', bevel=.008); m.rod((.14, -.12, .78), (.17, -.12, .86), .004, 'red'); [m.cyl(.018, .018, .02, (-.14 + .07 * i, -.115, .7), 'steel', (90, 0, 0), seg=8) for i in range(4)]; [m.cyl(.03, .024, .12, (-.12 + .12 * i, .04, .93), 'ice', seg=10, glow=.45) for i in range(3)]; m.rod((.2, .1, .9), (.26, .12, 1.7), .007, 'steel'); [m.rod((S(a) * .06, Co(a) * .06, 1.2 + .045 * i), (S(a + .8) * .06, Co(a + .8) * .06, 1.2 + .045 * i + .005), .006, 'ore') for i in range(0)]; ring(m, .07, .66, .012, 'black', 12) if False else m.ico(.05, (-.24, -.12, .67), 'black', (1.2, .8, .5))
# ---------------------------------------------------------------- trophies
@model
def trophy_ghost(m):
    _plaque(m); m.mat = 'fur'; m.rod((0, -.04, 1.48), (0, -.3, 1.64), .2, 'white', r2=.15); m.ico(.18, (0, -.38, 1.7), 'white', (1, 1.05, .95)); m.rod((0, -.48, 1.66), (0, -.72, 1.6), .086, 'snow', r2=.06); [m.rod((s * .1, -.33, 1.8), (s * .14, -.3, 2.02), .056, 'white', r2=.01) for s in (-1, 1)]; [m.rod((S(a) * .16, -.16, 1.58 + Co(a) * .16), (S(a) * .27, -.12, 1.58 + Co(a) * .27), .07, 'snow', r2=.012) for a in [i * .7 for i in range(9)]]; m.mat = None; m.ico(.036, (0, -.74, 1.62), 'black'); [m.ico(.026, (s * .076, -.52, 1.75), 'ice', glow=.85) for s in (-1, 1)]; return NG
@model
def trophy_king(m): m.push((0, 0, -.42), scale=1.24); REG['trophy_moose'](m); m.pop(); m.cyl(.09, .09, .04, (0, -.5, 1.86), 'gold', (70, 0, 0), seg=12); [m.rod((S(a) * .085, -.5, 1.88), (S(a) * .1, -.5, 1.98), .016, 'gold', r2=.004) for a in (-1, -.5, 0, .5, 1)]; return NG
@model
def trophy_ice(m):
    _plaque(m); m.mat = 'fur'; m.rod((0, -.04, 1.42), (0, -.34, 1.62), .25, 'white', r2=.19); m.ico(.22, (0, -.42, 1.68), 'white', (1, 1.05, .92)); m.rod((0, -.56, 1.62), (0, -.82, 1.56), .11, 'cream', r2=.09); [m.ico(.06, (s * .16, -.34, 1.86), 'white') for s in (-1, 1)]; m.mat = None; m.ico(.05, (0, -.9, 1.6), 'black'); [m.ico(.024, (s * .09, -.6, 1.74), 'black') for s in (-1, 1)]; [m.rod((s * .05, -.84, 1.5), (s * .05, -.86, 1.4), .016, 'bone', r2=.003) for s in (-1, 1)]; [m.rod((S(a) * .14, -.42 - .05, 1.86), (S(a) * .17, -.46, 2.02), .024, 'ice', r2=.004, glow=.35) for a in (-1, -.5, 0, .5, 1)]; return NG
# ---------------------------------------------------------------- things found
@model
def tracks(m): 
    for i, (x, y) in enumerate(((-.3, .75), (.22, .2), (-.24, -.35), (.28, -.9))): m.ico(.17, (x, y, -.045), 'stonedk', (1, 1.15, .4), mat='snow'); [m.ico(.062, (x + dx, y - .2 + dy, -.01), 'stonedk', (1, 1.3, .5), mat='snow') for dx, dy in ((-.15, .05), (-.05, -.03), (.06, -.03), (.16, .05))]
    [m.rod((S(a) * .5, Co(a) * .4, .02), (S(a) * .62 + .05, Co(a) * .5, .05), .012, 'dead') for a in (1, 2.6)]; return NG
@model
def fallenstar(m):
    [m.ico(.34, (S(i * .785) * 1.25, Co(i * .785) * 1.2, -.02), 'stonedk' if i % 3 else 'snow', (1.2, 1.2, .6), jitter=.14) for i in range(8)]; m.cyl(1.05, 1.15, .04, (0, 0, .0), 'coal', seg=18); m.ico(.5, (0, 0, .28), 'irondk', (1.05, .95, .85), jitter=.13, mat='metal')
    for i in range(9): a = i * 2.4; r = .1 + .045 * i; m.push((S(a) * r, Co(a) * r, .42), (Co(a) * -30 * r * 2, S(a) * 30 * r * 2, a * 57)); m.extrude([(-.07, 0), (.07, 0), (.05, .22), (0, .36 - .02 * i), (-.05, .2)], .09, color='ice', glow=.82, bevel=.01); m.pop()
def _whale(m, cut):
    L = 6.4
    prof = [(-3.2, .25, .62), (-2.9, .62, .78), (-2.2, .95, .92), (-1.2, 1.1, .98), (0, 1.04, .92), (1.1, .78, .74), (2.1, .42, .5), (2.8, .2, .34)]; seg = 16
    if cut < 2:
        V = []; F = []
        for y, r, h in prof:
            for i in range(seg): a = 2 * PI * i / seg; k = 1 + .035 * S(i * 3.1 + y * 2); zz = h * 1.0 + Co(a) * r * .92 * k; V.append((S(a) * r * k, y, max(-.05, zz)))
        for j in range(len(prof) - 1):
            for i in range(seg): q = (i + 1) % seg; F.append((j * seg + i, j * seg + q, (j + 1) * seg + q, (j + 1) * seg + i))
        F.append(tuple(range(seg))[::-1]); F.append(tuple((len(prof) - 1) * seg + i for i in range(seg))); m.poly(V, F, 'stonedk', mat='skin'); [m.rod((x, -3.05 + abs(x) * .25, .22 + .06 * abs(x)), (x * 1.5, -1.0, .1 + .22 * abs(x)), .035, 'stone3', r2=.02, mat='skin') for x in (-.6, -.4, -.2, 0, .2, .4, .6)]
        [m.extrude([(0, -.1), (1.1, .1), (.95, .3), (.1, .28)], .1, (s * .8, -1.3, .45), 'stonedk', (90, 0, 0 if s > 0 else 180), mat='skin') for s in (-1, 1)]; [m.extrude([(0, 0), (.95, .5), (1.05, .8), (.5, .56), (0, .42)] if s > 0 else [(0, 0), (0, .42), (-.5, .56), (-1.05, .8), (-.95, .5)], .1, (0, 2.6, .36), 'stonedk', (-90, 0, 0), mat='skin') for s in (-1, 1)]; [m.ico(.05, (s * .93, -2.35, .78), 'black', mat='skin') for s in (-1, 1)]; m.extrude([(-.1, 0), (.26, 0), (.3, .26)], .07, (0, 1.2, 1.4), 'stonedk', (0, 0, 90), mat='skin'); m.ico(.12, (.3, -1.9, 1.82), 'snow', (1.8, 1.4, .5))
    if cut:
        for i in range(8): y = -1.6 + .42 * i; r = 1.02 - .055 * i; [m.rod(p, q, .05 - .004 * i, 'bone', seg=7) for s in (-1, 1) for p, q in [((0, y, 1.62 - .06 * i), (s * r * .8, y, 1.35 - .05 * i)), ((s * r * .8, y, 1.35 - .05 * i), (s * r * .98, y, .6))] if cut > 1 or s > 0]
        m.rod((0, -2.2, 1.6), (0, 2.9, .5), .09, 'bone', r2=.05); m.box((1.5, 2.6, .5), (0, -.2, .3), 'meat', bevel=.12, mat='skin') if cut < 2 else m.ico(.7, (0, -2.6, .5), 'bone', (.8, 1.2, .6), jitter=.06)
        if cut > 1: [m.rod((s * .3, -2.5, .3), (s * .5, -3.6, .15), .09, 'bone', r2=.04) for s in (-1, 1)]
@model
def whale(m): _whale(m, 0); return NG
@model
def whale_cut(m): _whale(m, 1); return NG
@model
def whale_bones(m): _whale(m, 2); return NG
@model
def lifeboat(m):
    L, W = 2.05, .82; n = 12; R = []
    for i in range(n + 1): t = i / n * 2 - 1; w = W * (1 - abs(t) ** 2.6) ** .8 + .02; z = .62 + .22 * t * t; R.append([(w * k, L * t, zz) for k, zz in ((-1, z), (-.86, z * .5), (-.42, .1), (0, .04), (.42, .1), (.86, z * .5), (1, z))])
    V = [p for r in R for p in r]; F = [(i * 7 + j, i * 7 + j + 1, i * 7 + j + 8, i * 7 + j + 7) for i in range(n) for j in range(6)]; m.push((0, 0, .02), (0, 13, 0)); m.poly(V, F, 'white', two=True, mat='paint'); [m.rod(R[i][k], R[i + 1][k], .032, 'red', mat='paint') for i in range(n) for k in (0, 6)]; [m.box((W * 1.7, .24, .04), (0, y, .42), 'wood3', bevel=.01) for y in (-.95, .1, 1.05)]; m.rod((.5, -1.4, .52), (.35, 1.5, .5), .026, 'wood2'); m.box((.12, .34, .02), (.33, 1.62, .5), 'wood2', bevel=.008); m.box((.5, .4, .34), (-.1, -.42, .26), 'wood2', (0, 0, 14), bevel=.02); m.cyl(.14, .14, .5, (.12, .4, .22), 'cream', (0, 90, 30), seg=10, mat='weave'); m.box((.5, .5, .1), (0, -1.2, .5), 'snow', bevel=.05); m.pop(); [m.ico(.32, (s * .95, y, .0), 'snow', (1, 1.8, .5)) for s, y in ((-1, -.6), (1, .3), (-1, .9))]; return NG

sys.modules.setdefault('things', sys.modules[__name__]); import saga, land
WAS = dict(REG); import hearth, farm, bronze, badstue, upkeep, attire, flue, trees
upkeep.boxes(); attire.register()
for n in ('chest_b', 'chest_l'): lib.PAINT[n] = lib.PAINT.get('chest', (('blue',), ()))
for n in ('seachest', 'ironchest', 'dragonchest'):
    for q in ('', '_b', '_l'): lib.PAINT[n + q] = ((dict(seachest='green', ironchest='wooddark', dragonchest='wood2')[n],), ())
NEW = [n for n in REG if n not in OLD]
# older models made anew: those written again here, and all that have rough stones in them (`things.py - stones` lists them)
AGAIN = [n for n in OLD if REG[n] is not WAS.get(n)] + open(os.path.join(HERE, 'stony.txt')).read().split()
HOLD = {n for n in REG if n.endswith('_held')}; SKIP = HOLD | {'tent', 'bigtent', 'bigtent_floor', 'bigtent_open', 'beartrap_shut', 'whale_cut', 'whale_bones', 'tracks', 'i_rimemaul', 'i_embersword', 'i_kingsword'} | {n for n in NEW if n.endswith(('_b', '_l', '_lid')) or n.startswith(('sa_', 'ck_', 'gp_', 'rg_', 'bt_', 'bo_', 'lindorm', 'kraken', 'bench', 'crop_', 'nid_', 'mid_', 'rock_', 'found_', 'stoop_', 'vane_', 'sk_')) or n.endswith('_dog') or n.startswith('bx_') and not n.endswith('_chest') and n != 'bx_ice_foodbox' or n in ('feeder_log', 'mush_on', 'hen', 'goatkid', 'claybank', 'mill_sails', 'saw_wheel', 'dogsled_load', 'fencegate_leaf', 'wall_arch_cut')}
TOOLS = {'i_' + t for t in 'pan iceaxe shovel ironshovel machete cutlass halberd warhammer handbow arbalest steelbolt firebolt throwknife javelin starblade staraxe icefang fangblade bearpaw drownblade jarlaxe huldrabow moonbow wyrmpick wyrmaxe fossebow dovrehammer krakenspear rimeblade emberaxe fenriclaw dawnblade garmblade rootbow copperaxe bronzeaxe copperpick bronzepick flintknife bronzeknife bronzesword bronzespear flintarrow bronzearrow silverarrow bronzelur bronzerod copperpan hookaxe ravenaxe homehammer thunderer beardaxe atgeir ulfberht repeater warflail'.split()}
for n in ('tent', 'bigtent', 'bigtent_open', 'windbreak', 'board'): lib.PAINT[n] = (('cream', 'hide', 'green') if n != 'board' else ('red',), ())
def leaf(ob, n):
    if n + '_leaf' in REG and n != 'gate': q = make(n + '_leaf'); q.location.x = -.77; q.rotation_euler.z = -.5; q.parent = ob
def icons(o, px=128):
    from sheet import setup_render
    from PIL import Image
    src = os.path.join(HERE, '../../../assets'); J = json.load(open(f'{src}/icons.json')); idx = J['idx']; old = Image.open(f'{src}/icons.webp').convert('RGBA'); cols = J['cols']; lib.PREVIEW = True; reset(); todo = [n for n in NEW if n not in SKIP]; used = set(idx.values()); free = (i for i in range(9999) if i not in used); todo = [(n, next(free)) for n in todo]; rows = math.ceil((max([*used, *[i for _, i in todo]]) + 1) / cols); at = Image.new('RGBA', (cols * px, rows * px)); at.paste(old, (0, 0))
    s = setup_render(px * 2, px * 2, 20, True, 3.6); cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; co = bpy.data.objects.new('c', cam); s.collection.objects.link(co); s.camera = co; d = Vector((-.55, -1, .72)).normalized(); co.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.clip_end = 200; tmp = f'{o}/_icon.png'; s.render.filepath = tmp; right = co.rotation_euler.to_matrix() @ Vector((1, 0, 0)); up = co.rotation_euler.to_matrix() @ Vector((0, 1, 0))
    for n, i in todo:
        ob = make(n); leaf(ob, n); ob.rotation_euler = (0, math.radians(42), math.radians(-28)) if n in TOOLS else (math.radians(60), 0, math.radians(30)) if n == 'i_snowshoes' else ob.rotation_euler; bpy.context.view_layer.update(); pts = [q.matrix_world @ v.co for q in family(ob) for v in q.data.vertices]; xs = [p.dot(right) for p in pts]; ys = [p.dot(up) for p in pts]; cam.ortho_scale = max(max(xs) - min(xs), max(ys) - min(ys)) * 1.1; co.location = right * (min(xs) + max(xs)) / 2 + up * (min(ys) + max(ys)) / 2 + d * 50; bpy.ops.render.render(write_still=True); at.paste(Image.open(tmp).convert('RGBA').resize((px, px), Image.LANCZOS), (i % cols * px, i // cols * px)); idx[n] = i; [bpy.data.objects.remove(q) for q in family(ob)]
    os.remove(tmp); at.save(f'{o}/icons.webp', quality=88, method=6); json.dump(dict(px=px, cols=cols, rows=rows, idx=idx), open(f'{o}/icons.json', 'w')); print('OK icons', len(todo))
def beasts(o): portraits(o, field=True)
def portraits(o, px=128, only=None, field=False):
    """a likeness of every great beast for the saga book, added to the icon sheet already in the out folder"""
    from sheet import setup_render
    from PIL import Image
    import chars, fauna, kin, human, saga
    J = json.load(open(f'{o}/icons.json')); idx = J['idx']; old = Image.open(f'{o}/icons.webp').convert('RGBA'); cols = J['cols']; M = saga.G['mobs']; B = {k: dict(look={}) for k in saga.G['lore'] if k != 'troll' or True} if field else saga.G['bosses']; pre = 'a_' if field else 'b_'; todo = [k for k in B if not only or k in only]; used = {v for k, v in idx.items() if k not in {pre + t for t in todo}}; free = (i for i in range(9999) if i not in used); at = {k: next(free) for k in todo}; rows = math.ceil((max([*used, *at.values()]) + 1) / cols); im = Image.new('RGBA', (cols * px, rows * px)); im.paste(old, (0, 0))
    lib.PREVIEW = True; reset(); s = setup_render(px * 2, px * 2, 24, True, 3.4); cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; co = bpy.data.objects.new('c', cam); s.collection.objects.link(co); s.camera = co; cam.clip_end = 300; tmp = f'{o}/_p.png'; s.render.filepath = tmp; chars.HB.clear(); chars.HB.update(human.J)
    def still(fn):
        name = 'zz_tmp'; REG[name] = lambda m: (fn(m), NG)[1]; ob = make(name); return family(ob)
    for k in todo:
        b = {'body': 'spider'} if k == 'frostspider' else B[k]['look']; before = set(bpy.data.objects); rig = M[k].get('rig') or k; tint = [int(M[k]['tint'][i:i + 2], 16) / 255 for i in (0, 2, 4)] if M[k].get('tint') else None; d = Vector((-.62, -1, .32)); lo = -9
        if b.get('npc'): obs = still(kin.KIN[b['npc']]); lo = .82 if k != 'huldra' else .7
        elif b.get('body') == 'lindorm': p_ = {'nidhogg': 'nid', 'midgardsorm': 'mid'}.get(k, 'lindorm'); obs = still(lambda m: ([(m.push((S(i * .8) * .5, .9 + i * .8, .55 + (.9 - i * .25 if i < 3 else 0)), (0, 0, 0), 1.2 - .07 * i), REG[p_ + '_seg'](m), m.pop()) for i in range(6)], m.push((0, 0, 1.55), scale=1.2), REG[p_ + '_head'](m), m.pop()))
        elif b.get('body') == 'crab': obs = still(lambda m: (REG['crab_body'](m), [(m.push((q * (1.2 + .25 * i), -.9 + .75 * i, .1), (0, q * (70 + 6 * i), 0), 1.0), REG['crab_leg'](m), m.pop()) for i in range(4) for q in (-1, 1)], [(m.push((q * 1.35, -1.5, -.1), (62, q * 22, 0), 1.15), REG['crab_claw'](m), m.push((0, -.1, .55)), REG['crab_pinch'](m), m.pop(), m.pop()) for q in (-1, 1)]))
        elif b.get('body') == 'spider': obs = still(lambda m: (REG['spider_body'](m), [(m.push((q * .4, -.5 + .28 * i, .1), (28 * (i - 1.5), q * 58, 0), 1.3), REG['spider_leg'](m), m.pop(), m.push((q * (.4 + 1.1), -.5 + .28 * i - .5 * (i - 1.5) * -.6, .75), (0, q * 150, 0), 1.4), REG['spider_foot'](m), m.pop()) for i in range(4) for q in (-1, 1)]))
        elif b.get('body') == 'jutul': obs = still(lambda m: (REG['jutul_torso'](m), m.push((0, -.5, 5.0)), REG['jutul_head'](m), m.pop(), [(m.push((q * 2.5, .1, 4.4), (0, q * 158, 0), 2.2), REG['jutul_limb'](m), m.pop()) for q in (-1, 1)])); lo = 1.2
        elif b.get('body') == 'kraken': obs = still(lambda m: (REG['kraken_head'](m), [(m.push((x + S(j * .5) * .3 * (1 if x > 0 else -1), .4, .4 + j * .8), (0, 0, 0), .95 - .1 * j), REG['kraken_seg'](m), m.pop()) for x in (-2.4, 2.4) for j in range(6)]))
        else:
            r = chars.ALL[rig](); obs = list(r.meshes); r.ob.data.pose_position = 'REST'; [obs.extend(still(REG[t[0]])) for t in b.get('trim', [])]; d = Vector((-.8, -1, .3))
            if rig in ('wolf', 'bear', 'lynx', 'wolverine', 'muskox', 'walrus', 'raven'): lo = -9
        bpy.context.view_layer.update(); d.normalize(); co.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); R = co.rotation_euler.to_matrix(); right, up = R @ Vector((1, 0, 0)), R @ Vector((0, 1, 0)); front = rig not in ('human', '', 'troll', 'draugen', 'myrdraug')
        pts = [q.matrix_world @ v.co for q in obs for v in q.data.vertices]; ys = sorted(p.y for p in pts); cut = ys[int(len(ys) * .62)] if front and rig not in ('raven', 'eagle') else 9e9; pts = [p for p in pts if p.z > (1.35 if rig in ('troll', 'draugen', 'myrdraug') else lo) and p.y <= cut]; xs = [p.dot(right) for p in pts]; us = [p.dot(up) for p in pts]; cam.ortho_scale = max(max(xs) - min(xs), max(us) - min(us)) * 1.04; co.location = right * (min(xs) + max(xs)) / 2 + up * (min(us) + max(us)) / 2 + d * 90
        for q in bpy.data.objects: q.hide_render = q.type == 'MESH' and q not in obs
        bpy.ops.render.render(write_still=True); pic = Image.open(tmp).convert('RGBA').resize((px, px), Image.LANCZOS)
        if tint: f = [min(1.6, t * 1.45) for t in tint]; ch = pic.split(); pic = Image.merge('RGBA', [ch[i].point(lambda v, g=f[i]: min(255, int(v * g))) for i in range(3)] + [ch[3]])
        im.paste(pic, (at[k] % cols * px, at[k] // cols * px)); idx[pre + k] = at[k]; [bpy.data.objects.remove(q) for q in set(bpy.data.objects) - before]
    os.remove(tmp); im.save(f'{o}/icons.webp', quality=88, method=6); json.dump(dict(px=px, cols=cols, rows=rows, idx=idx), open(f'{o}/icons.json', 'w')); print('OK portraits', len(todo))
if __name__ == '__main__':
    if sys.argv[1] == 'sheet':
        out, names = sys.argv[2], sys.argv[3:] or [n for n in NEW]; sys.argv = ['sheet.py', out] + names; src = open(os.path.join(BL, 'sheet.py')).read(); exec(compile(src, 'sheet.py', 'exec'), {'__name__': '__main__'})
    else:
        o = sys.argv[1]; what = sys.argv[2:] or ['models', 'icons', 'portraits']
        if 'stones' in what:
            for n in sorted(OLD): m = lib.Model(n); m.pt, m.pt2 = lib.PAINT.get(n, ((), ())); REG[n](m); getattr(m, 'stones', False) and print('STONY', n)
        part = next((w for w in what if w.startswith('models')), None) # models, or modelsA/B: every B-th from A, so that several can work at once
        if part: a, b = map(int, (part[6:] or '0/1').split('/')); lib.LODS = True; reset(); obs = [q for n in sorted(set(NEW + AGAIN))[a::b] for q in family(make(n))]; [setattr(q, 'parent', None) for q in obs]; export(f'{o}/models{a or ""}.glb', obs); print('OK models', len(obs), 'tris', sum(q['tris'] for q in obs))
        if 'icons' in what: icons(o); portraits(o); beasts(o) # the sheet begins afresh, so the likenesses are drawn again as well
        elif 'portraits' in what: portraits(o)
        if 'beasts' in what and 'icons' not in what: beasts(o)
