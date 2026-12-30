"""The people of the C++ version: the same bodies and clothes as before, on a better skeleton with new moves.
usage: human.py shape <cache folder> | human.py moves <cache folder> <out.glb> | human.py sheet <cache folder> <out.png> clip:time[/part+part] ..."""
import json, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, '../../../tools/blender')]
import numpy as np
from pose import *
S, Co, PI = math.sin, math.cos, math.pi
def st(a, b, x): t = min(1, max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t)

# ---------------------------------------------------------------- skeleton: a chest above the waist, ankles, and soft parts that swing
J = dict(root=(None, (0, 0, 0)), hips=('root', (0, 0, .74)), spine=('hips', (0, 0, .9)), chest=('spine', (0, 0, 1.05)), head=('chest', (0, 0, 1.3)),
         armL=('chest', (.25, 0, 1.2)), foreL=('armL', (.29, 0, .96)), handL=('foreL', (.31, 0, .73)), armR=('chest', (-.25, 0, 1.2)), foreR=('armR', (-.29, 0, .96)), handR=('foreR', (-.31, 0, .73)),
         legL=('hips', (.11, 0, .72)), shinL=('legL', (.115, 0, .4)), footL=('shinL', (.117, .012, .1)), legR=('hips', (-.11, 0, .72)), shinR=('legR', (-.115, 0, .4)), footR=('shinR', (-.117, .012, .1)),
         hair=('head', (0, .02, 1.42)), scarfA=('chest', (.055, -.12, 1.24)), scarfB=('scarfA', (.075, -.16, 1.12)), pack=('chest', (0, .17, 1.2)), cape=('chest', (0, .14, 1.12)))
CAPES = ('coat_bear', 'coat_eirik', 'coat_runa', 'npc_haugbui', 'npc_skadi', 'npc_vinterkonge', 'npc_ulvhedin')
def share(part, w, p):
    """hand the old weights of one point to the new bones"""
    x, y, z = p; o = {}
    if part.startswith('cloak'): k = st(1.22, .92, z) * st(-.04, .12, y); b = st(1.0, 1.12, z); return {q: v for q, v in dict(cape=k, chest=(1 - k) * b, spine=(1 - k) * (1 - b)).items() if v > 1e-3}
    def add(b, v):
        if v > 1e-3: o[b] = o.get(b, 0) + v
    for b, v in w.items():
        if b == 'spine':
            if part == 'pack' or part.startswith('logs'): k = 1 if part != 'pack' else st(.13, .19, y); add('pack', v * k); add('chest', v * (1 - k)); continue
            if part == 'scarf' and y < -.1 and z < 1.22: k = st(1.2, 1.08, z) * st(-.1, -.13, y); add('scarfB', v * k); add('scarfA', v * (1 - k) * st(1.25, 1.18, z)); add('chest', v * (1 - k) * (1 - st(1.25, 1.18, z))); continue
            if part.startswith(CAPES) and y > .1 and z < 1.12: k = st(1.12, .85, z) * st(.1, .18, y); add('cape', v * k); v *= 1 - k
            if part.startswith(('tail', 'beard')): k = st(1.35, 1.05, z) * .55; add('hair', v * k); v *= 1 - k
            c = st(.93, 1.1, z); add('chest', v * c); add('spine', v * (1 - c))
        elif b == 'head' and part.startswith(('tail', 'beard')): k = st(1.42, 1.12, z); add('hair', v * k); add('head', v * (1 - k))
        elif b in ('shinL', 'shinR'): k = 1 if part == 'skis' else 1 - st(.1, .175, z); add('foot' + b[-1], v * k); add(b, v * (1 - k))
        elif b == 'hips' and part.startswith(('coat', 'npc')) and z < .82:
            if part.startswith(CAPES) and y > .16: k = st(.8, .6, z) * .7; add('cape', v * k); v *= 1 - k
            k = st(.82, .58, z) * .6; l = st(-.1, .1, x); add('legL', v * k * l); add('legR', v * k * (1 - l)); add('hips', v * (1 - k))
        else: add(b, v)
    q = sorted(o.items(), key=lambda e: -e[1])[:4]; s = sum(v for _, v in q); return {b: v / s for b, v in q}

def wardrobe(part, c):
    """clothes only this version has"""
    from sculpt import Sculpt
    import attire; attire.attire(part)
    part('coat_mail', lambda m: (c.coat_(m, 'stone2', 'leather2', 'leather2', z0=.64, w=1.05, belt='leather', mat='metal', collar='stone2', cm='leather', fl=1.06, rough=.003, ts=3), setattr(m, 'bone', 'spine'), [m.ico(.011, (S(a) * .212, -Co(a) * .166, z), 'steel') for a in [-1.05 + .21 * i for i in range(11)] for z in (1.0, 1.05, 1.1, 1.15)]))
    def ghost(m):
        s = Sculpt(.05); s.mat = 'fur'; f = dict(ts=2, rough=.016, freq=22); c.coat_(m, 'stone3', 'white', None, z0=.6, w=1.05, belt='navy', mat='leather', fl=1.08); s.ell((0, .05, 1.22), (.285, .19, .12), 'white', 'spine', **f); s.cap((0, .15, 1.15), (0, .21, .66), .2, .25, 'snow', 'spine', k=.06, **f); s.box((0, -.08, .9), (.9, .42, .62), 'white', 'spine', k=.05, sub=True); s.ell((0, -.02, 1.33), (.12, .12, .1), 'white', 'spine', k=.03, sub=True)
        for n, q in c.SIDES: s.ell((q * .2, .02, 1.22), (.13, .13, .1), 'white', 'arm' + n, **f)
        s.into(m, 1900, .017, .04); m.bone = 'spine'; m.ico(.032, (0, -.15, 1.2), 'ice', (1.1, .5, 1), glow=.6)
    part('coat_ghost', ghost)
    def shoes(m):
        c.boots_(m, 'leather', 'furlt', .26)
        for n, q in c.SIDES:
            m.bone = 'shin' + n; p = [(q * .125 + Co(a) * .105, -.06 + S(a) * .3, .008) for a in [i * PI / 9 for i in range(19)]]; [m.rod(a, b, .013, 'wood3', seg=6) for a, b in zip(p, p[1:])]; [m.rod((q * .125 - .095, y, .008), (q * .125 + .095, y, .008), .006, 'rope', seg=4) for y in (-.27, -.18, .04, .14)]; m.rod((q * .125 - .07, -.08, .1), (q * .125 + .07, -.08, .1), .012, 'leather2')
    part('boot_snow', shoes)
    import kin; [part(k, f) for k, f in kin.KIN.items()]
def shape(cache):
    import bpy, chars, lib
    os.makedirs(cache, exist_ok=True); old = {}; chars.HB.clear(); chars.HB.update(J); skin0 = chars.Rig.skin
    class R(chars.Rig):
        def skin(self, m, **kw):
            W = {}
            for f in m.f:
                for i in f[0]: W.setdefault(i, m.w.get(i) or {f[3] or 'root': 1.0})
            m.w = {i: share(m.name, w, m.v[i]) for i, w in W.items()}; return skin0(self, m, **kw)
        def anim(self, name, dur, fn, n=None):
            n = n or max(2, round(dur * 14)); old[name] = [dur, [{k: list(v) for k, v in fn(i / n).items()} for i in range(n + 1)]]
    import heroes; first = heroes.heroes; heroes.heroes = lambda part: (first(part), wardrobe(part, chars)); chars.Rig = R; lib.reset(); r = chars.human(); r.ob.name = 'human_rig'; json.dump(old, open(f'{cache}/old.json', 'w')); bpy.ops.wm.save_as_mainfile(filepath=f'{cache}/human.blend'); print('OK shape', len(r.meshes), 'parts', len(old), 'old clips')

# ---------------------------------------------------------------- putting a body in a pose
B = Body(J); GRIP = V(0, -.012, -.042); FY, FZ = V(0, -1, 0), V(0, 0, -1)
def fist(D, E): return frame(V(D), V(E)) @ frame(FY, FZ).T
def hand(s, at, D, E, pole=None, twist=.5):
    """close a hand round something at a point: D along the shaft, E the way the knuckles look"""
    q = 1 if s == 'L' else -1; R = fist(D, E); cr, co = B.g('chest'); p = V(pole) if pole is not None else cr @ V(q * .55, .55, -.75); B.reach('arm' + s, 'fore' + s, 'hand' + s, V(at) - R @ GRIP, p); B.turn('hand' + s, R)
def foot(s, at, pitch=0, yaw=0, roll=0, pole=None):
    """put an ankle somewhere; the sole turns about it. Knees look forward"""
    F = rz(yaw) @ rx(pitch) @ ry(roll); hr, _ = B.g('hips'); B.reach('leg' + s, 'shin' + s, 'foot' + s, at, V(pole) if pole is not None else rz(yaw * .7) @ hr @ V(0, -1, .1), bend=1); B.turn('foot' + s, F)
ANK = dict(L=V(.117, .012, .1), R=V(-.117, .012, .1))
def P(hips=(0, 0, 0), hr=(0, 0, 0), spine=(0, 0, 0), chest=(0, 0, 0), head=None, R=None, L=None, two=None, FL=None, FR=None, arm=None, look=.75, root=None, **soft):
    """one pose. R, L: (point, shaft, knuckles[, elbow]). two: (point, shaft, knuckles, distance to the left hand[, left knuckles]). arm: {bone: turns}. FL, FR: (dx, dy, dz, pitch, yaw) from where the foot rests"""
    B.reset(); B.shift('hips', hips); B.set('hips', hr); B.set('spine', spine); B.set('chest', chest)
    if root: B.set('root', root[:3]); B.shift('root', root[3:6])
    if head is None: head = (0, 0, 0)
    G = B.g('chest')[0]; f = G @ V(0, -1, 0); yaw = D_(math.atan2(f[0], -f[1])); B.turn('head', slerpm(G, rz(yaw * (1 - look)), look) @ eul(head)) if not root else B.set('head', head)
    for k, e in (arm or {}).items(): B.set(k, e)
    if two:
        at, D, E, d = two[:4]; D = unit(V(D)); hand('R', at, D, E, two[5] if len(two) > 5 else None); hand('L', V(at) + D * d, D, two[4] if len(two) > 4 and two[4] is not None else E, two[6] if len(two) > 6 else None)
    if R: hand('R', *R)
    if L: hand('L', *L)
    for s, F in (('L', FL), ('R', FR)):
        if F is None and root: continue
        F = tuple(F or ()) + (0,) * (5 - len(F or ())); foot(s, ANK[s] + V(F[:3]), F[3], F[4])
    for k, e in soft.items(): B.set(k, e)
    return B.pose()
def slerpm(a, b, t): return mat(slerp(quat(a), quat(b), t))
# old poses, bone by bone: the waist bends in two places now
def was(d, **more):
    d = {k: tuple(v) for k, v in d.items()}; s = d.get('spine', (0, 0, 0)); d['spine'] = tuple(a * .45 for a in s[:3]); d['chest'] = tuple(a * .55 for a in s[:3]); d.update(more); B.reset()
    for k, v in d.items(): B.set(k, v[:3]); len(v) > 3 and B.shift(k, v[3:6])
    return B.pose()

# ---------------------------------------------------------------- walking: feet that stay where they are put
def stride(p, A, duty, lift, toe=26, heel=16, wide=.02, back=.0, kick=.07):
    """ankle place (forward, up), sole pitch at phase p; on the ground while p < duty. The ball of the foot never slides"""
    if p < duty:
        u = p / duty; y = mix(-A, A, u) + back; h = heel * (1 - st(0, .22, u)); r = toe * st(.62, 1, u) ** 1.3; a = -h if u < .3 else r
        # heel strike turns about the heel, push-off about the ball
        if a < 0: o = V(0, .055, -.1); q = o + rx(a) @ -o
        else: o = V(0, -.115, -.085); q = o + rx(a) @ -o
        return y + q[1], q[2], a
    u = (p - duty) / (1 - duty); y0, z0, a0 = stride(duty - 1e-6, A, duty, lift, toe, heel, wide, back, kick); y1, z1, a1 = stride(0, A, duty, lift, toe, heel, wide, back, kick)
    # leaves at walking speed, comes down slightly backwards
    v = 2 * A / duty * (1 - duty); m0, m1 = v * .55, v * .75; h00, h10, h01, h11 = 2 * u ** 3 - 3 * u * u + 1, u ** 3 - 2 * u * u + u, -2 * u ** 3 + 3 * u * u, u ** 3 - u * u; y = h00 * y0 + h10 * m0 + h01 * y1 + h11 * m1
    z = z0 * (1 - u) ** 2 + z1 * u * u + lift * S(PI * min(1, u ** .8)) + kick * S(PI * u) ** 2 * (1 - u); a = mix(a0 + 14 * S(PI * min(1, u * 2.2)) * (u < .45), a1, st(.15, .85, u)); return y, z, a
def gait(speed, cycle, duty, lift, lean, drop, bob, arm, elbow, twist=9, sway=.02, toe=26, heel=16, kick=.05, wide=0, roll=3.5, hold=0, phase=.0, armout=7, squash=0, look=0):
    A = speed * cycle * duty / 2
    def f(t):
        l, r = stride(t % 1, A, duty, lift, toe, heel, kick=kick), stride((t + .5) % 1, A, duty, lift, toe, heel, kick=kick); mid = duty / 2; c2 = Co(4 * PI * (t - mid)); c = Co(2 * PI * (t - mid)); fw = l[0] - r[0]; k = fw / (2 * A)  # 1: left foot behind
        up = -bob * c2 if squash else bob * c2
        a = Co(2 * PI * (t - phase))  # left foot in front at 0
        return P(hips=(sway * c, 0, up - drop), hr=(lean * .45, -roll * c, twist * k), spine=(lean * .25, roll * .5 * c, -twist * .7 * k), chest=(lean * .3 + 1.2 * c2, roll * .7 * c, -twist * 1.1 * k), head=(-lean * .1 + look, 0, 0),
                 arm=dict(armL=(-arm * a * -1 + hold - 2, -armout, 0), foreL=(-elbow - max(0, a * -1) * elbow * .45, 0, -8), armR=(-arm * a + hold - 2, armout, 0), foreR=(-elbow - max(0, a) * elbow * .45, 0, 8)),
                 FL=(-wide, l[0], l[1], l[2], 3), FR=(wide, r[0], r[1], r[2], -3))
    return f
CL = {}
def clip(name, dur, fn, n=None): CL[name] = (dur, fn, n or max(2, round(dur * 30)))
def loop(t, k=1): return S(2 * PI * t * k)
def moves(old):
    clip('walk', .78, gait(1.25, .78, .6, .045, 5, .035, .014, 26, 20, 7, .022, 30, 20), 26); clip('jog', .52, gait(3.4, .52, .34, .09, 9, .055, .028, 38, 62, 10, .014, 34, 6, .08, squash=1), 22); clip('run', .44, gait(5.7, .44, .26, .13, 16, .075, .036, 52, 84, 13, .01, 40, 0, .13, squash=1), 22)
    clip('sneak', .86, gait(1.7, .86, .6, .07, 26, .15, .012, 14, 58, 7, .02, 24, 4, .04, hold=-16), 24); clip('wade', .62, gait(2.7, .62, .4, .2, 13, .05, .035, 42, 52, 12, .03, 30, 4, .06, squash=1, armout=16), 24)
    # standing: weight goes from one leg to the other, the chest breathes
    def idle(t):
        w, br = loop(t), loop(t, 2); return P(hips=(.018 * w, 0, -.022 + .004 * br), hr=(0, -2.4 * w, -3 + 1.5 * w), spine=(1 + br * .8, 1.6 * w, 1), chest=(1.4 * br, 1 * w, 2), head=(1 - 1.2 * br, 0, 7 * loop(t + .13)), arm=dict(armL=(3 + 1.5 * br, -9, 0), foreL=(-17 - 2 * br, 0, -6), armR=(2 + 1.5 * br, 9, 0), foreR=(-17 - 2 * br, 0, 6)), FL=(.012, -.03, 0, 0, 9), FR=(-.012, .03, 0, 0, -11))
    clip('idle', 5, idle, 40)
    def cold(t): q = loop(t, 14); return P(hips=(.01 * loop(t), 0, -.05), hr=(6, 0, 0), spine=(10 + q * .7, 0, 0), chest=(12 + q, 0, 2 * loop(t)), head=(8, 0, q * 2.4), R=((.06, -.235, 1.03 + .012 * loop(t, 4)), (.2, -.2, 1), (1, .1, -.1), (-1, .1, -.6)), L=((-.07, -.255, .98 + .012 * loop(t, 4)), (-.2, -.2, 1), (-1, .1, -.1), (1, .1, -.6)), FL=(-.02, 0, 0, 0, 4), FR=(.02, .01, 0, 0, -4))
    clip('cold', 2.4, cold, 60)
    # ---- how things are carried: arms and chest only, the legs go on with what they do
    low = dict(FL=(.03, -.06, 0, 0, 10), FR=(-.03, .08, 0, 0, -24)); hips = dict(hips=(0, .0, -.035))
    clip('h_spear', 3, lambda t: P(**hips, **low, spine=(3, 0, -8), chest=(3 + loop(t), 0, -12), head=(0, 0, 4), two=((-.235, -.02, .85 + .006 * loop(t)), (.2, -1, .17), (.25, .1, -1), .47, (-.4, .1, -1))), 16)
    clip('h_two', 3, lambda t: P(**hips, **low, spine=(3, 0, -4), chest=(3 + loop(t), 0, -6), two=((-.17, -.235, .8 + .006 * loop(t)), (.5, -.12, .86), (.35, -1, -.1), .33, (.2, -1, -.3))), 16)
    clip('h_bow', 3, lambda t: P(**hips, **low, chest=(2 + loop(t), 0, 6), L=((.3, -.17, .87), (-.32, -.5, .8), (.3, -1, -.5)), arm=dict(armR=(4, 9, 0), foreR=(-24, 0, 6))), 16)
    clip('h_xbow', 3, lambda t: P(**hips, **low, spine=(3, 0, -8), chest=(4 + loop(t), 0, -10), two=((-.17, -.17, .93), (.22, -1, -.32), (0, -.3, -1), .3, (0, 0, 1))), 16)
    clip('h_torch', 3, lambda t: P(**hips, **low, chest=(2 + loop(t), 0, 4), R=((-.36, -.27, 1.14 + .008 * loop(t)), (-.14, -.22, 1), (0, -1, -.1)), arm=dict(armL=(4, -9, 0), foreL=(-20, 0, -6))), 16)
    clip('h_lamp', 3, lambda t: P(**hips, **low, chest=(2 + loop(t), 0, 4), R=((-.34, -.25, .98 + .008 * loop(t)), (0, 0, 1), (0, -1, 0)), arm=dict(armL=(4, -9, 0), foreL=(-20, 0, -6))), 16)
    clip('h_tool', 3, lambda t: P(**hips, **low, chest=(2 + loop(t), 0, 3), R=((-.31, -.17, .86 + .006 * loop(t)), (.1, -.86, .5), (0, -.5, -.86)), arm=dict(armL=(4, -9, 0), foreL=(-24, 0, -6))), 16)
    clip('h_item', 3, lambda t: P(**hips, **low, chest=(2 + loop(t), 0, 3), R=((-.22, -.26, .98 + .006 * loop(t)), (.3, -.2, 1), (.5, -1, 0)), arm=dict(armL=(4, -9, 0), foreL=(-24, 0, -6))), 16)
    clip('h_shield', 3, lambda t: P(**hips, **low, chest=(2 + loop(t), 0, -8), L=((.13, -.3, 1.0 + .006 * loop(t)), (-.35, -.1, 1), (-1, -.3, 0), (1, -.2, -.5)), arm=dict(armR=(4, 9, 0), foreR=(-24, 0, 6))), 16)
    clip('h_pull', 2, lambda t: P(hips=(0, 0, -.04), hr=(8, 0, 0), spine=(9, 0, 0), chest=(9, 0, 0), L=((.15, -.2, 1.06), (0, -.1, 1), (.2, -1, 0)), R=((-.15, -.2, 1.06), (0, -.1, 1), (-.2, -1, 0))), 12)
    # ---- strikes: gather, let go, follow through, come back. Contact at .4
    A = dict(FL=(.03, -.17, 0, 0, 6), FR=(-.05, .16, 0, 6, -34)); fwd = dict(FL=(.03, -.2, 0, 0, 4), FR=(-.05, .16, .035, 26, -26))
    chop0 = lambda: P(hips=(-.03, .05, -.05), hr=(-3, 0, -24), spine=(-5, 4, -16), chest=(-6, 5, -22), two=((-.24, -.1, 1.17), (-.52, .5, .72), (.2, -.8, .55), .2, None, (-1, .5, -.2), (0, -1, -.6)), **A)
    chop1 = lambda: P(hips=(.03, -.07, -.1), hr=(8, 0, 12), spine=(12, -3, 10), chest=(10, -4, 14), two=((-.02, -.36, .84), (.3, -.95, -.02), (.95, .28, -.25), .2, None, (-1, 0, -.6), (.8, 0, -.8)), **fwd)
    chop2 = lambda: P(hips=(.04, -.06, -.1), hr=(8, 0, 22), spine=(12, -4, 16), chest=(10, -4, 20), two=((.12, -.28, .8), (.85, -.5, -.05), (.5, .85, -.3), .2, None, (-1, 0, -.6), (.8, .2, -.8)), **fwd)
    clip('chop', .62, keys([(0, chop0), (.16, chop0), (.38, chop1, slow), (.54, chop2, fast), (.66, chop2), (1, chop0)]), 26)
    over0 = lambda: P(hips=(0, .06, -.02), hr=(-7, 0, -4), spine=(-9, 0, -2), chest=(-12, 0, -2), head=(6, 0, 0), two=((-.1, -.02, 1.5), (.08, .72, .5), (0, -.5, .8), .2, None, (-1, -.4, .3), (1, -.4, .3)), **A)
    over1 = lambda: P(hips=(0, -.05, -.15), hr=(14, 0, 2), spine=(20, 0, 2), chest=(20, 0, 2), head=(-12, 0, 0), two=((-.05, -.37, .74), (.06, -.95, -.32), (0, -.3, -.95), .2, None, (-1, .2, 0), (1, .2, 0)), **fwd)
    clip('mine', .7, keys([(0, over0), (.18, over0), (.4, over1, slow), (.56, over1), (1, over0)]), 28)
    clip('smash', 1.4, keys([(0, lambda: P(**hips, **low)), (.4, over0), (.52, over0), (.64, over1, slow), (.8, over1), (1, lambda: P(**hips, **low))]), 34)
    ham0 = lambda: P(**hips, **low, spine=(6, 0, -6), chest=(6, 0, -8), R=((-.3, -.16, 1.24), (.1, .35, .9), (0, -.9, .4)), L=((.12, -.34, .9), (-1, -.2, 0), (0, -1, -.2))); ham1 = lambda: P(hips=(0, -.02, -.06), **low, spine=(12, 0, 0), chest=(12, 0, 2), R=((-.1, -.4, .95), (.15, -.98, .05), (0, 0, -1)), L=((.12, -.34, .9), (-1, -.2, 0), (0, -1, -.2)))
    clip('hammer', .5, keys([(0, ham0), (.12, ham0), (.38, ham1, slow), (.5, ham1), (1, ham0)]), 18)
    # one hand: right to left, then back again
    s0 = lambda: P(hips=(-.03, .04, -.05), hr=(0, 0, -26), spine=(2, 3, -18), chest=(0, 4, -24), R=((-.46, .06, 1.2), (-.35, .6, .72), (-.2, -.7, .7), (-1, .3, -.2)), arm=dict(armL=(-42, -14, 0), foreL=(-54, 0, -20)), **A)
    s1 = lambda: P(hips=(.02, -.07, -.09), hr=(5, 0, 6), spine=(8, -2, 6), chest=(6, -3, 10), R=((-.1, -.46, 1.0), (.1, -1, .05), (1, .1, -.2), (-1, -.1, -.3)), arm=dict(armL=(12, -24, 0), foreL=(-44, 0, 0)), **fwd)
    s2 = lambda: P(hips=(.04, -.06, -.09), hr=(5, 0, 24), spine=(9, -3, 18), chest=(7, -4, 26), R=((.24, -.3, .92), (.95, -.1, -.05), (.1, 1, -.2), (-.4, -1, -.2)), arm=dict(armL=(26, -28, 0), foreL=(-36, 0, 0)), **fwd)
    clip('slash', .5, keys([(0, s0), (.16, s0), (.38, s1, slow), (.55, s2, fast), (.68, s2), (1, s0)]), 22)
    b0 = lambda: P(hips=(.03, -.02, -.07), hr=(3, 0, 26), spine=(5, -3, 18), chest=(4, -3, 26), R=((.22, -.24, 1.16), (.75, .4, .5), (-.4, -.6, .6), (-.4, -1, .1)), arm=dict(armL=(22, -26, 0), foreL=(-40, 0, 0)), **A)
    b1 = lambda: P(hips=(0, -.07, -.1), hr=(5, 0, 2), spine=(8, 0, 0), chest=(6, 1, 0), R=((-.12, -.46, .98), (.02, -1, .02), (-1, 0, -.15), (-.8, -.2, -.6)), arm=dict(armL=(4, -20, 0), foreL=(-46, 0, 0)), **fwd)
    b2 = lambda: P(hips=(-.02, -.05, -.09), hr=(5, 0, -20), spine=(6, 2, -14), chest=(5, 3, -20), R=((-.5, -.14, .98), (-.92, -.35, .1), (-.3, .95, -.1), (-.8, .5, -.6)), arm=dict(armL=(-30, -14, 0), foreL=(-50, 0, -10)), **fwd)
    clip('slash2', .5, keys([(0, b0), (.16, b0), (.38, b1, slow), (.55, b2, fast), (.68, b2), (1, b0)]), 22)
    # both hands, wide: broad axes and halberds
    w0 = lambda: P(hips=(-.04, .05, -.06), hr=(0, 0, -34), spine=(2, 4, -22), chest=(0, 5, -28), two=((-.33, -.04, 1.02), (-.75, .55, .36), (-.5, -.7, .3), .28, None, (-1, .6, 0), (-.2, -1, -.4)), **A)
    w1 = lambda: P(hips=(.02, -.07, -.12), hr=(7, 0, 4), spine=(10, 0, 4), chest=(7, -2, 6), two=((-.05, -.3, .88), (.05, -1, .05), (1, .05, -.1), .28, None, (-1, .1, -.5), (.9, 0, -.6)), **fwd)
    w2 = lambda: P(hips=(.05, -.05, -.11), hr=(6, 0, 34), spine=(8, -4, 22), chest=(6, -4, 28), two=((.2, -.22, .92), (.93, .3, .12), (-.3, .95, 0), .28, None, (-.6, -1, -.3), (1, .4, -.4)), **fwd)
    clip('sweep', .7, keys([(0, w0), (.18, w0), (.4, w1, slow), (.6, w2, fast), (.72, w2), (1, w0)]), 28)
    # the spear: butt drawn back past the hip, then the whole body goes behind the point
    t0 = lambda: P(hips=(-.02, .09, -.07), hr=(0, 0, -30), spine=(2, 0, -18), chest=(2, 0, -20), two=((-.27, .16, .96), (.17, -1, .04), (0, 0, -1), .42, (-.4, 0, -1), (-.8, 1, .1), (.6, -.2, -1)), FL=(.02, -.12, 0, 0, 4), FR=(-.06, .17, 0, 0, -48))
    t1 = lambda: P(hips=(.02, -.13, -.12), hr=(8, 0, -4), spine=(10, 0, 0), chest=(8, 0, 6), two=((-.13, -.36, 1.0), (.03, -1, .02), (0, 0, -1), .16, (-.4, 0, -1), (-1, .2, -.4), (1, 0, -.7)), FL=(.02, -.3, 0, 0, 2), FR=(-.06, .17, .045, 32, -34))
    clip('thrust', .5, keys([(0, t0), (.16, t0), (.36, t1, slow), (.48, t1), (1, t0)]), 22)
    u0 = lambda: P(hips=(-.01, .07, -.04), hr=(-3, 0, -26), spine=(-4, 0, -14), chest=(-6, 0, -18), two=((-.27, .06, 1.33), (.12, -1, -.1), (0, 0, 1), .36, (0, -.2, -1), (-1, .5, .3), (.7, -.4, -.8)), FL=(.02, -.12, 0, 0, 4), FR=(-.06, .17, 0, 0, -44))
    u1 = lambda: P(hips=(.02, -.12, -.13), hr=(12, 0, 0), spine=(13, 0, 2), chest=(12, 0, 8), two=((-.12, -.36, 1.08), (.03, -.95, -.3), (0, 0, 1), .14, (0, -.2, -1), (-1, 0, .1), (1, 0, -.7)), FL=(.02, -.29, 0, 0, 2), FR=(-.06, .17, .045, 32, -34))
    clip('thrust2', .52, keys([(0, u0), (.16, u0), (.36, u1, slow), (.48, u1), (1, u0)]), 22)
    k0 = lambda: P(hips=(-.01, .05, -.07), hr=(0, 0, -26), spine=(6, 0, -14), chest=(4, 0, -16), R=((-.34, .04, .98), (.2, -.95, .12), (.3, 0, -1), (-.7, 1, 0)), arm=dict(armL=(-50, -8, 0), foreL=(-58, 0, -24)), **A); k1 = lambda: P(hips=(.01, -.11, -.12), hr=(8, 0, 10), spine=(10, 0, 10), chest=(8, 0, 18), R=((-.1, -.5, 1.04), (.05, -1, .06), (.3, 0, -1), (-1, .1, -.5)), arm=dict(armL=(18, -18, 0), foreL=(-60, 0, 0)), **fwd)
    clip('stab', .42, keys([(0, k0), (.14, k0), (.38, k1, slow), (.5, k1), (1, k0)]), 18)
    p0 = lambda: P(hips=(0, .07, -.03), hr=(-4, 0, -34), spine=(-6, 3, -18), chest=(-8, 4, -24), R=((-.42, .16, 1.42), (-.1, .8, .5), (0, -.4, .9), (-1, .4, .3)), arm=dict(armL=(-84, -4, 0), foreL=(-16, 0, 0)), **A); p1 = lambda: P(hips=(.02, -.1, -.1), hr=(10, 0, 14), spine=(12, -2, 12), chest=(10, -3, 18), R=((-.08, -.48, 1.12), (0, -.95, .2), (.2, -.2, -.95), (-1, 0, 0)), arm=dict(armL=(26, -22, 0), foreL=(-46, 0, 0)), **fwd)
    clip('throw', .55, keys([(0, p0), (.2, p0), (.4, p1, slow), (.6, p1), (1, p0)]), 22)
    h0 = lambda: P(hips=(0, .09, -.04), hr=(-4, 0, -38), spine=(-6, 3, -20), chest=(-8, 4, -26), R=((-.36, .14, 1.42), (.12, -1, .16), (0, -.1, 1), (-1, .5, 0)), arm=dict(armL=(-86, -4, 0), foreL=(-12, 0, 0)), **A); h1 = lambda: P(hips=(.02, -.12, -.12), hr=(10, 0, 12), spine=(12, -2, 12), chest=(10, -3, 20), R=((-.1, -.5, 1.18), (0, -1, -.2), (0, -.1, 1), (-1, 0, 0)), arm=dict(armL=(26, -22, 0), foreL=(-46, 0, 0)), **fwd)
    clip('hurl', .6, keys([(0, h0), (.2, h0), (.4, h1, slow), (.6, h1), (1, h0)]), 22)
    # ---- the bow: time is how far it is drawn
    side = dict(FL=(-.02, -.13, 0, 0, -30), FR=(.02, .13, 0, 0, -72))
    def bow(d, off=0):
        X = V(.02, -.46, 1.17); n = V(.0, -1, .0); g = V(-.03, -.36, 1.15) * (1 - d) + V(-.115, .02, 1.3) * d; return P(hips=(0, .02, -.04), hr=(0, 0, -44), spine=(0, 0, -16), chest=(-2 * d, 0, -18), look=1, head=(2, 0, 0), L=(X, (0, .06, 1), n, (1, .1, -.5)), R=(g + V(0, off, 0), (0, 0, 1), (0, -1, 0), (-1, .7, .25)), **side)
    clip('draw', 1, lambda t: bow(ease(t)), 16); clip('loose', .4, keys([(0, lambda: bow(1)), (.12, lambda: bow(.9, .1), fast), (.4, lambda: bow(.72, .12)), (1, lambda: bow(.1))]), 14)
    xb = lambda k=0, up=0: P(hips=(0, .02 + k, -.05), hr=(0, 0, -30), spine=(4 - up, 0, -12), chest=(3 - up, 0, -10), head=(5, 0, 0), look=1, two=((-.13, -.17 + k, 1.2), (.06, -1, .02 + up * .03), (0, -.25, -1), .27, (0, 0, 1), (-1, .5, -.3), (.8, -.2, -.9)), **side)
    clip('aim', 2, lambda t: xb(.003 * loop(t)), 10); clip('fire', .4, keys([(0, xb), (.12, lambda: xb(.05, 5), fast), (1, xb)]), 14)
    ld = lambda y: P(hips=(0, .02, -.1), spine=(16, 0, 0), chest=(16, 0, 0), head=(8, 0, 0), L=((.08, -.34, .74), (0, -.35, -1), (-.6, -1, 0)), R=((-.03, -.33 + (1 - y) * .04, .6 + .3 * y), (1, 0, .1), (0, -1, -.5), (-1, .4, 0)), **low)
    clip('load', 1.2, keys([(0, xb), (.2, lambda: ld(.1)), (.55, lambda: ld(1)), (.68, lambda: ld(1)), (.8, lambda: ld(.5)), (1, xb)]), 30)
    # ---- a roll, a blow taken, picking up
    def roll(t):
        k = S(PI * min(1, t * 1.05)); a = 360 * ease(t); q = a if a <= 180 else a - 360; r = .5 * k; c = V(0, 0, .42); R = rx(a); off = c - R @ V(0, 0, .56) + V(0, 0, .14 * (1 - k)) if 0 < t < 1 else V(0, 0, 0); return P(root=(a, 0, 0, *off), hips=(0, 0, -.06 * k), hr=(26 * k, 0, 0), spine=(34 * k, 0, 0), chest=(34 * k, 0, 0), head=(34 * k, 0, 0), arm=dict(armL=(-66 * k, -8, -20 * k), foreL=(-96 * k, 0, 0), armR=(-66 * k, 8, 20 * k), foreR=(-96 * k, 0, 0), legL=(-104 * k, 0, 0), shinL=(118 * k, 0, 0), legR=(-88 * k, 0, 0), shinR=(118 * k, 0, 0)))
    clip('roll', .46, roll, 22)
    clip('hurt', .4, keys([(0, lambda: P(**hips, **low)), (.22, lambda: P(hips=(0, .07, -.07), hr=(-6, 0, 8), spine=(-10, 0, 8), chest=(-14, 4, 10), head=(-8, 0, 0), arm=dict(armL=(-34, -26, 0), foreL=(-64, 0, 0), armR=(-28, 28, 0), foreR=(-60, 0, 0)), **low), fast), (1, lambda: P(**hips, **low))]), 14)
    down = lambda: P(hips=(0, .1, -.31), hr=(26, 0, -6), spine=(24, 0, 0), chest=(20, 0, 4), head=(-10, 0, 0), R=((-.14, -.38, .22), (0, -1, 0), (0, 0, -1)), L=((.2, -.2, .52), (0, -1, 0), (0, 0, -1)), FL=(.02, -.12, 0, 0, 4), FR=(-.02, .2, .06, 38, -6)); stand = lambda: P(**hips, **low)
    clip('pick', .5, keys([(0, stand), (.42, down, fast), (.58, down), (1, stand)]), 20)
    def kneel(t): a = loop(t, 2); return P(hips=(0, .1, -.33), hr=(16, 0, -4), spine=(16 + a, 0, 0), chest=(14 + a, 0, 5 * loop(t)), head=(6, 0, 0), R=((-.1, -.38, .5 + .035 * a), (.5, -.8, .3), (.2, -.3, -1)), L=((.12, -.36, .48 - .02 * a), (-.5, -.8, .2), (-.2, -.3, -1)), FL=(.03, -.14, 0, 0, 8), FR=(-.02, .22, .07, 46, -8))
    clip('kneel', 1.6, kneel, 32)
    def push(t): a = loop(t); return P(hips=(0, .02, -.05 + .01 * a), hr=(6, 0, 0), spine=(10 + 3 * a, 0, 0), chest=(8 + 3 * a, 0, 0), R=((-.12, -.36 - .06 * a, .96), (1, 0, 0), (0, -1, -.4)), L=((.12, -.36 - .06 * a, .96), (1, 0, 0), (0, -1, -.4)), **low)
    clip('work', 1.1, push, 20)
    # ---- in the water: a breaststroke along the surface, and staying where one is. The surface is about 1.13 above the feet
    def prone(a, up=0): c = V(0, 0, .56 + .4); R = rx(a); return (a, 0, 0, *(c - R @ c + V(0, .28, .16 + up)))
    s0_ = lambda: P(root=prone(74), hr=(4, 0, 0), spine=(-8, 0, 0), chest=(-10, 0, 0), head=(-46, 0, 0), arm=dict(armL=(-168, -6, 0), foreL=(-6, 0, 0), armR=(-168, 6, 0), foreR=(-6, 0, 0), legL=(6, -4, 0), shinL=(6, 0, 0), legR=(6, 4, 0), shinR=(6, 0, 0)))
    s1_ = lambda: P(root=prone(66, .04), hr=(2, 0, 0), spine=(-14, 0, 0), chest=(-16, 0, 0), head=(-34, 0, 0), arm=dict(armL=(-108, -66, 0), foreL=(-30, 0, 0), armR=(-108, 66, 0), foreR=(-30, 0, 0), legL=(2, -6, 0), shinL=(22, 0, 0), legR=(2, 6, 0), shinR=(22, 0, 0)))
    s2_ = lambda: P(root=prone(58, .07), hr=(0, 0, 0), spine=(-14, 0, 0), chest=(-14, 0, 0), head=(-26, 0, 0), arm=dict(armL=(-56, -20, 0), foreL=(-118, 0, -18), armR=(-56, 20, 0), foreR=(-118, 0, 18), legL=(-52, -26, 0), shinL=(104, 0, 0), legR=(-52, 26, 0), shinR=(104, 0, 0)))
    s3_ = lambda: P(root=prone(70, .02), hr=(4, 0, 0), spine=(-8, 0, 0), chest=(-10, 0, 0), head=(-42, 0, 0), arm=dict(armL=(-140, -8, 0), foreL=(-40, 0, -8), armR=(-140, 8, 0), foreR=(-40, 0, 8), legL=(-8, -30, 0), shinL=(24, 0, 0), legR=(-8, 30, 0), shinR=(24, 0, 0)))
    clip('swim', 1.45, keys([(0, s0_), (.2, s0_), (.42, s1_), (.6, s2_), (.78, s3_, fast), (1, s0_)]), 34)
    def tread(t): a, b = loop(t), Co(2 * PI * t); return P(hips=(0, 0, .02 * loop(t, 2)), hr=(10, 0, 3 * a), spine=(4, 0, 0), chest=(2, 0, 0), head=(-14, 0, 4 * a), arm=dict(armL=(-42 + 10 * a, -44 - 14 * b, 0), foreL=(-52, 0, -18 * b), armR=(-42 - 10 * a, 44 + 14 * b, 0), foreR=(-52, 0, 18 * b), legL=(-30 + 24 * a, -8, 0), shinL=(46 - 26 * b, 0, 0), legR=(-30 - 24 * a, 8, 0), shinR=(46 + 26 * b, 0, 0)))
    clip('tread', 1.5, tread, 30)
    # ---- snow: with a shovel, with bare hands
    d0 = lambda: P(hips=(-.02, .06, -.05), hr=(4, 0, -14), spine=(8, 0, -10), chest=(8, 0, -14), two=((-.26, .02, 1.0), (.22, -.86, -.46), (0, -.47, .88), .46, None, (-1, .5, -.2), (.3, -.6, -.9)), FL=(.02, -.16, 0, 0, 6), FR=(-.05, .16, 0, 6, -30))
    d1 = lambda: P(hips=(0, -.10, -.20), hr=(16, 0, -4), spine=(20, 0, -2), chest=(14, 0, -4), head=(-14, 0, 0), two=((-.17, -.20, .80), (.10, -.90, -.42), (0, -.42, .90), .46, None, (-1, .4, 0), (.6, -.3, -.9)), FL=(.02, -.26, 0, 0, 5), FR=(-.05, .18, .04, 28, -24))
    d2 = lambda: P(hips=(.02, .02, -.06), hr=(2, 0, 20), spine=(4, 0, 18), chest=(2, 0, 24), two=((-.02, -.24, 1.02), (.80, -.52, .30), (-.25, .16, .95), .46, None, (-1, .1, -.5), (.8, .3, -.8)), FL=(.03, -.17, 0, 0, 14), FR=(-.05, .16, .02, 16, -20))
    clip('dig', .74, keys([(0, d0), (.12, d0), (.36, d1, slow), (.46, d1), (.70, d2, fast), (.80, d2), (1, d0)]), 30)
    sc = lambda k: (lambda: P(hips=(0, .02, -.36), hr=(24, 0, 0), spine=(24, 0, 0), chest=(18, 0, 0), head=(-26, 0, 0), R=((-.14, -.52 + .24 * k, .36 + .12 * k), (1, .1, 0), (0, -.6, -.8)), L=((.14, -.52 + .24 * k, .36 + .12 * k), (1, -.1, 0), (0, -.6, -.8)), FL=(.05, -.14, 0, 0, 14), FR=(-.07, .16, .05, 34, -16)))
    clip('scoop', .62, keys([(0, sc(1)), (.36, sc(0), slow), (.72, sc(1.2), fast), (1, sc(1))]), 24)
    # ---- through the ice: down, up again, arms over the edge, and out on the belly
    kick = lambda t, k=1: dict(legL=(-24 + 26 * k * loop(t), -7, 0), shinL=(40 - 24 * k * Co(2 * PI * t), 0, 0), legR=(-24 - 26 * k * loop(t), 7, 0), shinR=(40 + 24 * k * Co(2 * PI * t), 0, 0))
    def hang(t): a, b = loop(t), loop(t, 3); return P(hips=(.02 * a, -.05, .02 * b), hr=(16, 2 * a, 3 * a), spine=(12, 0, 0), chest=(10 + 2 * b, 0, 3 * a), head=(-24 + 3 * b, 0, 7 * a), root=(0, 0, 0, 0, 0, 0), R=((-.24, -.54 - .03 * a, 1.20), (-1, -.3, 0), (0, -.25, -1), (-1, .1, .2)), L=((.24, -.54 + .03 * a, 1.20), (1, -.3, 0), (0, -.25, -1), (1, .1, .2)), arm=kick(t))
    clip('hang', 1.5, hang, 36)
    p0 = lambda: P(hips=(0, 0, -.05), chest=(-6, 0, 0), arm=dict(armL=(-30, -60, 0), foreL=(-30, 0, 0), armR=(-30, 60, 0), foreR=(-30, 0, 0)), root=(0, 0, 0, 0, 0, 0)); p1 = lambda: P(hips=(0, .02, .04), hr=(-8, 0, 0), spine=(-6, 0, 0), chest=(-8, 0, 0), head=(-20, 0, 0), arm=dict(armL=(-150, -34, 0), foreL=(-16, 0, 0), armR=(-150, 34, 0), foreR=(-16, 0, 0), legL=(-30, -6, 0), shinL=(50, 0, 0), legR=(-6, 6, 0), shinR=(30, 0, 0)), root=(0, 0, 0, 0, 0, 0)); p2 = lambda: P(hips=(0, 0, 0), hr=(20, 0, 0), spine=(16, 0, 0), chest=(12, 0, 0), head=(-10, 0, 0), arm=dict(armL=(-90, -50, 0), foreL=(-60, 0, 0), armR=(-90, 50, 0), foreR=(-60, 0, 0), legL=(-60, -8, 0), shinL=(90, 0, 0), legR=(-40, 8, 0), shinR=(80, 0, 0)), root=(0, 0, 0, 0, 0, 0))
    clip('plunge', .9, keys([(0, p0), (.2, p1, slow), (.5, p2), (.72, p1), (1, lambda: hang(0))]), 26)
    def flat(a, y, z): c = V(0, 0, .96); return (a, 0, 0, *(V(0, y, z) - rx(a) @ c))
    c1 = lambda: P(hips=(0, -.08, .05), hr=(20, 0, 0), spine=(14, 0, 0), chest=(6, 0, 0), head=(-28, 0, 0), root=(6, 0, 0, 0, 0, 0), R=((-.27, -.44, .86), (-1, -.2, 0), (0, -.25, -1), (-1, .6, .2)), L=((.27, -.44, .86), (1, -.2, 0), (0, -.25, -1), (1, .6, .2)), arm=kick(.25))
    c2 = lambda: P(root=flat(78, .10, .19), spine=(-10, 0, 0), chest=(-14, 0, 0), head=(-46, 0, 0), arm=dict(armL=(-128, -30, 0), foreL=(-52, 0, -10), armR=(-150, 26, 0), foreR=(-20, 0, 8), legL=(-46, -30, 0), shinL=(80, 0, 0), legR=(4, 6, 0), shinR=(8, 0, 0)))
    c3 = lambda: P(root=flat(80, -.02, .17), spine=(-8, 0, 0), chest=(-12, 0, 0), head=(-44, 0, 0), arm=dict(armL=(-152, -24, 0), foreL=(-18, 0, -8), armR=(-124, 30, 0), foreR=(-54, 0, 10), legL=(4, -6, 0), shinL=(8, 0, 0), legR=(-50, 32, 0), shinR=(84, 0, 0)))
    c4 = lambda: P(root=flat(62, .0, .42), spine=(6, 0, 0), chest=(4, 0, 0), head=(-40, 0, 0), arm=dict(armL=(-70, -8, 0), foreL=(-8, 0, 0), armR=(-70, 8, 0), foreR=(-8, 0, 0), legL=(-66, -6, 0), shinL=(92, 0, 0), legR=(-58, 6, 0), shinR=(88, 0, 0)))
    clip('climbout', 1.7, keys([(0, lambda: hang(0)), (.20, c1, slow), (.42, c2), (.60, c3), (.76, c4), (1, lambda: kneel(0))]), 46)
    # too much on one's back to roll: the knees give a little, that is all
    clip('slump', .55, keys([(0, lambda: P(**hips, **low)), (.32, lambda: P(hips=(.03, -.03, -.17), hr=(9, 4, 6), spine=(13, 3, 4), chest=(11, 2, 4), head=(-6, 0, 0), arm=dict(armL=(12, -20, 0), foreL=(-34, 0, 0), armR=(-6, 20, 0), foreR=(-34, 0, 0)), **low), slow), (1, lambda: P(**hips, **low))]), 20)
    # a horn at the lips: a breath, then the whole chest behind it
    def horned(k, q=0): return P(hips=(0, .01 * k, -.03), hr=(-3 * k, 0, 0), spine=(-6 * k, 0, 0), chest=(-10 * k + q, 0, 4), head=(-8 * k, 0, 0), R=((-.02, -.37 - .01 * k, 1.38 + .075 * k), (.02, -.96, .16 + .1 * k), (-.35, -.2, -1), (-1, -.2, -.5)), L=((.24, -.1, .95), (.2, -.3, 1), (1, .1, -.1), (1, .4, -.5)), **low)
    clip('horn', 1.3, keys([(0, lambda: P(**hips, **low)), (.2, lambda: horned(.2)), (.34, lambda: horned(1, -4)), (.5, lambda: horned(1, 1)), (.72, lambda: horned(1, -1)), (.84, lambda: horned(.3)), (1, lambda: P(**hips, **low))]), 34)
    # beside a fire: a piece of wood thrown in underhand, and a stick turned between the fingers
    kn = dict(hips=(0, .06, -.40), FL=(.03, -.20, 0, 0, 6), FR=(-.03, .28, .05, 52, -8))
    clip('feed', .56, keys([(0, lambda: kneel(0)), (.3, lambda: P(**kn, hr=(6, 0, -14), spine=(10, 0, -12), chest=(8, 0, -14), head=(4, 0, 18), R=((-.36, .02, .5), (0, -1, .2), (-1, 0, 0), (-1, .5, .1)), L=((.2, -.26, .55), (1, -.4, 0), (0, -1, -.2), (1, .4, -.4))), slow), (.58, lambda: P(**kn, hr=(16, 0, 6), spine=(14, 0, 6), chest=(10, 0, 8), head=(-12, 0, -8), R=((-.1, -.62, .72), (0, -.6, .8), (-1, -.2, 0), (-1, .5, -.3)), L=((.22, -.2, .52), (1, -.4, 0), (0, -1, -.2), (1, .4, -.4)))), (1, lambda: kneel(0))]), 20)
    def twist(k): return P(**kn, hr=(14, 0, 4), spine=(12, 0, 4), chest=(10, 0, 6), head=(2, 0, -4), R=((-.07, -.55, .56), (.3 + .1 * k, -.8, .4 * k), (-1 + abs(k) * .4, -.2, k), (-1, .5, -.3)), L=((.22, -.2, .52), (1, -.4, 0), (0, -1, -.2), (1, .4, -.4)))
    clip('turnit', .5, keys([(0, lambda: kneel(0)), (.3, lambda: twist(-1)), (.62, lambda: twist(1)), (1, lambda: kneel(0))]), 20)
    # ---- the rest as it was, on the new skeleton
    for n in ('sit', 'sitback', 'sitlow', 'sleep', 'fall', 'downed', 'eat', 'fish', 'reel', 'ski', 'wave', 'play', 'roar'):
        d, fr = old[n]; m = len(fr) - 1; ps = [was(p, **({'footL': (-8, 0, 0), 'footR': (-8, 0, 0)} if n == 'sitlow' else {'footL': (28, 0, 0), 'footR': (28, 0, 0)} if n in ('sleep', 'downed') else {'footL': tuple(-(p['legL'][0] + p['shinL'][0] + p['hips'][0]) if i == 0 else 0 for i in range(3)), 'footR': tuple(-(p['legR'][0] + p['shinR'][0] + p['hips'][0]) if i == 0 else 0 for i in range(3))} if n == 'ski' else {})) for p in fr]
        clip(n, d, (lambda ps, m: lambda t: blend(ps[min(int(t * m), m - 1)], ps[min(int(t * m), m - 1) + 1], t * m - min(int(t * m), m - 1)))(ps, m), m)

def bake(ob):
    import bpy
    from mathutils import Quaternion, Vector
    R0 = {b.name: b.matrix_local.to_3x3() for b in ob.data.bones}; ad = ob.animation_data or ob.animation_data_create()
    for pb in ob.pose.bones: pb.rotation_mode = 'QUATERNION'
    for name, (dur, fn, n) in CL.items():
        act = bpy.data.actions.new(name); ad.action = act; prev = {}
        for k in range(n + 1):
            q, T = fn(k / n); fr = 1 + k * dur * 24 / n
            for b, v in q.items():
                pb = ob.pose.bones[b]; M = R0[b]; r = (M.inverted() @ Quaternion(v).to_matrix() @ M).to_quaternion()
                if b in prev and prev[b].dot(r) < 0: r.negate()
                prev[b] = r; pb.rotation_quaternion = r; pb.keyframe_insert('rotation_quaternion', frame=fr)
                if b in ('root', 'hips'): pb.location = M.inverted() @ Vector(T.get(b, (0, 0, 0))); pb.keyframe_insert('location', frame=fr)
        act.use_fake_user = True; ad.action = None
        for pb in ob.pose.bones: pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
def opened(cache):
    import bpy
    bpy.ops.wm.open_mainfile(filepath=f'{cache}/human.blend'); bpy.context.scene.render.fps = 24; ob = bpy.data.objects['human_rig']; moves(json.load(open(f'{cache}/old.json'))); return ob, [o for o in bpy.data.objects if o.type == 'MESH']
def out(cache, path):
    import lib; ob, ms = opened(cache); bake(ob); lib.export(path, [ob] + ms, anim=True); json.dump(dict(walk=1.25, jog=3.4, run=5.7, sneak=1.7, wade=2.7), open(path[:-3] + 'gait', 'w')); print('OK', path, len(ms), 'parts', len(CL), 'clips')
GEAR = dict(horn='i_horn', dig='i_ironspear', chop='i_ironaxe', mine='i_ironpick', hammer='i_hammer', slash='i_sword', slash2='i_sword', sweep='i_battleaxe', thrust='i_ironspear', thrust2='i_ironspear', stab='i_ironknife', throw='i_throwaxe', hurl='i_harpoon', draw='i_bow', loose='i_bow', aim='i_crossbow', fire='i_crossbow', load='i_crossbow', h_spear='i_ironspear', h_two='i_battleaxe', h_bow='i_bow', h_xbow='i_crossbow', h_torch='i_torch', h_lamp='i_lantern', h_tool='i_ironaxe')
def sheet(cache, png, specs):
    import bpy, lib
    from mathutils import Matrix, Vector
    sys.path.append(os.path.join(HERE, '../../../tools/blender')); ob, ms = opened(cache); import nature, buildings, items, homes, stuff, hearth; from sheet import setup_render; lib.PREVIEW = True; tools = {g: lib.make(g) for g in {GEAR[s.split(':')[0]] for s in specs if s.split(':')[0] in GEAR}}; show = {'base', 'hair', 'coat_anorak', 'mitt_wool', 'boot_leather', 'scarf', 'pack'}; n = len(specs); cols = min(n, 8); rows = math.ceil(n / cols); sp = 1.75; mine = []
    for i, s in enumerate(specs):
        a, _, t = s.partition(':'); t, _, side = t.partition('@'); dur, fn, _ = CL[a]; q, T = fn(float(t or 0)); B.reset(); [B.set(k, mat(v)) for k, v in q.items()]; [B.shift(k, v) for k, v in T.items()]; at = Matrix.Translation((i % cols * sp, -(i // cols) * sp * 1.62, 0)) @ Matrix.Rotation(math.radians(float(side or -35)), 4, 'Z')
        G = {k: Matrix.Translation(Vector(B.g(k)[1])) @ Matrix([list(r) for r in B.g(k)[0]]).to_4x4() @ Matrix.Translation(-Vector(J[k][1])) for k in J}
        for o in ms:
            if o.name not in show: continue
            me = o.data.copy(); gn = [g.name for g in o.vertex_groups]
            for v, w in zip(me.vertices, o.data.vertices): v.co = sum(((G[gn[g.group]] @ w.co) * g.weight for g in w.groups), Vector())
            no = bpy.data.objects.new('x', me); no.matrix_world = at; mine.append(no)
        if a in GEAR:
            g = tools[GEAR[a]]; h = 'handL' if 'bow' in GEAR[a] and 'cross' not in GEAR[a] else 'handR'; R, o = B.g(h); hold = np.stack([V(0, 0, -1), V(1, 0, 0), V(0, -1, 0)], 1); hold = np.stack([V(-1, 0, 0), V(0, 0, -1), V(0, -1, 0)], 1) if h == 'handL' else hold; M = Matrix([list(r) for r in R @ hold]).to_4x4(); no = bpy.data.objects.new('t', g.data); no.matrix_world = at @ Matrix.Translation(Vector(o + R @ GRIP)) @ M; mine.append(no)
    for o in list(bpy.data.objects): o.hide_render = o not in mine
    for o in mine: bpy.context.scene.collection.objects.link(o)
    bpy.ops.mesh.primitive_plane_add(size=200); s = setup_render(240 * cols, 370 * rows, 12); cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = max(cols, rows * 1.56) * sp; co = bpy.data.objects.new('c', cam); s.collection.objects.link(co); el = math.radians(28); co.location = ((cols - 1) * sp / 2, -(rows - 1) * sp * .81 - 40 * math.cos(el), .75 + 40 * math.sin(el)); co.rotation_euler = (math.pi / 2 - el, 0, 0); cam.clip_end = 200; s.camera = co; s.render.filepath = png; bpy.ops.render.render(write_still=True)
if __name__ == '__main__':
    a = sys.argv
    if a[1] == 'shape': shape(a[2])
    elif a[1] == 'moves': out(a[2], a[3])
    elif a[1] == 'sheet': sheet(a[2], a[3], a[4:])
