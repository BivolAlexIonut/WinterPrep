"""Rigged characters. All bones point +Z at rest so poses are plain world-axis
rotations: rx<0 swings a limb forward, ry leans sideways, rz yaws."""
import math, sys
from lib import *
S, Co, PI = math.sin, math.cos, math.pi

class Rig:
    def __init__(self, name, bones):
        """bones: {name: (parent, (x,y,z))}"""
        self.name = name; self.defs = bones
        arm = bpy.data.armatures.new(name + '_rig'); self.ob = bpy.data.objects.new(name, arm)
        bpy.context.scene.collection.objects.link(self.ob); bpy.context.view_layer.objects.active = self.ob
        bpy.ops.object.mode_set(mode='EDIT')
        for n, (p, h) in bones.items():
            b = arm.edit_bones.new(n); b.head = h; b.tail = Vector(h) + Vector((0, 0, .1)); b.roll = 0
            if p: b.parent = arm.edit_bones[p]
        bpy.ops.object.mode_set(mode='OBJECT')
        self.meshes = []
        for pb in self.ob.pose.bones: pb.rotation_mode = 'QUATERNION'
        self.B = {b.name: b.matrix_local.to_3x3() for b in arm.bones}

    def skin(self, m, **kw):
        ob = m.build(**({'ground': False, 'ao_dist': .35, 'ao': .5} | kw)); groups = {}
        for f, col, g, bone in m.f:
            for i in f: groups.setdefault(bone or 'root', set()).add(i)
        for b, idx in groups.items(): ob.vertex_groups.new(name=b).add(list(idx), 1, 'REPLACE')
        ob.parent = self.ob; md = ob.modifiers.new('a', 'ARMATURE'); md.object = self.ob
        self.meshes.append(ob); return ob

    def anim(self, name, dur, fn, n=None):
        """fn(t in 0..1) -> {bone: (rx,ry,rz) or (rx,ry,rz,dx,dy,dz)}"""
        n = n or max(2, round(dur * 14)); act = bpy.data.actions.new(name); ad = self.ob.animation_data or self.ob.animation_data_create()
        ad.action = act
        prev = {}
        for k in range(n + 1):
            pose = fn(k / n); fr = 1 + k * dur * 24 / n
            for b in self.defs:
                v = pose.get(b, (0, 0, 0)); pb = self.ob.pose.bones[b]; B = self.B[b]
                q = (B.inverted() @ Euler([math.radians(a) for a in v[:3]], 'XYZ').to_matrix() @ B).to_quaternion()
                if b in prev and prev[b].dot(q) < 0: q.negate()
                prev[b] = q; pb.rotation_quaternion = q; pb.keyframe_insert('rotation_quaternion', frame=fr)
                if len(v) > 3 or b in ('hips', 'root', 'body'):
                    d = Vector(v[3:]) if len(v) > 3 else Vector(); pb.location = B.inverted() @ d; pb.keyframe_insert('location', frame=fr)
        act.use_fake_user = True
        ad.action = None
        for pb in self.ob.pose.bones: pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
        return act

# ============================ humans ============================
HB = dict(root=(None, (0, 0, 0)), hips=('root', (0, 0, .74)), spine=('hips', (0, 0, .9)), head=('spine', (0, 0, 1.3)),
          armL=('spine', (.25, 0, 1.2)), foreL=('armL', (.29, 0, .96)), handL=('foreL', (.31, 0, .73)),
          armR=('spine', (-.25, 0, 1.2)), foreR=('armR', (-.29, 0, .96)), handR=('foreR', (-.31, 0, .73)),
          legL=('hips', (.11, 0, .72)), shinL=('legL', (.115, 0, .4)), legR=('hips', (-.11, 0, .72)), shinR=('legR', (-.115, 0, .4)))
SIDES = (('L', 1), ('R', -1))

def head_(m, skin='skin', beard=None, brow='leather2'):
    m.bone = 'head'
    m.box((.34, .32, .34), (0, 0, 1.49), skin, bevel=.075, taper=(.95, .95)); m.box((.07, .07, .08), (0, -.175, 1.47), skin, bevel=.02)
    for _, s in SIDES: m.box((.035, .02, .055), (s * .075, -.163, 1.535), 'black', vary=0); m.box((.075, .02, .02), (s * .078, -.165, 1.585), brow, (0, s * 6, 0)); m.ico(.04, (s * .115, -.145, 1.455), 'meat2', (1, .4, .7), sub=0)
    if beard: m.box((.3, .12, .17), (0, -.12, 1.375), beard, bevel=.04, taper=(1.1, 1)); m.box((.16, .06, .04), (0, -.18, 1.425), beard, bevel=.012)
def legs_(m, c='navy'):
    m.bone = 'hips'; m.box((.36, .25, .2), (0, 0, .75), c, bevel=.05)
    for n, s in SIDES:
        m.bone = 'leg' + n; m.cyl(.085, .1, .36, (s * .11, 0, .38), c, seg=8); m.bone = 'shin' + n; m.cyl(.08, .086, .3, (s * .115, 0, .12), c, seg=8); m.ico(.088, (s * .115, 0, .4), c)
def boots_(m, c, cuff, h=.24):
    for n, s in SIDES:
        m.bone = 'shin' + n; m.box((.165, .31, .12), (s * .12, -.055, .06), c, bevel=.035); m.cyl(.09, .1, h - .06, (s * .118, .01, .08), c, seg=8); m.cyl(.11, .11, .06, (s * .118, .01, h), cuff, seg=8)
def torso_(m, c, hem=None, z0=.72, w=.46, d=.31, belt=None, trim=None):
    m.bone = 'spine'; m.box((w, d, .42), (0, 0, 1.07), c, bevel=.08, taper=(.86, .9)); m.bone = 'hips'; m.box((w * 1.0, d * 1.02, .3), (0, 0, z0 + .11), c, bevel=.06, taper=(.94, .94))
    if hem: m.box((w * 1.06, d * 1.1, .07), (0, 0, z0 - .02), hem, bevel=.025)
    if belt: m.box((w * 1.0, d * 1.06, .06), (0, 0, z0 + .2), belt, bevel=.015); m.box((.08, .03, .07), (0, -d * .54, z0 + .2), 'gold')
def arms_(m, c, cuff=None, r=.085):
    for n, s in SIDES:
        m.bone = 'arm' + n; m.ico(r * 1.2, (s * .25, 0, 1.19), c); m.rod((s * .25, 0, 1.2), (s * .29, 0, .95), r, c, r2=r * .92, seg=8)
        m.bone = 'fore' + n; m.ico(r * .95, (s * .29, 0, .96), c); m.rod((s * .29, 0, .97), (s * .31, 0, .77), r * .93, c, r2=r * .85, seg=8)
        if cuff: m.cyl(r * 1.08, r * 1.08, .06, (s * .308, 0, .77), cuff, seg=8)
def hands_(m, c, cuff=None):
    for n, s in SIDES:
        m.bone = 'fore' + n; m.box((.105, .12, .14), (s * .315, 0, .7), c, bevel=.035); m.box((.045, .05, .08), (s * .27, -.05, .73), c, (20, 0, 0), bevel=.012)
        if cuff: m.cyl(.09, .08, .05, (s * .31, 0, .755), cuff, seg=8)

def human():
    r = Rig('human', HB); P = {}
    def part(name, fn, **kw):
        m = Model(name); fn(m); P[name] = r.skin(m, **kw)
    part('base', lambda m: (head_(m), legs_(m)))
    def hair(m, c='leather'):
        m.bone = 'head'; m.box((.37, .34, .14), (0, .02, 1.655), c, bevel=.05); m.box((.37, .1, .3), (0, .145, 1.53), c, bevel=.04)
        for _, s in SIDES: m.box((.05, .2, .22), (s * .17, .05, 1.56), c, bevel=.02)
    part('hair', hair)
    part('beard', lambda m: (setattr(m, 'bone', 'head'), m.box((.31, .13, .2), (0, -.115, 1.365), 'leather', bevel=.045, taper=(1.12, 1)), m.box((.17, .06, .04), (0, -.18, 1.425), 'leather', bevel=.012)))
    def anorak(m):
        torso_(m, 'white', 'cream', belt='leather'); arms_(m, 'white', 'cream'); m.bone = 'spine'; m.box((.24, .04, .13), (0, -.155, 1.08), 'cream', bevel=.012); m.cyl(.15, .13, .09, (0, .02, 1.25), 'cream', seg=9); m.ico(.13, (0, .14, 1.27), 'white', (1.2, .7, .9), jitter=.05)
    part('coat_anorak', anorak)
    def sweater(m):
        torso_(m, 'navy', 'red', w=.45); arms_(m, 'navy', 'red'); m.bone = 'spine'; m.box((.455, .315, .13), (0, 0, 1.18), 'white', bevel=.03, taper=(.9, .92)); m.cyl(.12, .11, .09, (0, 0, 1.25), 'red', seg=9)
        for s in (-1, 1):
            for i in range(5): m.box((.045, .012, .045), ((i - 2) * .08, s * .155, 1.18), 'red', (0, 45, 0))
            for i in range(5): m.box((.02, .012, .02), ((i - 2) * .08 + .04 * (i % 2), s * .152, 1.03), 'white')
    part('coat_sweater', sweater)
    def hide(m):
        torso_(m, 'hide', 'furlt', z0=.62, w=.5, d=.35, belt='red'); arms_(m, 'hide', 'furlt', .095); m.bone = 'spine'; m.cyl(.19, .15, .1, (0, .01, 1.24), 'furlt', seg=9, jitter=.01); m.box((.05, .03, .36), (0, -.165, 1.05), 'red'); m.box((.05, .03, .36), (.05, -.163, 1.05), 'yellow')
    part('coat_hide', hide)
    def bear(m):
        torso_(m, 'leather2', 'furdk', z0=.62, w=.5, d=.36, belt='leather'); arms_(m, 'furdk', 'fur', .1); m.bone = 'spine'; m.ico(.32, (0, .05, 1.2), 'furdk', (1.12, .8, .5), jitter=.1); m.box((.52, .1, .72), (0, .2, .9), 'furdk', (6, 0, 0), bevel=.04, taper=(.8, 1)); m.box((.14, .03, .05), (0, -.2, 1.18), 'gold')
        for _, s in SIDES: m.ico(.05, (s * .28, 0, 1.36), 'furdk')
    part('coat_bear', bear)
    def lowhair(m, c='leather'):
        m.bone = 'head'; m.box((.35, .09, .2), (0, .145, 1.47), c, bevel=.03)
        for _, s in SIDES: m.box((.04, .15, .12), (s * .17, .06, 1.53), c, bevel=.015)
    def woolhat(m):
        lowhair(m); m.box((.385, .37, .09), (0, 0, 1.625), 'cream', bevel=.03); m.cyl(.19, .11, .17, (0, 0, 1.66), 'white', seg=10); m.ico(.07, (0, 0, 1.87), 'cream', jitter=.12)
    part('hat_wool', woolhat)
    def furhat(m):
        lowhair(m); m.cyl(.235, .235, .13, (0, 0, 1.58), 'furlt', seg=10, jitter=.008); m.cyl(.2, .13, .12, (0, 0, 1.7), 'leather', seg=10)
        for _, s in SIDES: m.box((.06, .17, .24), (s * .195, .03, 1.48), 'furlt', bevel=.025)
    part('hat_fur', furhat)
    part('scarf', lambda m: (setattr(m, 'bone', 'spine'), m.cyl(.17, .155, .09, (0, -.005, 1.27), 'white', seg=9), m.box((.09, .04, .26), (.09, -.18, 1.14), 'white', (0, 8, 0), bevel=.01), m.box((.092, .042, .03), (.105, -.18, 1.05), 'cream', (0, 8, 0))))
    part('mitt_bare', lambda m: hands_(m, 'skin')); part('mitt_wool', lambda m: hands_(m, 'white', 'red')); part('mitt_fur', lambda m: hands_(m, 'leather', 'furlt'))
    part('boot_leather', lambda m: boots_(m, 'leather2', 'leather', .2)); part('boot_hide', lambda m: boots_(m, 'leather', 'furlt', .3))
    def pack(m):
        m.bone = 'spine'; m.box((.36, .2, .42), (0, .25, 1.05), 'leather', bevel=.06); m.box((.37, .22, .12), (0, .25, 1.24), 'leather2', bevel=.04); m.cyl(.07, .07, .44, (-.22, .25, 1.36), 'red', (0, 90, 0), seg=8); m.box((.2, .07, .16), (0, .37, .97), 'leather2', bevel=.02)
    part('pack', pack)
    for i in range(3):
        def lg(m, i=i): m.bone = 'spine'; m.log((-.62, .3 + (.12 if i == 2 else .22 * i), 1.28 + (.2 if i == 2 else 0)), (.62, .3 + (.12 if i == 2 else .22 * i), 1.28 + (.2 if i == 2 else 0)), .115, ['bark', 'birch', 'bark2'][i], 8)
        part(f'logs{i + 1}', lg)
    def skis(m):
        for n, s in SIDES: m.bone = 'shin' + n; m.box((.1, 1.7, .025), (s * .12, -.08, -.0), 'red'); m.box((.1, .24, .025), (s * .12, -1.03, .05), 'red2', (-26, 0, 0)); m.box((.075, .3, .006), (s * .12, -.55, .016), 'white')
    part('skis', skis, ao=0)
    # ---- NPCs sharing the rig
    def sami(m):
        head_(m, 'skin2', 'white', 'white'); legs_(m, 'hide'); boots_(m, 'furlt', 'red', .26); torso_(m, 'blue', 'red', z0=.6, w=.5, d=.34, belt='leather2'); arms_(m, 'blue', 'red'); hands_(m, 'hide', 'furlt')
        m.bone = 'hips'; m.box((.55, .39, .03), (0, 0, .68), 'yellow', bevel=.01); m.box((.55, .39, .03), (0, 0, .72), 'green', bevel=.01); m.bone = 'spine'; m.cyl(.17, .14, .09, (0, 0, 1.24), 'red', seg=9); m.box((.07, .03, .34), (0, -.165, 1.05), 'red'); m.box((.03, .032, .34), (.05, -.165, 1.05), 'yellow')
        m.bone = 'head'; m.cyl(.215, .22, .1, (0, 0, 1.6), 'red', seg=10); m.cyl(.222, .222, .025, (0, 0, 1.63), 'yellow', seg=10)
        m.cyl(.2, .22, .1, (0, 0, 1.7), 'blue', seg=10)
        for i in range(4): a = i * PI / 2 + PI / 4; m.cyl(.09, .01, .24, (Co(a) * .14, S(a) * .14, 1.77), 'blue', (S(a) * -35, Co(a) * 35, 0), seg=6)
    part('npc_sami', sami)
    def nisse(m):
        m.bone = 'head'; m.box((.42, .38, .34), (0, 0, 1.47), 'skin', bevel=.08); m.ico(.075, (0, -.22, 1.47), 'meat2'); m.box((.46, .2, .42), (0, -.13, 1.26), 'white', bevel=.07, taper=(1.15, 1)); m.box((.24, .07, .06), (0, -.22, 1.42), 'white', bevel=.02)
        for _, s in SIDES: m.box((.035, .02, .05), (s * .09, -.2, 1.55), 'black'); m.box((.11, .04, .04), (s * .1, -.2, 1.605), 'white', (0, s * 8, 0), bevel=.01); m.ico(.07, (s * .22, 0, 1.47), 'skin', (.5, 1, 1))
        m.cyl(.27, .15, .3, (0, 0, 1.6), 'red', seg=10); m.cyl(.15, .02, .42, (0, .03, 1.88), 'red', (-28, 0, 0), seg=9); m.cyl(.28, .28, .06, (0, 0, 1.6), 'red2', seg=10); m.ico(.06, (0, .25, 2.24), 'red')
        torso_(m, 'stone2', None, z0=.66, w=.54, d=.42, belt='leather2'); arms_(m, 'stone2', 'red'); hands_(m, 'red'); legs_(m, 'leather'); boots_(m, 'wooddark', 'white', .22)
    part('npc_nisse', nisse)
    # ---- animation
    w = lambda t: S(2 * PI * t)
    def gait(A, K, arm, bob, lean, el=20):
        def f(t):
            a, b = w(t), Co(2 * PI * t)
            kL, kR = K * max(0, b) , K * max(0, -b)
            return dict(hips=(lean, 0, a * 5, 0, 0, bob * (abs(b) - .6)), spine=(lean * .6, 0, -a * 8), head=(-lean * 1.3, 0, a * 3),
                        legL=(-a * A, 0, 0), shinL=(kL + 6, 0, 0), legR=(a * A, 0, 0), shinR=(kR + 6, 0, 0),
                        armL=(a * arm, -7, 0), foreL=(-el - max(0, -a) * 12, 0, 0), armR=(-a * arm, 7, 0), foreR=(-el - max(0, a) * 12, 0, 0))
        return f
    A = r.anim
    A('idle', 2.4, lambda t: dict(spine=(1.5 * w(t), 0, 0), head=(-1.5 * w(t), 0, 3 * w(t / 1)), armL=(2 * w(t), -6, 0), armR=(2 * w(t), 6, 0), foreL=(-12, 0, 0), foreR=(-12, 0, 0), hips=(0, 0, 0, 0, 0, .006 * w(t))), 16)
    A('cold', 1.2, lambda t: dict(spine=(12 + w(t * 6) * 1.2, 0, 0), head=(10, 0, w(t * 6) * 3), armL=(-48, 6, -34), foreL=(-88, 0, -20), armR=(-44, -6, 34), foreR=(-92, 0, 20), hips=(0, 0, 0, 0, 0, -.03), legL=(-6, 0, 0), legR=(-6, 0, 0), shinL=(12, 0, 0), shinR=(12, 0, 0)), 24)
    A('walk', .86, gait(28, 42, 24, .035, 4)); A('run', .56, gait(44, 78, 46, .07, 13, 70))
    A('wade', 1.05, gait(34, 66, 30, .05, 11, 35))
    def key(ks):
        def f(t):
            for (t0, p0), (t1, p1) in zip(ks, ks[1:]):
                if t <= t1 + 1e-6:
                    u = (t - t0) / max(1e-6, t1 - t0); u = u * u * (3 - 2 * u); out = {}
                    for b in set(p0) | set(p1):
                        a, c = list(p0.get(b, ())), list(p1.get(b, ())); n = max(len(a), len(c), 3); a += [0] * (n - len(a)); c += [0] * (n - len(c)); out[b] = tuple(x + (y - x) * u for x, y in zip(a, c))
                    return out
            return ks[-1][1]
        return f
    st = dict(legL=(-20, 0, 0), shinL=(22, 0, 0), legR=(16, 0, 0), shinR=(10, 0, 0))
    rest = dict(foreL=(-15, 0, 0), foreR=(-15, 0, 0), armL=(0, -6, 0), armR=(0, 6, 0))
    up = dict(st, spine=(-8, 0, -34), head=(4, 0, 26), armR=(-105, 0, -38), foreR=(-60, 0, 0), armL=(-108, 0, -50), foreL=(-42, 0, 0), hips=(0, 0, -14, 0, .03, -.02))
    hit = dict(st, spine=(22, 0, 26), head=(-10, 0, -14), armR=(-68, 0, 24), foreR=(-14, 0, 0), armL=(-62, 0, -18), foreL=(-22, 0, 0), hips=(4, 0, 14, 0, -.05, -.06))
    A('chop', .62, key([(0, up), (.12, up), (.34, hit), (.5, hit), (1, up)]), 14)
    upo = dict(st, spine=(-14, 0, 0), armR=(-165, 0, 8), foreR=(-40, 0, 0), armL=(-165, 0, -14), foreL=(-40, 0, 0), hips=(0, 0, 0, 0, .04, 0))
    hito = dict(st, spine=(34, 0, 0), head=(-16, 0, 0), armR=(-55, 0, 12), foreR=(-10, 0, 0), armL=(-55, 0, -20), foreL=(-10, 0, 0), hips=(8, 0, 0, 0, .02, -.08))
    A('mine', .7, key([(0, upo), (.15, upo), (.4, hito), (.55, hito), (1, upo)]), 14)
    a0 = dict(st, spine=(0, 0, -24), armR=(-60, 0, -30), foreR=(-100, 0, 0), armL=(-40, 0, 0), foreL=(-50, 0, 0)); a1 = dict(st, spine=(14, 0, 34), armR=(-88, 0, 16), foreR=(-6, 0, 0), armL=(10, -10, 0), foreL=(-60, 0, 0), hips=(6, 0, 10, 0, -.12, -.05))
    A('stab', .5, key([(0, a0), (.12, a0), (.32, a1), (.5, a1), (1, a0)]), 12)
    h0 = dict(rest, spine=(10, 0, -6), armR=(-95, 0, 0), foreR=(-85, 0, 0), armL=(-45, 0, 0), foreL=(-40, 0, 0)); h1 = dict(rest, spine=(18, 0, 6), armR=(-52, 0, 8), foreR=(-30, 0, 0), armL=(-45, 0, 0), foreL=(-40, 0, 0))
    A('hammer', .5, key([(0, h0), (.3, h1), (.45, h1), (1, h0)]), 10)
    crouch = dict(hips=(18, 0, 0, 0, .06, -.3), legL=(-88, 0, 0), shinL=(100, 0, 0), legR=(-20, 0, 0), shinR=(78, 0, 0), spine=(26, 0, 0), head=(-14, 0, 0), armR=(-50, 0, 10), foreR=(-20, 0, 0), armL=(-40, 0, -10), foreL=(-30, 0, 0))
    A('pick', .6, key([(0, rest), (.4, crouch), (.6, crouch), (1, rest)]), 12)
    A('kneel', 1.6, lambda t: dict(crouch, armR=(-54 + 7 * w(t * 2), 0, 14), armL=(-52 - 7 * w(t * 2), 0, -14), spine=(26 + 1.5 * w(t), 0, 0)), 18)
    A('bow', .8, lambda t: dict(st, spine=(0, 0, -62), head=(0, 0, 58), armL=(-88, 0, 62), foreL=(-2, 0, 0), armR=(-86, 0, 40 - 46 * min(1, t * 1.4)), foreR=(-20 - 112 * min(1, t * 1.4), 0, 0)), 10)
    sit = dict(hips=(0, 0, 0, 0, .05, -.36), legL=(-84, 0, 6), shinL=(80, 0, 0), legR=(-84, 0, -6), shinR=(80, 0, 0), armL=(-42, 0, 0), foreL=(-46, 0, -14), armR=(-42, 0, 0), foreR=(-46, 0, 14))
    A('sit', 3, lambda t: dict(sit, spine=(6 + 1.5 * w(t), 0, 0), head=(3 * w(t), 0, 6 * w(t))), 16)
    A('sleep', 4, lambda t: dict(root=(-90, 0, 0, 0, .85, .28), spine=(1.2 * w(t), 0, 0), armL=(-8, -8, 0), armR=(-60, 0, 22), foreR=(-60, 0, 20), legL=(-8, 0, 0), shinL=(12, 0, 0)), 12)
    dn = dict(root=(80, 0, 12, 0, -.7, .16), armL=(-150, 0, 0), armR=(-30, 20, 0), foreR=(-50, 0, 0), legL=(8, 0, 0), legR=(-20, 0, 0), shinR=(40, 0, 0), head=(0, 0, 30))
    A('fall', .9, key([(0, rest), (.35, dict(hips=(10, 0, 0, 0, 0, -.3), legL=(-40, 0, 0), shinL=(90, 0, 0), legR=(-30, 0, 0), shinR=(90, 0, 0), spine=(20, 0, 0))), (1, dn)]), 14)
    A('downed', 2, lambda t: dict(dn, armL=(-150 + 12 * w(t), 0, 0), head=(4 * w(t), 0, 30)), 12)
    A('eat', 1.0, lambda t: dict(rest, armR=(-52, 0, 20), foreR=(-112 + 14 * w(t * 2), 0, 14), head=(6 + 4 * w(t * 2), 0, 0)), 14)
    A('fish', 2.2, lambda t: dict(st, spine=(4 + w(t), 0, 0), armR=(-52 + 2 * w(t), 0, 6), foreR=(-26, 0, 0), armL=(-50 + 2 * w(t), 0, -28), foreL=(-46, 0, 0)), 14)
    A('reel', .5, lambda t: dict(st, spine=(-12, 0, 0), armR=(-80, 0, 6), foreR=(-34, 0, 0), armL=(-58 + 12 * w(t), 0, -26), foreL=(-64 + 12 * Co(2 * PI * t), 0, 0)), 10)
    def ski(t):
        a = w(t); return dict(hips=(12, 0, 0, 0, 0, -.06 + .02 * abs(a)), spine=(12, 0, -a * 6), head=(-20, 0, 0), legL=(-a * 24 - 10, 0, 0), shinL=(14 + a * 6 + (a * 24 + 10 - 32) * .3, 0, 0), legR=(a * 24 - 10, 0, 0), shinR=(14 - a * 6 + (-a * 24 + 10 - 32) * .3, 0, 0), armL=(a * 48 - 20, -6, 0), foreL=(-25, 0, 0), armR=(-a * 48 - 20, 6, 0), foreR=(-25, 0, 0))
    A('ski', 1.05, ski)
    A('wave', 1.2, lambda t: dict(rest, armR=(-10, 150, 0), foreR=(0, 22 * w(t * 2), 0), head=(0, 0, -6)), 16)
    A('play', 1.6, lambda t: dict(spine=(2, 0, 4 * w(t)), head=(6, 14, 16), armL=(-84, 0, 26), foreL=(-58, 0, 0), armR=(-62 + 10 * w(t * 2), 0, 20), foreR=(-74 - 16 * w(t * 2), 0, 20 + 14 * w(t * 2)), hips=(0, 0, 0, 0, 0, .012 * w(t * 2))), 22)
    A('smash', 1.4, key([(0, rest), (.4, upo), (.52, upo), (.64, hito), (.8, hito), (1, rest)]), 20)
    A('roar', 1.6, key([(0, rest), (.25, dict(spine=(-18, 0, 0), head=(-28, 0, 0), armL=(-20, -60, 0), armR=(-20, 60, 0), foreL=(-50, 0, 0), foreR=(-50, 0, 0))), (.8, dict(spine=(-16, 0, 0), head=(-24, 0, 5), armL=(-24, -64, 0), armR=(-24, 64, 0), foreL=(-54, 0, 0), foreR=(-54, 0, 0))), (1, rest)]), 18)
    return r

TB = {k: (p, (x * 1.9, y, z * 1.75)) for k, (p, (x, y, z)) in HB.items()}
TB['head'] = ('spine', (0, -.35, 2.15)); TB['armL'] = ('spine', (.62, -.05, 2.05)); TB['foreL'] = ('armL', (.86, -.05, 1.45)); TB['handL'] = ('foreL', (.9, -.08, .85))
TB['armR'] = ('spine', (-.62, -.05, 2.05)); TB['foreR'] = ('armR', (-.86, -.05, 1.45)); TB['handR'] = ('foreR', (-.9, -.08, .85))
def troll():
    r = Rig('troll', TB); m = Model('troll')
    c, c2, c3 = 'stone2', 'stonedk', 'turf'
    m.bone = 'hips'; m.ico(.62, (0, 0, 1.35), c2, (1.1, .9, .75), sub=2, jitter=.05); m.box((1.0, .74, .34), (0, 0, 1.15), 'leather2', bevel=.08, taper=(1.05, 1.05))
    m.bone = 'spine'; m.ico(.82, (0, -.02, 1.95), c, (1.1, .86, .82), sub=2, jitter=.05); m.ico(.5, (0, .35, 2.25), c3, (1.3, .7, .7), jitter=.15); m.ico(.3, (.4, .3, 2.35), c3, jitter=.2)
    for i in range(3): m.cyl(.13, .01, .55, (-.3 + .3 * i, .5, 2.4), 'needle2', (-20, 0, 0), seg=6)
    m.bone = 'head'; m.ico(.44, (0, -.52, 2.35), c, (1, .95, .92), sub=2, jitter=.04); m.box((.6, .42, .24), (0, -.72, 2.12), c, bevel=.07); m.cyl(.13, .07, .42, (0, -.85, 2.36), 'stone3', (80, 0, 0), seg=7); m.ico(.09, (0, -1.27, 2.29), 'stone3'); m.box((.68, .2, .1), (0, -.86, 2.52), c2, bevel=.03); m.box((.42, .06, .05), (0, -.92, 2.06), 'black')
    for _, s in SIDES: m.ico(.055, (s * .18, -.93, 2.44), 'flame', glow=.95); m.cyl(.04, .005, .18, (s * .16, -.93, 2.06), 'bone', seg=5); m.cyl(.05, .16, .34, (s * .42, -.45, 2.4), c, (0, s * 80, 0), seg=6); m.ico(.2, (s * .14, -.3, 2.7), c3, jitter=.2)
    for n, s in SIDES:
        m.bone = 'arm' + n; m.ico(.34, (s * .7, -.03, 2.05), c, jitter=.06); m.rod((s * .66, -.05, 2.05), (s * .86, -.05, 1.45), .26, c, r2=.2, seg=8); m.ico(.2, (s * .8, .0, 2.25), c3, jitter=.2)
        m.bone = 'fore' + n; m.rod((s * .86, -.05, 1.5), (s * .9, -.08, .85), .21, c, r2=.27, seg=8); m.ico(.31, (s * .9, -.1, .72), c2, (1, 1, .9), jitter=.08); [m.box((.13, .16, .26), (s * .9 + .15 * (i - 1), -.24, .52), c2, bevel=.04) for i in range(3)]
        m.bone = 'leg' + n; m.rod((s * .26, 0, 1.3), (s * .24, 0, .7), .32, c2, r2=.26, seg=8); m.bone = 'shin' + n; m.rod((s * .24, 0, .75), (s * .24, 0, .12), .26, c, r2=.3, seg=8); m.box((.52, .74, .2), (s * .25, -.12, .1), c2, bevel=.06); [m.box((.13, .14, .12), (s * .25 + .16 * (i - 1), -.52, .07), 'stone3', bevel=.03) for i in range(3)]
    r.skin(m, ao_dist=.8, ao=.6)
    A = r.anim; w = lambda t: S(2 * PI * t)
    base = dict(armL=(-10, -8, 0), armR=(-10, 8, 0), foreL=(-18, 0, 0), foreR=(-18, 0, 0))
    A('idle', 3, lambda t: dict(base, spine=(4 + 3 * w(t), 0, 0), head=(-2 * w(t), 0, 10 * w(t)), armL=(-10 + 3 * w(t), -8, 0)), 16)
    def walk(t):
        a, b = w(t), Co(2 * PI * t); return dict(hips=(6, a * 4, a * 6, 0, 0, .06 * abs(b) - .06), spine=(8, -a * 5, -a * 10), head=(-6, 0, a * 5), legL=(-a * 26, 0, 0), shinL=(32 * max(0, b) + 6, 0, 0), legR=(a * 26, 0, 0), shinR=(32 * max(0, -b) + 6, 0, 0), armL=(a * 26 - 8, -10, 0), armR=(-a * 26 - 8, 10, 0), foreL=(-22, 0, 0), foreR=(-22, 0, 0))
    A('walk', 1.5, walk, 20)
    def K(ks):
        def f(t):
            for (t0, p0), (t1, p1) in zip(ks, ks[1:]):
                if t <= t1 + 1e-6:
                    u = (t - t0) / max(1e-6, t1 - t0); u = u * u * (3 - 2 * u); return {b: tuple(x + (y - x) * u for x, y in zip((list(p0.get(b, ())) + [0] * 6)[:6], (list(p1.get(b, ())) + [0] * 6)[:6])) for b in set(p0) | set(p1)}
            return ks[-1][1]
        return f
    up = dict(spine=(-22, 0, 0), head=(-10, 0, 0), armL=(-160, -10, 0), armR=(-160, 10, 0), foreL=(-30, 0, 0), foreR=(-30, 0, 0)); dn = dict(hips=(18, 0, 0, 0, 0, -.2), spine=(42, 0, 0), head=(-34, 0, 0), armL=(-62, 0, -8), armR=(-62, 0, 8), foreL=(-6, 0, 0), foreR=(-6, 0, 0), legL=(-26, 0, 0), shinL=(34, 0, 0), legR=(10, 0, 0), shinR=(30, 0, 0))
    A('attack', 1.5, K([(0, base), (.4, up), (.52, up), (.62, dn), (.8, dn), (1, base)]), 22)
    ro = dict(spine=(-20, 0, 0), head=(-26, 0, 0), armL=(-30, -58, 0), armR=(-30, 58, 0), foreL=(-60, 0, 0), foreR=(-60, 0, 0)); A('roar', 1.8, K([(0, base), (.25, ro), (.8, dict(ro, head=(-26, 0, 8))), (1, base)]), 20)
    A('die', 1.4, K([(0, base), (.4, dict(spine=(-20, 0, 0), armL=(-80, -20, 0), armR=(-80, 20, 0), hips=(-6, 0, 0))), (1, dict(root=(84, 0, 6, 0, -1.2, .35), armL=(-120, 0, 0), armR=(-40, 30, 0)))]), 16)
    return r

# ============================ quadrupeds ============================
def quad(name, L, H, body, leg, neck, head, tail, cols, extra=None, stance=.16, run=.42, walk=.9):
    """L shoulder-to-hip length, H hip height; forward is -Y"""
    c, c2, c3 = cols; f, b = -L / 2, L / 2; nz, ny = neck
    B = dict(root=(None, (0, 0, 0)), body=('root', (0, 0, H)), neck=('body', (0, f, H + body * .25)), head=('neck', (0, f - ny, H + nz)), tail=('body', (0, b + body * .55, H + body * .2)))
    for n, s in SIDES: B['f' + n] = ('body', (s * stance, f, H - body * .15)); B['F' + n] = ('f' + n, (s * stance, f, H * .48)); B['b' + n] = ('body', (s * stance, b, H - body * .1)); B['H' + n] = ('b' + n, (s * stance, b + .02, H * .48))
    r = Rig(name, B); m = Model(name); m.bone = 'body'
    m.ico(body, (0, f + body * .1, H), c, (.82, 1.0, 1.0), sub=2, jitter=.035); m.ico(body * .92, (0, b - body * .1, H), c, (.82, 1, .98), sub=2, jitter=.035); m.cyl(body * .88, body * .84, L * .9, (0, f, H), c, (-90, 0, 0), seg=9); m.ico(body * .72, (0, 0, H - body * .38), c2, (.85, L / body * .72, .8), jitter=.05)
    for n, s in SIDES:
        for q, y, up in (('f', f, body * .42), ('b', b, body * .5)):
            m.bone = q + n; m.ico(up, (s * stance, y, H - body * .25), c, (.7, 1, 1.15), jitter=.05); m.rod((s * stance, y, H - body * .3), (s * stance, y + (.02 if q == 'b' else 0), H * .46), leg * 1.45, c, r2=leg * 1.05, seg=7)
            m.bone = {'f': 'F', 'b': 'H'}[q] + n; m.rod((s * stance, y, H * .5), (s * stance, y, .06), leg * 1.02, c3, r2=leg * .8, seg=7); m.box((leg * 2.4, leg * 3.1, .08), (s * stance, y - leg * .5, .04), c3, bevel=.015)
    m.bone = 'neck'; m.rod((0, f + body * .2, H + body * .15), (0, f - ny, H + nz), body * .68, c, r2=head * .8, seg=8)
    hy, hz = f - ny, H + nz
    m.bone = 'head'; extra(m, hy, hz, head, c, c2, c3, b, H, body); m.bone = 'tail'
    ty, tz = b + body * .6, H + body * .2
    if tail[0] == 'bushy': m.rod((0, ty - .08, tz), (0, ty + tail[1] * .55, tz - tail[1] * .5), tail[2] * .6, c, r2=tail[2], seg=7); m.rod((0, ty + tail[1] * .55, tz - tail[1] * .5), (0, ty + tail[1] * .85, tz - tail[1] * .95), tail[2], tail[3], r2=.01, seg=7)
    else: m.ico(tail[2], (0, ty, tz), tail[3], (1, 1, 1.2), jitter=.1)
    r.skin(m, ao_dist=.5, ao=.55)
    A = r.anim; w = lambda t: S(2 * PI * t)
    A('idle', 3, lambda t: dict(body=(0, 0, 0, 0, 0, .008 * w(t)), neck=(2 * w(t), 0, 0), head=(0, 0, 14 * w(t) * abs(w(t))), tail=(0, 0, 8 * w(t * 2))), 18)
    def wk(t):
        d = dict(body=(0, 1.5 * w(t), 0, 0, 0, .015 * w(t * 2)), neck=(3 * w(t * 2), 0, 0), head=(-2 * w(t * 2), 0, 0), tail=(0, 0, 8 * w(t)))
        for q, ph in (('fL', 0), ('bR', .1), ('fR', .5), ('bL', .6)): a = w(t + ph); c_ = Co(2 * PI * (t + ph)); d[q] = (-a * 24, 0, 0); k = {'f': 'F', 'b': 'H'}[q[0]] + q[1]; d[k] = ((1 if q[0] == 'f' else -.5) * 34 * max(0, c_) , 0, 0)
        return d
    A('walk', walk, wk, 14)
    def rn(t):
        d = dict(body=(9 * w(t), 0, 0, 0, 0, .1 * H * w(t + .2)), neck=(-9 * w(t) + 8, 0, 0), head=(-5, 0, 0), tail=(-24 + 12 * w(t), 0, 0))
        for q, ph in (('fL', .0), ('fR', .08), ('bL', .5), ('bR', .58)): a = w(t + ph); c_ = Co(2 * PI * (t + ph)); d[q] = (-a * 46, 0, 0); k = {'f': 'F', 'b': 'H'}[q[0]] + q[1]; d[k] = ((1 if q[0] == 'f' else -.7) * 58 * max(0, c_), 0, 0)
        return d
    A('run', run, rn, 12)
    A('eat', 2, lambda t: dict(neck=(58 if nz > .1 else 40, 0, 0), head=(-18 + 6 * w(t * 3), 0, 5 * w(t))), 18)
    def ease(ks):
        def f_(t):
            for (t0, p0), (t1, p1) in zip(ks, ks[1:]):
                if t <= t1 + 1e-6: u = (t - t0) / max(1e-6, t1 - t0); u = u * u * (3 - 2 * u); return {k: tuple(x + (y - x) * u for x, y in zip((list(p0.get(k, ())) + [0] * 6)[:6], (list(p1.get(k, ())) + [0] * 6)[:6])) for k in set(p0) | set(p1)}
            return ks[-1][1]
        return f_
    cr = dict(body=(-4, 0, 0, 0, .12, -.1 * H), neck=(20, 0, 0), head=(-20, 0, 0), fL=(-14, 0, 0), fR=(-14, 0, 0), bL=(-18, 0, 0), bR=(-18, 0, 0), FL=(26, 0, 0), FR=(26, 0, 0), HL=(30, 0, 0), HR=(30, 0, 0)); lu = dict(body=(-14, 0, 0, 0, -.35 * H, .16 * H), neck=(-10, 0, 0), head=(-26, 0, 0), fL=(-58, 0, 0), fR=(-46, 0, 0), bL=(38, 0, 0), bR=(30, 0, 0))
    A('attack', .8, ease([(0, {}), (.35, cr), (.45, cr), (.62, lu), (1, {})]), 14)
    A('howl', 2.4, ease([(0, {}), (.25, dict(neck=(-40, 0, 0), head=(-34, 0, 0), body=(-6, 0, 0))), (.75, dict(neck=(-44, 0, 0), head=(-36, 0, 0), body=(-6, 0, 0))), (1, {})]), 16)
    A('die', .9, ease([(0, {}), (.3, dict(body=(0, 14, 0, 0, 0, -.2 * H), fL=(-30, 0, 0), fR=(-30, 0, 0), FL=(60, 0, 0), FR=(60, 0, 0))), (1, dict(root=(0, 86, 0, H * .5, 0, body * .8), neck=(18, 0, 0), fL=(-24, 0, 0), bL=(18, 0, 0), fR=(-8, 0, 0), bR=(26, 0, 0)))]), 12)
    return r

def _face(m, y, z, h, c, c2, muz=.9, mw=.42, nose='black', eyes='black', ez=.25, ey=.72, ex=.42, glow=0):
    m.ico(h, (0, y, z), c, (.9, 1.05, .92), sub=1, jitter=.03); m.box((h * mw * 2, h * muz * 1.5, h * .72), (0, y - h * (.6 + muz * .45), z - h * .2), c2, (4, 0, 0), bevel=h * .14, taper=(.8, 1)); m.box((h * mw * 1.1, h * .16, h * .3), (0, y - h * (.6 + muz * 1.22), z - h * .02), nose, bevel=h * .05)
    for _, s in SIDES: m.ico(h * .12, (s * h * ex * 1.25, y - h * ey, z + h * ez), eyes, sub=0, glow=glow)
def _ears(m, y, z, h, c, l=.7, w=.24, a=14, dy=.1, inner=None):
    for _, s in SIDES: m.cyl(h * w, h * .03, h * l, (s * h * .5, y + h * dy, z + h * .62), c, (0, s * a, 0), seg=5)
def wolf():
    def ex(m, y, z, h, c, c2, c3, *_): _face(m, y, z, h, c, c3, 1.0, .36, eyes='flame', glow=.85); _ears(m, y, z, h, c); m.bone = 'neck'; m.ico(h * 1.35, (0, y + h * .95, z - h * .75), c2, (1, .9, 1.1), jitter=.12)
    return quad('wolf', .78, .66, .23, .042, (.2, .24), .155, ('bushy', .5, .085, 'furdk'), ('stone2', 'stone3', 'furlt'), ex, .12, .42, .8)
def fox():
    def ex(m, y, z, h, c, c2, c3, *_): _face(m, y, z, h, c, 'white', 1.0, .3); _ears(m, y, z, h, 'black', .85, .3); 
    return quad('fox', .44, .36, .125, .024, (.12, .14), .1, ('bushy', .46, .085, 'white'), ('cloud', 'white', 'black'), ex, .065, .36, .6)
def hare():
    def ex(m, y, z, h, c, c2, c3, *_):
        _face(m, y, z, h, c, c2, .5, .4, 'meat2')
        for _, s in SIDES: m.box((h * .32, h * .16, h * 1.7), (s * h * .35, y + h * .35, z + h * 1.4), c, (-18, s * 8, 0), bevel=h * .07); m.box((h * .2, h * .06, h * .5), (s * h * .4, y + h * .62, z + h * 2.15), 'black', (-18, s * 8, 0))
    return quad('hare', .2, .2, .12, .024, (.1, .1), .085, ('puff', 0, .05, 'white'), ('white', 'snow', 'white'), ex, .055, .34, .5)
def _antl(m, y, z, h, k=1.0, moose=False):
    for _, s in SIDES:
        if moose:
            m.rod((s * h * .4, y, z + h * .6), (s * h * 1.9, y + .05, z + h * 1.1), .035, 'bone', seg=6); m.push((s * h * 1.9, y + .05, z + h * 1.1), (0, s * -38, 0)); m.extrude([(-.02, -.1), (.3, -.02), (.52, .06), (.44, .14), (.56, .24), (.4, .28), (.42, .42), (.24, .34), (.1, .4), (0, .2)] if s > 0 else [(.02, -.1), (0, .2), (-.1, .4), (-.24, .34), (-.42, .42), (-.4, .28), (-.56, .24), (-.44, .14), (-.52, .06), (-.3, -.02)], .045, color='bone', rot=(-30, 0, 0)); m.pop()
        else:
            p = [(s * h * .3, y + h * .2, z + h * .8), (s * h * 1.1, y + h * 1.3, z + h * 2.0), (s * h * 1.6, y + h * .9, z + h * 3.6), (s * h * 1.1, y - h * .1, z + h * 4.7)]; p = [tuple(q) for q in p]
            for a, b in zip(p, p[1:]): m.rod(a, b, .024 * k, 'bone', r2=.018 * k, seg=5)
            m.rod(p[0], (s * h * .3, y - h * 1.2, z + h * 1.7), .018 * k, 'bone', r2=.006, seg=4); m.rod(p[1], (s * h * 1.3, y + h * .1, z + h * 2.6), .015 * k, 'bone', r2=.005, seg=4); m.rod(p[2], (s * h * 2.3, y + h * .4, z + h * 4.4), .015 * k, 'bone', r2=.005, seg=4); m.rod(p[2], (s * h * 1.7, y + h * 1.8, z + h * 4.4), .015 * k, 'bone', r2=.005, seg=4)
def reindeer():
    def ex(m, y, z, h, c, c2, c3, *_): _face(m, y, z, h, c, c2, 1.25, .38, 'furdk'); _ears(m, y, z, h, c, .6, .2, 60); _antl(m, y, z, h); m.bone = 'neck'; m.ico(h * 1.3, (0, y + h * 1.0, z - h * 1.3), 'cream', (.9, .9, 1.5), jitter=.1)
    return quad('reindeer', .92, .92, .29, .042, (.42, .34), .14, ('puff', 0, .08, 'white'), ('fur', 'furlt', 'furdk'), ex, .14, .5, .9)
def moose():
    def ex(m, y, z, h, c, c2, c3, *_): _face(m, y, z, h, c, c, 1.7, .46, 'leather2'); _ears(m, y, z, h, c, .8, .22, 65); _antl(m, y, z, h, moose=True); m.bone = 'neck'; m.box((.06, .2, .34), (0, y + h * .6, z - h * 1.7), c, bevel=.02, taper=(1.5, 1.6)); m.bone = 'body'; m.ico(.36, (0, -.5, 1.78), c, (.75, 1.1, .75), jitter=.06)
    return quad('moose', 1.35, 1.42, .44, .065, (.42, .56), .2, ('puff', 0, .09, 'furdk'), ('furdk', 'leather2', 'fur'), ex, .2, .62, 1.15)
def bear():
    def ex(m, y, z, h, c, c2, c3, *_): _face(m, y, z, h, c, 'leather', .85, .4); [m.ico(h * .3, (s * h * .62, y + h * .15, z + h * .78), c) for _, s in SIDES]; m.bone = 'body'; m.ico(.42, (0, -.45, 1.2), c, (.9, 1, .7), jitter=.08)
    return quad('bear', 1.05, .88, .48, .115, (.14, .46), .26, ('puff', 0, .09, 'furdk'), ('furdk', 'leather2', 'leather2'), ex, .25, .56, 1.15)

ALL = dict(human=human, troll=troll, wolf=wolf, fox=fox, hare=hare, reindeer=reindeer, moose=moose, bear=bear)

def build(name, outdir):
    reset(); bpy.context.scene.render.fps = 24
    r = ALL[name](); export(f'{outdir}/{name}.glb', [r.ob] + r.meshes, anim=True)
    print('OK', name, 'tris', sum(o['tris'] for o in r.meshes), 'actions', len(bpy.data.actions)); return r

if __name__ == '__main__':
    for n in sys.argv[2:]: build(n, sys.argv[1])
