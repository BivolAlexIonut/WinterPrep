"""Four-legged animals of the C++ version: same bodies, but the chest turns apart from the hindquarters, paws bend, tails trail,
and walk, trot and gallop are worked out from where each paw stands.   quads.py <out folder> wolf bear ... | quads.py sheet <out.png> wolf clip:time ..."""
import json, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, '../../../tools/blender')]
import numpy as np
from pose import *
S, Co, PI = math.sin, math.cos, math.pi; MOBS = json.load(open(os.path.join(HERE, '../../data/game.json')))['mobs']
def st(a, b, x): t = min(1, max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t)
SIDES = (('L', 1), ('R', -1)); LEGS = {'fL': ('fL', 'FL', 'pfL', -1), 'fR': ('fR', 'FR', 'pfR', -1), 'bL': ('bL', 'HL', 'pbL', 1), 'bR': ('bR', 'HR', 'pbR', 1)}

HOPPERS = {'hare', 'squirrel', 'stoat', 'marten', 'lemming'}; HEAVY = {'bear', 'polarbear', 'moose', 'muskox', 'boar', 'badger', 'wolverine', 'eldokse', 'skogselg'}
def m_(n): return MOBS.get(n, {})
class Beast:
    def __init__(self, B):
        H = B['body'][1][2]; f = B['fL'][1][1]; b = B['bL'][1][1]; J = dict(B); J['chest'] = ('body', (0, f * .25, H)); self.H, self.f, self.b, self.L = H, f, b, b - f
        for k in ('neck', 'fL', 'fR'): J[k] = ('chest', B[k][1])
        for n, s in SIDES: J['pf' + n] = ('F' + n, (B['F' + n][1][0], f, H * .13)); J['pb' + n] = ('H' + n, (B['H' + n][1][0], b, H * .13))
        ty = B['tail'][1]; J['tail2'] = ('tail', (0, ty[1] + self.L * .2, ty[2] - self.L * .17)); order = ['root', 'body', 'chest', 'neck', 'head', 'tail', 'tail2', *[q for l in LEGS.values() for q in l[:3]]]; self.J = {k: J[k] for k in order}; self.B = Body(self.J); self.paw = {k: V(self.J[l[2]][1]) for k, l in LEGS.items()}
    def share(self, w, p):
        x, y, z = p; o = {}; ty = self.J['tail2'][1][1]
        for b, v in w.items():
            if b == 'body': c = st(self.L * .12, -self.L * .34, y); o['chest'] = o.get('chest', 0) + v * c; o['body'] = o.get('body', 0) + v * (1 - c)
            elif b[0] in 'FH' and len(b) == 2: k = 1 - st(self.H * .09, self.H * .18, z); q = ('pf' if b[0] == 'F' else 'pb') + b[1]; o[q] = o.get(q, 0) + v * k; o[b] = o.get(b, 0) + v * (1 - k)
            elif b == 'neck': k = st(self.f + self.L * .07, self.f - self.L * .1, y); o['neck'] = o.get('neck', 0) + v * k; o['chest'] = o.get('chest', 0) + v * (1 - k)
            elif b == 'tail': k = st(ty - self.L * .1, ty + self.L * .1, y); o['tail2'] = o.get('tail2', 0) + v * k; o['tail'] = o.get('tail', 0) + v * (1 - k)
            else: o[b] = o.get(b, 0) + v
        q = sorted(((b, v) for b, v in o.items() if v > 1e-3), key=lambda e: -e[1])[:4]; s = sum(v for _, v in q); return {b: v / s for b, v in q}
    def stand(self, legs=None, shift=(0, 0, 0), **turns):
        """legs: {leg: (dx, dy, dz, paw pitch)} from where the paw rests"""
        B = self.B.reset(); B.shift('body', V(shift))
        for k in ('root', 'body', 'chest', 'neck', 'head', 'tail', 'tail2'):
            if k in turns: v = turns[k]; B.set(k, v[:3]); len(v) > 3 and k == 'root' and B.shift(k, v[3:6])
        rr, ro = B.g('root')
        for k, (a, b, c, d) in LEGS.items():
            if legs is False: continue
            q = tuple((legs or {}).get(k, ())) + (0,) * (4 - len((legs or {}).get(k, ()))); to = self.paw[k] + V(q[:3]); B.reach(a, b, c, ro + rr @ to, rr @ V(0, d, .15 if d > 0 else 0), bend=-d); B.turn(c, rr @ rx(q[3]))
        for k, v in turns.items():
            if k in self.J and k not in ('root', 'body', 'chest', 'neck', 'head', 'tail', 'tail2'): B.set(k, v[:3])
        return B.pose()
    def was(self, d): self.B.reset(); [(self.B.set(k, v[:3]), len(v) > 3 and self.B.shift(k, v[3:6])) for k, v in d.items() if k in self.J]; return self.B.pose()
def paw(p, A, duty, lift, flex):
    if p < duty: u = p / duty; r = st(.7, 1, u); return mix(-A, A, u), r * lift * .28, 24 * r
    u = (p - duty) / (1 - duty); v = 2 * A / duty * (1 - duty); m0, m1 = v * .5, v * .6; y = (2 * u ** 3 - 3 * u * u + 1) * A + (u ** 3 - 2 * u * u + u) * m0 + (-2 * u ** 3 + 3 * u * u) * -A + (u ** 3 - u * u) * m1; return y, lift * (.28 * (1 - u) ** 3 + S(PI * u ** .75)), mix(24, 0, st(.55, 1, u)) + flex * S(PI * min(1, u * 1.25)) * (u < .8)
def gaits(q, name):
    """clips and the ground speed at which each keeps its feet still"""
    H, L, m = q.H, q.L, MOBS.get(name, {}); lh = H * .72; w = lambda t, k=1: S(2 * PI * t * k); out = {}; vs = {}
    def add(n, v, A, duty, lift, ph, fl, body, lo, hi):
        T = min(hi, max(lo, 2 * A / (max(v, .1) * duty))); vs[n] = 2 * A / (T * duty)
        def f(t):
            l = {}
            for k in LEGS: y, z, a = paw((t + ph[k]) % 1, A * (1 if k[0] == 'f' else .95), duty, lift, fl); l[k] = (0, y, z, a)
            sh, d = body(t); return q.stand(l, sh, **d)
        out[n] = (T, f, max(14, round(T * 34)))
    sq = max(.7, min(1.25, 1 / max(.3, H) ** .25))
    add('walk', m.get('walk', 1.2), lh * .40, .62, H * .12, dict(bL=0, fL=.76, bR=.5, fR=.26), 38, lambda t: ((.012 * L * w(t + .1), 0, -.025 * H + .012 * H * w(t, 2)), dict(body=(.8 * w(t, 2), 1.6 * w(t + .1), 2.6 * w(t)), chest=(-.8 * w(t, 2), -1.4 * w(t + .1), -4 * w(t)), neck=(3.4 * w(t + .12, 2), 0, 2 * w(t)), head=(-2.6 * w(t + .16, 2), 0, 0), tail=(2, 0, 7 * w(t - .1)), tail2=(3 * w(t, 2), 0, 9 * w(t - .25)))), .5, 1.5)
    add('trot', m.get('trot', m.get('walk', 1.2) * 2), lh * .48, .42, H * .2, dict(bL=0, fR=.04, bR=.5, fL=.54), 60, lambda t: ((0, 0, -.045 * H + .035 * H * w(t + .02, 2)), dict(body=(1.6 * w(t + .1, 2), 0, 2.4 * w(t)), chest=(-2.2 * w(t + .12, 2), 0, -4 * w(t)), neck=(5 - 3.2 * w(t + .1, 2), 0, 2 * w(t)), head=(-5 + 2.4 * w(t + .14, 2), 0, 0), tail=(-14 + 3 * w(t, 2), 0, 5 * w(t)), tail2=(-6 + 6 * w(t - .12, 2), 0, 6 * w(t - .2)))), .3, .95)
    add('run', m.get('run', 4), lh * .66, .24, H * .30, dict(bL=0, bR=.90, fL=.52, fR=.40), 78, lambda t: ((0, -.03 * L * w(t + .3), -.10 * H + .085 * H * w(t + .56)), dict(body=(13 * sq * w(t + .02), 0, 1.5 * w(t)), chest=(-19 * sq * w(t - .02), 0, -2 * w(t)), neck=(9 + 11 * sq * w(t - .06), 0, 0), head=(-8 - 6 * w(t - .08), 0, 0), tail=(-30 + 14 * w(t - .1), 0, 0), tail2=(-10 + 20 * w(t - .25), 0, 0))), .26, .62)
    if name in HOPPERS: # small ones do not trot, they bound: hind feet land together, ahead of the fore feet
        def bound(k): return lambda t: ((0, 0, -.05 * H + H * k * max(0, w(t + .30)) + .02 * H * w(t, 2)), dict(body=(17 * w(t + .06), 0, 0), chest=(-27 * w(t + .02), 0, 0), neck=(8 + 13 * w(t - .04), 0, 0), head=(-9 - 7 * w(t - .06), 0, 0), tail=(-8 + 22 * w(t - .12), 0, 0), tail2=(18 * w(t - .28), 0, 0)))
        add('trot', m.get('trot', 2.4), lh * .62, .34, H * .34, dict(bL=0, bR=.04, fL=.44, fR=.52), 62, bound(.16), .26, .7); add('run', m.get('run', 6), lh * .85, .22, H * .44, dict(bL=0, bR=.03, fL=.46, fR=.52), 80, bound(.30), .2, .5)
    if name in HEAVY: # weight rolls from shoulder to shoulder
        add('walk', m.get('walk', 1.2), lh * .40, .66, H * .10, dict(bL=0, fL=.72, bR=.5, fR=.22), 34, lambda t: ((.026 * L * w(t + .1), 0, -.03 * H + .010 * H * w(t, 2)), dict(body=(.8 * w(t, 2), 3.6 * w(t + .1), 4.2 * w(t)), chest=(-1.6 * w(t + .1, 2), -4.4 * w(t + .18), -6.5 * w(t)), neck=(4 + 3 * w(t + .12, 2), 2.4 * w(t), 4.5 * w(t)), head=(-3 - 2.6 * w(t + .16, 2), 0, 2 * w(t + .1)), tail=(2, 0, 6 * w(t - .1)), tail2=(3 * w(t, 2), 0, 8 * w(t - .25)))), .7, 1.9)
    # a wounded animal: one fore leg barely touches, the head drops with every step on it
    def hurt(t):
        l = {}
        for k in LEGS: y, z, a = paw((t + dict(bL=0, fL=.76, bR=.5, fR=.26)[k]) % 1, lh * .28 * (.55 if k == 'fR' else 1), .62 if k != 'fR' else .34, H * (.10 if k != 'fR' else .19), 34); l[k] = (0, y, z, a)
        d = max(0, w(t + .52)); return q.stand(l, (.02 * L * w(t + .1), .02 * L * w(t, 2), -.07 * H - .05 * H * d), body=(2 + 2 * d, 3 * w(t + .1), 5 * w(t)), chest=(4 + 7 * d, -3 * w(t + .1), -5 * w(t)), neck=(16 + 15 * d, 3 * w(t), 6 * w(t)), head=(-6 - 6 * d, 5 * w(t + .1), 0), tail=(12, 0, 4 * w(t)), tail2=(8, 0, 5 * w(t - .1)))
    T = min(1.7, max(.7, 2 * lh * .28 / (m.get('walk', 1.2) * .8 * .62))); vs['limp'] = 2 * lh * .28 / (T * .62); out['limp'] = (T, hurt, max(18, round(T * 30)))
    return out, vs
def moves(q, name, old):
    H, L = q.H, q.L; w = lambda t, k=1: S(2 * PI * t * k); CL, vs = gaits(q, name); G = q.stand; long_ = q.J['neck'][1][2] + 0 < q.J['head'][1][2] + 9
    up = .13 * H
    CL['idle'] = (4, lambda t: G(shift=(.02 * H * w(t), 0, -.02 * H + .006 * H * w(t, 2)), body=(0, .9 * w(t), 0), chest=(.8 * w(t, 2), -.6 * w(t), 1.5 * w(t)), neck=(2.4 * w(t, 2) + 2, 0, 3 * w(t)), head=(-1.5 * w(t, 2), 0, 16 * w(t) * abs(w(t))), tail=(0, 0, 7 * w(t, 2)), tail2=(0, 0, 9 * w(t - .06, 2))), 44)
    CL['look'] = (3.2, lambda t: G(shift=(0, 0, -.01 * H), body=(-1, 0, 0), chest=(-3, 0, 2 * w(t)), neck=(-13, 0, 4 * w(t)), head=(6, 0, 14 * w(t) * abs(w(t))), tail=(-14, 0, 3 * w(t)), tail2=(-8, 0, 4 * w(t - .1))), 36)
    deep = 1 if q.J['head'][1][2] > H * 1.15 else .7
    CL['sniff'] = (1.8, lambda t: G(dict(fL=(0, -.05 * L, 0, 0), fR=(0, .05 * L, 0, 0)), (0, -.02 * L, -.12 * H), body=(4, 0, 0), chest=(11, 0, 3 * w(t)), neck=(38 * deep, 0, 9 * w(t)), head=(-20 + 5 * w(t, 4), 0, 8 * w(t)), tail=(-6, 0, 9 * w(t)), tail2=(0, 0, 10 * w(t - .1))), 32)
    crouch = lambda: G(shift=(0, .10 * L, -.17 * H), body=(-4, 0, 0), chest=(9, 0, 0), neck=(10, 0, 0), head=(-10, 0, 0), tail=(-16, 0, 0), tail2=(-10, 0, 0)); leap = lambda: G(dict(fL=(0, -.42 * L, .34 * H, 40), fR=(0, -.36 * L, .26 * H, 40), bL=(0, -.02 * L, 0, 20), bR=(0, .05 * L, 0, 20)), (0, -.36 * L, .10 * H), body=(-15, 0, 0), chest=(-9, 0, 0), neck=(16, 0, 0), head=(-12, 0, 0), tail=(24, 0, 0), tail2=(16, 0, 0)); bite = lambda: G(dict(fL=(0, -.36 * L, 0, 0), fR=(0, -.28 * L, 0, 0), bL=(0, -.08 * L, 0, 10), bR=(0, -.02 * L, 0, 10)), (0, -.38 * L, -.10 * H), body=(5, 0, 0), chest=(6, 0, 0), neck=(24, 0, 0), head=(14, 0, 8), tail=(-10, 0, 0), tail2=(-16, 0, 0)); rest = lambda: G()
    d = old.get('attack', [.7])[0]; CL['attack'] = (d, keys([(0, rest), (.3, crouch), (.44, crouch), (.6, leap, slow), (.74, bite, fast), (.84, bite), (1, rest)]), max(18, round(d * 30)))
    K = getattr(q, 'K', H * .3); low = -(H - K * .92); wide = .05 * H; bl = lambda s, a=1: (s * wide * a, 0, 0, 0)
    # spent: legs apart, head hanging, flanks heaving
    CL['weak'] = (1.5, lambda t: G(dict(fL=(wide, -.05 * L, 0, 0), fR=(-wide, .03 * L, 0, 0), bL=(wide, .05 * L, 0, 0), bR=(-wide, -.04 * L, 0, 0)), (.03 * H * w(t * .5), 0, -.09 * H + .012 * H * w(t)), body=(1, 2.5 * w(t * .5), 0), chest=(5 + 2.6 * w(t), -1.5 * w(t * .5), 2 * w(t * .5)), neck=(33 * deep + 3 * w(t), 0, 5 * w(t * .5)), head=(-6 - 3 * w(t), 4 * w(t * .5), 0), tail=(14, 0, 2 * w(t)), tail2=(10, 0, 0)), 30)
    # down on its folded legs, then only the breath moves
    CL['down'] = (2.2, lambda t: G(dict(fL=(wide * .6, -.30 * L, .02 * H, 70), fR=(-wide * .4, -.20 * L, .02 * H, 80), bL=(wide * 1.5, -.18 * L, .02 * H, 30), bR=(-wide * .2, -.30 * L, .02 * H, 30)), (.05 * H, 0, low), body=(0, 11, 0), chest=(2 + 1.8 * w(t), 5, 4), neck=((46 if q.J['head'][1][2] > H * 1.05 else 20) + 2.4 * w(t), 10, 12), head=(-24 + 1.5 * w(t), 12, 6), tail=(20, 0, 6), tail2=(12, 0, 4)), 36)
    # lying at rest, head up, chewing or watching
    CL['bed'] = (5, lambda t: G(dict(fL=(wide * .4, -.26 * L, .02 * H, 75), fR=(-wide * .4, -.22 * L, .02 * H, 80), bL=(wide * 1.3, -.22 * L, .02 * H, 30), bR=(-wide * .1, -.30 * L, .02 * H, 30)), (.03 * H, 0, low), body=(0, 6, 0), chest=(1.2 * w(t, 2), 2, 0), neck=(-4 + 2 * w(t), 0, 12 * w(t)), head=(4 + 1.6 * w(t, 6), 0, 14 * w(t) * abs(w(t))), tail=(18, 0, 6 * w(t, 2)), tail2=(8, 0, 8 * w(t - .06, 2))), 50)
    def env(t, a, b): return st(0, a, t) * (1 - st(b, 1, t))
    # snow out of the fur, from the nose to the tail
    CL['shake'] = (1.25, lambda t: (lambda h, c, b, e: G(dict(fL=(wide, 0, 0, 0), fR=(-wide, 0, 0, 0), bL=(wide, 0, 0, 0), bR=(-wide, 0, 0, 0)), (0, 0, -.06 * H * e), body=(0, 9 * b * S(2 * PI * 7 * (t - .12)), 0), chest=(4 * e, 13 * c * S(2 * PI * 7 * (t - .06)), 0), neck=(12 * e, 20 * h * S(2 * PI * 7 * t), 0), head=(4 * e, 24 * h * S(2 * PI * 7 * (t + .03)), 0), tail=(0, 0, 26 * b * S(2 * PI * 7 * (t - .18))), tail2=(0, 0, 30 * b * S(2 * PI * 7 * (t - .24)))))(env(t, .12, .55), env(t, .22, .68), env(t, .34, .82), env(t, .15, .8)), 44)
    if m_(name).get('dmg') or name in ('fox', 'arcticfox', 'dog', 'marten', 'stoat', 'otter'): # a hind foot behind the ear
        CL['scratch'] = (2.0, lambda t: (lambda e: G(dict(bL=(.10 * H * e, -.62 * L * e, .52 * H * e + .07 * H * e * S(2 * PI * 9 * t), 60 * e), bR=(-.02 * H, -.10 * L * e, 0, 0)), (-.05 * H * e, .04 * L * e, -.13 * H * e), body=(-13 * e, -6 * e, 0), chest=(2 * e, 5 * e, 14 * e), neck=(12 * e, 16 * e, 26 * e), head=(6 * e, 22 * e + 3 * e * S(2 * PI * 9 * t), 10 * e), tail=(14 * e, 0, 0), tail2=(8 * e, 0, 0)))(env(t, .22, .78)), 60)
        CL['stretch'] = (2.4, lambda t: (lambda e: G(dict(fL=(0, -.30 * L * e, 0, 0), fR=(0, -.26 * L * e, 0, 0)), (0, .07 * L * e, -.18 * H * e), body=(17 * e, 0, 0), chest=(5 * e, 0, 0), neck=(-20 * e, 0, 0), head=(-6 * e, 0, 0), tail=(-20 * e, 0, 0), tail2=(-16 * e, 0, 0)))(env(t, .35, .7)), 46)
    else: # pawing the snow away from the moss
        CL['scrape'] = (1.5, lambda t: (lambda u: G(dict(fL=(0, -.20 * L + .34 * L * st(.35, .8, u) * (1 - st(.86, 1, u)), .20 * H * S(PI * min(1, u / .4)) if u < .4 else 0, 40 * S(PI * min(1, u / .5)))), (-.03 * H, .02 * L, -.05 * H), body=(2, 0, 0), chest=(6 + 3 * w(t, 2), 3, -4), neck=(34 * deep, 0, 4 * w(t)), head=(-8, 0, 0), tail=(2, 0, 9 * w(t)), tail2=(0, 0, 10 * w(t - .1))))((t * 2) % 1), 40)
    for n, (d, fr) in old.items():
        if n in CL: continue
        k = len(fr) - 1; ps = [q.was(p) for p in fr]; CL[n] = (d, (lambda ps, k: lambda t: blend(ps[min(int(t * k), k - 1)], ps[min(int(t * k), k - 1) + 1], t * k - min(int(t * k), k - 1)))(ps, k), max(k, round(d * 15)))
    return CL, vs
def make(name):
    import bpy, chars, fauna, lib
    old, box = {}, {}; R0 = chars.Rig
    class R(R0):
        def __init__(self, nm, bones): box['q'] = Beast(bones); super().__init__(nm, box['q'].J)
        def skin(self, m, **kw):
            W = {}
            for f in m.f:
                for i in f[0]: W.setdefault(i, m.w.get(i) or {f[3] or 'root': 1.0})
            zs = [m.v[i][2] for i, w in W.items() if w.get('body', 0) > .9 and abs(m.v[i][1]) < box['q'].L * .3]; box['q'].K = max(getattr(box['q'], 'K', 0), box['q'].H - min(zs)) if zs else getattr(box['q'], 'K', box['q'].H * .3); m.w = {i: box['q'].share(w, m.v[i]) for i, w in W.items()}; return super().skin(m, **kw)
        def anim(self, n_, dur, fn, n=None): n = n or max(2, round(dur * 14)); old[n_] = [dur, [{k: list(v) for k, v in fn(i / n).items()} for i in range(n + 1)]]
    chars.Rig = R; lib.reset(); bpy.context.scene.render.fps = 24; r = chars.ALL[name](); chars.Rig = R0; CL, vs = moves(box['q'], name, old); return r, box['q'], CL, vs
if __name__ == '__main__':
    import bpy, lib, human
    if sys.argv[1] != 'sheet':
        o = sys.argv[1]
        for n in sys.argv[2:]:
            r, q, CL, vs = make(n); human.CL.clear(); human.CL.update(CL); src = open(human.__file__).read()
            human.bake(r.ob); lib.export(f'{o}/{n}.glb', [r.ob] + r.meshes, anim=True); json.dump({k: round(v, 3) for k, v in vs.items()}, open(f'{o}/{n}.gait', 'w')); print('OK', n, len(CL), 'clips', vs)
    else:
        from mathutils import Matrix, Vector
        from sheet import setup_render
        png, name, specs = sys.argv[2], sys.argv[3], sys.argv[4:]; lib.PREVIEW = True; r, q, CL, vs = make(name); cols = min(8, len(specs)); rows = math.ceil(len(specs) / cols); sp = max(q.L * 2.1, q.H * 1.8); mine = []; print(vs, sorted(CL))
        for i, s in enumerate(specs):
            a, _, t = s.partition(':'); Q, T = CL[a][1](float(t or 0)); B = q.B.reset(); [B.set(k, mat(v)) for k, v in Q.items()]; [B.shift(k, v) for k, v in T.items()]; at = Matrix.Translation((i % cols * sp, -(i // cols) * sp, 0)) @ Matrix.Rotation(math.radians(-90), 4, 'Z'); G = {k: Matrix.Translation(Vector(B.g(k)[1])) @ Matrix([list(x) for x in B.g(k)[0]]).to_4x4() @ Matrix.Translation(-Vector(q.J[k][1])) for k in q.J}
            for o in r.meshes:
                me = o.data.copy(); gn = [g.name for g in o.vertex_groups]
                for v, w in zip(me.vertices, o.data.vertices): v.co = sum(((G[gn[g.group]] @ w.co) * g.weight for g in w.groups), Vector())
                no = bpy.data.objects.new('x', me); no.matrix_world = at; mine.append(no)
        for o in list(bpy.data.objects): o.hide_render = True
        for o in mine: bpy.context.scene.collection.objects.link(o); o.hide_render = False
        bpy.ops.mesh.primitive_plane_add(size=200); s = setup_render(240 * cols, 230 * rows, 12); cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = max(cols, rows * .96) * sp; co = bpy.data.objects.new('c', cam); s.collection.objects.link(co); el = math.radians(20); co.location = ((cols - 1) * sp / 2, -(rows - 1) * sp * .5 - 40 * math.cos(el), q.H * .6 + 40 * math.sin(el)); co.rotation_euler = (math.pi / 2 - el, 0, 0); cam.clip_end = 200; s.camera = co; s.render.filepath = png; bpy.ops.render.render(write_still=True)
