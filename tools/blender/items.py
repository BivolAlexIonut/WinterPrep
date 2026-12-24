"""Inventory items and hand tools. Tools: grip at origin, business end up +Z."""
import math
from lib import *

def _haft(m, l=.62, c='wood3', r=.022): m.rod((0, 0, -.12), (0, 0, l), r, c, seg=6)
def _bind(m, z, c='rope'): m.cyl(.034, .034, .08, (0, 0, z), c, seg=6)
@model
def i_stoneaxe(m): _haft(m); m.extrude([(-.05, -.05), (.2, -.12), (.25, 0), (.2, .12), (-.05, .06)], .06, (0, 0, .56), 'stone3'); _bind(m, .5); _bind(m, .58, 'leather')
@model
def i_ironaxe(m): _haft(m, .7, 'red'); m.extrude([(-.06, -.05), (.05, -.05), (.18, -.15), (.24, -.02), (.2, .12), (.05, .05), (-.06, .06)], .045, (0, 0, .62), 'steel'); m.extrude([(.16, -.13), (.18, -.15), (.24, -.02), (.2, .12), (.18, .1), (.2, -.01)], .048, (0, 0, .62), 'white')
@model
def i_pick(m): _haft(m, .66); m.extrude([(-.36, -.08), (-.1, .06), (.1, .06), (.36, -.08), (.12, .13), (-.12, .13)], .06, (0, 0, .6), 'stone3'); _bind(m, .58)
@model
def i_ironpick(m): _haft(m, .7, 'red'); m.extrude([(-.4, -.1), (-.1, .06), (.1, .06), (.4, -.1), (.12, .14), (-.12, .14)], .055, (0, 0, .62), 'steel')
@model
def i_knife(m): m.cyl(.026, .03, .16, (0, 0, -.08), 'leather', seg=7); m.box((.07, .03, .025), (0, 0, .09), 'gold'); m.extrude([(-.025, .1), (.03, .1), (.03, .3), (-.01, .4), (-.025, .34)], .014, color='steel')
@model
def i_hammer(m): _haft(m, .4); m.box((.2, .085, .09), (0, 0, .4), 'iron', bevel=.012); m.box((.05, .1, .1), (.09, 0, .4), 'steel', bevel=.01)
@model
def i_spear(m): m.rod((0, 0, -.7), (0, 0, .95), .02, 'wood3', seg=6); m.extrude([(-.045, 0), (0, -.04), (.045, 0), (0, .26)], .03, (0, 0, .93), 'stone3'); _bind(m, .86)
@model
def i_ironspear(m): m.rod((0, 0, -.75), (0, 0, 1.0), .022, 'wooddark', seg=6); m.extrude([(-.06, .05), (-.02, 0), (.02, 0), (.06, .05), (0, .36)], .025, (0, 0, .98), 'steel'); _bind(m, .92, 'red')
@model
def i_bow(m):
    p = [(0, -.02, -.62), (0, .1, -.42), (0, .15, -.15), (0, .13, 0), (0, .15, .15), (0, .1, .42), (0, -.02, .62)]
    p = [(0, y - .13, z) for _, y, z in p]
    for i, (a, b) in enumerate(zip(p, p[1:])): m.rod(a, b, .02 if 0 < i < 5 else .014, 'wood2', seg=5)
    m.rod((0, .01, -.09), (0, .01, .09), .03, 'leather', seg=6); m.rod(p[0], p[-1], .005, 'cream', seg=3)
@model
def i_arrow(m):
    m.rod((0, 0, -.35), (0, 0, .35), .011, 'wood3', seg=5); m.cyl(.026, .001, .09, (0, 0, .34), 'stone3', seg=4)
    for a in (0, 120, 240): m.push((0, 0, -.27), (0, 0, a)); m.box((.05, .006, .12), (.03, 0, 0), 'red'); m.pop()
@model
def i_torch(m): m.rod((0, 0, -.12), (0, 0, .5), .025, 'bark2'); m.cyl(.04, .06, .16, (0, 0, .44), 'cream', seg=7); m.ico(.075, (0, 0, .63), 'flame2', (1, 1, 1.5), glow=.9, jitter=.15)
@model
def i_lantern(m): m.push((0, 0, -.42), scale=1.25); REG['lantern'](m); m.pop(); 
@model
def i_rod(m): m.rod((0, 0, -.15), (0, 0, 1.1), .018, 'wood3', r2=.008, seg=5); m.cyl(.045, .045, .05, (.0, -.06, .05), 'red', (0, 90, 0), seg=8); m.rod((0, 0, 1.1), (0, -.25, .62), .004, 'cream', seg=3); m.ico(.03, (0, -.25, .6), 'red')
@model
def i_skis(m):
    for s in (-1, 1): m.box((.09, 1.75, .025), (s * .1, 0, .02), 'red' if s > 0 else 'red2'); m.box((.09, .22, .025), (s * .1, -.96, .06), 'red', (-28, 0, 0), taper=(1, 1)); m.box((.1, .12, .05), (s * .1, .1, .045), 'leather'); m.box((.07, .3, .006), (s * .1, -.45, .035), 'white')
@model
def i_stick(m): m.rod((-.35, 0, .05), (.35, .05, .1), .03, 'bark2', r2=.02); m.rod((-.3, .12, .04), (.32, -.12, .06), .028, 'bark2', r2=.018); m.rod((.1, .03, .08), (.24, .17, .14), .013, 'bark2', r2=.006)
@model
def i_log(m): m.log((-.55, 0, .17), (.55, 0, .17), .17, 'bark', 9); m.rod((.1, -.05, .3), (.16, -.1, .42), .03, 'bark', cap='woodend')
@model
def i_firewood(m):
    for x, y, z, a in ((-.0, -.13, .07, 4), (0, .13, .07, -6), (0, 0, .21, 12)): m.push((x, y, z), (0, 0, a)); m.box((.6, .2, .14), color='woodend', taper=(1, .35), facecol=lambda f: 'bark' if f.normal.z < -.5 else None); m.pop()
@model
def i_plank(m):
    for i, a in enumerate((0, 5, -7)): m.box((1.0, .2, .05), (0, .03 * i, .03 + .055 * i), ['wood', 'wood3', 'plank'][i], (0, 0, a))
@model
def i_stone(m): m.ico(.22, (0, 0, .12), 'stone3', (1.2, .95, .75), jitter=.12); m.ico(.13, (.27, -.1, .07), 'stone', (1, 1, .7), jitter=.12)
@model
def i_fiber(m):
    for i in range(12): a = i * 2.4; r = .06 * math.sqrt(i / 12); m.rod((math.cos(a) * r * 2.2, math.sin(a) * r * 2.2, 0), (math.cos(a) * r * 2, math.sin(a) * r * 2, .6), .014, 'straw', r2=.007, seg=4, vary=.12)
    m.cyl(.09, .09, .07, (0, 0, .25), 'rope', seg=8)
@model
def i_bark(m): m.cyl(.1, .1, .42, (-.21, 0, .1), 'birch', (0, 90, 0), seg=9, cap='woodend'); m.cyl(.07, .07, .36, (-.2, .16, .07), 'birch', (0, 90, 12), seg=8, cap='woodend'); m.box((.12, .003, .02), (0, -.101, .12), 'birchmark'); m.cyl(.102, .102, .05, (0, 0, .1), 'rope', (0, 90, 0), seg=9)
@model
def i_resin(m): m.ico(.15, (0, 0, .12), 'yellow', (1, 1, .9), jitter=.1, glow=.25); m.ico(.09, (.17, -.06, .07), 'cloud', jitter=.1, glow=.25); m.ico(.07, (-.14, -.12, .05), 'yellow', jitter=.1, glow=.2)
@model
def i_ore(m): m.ico(.22, (0, 0, .15), 'stonedk', (1.1, 1, .85), jitter=.12); [m.ico(.075, (math.cos(i * 2.4) * .18, math.sin(i * 2.4) * .18, .15 + .06 * (i % 3)), 'ore', sub=0, jitter=.2) for i in range(7)]
@model
def i_coal(m): [m.ico(.13 - .01 * i, (math.cos(i * 2.4) * .06 * i, math.sin(i * 2.4) * .06 * i, .1 + (.12 if i == 0 else 0)), 'coal', jitter=.18, vary=.4) for i in range(5)]
@model
def i_iron(m):
    for x, y, z, a in ((-.0, -.11, .06, 0), (0, .11, .06, 0), (0, 0, .17, 14)): m.box((.44, .17, .11), (x, y, z), 'steel', (0, 0, a), taper=(.86, .7))
@model
def i_nails(m):
    for i in range(7): a = i * 51; m.push((.02 * i - .06, .02 * (i % 3), .03 + .018 * i), (0, 78, a)); m.rod((0, 0, -.13), (0, 0, .13), .014, 'iron', r2=.002, seg=4); m.cyl(.034, .034, .012, (0, 0, -.14), 'steel', seg=6); m.pop()
@model
def i_hide(m): m.cyl(.13, .13, .62, (-.31, 0, .13), 'hide', (0, 90, 0), seg=10, cap='cream'); m.box((.6, .3, .03), (0, -.18, .02), 'hide'); [m.cyl(.135, .135, .04, (x, 0, .13), 'rope', (0, 90, 0), seg=10) for x in (-.18, .14)]
@model
def i_pelt(m): m.push(scale=.42); REG['rug_hide'](m); m.pop(); 
@model
def i_antler(m):
    p = [(-.3, 0, .05), (-.05, 0, .16), (.15, 0, .36), (.16, 0, .62)]
    for a, b in zip(p, p[1:]): m.rod(a, b, .04, 'bone', r2=.03, seg=6)
    m.rod(p[1], (.08, -.05, .02), .025, 'bone', r2=.006); m.rod(p[2], (.4, 0, .44), .025, 'bone', r2=.006); m.rod(p[2], (-.05, 0, .5), .022, 'bone', r2=.006)
@model
def i_tallow(m): m.box((.34, .24, .16), (0, 0, .08), 'fat', bevel=.03); m.box((.18, .24, .13), (.02, 0, .22), 'cream', (0, 0, 12), bevel=.03)
@model
def i_cloth(m): [m.box((.5 - .02 * i, .36, .08), (0, 0, .05 + .085 * i), ['blue', 'cream', 'red'][i], (0, 0, 3 * i), bevel=.025) for i in range(3)]
@model
def i_rope(m):
    for k in range(3):
        for i in range(12):
            a, b = i * math.pi / 6, (i + 1) * math.pi / 6; r = .2; m.rod((math.cos(a) * r, math.sin(a) * r, .04 + .055 * k), (math.cos(b) * r, math.sin(b) * r, .04 + .055 * k), .032, 'rope', seg=5, vary=.12)
    m.rod((.2, 0, .1), (.34, -.16, .03), .03, 'rope')
@model
def i_troll(m): m.ico(.2, (-.06, 0, .3), 'red', (1, .8, 1), jitter=.05, glow=.5); m.ico(.2, (.1, 0, .3), 'red', (1, .8, 1), jitter=.05, glow=.5); m.cyl(.03, .2, .28, (.02, 0, .02), 'red2', seg=7, glow=.4); m.ico(.1, (.16, -.12, .36), 'stone')
def _steak(m, c, c2): m.extrude([(-.26, -.1), (-.05, -.17), (.2, -.12), (.28, .03), (.14, .15), (-.1, .12), (-.24, .06)], .09, (0, 0, .06), c, (-90, 0, 0)); m.extrude([(-.12, -.06), (.08, -.08), (.14, .02), (0, .06), (-.12, .03)], .1, (0, 0, .061), c2, (-90, 0, 0)); m.cyl(.035, .035, .11, (.17, .06, .01), 'bone', seg=7)
@model
def i_meat(m): _steak(m, 'meat', 'meat2')
@model
def i_cmeat(m): _steak(m, 'cooked', 'leather')
@model
def i_dmeat(m): [m.box((.42, .09, .03), (0, -.12 + .12 * i, .03 + .02 * i), 'red2', (0, 6 * i, 8 * i - 8)) for i in range(3)]
def _fish(m, c, c2, e='black'):
    m.extrude([(-.3, 0), (-.2, -.08), (0, -.11), (.18, -.05), (.28, -.1), (.34, -.12), (.3, 0), (.34, .12), (.28, .1), (.18, .05), (0, .1), (-.2, .07)], .1, (0, 0, .12), c); m.extrude([(-.26, -.02), (-.18, -.07), (0, -.1), (.16, -.04), (0, -.03)], .108, (0, 0, .12), c2); m.extrude([(-.08, .09), (.08, .07), (.04, .17)], .02, (0, 0, .12), c)
    for s in (-1, 1): m.ico(.018, (-.22, s * .052, .135), e, sub=0)
    return dict(ground=True)
@model
def i_fish(m): return _fish(m, 'fish', 'fish2')
@model
def i_cfish(m): return _fish(m, 'leather', 'bread', 'white')
@model
def i_dfish(m): m.push((0, 0, .06), (0, 90, 0)); m.push((0, 0, .26), scale=1.2); REG['dry_fish'](m); m.pop(); m.pop()
@model
def i_lingon(m): [m.ico(.07, (math.cos(i * 2.4) * .045 * math.sqrt(i) * 1.4, math.sin(i * 2.4) * .045 * math.sqrt(i) * 1.4, .07 + (.08 if i < 4 else 0)), 'berry') for i in range(11)]; m.ico(.09, (.16, .12, .14), 'green', (1.6, .7, .15), (0, -20, 30))
@model
def i_cloud(m): [m.ico(.085, (math.cos(i * 2.4) * .06 * math.sqrt(i) * 1.4, math.sin(i * 2.4) * .06 * math.sqrt(i) * 1.4, .08 + (.09 if i < 3 else 0)), 'cloud', jitter=.12, vary=.15) for i in range(8)]; m.ico(.09, (.17, .12, .14), 'leaf', (1.6, .7, .15), (0, -20, 30))
@model
def i_chaga(m): m.ico(.2, (0, 0, .14), 'furdk', (1.1, 1, .8), jitter=.2); m.ico(.12, (-.1, -.12, .1), 'cloud', jitter=.2); m.ico(.1, (.16, .02, .1), 'black', jitter=.2)
def _bowl(m, c, bits=()): 
    m.cyl(.14, .24, .16, color='wood3', seg=10); m.cyl(.215, .16, .05, (0, 0, .135), c, seg=10)
    for i, b in enumerate(bits): m.ico(.045, (math.cos(i * 2.4) * .1, math.sin(i * 2.4) * .1, .19), b, sub=1, jitter=.1)
@model
def i_stew(m): _bowl(m, 'cooked', ['meat', 'cloud', 'green', 'meat', 'cream'])
@model
def i_fishsoup(m): _bowl(m, 'cream', ['cloud', 'white', 'green', 'white', 'cloud'])
@model
def i_porridge(m): _bowl(m, 'cream'); m.box((.08, .08, .035), (0, 0, .2), 'yellow'); [m.ico(.014, (math.cos(i) * .12, math.sin(i) * .12, .19), 'cooked', sub=0) for i in range(9)]
def _mug(m, c, liquid): 
    m.cyl(.11, .12, .22, color=c, seg=10); m.cyl(.1, .1, .01, (0, 0, .217), liquid, seg=10); m.rod((.11, 0, .17), (.19, 0, .15), .018, c); m.rod((.19, 0, .15), (.19, 0, .07), .018, c); m.rod((.19, 0, .07), (.11, 0, .05), .018, c); m.cyl(.124, .124, .02, (0, 0, .19), 'irondk', seg=10)
@model
def i_water(m): _mug(m, 'cream', 'ice')
@model
def i_tea(m): _mug(m, 'red', 'berry'); 
@model
def i_chagatea(m): _mug(m, 'blue', 'cooked')
@model
def i_coffee(m): _mug(m, 'navy', 'coal')
@model
def i_beans(m): m.cyl(.15, .17, .26, color='rope', seg=8); m.cyl(.17, .08, .1, (0, 0, .26), 'rope', seg=8); m.cyl(.09, .09, .03, (0, 0, .32), 'red', seg=7); [m.ico(.035, (.2 + .05 * i, -.12 - .03 * (i % 2), .03), 'cooked', (1.3, 1, .8), sub=1) for i in range(3)]
@model
def i_flour(m): m.box((.34, .24, .4), (0, 0, .2), 'cream', bevel=.05); m.cyl(.1, .16, .1, (0, 0, .4), 'cream', seg=8); m.cyl(.1, .1, .03, (0, 0, .4), 'rope', seg=8); m.extrude([(-.05, 0), (0, -.06), (.05, 0), (0, .06)], .25, (0, 0, .2), 'yellow')
@model
def i_bread(m): m.cyl(.24, .23, .05, color='bread', seg=11); m.cyl(.23, .21, .045, (.03, .02, .05), 'bread', seg=11); m.cyl(.045, .045, .11, (.02, .01, 0), 'cooked', seg=7)
@model
def i_brunost(m): m.box((.4, .22, .2), (0, 0, .1), 'cheese', bevel=.015); m.box((.2, .225, .205), (.1, 0, .1), 'red'); m.box((.1, .23, .08), (.1, 0, .1), 'white'); m.box((.02, .2, .19), (-.27, 0, .1), 'cheese', (0, -12, 0))
@model
def i_tin(m): m.cyl(.14, .14, .2, color='steel', seg=12); m.cyl(.143, .143, .13, (0, 0, .035), 'red', seg=12); m.box((.12, .02, .06), (0, -.143, .1), 'yellow')
@model
def i_page(m): m.box((.34, .44, .012), (0, 0, .012), 'cream', (0, 0, 8)); m.box((.34, .44, .012), (.02, .02, .03), 'white', (0, 0, -5)); [m.box((.24 - .05 * (i % 3), .018, .006), (.0, .14 - .055 * i, .038), 'navy', (0, 0, -5)) for i in range(6)]
# clothing
@model
def i_woolhat(m): m.cyl(.2, .2, .1, color='white', seg=11); m.cyl(.19, .1, .19, (0, 0, .1), 'red', seg=11); m.ico(.075, (0, 0, .33), 'white', jitter=.1); [m.box((.05, .02, .05), (math.cos(a) * .2, math.sin(a) * .2, .05), 'red', (0, 45, math.degrees(a) + 90)) for a in [i * math.pi / 4 for i in range(8)]]
@model
def i_furhat(m): m.cyl(.22, .22, .14, color='furlt', seg=11); m.cyl(.19, .13, .14, (0, 0, .13), 'leather', seg=11); [m.box((.08, .16, .22), (s * .22, .02, -.04), 'furlt', bevel=.03) for s in (-1, 1)]
@model
def i_sweater(m):
    m.box((.42, .2, .46), (0, 0, .28), 'navy', bevel=.04); m.box((.44, .21, .13), (0, 0, .44), 'white', bevel=.03); m.cyl(.09, .09, .06, (0, 0, .5), 'red', seg=9)
    for s in (-1, 1): m.box((.13, .15, .42), (s * .3, 0, .3), 'navy', (0, s * -18, 0), bevel=.035); m.box((.14, .16, .06), (s * .37, 0, .1), 'red', (0, s * -18, 0), bevel=.02)
    [m.box((.04, .01, .04), (-.15 + .075 * i, -.108, .44), 'red', (0, 45, 0)) for i in range(5)]
@model
def i_hidecoat(m):
    m.box((.44, .22, .58), (0, 0, .3), 'hide', bevel=.04, taper=(.9, .9)); m.box((.5, .28, .1), (0, 0, .05), 'furlt', bevel=.03); m.cyl(.15, .13, .1, (0, 0, .57), 'furlt', seg=9); m.box((.46, .24, .06), (0, 0, .28), 'red')
    for s in (-1, 1): m.box((.14, .17, .44), (s * .31, 0, .36), 'hide', (0, s * -18, 0), bevel=.035); m.box((.17, .2, .07), (s * .38, 0, .15), 'furlt', (0, s * -18, 0), bevel=.02)
@model
def i_bearcloak(m): m.extrude([(-.36, 0), (.36, 0), (.24, .56), (.12, .66), (-.12, .66), (-.24, .56)], .22, color='furdk'); m.ico(.17, (0, 0, .66), 'furdk', (1.4, 1.1, .7), jitter=.12); m.box((.16, .04, .05), (0, -.13, .58), 'gold')
def _mitt(m, c, c2):
    for s in (-1, 1): m.box((.15, .09, .2), (s * .13, 0, .24), c, bevel=.035); m.box((.05, .07, .1), (s * .23, 0, .2), c, (0, s * 25, 0), bevel=.02); m.cyl(.085, .075, .13, (s * .13, 0, .02), c2, seg=8)
@model
def i_mittens(m): _mitt(m, 'white', 'red'); [m.box((.07, .01, .07), (s * .13, -.047, .24), 'red', (0, 45, 0)) for s in (-1, 1)]
@model
def i_furmitts(m): _mitt(m, 'leather', 'furlt')
@model
def i_hideboots(m):
    for s in (-1, 1): m.box((.14, .3, .1), (s * .12, -.05, .05), 'leather', bevel=.03); m.cyl(.075, .09, .26, (s * .12, .04, .08), 'hide', seg=8); m.cyl(.1, .1, .07, (s * .12, .04, .32), 'furlt', seg=8); m.cyl(.093, .093, .03, (s * .12, .04, .22), 'red', seg=8); m.ico(.04, (s * .12, -.2, .1), 'leather')
