"""Rigged characters. All bones point +Z at rest so poses are plain world-axis
rotations: rx<0 swings a limb forward, ry leans sideways, rz yaws."""
import math, sys
from lib import *
from sculpt import Sculpt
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
        ob = m.build(**({'ground': False, 'ao_dist': .3, 'ao': .5} | kw)); W = {}
        for f in m.f:
            for i in f[0]:
                if i in m.w: W[i] = m.w[i]
                else: W[i] = {f[3] or 'root': 1.0}
        gr = {}
        for i, w in W.items():
            for b_, x in w.items():
                g = gr.get(b_) or gr.setdefault(b_, ob.vertex_groups.new(name=b_)); g.add([i], x, 'REPLACE')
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

def eyes_(m, y=-.166, z=1.53, x=.066, r=.0235, bone='head', iris='3b5f78', white='f3efe8'):
    m.bone = bone
    for _, s in SIDES: m.ico(r, (s * x, y + .012, z), white, (1, .8, 1.05), mat='skin', vary=0); m.ico(r * .78, (s * x * .97, y - r * .2, z), iris, (1, .55, 1), mat='skin', vary=0); m.ico(r * .5, (s * x * .97, y - r * .52, z), 'black', (1, .4, 1), mat='skin', vary=0); m.ico(r * .16, (s * x * .97 + r * .22, y - r * .78, z + r * .26), 'white', glow=.9, vary=0)
def head_(m, skin='skin', brow='leather2', nose=1.0, tris=1500, lip='b5685a', jw=1.0, chin=1.0, neck=1.0, cheek=1.0, blush='meat2', iris='3b5f78', bt=1.0, fw=1.0):
    """jw jaw width, chin length, neck thickness, cheek fullness, bt brow thickness, fw skull width"""
    s = Sculpt(.045); s.bone = 'head'; s.ell((0, .005, 1.545), (.152 * fw, .165, .165), skin); s.ell((0, -.03, 1.45), (.118 * jw, .122, .1), skin); s.ell((0, -.085, 1.405 - .02 * (chin - 1)), (.062 * jw, .055, .045 * chin), skin, k=.05); s.cap((0, .02, 1.42), (0, .02, 1.24), .072 * neck, .085 * neck, skin, 'spine')
    for _, q in SIDES: s.ell((q * .088, -.1, 1.478), (.045 * cheek, .04 * cheek, .038 * cheek), blush if skin == 'skin' or blush != 'meat2' else skin, k=.05, mat='skin'); s.ell((q * .155, .02, 1.515), (.022, .04, .052), skin, k=.02); s.ell((q * .068, -.172, 1.535), (.036, .03, .03), skin, k=.022, sub=True); s.cap((q * .035, -.158, 1.578), (q * .108, -.135, 1.58), .016, .012, skin, k=.03)
    s.cap((0, -.155, 1.55), (0, -.19 - .012 * nose, 1.49), .015, .024 * nose, skin, k=.028); s.cap((-.034, -.155, 1.432), (.034, -.155, 1.432), .008, .008, skin, k=.01, sub=True); s.into(m, tris, .0125, .012); eyes_(m, iris=iris)
    for _, q in SIDES: m.rod((q * .036, -.169, 1.588), (q * .112, -.138, 1.592), .013 * bt, brow, r2=.007 * bt, seg=6, mat='fur')
    m.rod((-.03, -.158, 1.43), (.03, -.158, 1.43), .0075, lip, seg=5, mat='skin')
def legs_(m, c='navy', tris=1300, mat='weave'):
    s = Sculpt(.05); s.mat = mat; s.ell((0, .005, .79), (.17, .125, .12), c, 'hips')
    for n, q in SIDES: s.cap((q * .095, .005, .74), (q * .112, 0, .43), .1, .078, c, 'leg' + n, k=.04, rough=.006, freq=14); s.cap((q * .113, 0, .42), (q * .117, .012, .14), .076, .06, c, 'shin' + n, k=.03, rough=.007, freq=16)
    s.into(m, tris, .0155, .035)
def boots_(m, c, cuff, h=.24, tris=1100, cm='fur'):
    s = Sculpt(.035)
    for n, q in SIDES: s.bone = 'shin' + n; s.cap((q * .117, .02, .085), (q * .122, -.13, .062), .066, .056, c, ts=2); s.ell((q * .122, -.165, .06), (.058, .055, .048), c, ts=2); s.cap((q * .117, .022, .1), (q * .117, .012, h), .07, .078, c, ts=2, rough=.004, freq=20); s.cap((q * .117, .012, h), (q * .117, .012, h + .035), .088, .09, cuff, k=.012, mat=cm, rough=.009, freq=30, ts=2)
    s.into(m, tris, .0125, .012)
    for n, q in SIDES: m.bone = 'shin' + n; m.box((.118, .3, .03), (q * .121, -.06, .016), 'furdk', bevel=.012, mat='leather'); [m.rod((q * .121 - .045, -.075 - .03 * i, .128 - .012 * i), (q * .121 + .045, -.075 - .03 * i, .128 - .012 * i), .0065, 'rope', seg=5) for i in range(3)]
def coat_(m, c, cuff=None, hem=None, z0=.7, w=1.0, belt=None, mat='weave', sl=1.0, tris=3000, rough=.007, hood=None, collar=None, fl=1.0, cm='fur', ts=1.2, body=True):
    s = Sculpt(.055); s.mat = mat; q0 = dict(ts=ts, rough=rough, freq=11); s.ell((0, 0, 1.1), (.205 * w, .152 * w, .185), c, 'spine', **q0); s.ell((0, .004, 1.2), (.215 * w, .125 * w, .085), c, 'spine', **q0); s.ell((0, -.008, .95), (.188 * w, .148 * w, .14), c, 'spine', **q0); s.ell((0, 0, .83), (.198 * w * fl, .152 * w * fl, .13), c, 'hips', **q0); s.cap((0, .005, .82), (0, .005, z0 + .045), .178 * w * fl, .188 * w * fl, c, 'hips', **q0); s.box((0, .005, z0 - .1), (.7, .7, .2), c, 'hips', k=.03, sub=True); s.ell((0, .005, z0), (.15, .11, .1), c, 'hips', k=.03, sub=True)
    for n, q in SIDES: s.cap((q * .195 * w, .0, 1.195), (q * .285, 0, .975), .086 * sl, .073 * sl, c, 'arm' + n, k=.05, **q0); s.cap((q * .287, 0, .965), (q * .309, -.004, .775), .074 * sl, .062 * sl, c, 'fore' + n, k=.03, **q0)
    if cuff:
        for n, q in SIDES: s.cap((q * .306, -.003, .79), (q * .31, -.004, .762), .07 * sl, .073 * sl, cuff, 'fore' + n, k=.012, mat=cm, rough=.008 if cm == 'fur' else 0, freq=30, ts=2)
    if hem: 
        for i in range(14): a = i * 6.283 / 14; b = a + 6.283 / 14; s.cap((S(a) * .186 * w * fl, Co(a) * .182 * w * fl * .93 + .005, z0 + .012), (S(b) * .186 * w * fl, Co(b) * .182 * w * fl * .93 + .005, z0 + .012), .026, .026, hem, 'hips', k=.012, mat=cm, rough=.006 if cm == 'fur' else 0, freq=30, ts=2)
    if collar:
        for i in range(12): a = i * 6.283 / 12; b = a + 6.283 / 12; s.cap((S(a) * .108, Co(a) * .1 + .012, 1.275), (S(b) * .108, Co(b) * .1 + .012, 1.275), .036, .036, collar, 'spine', k=.014, mat=cm, rough=.01 if cm == 'fur' else .002, freq=28, ts=2)
    if hood: s.ell((0, .14, 1.27), (.135, .085, .085), hood, 'spine', k=.04, ts=ts); s.ell((0, .11, 1.33), (.085, .06, .05), hood, 'spine', k=.03, sub=True)
    s.into(m, tris, .0155, .034)
    if belt:
        m.bone = 'spine'; n = 18; zb = .905
        for i in range(n): a = i * 6.283 / n; b = a + 6.283 / n; m.rod((S(a) * .2 * w, Co(a) * .163 * w, zb), (S(b) * .2 * w, Co(b) * .163 * w, zb), .017, belt, seg=6, mat='leather' if belt.startswith('leather') else 'weave')
        m.box((.062, .02, .056), (0, -.178 * w, zb), 'gold', bevel=.008); m.box((.034, .024, .03), (0, -.18 * w, zb), belt, bevel=.004)
def hands_(m, c, cuff=None, mat='skin', tris=800, cm=None, r=1.0):
    s = Sculpt(.022); s.mat = mat
    for n, q in SIDES: s.bone = 'hand' + n if 'hand' + n in HB else 'fore' + n; s.ell((q * .314, -.008, .69), (.042 * r, .05 * r, .062 * r), c, ts=2); s.cap((q * .315, -.014, .66), (q * .312, -.024, .628), .036 * r, .029 * r, c, ts=2); s.cap((q * .29, -.035, .705), (q * .278, -.058, .67), .018 * r, .0155 * r, c, ts=2)
    if cuff:
        for n, q in SIDES: s.cap((q * .311, -.004, .765), (q * .312, -.004, .735), .066 * r, .06 * r, cuff, 'fore' + n, k=.01, mat=cm or mat, rough=.008 if cm == 'fur' else 0, freq=30, ts=2)
    s.into(m, tris, .0095, .012)
def tufts_(s, col, pts, r=.05, L=.09, mat='fur', bone='head'):
    for p, d in pts: p, d = Vector(p), Vector(d).normalized(); s.cap(p, p + d * L, r, r * .35, col, bone, k=.018, mat=mat, ts=2.4)

# colours of each garment that take the wearer's main and trim dye
DYE = dict(coat_anorak=(('white',), ('cream',)), coat_sweater=(('navy',), ('red',)), coat_hide=(('hide',), ('red', 'yellow', 'blue')), coat_bear=(('leather2',), ('furdk',)), coat_armor=(('leather2',), ('red',)), coat_seal=(('stonedk',), ('white', 'stone3')), coat_polar=(('white',), ('navy', 'snow')), hat_wool=(('white',), ('cream',)), hat_fur=(('leather',), ('furlt',)), hat_helm=((), ('gold',)), hat_polar=(('snow',), ('white',)), scarf=(('white',), ('cream',)), mitt_wool=(('white',), ('red',)), mitt_fur=(('leather',), ('furlt',)), boot_leather=(('leather2',), ('leather',)), boot_hide=(('leather',), ('furlt',)), pack=(('leather',), ('red', 'leather2')))
def human():
    r = Rig('human', HB); P = {}
    def part(name, fn, **kw):
        m = Model(name); m.hard = 60; m.pt, m.pt2 = DYE.get(name, ((), ())); fn(m); P[name] = r.skin(m, **kw)
    part('base', lambda m: (head_(m), legs_(m)))
    def hair(m, c='white', low=False):
        s = Sculpt(.03); s.bone = 'head'; s.mat = 'fur'; R = m.rng
        if not low: s.ell((0, .022, 1.612), (.166, .168, .118), c, ts=2.4); s.box((0, -.2, 1.5), (.5, .17, .2), c, k=.02, sub=True)
        s.ell((0, .075, 1.53), (.16, .12, .135), c, ts=2.4); s.box((0, -.1, 1.45), (.5, .2, .4), c, k=.02, sub=True)
        for i in range(24 if not low else 11):
            a = i * 2.4; el = R.uniform(.05, 1.2) if not low else R.uniform(-.45, .05); d = Vector((math.cos(a) * math.cos(el), math.sin(a) * math.cos(el), math.sin(el)));
            if d.y < -.45 and el < .5: continue
            p = Vector((0, .02, 1.565)) + Vector((d.x * .145, d.y * .15, d.z * .135)); s.cap(p, p + (d * .3 + Vector((d.x * .2, -.25 if d.y < 0 else .35, -.55))).normalized() * .085, .036, .012, c, k=.016, ts=2.4)
        s.into(m, 1500 if not low else 600, .0125, .012)
    part('hair', hair); part('hairlow', lambda m: hair(m, 'white', True))
    def beard(m):
        s = Sculpt(.028); s.bone = 'head'; s.mat = 'fur'; s.ell((0, -.06, 1.405), (.118, .108, .07), 'white', ts=2.4); s.box((0, -.17, 1.5), (.3, .14, .1), 'white', k=.02, sub=True)
        for i in range(13): a = -1.35 + 2.7 * i / 12; p = Vector((S(a) * .105, -Co(a) * .115 - .03, 1.41)); s.cap(p, p + Vector((S(a) * .015, -.012, -.075 - .03 * Co(a))), .033, .01, 'white', k=.014, ts=2.4)
        for _, q in SIDES: s.cap((0, -.172, 1.452), (q * .06, -.155, 1.437), .015, .009, 'white', k=.01, ts=2.4)
        s.into(m, 900, .011, .012)
    part('beard', beard)
    def anorak(m):
        coat_(m, 'white', 'cream', None, belt='leather', hood='white', collar='white', cm='weave', w=1.03, fl=1.06); m.bone = 'spine'; m.box((.2, .022, .12), (0, -.15, 1.06), 'white', (4, 0, 0), bevel=.012, mat='weave'); m.box((.2, .026, .035), (0, -.158, 1.108), 'cream', (4, 0, 0), bevel=.008, mat='weave'); m.ico(.013, (0, -.176, 1.1), 'gold'); [m.rod((q * .03, -.112, 1.27), (q * .038, -.15, 1.17), .006, 'rope', seg=5) for _, q in SIDES]; [m.ico(.012, (q * .038, -.153, 1.165), 'leather') for _, q in SIDES]
    part('coat_anorak', anorak)
    def sweater(m):
        coat_(m, 'navy', 'red', 'red', mat='selbu', cm='knit', z0=.735, w=.97, collar='red', rough=.004, ts=2.0)
    part('coat_sweater', sweater)
    def hide(m):
        coat_(m, 'hide', 'furlt', 'furlt', z0=.6, w=1.1, belt='red', mat='leather', collar='furlt', sl=1.1, fl=1.12, tris=3600); m.bone = 'spine'
        for i, (x, c) in enumerate([(-.03, 'red'), (0, 'yellow'), (.03, 'blue')]): m.box((.026, .016, .3), (x, -.168, 1.06), c, (3, 0, 0), bevel=.004, mat='weave')
        m.bone = 'hips'; m.box((.09, .016, .24), (0, -.206, .74), 'red', (-4, 0, 0), bevel=.004, mat='weave')
    part('coat_hide', hide)
    def bear(m):
        s = Sculpt(.05); s.mat = 'fur'; f = dict(ts=2, rough=.016, freq=22); coat_(m, 'leather2', 'furdk', None, z0=.62, w=1.05, belt='leather', mat='leather', fl=1.08); s.ell((0, .05, 1.22), (.285, .19, .12), 'furdk', 'spine', **f); s.cap((0, .15, 1.15), (0, .2, .72), .2, .24, 'furdk', 'spine', k=.06, **f); s.box((0, -.08, .9), (.9, .42, .56), 'furdk', 'spine', k=.05, sub=True); s.ell((0, -.02, 1.33), (.12, .12, .1), 'furdk', 'spine', k=.03, sub=True)
        for n, q in SIDES: s.ell((q * .2, .02, 1.22), (.13, .13, .1), 'furdk', 'arm' + n, **f)
        s.into(m, 1900, .017, .04); m.bone = 'spine'; m.ico(.03, (0, -.15, 1.2), 'gold', (1.2, .5, 1)); m.rod((-.08, -.14, 1.215), (.08, -.14, 1.215), .008, 'gold')
    part('coat_bear', bear)
    def woolhat(m):
        s = Sculpt(.03); s.bone = 'head'; s.mat = 'knit'; s.ell((0, .012, 1.66), (.17, .175, .15), 'white', ts=2); s.cap((0, .02, 1.72), (0, .03, 1.8), .11, .05, 'white', ts=2, k=.05); s.box((0, 0, 1.5), (.6, .6, .2), 'white', k=.01, sub=True)
        for i in range(14): a = i * 6.283 / 14; b = a + 6.283 / 14; s.cap((S(a) * .16, Co(a) * .165 + .012, 1.615), (S(b) * .16, Co(b) * .165 + .012, 1.615), .032, .032, 'cream', k=.01, mat='knit', ts=2)
        s.into(m, 1100, .013, .01); m.bone = 'head'; m.ico(.055, (0, .035, 1.86), 'cream', jitter=.12, mat='fur')
    part('hat_wool', woolhat)
    def furhat(m):
        s = Sculpt(.03); s.bone = 'head'; s.ell((0, .01, 1.665), (.165, .17, .125), 'leather', ts=2); s.box((0, 0, 1.5), (.6, .6, .2), 'leather', k=.01, sub=True); f = dict(mat='fur', rough=.013, freq=28, ts=2.4)
        for i in range(14): a = i * 6.283 / 14; b = a + 6.283 / 14; s.cap((S(a) * .162, Co(a) * .168 + .01, 1.622), (S(b) * .162, Co(b) * .168 + .01, 1.622), .05, .05, 'furlt', k=.015, **f)
        for _, q in SIDES: s.cap((q * .168, .035, 1.6), (q * .162, .02, 1.43), .05, .035, 'furlt', k=.02, **f)
        s.into(m, 1500, .0135, .01)
    part('hat_fur', furhat)
    def helm(m):
        s = Sculpt(.02); s.bone = 'head'; s.mat = 'metal'; s.ell((0, .012, 1.65), (.178, .185, .17), 'steel', ts=2); s.box((0, 0, 1.49), (.6, .6, .2), 'steel', k=.006, sub=True); s.into(m, 1100, .013, .01); m.bone = 'head'
        for i in range(20): a = i * 6.283 / 20; b = a + 6.283 / 20; m.rod((S(a) * .178, Co(a) * .185 + .012, 1.6), (S(b) * .178, Co(b) * .185 + .012, 1.6), .014, 'gold', seg=6)
        m.box((.03, .02, .13), (0, -.182, 1.55), 'gold', bevel=.006); [m.rod((0, .012 - Co(a) * .186, 1.65 + S(a) * .172), (0, .012 - Co(a + .3) * .186, 1.65 + S(a + .3) * .172), .012, 'gold', seg=6) for a in [i * .3 for i in range(10)]]; [m.box((.016, .1, .14), (q * .172, .02, 1.53), 'steel', bevel=.006) for _, q in SIDES]
    part('hat_helm', helm)
    def polarhat(m):
        s = Sculpt(.03); s.bone = 'head'; f = dict(mat='fur', rough=.013, freq=28, ts=2.4); s.ell((0, .01, 1.675), (.17, .175, .135), 'snow', **f); s.box((0, 0, 1.5), (.6, .6, .2), 'white', k=.01, sub=True)
        for i in range(14): a = i * 6.283 / 14; b = a + 6.283 / 14; s.cap((S(a) * .164, Co(a) * .17 + .01, 1.622), (S(b) * .164, Co(b) * .17 + .01, 1.622), .056, .056, 'white', k=.015, **f)
        for _, q in SIDES: s.cap((q * .17, .035, 1.6), (q * .16, .02, 1.4), .055, .04, 'white', k=.02, **f)
        s.into(m, 1500, .0135, .01)
    part('hat_polar', polarhat)
    def armor(m):
        coat_(m, 'leather2', 'leather', 'leather', z0=.66, w=1.06, belt='red', mat='leather', collar='leather', cm='leather', fl=1.05); m.bone = 'spine'; [m.ico(.012, (S(a) * .222, -Co(a) * .172, z), 'steel') for a in [-.9 + .3 * i for i in range(7)] for z in (1.0, 1.08, 1.16)]
        s = Sculpt(.03); s.mat = 'leather'
        for n, q in SIDES: s.ell((q * .225, 0, 1.215), (.115, .115, .07), 'leather', 'arm' + n, ts=2)
        s.into(m, 500, .014, .02)
    part('coat_armor', armor)
    def sealc(m): coat_(m, 'stonedk', 'white', 'stone3', z0=.6, w=1.1, belt='rope', mat='leather', collar='white', hood='stonedk', sl=1.08, fl=1.12, tris=3400, rough=.004)
    part('coat_seal', sealc)
    def polarc(m):
        coat_(m, 'white', 'snow', 'snow', z0=.56, w=1.14, belt='navy', mat='fur', collar='white', sl=1.16, fl=1.14, tris=3800, rough=.012, ts=2); s = Sculpt(.05); s.mat = 'fur'; s.ell((0, .05, 1.235), (.27, .18, .1), 'white', 'spine', ts=2, rough=.014, freq=22); s.ell((0, -.02, 1.35), (.12, .12, .1), 'white', 'spine', k=.03, sub=True); s.into(m, 1100, .016, .04); m.bone = 'spine'; m.ico(.03, (0, -.17, 1.2), 'cloud', (1.1, .5, 1))
    part('coat_polar', polarc)
    def scarf(m):
        s = Sculpt(.018); s.bone = 'spine'; s.mat = 'knit'
        for k in range(2):
            for i in range(12): a = i * 6.283 / 12; b = a + 6.283 / 12; z = 1.262 + .045 * k; rr = .112 - .006 * k; s.cap((S(a) * rr, Co(a) * rr * .95 + .008, z + .008 * S(a * 2)), (S(b) * rr, Co(b) * rr * .95 + .008, z + .008 * S(b * 2)), .032, .032, 'white', ts=2)
        s.cap((.05, -.118, 1.26), (.085, -.172, 1.05), .032, .038, 'white', ts=2); s.box((.07, -.2, 1.15), (.3, .06, .4), 'white', k=.012, sub=True); s.into(m, 1100, .0125, .012); m.bone = 'spine'; [m.rod((.055 + .014 * i, -.158, 1.03), (.053 + .016 * i, -.17, .985), .0055, 'cream', seg=4, mat='straw') for i in range(5)]
    part('scarf', scarf)
    part('mitt_bare', lambda m: hands_(m, 'skin')); part('mitt_wool', lambda m: hands_(m, 'white', 'red', 'selbu', cm='knit', r=1.12)); part('mitt_fur', lambda m: hands_(m, 'leather', 'furlt', 'leather', cm='fur', r=1.18))
    part('boot_leather', lambda m: boots_(m, 'leather2', 'leather', .2, cm='leather')); part('boot_hide', lambda m: boots_(m, 'leather', 'furlt', .3))
    def pack(m):
        s = Sculpt(.03); s.bone = 'spine'; s.mat = 'leather'; s.box((0, .235, 1.03), (.31, .17, .37), 'leather', e=.06, rough=.006, ts=1.6); s.box((0, .235, 1.2), (.325, .19, .1), 'leather2', e=.045, k=.012, ts=1.6); s.box((0, .335, .95), (.2, .07, .16), 'leather2', e=.03, k=.012, ts=1.6); [s.box((q * .175, .24, .97), (.06, .11, .17), 'leather2', e=.025, k=.012, ts=1.6) for _, q in SIDES]; s.into(m, 1500, .0145, .01); m.bone = 'spine'; m.cyl(.062, .062, .4, (-.2, .24, 1.31), 'red', (0, 90, 0), seg=9, mat='knit'); [m.cyl(.066, .066, .022, (x, .24, 1.31), 'leather2', (0, 90, 0), seg=9) for x in (-.13, .1)]; [m.box((.022, .02, .16), (q * .08, .345, 1.14), 'leather2', bevel=.005) for _, q in SIDES]; [m.ico(.011, (q * .08, .358, 1.09), 'gold') for _, q in SIDES]
        for _, q in SIDES: pp = [(q * .11, .17, 1.2), (q * .13, .04, 1.3), (q * .135, -.1, 1.23), (q * .14, -.15, 1.08), (q * .15, -.05, .93), (q * .13, .14, .9)]; [m.rod(a, b, .014, 'leather2', seg=6) for a, b in zip(pp, pp[1:])]
        m.rod((.1, .3, 1.27), (.2, .33, 1.02), .006, 'rope', seg=5)
    part('pack', pack)
    for i in range(3):
        def lg(m, i=i): y, z = .32 + (.12 if i == 2 else .23 * i), 1.3 + (.2 if i == 2 else 0); m.bone = 'spine'; m.log((-.62, y, z), (.62, y, z), .11, ['bark', 'birch', 'bark2'][i], 8); m.rod((.2, y, z + .09), (.23, y + .03, z + .17), .02, 'bark', cap='woodend', seg=5)
        part(f'logs{i + 1}', lg)
    def skis(m):
        for n, q in SIDES: m.bone = 'shin' + n; m.box((.088, 1.62, .02), (q * .12, -.06, -.006), 'red', bevel=.006); [m.box((.088 - .012 * k, .085, .018), (q * .12, -.9 - .075 * k, .004 + .018 * k + .008 * k * k), 'red2', (-10 - 9 * k, 0, 0), bevel=.005) for k in range(4)]; m.box((.03, 1.3, .006), (q * .12, -.1, .007), 'cream', mat='paint'); m.box((.1, .2, .03), (q * .12, .0, .016), 'leather', bevel=.01); m.rod((q * .12 - .06, -.06, .06), (q * .12 + .06, -.06, .06), .013, 'leather2')
    part('skis', skis, ao=.2)
    from heroes import heroes; heroes(part)
    # ---- NPCs sharing the rig
    def sami(m):
        head_(m, 'skin2', 'white', 1.15); legs_(m, 'hide', mat='leather'); boots_(m, 'furlt', 'red', .26, cm='weave'); coat_(m, 'blue', 'red', 'red', z0=.6, w=1.08, belt='leather2', cm='weave', collar='red', fl=1.12, mat='weave'); hands_(m, 'hide', 'furlt', 'leather', cm='fur', r=1.1); m.bone = 'hips'
        for z, c in ((.648, 'yellow'), (.672, 'green'), (.696, 'yellow')):
            for i in range(18): a = i * 6.283 / 18; b = a + 6.283 / 18; m.rod((S(a) * .226, Co(a) * .208 + .005, z), (S(b) * .226, Co(b) * .208 + .005, z), .0095, c, seg=5, mat='weave')
        m.bone = 'spine'; [m.box((.022, .014, .32), (x, -.166, 1.07), c, (3, 0, 0), bevel=.004, mat='weave') for x, c in ((-.036, 'yellow'), (-.012, 'red'), (.012, 'green'), (.036, 'yellow'))]; m.ico(.024, (0, -.168, 1.235), 'steel', (1, .5, 1))
        s = Sculpt(.025); s.bone = 'head'; s.mat = 'weave'; s.ell((0, .01, 1.69), (.172, .178, .1), 'blue')
        for i in range(4): a = i * PI / 2 + PI / 4; s.cap((Co(a) * .07, S(a) * .07, 1.74), (Co(a) * .22, S(a) * .22, 1.94), .085, .03, 'blue', k=.05)
        s.box((0, 0, 1.52), (.6, .6, .2), 'blue', k=.01, sub=True); s.into(m, 1200, .015, .01); m.bone = 'head'
        for z, c in ((1.622, 'red'), (1.65, 'yellow'), (1.676, 'red')):
            for i in range(16): a = i * 6.283 / 16; b = a + 6.283 / 16; m.rod((S(a) * .176, Co(a) * .182 + .01, z), (S(b) * .176, Co(b) * .182 + .01, z), .017, c, seg=6, mat='weave')
        b = Sculpt(.028); b.bone = 'head'; b.mat = 'fur'; b.ell((0, -.07, 1.4), (.1, .09, .055), 'white', ts=2.4); [b.cap((S(a) * .09, -Co(a) * .1 - .035, 1.41), (S(a) * .1, -Co(a) * .115 - .04, 1.32), .03, .01, 'white', k=.014, ts=2.4) for a in [-1.2 + .3 * i for i in range(9)]]; b.box((0, -.17, 1.5), (.3, .14, .1), 'white', k=.02, sub=True); b.into(m, 700, .012, .01)
    part('npc_sami', sami)
    def nisse(m):
        s = Sculpt(.05); s.bone = 'head'; s.ell((0, 0, 1.5), (.2, .185, .18), 'skin'); s.ell((0, -.19, 1.485), (.058, .055, .05), 'meat2', k=.02, mat='skin'); [s.ell((q * .12, -.115, 1.46), (.06, .05, .05), 'meat2', k=.04, mat='skin') for _, q in SIDES]; [s.ell((q * .21, .01, 1.5), (.035, .05, .07), 'skin', k=.02) for _, q in SIDES]; s.into(m, 1200, .0145, .01); eyes_(m, -.178, 1.56, .078, .03)
        b = Sculpt(.035); b.bone = 'head'; b.mat = 'fur'; b.ell((0, -.1, 1.34), (.19, .12, .15), 'white', ts=2.4); [b.cap((S(a) * .15, -Co(a) * .12 - .06, 1.33), (S(a) * .13, -Co(a) * .16 - .06, 1.08 + .05 * abs(a)), .055, .015, 'white', 'head', k=.02, ts=2.4) for a in [-1.3 + .26 * i for i in range(11)]]; [b.cap((0, -.215, 1.44), (q * .13, -.19, 1.4), .032, .012, 'white', k=.012, ts=2.4) for _, q in SIDES]; b.box((0, -.2, 1.55), (.4, .2, .14), 'white', k=.02, sub=True); b.into(m, 1500, .014, .01); m.bone = 'head'; [m.rod((q * .04, -.18, 1.63), (q * .15, -.15, 1.625), .022, 'white', r2=.01, mat='fur') for _, q in SIDES]
        h = Sculpt(.05); h.bone = 'head'; h.mat = 'knit'; h.ell((0, .02, 1.7), (.215, .205, .14), 'red', ts=2); h.cap((0, .02, 1.75), (0, .06, 1.98), .16, .1, 'red', ts=2, k=.08); h.cap((0, .06, 1.98), (.03, .2, 2.16), .1, .045, 'red', ts=2, k=.05); h.cap((.03, .2, 2.16), (.06, .33, 2.08), .045, .028, 'red', ts=2, k=.03); h.box((0, 0, 1.52), (.7, .7, .2), 'red', k=.01, sub=True); h.into(m, 1300, .017, .01); m.ico(.05, (.065, .36, 2.05), 'red2', jitter=.1, mat='fur')
        coat_(m, 'stone2', 'red', None, z0=.64, w=1.22, belt='leather2', cm='knit', collar=None, mat='weave', fl=1.05); hands_(m, 'red', None, 'knit', r=1.2); legs_(m, 'leather', mat='weave'); boots_(m, 'wooddark', 'white', .22)
    part('npc_nisse', nisse)
    # ---- animation
    w = lambda t: S(2 * PI * t)
    def gait(A, K, arm, bob, lean, el=20, sway=.022, bend=7):
        """heel strike, loaded stance, knee-led swing; hips and chest counter-rotate"""
        def leg(p):  # p in cycles, 0 = furthest back
            sw = S(2 * PI * p); vel = Co(2 * PI * p)  # vel > 0: leg travelling forward
            thigh = -sw * A - max(0, vel) ** 1.5 * A * .22; knee = K * max(0, S(2 * PI * p + PI / 2 + .55)) ** 1.4 + bend * (1 + .8 * max(0, -vel)); return (thigh, 0, 0), (knee, 0, 0)
        def f(t):
            a, b = w(t), Co(2 * PI * t); (lt, lk), (rt, rk) = leg(t), leg(t + .5)
            return dict(hips=(lean, b * 3.2, a * 8, b * sway, 0, bob * (abs(b) - .62)), spine=(lean * .6, -b * 2.6, -a * 13), head=(-lean * 1.35, -b * .6, a * 5),
                        legL=lt, shinL=lk, legR=rt, shinR=rk, armL=(a * arm + 3, -8, 0), foreL=(-el - max(0, -a) * 20, 0, 0), armR=(-a * arm + 3, 8, 0), foreR=(-el - max(0, a) * 20, 0, 0))
        return f
    A = r.anim
    A('idle', 2.4, lambda t: dict(spine=(1.5 * w(t), 0, 0), head=(-1.5 * w(t), 0, 3 * w(t / 1)), armL=(2 * w(t), -6, 0), armR=(2 * w(t), 6, 0), foreL=(-12, 0, 0), foreR=(-12, 0, 0), hips=(0, 0, 0, 0, 0, .006 * w(t))), 16)
    A('cold', 1.2, lambda t: dict(spine=(12 + w(t * 6) * 1.2, 0, 0), head=(10, 0, w(t * 6) * 3), armL=(-48, 6, -34), foreL=(-88, 0, -20), armR=(-44, -6, 34), foreR=(-92, 0, 20), hips=(0, 0, 0, 0, 0, -.03), legL=(-6, 0, 0), legR=(-6, 0, 0), shinL=(12, 0, 0), shinR=(12, 0, 0)), 24)
    A('walk', .86, gait(35, 50, 32, .04, 4), 20); A('run', .56, gait(44, 84, 46, .07, 13, 72, .014, 12), 16)
    A('wade', .92, gait(35, 74, 34, .055, 10, 34, .034, 10), 20)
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
    # seats: the actor's origin is put on the seat itself, so every chair height works
    sit = dict(hips=(0, 0, 0, 0, .06, -.63), legL=(-72, 0, 7), shinL=(74, 0, 0), legR=(-72, 0, -7), shinR=(74, 0, 0), armL=(-15, 0, 3), foreL=(-46, 0, -12), armR=(-15, 0, -3), foreR=(-46, 0, 12))
    A('sit', 4, lambda t: dict(sit, spine=(5 + 1.4 * w(t), 0, 2 * w(t)), head=(2 * w(t), 0, 9 * w(t)), shinL=(74 + 3 * w(t * 2), 0, 0)), 20)
    A('sitback', 4.5, lambda t: dict(sit, hips=(-9, 0, 0, 0, .02, -.62), spine=(-9 + 1.2 * w(t), 0, 0), head=(9 + 1.5 * w(t), 0, 7 * w(t)), legL=(-68, 0, 9), legR=(-74, 0, -4), shinL=(64, 0, 0), shinR=(74, 0, 0), armL=(-6, -16, 0), foreL=(-62, 0, 0), armR=(-6, 16, 0), foreR=(-62, 0, 0)), 20)
    A('sitlow', 4, lambda t: dict(hips=(-4, 0, 0, 0, .1, -.6), spine=(10 + 1.4 * w(t), 0, 0), head=(-2 + 2 * w(t), 0, 8 * w(t)), legL=(-78, 0, 30), shinL=(112, 0, -56), legR=(-78, 0, -30), shinR=(112, 0, 56), armL=(-22, 0, 0), foreL=(-42, 0, -16), armR=(-22, 0, 0), foreR=(-42, 0, 16)), 20)
    A('sleep', 5, lambda t: dict(root=(-90, 0, 0, 0, -.88, .15), spine=(1.4 * w(t), 0, 0), head=(12, 0, 16), armL=(-6, -10, 0), foreL=(-14, 0, 0), armR=(-34, 0, 26), foreR=(-74, 0, 34), legL=(-5, 0, 3), shinL=(10, 0, 0), legR=(-2, 0, -4), shinR=(4, 0, 0)), 16)
    s0 = dict(st, spine=(4, 0, -46), head=(0, 0, 34), armR=(-78, 0, -52), foreR=(-46, 0, 0), armL=(-30, -10, 0), foreL=(-50, 0, 0), hips=(0, 0, -16, 0, .03, -.03)); s1 = dict(st, spine=(12, 0, 48), head=(-4, 0, -28), armR=(-86, 0, 44), foreR=(-8, 0, 0), armL=(14, -16, 0), foreL=(-40, 0, 0), hips=(4, 0, 18, 0, -.07, -.05))
    A('slash', .5, key([(0, s0), (.14, s0), (.42, s1), (.56, s1), (1, s0)]), 14)
    t0 = dict(st, spine=(-12, 0, -30), head=(6, 0, 22), armR=(-168, 0, -16), foreR=(-70, 0, 0), armL=(-60, 0, 8), foreL=(-20, 0, 0), hips=(0, 0, -10, 0, .05, 0)); t1 = dict(st, spine=(24, 0, 26), head=(-14, 0, -12), armR=(-58, 0, 18), foreR=(-8, 0, 0), armL=(16, -10, 0), foreL=(-40, 0, 0), hips=(6, 0, 10, 0, -.08, -.05))
    A('throw', .55, key([(0, t0), (.2, t0), (.42, t1), (.6, t1), (1, t0)]), 14)
    A('aim', 2, lambda t: dict(st, spine=(4, 0, -20), head=(4, 0, 18), armR=(-74 + .6 * w(t), 0, 14), foreR=(-34, 0, 26), armL=(-82 + .6 * w(t), 0, -6), foreL=(-12, 0, 0)), 8)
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
    r = Rig('troll', TB); m = Model('troll'); m.hard = 60; f = dict(rough=.028, freq=5.5, ts=.9); s = Sculpt(.14); s.mat = 'cliff'; c, c2, g = 'stone2', 'stonedk', 'turf'
    s.ell((0, .0, 1.3), (.56, .46, .4), c2, 'hips', **f); s.ell((0, -.02, 1.75), (.66, .56, .5), c, 'spine', **f); s.ell((0, .12, 2.12), (.82, .5, .42), c, 'spine', **f); s.ell((0, -.3, 1.6), (.42, .32, .36), 'stone', 'spine', k=.12, **f)
    s.ell((0, -.5, 2.36), (.34, .36, .33), c, 'head', k=.1, **f); s.ell((0, -.7, 2.14), (.3, .24, .17), c, 'head', k=.08, **f); s.cap((-.27, -.78, 2.5), (.27, -.78, 2.5), .085, .085, c2, 'head', k=.06, **f); s.cap((0, -.8, 2.44), (0, -1.12, 2.25), .085, .125, 'stone3', 'head', k=.05, mat='stone', ts=1.5); s.cap((-.2, -.9, 2.1), (.2, -.9, 2.1), .025, .025, c2, 'head', k=.02, sub=True)
    for n, q in SIDES:
        s.ell((q * .72, -.02, 2.08), (.32, .32, .3), c, 'arm' + n, **f); s.cap((q * .7, -.04, 2.0), (q * .87, -.05, 1.5), .25, .19, c, 'arm' + n, **f); s.cap((q * .87, -.05, 1.44), (q * .9, -.08, .92), .2, .27, c, 'fore' + n, k=.1, **f); s.ell((q * .9, -.1, .7), (.25, .22, .23), c2, 'hand' + n, k=.08, **f)
        for i in range(4): x = q * .9 + .115 * (i - 1.5); s.cap((x, -.2, .6), (x, -.27, .4), .07, .058, c2, 'hand' + n, k=.03, ts=1.5)
        s.cap((q * .27, 0, 1.2), (q * .27, -.02, .72), .29, .25, c2, 'leg' + n, **f); s.cap((q * .27, -.02, .7), (q * .27, 0, .18), .25, .27, c, 'shin' + n, k=.1, **f); s.ell((q * .28, -.14, .1), (.25, .37, .14), c2, 'shin' + n, k=.07, **f); s.cap((q * .3, -.42, 2.42), (q * .6, -.36, 2.6), .1, .03, c, 'head', k=.05, ts=1.5)
        for i in range(3): s.ell((q * .28 + .15 * (i - 1), -.47, .08), (.075, .1, .07), 'stone3', 'shin' + n, k=.02, mat='stone', ts=1.5)
    s.box((0, 0, -.3), (4, 4, .6), c2, 'root', k=.01, sub=True); s.into(m, 9000, .034, .07)
    for x, y, z, rr, bo in [(0, .42, 2.42, .34, 'spine'), (.5, .22, 2.4, .27, 'spine'), (-.48, .26, 2.38, .29, 'spine'), (.1, -.28, 2.72, .2, 'head'), (-.12, -.3, 2.72, .18, 'head'), (.82, .05, 2.36, .19, 'armL'), (-.84, .05, 2.34, .2, 'armR'), (0, .5, 1.7, .26, 'spine')]: m.bone = bo; m.ico(rr, (x, y, z), g, (1.15, 1, .5), jitter=.2)
    m.bone = 'spine'
    for i, (x, y, h) in enumerate([(-.32, .4, .75), (.02, .5, 1.0), (.34, .38, .65)]): REG['sapling'](m.push((x, y, 2.42), (-14, x * 18, 40 * i), h * .6)); m.pop()
    m.bone = 'hips'
    for i in range(16): a = i * 6.283 / 16; m.box((.26, .05, .42), (S(a) * .56, Co(a) * .46, 1.02), 'leather2' if i % 3 else 'fur', (Co(a) * 9, S(a) * -9, -math.degrees(a)), bevel=.018)
    for i in range(16): a = i * 6.283 / 16; b = a + 6.283 / 16; m.rod((S(a) * .57, Co(a) * .47, 1.24), (S(b) * .57, Co(b) * .47, 1.24), .045, 'rope', seg=6)
    m.bone = 'head'; [(m.ico(.075, (q * .155, -.79, 2.42), 'flame', glow=.92), m.ico(.03, (q * .15, -.86, 2.415), 'black'), m.rod((q * .15, -.9, 2.08), (q * .17, -.95, 2.26), .04, 'bone', r2=.006, seg=7), m.rod((q * .6, -.36, 2.6), (q * .6, -.36, 2.5), .02, 'gold')) for _, q in SIDES]
    r.skin(m, ao_dist=.6, ao=.6)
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
    r = Rig(name, B); m = Model(name); m.hard = 60; K = body; s = Sculpt(K * .42); s.mat = 'fur'; q0 = dict(rough=K * .035, freq=5 / K, ts=.55 / K if K < .2 else 2.2)
    s.ell((0, f + K * .12, H - K * .06), (K * .74, K * .95, K * 1.02), c, 'body', **q0); s.ell((0, b - K * .12, H - K * .02), (K * .72, K * .92, K * .92), c, 'body', **q0); s.cap((0, f, H + K * .0), (0, b, H + K * .02), K * .86, K * .84, c, 'body', **q0); s.cap((0, f + K * .2, H - K * .5), (0, b - K * .3, H - K * .34), K * .56, K * .5, c2, 'body', k=K * .3, **q0)
    for n, q in SIDES:
        s.ell((q * stance * .92, f + K * .08, H - K * .35), (K * .34, K * .5, K * .66), c, 'f' + n, **q0); s.cap((q * stance, f, H - K * .6), (q * stance, f + .012, H * .48), leg * 1.75, leg * 1.15, c, 'f' + n, k=K * .22, **q0); s.cap((q * stance, f + .012, H * .48), (q * stance, f, min(.07, H * .2)), leg * 1.12, leg * .85, c3, 'F' + n, k=leg, **q0)
        s.ell((q * stance * .92, b + K * .04, H - K * .28), (K * .4, K * .66, K * .74), c, 'b' + n, **q0); s.cap((q * stance, b + K * .1, H - K * .6), (q * stance, b + leg * 1.5, H * .5), leg * 2.0, leg * 1.2, c, 'b' + n, k=K * .22, **q0); s.cap((q * stance, b + leg * 1.6, H * .5), (q * stance, b, min(.07, H * .2)), leg * 1.12, leg * .85, c3, 'H' + n, k=leg, **q0)
        for y, bo in ((f, 'F'), (b, 'H')): s.ell((q * stance, y - leg * .55, leg * .85), (leg * 1.12, leg * 1.7, leg * .95), c3, bo + n, k=leg * .6, ts=2.2)
    hy, hz = f - ny, H + nz; s.cap((0, f + K * .1, H + K * .18), (0, hy + head * .4, hz - head * .1), K * .62, head * .82, c, 'neck', **q0)
    extra(s, m, hy, hz, head, c, c2, c3, b, H, body, q0)
    ty, tz = b + K * .62, H + K * .22
    if tail[0] == 'bushy': s.cap((0, ty - .06, tz), (0, ty + tail[1] * .5, tz - tail[1] * .42), tail[2] * .62, tail[2] * 1.05, c, 'tail', k=K * .2, **q0); s.cap((0, ty + tail[1] * .5, tz - tail[1] * .42), (0, ty + tail[1] * .82, tz - tail[1] * .82), tail[2] * 1.0, tail[2] * .22, tail[3], 'tail', k=tail[2] * .3, **q0)
    else: s.ell((0, ty, tz), (tail[2], tail[2], tail[2] * 1.25), tail[3], 'tail', k=K * .12, **q0)
    s.into(m, int(3200 + 1600 * min(1.6, K / .28)), K * .052 if K > .15 else K * .06, K * .13); r.skin(m, ao_dist=K * 1.6, ao=.55)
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
    def tr(t):
        d = dict(body=(1.5 * w(t * 2), 0, 0, 0, 0, .035 * H * w(t * 2 + .1)), neck=(4 - 3 * w(t * 2), 0, 0), head=(-4 + 2 * w(t * 2), 0, 0), tail=(-10, 0, 7 * w(t)))
        for q, ph in (('fL', 0), ('bR', .02), ('fR', .5), ('bL', .52)): a = w(t + ph); c_ = Co(2 * PI * (t + ph)); d[q] = (-a * 32, 0, 0); k = {'f': 'F', 'b': 'H'}[q[0]] + q[1]; d[k] = ((1 if q[0] == 'f' else -.6) * 46 * max(0, c_), 0, 0)
        return d
    A('trot', run * 1.3, tr, 14)
    A('look', 3.2, lambda t: dict(neck=(-13, 0, 0), head=(4, 0, 12 * w(t) * abs(w(t))), body=(0, 0, 0, 0, 0, .004 * w(t * 2)), tail=(-14, 0, 3 * w(t))), 18)
    A('sniff', 1.6, lambda t: dict(neck=(50 if nz > .1 else 36, 0, 8 * w(t)), head=(-22 + 5 * w(t * 4), 0, 10 * w(t)), body=(4, 0, 0), tail=(-6, 0, 10 * w(t))), 20)
    A('sit', 3, lambda t: dict(body=(-27, 0, 0, 0, .1 * L, -.17 * H), neck=(17, 0, 0), head=(8 + 2 * w(t), 0, 12 * w(t)), fL=(25, 0, 0), fR=(25, 0, 0), bL=(-48, 0, 6), bR=(-48, 0, -6), HL=(74, 0, 0), HR=(74, 0, 0), tail=(34, 0, 12 * w(t * 2))), 18)
    A('sleep', 5, lambda t: dict(body=(0, 7, 0, 0, 0, -(H - body * .92) + .006 * w(t)), neck=(30, 0, 34), head=(6, 0, 24), fL=(-80, 0, 0), fR=(-76, 0, 0), FL=(150, 0, 0), FR=(146, 0, 0), bL=(-62, 0, 0), bR=(-58, 0, 0), HL=(118, 0, 0), HR=(112, 0, 0), tail=(30, 0, 46)), 14)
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

def _face(s, m, y, z, h, c, c2, q0, muz=1.0, w=.42, nose='black', iris='2a1c12', glow=0, ex=.5, jaw=1.0):
    """skull, muzzle, nose and eyes"""
    s.ell((0, y, z), (h * .9, h * 1.05, h * .92), c, 'head', k=h * .4, **q0); my = y - h * .7; s.cap((0, my, z - h * .12), (0, my - h * muz, z - h * .3), h * w * 1.25, h * w * .92, c2, 'head', k=h * .35, **q0); s.cap((0, my, z - h * .42), (0, my - h * muz * .8, z - h * .5), h * w * .8, h * w * .6, c2, 'head', k=h * .18, **q0)
    for _, q in SIDES: s.ell((q * h * .5, y - h * .35, z - h * .2), (h * .36, h * .45, h * .42), c, 'head', k=h * .3, **q0)
    m.bone = 'head'; ny = my - h * muz; m.ico(h * w * .5, (0, ny - h * w * .78, z - h * .2), nose, (1, .7, .75), mat='skin')
    for _, q in SIDES: p = (q * h * (ex + .08), y - h * .78, z + h * .2); m.ico(h * .16, p, iris if not glow else 'flame', glow=glow, mat='skin'); m.ico(h * .075, (p[0] + q * h * .03, p[1] - h * .12, p[2] + h * .02), 'black', mat='skin'); m.ico(h * .035, (p[0] + q * h * .05, p[1] - h * .16, p[2] + h * .07), 'white', glow=.9)
def _ear(s, y, z, h, c, L=.75, w=.3, out=.35, back=.15, inner='leather2'):
    for _, q in SIDES: a = Vector((q * h * .48, y + h * .12, z + h * .6)); e = a + Vector((q * out, back, 1)).normalized() * h * L; s.cap(a, e, h * w, h * w * .22, c, 'head', k=h * .16, ts=3); s.cap(a + Vector((0, -h * .2, h * .1)), e + Vector((0, -h * .14, -h * .1)), h * w * .5, h * w * .12, inner, 'head', k=h * .05, sub=False, mat='skin', ts=3)
def _hooves(m, L, H, leg, stance, c='black'):
    for n, q in SIDES:
        for y, bo in ((-L / 2, 'F'), (L / 2, 'H')): m.bone = bo + n; [m.box((leg * .95, leg * 2.3, leg * 1.15), (q * stance + d * leg * .52, y - leg * .75, leg * .58), c, bevel=leg * .28, taper=(.8, .72), mat='leather') for d in (-1, 1)]
def wolf():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, c3, q0, 1.05, .36, glow=.8); _ear(s, y, z, h, c, .8, .3, .25, .1); s.ell((0, y + h * 1.1, z - h * .85), (h * 1.15, h * 1.05, h * 1.35), c2, 'neck', k=h * .5, rough=.02, freq=20, ts=2.2); s.cap((0, y + h, z + h * .4), (0, .2, H + K * .75), h * .4, h * .5, 'furdk', 'neck', k=h * .5, **q0)
    return quad('wolf', .78, .66, .23, .038, (.2, .24), .155, ('bushy', .5, .08, 'furdk'), ('stone2', 'stone3', 'furlt'), ex, .115, .42, .8)
def fox():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, 'white', q0, 1.1, .3); _ear(s, y, z, h, c, .95, .34, .3, .05, 'furdk'); s.ell((0, y + h * .9, z - h * .85), (h * .8, h * .75, h * .9), 'white', 'neck', k=h * .4, **q0)
    return quad('fox', .44, .36, .125, .021, (.12, .14), .1, ('bushy', .5, .085, 'white'), ('e08a3c', 'white', 'black'), ex, .062, .36, .6)
def hare():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0):
        _face(s, m, y, z, h, c, c2, q0, .45, .42, 'meat2'); 
        for _, q in SIDES: s.cap((q * h * .32, y + h * .3, z + h * .6), (q * h * .55, y + h * .85, z + h * 2.3), h * .24, h * .17, c, 'head', k=h * .15, ts=3); s.ell((q * h * .56, y + h * .88, z + h * 2.4), (h * .13, h * .1, h * .2), 'black', 'head', k=h * .06, ts=3)
        for n, q in SIDES: s.ell((q * .06, .1, .13), (.045, .085, .085), c, 'b' + n, k=.03, **q0)
    return quad('hare', .2, .2, .12, .022, (.1, .1), .085, ('puff', 0, .05, 'white'), ('white', 'snow', 'white'), ex, .055, .34, .5)
def _antl(m, y, z, h, k=1.0, moose=False):
    m.bone = 'head'
    for _, s in SIDES:
        if moose:
            m.rod((s * h * .4, y, z + h * .6), (s * h * 1.9, y + .05, z + h * 1.1), .036, 'bone', seg=8); m.push((s * h * 1.9, y + .05, z + h * 1.1), (0, s * -38, 0)); m.extrude([(-.02, -.1), (.3, -.02), (.52, .06), (.44, .14), (.56, .24), (.4, .28), (.42, .42), (.24, .34), (.1, .4), (0, .2)] if s > 0 else [(.02, -.1), (0, .2), (-.1, .4), (-.24, .34), (-.42, .42), (-.4, .28), (-.56, .24), (-.44, .14), (-.52, .06), (-.3, -.02)], .045, color='bone', rot=(-30, 0, 0), bevel=.014); m.pop()
        else:
            p = [Vector(q) for q in [(s * h * .3, y + h * .2, z + h * .8), (s * h * .75, y + h * .9, z + h * 1.4), (s * h * 1.25, y + h * 1.35, z + h * 2.2), (s * h * 1.6, y + h * 1.0, z + h * 3.3), (s * h * 1.45, y + h * .4, z + h * 4.1), (s * h * 1.1, y - h * .1, z + h * 4.7)]]
            for i, (a, b) in enumerate(zip(p, p[1:])): m.rod(a, b, (.025 - .0028 * i) * k, 'bone', r2=(.025 - .0028 * (i + 1)) * k, seg=7)
            for a, b, rr in [(p[0], (s * h * .3, y - h * 1.2, z + h * 1.6), .017), (Vector((s * h * .3, y - h * 1.0, z + h * 1.45)), (s * h * .12, y - h * 1.35, z + h * 1.85), .012), (p[1], (s * h * .9, y + h * .1, z + h * 2.3), .015), (p[3], (s * h * 2.3, y + h * .5, z + h * 4.1), .014), (p[3], (s * h * 1.8, y + h * 1.9, z + h * 4.2), .014), (p[4], (s * h * 2.0, y + h * .1, z + h * 4.9), .012)]: m.rod(a, b, rr * k, 'bone', r2=.004, seg=6)
def reindeer():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, c2, q0, 1.35, .4, 'furdk'); _ear(s, y, z, h, c, .6, .2, 1.3, .3); _antl(m, y, z, h); s.ell((0, y + h * 1.05, z - h * 1.35), (h * .78, h * .8, h * 1.55), 'cream', 'neck', k=h * .5, mat='fur', rough=.016, freq=20, ts=2.2); _hooves(m, .92, .92, .036, .14)
    return quad('reindeer', .92, .92, .29, .036, (.42, .34), .14, ('puff', 0, .075, 'white'), ('fur', 'furlt', 'furdk'), ex, .14, .5, .9)
def moose():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, c, q0, 1.75, .5, 'leather2'); s.ell((0, y - h * 2.1, z - h * .32), (h * .55, h * .5, h * .48), 'leather2', 'head', k=h * .3, mat='fur', ts=2); _ear(s, y, z, h, c, .85, .22, 1.4, .3); _antl(m, y, z, h, moose=True); s.cap((0, y + h * .5, z - h * .8), (0, y + h * .5, z - h * 2.2), h * .22, h * .1, c, 'neck', k=h * .2, **q0); s.ell((0, -.5, 1.78), (.24, .42, .24), c, 'body', k=.2, **q0); _hooves(m, 1.35, 1.42, .056, .2)
    return quad('moose', 1.35, 1.42, .44, .056, (.42, .56), .2, ('puff', 0, .08, 'furdk'), ('furdk', 'leather2', 'fur'), ex, .2, .62, 1.15)
def bear():
    def ex(s, m, y, z, h, c, c2, c3, b, H, K, q0): _face(s, m, y, z, h, c, 'leather', q0, .9, .4); [s.ell((q * h * .66, y + h * .15, z + h * .75), (h * .28, h * .17, h * .28), c, 'head', k=h * .15, **q0) for _, q in SIDES]; s.ell((0, -.42, 1.16), (.33, .42, .28), c, 'body', k=.2, **q0)
    return quad('bear', 1.05, .88, .48, .105, (.14, .46), .26, ('puff', 0, .09, 'furdk'), ('furdk', 'furdk', 'furdk'), ex, .25, .56, 1.15)

from beasts import MORE
ALL = dict(**MORE, human=human, troll=troll, wolf=wolf, fox=fox, hare=hare, reindeer=reindeer, moose=moose, bear=bear)

def build(name, outdir):
    reset(); bpy.context.scene.render.fps = 24
    r = ALL[name](); export(f'{outdir}/{name}.glb', [r.ob] + r.meshes, anim=True)
    print('OK', name, 'tris', sum(o['tris'] for o in r.meshes), 'actions', len(bpy.data.actions)); return r

if __name__ == '__main__':
    for n in sys.argv[2:]: build(n, sys.argv[1])
