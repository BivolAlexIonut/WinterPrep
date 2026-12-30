"""Layers of clothes: trousers, cloaks, masks, and the coats, hats, gloves and boots that came with them.
Each garment is drawn once: worn on the shared skeleton, and lying down as a picture for the pack."""
import math
from lib import *
from sculpt import Sculpt
import chars as c
S, Co, PI = math.sin, math.cos, math.pi
SIDES = (('L', 1), ('R', -1))
FUR = dict(mat='fur', rough=.013, freq=28, ts=2.4)
c.DYE.update(
    legs_wadmal=(('wooddark',), ('cream',)), legs_hide=(('hide',), ('furlt',)), legs_seal=(('stonedk',), ('white',)), legs_polar=(('white',), ('snow',)), legs_mail=(('leather2',), ()),
    cloak_wool=(('navy',), ('red',)), cloak_oil=(('yellow',), ('wooddark',)), cloak_wolf=(('stone2',), ('leather',)), cloak_hunt=(('turf2',), ('leather',)), cloak_feather=(('white',), ('stone3',)),
    mask_scarf=(('red',), ('cream',)), mask_fur=(('leather',), ('furlt',)), mask_goggles=(('leather',), ()), mask_war=((), ('gold',)),
    hat_hood=(('leather',), ('furlt',)), hat_wolf=((), ('red',)), hat_coif=((), ('leather',)), glove_archer=(('leather',), ('leather2',)), glove_iron=((), ('leather2',)), mitt_seal=(('stonedk',), ('white',)),
    boot_komag=(('hide',), ('red',)), boot_iron=(('leather2',), ('leather',)),
    coat_gab=(('green',), ('furlt',)), coat_quilt=(('cream',), ('leather',)), coat_down=(('red',), ('furlt',)), coat_wolf=(('leather2',), ('stone2',)), coat_lamel=(('red2',), ('leather',)))

def ring(s, rx, ry, z, r, col, bone, n=16, cy=.005, k=.012, **kw):
    for i in range(n): a, b = i * 2 * PI / n, (i + 1) * 2 * PI / n; s.cap((S(a) * rx, Co(a) * ry + cy, z), (S(b) * rx, Co(b) * ry + cy, z), r, r, col, bone, k=k, **kw)
def legs(m, col, r=1.0, low=.27, mat='weave', tris=1700, waist=True, cuff=None, cm='fur', **q):
    s = Sculpt(.045); s.mat = mat; kw = dict(ts=1.6, rough=q.get('rough', .006), freq=q.get('freq', 15))
    if waist: s.ell((0, .005, .79), (.186 * r, .14 * r, .125), col, 'hips', **kw)
    for n, x in SIDES:
        s.cap((x * .097, .005, .745), (x * .112, 0, .43), .115 * r, .092 * r, col, 'leg' + n, k=.04, **kw); s.cap((x * .113, 0, .42), (x * .117, .01, low), .096 * r, .098 * r, col, 'shin' + n, k=.03, **kw)
        if cuff: s.cap((x * .117, .01, low + .03), (x * .117, .01, low - .012), .104 * r, .106 * r, cuff, 'shin' + n, k=.012, mat=cm, rough=.009 if cm == 'fur' else .002, freq=30, ts=2)
    s.into(m, tris, .0155, .03)
def shell(m, col, mat, long=.42, wide=1.0, half=80, edge=None, em='weave', ripple=.014):
    """a cloak: closed round the neck, off the arms, and hanging free behind"""
    Z = [1.325, 1.285, 1.225, 1.16, 1.06, .95, .84, .73, .62, .52, long]; X = [.112, .175, .262, .3, .305, .31, .318, .326, .335, .343, .35]; Y = [.105, .135, .175, .2, .215, .228, .242, .256, .27, .284, .298]; H = [172, 168, 150, 118, 92, half + 4, half + 2, half, half, half, half]; n = 26; V, F = [], []
    for j, z in enumerate(Z):
        f = max(0, j - 3) / 7
        for i in range(n + 1): a = math.radians(H[j]) * (i / n * 2 - 1); w = ripple * f * S(a * 11 + j * .35); V.append((S(a) * (X[j] * wide + w), Co(a) * (Y[j] * wide + w) + .012, z + (.012 * S(a * 5) if j == len(Z) - 1 else 0)))
    for j in range(len(Z) - 1): F += [(j * (n + 1) + i, j * (n + 1) + i + 1, (j + 1) * (n + 1) + i + 1, (j + 1) * (n + 1) + i) for i in range(n)]
    m.bone = 'spine'; m.poly(V, F, col, two=True, mat=mat)
    if edge:
        R = lambda j, i: V[j * (n + 1) + i]
        for a, b in [(R(j, q), R(j + 1, q)) for j in range(1, len(Z) - 1) for q in (0, n)] + [(R(len(Z) - 1, i), R(len(Z) - 1, i + 1)) for i in range(n)]: m.rod(a, b, .011, edge, seg=5, mat=em)
    return V, n
def pin(m, col='gold', y=-.175, z=1.235): m.bone = 'spine'; m.cyl(.034, .034, .014, (0, y + .008, z), col, (90, 0, 0), seg=16); m.ico(.013, (0, y - .008, z), 'amber' if 'amber' in C else 'cloud'); [m.rod((x * .09, y + .055, z + .03), (x * .025, y + .004, z), .009, 'rope', seg=5) for x in (-1, 1)]

# ---------------------------------------------------------------- legs
def legs_wadmal(m):
    legs(m, 'wooddark', 1.04, .4); s = Sculpt(.03); s.mat = 'knit'
    for n, x in SIDES: s.cap((x * .113, 0, .42), (x * .117, .01, .235), .09, .088, 'cream', 'shin' + n, ts=2.2)
    s.into(m, 600, .0145, .02)
    for n, x in SIDES: m.bone = 'shin' + n; [m.rod((x * .113 + S(a) * .096, Co(a) * .096, .405), (x * .113 + S(a + .7) * .096, Co(a + .7) * .096, .405), .012, 'red', seg=5) for a in [i * .7 for i in range(9)]]; m.ico(.014, (x * .113 + x * .098, -.01, .4), 'gold')
def legs_hide(m): legs(m, 'hide', 1.06, .27, 'fur', 1900, cuff='furlt', rough=.01, freq=24)
def legs_seal(m):
    legs(m, 'stonedk', 1.02, .27, 'leather', 1600, cuff='white', rough=.003)
    for n, x in SIDES: m.bone = 'leg' + n; [m.box((.05, .012, .08), (x * (.105 + .003 * i), -.108 + .008 * i, .62 - .1 * i), 'white', bevel=.004, mat='fur') for i in range(2)]
def legs_polar(m): legs(m, 'white', 1.14, .25, 'fur', 2100, cuff='snow', rough=.014, freq=24)
def legs_mail(m):
    legs(m, 'leather2', 1.0, .27, 'leather', 1300); s = Sculpt(.03); s.mat = 'metal'
    for n, x in SIDES: s.cap((x * .099, .003, .74), (x * .112, 0, .5), .124, .104, 'stone2', 'leg' + n, ts=3, rough=.002); s.ell((x * .115, -.058, .43), (.062, .05, .07), 'steel', 'shin' + n, k=.01, ts=2); s.cap((x * .116, -.034, .36), (x * .118, -.02, .25), .084, .08, 'steel', 'shin' + n, k=.01, ts=2)
    s.into(m, 1100, .0145, .012)
# ---------------------------------------------------------------- over the shoulders
def cloak_wool(m):
    shell(m, 'navy', 'weave', .4, edge='red'); s = Sculpt(.03); ring(s, .128, .118, 1.3, .032, 'navy', 'spine', 14, .012, mat='weave', ts=2); s.into(m, 500, .0135, .02); pin(m)
def cloak_oil(m):
    shell(m, 'yellow', 'leather', .5, 1.03, 84, 'wooddark', 'leather', .006); s = Sculpt(.03); s.mat = 'leather'; s.ell((0, .15, 1.3), (.15, .09, .1), 'yellow', 'spine', ts=1.8); s.ell((0, .12, 1.36), (.1, .07, .06), 'yellow', 'spine', k=.03, sub=True); ring(s, .124, .114, 1.3, .028, 'yellow', 'spine', 14, .012, mat='leather', ts=2); s.into(m, 700, .0135, .02); m.bone = 'spine'; [m.cyl(.014, .014, .012, (0, -.158 + .004 * i, 1.26 - .035 * i), 'wooddark', (90, 0, 0), seg=8) for i in range(2)]
def cloak_wolf(m):
    s = Sculpt(.045); f = dict(ts=2.2, rough=.016, freq=24, mat='fur'); s.ell((0, .03, 1.235), (.29, .2, .1), 'stone2', 'spine', **f); s.cap((0, .15, 1.15), (0, .21, .66), .19, .17, 'stone2', 'spine', k=.06, **f); s.box((0, -.12, .85), (.9, .46, .62), 'stone2', 'spine', k=.04, sub=True); s.ell((0, -.03, 1.36), (.12, .12, .1), 'stone2', 'spine', k=.02, sub=True); s.cap((0, .27, .68), (.05, .32, .34), .075, .03, 'stone3', 'spine', k=.05, **f)
    for n, q in SIDES: s.cap((q * .15, -.1, 1.23), (q * .13, -.19, .96), .055, .03, 'stone2', 'spine', k=.03, **f)
    s.ell((.215, -.03, 1.345), (.085, .1, .07), 'stone2', 'spine', k=.03, **f); s.cap((.225, -.1, 1.33), (.235, -.215, 1.305), .055, .032, 'stone3', 'spine', k=.03, **f); [s.cap((.215 + q * .05, .0, 1.39), (.215 + q * .07, .015, 1.465), .03, .008, 'stone2', 'spine', k=.015, **f) for _, q in SIDES]
    s.into(m, 2600, .0165, .035); m.bone = 'spine'; m.ico(.018, (.236, -.246, 1.31), 'black', (1.1, .8, .8)); [m.ico(.011, (.225 + q * .036, -.125, 1.372), 'gold', glow=.3) for _, q in SIDES]; m.rod((-.13, -.21, 1.17), (.13, -.21, 1.17), .012, 'leather', seg=6); [m.rod((x, -.222, 1.165), (x * 1.05, -.232, 1.115), .008, 'bone', r2=.002, seg=5) for x in (-.05, 0, .05)]
def cloak_hunt(m):
    V, n = shell(m, 'turf2', 'weave', .52, .98, 82); R = m.rng; m.bone = 'spine'; s = Sculpt(.03); s.mat = 'weave'; s.ell((0, .14, 1.31), (.15, .1, .1), 'turf2', 'spine', ts=1.8); s.ell((0, .11, 1.37), (.1, .075, .06), 'turf2', 'spine', k=.03, sub=True); ring(s, .124, .114, 1.3, .03, 'turf2', 'spine', 14, .012, mat='weave', ts=2); s.into(m, 700, .0135, .02); m.bone = 'spine'
    for i in range(46):
        j = R.randrange(2, 10); q = R.randrange(1, n); p = Vector(V[j * (n + 1) + q]); o = Vector((p.x, p.y, 0)).normalized()
        if i % 3: m.box((.022 + .02 * R.random(), .007, .1 + .07 * R.random()), p + o * .014, ('turf', 'moss' if 'moss' in C else 'leaf', 'bark2', 'dead')[i % 4], (R.uniform(-14, 14), 0, math.degrees(math.atan2(p.y, p.x)) + 90), mat='straw')
        else: m.ico(.03, p + o * .008, ('leaf', 'turf', 'turf2')[i % 3], (1.2, 1.2, .8), jitter=.4, mat='leaf')
    pin(m, 'bone')
def cloak_feather(m):
    V, n = shell(m, 'white', 'weave', .44, .98, 82); m.bone = 'spine'
    for j in range(9, 1, -1):
        for i in range(j % 2, n, 2): p, q = Vector(V[j * (n + 1) + i]), Vector(V[(j + 1) * (n + 1) + i] if j < 10 else V[j * (n + 1) + i]); o = Vector((p.x, p.y, 0)).normalized(); t = Vector((-o.y, o.x, 0)) * .031; e = q + (q - p) * .25; col = 'stone3' if j > 7 else 'stone' if (i + j) % 7 == 0 else 'white'; m.poly([p - t + o * .008, p + t + o * .008, p.lerp(e, .7) + t * .9 + o * .024, e + o * .02, p.lerp(e, .7) - t * .9 + o * .024], [(0, 1, 2, 3, 4)], col, two=True, mat='fur')
    s = Sculpt(.03); ring(s, .13, .12, 1.305, .046, 'white', 'spine', 14, .012, **FUR); s.into(m, 700, .0135, .02); pin(m, 'steel')
# ---------------------------------------------------------------- the face
def mask_scarf(m):
    s = Sculpt(.022); s.mat = 'knit'; s.ell((0, -.045, 1.432), (.137, .152, .074), 'red', 'head', ts=2.2); s.ell((0, -.03, 1.395), (.142, .14, .06), 'red', 'head', ts=2.2)
    for z in (1.4, 1.44, 1.475): ring(s, .143 if z < 1.47 else .152, .15 if z < 1.47 else .158, z, .017, 'cream' if z == 1.44 else 'red', 'head', 16, -.012, k=.008, mat='knit', ts=2.2)
    s.cap((.06, .13, 1.4), (.1, .19, 1.26), .036, .045, 'red', 'spine', k=.02, ts=2.2); s.into(m, 1300, .0125, .012)
def mask_fur(m):
    s = Sculpt(.025); s.ell((0, -.012, 1.5), (.176, .184, .155), 'leather', 'head', mat='leather', ts=2); s.box((0, -.2, 1.533), (.23, .1, .032), 'leather', 'head', k=.008, sub=True); s.box((0, .16, 1.5), (.5, .2, .5), 'leather', 'head', k=.02, sub=True)
    for i in range(18): a = i * 2 * PI / 18; s.cap((S(a) * .158, -.045 - .02 * abs(Co(a)), 1.505 + Co(a) * .135), (S(a + .35) * .158, -.045 - .02 * abs(Co(a + .35)), 1.505 + Co(a + .35) * .135), .033, .033, 'furlt', 'head', k=.012, **FUR)
    s.into(m, 1500, .0125, .01); m.bone = 'head'; [m.rod((q * .03, -.195, 1.44), (q * .03, -.198, 1.415), .004, 'rope', seg=4) for q in (-1, 0, 1)]
def mask_goggles(m):
    m.bone = 'head'; n = 22
    for i in range(n): a, b = i * 2 * PI / n, (i + 1) * 2 * PI / n; (Co(a) < -.55 and Co(b) < -.55) or m.rod((S(a) * .162, Co(a) * .17 + .008, 1.55), (S(b) * .162, Co(b) * .17 + .008, 1.55), .012, 'leather', seg=5)
    for i in range(12):
        a, b = -1.0 + i / 6, -1.0 + (i + 1) / 6; p, q = Vector((S(a) * .15, -Co(a) * .188 + .004, 1.537)), Vector((S(b) * .15, -Co(b) * .188 + .004, 1.537)); mid = (p + q) / 2; r = (0, 0, math.degrees(math.atan2(q.y - p.y, q.x - p.x)))
        for z, h in ((.022, .026), (-.022, .026)): m.box(((q - p).length * 1.12, .02, h), mid + Vector((0, 0, z)), 'bone', r, bevel=.005)
        m.box(((q - p).length * 1.12, .012, .02), mid, 'black', r)
    m.box((.03, .03, .05), (0, -.186, 1.525), 'bone', bevel=.008)
def mask_war(m):
    s = Sculpt(.018); s.mat = 'metal'; s.ell((0, -.004, 1.52), (.172, .19, .15), 'steel', 'head', ts=2); s.box((0, .12, 1.5), (.5, .3, .5), 'steel', 'head', k=.01, sub=True); s.box((0, -.1, 1.68), (.6, .4, .16), 'steel', 'head', k=.01, sub=True); [s.ell((q * .067, -.18, 1.532), (.047, .07, .036), 'steel', 'head', k=.006, sub=True) for _, q in SIDES]; s.box((0, -.2, 1.41), (.085, .2, .1), 'steel', 'head', k=.012, sub=True); s.into(m, 1300, .0115, .01); m.bone = 'head'
    for _, q in SIDES: [m.rod((q * .067 + S(a) * .05, -.186 + abs(S(a) * .02), 1.532 + Co(a) * .04), (q * .067 + S(a + .45) * .05, -.186 + abs(S(a + .45) * .02), 1.532 + Co(a + .45) * .04), .008, 'gold', seg=5) for a in [i * .45 for i in range(14)]]
    m.box((.026, .024, .1), (0, -.203, 1.52), 'gold', (6, 0, 0), bevel=.007); [m.rod((q * .02, -.198, 1.585), (q * .115, -.155, 1.59), .011, 'gold', r2=.006, seg=6) for _, q in SIDES]
# ---------------------------------------------------------------- heads
def hat_hood(m):
    s = Sculpt(.035); s.bone = 'head'; s.ell((0, .035, 1.585), (.205, .215, .215), 'leather', mat='leather', ts=1.8, rough=.004); s.cap((0, .1, 1.45), (0, .1, 1.33), .16, .17, 'leather', 'head', k=.04, mat='leather', ts=1.8); s.ell((0, -.15, 1.53), (.132, .22, .158), 'leather', k=.012, sub=True); s.cap((0, .02, 1.5), (0, .0, 1.26), .145, .13, 'leather', sub=True, k=.01); s.box((0, 0, 1.24), (.8, .8, .14), 'leather', k=.02, sub=True)
    for i in range(20): a, b = i * 2 * PI / 20, (i + 1) * 2 * PI / 20; s.cap((S(a) * .15, -.15 - .015 * Co(a), 1.535 + Co(a) * .175), (S(b) * .15, -.15 - .015 * Co(b), 1.535 + Co(b) * .175), .044, .044, 'furlt', k=.015, **FUR)
    s.into(m, 2300, .0145, .01)
def hat_wolf(m):
    s = Sculpt(.035); s.bone = 'head'; s.ell((0, .02, 1.67), (.187, .197, .142), 'stonedk', **FUR); s.cap((0, -.08, 1.735), (0, -.235, 1.7), .1, .055, 'stonedk', k=.05, **FUR); s.cap((0, -.14, 1.7), (0, -.25, 1.685), .06, .042, 'stone3', k=.03, **FUR); s.box((0, -.06, 1.5), (.6, .7, .23), 'stone2', k=.012, sub=True)
    for _, q in SIDES: s.cap((q * .1, .02, 1.78), (q * .14, .03, 1.93), .05, .012, 'stonedk', k=.02, **FUR); s.cap((q * .17, .06, 1.6), (q * .185, .02, 1.3), .055, .035, 'stone2', k=.03, **FUR)
    s.cap((0, .16, 1.6), (0, .2, 1.34), .13, .11, 'stonedk', k=.04, **FUR); s.into(m, 2100, .0145, .01); m.bone = 'head'; m.ico(.025, (0, -.295, 1.71), 'black', (1.1, .8, .8)); [m.ico(.015, (q * .052, -.172, 1.772), 'flame', glow=.5) for _, q in SIDES]; [m.rod((q * (.02 + .02 * i), -.27 + .02 * i, 1.66), (q * (.02 + .02 * i), -.274 + .02 * i, 1.622), .008, 'bone', r2=.001, seg=5) for _, q in SIDES for i in range(3)]
    for i in range(18): a, b = i * 2 * PI / 18, (i + 1) * 2 * PI / 18; Co(a) < -.8 or m.rod((S(a) * .186, Co(a) * .19 + .02, 1.628), (S(b) * .186, Co(b) * .19 + .02, 1.628), .012, 'red', seg=5, mat='weave')
def hat_coif(m):
    s = Sculpt(.03); s.bone = 'head'; s.mat = 'metal'; q = dict(ts=3.2, rough=.0025, freq=40); s.ell((0, .02, 1.59), (.183, .192, .2), 'stone2', **q); s.cap((0, .03, 1.44), (0, .02, 1.31), .15, .2, 'stone2', 'spine', k=.04, **q); s.ell((0, -.165, 1.525), (.115, .15, .125), 'stone2', k=.01, sub=True); s.cap((0, .02, 1.48), (0, .02, 1.2), .125, .15, 'stone2', sub=True, k=.01); s.box((0, 0, 1.2), (.8, .8, .15), 'stone2', k=.02, sub=True); s.into(m, 1700, .0145, .01); m.bone = 'head'
    for i in range(22): a, b = i * 2 * PI / 22, (i + 1) * 2 * PI / 22; m.rod((S(a) * .112, -.156 - .022 * Co(a), 1.525 + Co(a) * .124), (S(b) * .112, -.156 - .022 * Co(b), 1.525 + Co(b) * .124), .011, 'leather', seg=5)
# ---------------------------------------------------------------- hands and feet
def glove_archer(m):
    c.hands_(m, 'leather', 'leather2', 'leather', cm='leather', r=1.07)
    for n, q in SIDES: m.bone = 'fore' + n; m.box((.03, .1, .16), (q * .362, -.004, .84), 'leather2', (0, q * 5, 0), bevel=.012); [m.rod((q * .306 + S(a) * .068, Co(a) * .068, z), (q * .306 + S(a + .8) * .068, Co(a + .8) * .068, z), .006, 'rope', seg=4) for z in (.79, .85, .9) for a in [i * .8 for i in range(8)]]
def glove_iron(m):
    c.hands_(m, 'leather2', 'leather2', 'leather', cm='leather', r=1.08); s = Sculpt(.014); s.mat = 'metal'
    for n, q in SIDES: h = 'hand' + n if 'hand' + n in c.HB else 'fore' + n; [s.box((q * (.35 - .002 * i), -.012 - .006 * i, .715 - .03 * i), (.022, .09 - .008 * i, .032), 'steel', h, e=.006, k=.004, ts=2) for i in range(4)]; s.cap((q * .309, -.004, .775), (q * .303, -.003, .9), .076, .088, 'steel', 'fore' + n, k=.006, ts=2)
    s.into(m, 1000, .0105, .01)
    for n, q in SIDES: m.bone = 'fore' + n; [m.rod((q * .303 + S(a) * .09, Co(a) * .09, .905), (q * .303 + S(a + .5) * .09, Co(a + .5) * .09, .905), .009, 'gold', seg=5) for a in [i * .5 for i in range(13)]]
def mitt_seal(m): c.hands_(m, 'stonedk', 'white', 'leather', cm='fur', r=1.2)
def boot_komag(m):
    c.boots_(m, 'hide', 'red', .3, cm='weave'); s = Sculpt(.02)
    for n, q in SIDES: s.cap((q * .122, -.2, .055), (q * .122, -.245, .1), .036, .016, 'hide', 'shin' + n, k=.02, mat='leather', ts=2); s.cap((q * .122, -.245, .1), (q * .122, -.225, .13), .016, .008, 'hide', 'shin' + n, k=.01, mat='leather', ts=2)
    s.into(m, 300, .0105, .01)
    for n, q in SIDES: m.bone = 'shin' + n; [m.rod((q * .117 + S(a) * .092, Co(a) * .092 + .012, z), (q * .117 + S(a + .6) * .092, Co(a + .6) * .092 + .012, z), .008, co, seg=4, mat='weave') for z, co in ((.27, 'yellow'), (.25, 'blue'), (.23, 'yellow')) for a in [i * .6 for i in range(11)]]
def boot_iron(m):
    c.boots_(m, 'leather2', 'leather', .33, cm='leather'); s = Sculpt(.015); s.mat = 'metal'
    for n, q in SIDES: s.ell((q * .122, -.168, .066), (.063, .064, .052), 'steel', 'shin' + n, ts=2); s.box((q * .12, -.1, .0), (.3, .4, .05), 'steel', 'shin' + n, k=.004, sub=True); s.cap((q * .117, -.062, .16), (q * .117, -.066, .3), .044, .05, 'steel', 'shin' + n, k=.008, ts=2)
    s.into(m, 700, .0105, .01)
    for n, q in SIDES: m.bone = 'shin' + n; [m.rod((q * (.121 + x), y, .012), (q * (.121 + x), y, -.012), .009, 'steel', r2=.003, seg=5) for x in (-.035, .035) for y in (-.17, -.09, .04)]; [m.box((.17, .19, .022), (q * .117, .012, z), 'leather', bevel=.006) for z in (.18, .26)]
# ---------------------------------------------------------------- bodies
def coat_gab(m):
    c.coat_(m, 'green', 'furlt', None, z0=.56, w=1.07, belt='leather', collar='furlt', hood='green', cm='fur', sl=1.1, fl=1.1, tris=3300, rough=.005); m.bone = 'spine'; m.box((.2, .024, .13), (0, -.16, 1.06), 'green', (4, 0, 0), bevel=.012, mat='weave'); m.box((.2, .028, .04), (0, -.17, 1.112), 'leather', (4, 0, 0), bevel=.008); [m.ico(.012, (q * .06, -.188, 1.1), 'bone') for _, q in SIDES]; m.bone = 'hips'; [m.box((.12, .024, .13), (q * .115, -.182, .74), 'green', (0, 0, q * 14), bevel=.012, mat='weave') or m.box((.124, .028, .04), (q * .115, -.188, .79), 'leather', (0, 0, q * 14), bevel=.008) for _, q in SIDES]
def coat_quilt(m):
    c.coat_(m, 'cream', 'leather', None, z0=.58, w=1.09, belt='leather2', collar='cream', cm='weave', sl=1.16, fl=1.1, tris=3200, rough=.003); m.bone = 'spine'
    for i in range(22):
        a = i * 2 * PI / 22; P = [(.216, .184, .6), (.222, .182, .78), (.212, .172, .9), (.228, .172, 1.05), (.232, .152, 1.19)]
        for (x, y, z), (u, v, w) in zip(P, P[1:]): m.bone = 'hips' if z < .8 else 'spine'; m.rod((S(a) * x * 1.05, Co(a) * y * 1.05 + .003, z), (S(a) * u * 1.05, Co(a) * v * 1.05 + .003, w), .0055, 'straw', seg=4, mat='weave')
    m.bone = 'spine'; [m.box((.05, .012, .012), (.02, -.187, .97 + .06 * i), 'leather2', bevel=.004) for i in range(5)]
def coat_down(m):
    c.coat_(m, 'red', 'furlt', None, z0=.62, w=1.1, collar=None, hood='red', cm='fur', sl=1.14, fl=1.1, tris=3000, rough=.004); s = Sculpt(.022); s.mat = 'weave'; q = dict(ts=1.8, k=.02)
    for z, rx, ry, b in ((.68, .19, .155, 'hips'), (.765, .195, .158, 'hips'), (.85, .198, .158, 'hips'), (.935, .196, .154, 'spine'), (1.02, .2, .154, 'spine'), (1.105, .204, .15, 'spine'), (1.185, .2, .135, 'spine')): ring(s, rx, ry, z, .05, 'red', b, 16, .003, **q)
    for n, x in SIDES: [s.ell((x * (.214 + .098 * t), 0, 1.17 - .37 * t), (.096 - .016 * t, .1 - .016 * t, .05), 'red', ('arm' if t < .55 else 'fore') + n, **q) for t in (0, .17, .34, .52, .7, .87)]
    ring(s, .14, .135, 1.31, .055, 'furlt', 'spine', 14, .035, k=.02, **FUR); s.into(m, 4200, .0155, .03); m.bone = 'spine'; m.box((.016, .012, .56), (0, -.212, .93), 'gold', (1, 0, 0), mat='metal'); m.bone = 'hips'; m.box((.03, .014, .02), (0, -.218, .66), 'gold')
def coat_wolf(m):
    c.coat_(m, 'leather2', 'stone2', 'stone2', z0=.6, w=1.08, belt='leather', mat='leather', collar=None, cm='fur', sl=1.1, fl=1.12, tris=3000); s = Sculpt(.045); f = dict(ts=2.2, rough=.016, freq=24, mat='fur'); s.ell((0, .02, 1.225), (.275, .185, .1), 'stone2', 'spine', **f); s.ell((0, -.02, 1.36), (.115, .115, .1), 'stone2', 'spine', k=.02, sub=True); s.cap((0, .12, 1.15), (0, .16, .95), .15, .1, 'stone2', 'spine', k=.05, **f)
    for n, q in SIDES: s.ell((q * .215, .01, 1.225), (.125, .13, .1), 'stonedk', 'arm' + n, **f); s.cap((q * .1, -.12, 1.2), (q * .05, -.18, 1.03), .05, .03, 'stone2', 'spine', k=.03, **f)
    s.into(m, 2300, .0165, .035); m.bone = 'spine'; [m.rod((x, -.2 + .01 * abs(i - 3), 1.12 + .012 * abs(i - 3)), (x * 1.05, -.212 + .01 * abs(i - 3), 1.055 + .014 * abs(i - 3)), .009, 'bone', r2=.002, seg=5) for i, x in enumerate((-.09, -.06, -.03, 0, .03, .06, .09))]; m.rod((-.12, -.17, 1.16), (0, -.202, 1.12), .006, 'rope', seg=4); m.rod((0, -.202, 1.12), (.12, -.17, 1.16), .006, 'rope', seg=4); m.bone = 'hips'; [m.cyl(.028, .028, .012, (q * .13, -.185, .84), 'steel', (90, 0, 0), seg=10) for _, q in SIDES]
def coat_lamel(m):
    c.coat_(m, 'red2', 'leather', 'leather', z0=.54, w=1.04, belt=None, cm='leather', collar='leather', sl=1.06, fl=1.12, tris=2600)
    for j in range(8):
        z = 1.165 - .068 * j; rx, ry = (.232, .174) if z > 1.0 else (.234, .192) if z > .82 else (.25, .208); m.bone = 'spine' if z > .82 else 'hips'
        if z < .66: continue
        for i in range(20): a = (i + .5 * (j % 2)) * 2 * PI / 20; m.box((.066, .012, .078), (S(a) * rx, Co(a) * ry + .003, z), 'steel' if (i + j) % 5 else 'stone3', (5 * Co(a), -5 * S(a), -math.degrees(a)), mat='metal')
        if j < 7: [m.rod((S(a) * (rx + .008), Co(a) * (ry + .008) + .003, z + .024), (S(a + .32) * (rx + .008), Co(a + .32) * (ry + .008) + .003, z + .024), .005, 'red', seg=4, mat='weave') for a in [i * .3142 for i in range(20)]]
    for n, q in SIDES: m.bone = 'arm' + n; [m.box((.02, .15 - .012 * k, .06), (q * (.262 + .024 * k), 0, 1.215 - .052 * k), 'steel', (0, q * (-38 + 11 * k), 0), bevel=.004, mat='metal') for k in range(4)]; m.ico(.05, (q * .215, 0, 1.262), 'steel', (1.3, 1.5, .5), mat='metal')
    m.bone = 'spine'; [m.rod((S(a) * .244, Co(a) * .2, .86), (S(a + .35) * .244, Co(a + .35) * .2, .86), .02, 'leather2', seg=6) for a in [i * .35 for i in range(18)]]; m.box((.07, .024, .06), (0, -.222, .86), 'gold', bevel=.01)
PARTS = {k: v for k, v in dict(globals()).items() if k.split('_')[0] in ('legs', 'cloak', 'mask', 'hat', 'glove', 'mitt', 'boot', 'coat') and '_' in k and callable(v)}
def attire(part):
    for k, f in PARTS.items(): part(k, f)
# ---------------------------------------------------------------- lying down: name -> part, the height of its middle, how large
FLAT = dict(breeches=('legs_wadmal', .45, .62), hidelegs=('legs_hide', .45, .62), seallegs=('legs_seal', .45, .62), polarlegs=('legs_polar', .45, .62), maillegs=('legs_mail', .45, .62), woolcloak=('cloak_wool', .85, .55), oilcape=('cloak_oil', .9, .55), wolfmantle=('cloak_wolf', .85, .55), huntcape=('cloak_hunt', .9, .55), feathercape=('cloak_feather', .85, .55), facescarf=('mask_scarf', 1.42, 1.0), furmask=('mask_fur', 1.5, 1.0), goggles=('mask_goggles', 1.54, 1.0), warmask=('mask_war', 1.52, 1.0), furhood=('hat_hood', 1.55, .85), wolfhood=('hat_wolf', 1.65, .85), mailcoif=('hat_coif', 1.52, .85), gabardine=('coat_gab', .95, .6), gambeson=('coat_quilt', .95, .6), downparka=('coat_down', .95, .6), wolfcoat=('coat_wolf', .95, .6), lamellar=('coat_lamel', .9, .6), archergloves=('glove_archer', .75, .9), gauntlets=('glove_iron', .76, .9), sealmitts=('mitt_seal', .7, .9), komager=('boot_komag', .16, 1.0), ironshod=('boot_iron', .17, 1.0))
def flat(name):
    p, z, k = FLAT[name]
    def f(m):
        m.push((0, 0, .02 + (.3 if k < .7 else .16)), (0, 0, 0) if not p.startswith('cloak') else (0, 0, 180), k); m.push((0, 0, -z)); m.pt, m.pt2 = c.DYE.get(p, ((), ())); PARTS[p](m); m.pop(); m.pop(); return dict(ground=False)
    f.__name__ = 'i_' + name; return f
def register():
    for n in FLAT: model(flat(n))
    @model
    def i_brynje(m):
        s = .5
        for i in range(9): x = -.2 + .05 * i; [m.rod((x, .06 * q, .06 + .05 * j), (x + .025 * (1 if (i + j) % 2 else -1), .065 * q, .11 + .05 * j), .007, 'cream', seg=4, mat='knit') for j in range(9) for q in (-1, 1)]
        for j in range(5): [m.rod((-.21, .062 * q, .1 + .1 * j), (.21, .062 * q, .1 + .1 * j), .006, 'cream', seg=4, mat='knit') for q in (-1, 1)]
        [m.rod((q * .12, 0, .52), (q * .2, 0, .5), .04, 'cream', seg=8, mat='knit') for q in (-1, 1)]; [m.rod((q * .21, 0, .5), (q * .33, 0, .32), .035, 'cream', seg=8, mat='knit') for q in (-1, 1)]; return dict(ground=False)
    def under(m, col, trim):
        s = Sculpt(.03); s.mat = 'knit'; s.box((0, 0, .32), (.34, .12, .36), col, e=.05, ts=2); [s.cap((q * .15, 0, .46), (q * .3, 0, .25), .06, .045, col, ts=2) for q in (-1, 1)]; s.ell((0, -.02, .54), (.08, .1, .05), col, k=.02, sub=True); s.into(m, 900, .012, .03); [m.cyl(.012, .012, .01, (0, -.07, .44 - .06 * i), 'bone', (90, 0, 0), seg=8) for i in range(3)]; [m.rod((q * .29, 0, .262), (q * .305, 0, .24), .048, trim, seg=10, mat='knit') for q in (-1, 1)]; m.box((.35, .13, .03), (0, 0, .13), trim, bevel=.02, mat='knit'); return dict(ground=False)
    @model
    def i_woolunder(m): return under(m, 'cream', 'red')
    @model
    def i_qiviut(m): return under(m, 'fur', 'furlt')
