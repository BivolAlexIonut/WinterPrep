"""Inventory items of the second wave. Tools: grip at the origin, business end up +Z."""
import math
from lib import *
from items import _haft, _bind, _bowl, _mug, _fish, _steak
from homes import _shield, ring
S, Co, PI = math.sin, math.cos, math.pi
def blade(m, L, w, c='steel', z=.1, curve=0): m.extrude([(-w, 0), (w, 0), (w * .95 + curve, L * .7), (curve * 1.6, L), (-w * .9 + curve, L * .82)], .018, (0, 0, z), c, bevel=.007); m.extrude([(-w * .22, 0), (w * .22, 0), (w * .18 + curve * .8, L * .74), (-w * .1 + curve * .8, L * .74)], .021, (0, 0, z), 'iron', bevel=.002)
def grip(m, c='leather', l=.18, pom='gold', guard=.1): m.cyl(.021, .024, l, (0, 0, -l / 2), c, seg=9); m.ico(.034, (0, 0, -l / 2 - .015), pom); guard and m.box((guard * 2, .036, .03), (0, 0, l / 2 + .01), pom, bevel=.01)
@model
def i_steel(m): [m.box((.46, .15, .1), (x, y, z), 'white' if i % 2 else 'steel', (0, 0, a), taper=(.88, .72), mat='metal') for i, (x, y, z, a) in enumerate(((0, -.1, .05, 0), (0, .1, .05, 0), (0, 0, .15, 12)))]
@model
def i_leather(m): m.cyl(.1, .1, .56, (-.28, 0, .1), 'leather', (0, 90, 0), seg=12); m.box((.54, .3, .02), (0, -.17, .012), 'leather'); [m.cyl(.104, .104, .025, (x, 0, .1), 'rope', (0, 90, 0), seg=12) for x in (-.16, .14)]
@model
def i_feather(m):
    for k, (a, c) in enumerate(((-24, 'white'), (0, 'stone3'), (22, 'white'))):
        m.push((.1 * (k - 1), 0, .02), (0, a, 0)); m.rod((0, 0, -.1), (0, 0, .5), .008, 'cream', r2=.003); [m.box((.09 - .012 * abs(i - 3), .006, .05), (s * .04, 0, .06 + .06 * i), c, (0, s * 24, 0)) for i in range(7) for s in (-1, 1)]; m.pop()
@model
def i_bone(m): [(m.push((0, .07 * k, .06 + .06 * k), (0, 0, 30 * k - 20)), m.rod((-.22, 0, 0), (.22, 0, 0), .032, 'bone'), [m.ico(.05, (s * .23, q * .032, 0), 'bone') for s in (-1, 1) for q in (-1, 1)], m.pop()) for k in range(2)]
@model
def i_amber(m): m.ico(.15, (0, 0, .13), 'cloud', (1.1, .9, .9), jitter=.12, glow=.45); m.ico(.09, (.18, -.05, .08), 'yellow', jitter=.12, glow=.45); m.ico(.06, (-.17, -.1, .05), 'cloud', jitter=.12, glow=.45)
@model
def i_moss(m): [m.ico(.11, (S(i * 2.4) * .13, Co(i * 2.4) * .13, .07 + .05 * (i < 3)), 'turf' if i % 3 else 'leaf', (1.1, 1.1, .7), jitter=.25, vary=.2, mat='moss') for i in range(9)]
@model
def i_blubber(m): m.box((.42, .3, .14), (0, 0, .08), 'fat', bevel=.05); m.box((.42, .3, .035), (0, 0, .165), 'stonedk', bevel=.015); m.box((.24, .2, .12), (.05, -.02, .24), 'cream', (0, 0, 24), bevel=.05); m.box((.24, .2, .03), (.05, -.02, .31), 'stonedk', (0, 0, 24))
@model
def i_tusk(m): [[m.rod(a, b, .045 - .009 * k, 'bone', r2=.036 - .009 * k, seg=9) for k, (a, b) in enumerate(zip(p, p[1:]))] for p in ([(-.3, .06, .06), (-.08, .04, .1), (.12, .02, .2), (.26, 0, .36)], [(-.24, -.14, .05), (-.02, -.12, .06), (.2, -.1, .12), (.36, -.08, .24)])]
@model
def i_whitepelt(m): m.push(scale=.42); m.mat = 'fur'; from buildings import _pelt; _pelt(m, 'white', 'snow'); m.mat = None; m.pop()
@model
def i_glass(m): [m.box((.42, .02, .5), (.04 * i, .07 * i - .07, .27), 'ice', (-14, 0, 6 * i - 6), mat='metal', bevel=.004) for i in range(3)]; m.box((.5, .3, .03), (0, 0, .015), 'wood3')
@model
def i_dog(m):
    m.mat = 'fur'; m.ico(.17, (0, .1, .26), 'stone2', (1, 1.2, 1.1)); m.ico(.13, (0, -.02, .24), 'white', (.9, 1, 1.2)); m.ico(.14, (0, -.08, .5), 'stone2'); m.ico(.085, (0, -.18, .47), 'white', (1, 1.2, .8)); [(m.rod((s * .08, -.06, .59), (s * .1, -.05, .72), .04, 'stone2', r2=.008), m.rod((s * .08, -.06, .2), (s * .08, -.09, .03), .04, 'white')) for s in (-1, 1)]; m.rod((0, .24, .26), (.05, .28, .5), .06, 'stone2', r2=.03); m.mat = None; m.ico(.025, (0, -.27, .49), 'black'); [m.ico(.016, (s * .05, -.2, .54), 'blue') for s in (-1, 1)]
# weapons
@model
def i_club(m): m.rod((0, 0, -.14), (0, 0, .3), .024, 'wood3', r2=.036); m.rod((0, 0, .3), (.01, 0, .62), .038, 'wood2', r2=.075, cap='woodend', rough=.1); [m.ico(.035, (S(i * 2.1) * .06, Co(i * 2.1) * .06, .4 + .05 * i), 'wooddark') for i in range(5)]; _bind(m, 0, 'leather')
@model
def i_ironknife(m): grip(m, 'leather', .15, 'iron', .035); blade(m, .28, .026)
@model
def i_steelknife(m): grip(m, 'leather2', .16, 'gold', .04); blade(m, .44, .032, 'white', curve=.012)
@model
def i_sword(m): grip(m, 'leather', .18, 'iron', .11); blade(m, .72, .034)
@model
def i_steelsword(m): grip(m, 'red2', .19, 'gold', .13); blade(m, .82, .036, 'white')
@model
def i_battleaxe(m): _haft(m, .92, 'wooddark', .025); m.extrude([(-.05, -.05), (.06, -.05), (.2, -.26), (.32, -.12), (.35, .02), (.32, .16), (.2, .26), (.06, .06), (-.05, .06)], .04, (0, 0, .8), 'steel'); m.extrude([(.18, -.24), (.2, -.26), (.32, -.12), (.35, .02), (.32, .16), (.2, .26), (.18, .24), (.29, .1), (.3, -.08)], .043, (0, 0, .8), 'white', mat='metal'); [_bind(m, z, 'leather') for z in (.0, .1, .66)]
@model
def i_maul(m): _haft(m, .9, 'wood2', .027); m.box((.36, .17, .17), (0, 0, .84), 'irondk', bevel=.025); [m.box((.05, .19, .19), (s * .16, 0, .84), 'steel', bevel=.015) for s in (-1, 1)]; [_bind(m, z, 'red') for z in (0, .72)]
@model
def i_steelaxe(m): _haft(m, .72, 'navy'); m.extrude([(-.07, -.05), (.05, -.05), (.18, -.17), (.26, -.02), (.21, .13), (.05, .05), (-.07, .06)], .045, (0, 0, .64), 'white', mat='metal'); m.box((.05, .05, .1), (0, 0, .64), 'gold')
@model
def i_steelpick(m): _haft(m, .72, 'navy'); m.extrude([(-.42, -.12), (-.1, .06), (.1, .06), (.42, -.12), (.12, .15), (-.12, .15)], .055, (0, 0, .64), 'white', mat='metal'); m.box((.07, .07, .12), (0, 0, .7), 'gold')
@model
def i_steelspear(m): m.rod((0, 0, -.75), (0, 0, 1.02), .022, 'navy', seg=8); m.extrude([(-.07, .06), (-.02, 0), (.02, 0), (.07, .06), (0, .42)], .025, (0, 0, 1.0), 'white', mat='metal'); [_bind(m, z, 'gold') for z in (.94, .1)]
@model
def i_harpoon(m): m.rod((0, 0, -.75), (0, 0, .85), .022, 'wood3', seg=8); m.rod((0, 0, .85), (0, 0, 1.25), .013, 'irondk'); m.extrude([(-.012, 0), (.012, 0), (.055, -.07), (.012, .12), (0, .16)], .02, (0, 0, 1.2), 'steel'); m.extrude([(-.012, 0), (0, .16), (-.012, .1), (-.055, -.03)], .02, (0, 0, 1.12), 'steel'); [m.rod((Co(a) * .03, S(a) * .03, .3 + a * .02), (Co(a + .8) * .03, S(a + .8) * .03, .3 + (a + .8) * .02), .01, 'rope', seg=5) for a in [i * .8 for i in range(24)]]
@model
def i_longbow(m):
    p = [(0, -.06, -.86), (0, .06, -.66), (0, .14, -.34), (0, .15, 0), (0, .14, .34), (0, .06, .66), (0, -.06, .86)]; p = [(0, y - .15, z) for _, y, z in p]; [m.rod(a, b, .014 + .009 * (1 - abs(i - 2.5) / 3), 'wooddark', seg=7) for i, (a, b) in enumerate(zip(p, p[1:]))]; m.rod((0, .0, -.1), (0, .0, .1), .032, 'red', seg=8); [m.rod(p[i], (0, p[i][1] - .02, p[i][2] * 1.05), .018, 'bone') for i in (0, 6)]; m.rod(p[0], p[-1], .005, 'cream', seg=4)
@model
def i_crossbow(m): m.box((.06, .07, .74), (0, 0, .16), 'wooddark', bevel=.014); m.box((.07, .1, .2), (0, .03, -.18), 'wood2', bevel=.02); p = [(-.36, 0, .36), (-.24, 0, .47), (0, 0, .53), (.24, 0, .47), (.36, 0, .36)]; [m.rod(a, b, .02, 'steel', seg=7) for a, b in zip(p, p[1:])]; m.rod(p[0], (0, -.03, .14), .005, 'cream', seg=4); m.rod(p[4], (0, -.03, .14), .005, 'cream', seg=4); m.rod((0, -.045, .1), (0, -.045, .56), .01, 'wood3'); m.cyl(.02, .001, .06, (0, -.045, .55), 'steel', seg=5); m.rod((0, .04, .0), (0, .12, -.05), .01, 'irondk'); ring(m, .05, .56, .009, 'irondk', 10)
@model
def i_sling(m): m.rod((0, 0, 0), (.1, 0, -.42), .008, 'rope'); m.rod((.02, 0, 0), (.22, 0, -.36), .008, 'rope'); m.ico(.07, (.17, 0, -.42), 'leather', (1.4, 1, .7)); m.ico(.05, (.17, -.02, -.39), 'stone3', jitter=.1)
@model
def i_throwaxe(m): m.rod((0, 0, -.1), (0, 0, .34), .018, 'wood3', r2=.02); m.extrude([(-.04, -.03), (.05, -.05), (.16, -.12), (.17, .04), (.05, .05), (-.04, .04)], .032, (0, 0, .3), 'steel'); _bind(m, -.02, 'red')
@model
def i_snowball(m): m.ico(.11, (0, 0, .11), 'snow', jitter=.05); m.ico(.09, (.17, .05, .09), 'snow', jitter=.05); m.ico(.09, (.05, .19, .09), 'snow', jitter=.05); m.ico(.09, (.09, .08, .24), 'snow', jitter=.05)
def _arrow(m, tip, fl, shaft='wood3', L=.35):
    m.rod((0, 0, -L), (0, 0, L), .011, shaft, seg=6); m.cyl(.028, .001, .1, (0, 0, L - .01), tip, seg=5); [(m.push((0, 0, -L + .08), (0, 0, a)), m.box((.05, .006, .12), (.03, 0, 0), fl), m.pop()) for a in (0, 120, 240)]
@model
def i_bonearrow(m): _arrow(m, 'bone', 'white')
@model
def i_ironarrow(m): _arrow(m, 'steel', 'navy')
@model
def i_firearrow(m): _arrow(m, 'irondk', 'yellow'); m.ico(.045, (0, 0, .28), 'ember', (1, 1, 1.6), glow=.85, jitter=.15)
@model
def i_bolt(m): _arrow(m, 'steel', 'green', 'wooddark', .22); m.push((.09, 0, 0)); _arrow(m, 'steel', 'green', 'wooddark', .22); m.pop()
@model
def i_woodshield(m): m.push((0, 0, 0), (90, 0, 0)); _shield(m, .36, 'red', 'cream', 'leather2'); m.pop(); return dict(ground=False)
@model
def i_ironshield(m): m.push((0, 0, 0), (90, 0, 0)); _shield(m, .38, 'navy', 'yellow', 'steel'); [m.box((.72, .04, .012), (0, 0, .025), 'steel', (0, 0, a)) for a in (45, 135)]; m.pop(); return dict(ground=False)
# clothes and charms
@model
def i_helm(m): m.ico(.21, (0, 0, .14), 'steel', (1, 1.08, 1)); m.box((.6, .6, .3), (0, 0, -.13), 'steel') if False else None; ring(m, .212, .1, .02, 'gold', 20); m.box((.045, .03, .2), (0, -.225, .05), 'gold', bevel=.008); m.box((.04, .44, .03), (0, 0, .34), 'gold', bevel=.01); [m.box((.03, .16, .17), (s * .2, .02, -.0), 'steel', bevel=.01) for s in (-1, 1)]
@model
def i_polarhat(m): m.mat = 'fur'; m.cyl(.23, .23, .15, (0, 0, 0), 'white', seg=13); m.ico(.19, (0, 0, .2), 'snow', (1, 1, .8)); [m.box((.09, .17, .24), (s * .22, .02, -.05), 'white', bevel=.035) for s in (-1, 1)]; m.mat = None
def _coat(m, c, trim, belt, fur=None, L=.56):
    if fur: m.mat = fur
    m.box((.44, .22, L), (0, 0, L / 2 + .01), c, bevel=.04, taper=(.9, .9)); [m.box((.14, .17, .42), (s * .31, 0, L - .2), c, (0, s * -18, 0), bevel=.035) for s in (-1, 1)]; m.mat = None; trim and [m.box((.5, .27, .09), (0, 0, .05), trim, bevel=.03), m.cyl(.15, .13, .09, (0, 0, L - .01), trim, seg=11)] + [m.box((.17, .2, .07), (s * .375, 0, L - .4), trim, (0, s * -18, 0), bevel=.02) for s in (-1, 1)]; belt and m.box((.46, .24, .05), (0, 0, .26), belt)
@model
def i_armor(m): _coat(m, 'leather2', None, 'red'); [m.ico(.016, (-.16 + .08 * i, -.115, .36 + .08 * j), 'steel') for i in range(5) for j in range(2)]; [m.box((.18, .2, .06), (s * .22, 0, .54), 'leather', (0, s * -16, 0), bevel=.02) for s in (-1, 1)]
@model
def i_sealcoat(m): _coat(m, 'stonedk', 'stone3', 'rope'); [m.ico(.03, (S(i * 2.4) * .15, -.112, .18 + .05 * i), 'stone3', (1, .2, 1)) for i in range(7)]
@model
def i_polarcoat(m): _coat(m, 'white', 'snow', 'navy', 'fur', .62); m.box((.06, .02, .06), (0, -.13, .27), 'gold')
@model
def i_sealboots(m): [(m.box((.14, .3, .1), (s * .12, -.05, .05), 'stonedk', bevel=.03), m.cyl(.075, .09, .28, (s * .12, .04, .08), 'stonedk', seg=10), m.cyl(.1, .1, .06, (s * .12, .04, .34), 'white', seg=10, mat='fur'), m.cyl(.093, .093, .025, (s * .12, .04, .2), 'blue', seg=10)) for s in (-1, 1)]
def _cord(m): [m.rod((S(a) * .2, 0, .26 + Co(a) * .2), (S(a + .35) * .2, 0, .26 + Co(a + .35) * .2), .013, 'leather', seg=6) for a in [i * .35 - 2.8 for i in range(16)]]
@model
def i_wolfcharm(m): _cord(m); [m.extrude([(-.028, .02), (.028, .02), (.01, -.13)], .03, (x, -.01, .07 + abs(x) * .3), 'bone') for x in (-.09, 0, .09)]
@model
def i_ambercharm(m): _cord(m); m.ico(.08, (0, -.02, .03), 'cloud', (.85, .5, 1.2), glow=.45); m.cyl(.03, .03, .03, (0, -.02, .1), 'gold', seg=9)
@model
def i_bearcharm(m): _cord(m); [m.extrude([(-.03, .02), (.03, .02), (.035, -.08), (-.02, -.17), (0, -.06)], .034, (x, -.01, .08 + abs(x) * .35), 'black') for x in (-.14, -.05, .05, .14)]; m.ico(.03, (0, -.03, .09), 'cloud', glow=.4)
@model
def i_tuskcharm(m): _cord(m); [m.rod(a, b, r, 'bone', r2=r * .7) for a, b, r in (((-.03, -.01, .08), (0, -.01, -.02), .035), ((0, -.01, -.02), (.06, -.01, -.1), .025))]; [m.box((.05, .01, .008), (-.02 + .01 * i, -.045, .05 - .03 * i), 'navy') for i in range(3)]
# food
@model
def i_rosehip(m): [m.ico(.06, (S(i * 2.4) * .11, Co(i * 2.4) * .11, .06 + .07 * (i < 3)), 'red', (.85, .85, 1.3), vary=.15) for i in range(8)]; m.ico(.07, (.17, .1, .14), 'green', (1.6, .7, .15), (0, -20, 30))
@model
def i_sausage(m): [[m.rod((-.24 + .12 * i, .1 * k + .02 * S(i * 1.6), .07 + .05 * k + .02 * S(i)), (-.12 + .12 * i, .1 * k + .02 * S((i + 1) * 1.6), .07 + .05 * k + .02 * S(i + 1)), .055, 'cooked', seg=10) for i in range(4)] for k in (-1, 0, 1)]
@model
def i_broth(m): _bowl(m, 'bread', ['green', 'cream', 'green']); m.rod((.02, 0, .16), (.2, .06, .32), .02, 'bone'); m.ico(.035, (.21, .06, .33), 'bone')
@model
def i_sealstew(m): _bowl(m, 'red2', ['cooked', 'meat', 'cloud', 'cooked', 'berry', 'green', 'cooked'])
@model
def i_gravlaks(m): m.box((.5, .3, .03), (0, 0, .015), 'wood3', bevel=.01); [m.box((.13, .22, .018), (-.14 + .09 * i, 0, .05 + .01 * i), 'meat2', (0, -16, 4), bevel=.006) for i in range(4)]; [m.ico(.015, (-.15 + .06 * i, .05 * S(i * 3), .1), 'green') for i in range(7)]; m.ico(.05, (.19, .08, .05), 'yellow', (1, 1, .4))
@model
def i_lefse(m): [m.cyl(.21 - .01 * i, .21 - .01 * i, .015, (0, 0, .01 + .02 * i), 'cream', seg=16, mat='plain') for i in range(3)]; [m.push((.0, .02 - .11 * i, .09), (0, 0, 8 * i)) and (m.cyl(.045, .045, .34, (-.17, 0, 0), 'bread', (0, 90, 0), seg=10), m.pop()) for i in range(2)]
@model
def i_jam(m): m.cyl(.13, .13, .22, (0, 0, 0), 'berry', seg=14, mat='plain'); m.cyl(.14, .14, .04, (0, 0, .22), 'cream', seg=14); m.cyl(.15, .1, .04, (0, 0, .25), 'red', seg=14, mat='weave'); m.box((.14, .02, .1), (0, -.125, .11), 'white')
@model
def i_waffle(m):
    for k in range(3):
        a = k * 2.09; m.push((S(a) * .1, Co(a) * .1, .05 + .025 * k), (0, 0, -math.degrees(a))); m.extrude([(0, -.1), (.12, 0), (.11, .1), (.05, .12), (0, .07), (-.05, .12), (-.11, .1), (-.12, 0)], .035, (0, 0, 0), 'bread', (-90, 0, 0)); [m.box((.18, .008, .01), (0, -.06 + .045 * i, .022), 'cheese') for i in range(4)]; m.pop()
    m.cyl(.24, .22, .02, (0, 0, 0), 'white', seg=16); [m.ico(.035, (S(i * 2) * .05, Co(i * 2) * .05, .16), 'cloud', jitter=.1) for i in range(5)]; m.ico(.06, (.02, -.02, .13), 'cream', (1, 1, .6))
@model
def i_mulled(m): _mug(m, 'leather', 'berry'); m.rod((.03, .02, .2), (.1, .06, .34), .012, 'cooked'); m.ico(.04, (-.04, .02, .22), 'cloud', (1, 1, .3))
@model
def i_hiptea(m): _mug(m, 'green', 'red')
@model
def i_meatpie(m): m.cyl(.2, .26, .1, (0, 0, 0), 'iron', seg=18); m.cyl(.25, .2, .06, (0, 0, .1), 'bread', seg=18); [m.ico(.035, (Co(i * PI / 9) * .24, S(i * PI / 9) * .24, .11), 'bread') for i in range(18)]; [m.box((.02, .14, .01), (.0, .0, .165), 'cooked', (0, 0, a)) for a in (0, 60, 120)]
@model
def i_bun(m): [([m.rod((S(a) * .09 * (1 - a / 14), Co(a) * .09 * (1 - a / 14), .03 + a * .006), (S(a + .6) * .09 * (1 - (a + .6) / 14), Co(a + .6) * .09 * (1 - (a + .6) / 14), .03 + (a + .6) * .006), .032, 'bread', seg=7) for a in [i * .6 for i in range(16)]], None) for _ in (m.push((-.12, 0, 0)),)]; m.pop(); m.push((.12, .04, 0)); [m.rod((S(a) * .09 * (1 - a / 14), Co(a) * .09 * (1 - a / 14), .03 + a * .006), (S(a + .6) * .09 * (1 - (a + .6) / 14), Co(a + .6) * .09 * (1 - (a + .6) / 14), .03 + (a + .6) * .006), .032, 'cheese', seg=7) for a in [i * .6 for i in range(16)]]; m.pop(); [m.ico(.01, (-.2 + .03 * i, .05 * S(i * 2), .13), 'white') for i in range(13)]
def _birdy(m, c, c2): m.ico(.16, (0, 0, .13), c, (1.25, .95, .8)); [(m.rod((s * .06 + .1, s * .08, .13), (.3, s * .08, .2), .045, c, r2=.018), m.ico(.026, (.31, s * .08, .205), c2)) for s in (-1, 1)]; [m.ico(.07, (-.03, s * .13, .15), c, (1.4, .5, .8)) for s in (-1, 1)]
@model
def i_bird(m): _birdy(m, 'meat2', 'bone')
@model
def i_birdroast(m): m.cyl(.3, .26, .025, (0, 0, 0), 'wood3', seg=16); m.push((0, 0, .02)); _birdy(m, 'cooked', 'bone'); m.pop(); [m.ico(.03, (-.2 + .05 * i, -.2, .04), 'berry') for i in range(4)]
@model
def i_bandage(m): m.cyl(.13, .13, .15, (0, -.0, .0), 'white', seg=16, mat='weave'); m.cyl(.05, .05, .152, (0, 0, .0), 'cream', seg=10); m.box((.3, .14, .012), (.16, -.12, .01), 'white', (0, 0, 12), mat='weave'); m.box((.05, .012, .1), (0, -.13, .075), 'red'); m.box((.1, .012, .04), (0, -.131, .075), 'red')
@model
def i_salve(m): m.cyl(.15, .16, .1, (0, 0, 0), 'wood3', seg=16); m.cyl(.13, .12, .03, (0, 0, .09), 'furdk', seg=14, mat='plain'); m.push((.2, .02, .03), (0, 60, 0)); m.cyl(.165, .165, .03, (0, 0, 0), 'wood', seg=16); m.pop()
@model
def i_balm(m): m.cyl(.1, .11, .16, (0, 0, 0), 'green', seg=13, mat='paint'); m.cyl(.06, .06, .05, (0, 0, .16), 'wood3', seg=10); [m.card(0, (.02, -.06, .1), (S(a) * .8, -.3, Co(a)), .24, up=(0, -1, 0), droop=0, rows=2) for a in (-.6, 0, .6)]

@model
def i_compass(m):
    """brass pocket compass, lid open"""
    m.cyl(.2, .2, .06, (0, 0, .03), 'gold', seg=28); m.cyl(.172, .172, .012, (0, 0, .064), 'cream', seg=28); [m.rod((S(i * PI / 12) * .186, Co(i * PI / 12) * .186, .07), (S((i + 1) * PI / 12) * .186, Co((i + 1) * PI / 12) * .186, .07), .014, 'gold', seg=6) for i in range(24)]
    for i in range(8): a = i * PI / 4; m.box((.008 if i % 2 else .012, .03 if i % 2 else .045, .004), (S(a) * .14, Co(a) * .14, .072), 'leather2', (0, 0, -math.degrees(a)))
    m.extrude([(-.022, 0), (0, .125), (.022, 0)], .012, (0, 0, .084), 'red', (0, 0, -24)); m.extrude([(-.022, 0), (.022, 0), (0, -.125)], .012, (0, 0, .084), 'steel', (0, 0, -24)); m.cyl(.018, .018, .02, (0, 0, .086), 'gold', seg=12)
    m.push((0, .2, .05), (-68, 0, 0)); m.cyl(.2, .2, .022, (0, .2, 0), 'gold', seg=28); m.cyl(.15, .15, .026, (0, .2, .0), 'rust', seg=28); m.pop(); m.cyl(.03, .03, .03, (0, -.225, .03), 'gold', (90, 0, 0), seg=12)
    return dict(ground=False)
