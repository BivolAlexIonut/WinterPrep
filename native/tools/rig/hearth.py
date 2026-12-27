"""What stands over a fire, what lies on it from raw to charcoal, chests whose lids open, and a few new tools."""
import math
from lib import *
from items import _haft, _bind, _bowl
from stuff import blade, grip, _coat, _cord
from homes import ring, _plaque
S, Co, PI = math.sin, math.cos, math.pi; NG = dict(ground=False)
# ---------------------------------------------------------------- food by how far it is done: raw, pale, golden, dark, burnt. One half each; the other half is the same piece turned round
MEAT = [('b8433c', 'e8b9a6'), ('b5795a', 'e0bd98'), ('9a4f22', 'd99a4c'), ('4f2a17', '7a4a26'), ('17120f', '241c18')]
FISH = [('7f97a6', 'c9d6da'), ('b9b7a4', 'dcd6bf'), ('c98a3c', 'eebf6c'), ('6e4420', '93622f'), ('181310', '262019')]
BIRD = [('e6b7a0', 'f1d3c0'), ('e3bd90', 'efd6ae'), ('bf6f28', 'e6a550'), ('5e3216', '824d22'), ('17120f', '241b16')]
DOUGH = [('efe2c4', 'f6eedb'), ('ecd9ae', 'f3e6c6'), ('d9a04e', 'edc684'), ('7c4c22', '9c6a34'), ('1b1511', '2a211a')]
def steak(m, i):
    a, b = MEAT[i]; k = 1 - .035 * i; m.extrude([(-.15 * k, -.13), (-.02, -.17), (.13 * k, -.12), (.165 * k, .02), (.1 * k, .14), (-.06, .165), (-.165 * k, .05)], .055, (0, -.028, 0), a, bevel=.018, mat='leather')
    m.extrude([(-.15 * k, -.13), (-.02, -.17), (.0, -.145), (-.125 * k, -.105), (-.135 * k, .04), (-.05, .14), (-.06, .165), (-.165 * k, .05)], .06, (0, -.03, 0), b, bevel=.012, mat='leather')
    if 1 < i < 4: [m.box((.26 - .02 * abs(q), .012, .017), (.004, -.058, .07 * q), '3a1c0e', (0, 24, 0), bevel=.003) for q in (-1, 0, 1)]
    if i == 4: [m.ico(.03, (S(q * 2.4) * .09, -.05, Co(q * 2.4) * .09), '0c0a09', (1, .5, 1), jitter=.2, mat='stone') for q in range(6)]
    return NG
def cod(m, i):
    a, b = FISH[i]; m.extrude([(0, -.26), (.07, -.17), (.09, 0), (.045, .16), (.095, .26), (0, .22), (-.095, .26), (-.045, .16), (-.09, 0), (-.07, -.17)], .045, (0, -.023, 0), a, bevel=.016, mat='leather'); m.extrude([(0, -.23), (.045, -.16), (.055, 0), (.02, .14), (-.02, .14), (-.055, 0), (-.045, -.16)], .05, (0, -.026, 0), b, bevel=.012, mat='leather')
    m.ico(.012, (.03, -.052, -.19), 'white' if i else 'black', sub=0)
    if 1 < i < 4: [m.box((.12, .01, .013), (0, -.054, -.08 + .08 * q), '4a2810', (0, 20, 0), bevel=.002) for q in range(3)]
    return NG
def fowl(m, i):
    a, b = BIRD[i]; m.ico(.135, (0, -.03, 0), a, (1, .62, 1.25), sub=2, jitter=.015, mat='leather'); [m.ico(.06, (s * .11, -.05, .08), b, (.75, .7, 1.3), jitter=.02, mat='leather') for s in (-1, 1)]; [m.rod((s * .12, -.05, .13), (s * .135, -.06, .23), .015, 'bone' if i < 4 else '1b1512', seg=5) for s in (-1, 1)]; return NG
def flat(m, i):
    a, b = DOUGH[i]; m.ico(.165, (0, -.006, 0), a, (1, .13, 1), sub=2, jitter=.02, mat='skin'); [m.ico(.028, (S(q * 2.4) * .035 * math.sqrt(q) * 1.3, -.022, Co(q * 2.4) * .035 * math.sqrt(q) * 1.3), b if q % 2 else a, (1, .35, 1), jitter=.05, mat='skin') for q in range(9)]; return NG
for n, f in (('meat', steak), ('fish', cod), ('bird', fowl), ('flat', flat)):
    for i in range(5): REG[f'ck_{n}{i}'] = lambda m, f=f, i=i: f(m, i)
@model
def ck_stick(m): # a green stick, sharpened, leaning over the flames: the food sits at the origin
    m.rod((0, 0, .3), (0, 0, -.86), .013, 'wood2', r2=.019, seg=7, rough=.05, mat='bark'); m.rod((0, 0, .3), (0, 0, .42), .013, 'wood3', r2=.002, seg=6); m.rod((0, 0, -.3), (.05, .03, -.38), .008, 'wood2', seg=5, mat='bark'); return NG
@model
def ck_pan(m): m.cyl(.2, .23, .045, (0, 0, 0), 'irondk', seg=18, mat='metal'); ring(m, .228, .045, .009, 'iron', 18); m.rod((0, -.22, .035), (0, -.62, .1), .014, 'irondk', seg=7, mat='metal'); m.cyl(.205, .205, .004, (0, 0, .032), '141210', seg=18, mat='metal'); ring(m, .02, 0, .006, 'iron', 8) if False else None; return NG
@model
def ck_slab(m): m.ico(.25, (0, 0, -.01), 'stonedk', (1.1, .9, .16), jitter=.03, mat='stone'); return NG
@model
def ck_pot(m):
    m.cyl(.15, .215, .1, (0, 0, 0), 'irondk', seg=18, mat='metal'); m.cyl(.215, .205, .15, (0, 0, .1), 'irondk', seg=18, mat='metal'); ring(m, .21, .25, .014, 'iron', 18); [m.ico(.022, (s * .215, 0, .22), 'iron', mat='metal') for s in (-1, 1)]
    p = [(.215 * Co(a), 0, .22 + .27 * S(a)) for a in [i * PI / 8 for i in range(9)]]; [m.rod(a, b, .009, 'iron', seg=6, mat='metal') for a, b in zip(p, p[1:])]; return NG
@model
def ck_tripod(m):
    for i in range(3): a = i * 2 * PI / 3 + .5; m.rod((Co(a) * .78, S(a) * .78, -.02), (-Co(a) * .05, -S(a) * .05, 1.52), .02, 'wood2', r2=.015, seg=6, mat='bark')
    m.rod((0, 0, 1.42), (0, 0, .94), .006, 'iron', seg=5, mat='metal'); _bind(m, 1.42, 'rope', .05) if False else [ring(m, .045, 1.4 + .025 * i, .01, 'rope', 8) for i in range(3)]; return NG
LIQ = dict(water='7fb2c9', tea='a8323a', stew='8a4a24', soup='e2d3ae', dark='3a2216', cream='efe6cf')
for n, c in LIQ.items():
    def f(m, n=n, c=c):
        m.cyl(.196, .196, .01, (0, 0, 0), c, seg=18, mat='metal' if n in ('water', 'tea', 'dark') else 'skin')
        if n == 'stew': [m.ico(.032, (S(i * 2.4) * .05 * math.sqrt(i), Co(i * 2.4) * .05 * math.sqrt(i), .012), ['cooked', 'cloud', 'green', 'leather2'][i % 4], (1.2, 1, .6), jitter=.1) for i in range(10)]
        if n == 'soup': [m.ico(.03, (S(i * 2.4) * .055 * math.sqrt(i), Co(i * 2.4) * .055 * math.sqrt(i), .012), ['white', 'green', 'cloud'][i % 3], (1.4, 1, .5), jitter=.08) for i in range(8)]
        return NG
    REG['ck_liq_' + n] = f
@model
def ck_ladle(m): m.rod((0, -.12, -.02), (0, -.02, .46), .012, 'wood3', seg=6); m.ico(.05, (0, -.12, -.03), 'wood2', (1, 1.1, .6), mat='wood'); return NG
# ---------------------------------------------------------------- chests: body, lid with its hinge at the origin, and both together
def parts(name, body, lid, at):
    def whole(m): body(m); m.push(at); lid(m); m.pop()
    REG[name] = whole; REG[name + '_b'] = lambda m: (body(m), NG)[1]; REG[name + '_l'] = lambda m: (lid(m), NG)[1]
def inside(m, w, d, z): m.box((w, d, .012), (0, 0, z), '1d140e', mat='wood')
def rose(m, x, y, z, s=1): [m.ico(.035 * s, (x + Co(a) * .07 * s, y, z + S(a) * .07 * s), 'red' if i % 2 else 'cream', (1, .3, 1), sub=0) for i, a in enumerate([k * PI / 3 for k in range(6)])]; m.ico(.035 * s, (x, y - .003, z), 'yellow', (1, .3, 1), sub=0)
def painted_b(m):
    m.box((1.0, .58, .42), (0, 0, .25), 'blue', bevel=.02); inside(m, .92, .5, .457); [m.box((.07, .61, .45), (x, 0, .25), 'irondk', mat='metal') for x in (-.46, 0, .46)]; [rose(m, x, -.292, .25) for x in (-.24, .24)]; m.box((.13, .04, .1), (0, -.305, .4), 'gold', bevel=.008, mat='metal')
def painted_l(m): m.cyl(.29, .29, 1.02, (-.51, -.29, 0), 'blue', (0, 90, 0), seg=16); [m.cyl(.305, .305, .07, (x - .035, -.29, 0), 'irondk', (0, 90, 0), seg=16, mat='metal') for x in (-.46, 0, .46)]; m.box((.1, .05, .1), (0, -.6, .02), 'gold', bevel=.01, mat='metal')
parts('chest', painted_b, painted_l, (0, .29, .46)) if False else None
REG['chest_b'] = lambda m: (painted_b(m), NG)[1]; REG['chest_l'] = lambda m: (painted_l(m), NG)[1]
def sea_b(m):
    m.extrude([(-.54, 0), (.54, 0), (.47, .42), (-.47, .42)], .56, (0, 0, .04), 'green', bevel=.018, mat='paint'); inside(m, .86, .48, .462); [m.box((1.12, .6, .05), (0, 0, z), 'wooddark', bevel=.012) for z in (.04,)]
    for s in (-1, 1): [m.rod((s * .52, y, .3), (s * .6, y * .8, .24), .016, 'rope', seg=6) for y in (-.12, .12)]; m.rod((s * .6, -.1, .24), (s * .6, .1, .24), .02, 'rope', seg=7); [m.box((.09, .06, .09), (s * .49, y, .08), 'gold', bevel=.012, mat='metal') for y in (-.28, .28)]
    # an anchor, painted by somebody with time on their hands
    m.rod((0, -.288, .13), (0, -.288, .33), .013, 'cream', seg=6); m.rod((-.055, -.288, .29), (.055, -.288, .29), .011, 'cream', seg=6); ring_ = [(S(a) * .085, -.288, .2 - Co(a) * .075) for a in [i * .35 - 1.05 for i in range(7)]]; [m.rod(a, b, .012, 'cream', seg=5) for a, b in zip(ring_, ring_[1:])]; m.ico(.022, (0, -.288, .345), 'cream', (1, .5, 1))
def sea_l(m): m.box((1.0, .62, .09), (0, -.3, .04), 'green', bevel=.025, mat='paint'); [m.box((.05, .635, .1), (x, -.3, .043), 'gold', bevel=.008, mat='metal') for x in (-.4, .4)]; m.box((.1, .04, .13), (0, -.615, -.01), 'gold', bevel=.01, mat='metal')
parts('seachest', sea_b, sea_l, (0, .3, .47))
def iron_b(m):
    m.box((1.16, .7, .5), (0, 0, .29), 'wooddark', bevel=.02); inside(m, 1.06, .6, .545)
    for x in (-.55, -.19, .19, .55): m.box((.09, .735, .53), (x, 0, .29), 'iron', bevel=.012, mat='metal'); [m.ico(.02, (x, -.372, z), 'steel', (1, .5, 1), mat='metal') for z in (.1, .22, .34, .46)]
    m.box((1.2, .74, .07), (0, 0, .06), 'iron', bevel=.012, mat='metal'); m.box((.24, .05, .22), (0, -.375, .42), 'irondk', bevel=.014, mat='metal'); m.ico(.026, (0, -.402, .43), 'black', (1, .4, 1)); m.box((.014, .012, .06), (0, -.402, .395), 'black'); [(m.rod((s * .6, -.1, .34), (s * .66, -.08, .27), .014, 'steel', mat='metal'), m.rod((s * .66, -.08, .27), (s * .66, .08, .27), .016, 'steel', mat='metal'), m.rod((s * .66, .08, .27), (s * .6, .1, .34), .014, 'steel', mat='metal')) for s in (-1, 1)]
def iron_l(m):
    m.box((1.16, .7, .1), (0, -.35, .05), 'wooddark', bevel=.03); m.box((1.0, .5, .08), (0, -.35, .13), 'wooddark', bevel=.035)
    for x in (-.55, -.19, .19, .55): m.box((.09, .735, .12), (x, -.35, .055), 'iron', bevel=.015, mat='metal'); m.box((.088, .52, .09), (x if abs(x) < .3 else x * .87, -.35, .14), 'iron', bevel=.015, mat='metal')
    m.box((.12, .05, .2), (0, -.72, -.02), 'steel', bevel=.014, mat='metal')
parts('ironchest', iron_b, iron_l, (0, .35, .55))
def knot(m, x, z, y, s, c='gold'): p = [(x + S(a) * .11 * s * (1.5 if False else 1.35), y, z + S(2 * a) * .06 * s) for a in [i * PI / 8 for i in range(17)]]; [m.rod(a, b, .011 * s, c, seg=5, mat='metal' if c == 'gold' else 'wood') for a, b in zip(p, p[1:])]
def dragon_b(m):
    m.extrude([(-.52, 0), (.52, 0), (.58, .44), (-.58, .44)], .6, (0, 0, .07), 'wood2', bevel=.02, mat='wood'); inside(m, .98, .5, .512); [m.box((1.14, .03, .035), (0, -.31, z), 'gold', bevel=.006, mat='metal') for z in (.13, .46)]; [knot(m, x, .3, -.312, 1.15) for x in (-.29, .29)]; m.ico(.05, (0, -.318, .3), 'berry', (1, .5, 1), sub=2, glow=.12, mat='metal'); ring_ = [m.rod((S(a) * .066, -.316, .3 + Co(a) * .066), (S(a + .53) * .066, -.316, .3 + Co(a + .53) * .066), .012, 'gold', seg=5, mat='metal') for a in [i * .5236 for i in range(12)]]
    for x in (-.45, .45): [m.box((.12, .12, .14), (x, y, .06), 'wooddark', bevel=.03) for y in (-.22, .22)]
def dragon_l(m):
    m.extrude([(-.58, 0), (.58, 0), (.52, .13), (.3, .2), (-.3, .2), (-.52, .13)], .62, (0, -.31, 0), 'wood2', bevel=.02, mat='wood'); m.box((1.0, .03, .03), (0, -.625, .03), 'gold', bevel=.006, mat='metal')
    for s in (-1, 1): # a dragon looks out from each end of the ridge
        p = [(s * .42, -.31, .17), (s * .56, -.31, .27), (s * .66, -.31, .4), (s * .78, -.31, .44)]; [m.rod(a, b, .055 - .008 * i, 'wooddark', r2=.047 - .008 * i, seg=9, mat='wood') for i, (a, b) in enumerate(zip(p, p[1:]))]; m.ico(.06, (s * .74, -.31, .45), 'wooddark', (1.3, .85, .9), mat='wood'); m.rod((s * .78, -.31, .44), (s * .9, -.31, .4), .032, 'wooddark', r2=.014, mat='wood'); [m.ico(.012, (s * .77, -.31 + q * .045, .475), 'gold', glow=.3) for q in (-1, 1)]; [m.rod((s * (.7 - .07 * i), -.31, .49 - .07 * i), (s * (.64 - .08 * i), -.31, .55 - .07 * i), .012, 'gold', r2=.003, seg=5, mat='metal') for i in range(3)]
    knot(m, 0, .1, -.625, 1.2)
parts('dragonchest', dragon_b, dragon_l, (0, .31, .52))
# ---------------------------------------------------------------- tools: grip at the origin, business end up
@model
def i_pan(m): m.rod((0, 0, -.12), (0, 0, .24), .015, 'irondk', seg=8, mat='metal'); ring(m, .018, -.14, .006, 'iron', 8); m.push((0, 0, .43), (90, 0, 0)); m.cyl(.17, .2, .05, (0, 0, -.02), 'irondk', seg=18, mat='metal'); ring(m, .2, .03, .009, 'iron', 18); m.pop(); _bind(m, .02, 'leather'); _bind(m, -.05, 'leather')
@model
def i_horn(m):
    p = [(.0, 0, -.13), (.03, 0, -.02), (.09, 0, .09), (.18, 0, .18), (.29, 0, .23), (.41, 0, .24)]; r = [.02, .03, .043, .058, .072, .085]; [m.rod(a, b, r[i], ['bone', 'cream', 'bone', '6b5844', '3c2f25'][i], r2=r[i + 1], seg=12, mat='skin') for i, (a, b) in enumerate(zip(p, p[1:]))]
    m.rod((-.012, 0, -.18), (0, 0, -.12), .013, 'gold', r2=.022, seg=9, mat='metal'); m.push((.41, 0, .24), (0, 86, 0)); m.cyl(.09, .092, .03, (0, 0, -.015), 'gold', seg=14, mat='metal'); m.cyl(.07, .07, .006, (0, 0, .014), '17120e', seg=14); m.pop(); m.push((.13, 0, .135), (0, 48, 0)); m.cyl(.054, .056, .025, (0, 0, 0), 'gold', seg=12, mat='metal'); m.pop(); q = [(.0, .02, -.08), (-.12, .03, .1), (-.02, .03, .3), (.2, .02, .36), (.34, .01, .3)]; [m.rod(a, b, .008, 'leather', seg=5) for a, b in zip(q, q[1:])]
@model
def i_iceaxe(m): m.rod((0, 0, -.3), (0, 0, .42), .019, 'wood3', seg=8); m.cyl(.02, .004, .09, (0, 0, -.36), 'steel', (180, 0, 0), seg=7, mat='metal'); m.extrude([(-.03, -.03), (.05, -.03), (.17, -.05), (.3, -.13), (.18, .0), (.05, .035), (-.03, .035)], .026, (0, 0, .43), 'steel', bevel=.007, mat='metal'); m.extrude([(-.02, -.025), (-.02, .03), (-.17, .03), (-.18, -.04)], .05, (0, 0, .43), 'steel', bevel=.007, mat='metal'); [m.box((.012, .028, .02), (.2 + .03 * i, 0, .345 - .02 * i), 'irondk', (0, 30, 0)) for i in range(3)]; [_bind(m, z, 'red') for z in (-.04, .03, .1)]; q = [(0, .02, -.2), (-.09, .03, -.3), (-.03, .03, -.42), (.05, .02, -.34), (0, .02, -.22)]; [m.rod(a, b, .008, 'red', seg=5, mat='weave') for a, b in zip(q, q[1:])]
@model
def i_whetstone(m): m.box((.4, .12, .07), (0, 0, .05), 'stone3', (0, 0, 14), bevel=.02, mat='stone'); m.box((.4, .115, .025), (0, 0, .092), 'stone', (0, 0, 14), bevel=.008, mat='stone'); m.push((0, 0, 0), (0, 0, 14)); m.box((.1, .135, .115), (-.13, 0, .055), 'leather', bevel=.012); m.ico(.012, (-.13, -.07, .08), 'gold'); m.pop()
@model
def i_quiver(m): m.push((0, 0, .02), (0, 18, 0)); m.cyl(.075, .1, .5, (0, 0, 0), 'leather', seg=12); [ring(m, .09 + .02 * (z > .2), z, .013, 'leather2', 12) for z in (.03, .25, .49)]; [(m.rod((x, y, .4), (x * 1.3, y * 1.3, .72), .009, 'wood3', seg=5), [m.box((.045, .005, .1), (x * 1.28, y * 1.28, .68), c, (0, 0, q * 60)) for q in range(3)]) for x, y, c in ((-.045, 0, 'white'), (.04, .03, 'red'), (.02, -.05, 'white'), (-.01, .05, 'cream'))]; m.pop(); q = [(.09, -.02, .06), (.24, -.05, .22), (.22, -.04, .44), (.12, 0, .5)]; [m.rod(a, b, .014, 'leather2', seg=6) for a, b in zip(q, q[1:])]
@model
def i_hotstone(m): m.ico(.15, (0, 0, .11), 'stonedk', (1.25, 1, .72), jitter=.05, mat='stone'); [m.ico(.05, (S(i * 2.1) * .1, Co(i * 2.1) * .08, .17), 'flame2', (1.2, 1, .35), jitter=.1, glow=.7) for i in range(3)]; m.ico(.2, (0, .03, .03), 'red', (1.2, 1.05, .3), jitter=.06, mat='knit')
def _gold(m, f, s, z): m.cyl(.23, .27, .035, (0, 0, 0), 'wood3', seg=18, mat='wood'); m.push((0, 0, z), (-90, 0, 0), s); f(m, 2); m.pop(); m.push((0, 0, z), (90, 0, 0), s); f(m, 2); m.pop()
@model
def i_goldmeat(m): _gold(m, steak, 1.15, .1); [m.ico(.025, (.17, .1 - .06 * i, .05), 'berry') for i in range(3)]
@model
def i_goldfish(m): _gold(m, cod, .95, .09); m.ico(.03, (.16, .1, .055), 'yellow', (1.4, 1, .5)); m.card(6, (-.14, .08, .04), (-.3, .3, .5), .14, W=.7, droop=.2, fold=.05, shade=(.6, 1), rows=2, crop=.08)
@model
def i_goldbird(m): _gold(m, fowl, 1.05, .13); [m.ico(.026, (-.18 + .02 * i, .07 - .06 * i, .05), 'berry') for i in range(3)]
@model
def i_burnt(m): m.push((0, 0, .07), (-90, 0, 0)); steak(m, 4); m.pop(); m.push((0, 0, .07), (90, 0, 0)); steak(m, 4); m.pop(); [m.ico(.018, (S(i * 2) * .2, Co(i * 2) * .18, .01), '1a1513', jitter=.2) for i in range(5)]
# ---------------------------------------------------------------- what is strapped to a rucksack as it grows; drawn where it sits on a standing body
@model
def pk_1(m):
    for s in (-1, 1): m.box((.105, .17, .25), (s * .225, .235, 1.0), 'hide', (0, s * 3, 0), bevel=.035, mat='leather'); m.box((.115, .18, .09), (s * .227, .235, 1.105), 'leather', (0, s * 3, 0), bevel=.03); m.box((.02, .03, .12), (s * .284, .235, 1.03), 'leather2', bevel=.005); m.ico(.013, (s * .296, .235, 1.0), 'gold', mat='metal')
    return NG
@model
def pk_2(m):
    for s in (-1, 1): p = [(s * .165, .33, .76), (s * .172, .375, 1.0), (s * .165, .375, 1.3), (s * .13, .35, 1.5)]; [m.rod(a, b, .016, 'birch', seg=8, mat='wood') for a, b in zip(p, p[1:])]
    [m.rod((-x, y, z), (x, y, z), .012, 'wood3', seg=7) for x, y, z in ((.166, .342, .81), (.17, .38, 1.12), (.13, .35, 1.5))]; [m.ico(.022, (s * x, y, z), 'rope', (1, 1, .8)) for s in (-1, 1) for x, y, z in ((.166, .342, .81), (.17, .38, 1.12), (.13, .35, 1.5))]; return NG
@model
def pk_3(m):
    m.box((.33, .21, .24), (0, .24, 1.37), 'cream', bevel=.055, mat='weave'); m.box((.35, .23, .05), (0, .24, 1.475), 'leather', bevel=.02); [(m.box((.025, .235, .2), (s * .09, .242, 1.38), 'leather2', bevel=.005), m.box((.04, .012, .045), (s * .09, .362, 1.4), 'steel', bevel=.004, mat='metal')) for s in (-1, 1)]
    m.cyl(.075, .075, .5, (-.25, .28, .79), 'red', (0, 90, 0), seg=14, mat='knit'); [m.cyl(.08, .08, .028, (x - .014, .28, .79), 'leather2', (0, 90, 0), seg=14) for x in (-.14, .14)]; [m.cyl(.045, .045, .01, (x, .28, .79), 'cream', (0, 90, 0), seg=12, mat='knit') for x in (-.258, .249)]; return NG
@model
def pk_4(m):
    m.ico(.2, (0, .25, 1.5), 'furdk', (1.05, .78, .5), sub=2, jitter=.05, mat='fur'); m.ico(.16, (0, .36, 1.34), 'fur', (1.1, .4, .95), sub=2, jitter=.06, mat='fur'); [m.ico(.08, (s * .19, .25, 1.4), 'furdk', (.6, 1.1, 1.3), jitter=.06, mat='fur') for s in (-1, 1)]
    for s in (-1, 1): m.rod((s * .17, .37, 1.1), (s * .2, .41, 1.06), .009, 'steel', seg=6, mat='metal'); m.rod((s * .2, .41, 1.06), (s * .2, .42, 1.1), .009, 'steel', seg=6, mat='metal')
    q = [(.2 + .06 * S(a), .43, .97 + .085 * Co(a)) for a in [i * PI / 6 for i in range(13)]]; [m.rod(a, b, .015, 'rope', seg=6) for a, b in zip(q, q[1:])]; m.rod((-.2, .425, 1.08), (-.2, .425, .9), .012, 'iron', seg=6, mat='metal'); m.cyl(.07, .075, .02, (-.2, .415, .83), 'irondk', (90, 0, 0), seg=14, mat='metal'); return NG
