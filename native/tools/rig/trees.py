"""Trees grown again: one unbroken trunk that flares into its roots, limbs that taper and bend, twigs in layers that hang and turn up at
the tips. The sprigs themselves are pictures, see sprigs.py."""
import math
import lib
from lib import *
S, Co, PI = math.sin, math.cos, math.pi
def smooth(P, k):
    """a soft line through the points"""
    P = [Vector(p) for p in P]; Q = [P[0] * 2 - P[1]] + P + [P[-1] * 2 - P[-2]]; o = []
    for i in range(1, len(Q) - 2):
        for j in range(k): t = j / k; a, b, c, d = Q[i - 1:i + 3]; o.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return o + [P[-1]]
def mixc(a, b, t): a, b = srgb(a), srgb(b); return tuple(x + (y - x) * t for x, y in zip(a, b))
def tube(m, P, r, col, seg=9, mat='bark', flare=0, rough=.06):
    """r and col are functions of 0..1 along it. flare: how much wider the foot is, in lobes"""
    n = len(P); L = [0]; [L.append(L[-1] + (P[i] - P[i - 1]).length) for i in range(1, n)]; T = L[-1]; s0 = m.rng.random() * 50; V, N, F, C_, U = [], [], [], [], []; d = (P[1] - P[0]).normalized(); u = d.cross(Vector((.31, .95, .1))).normalized(); wrap = max(1, round(2 * PI * r(0) * 1.0)); ou = m.rng.random(); M = m.stack[-1]; M3 = M.to_3x3(); lobes = m.rng.randint(4, 5); ph = m.rng.random() * 6
    for i, p in enumerate(P):
        t = L[i] / T; d = (P[min(n - 1, i + 1)] - P[max(0, i - 1)]).normalized(); u = (u - d * u.dot(d)).normalized(); w = d.cross(u); R = r(t)
        for j in range(seg + 1):
            a = j * 2 * PI / seg; e = u * Co(a) + w * S(a); q = R * (1 + rough * noise.noise(Vector((Co(a) * 1.4 + s0, S(a) * 1.4, L[i] * 1.6)))); z = L[i]
            if flare: q *= 1 + flare * math.exp(-z / (r(0) * 1.5)) * (.55 + .75 * max(0, Co(a * lobes + ph)))
            V.append(p + e * q); N.append(e)
    for i in range(n - 1):
        c = col((L[i] + L[i + 1]) / 2 / T); c = srgb(c) if isinstance(c, str) else c
        for j in range(seg): a = i * (seg + 1) + j; F.append((a, a + 1, a + seg + 2, a + seg + 1)); C_.append(c); U.append([((j + x) / seg * wrap + ou, L[i + y] + ou) for x, y in ((0, 0), (1, 0), (1, 1), (0, 1))])
    b = len(m.v)
    for v, q in zip(V, N): m.v.append(M @ v); m.vn[len(m.v) - 1] = (M3 @ q).normalized()
    for f, c, q in zip(F, C_, U): m.f.append((tuple(b + i for i in f), c, 0, m.bone, TEX[mat], q, True))
    return m
def at(P, t): k = t * (len(P) - 1); i = min(len(P) - 2, int(k)); return P[i].lerp(P[i + 1], k - i)
def spruce(m, h, r, levels, per=6):
    R = m.rng; b = R.uniform(-.09, .09); tr = .185 * h / 7; P = smooth([(b * S(i * 1.1), b * Co(i * 1.4), h * .97 * i / 4 - (.12 if i == 0 else 0)) for i in range(5)], 2)
    tube(m, P, lambda t: tr * (1 - t) ** .85 + .012, lambda t: mixc('5b4a3c', '6e5a48', t), 9, flare=.75 if h > 3 else .3)
    for i in range(levels):
        t = i / (levels - 1); z = (.075 + .885 * t ** .94); L = r * ((1 - t) ** .80 + .10) * (.84 if t < .1 and h > 4 else 1); n = max(4, round(per * (1.12 - t * .5))); q = at(P, z)
        for k in range(n):
            a = 2 * PI * (k + .5 * (i % 2)) / n + R.uniform(-.24, .24); el = -.30 + t * 1.0 + R.uniform(-.1, .1); d = Vector((Co(a), S(a), el)); l = L * R.uniform(.84, 1.14); s = Vector((-S(a), Co(a), 0)); p = q + Vector((0, 0, R.uniform(-.09, .09)))
            m.card((i + k) % 2, p, d, l, W=.66, droop=(.10 if t > .6 else -.05) + .18 * (1 - t), fold=.16, shade=(.24 + t * .22, .80 + t * .26), rows=3 if t < .45 else 2)
            if t < .72 and (i + k) % 2 == 0: tilt = 1 if i % 2 else -1; m.card((i + k + 1) % 2, p + d * l * .10 - Vector((0, 0, .04)), d + Vector((0, 0, -.16)), l * .84, up=Vector((0, 0, .42)) + s * tilt, W=.56, droop=.16, fold=.12, shade=(.2 + t * .2, .66 + t * .24), rows=2)
    top = P[-1] - Vector((0, 0, h * .07)); m.card(0, top, (0, 0, 1), h * .15, up=(1, 0, 0), W=.46, droop=0, shade=(.75, 1.05), rows=2); m.card(1, top, (0, 0, 1), h * .15, up=(0, 1, 0), W=.46, droop=0, shade=(.75, 1.05), rows=2)
    if h > 4:
        for i in range(5): a = i * 2.4 + R.random(); z = .03 + .022 * i; q = at(P, z); L = R.uniform(.25, .55); tube(m, smooth([q, q + Vector((Co(a) * L * .6, S(a) * L * .6, -.02)), q + Vector((Co(a + .2) * L, S(a + .2) * L, -.1))], 2), lambda t: .012 * (1 - t) + .003, lambda t: '6d5f52', 4)
    return dict(ao=.5, ao_dist=.6)
def pine(m, h):
    R = m.rng; b = R.uniform(-.32, .32); P = smooth([(b * S(i / 5 * 2.6), .18 * S(i * 1.3), h * i / 5 - (.14 if i == 0 else 0)) for i in range(6)], 2); r0 = .2 * h / 6.8
    tube(m, P, lambda t: r0 * (1 - .82 * t) + .01, lambda t: mixc('57483b', '9a6340', max(0, min(1, (t - .22) / .34))), 10, flare=.6)
    def tuft(p, s, up=.5):
        for k in range(8): a = k * PI / 4 + R.random(); e = R.uniform(-.25, .7) + up * .3; m.card(2, p - Vector((0, 0, s * .12)), (Co(a), S(a), e), s * R.uniform(.82, 1.12), W=.86, droop=.12, fold=.1, shade=(.36, 1.02), rows=1, nrm=p - Vector((0, 0, s * .5)), crop=.07)
        m.card(2, p, (.05, .05, 1), s * .9, up=(1, 0, 0), W=.86, droop=0, shade=(.5, 1.05), rows=1, nrm=p - Vector((0, 0, s * .5)), crop=.07)
    def limb(p, d, L, r, depth=0):
        a = math.atan2(d.y, d.x); q1 = p + Vector((Co(a) * L * .5, S(a) * L * .5, L * d.z * .3)); q2 = p + Vector((Co(a + .15) * L, S(a + .15) * L, L * (d.z * .6 + .16))); Q = smooth([p, q1, q2], 2); tube(m, Q, lambda t: r * (1 - t * .72), lambda t: mixc('9a6340', '7a5a44', t), 6 if depth == 0 else 4); return Q
    for i in range(10):
        a = i * 2.4 + R.uniform(-.3, .3); t = .46 + .48 * i / 10; q = at(P, t); L = R.uniform(1.0, 1.55) * (1.36 - t * .78); Q = limb(q, Vector((Co(a), S(a), R.uniform(.2, .6))), L, .052); tuft(Q[-1], R.uniform(.62, .84))
        for j in range(2 if L > .85 else 1): u = .5 + .22 * j; e = at(Q, u); aa = a + (.9 if j % 2 else -.9) + R.uniform(-.2, .2); W = limb(e, Vector((Co(aa), S(aa), .5)), L * .42, .024, 1); tuft(W[-1], R.uniform(.46, .62))
    tuft(P[-1], .86, 1)
    for i in range(6): a = i * 2.1 + 1; q = at(P, .2 + .045 * i); L = R.uniform(.28, .6); tube(m, smooth([q, q + Vector((Co(a) * L * .55, S(a) * L * .55, .03)), q + Vector((Co(a + .3) * L, S(a + .3) * L, -.03))], 2), lambda t: .018 * (1 - t) + .004, lambda t: '7d6f63', 5)
    return dict(ao=.5, ao_dist=.6)
def birch(m, h):
    R = m.rng; lean = R.uniform(-.32, .32); P = smooth([(lean * (i / 6) ** 2 * 1.5 + .05 * S(i * 2.1), .1 * S(i * .85), h * i / 6 - (.12 if i == 0 else 0)) for i in range(7)], 1)
    tube(m, P, lambda t: .125 * (1 - t) ** .8 + .008, lambda t: mixc('6a625c', 'e4e0d6', max(0, min(1, (t - .035) / .09))) if t < .6 else mixc('e4e0d6', '6a5148', (t - .6) / .4), 9, 'birch', flare=.55)
    for i in range(7): t = R.uniform(.08, .5); a = R.random() * 6.28; q = at(P, t); rr = .125 * (1 - t) ** .8; m.box((.05, .02, .035), q + Vector((Co(a) * rr, S(a) * rr, 0)), '2c2724', (0, 0, math.degrees(a) + 90), bevel=.008, mat='bark')
    for i in range(15):
        a = i * 2.4 + R.uniform(-.2, .2); t = .30 + .66 * i / 15; L = R.uniform(.85, 1.35) * (1.3 - t * .72); p = at(P, t); d = Vector((Co(a), S(a), 0)); Q = smooth([p, p + d * L * .34 + Vector((0, 0, L * .42)), p + d * L * .72 + Vector((0, 0, L * .74)), p + d * L * .98 + Vector((0, 0, L * .84))], 1); r0 = .028 * (1.25 - t)
        tube(m, Q, lambda u: r0 * (1 - u) + .0035, lambda u: mixc('b9aea4', '5a443c', min(1, u * 1.8)) if t < .55 else mixc('6f5a50', '54403a', u), 4, 'bark')
        for k in range(6):
            u = .26 + .14 * k; e = at(Q, u); aa = a + (1 if k % 2 else -1) * R.uniform(.25, 1.05); m.card(3, e, (Co(aa), S(aa), R.uniform(-.05, .75)), L * R.uniform(.62, .95), W=.82, droop=R.uniform(.12, .42), fold=.05, shade=(.62, .98), rows=2 if k > 3 else 1, crop=.09)
        m.card(3, Q[-2], Q[-1] - Q[-2] + Vector((0, 0, .02)), L * .55, W=.8, droop=.35, fold=.04, shade=(.7, 1), rows=2, crop=.09)
    for u in ((1, 0, 0), (0, 1, 0)): m.card(3, at(P, .93), (lean * .3, 0, 1), .95, up=u, W=.8, droop=0, rows=2, crop=.09)
    return dict(ao=.35)
for n, f in dict(spruce1=lambda m: spruce(m, 7.4, 1.95, 13), spruce2=lambda m: spruce(m, 5.6, 1.6, 11), spruce3=lambda m: spruce(m, 8.9, 2.1, 15), sapling=lambda m: spruce(m, 2.0, .75, 7, 5), pine1=lambda m: pine(m, 7.0), pine2=lambda m: pine(m, 5.7), birch1=lambda m: birch(m, 5.8), birch2=lambda m: birch(m, 4.7)).items(): REG[n] = f
