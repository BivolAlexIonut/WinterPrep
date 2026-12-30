"""The sprigs of tools/blender/cards.py in the colours of a real winter forest, thicker with needles and finer in the twigs.
sprigs.py <out folder> writes foliage.webp"""
import math, os, random, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [os.path.join(HERE, '../../../tools/blender')]
import cards
from lib import *
def spruce(m, seed):
    R = random.Random(seed); cols = ['2f4531', '3a5138', '26392b', '4a6142', '334a3a']; twig = '5a4434'
    def bough(p, a, L, r, d):
        """a twig with needles all round it, bending down at the tip, and smaller twigs along it"""
        P = [Vector(p)]; n = 6
        for i in range(n): a *= .97; P.append(P[-1] + Vector((math.sin(a), math.cos(a), 0)) * L / n)
        for i in range(n): k = 1 - i / n; m.rod(P[i], P[i + 1], r * (.35 + .65 * k), twig, r2=r * (.35 + .65 * (k - 1 / n)), seg=4, mat='plain'); (d or i > 1) and cards.needles(m, P[i], P[i + 1], int(20 + 210 * L / n), .052 + .012 * (d == 0), R.choice(cols), 48, r=.0030, R=R)
        return P, a
    P, _ = bough((0, 0, 0), R.uniform(-.02, .02), .97, .011, 0)
    for i in range(26):
        t = .045 + .90 * i / 26; k = t * 6; j = min(5, int(k)); p = P[j].lerp(P[j + 1], k - j); s = 1 if i % 2 else -1; L = .47 * math.sin(min(1, t * 2.6 + .24) * 1.57) * (1 - t * .74) * R.uniform(.78, 1.12); a = s * math.radians(57 + R.uniform(-9, 9)); Q, a2 = bough(p, a, L, .0052, 1)
        for u in ((.34, .52, .70) if L > .2 else (.45,)):
            q = Q[int(u * 6)]
            for w in (-1, 1): R.random() < .82 and bough(q, a2 + w * math.radians(R.uniform(34, 48)), L * .40 * (1.15 - u) * R.uniform(.8, 1.15), .003, 2)
cards.c_spruce_a = lambda m: spruce(m, 1); cards.c_spruce_b = lambda m: spruce(m, 9)
def pine(m):
    R = random.Random(3); m.rod((0, 0, 0), (0, .5, 0), .013, '6b4a36', r2=.008, seg=6, mat='plain')
    for k, (x, y, an) in enumerate([(0, .52, 0), (-.16, .42, 40), (.17, .4, -42), (-.08, .28, 62), (.1, .26, -64), (.0, .36, 8)]):
        m.rod((0, y * .6, 0), (x, y, 0), .008, '6b4a36', r2=.005, seg=4, mat='plain')
        for i in range(230): a = math.radians(an + R.gauss(0, 56)); L = R.uniform(.19, .33) * (1 if k == 0 else .82); p = Vector((x, y, 0)) + Vector((R.gauss(0, .014), R.gauss(0, .03), 0)); m.rod(p, p + Vector((-math.sin(a) * L, math.cos(a) * L, R.uniform(-.1, .12))), .0028, R.choice(['4e6a4a', '3f583d', '5f7b52', '324a35', '6d7f50']), r2=.0007, seg=3, vary=.2, mat='plain')
cards.c_pine = pine
def birch(m):
    R = random.Random(5)
    def tw(p, a, L, r, d):
        P = p
        for i in range(3): a += R.uniform(-.13, .13); e = P + Vector((math.sin(a) * L / 3, math.cos(a) * L / 3, 0)); m.rod(P, e, r * (1 - .22 * i), '4b3a35' if d < 2 else '5d443d', r2=r * (1 - .22 * (i + 1)), seg=4, mat='plain'); P = e; (d < 5 and i < 2) and tw(e, a + (1 if (i + d) % 2 else -1) * R.uniform(.35, .75), L * R.uniform(.5, .74), r * .55, d + 1)
        if d < 4: tw(P, a + R.uniform(-.2, .2), L * .62, r * .42, d + 2)
    tw(Vector((0, 0, 0)), 0, .46, .011, 0); tw(Vector((0, .05, 0)), .42, .40, .0085, 1); tw(Vector((0, .08, 0)), -.45, .38, .0085, 1)
cards.c_birch = birch
def juniper(m):
    R = random.Random(7)
    for i in range(26): a = R.uniform(-.8, .8); L = R.uniform(.5, .96) * (1 - abs(a) * .35); p = Vector((a * .06, 0, 0)); e = Vector((math.sin(a * .7) * L * .62, math.cos(a * .6) * L, R.uniform(-.03, .03))); m.rod(p, e, .006, '5d4636', r2=.002, seg=3, mat='plain'); cards.needles(m, p.lerp(e, .12), e, 150, .046, R.choice(['4d6350', '3d5344', '617660', '55684a']), 42, R=R)
cards.c_juniper = juniper
def lingon(m):
    R = random.Random(8)
    for i in range(13):
        a = R.uniform(-.8, .8); L = R.uniform(.5, .94); e = Vector((math.sin(a) * L * .6, math.cos(a) * L, 0)); m.rod((0, 0, 0), e, .005, '65463a', r2=.0025, seg=3, mat='plain')
        for j in range(17): t = .18 + .82 * j / 17; cards.leaf(m, e * t + Vector((0, 0, .008 * i)), a + (1 if j % 2 else -1) * R.uniform(.6, 1.3), R.uniform(.07, .10), .022, R.choice(['3a4d2c', '4c5c30', '5e4032', '2f4128', '55602f', '6b4a34']))
cards.c_lingon = lingon
def grass(m):
    R = random.Random(9)
    for i in range(120):
        x = R.gauss(0, .10); a = R.gauss(0, .24) + x * 1.7; L = R.uniform(.32, .97); p = Vector((x, 0, .0015 * i)); pts = [p]; snap = R.random() < .22; k_ = R.randint(2, 4)
        for k in range(6): a += R.uniform(-.02, .12) * (1 if a > 0 else -1) + (1.1 * (1 if a > 0 else -1) if snap and k == k_ else 0); p = p + Vector((math.sin(a), math.cos(a), 0)) * L / 6; p.y = max(p.y, .01); pts.append(p)
        col = R.choice(['b39a68', '9a835a', '86704c', 'c4ad7c', '75643f', 'a58d62', '6d6148'])
        for k, (q, w) in enumerate(zip(pts, pts[1:])): m.rod(q, w, .0046 * (1 - k * .14), col, r2=.0046 * (.86 - k * .14), seg=3, mat='plain', vary=.08)
cards.c_grass = grass
if __name__ == '__main__': cards.render(sys.argv[1])
