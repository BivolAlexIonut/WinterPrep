"""The ten survivors: a face, a head of hair and a set of clothes each, all on the shared human rig.
Parts are named face_x, hair_x (hidden under a hat), tail_x (always seen), beard_x, hat_x, coat_x."""
import math
from lib import *
from sculpt import Sculpt
import chars as c
S, Co = math.sin, math.cos
SIDES = (('L', 1), ('R', -1))
FUR = dict(mat='fur', rough=.013, freq=28, ts=2.4)
c.DYE.update(coat_astrid=(('red2',), ('leather', 'cream')), coat_bjorn=(('stonedk',), ('leather2',)), coat_tuva=(('blue',), ('yellow',)), coat_halvard=(('navy',), ('gold',)), coat_sigrid=(('green',), ('cream',)), coat_runa=(('54406a',), ('bone', '8fb0c4')), coat_eirik=(('turf2',), ('leather',)), coat_magnus=(('yellow',), ('wooddark',)), coat_ylva=(('hide',), ('stone2',)), coat_roald=(('leather',), ('red',)),
             hat_tuva=(('yellow',), ('blue',)), hat_halvard=(('navy',), ('gold',)), hat_sigrid=(('red',), ('white',)), hat_runa=(('54406a',), ('bone',)), hat_eirik=(('turf2',), ('leather',)), hat_magnus=(('yellow',), ()), hat_ylva=((), ()), hat_roald=(('leather',), ('irondk',)))

def ringcap(s, rx, ry, z, r, col, bone='head', n=14, cy=.01, a0=0, a1=6.2832, k=.012, tilt=0, **kw):
    for i in range(n): a, b = a0 + (a1 - a0) * i / n, a0 + (a1 - a0) * (i + 1) / n; s.cap((S(a) * rx, Co(a) * ry + cy, z + tilt * Co(a)), (S(b) * rx, Co(b) * ry + cy, z + tilt * Co(b)), r, r, col, bone, k=k, **kw)
def braid(s, pts, r, col='white', bone='head', k=.01):
    """plaited strand through the points: alternating knots"""
    P = [Vector(p) for p in pts]; L = [0]
    for a, b in zip(P, P[1:]): L.append(L[-1] + (b - a).length)
    n = max(3, int(L[-1] / (r * 1.35)))
    for i in range(n + 1):
        d = L[-1] * i / n; j = max(0, next((q for q in range(len(L) - 1) if L[q + 1] >= d - 1e-6), len(L) - 2)); t = (d - L[j]) / max(1e-6, L[j + 1] - L[j]); p = P[j].lerp(P[j + 1], t); rr = r * (1 - .35 * (i / n) ** 2); o = r * .42 * (1 if i % 2 else -1); s.ell((p.x + o, p.y, p.z), (rr, rr * .92, rr * 1.05), col, bone, k=k, mat='fur', ts=2.4)
def cap_hair(s, m, col='white', locks=20, L=.085, back=1.49, front=.17, vol=1.0, fringe=0):
    """a full head of hair, cut clear of the face"""
    s.ell((0, .022, 1.612), (.166 * vol, .168 * vol, .118 * vol), col, 'head', ts=2.4); s.ell((0, .075, back + .04), (.16 * vol, .12 * vol, .135), col, 'head', ts=2.4); s.box((0, -.2, 1.5), (.5, .17, .2), col, 'head', k=.02, sub=True); s.box((0, -.1, 1.45), (.5, .2, .4), col, 'head', k=.02, sub=True); R = m.rng
    for i in range(locks):
        a = i * 2.4; el = R.uniform(.05, 1.2); d = Vector((Co(a) * Co(el), S(a) * Co(el), S(el)))
        if d.y < -.45 and el < .5: continue
        p = Vector((0, .02, 1.565)) + Vector((d.x * .145 * vol, d.y * .15 * vol, d.z * .135 * vol)); s.cap(p, p + (d * .3 + Vector((d.x * .2, -.25 if d.y < 0 else .35, -.55))).normalized() * L, .036, .012, col, 'head', k=.016, ts=2.4)
    for i in range(fringe): x = -.1 + .2 * i / max(1, fringe - 1); s.cap((x, -.11, 1.665), (x * 1.18, -.168, 1.6), .032, .012, col, 'head', k=.014, ts=2.4)
def beard_(m, full=1.0, drop=.075, col='white', mous=1.0, tris=900, wide=1.0):
    s = Sculpt(.028); s.bone = 'head'; s.mat = 'fur'
    if full: s.ell((0, -.06, 1.405), (.118 * wide, .108, .07 * full), col, ts=2.4); s.box((0, -.17, 1.5), (.3, .14, .1), col, k=.02, sub=True)
    if full:
        for i in range(13): a = -1.35 + 2.7 * i / 12; p = Vector((S(a) * .105 * wide, -Co(a) * .115 - .03, 1.41)); s.cap(p, p + Vector((S(a) * .015, -.012, -drop - drop * .4 * Co(a))), .033, .01, col, k=.014, ts=2.4)
    for _, q in SIDES: s.cap((0, -.174, 1.455), (q * .066 * mous, -.156, 1.436), .016 * mous, .009 * mous, col, k=.01, ts=2.4)
    return s
def button(m, x, y, z, col='gold', r=.013): m.ico(r, (x, y, z), col, (1, .5, 1))

def heroes(part):
    H, C, L = c.head_, c.coat_, c.legs_
    # ------------------------------------------------ Astrid: broad-shouldered, plaid shirt, braces, long braid
    part('face_astrid', lambda m: (H(m, 'skin', 'c99a55', .85, jw=.93, chin=.95, cheek=1.0, blush='e0a08a', iris='4f7a4a'), L(m, 'leather2', mat='weave')))
    def hair(m): s = Sculpt(.03); cap_hair(s, m, locks=12, L=.07, fringe=5); s.into(m, 1500, .0125, .012); m.bone = 'head'; [m.rod((S(a) * .17, Co(a) * .172 + .02, 1.64), (S(a + .35) * .17, Co(a + .35) * .172 + .02, 1.64), .016, 'red', seg=6, mat='knit') for a in [i * .35 for i in range(18)]]
    part('hair_astrid', hair)
    def tail(m): s = Sculpt(.02); braid(s, [(.02, .19, 1.52), (.05, .215, 1.42), (.1, .16, 1.31)], .05); braid(s, [(.1, .16, 1.31), (.17, -.02, 1.27), (.15, -.155, 1.17), (.135, -.185, .98)], .043, bone='spine'); s.cap((.135, -.185, .97), (.135, -.19, .9), .03, .008, 'white', 'spine', k=.01, mat='fur', ts=2.4); s.into(m, 1300, .0105, .012); m.bone = 'spine'; m.cyl(.03, .03, .025, (.135, -.185, .972), 'red', seg=8, mat='knit')
    part('tail_astrid', tail)
    def coat(m):
        C(m, 'red2', 'cream', None, z0=.74, w=1.05, belt='leather', collar='red2', cm='weave', sl=1.08, tris=3000); m.bone = 'spine'
        for _, q in SIDES:
            pp = [(q * .1, -.158, .92), (q * .105, -.172, 1.06), (q * .1, -.142, 1.2), (q * .09, -.03, 1.285), (q * .075, .12, 1.22), (q * .04, .165, 1.05), (q * .1, .16, .92)]
            for a, b in zip(pp, pp[1:]): m.rod(a, b, .017, 'leather', seg=6, mat='leather')
            button(m, q * .102, -.176, .945)
        for i in range(4): button(m, 0, -.162 - .006 * S(i), 1.0 + i * .065, 'bone', .010)
    part('coat_astrid', coat)
    # ------------------------------------------------ Bjorn: a mountain in a smith's apron
    part('face_bjorn', lambda m: (H(m, 'skin2', '8f3f22', 1.55, jw=1.18, chin=1.1, neck=1.45, bt=1.7, cheek=1.1, fw=1.02, iris='3a2c20'), L(m, 'navy')))
    def hair(m): s = Sculpt(.03); s.ell((0, .085, 1.5), (.158, .1, .09), 'white', 'head', ts=2.4, mat='fur'); s.box((0, -.13, 1.5), (.5, .26, .4), 'white', 'head', k=.02, sub=True); s.into(m, 500, .0125, .012)
    part('hair_bjorn', hair)
    def tail(m):
        s = beard_(m, 1.45, .13, mous=1.7, wide=1.12); braid(s, [(0, -.17, 1.33), (0, -.21, 1.2), (0, -.215, 1.06)], .046); s.into(m, 1700, .0115, .012); m.bone = 'head'; m.cyl(.047, .047, .03, (0, -.212, 1.09), 'gold', (4, 0, 0), seg=10)
    part('tail_bjorn', tail)
    def coat(m):
        C(m, 'stonedk', 'furdk', None, z0=.7, w=1.12, collar=None, sl=1.3, tris=3000); s = Sculpt(.03); s.mat = 'leather'; s.box((0, -.17, .9), (.34, .05, .62), 'leather2', 'spine', e=.02, ts=1.6); s.box((0, -.2, .66), (.36, .05, .3), 'leather2', 'hips', e=.02, ts=1.6); s.into(m, 700, .016, .03)
        s = Sculpt(.04); ringcap(s, .15, .135, 1.27, .062, 'furdk', 'spine', 12, .012, k=.02, **FUR); [s.ell((q * .19, .02, 1.235), (.11, .12, .075), 'furdk', 'spine', **FUR) for _, q in SIDES]; s.into(m, 1500, .0155, .02); m.bone = 'spine'
        for _, q in SIDES: m.rod((q * .15, -.178, 1.19), (q * .13, -.12, 1.3), .016, 'leather2', seg=6); button(m, q * .148, -.198, 1.18, 'steel', .017)
        for i in range(16): a, b = i * .3927, (i + 1) * .3927; m.rod((S(a) * .232, Co(a) * .19, .9), (S(b) * .232, Co(b) * .19, .9), .021, 'leather2', seg=6)
        m.box((.08, .02, .07), (0, -.205, .9), 'steel', bevel=.01); m.box((.1, .02, .1), (.1, -.208, .72), 'leather', bevel=.01); m.rod((.1, -.225, .73), (.1, -.225, .84), .012, 'iron', seg=6)
    part('coat_bjorn', coat)
    # ------------------------------------------------ Tuva: small, freckled, satchel and an enormous hat
    def face(m):
        H(m, 'skin', '6b4630', .62, jw=.92, chin=.82, neck=.82, cheek=1.12, bt=.8, blush='df9580', iris='3f6f9a'); L(m, 'stonedk'); m.bone = 'head'
        for x, z in ((.05, 1.505), (.07, 1.488), (.085, 1.508), (.066, 1.516)): [m.ico(.0045, (q * x, -.158 + (x - .05) * .55, z), 'b9704c', mat='skin', sub=1) for _, q in SIDES]
    part('face_tuva', face); part('hair_tuva', lambda m: (lambda s: (cap_hair(s, m, locks=16, fringe=6), s.into(m, 1500, .0125, .012)))(Sculpt(.03)))
    def tail(m):
        s = Sculpt(.02)
        for _, q in SIDES: braid(s, [(q * .15, .05, 1.47), (q * .185, .02, 1.38), (q * .19, -.03, 1.26)], .036); s.cap((q * .19, -.03, 1.25), (q * .2, -.035, 1.19), .028, .008, 'white', 'head', k=.01, mat='fur', ts=2.4)
        s.into(m, 900, .01, .012); m.bone = 'head'; [m.cyl(.027, .027, .02, (q * .19, -.03, 1.255), 'red', seg=8, mat='knit') for _, q in SIDES]
    part('tail_tuva', tail)
    def hat(m):
        s = Sculpt(.03); s.bone = 'head'; s.mat = 'knit'; s.ell((0, .02, 1.68), (.18, .186, .165), 'yellow', ts=2); s.cap((0, .04, 1.75), (0, .1, 1.9), .12, .06, 'yellow', ts=2, k=.05); s.box((0, 0, 1.5), (.6, .6, .2), 'yellow', k=.01, sub=True); ringcap(s, .166, .172, 1.62, .036, 'blue', mat='knit', ts=2)
        for _, q in SIDES: s.cap((q * .165, .03, 1.6), (q * .165, .015, 1.46), .05, .034, 'yellow', k=.02, mat='knit', ts=2)
        s.into(m, 1500, .0135, .01); m.bone = 'head'; m.ico(.075, (0, .115, 1.96), 'blue', jitter=.14, mat='fur', sub=2); [m.rod((q * .167, .012, 1.44), (q * .16, -.01, 1.33), .009, 'yellow', seg=5, mat='knit') for _, q in SIDES]; [m.ico(.022, (q * .16, -.012, 1.315), 'blue', mat='fur') for _, q in SIDES]
    part('hat_tuva', hat)
    def coat(m):
        C(m, 'blue', 'yellow', 'yellow', z0=.72, w=1.0, cm='weave', collar='yellow', fl=1.05, belt=None); m.bone = 'spine'; [button(m, q * .045, -.158, 1.0 + .07 * i) for _, q in SIDES for i in range(3)]
        pp = [(-.14, .12, 1.24), (-.1, -.02, 1.3), (.0, -.155, 1.16), (.12, -.16, 1.0), (.2, -.09, .86)]; [m.rod(a, b, .016, 'leather', seg=6) for a, b in zip(pp, pp[1:])]; pp = [(-.14, .12, 1.24), (0, .175, 1.05), (.2, .06, .86)]; [m.rod(a, b, .016, 'leather', seg=6) for a, b in zip(pp, pp[1:])]
        m.bone = 'hips'; m.box((.1, .3, .22), (.25, -.02, .76), 'leather', (0, 6, 0), bevel=.03); m.box((.112, .31, .11), (.253, -.02, .82), 'leather2', (0, 6, 0), bevel=.03); m.box((.02, .1, .07), (.318, -.02, .79), 'cream', (0, 6, 0), bevel=.004); m.ico(.016, (.322, -.02, .75), 'gold')
    part('coat_tuva', coat)
    # ------------------------------------------------ Halvard: pea coat, peaked cap, white whiskers
    def face(m): H(m, 'skin2', 'white', 1.35, jw=.98, chin=1.1, bt=1.5, cheek=.9, iris='6f93a8'); L(m, 'black'); m.bone = 'head'; [m.rod((q * .1, -.146, 1.505 - .012 * i), (q * .13, -.12, 1.5 - .02 * i), .004, 'c98a6a', seg=4, mat='skin') for _, q in SIDES for i in range(2)]
    part('face_halvard', face); part('hair_halvard', lambda m: (lambda s: (cap_hair(s, m, locks=10, L=.06, vol=.97), s.into(m, 1200, .0125, .012)))(Sculpt(.03)))
    def beard(m): s = beard_(m, 1.2, .1, mous=1.25, wide=1.08); [s.cap((q * .13, -.03, 1.52), (q * .125, -.06, 1.42), .036, .04, 'white', 'head', k=.02, mat='fur', ts=2.4) for _, q in SIDES]; s.into(m, 1300, .0115, .012); m.bone = 'head'; m.rod((.03, -.17, 1.428), (.075, -.255, 1.405), .008, 'wooddark', seg=6); m.cyl(.02, .024, .05, (.08, -.262, 1.425), 'leather2', seg=10); m.ico(.013, (.08, -.262, 1.448), 'ember', glow=.8)
    part('beard_halvard', beard)
    def hat(m):
        s = Sculpt(.03); s.bone = 'head'; s.mat = 'weave'; s.ell((0, .015, 1.7), (.2, .205, .065), 'navy', ts=2); s.cap((0, .01, 1.62), (0, .01, 1.68), .165, .175, 'navy', k=.02, ts=2); s.box((0, 0, 1.5), (.6, .6, .2), 'navy', k=.01, sub=True); s.into(m, 1200, .0135, .01); m.bone = 'head'
        for i in range(20): a, b = i * .31416, (i + 1) * .31416; m.rod((S(a) * .172, Co(a) * .176 + .012, 1.625), (S(b) * .172, Co(b) * .176 + .012, 1.625), .019, 'black', seg=6, mat='weave')
        for i in range(8): a = -1.0 + 2.0 * i / 7; m.box((.055, .1, .012), (S(a) * .185, -Co(a) * .2 + .01, 1.602 - .01), 'black', (16, 0, math.degrees(a)), bevel=.004, mat='leather')
        m.ico(.026, (0, -.18, 1.655), 'gold', (1, .4, 1.1)); [m.rod((q * .02, -.182, 1.645), (q * .07, -.17, 1.66), .007, 'gold', seg=5) for _, q in SIDES]; m.rod((-.12, -.13, 1.622), (.12, -.13, 1.622), .007, 'gold', seg=5)
    part('hat_halvard', hat)
    def coat(m):
        C(m, 'navy', None, None, z0=.6, w=1.02, fl=1.08, tris=3200, collar=None); s = Sculpt(.02); s.mat = 'weave'
        ringcap(s, .115, .108, 1.3, .036, 'navy', 'spine', 12, .012, a0=.45, a1=5.83, k=.015, ts=1.6); [s.cap((q * .06, -.12, 1.27), (q * .1, -.16, 1.12), .034, .02, 'navy', 'spine', k=.012, ts=1.6) for _, q in SIDES]; s.into(m, 700, .013, .02); m.bone = 'spine'; [button(m, q * .06, -.162 + .004 * i, 1.09 - .085 * i, 'gold', .015) for _, q in SIDES for i in range(3)]; m.bone = 'hips'; [m.box((.09, .012, .022), (q * .12, -.158, .8), 'navy', (0, q * 8, 0), bevel=.005, mat='weave') for _, q in SIDES]; [button(m, q * .06, -.182, .81, 'gold', .015) for _, q in SIDES]
        for n, q in SIDES: m.bone = 'fore' + n; [m.cyl(.072, .072, .008, (q * .305, -.003, .81 + .02 * i), 'gold', (0, q * 6, 0), seg=14) for i in range(2)]
    part('coat_halvard', coat)
    # ------------------------------------------------ Sigrid: round, rosy, apron and kerchief
    part('face_sigrid', lambda m: (H(m, 'skin', '6b4630', .95, jw=1.16, chin=.85, neck=1.15, cheek=1.35, blush='de8a76', iris='5a4326'), L(m, 'cream')))
    part('hair_sigrid', lambda m: (lambda s: (cap_hair(s, m, locks=8, L=.05, vol=.98, fringe=4), s.into(m, 1300, .0125, .012)))(Sculpt(.03)))
    def tail(m): s = Sculpt(.02); s.ell((0, .2, 1.47), (.075, .06, .07), 'white', 'head', mat='fur', ts=2.4); [s.cap((S(a) * .05, .23, 1.47 + Co(a) * .045), (S(a + .9) * .05, .23, 1.47 + Co(a + .9) * .045), .024, .024, 'white', 'head', k=.008, mat='fur', ts=2.4) for a in [i * .9 for i in range(7)]]; [s.cap((q * .1, -.128, 1.61), (q * .142, -.09, 1.5), .022, .01, 'white', 'head', k=.012, mat='fur', ts=2.4) for _, q in SIDES]; s.into(m, 700, .0115, .012)
    part('tail_sigrid', tail)
    def hat(m):
        s = Sculpt(.03); s.bone = 'head'; s.mat = 'weave'; s.ell((0, .03, 1.62), (.174, .176, .135), 'red', ts=2); s.cap((0, .12, 1.56), (0, .17, 1.45), .12, .07, 'red', ts=2, k=.04); s.box((0, -.24, 1.5), (.6, .24, .26), 'red', k=.012, sub=True); s.box((0, -.05, 1.38), (.6, .3, .26), 'red', k=.012, sub=True); [s.cap((q * .02, .2, 1.42), (q * .07, .25, 1.33), .03, .014, 'red', k=.01, ts=2, mat='weave') for _, q in SIDES]; s.into(m, 1400, .0135, .01); m.bone = 'head'; R = m.rng
        for i in range(26): a = i * 2.4; el = .15 + 1.25 * (i / 26); p = Vector((S(a) * Co(el) * .178, Co(a) * Co(el) * .18 + .03, 1.62 + S(el) * .139)); (p.y < -.12 and p.z < 1.66) or m.ico(.011, p, 'white', sub=1, mat='weave')
    part('hat_sigrid', hat)
    def coat(m):
        C(m, 'green', 'cream', None, z0=.42, w=1.08, fl=1.22, cm='weave', collar='cream', tris=3400); s = Sculpt(.03); s.mat = 'weave'; s.box((0, -.185, 1.0), (.26, .05, .3), 'cream', 'spine', e=.02, ts=1.6); s.ell((0, -.06, .68), (.225, .2, .27), 'cream', 'hips', k=.03, ts=1.6); s.box((0, .16, .7), (.9, .36, .9), 'cream', 'hips', k=.012, sub=True); s.into(m, 1100, .0155, .03); m.bone = 'spine'
        for i in range(18): a, b = i * .3491, (i + 1) * .3491; m.rod((S(a) * .222, Co(a) * .185, .9), (S(b) * .222, Co(b) * .185, .9), .02, 'cream', seg=6, mat='weave')
        [m.ell if 0 else m.ico(.04, (q * .05, .2, .91), 'cream', (1.2, .5, .8), mat='weave') for _, q in SIDES]; [m.rod((q * .02, .2, .9), (q * .06, .225, .68), .016, 'cream', r2=.01, seg=5, mat='weave') for _, q in SIDES]; m.bone = 'hips'; m.rod((.17, -.245, .84), (.19, -.27, .62), .011, 'wood', seg=6); m.ico(.03, (.192, -.275, .6), 'wood', (1, .5, 1.25)); m.box((.13, .02, .1), (.02, -.262, .68), 'cream', bevel=.01, mat='weave')
    part('coat_sigrid', coat)
    # ------------------------------------------------ Runa: hooded cloak, bones, blue paint
    def face(m):
        H(m, 'e6c4ab', '9aa0a8', .9, jw=.86, chin=1.0, neck=.85, cheek=.85, blush='dcae98', iris='8f7fd0', bt=.8); L(m, 'black'); m.bone = 'head'
        m.rod((-.055, -.163, 1.512), (-.115, -.128, 1.508), .0065, '3f74a8', seg=5, mat='skin'); m.rod((.055, -.163, 1.512), (.115, -.128, 1.508), .0065, '3f74a8', seg=5, mat='skin'); [m.ico(.008, (0, -.166 + .004 * i, 1.6 + .022 * i), '3f74a8', mat='skin') for i in range(3)]; m.rod((0, -.142, 1.418), (0, -.13, 1.378), .006, '3f74a8', seg=5, mat='skin')
    part('face_runa', face); part('hair_runa', lambda m: (lambda s: (cap_hair(s, m, locks=22, L=.12, vol=1.0), s.into(m, 1600, .0125, .012)))(Sculpt(.03)))
    def tail(m):
        s = Sculpt(.03)
        for _, q in SIDES: s.cap((q * .125, -.06, 1.55), (q * .142, -.1, 1.36), .034, .036, 'white', 'head', k=.02, mat='fur', ts=2.4); s.cap((q * .142, -.1, 1.36), (q * .125, -.18, 1.1), .036, .03, 'white', 'spine', k=.02, mat='fur', ts=2.4); s.cap((q * .125, -.18, 1.1), (q * .11, -.19, .93), .03, .008, 'white', 'spine', k=.02, mat='fur', ts=2.4)
        s.into(m, 1000, .0125, .014); m.bone = 'spine'; [m.cyl(.034, .034, .022, (q * .13, -.165, 1.15), 'bone', seg=8) for _, q in SIDES]
    part('tail_runa', tail)
    def hat(m):
        s = Sculpt(.03); s.bone = 'head'; s.mat = 'weave'; s.ell((0, .03, 1.57), (.2, .215, .22), '54406a', ts=1.8); s.cap((0, .16, 1.62), (0, .27, 1.52), .1, .03, '54406a', ts=1.8, k=.06); s.ell((0, -.13, 1.525), (.146, .2, .168), '54406a', k=.012, sub=True); s.cap((0, .03, 1.5), (0, .02, 1.28), .15, .12, '54406a', sub=True, k=.01); s.box((0, 0, 1.25), (.7, .7, .16), '54406a', k=.02, sub=True); s.into(m, 1900, .0135, .01); m.bone = 'head'; [m.ico(.012, (S(a) * .155, -.125 - .035 * Co(a) * 0, 1.53 + Co(a) * .176), 'bone', sub=1) for a in [-1.9 + 3.8 * i / 10 for i in range(11)]]
        for _, q in SIDES: m.rod((q * .1, .02, 1.77), (q * .2, .06, 1.9), .018, 'bone', r2=.011, seg=6); m.rod((q * .16, .045, 1.85), (q * .13, .0, 1.94), .012, 'bone', r2=.004, seg=5); m.rod((q * .2, .06, 1.9), (q * .19, .04, 2.02), .012, 'bone', r2=.003, seg=5)
    part('hat_runa', hat)
    def coat(m):
        C(m, '54406a', None, '8fb0c4', z0=.34, w=1.0, fl=1.18, cm='weave', collar='54406a', tris=3400); s = Sculpt(.045); s.mat = 'weave'; s.ell((0, .02, 1.2), (.31, .22, .13), '54406a', 'spine', ts=1.5); s.cap((0, .1, 1.12), (0, .15, .7), .2, .2, '54406a', 'spine', k=.05, ts=1.5); s.box((0, -.12, .8), (.9, .42, .62), '54406a', 'spine', k=.03, sub=True); s.ell((0, -.02, 1.35), (.12, .12, .1), '54406a', 'spine', k=.02, sub=True)
        for n, q in SIDES: s.ell((q * .23, .02, 1.17), (.12, .13, .12), '54406a', 'arm' + n, ts=1.5)
        s.into(m, 1900, .0165, .04); m.bone = 'spine'
        for i in range(9): a = -1.1 + 2.2 * i / 8; p = (S(a) * .16, -Co(a) * .075 - .15, 1.24 - .1 * Co(a)); m.rod(p, (p[0] * 1.05, p[1] - .012, p[2] - .05), .011, 'bone', r2=.004, seg=6)
        m.cyl(.045, .045, .014, (0, -.236, 1.08), 'wood', (90, 0, 0), seg=12); m.rod((0, -.246, 1.055), (0, -.246, 1.105), .005, '8fb0c4', seg=4, glow=.7); m.rod((0, -.246, 1.09), (.018, -.246, 1.075), .005, '8fb0c4', seg=4, glow=.7)
    part('coat_runa', coat)
    # ------------------------------------------------ Eirik: lean, green cape, feathered hat
    part('face_eirik', lambda m: (H(m, 'skin2', '4a3527', 1.1, jw=.95, chin=1.12, cheek=.8, iris='6a7a3a'), L(m, 'leather', mat='leather')))
    part('hair_eirik', lambda m: (lambda s: (cap_hair(s, m, locks=20, L=.1, vol=.98), s.cap((0, .19, 1.55), (0, .24, 1.42), .045, .015, 'white', 'head', mat='fur', ts=2.4), s.into(m, 1500, .0125, .012)))(Sculpt(.03)))
    part('beard_eirik', lambda m: beard_(m, .82, .028, mous=.9, wide=1.03).into(m, 800, .011, .012))
    def hat(m):
        s = Sculpt(.03); s.bone = 'head'; s.mat = 'weave'; s.ell((0, .02, 1.665), (.166, .172, .13), 'turf2', ts=2); s.box((0, 0, 1.5), (.7, .7, .23), 'turf2', k=.01, sub=True); s.cap((0, .02, 1.75), (0, .1, 1.82), .085, .03, 'turf2', k=.05, ts=2); s.into(m, 1100, .0135, .01); m.bone = 'head'
        for i in range(16):
            a = i * .3927; w = .1 if Co(a) < 0 else .06; m.box((.092, w, .014), (S(a) * (.165 + w / 2), Co(a) * (.17 + w / 2) + .012, 1.622 + (.03 if abs(S(a)) > .7 else 0) + (.02 if Co(a) > .5 else 0)), 'turf2', (0, 0, -math.degrees(a)), bevel=.004, mat='weave')
        for i in range(16): a, b = i * .3927, (i + 1) * .3927; m.rod((S(a) * .17, Co(a) * .176 + .016, 1.65), (S(b) * .17, Co(b) * .176 + .016, 1.65), .014, 'leather', seg=6)
        m.rod((.16, .02, 1.65), (.24, .16, 1.9), .006, 'bone', r2=.002, seg=4); [m.box((.004, .05 - .006 * abs(i - 2), .05), (.178 + .012 * i, .055 + .023 * i, 1.7 + .038 * i), 'stone3' if i % 2 else 'white', (28, 18, 0), mat='fur') for i in range(5)]
    part('hat_eirik', hat)
    def coat(m):
        C(m, 'leather2', 'leather', None, z0=.64, w=.96, belt='leather', mat='leather', cm='leather', fl=1.04); s = Sculpt(.045); s.mat = 'weave'; s.ell((0, .03, 1.2), (.285, .19, .12), 'turf2', 'spine', ts=1.6); s.cap((0, .13, 1.12), (0, .175, .78), .19, .2, 'turf2', 'spine', k=.05, ts=1.6); s.box((0, -.1, .85), (.9, .4, .62), 'turf2', 'spine', k=.03, sub=True); s.ell((0, -.02, 1.34), (.12, .12, .1), 'turf2', 'spine', k=.02, sub=True); s.ell((0, .13, 1.28), (.13, .08, .075), 'turf2', 'spine', k=.03, ts=1.6)
        for n, q in SIDES: s.ell((q * .2, .02, 1.2), (.125, .125, .1), 'turf2', 'arm' + n, ts=1.6)
        s.into(m, 1800, .0165, .04); m.bone = 'spine'; button(m, 0, -.152, 1.19, 'steel', .026); pp = [(-.16, -.04, 1.27), (-.02, -.165, 1.08), (.16, -.13, .9)]; [m.rod(a, b, .015, 'leather', seg=6) for a, b in zip(pp, pp[1:])]; m.bone = 'hips'; m.box((.035, .06, .2), (-.2, -.08, .78), 'leather', (8, 0, 0), bevel=.01); m.rod((-.2, -.092, .88), (-.2, -.104, .97), .014, 'wood', seg=6)
    part('coat_eirik', coat)
    # ------------------------------------------------ Magnus: oilskins, sou'wester, walrus moustache
    part('face_magnus', lambda m: (H(m, 'skin2', '8f897f', 1.45, jw=1.12, chin=.95, neck=1.2, bt=1.5, cheek=1.15, blush='d9806a', iris='47708a'), L(m, 'wooddark')))
    part('hair_magnus', lambda m: (lambda s: (cap_hair(s, m, locks=12, L=.06, vol=.97), s.into(m, 1200, .0125, .012)))(Sculpt(.03)))
    def beard(m):
        s = Sculpt(.02); s.bone = 'head'; s.mat = 'fur'
        for _, q in SIDES: s.cap((0, -.178, 1.462), (q * .06, -.17, 1.438), .026, .026, 'white', k=.012, ts=2.4); s.cap((q * .06, -.17, 1.438), (q * .1, -.142, 1.375), .026, .01, 'white', k=.012, ts=2.4); s.cap((q * .132, -.02, 1.55), (q * .128, -.05, 1.44), .028, .03, 'white', k=.02, ts=2.4)
        s.into(m, 700, .0095, .012); m.bone = 'head'; m.rod((-.035, -.17, 1.425), (-.085, -.26, 1.39), .008, 'leather2', seg=6); m.cyl(.022, .026, .055, (-.09, -.268, 1.41), 'wooddark', seg=10); m.ico(.014, (-.09, -.268, 1.436), 'ember', glow=.8)
    part('beard_magnus', beard)
    def hat(m):
        s = Sculpt(.025); s.bone = 'head'; s.mat = 'leather'; s.ell((0, .015, 1.66), (.178, .184, .14), 'yellow', ts=1.6); s.box((0, 0, 1.5), (.8, .8, .23), 'yellow', k=.01, sub=True); s.into(m, 900, .0135, .01); m.bone = 'head'; n = 20; V = []; F = []
        for i in range(n): a = i * 2 * math.pi / n; bk = max(0, Co(a)); V += [(S(a) * .172, Co(a) * .178 + .012, 1.632), (S(a) * (.25 + .02 * bk), Co(a) * (.24 + .12 * bk) + .012, 1.595 - .09 * bk)]
        for i in range(n): j = (i + 1) % n; F.append((i * 2, i * 2 + 1, j * 2 + 1, j * 2))
        m.poly(V, F, 'yellow', two=True, mat='leather'); [m.rod((q * .17, .0, 1.6), (q * .1, -.06, 1.36), .007, 'wooddark', seg=5) for _, q in SIDES]
    part('hat_magnus', hat)
    def coat(m):
        C(m, 'yellow', None, None, z0=.44, w=1.08, fl=1.16, mat='leather', collar='yellow', cm='leather', sl=1.12, rough=.004, tris=3400); m.bone = 'spine'; m.box((.05, .014, .3), (0, -.168, 1.08), 'yellow', (3, 0, 0), bevel=.005, mat='leather')
        for i in range(3): z = 1.17 - .1 * i; m.rod((-.045, -.182, z), (.045, -.182, z), .009, 'wooddark', seg=6); m.ico(.016, (.045, -.184, z), 'wooddark', (1, .6, 1))
        m.bone = 'hips'; [m.box((.12, .018, .1), (q * .115, -.212, .7), 'yellow', (-3, 0, q * 14), bevel=.01, mat='leather') for _, q in SIDES]; m.rod((.13, -.225, .72), (.15, -.235, .85), .012, 'wood', seg=6); m.box((.03, .02, .16), (-.12, -.225, .8), 'wood3', (0, 6, 0), bevel=.004)
    part('coat_magnus', coat)
    # ------------------------------------------------ Ylva: wild hair under a wolf's head
    def face(m):
        H(m, 'skin2', '2b2320', .75, jw=.9, chin=.9, neck=.85, cheek=.95, bt=1.35, iris='c08a2a'); L(m, 'hide', mat='leather'); m.bone = 'head'
        for i in range(3): m.rod((.06 + .014 * i, -.156 + .012 * i, 1.505 - .012 * i), (.115, -.118 + .008 * i, 1.492 - .016 * i), .005, 'a8322d', seg=4, mat='skin'); m.rod((-.06 - .014 * i, -.156 + .012 * i, 1.505 - .012 * i), (-.115, -.118 + .008 * i, 1.492 - .016 * i), .005, 'a8322d', seg=4, mat='skin')
    part('face_ylva', face); part('hair_ylva', lambda m: (lambda s: (cap_hair(s, m, locks=30, L=.16, vol=1.06, fringe=5), s.into(m, 1900, .0125, .012)))(Sculpt(.03)))
    def tail(m):
        s = Sculpt(.025); R = m.rng
        for i in range(12):
            a = -2.0 + 4.0 * i / 11; p = Vector((S(a) * .15, Co(a) * .12 + .03, 1.45)); s.cap(p, p + Vector((S(a) * .06, Co(a) * .05, -R.uniform(.14, .24))), .038, .01, 'white', 'head', k=.016, mat='fur', ts=2.4)
        s.into(m, 1100, .0125, .012); m.bone = 'head'; m.ico(.012, (.19, -.02, 1.3), 'bone'); m.ico(.012, (-.18, -.03, 1.33), 'red')
    part('tail_ylva', tail)
    def hat(m):
        s = Sculpt(.035); s.bone = 'head'; s.ell((0, .02, 1.67), (.185, .195, .14), 'stone2', **FUR); s.cap((0, -.08, 1.735), (0, -.235, 1.7), .1, .055, 'stone2', k=.05, **FUR); s.cap((0, -.14, 1.7), (0, -.24, 1.685), .06, .042, 'stone3', k=.03, **FUR); s.box((0, -.06, 1.5), (.6, .7, .23), 'stone2', k=.012, sub=True)
        for _, q in SIDES: s.cap((q * .1, .02, 1.78), (q * .14, .03, 1.92), .05, .012, 'stone2', k=.02, **FUR); s.cap((q * .17, .06, 1.6), (q * .18, .06, 1.38), .05, .035, 'stone2', k=.03, **FUR)
        s.cap((0, .16, 1.6), (0, .2, 1.36), .12, .1, 'stonedk', k=.04, **FUR); s.into(m, 2000, .0145, .01); m.bone = 'head'; m.ico(.024, (0, -.285, 1.712), 'black', (1.1, .8, .8)); [m.ico(.014, (q * .052, -.172, 1.77), 'gold', glow=.25) for _, q in SIDES]; [m.rod((q * (.02 + .02 * i), -.262 + .02 * i, 1.662), (q * (.02 + .02 * i), -.266 + .02 * i, 1.632), .007, 'bone', r2=.001, seg=5) for _, q in SIDES for i in range(3)]
    part('hat_ylva', hat)
    def coat(m):
        C(m, 'hide', 'stone2', None, z0=.68, w=.95, belt='rope', mat='leather', cm='fur', fl=1.06); s = Sculpt(.045); s.ell((0, .03, 1.225), (.27, .18, .1), 'stone2', 'spine', **FUR); s.cap((0, .14, 1.16), (0, .19, .74), .16, .13, 'stone2', 'spine', k=.05, **FUR); s.box((0, -.12, .9), (.9, .42, .5), 'stone2', 'spine', k=.03, sub=True); s.ell((0, -.02, 1.35), (.115, .115, .1), 'stone2', 'spine', k=.02, sub=True); s.cap((0, .22, .74), (.04, .3, .45), .07, .03, 'stone3', 'hips', k=.04, **FUR)
        for n, q in SIDES: s.cap((q * .13, -.1, 1.2), (q * .1, -.165, 1.02), .05, .028, 'stone2', 'spine', k=.03, **FUR)
        s.into(m, 2000, .0165, .035); m.bone = 'spine'; [m.rod((x, -.188, 1.14 - .02 * abs(i - 2)), (x * 1.05, -.2, 1.08 - .02 * abs(i - 2)), .009, 'bone', r2=.002, seg=5) for i, x in enumerate((-.06, -.03, 0, .03, .06))]; m.rod((-.1, -.17, 1.17), (.1, -.17, 1.17), .005, 'rope', seg=4)
        for n, q in SIDES: m.bone = 'fore' + n; [m.cyl(.07, .07, .012, (q * .3, -.003, .84 + .035 * i), 'rope', (0, q * 6, 0), seg=10) for i in range(3)]
    part('coat_ylva', coat)
    # ------------------------------------------------ Roald: fur ruff, goggles, flags sewn on
    part('face_roald', lambda m: (H(m, 'skin2', 'a87a45', 1.4, jw=1.0, chin=1.15, cheek=.85, blush='cf7f66', bt=1.2, iris='7fa9c4'), L(m, 'furlt', mat='leather')))
    part('hair_roald', lambda m: (lambda s: (cap_hair(s, m, locks=10, L=.055, vol=.97), s.into(m, 1200, .0125, .012)))(Sculpt(.03)))
    def beard(m): s = beard_(m, .78, .02, mous=1.0); [s.cap((q * .066, -.158, 1.437), (q * .11, -.135, 1.462), .012, .005, 'white', 'head', k=.01, mat='fur', ts=2.4) for _, q in SIDES]; s.into(m, 900, .0105, .012); m.bone = 'head'; R = m.rng; [m.ico(.007, (R.uniform(-.08, .08), -.158 + R.uniform(0, .02), 1.385 + R.uniform(-.01, .02)), 'snow') for i in range(8)]
    part('beard_roald', beard)
    def hat(m):
        s = Sculpt(.03); s.bone = 'head'; s.mat = 'leather'; s.ell((0, .03, 1.6), (.19, .2, .19), 'leather', ts=1.8); s.ell((0, -.15, 1.53), (.14, .2, .155), 'leather', k=.012, sub=True); s.cap((0, .03, 1.5), (0, .02, 1.28), .15, .12, 'leather', sub=True, k=.01); s.box((0, 0, 1.24), (.7, .7, .16), 'leather', k=.02, sub=True)
        for i in range(18): a, b = i * .349, (i + 1) * .349; s.cap((S(a) * .17, -.095, 1.535 + Co(a) * .175), (S(b) * .17, -.095, 1.535 + Co(b) * .175), .05, .05, 'furlt', k=.018, **FUR)
        s.into(m, 2600, .0145, .01); m.bone = 'head'
        for _, q in SIDES: m.cyl(.046, .046, .035, (q * .055, -.178, 1.665), 'irondk', (72, 0, 0), seg=14); m.cyl(.036, .036, .038, (q * .055, -.182, 1.666), 'ember', (72, 0, 0), seg=14, glow=.12); m.rod((q * .1, -.16, 1.665), (q * .185, -.03, 1.665), .014, 'leather2', seg=6)
        m.rod((-.012, -.185, 1.668), (.012, -.185, 1.668), .01, 'irondk', seg=6)
    part('hat_roald', hat)
    def coat(m):
        C(m, 'leather', 'furlt', 'furlt', z0=.56, w=1.1, fl=1.12, mat='leather', sl=1.12, collar='furlt', cm='fur', tris=3600, belt='red'); m.bone = 'spine'; m.box((.075, .012, .055), (.11, -.166, 1.13), 'red', (4, 0, 0), bevel=.002, mat='weave'); m.box((.075, .014, .012), (.11, -.167, 1.13), 'white', (4, 0, 0), mat='weave'); m.box((.012, .014, .055), (.098, -.167, 1.13), 'white', (4, 0, 0), mat='weave'); m.box((.075, .0155, .006), (.11, -.167, 1.13), 'navy', (4, 0, 0), mat='weave'); m.box((.006, .0155, .055), (.098, -.167, 1.13), 'navy', (4, 0, 0), mat='weave')
        [m.rod((q * .02, -.15, 1.25), (q * .03, -.185, 1.12), .006, 'rope', seg=5) for _, q in SIDES]; m.rod((-.1, -.12, 1.27), (-.11, -.18, 1.03), .007, 'rope', seg=5); m.cyl(.034, .034, .016, (-.11, -.186, 1.0), 'gold', (86, 0, 0), seg=14); m.cyl(.028, .028, .018, (-.11, -.188, 1.0), 'white', (86, 0, 0), seg=14)
    part('coat_roald', coat)
