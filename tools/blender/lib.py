"""Tiny low-poly modelling kit on top of Blender's bmesh.

Conventions: 1 unit = 1 m, +Z up, models face -Y (which glTF turns into +Z).
Every model is one mesh with one material and a corner colour attribute.
Colour alpha encodes glow: 1.0 = normal surface, 0.0 = fully emissive.
"""
import math, random
import bpy, bmesh
from mathutils import Vector, Matrix, Euler, noise
from mathutils.bvhtree import BVHTree

# ---- palette (sRGB hex) -------------------------------------------------
C = dict(
    bark='5b4636', bark2='6e5440', barkpine='8a5a3c', birch='e4e0d6', birchmark='3a3532',
    wood='a87b4f', wood2='946941', wood3='b98b5c', woodend='d9b27c', wooddark='6b4a30', plank='b88d5e',
    needle='2f5145', needle2='3a6152', needle3='274539', pine='4a6b4c', pine2='587a55', dead='7d6f63',
    snow='eef4fb', snowsh='d3e1f0', stone='7f8894', stone2='6b7480', stone3='969faa', stonedk='4d5560',
    iron='6d747d', irondk='3f454d', steel='aeb8c2', rust='9a5a3c', coal='23262c', ore='b0603a',
    red='a8322d', red2='8c2723', blue='2f5d8c', navy='22395a', yellow='e0a93a', green='4f7a4a', cream='efe3cc',
    white='f4f1ea', black='22242a', leather='7a4f32', leather2='5d3b26', hide='a58a6d', fur='8f7a66',
    furlt='c9b8a3', furdk='4b3d33', skin='e8b591', skin2='d99e79', rope='c2a36e', straw='d8bd72',
    berry='c3202f', cloud='f0a040', leaf='6d7a3f', meat='b5423f', meat2='d9756a', cooked='7a4326', fat='f0dcc0',
    fish='8fa6b3', fish2='c9d6dc', dried='c9a36c', bread='c98f4e', cheese='a8632e', turf='6a6f3e', turf2='59602f',
    flame='ffb347', flame2='ff7a2e', glow='ffd98a', ember='ff5a1f', ice='a9cfe6', bone='e6dcc6', gold='e2b344',
)

def srgb(c):
    c = C.get(c, c)
    return tuple(int(c[i:i + 2], 16) / 255 for i in (0, 2, 4))

def rotm(r):
    return Euler([math.radians(a) for a in r], 'XYZ').to_matrix().to_4x4()

class Model:
    def __init__(self, name, seed=None):
        self.name = name
        self.rng = random.Random(seed if seed is not None else name)
        self.v = []      # Vector
        self.f = []      # (idx tuple, rgb, glow, bone, noao)
        self.stack = [Matrix.Identity(4)]
        self.bone = None

    # -- transforms
    def push(self, loc=(0, 0, 0), rot=(0, 0, 0), scale=1):
        s = Matrix.Diagonal((*(scale if hasattr(scale, '__len__') else (scale,) * 3), 1))
        self.stack.append(self.stack[-1] @ Matrix.Translation(loc) @ rotm(rot) @ s)
        return self
    def pop(self):
        self.stack.pop(); return self

    def _add(self, bm, m, color, glow=0, vary=.05, facecol=None):
        m = self.stack[-1] @ m
        base = len(self.v)
        bm.verts.ensure_lookup_table(); bm.verts.index_update()
        flip = m.determinant() < 0
        for v in bm.verts: self.v.append(m @ v.co)
        for f in bm.faces:
            col = srgb(color)
            if facecol:
                r = facecol(f)
                if r: col = srgb(r)
            k = 1 + self.rng.uniform(-vary, vary)
            col = tuple(min(1, max(0, c * k)) for c in col)
            idx = tuple(base + v.index for v in f.verts)
            self.f.append((idx[::-1] if flip else idx, col, glow, self.bone))
        bm.free()

    # -- primitives
    def box(self, size, loc=(0, 0, 0), color='wood', rot=(0, 0, 0), bevel=0.0, glow=0, taper=None, vary=.05, facecol=None):
        """size full extents, loc = centre. taper=(tx,ty) scales the top."""
        bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
        for v in bm.verts:
            if taper and v.co.z > 0: v.co.x *= taper[0]; v.co.y *= taper[1]
            v.co.x *= size[0]; v.co.y *= size[1]; v.co.z *= size[2]
        if bevel:
            bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, segments=1, affect='EDGES', profile=.5)
        self._add(bm, Matrix.Translation(loc) @ rotm(rot), color, glow, vary, facecol); return self

    def cyl(self, r1, r2, h, loc=(0, 0, 0), color='wood', rot=(0, 0, 0), seg=8, glow=0, cap=None, vary=.05, jitter=0, facecol=None):
        """loc = base centre, grows +Z."""
        bm = bmesh.new()
        bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=max(r1, 1e-4), radius2=max(r2, 1e-4), depth=h)
        for v in bm.verts:
            v.co.z += h / 2
            if jitter:
                v.co.x += self.rng.uniform(-jitter, jitter); v.co.y += self.rng.uniform(-jitter, jitter)
        if r2 < 1e-3 or r1 < 1e-3: bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-3)
        bm.normal_update()
        fc = facecol
        if cap: fc = lambda f: cap if abs(f.normal.z) > .9 else None
        self._add(bm, Matrix.Translation(loc) @ rotm(rot), color, glow, vary, fc); return self

    def rod(self, a, b, r=.04, color='wood', r2=None, seg=6, cap=None, glow=0, vary=.05):
        a, b = Vector(a), Vector(b); d = b - a
        q = d.to_track_quat('Z', 'Y').to_matrix().to_4x4()
        bm = bmesh.new()
        bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=r, radius2=max(1e-4, r if r2 is None else r2), depth=d.length)
        for v in bm.verts: v.co.z += d.length / 2
        if r2 is not None and r2 < 1e-3: bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-3)
        bm.normal_update()
        self._add(bm, Matrix.Translation(a) @ q, color, glow, vary, (lambda f: cap if abs(f.normal.z) > .9 else None) if cap else None)
        return self

    def log(self, a, b, r=.12, color='wood2', seg=7):
        return self.rod(a, b, r, color, seg=seg, cap='woodend', vary=.07)

    def ico(self, r, loc=(0, 0, 0), color='stone', scale=(1, 1, 1), rot=(0, 0, 0), sub=1, jitter=0, glow=0, vary=.05, flat=None, facecol=None):
        """flat = local z below which vertices are clamped (rocks that sit on ground)."""
        bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1)
        for v in bm.verts:
            if jitter: v.co *= 1 + self.rng.uniform(-jitter, jitter)
            v.co.x *= r * scale[0]; v.co.y *= r * scale[1]; v.co.z *= r * scale[2]
            if flat is not None: v.co.z = max(v.co.z, flat)
        bm.normal_update()
        self._add(bm, Matrix.Translation(loc) @ rotm(rot), color, glow, vary, facecol); return self

    def poly(self, verts, faces, color='wood', glow=0, vary=.05, two=False):
        bm = bmesh.new(); vs = [bm.verts.new(v) for v in verts]
        for f in faces:
            bm.faces.new([vs[i] for i in f])
        if two:
            bm.normal_update(); bm.faces.ensure_lookup_table()
            nn = [Vector() for _ in verts]
            for f, bf in zip(faces, list(bm.faces)):
                for i in f: nn[i] += bf.normal
            vs2 = [bm.verts.new(Vector(v) - n.normalized() * .025) for v, n in zip(verts, nn)]
            for f in faces: bm.faces.new([vs2[i] for i in f[::-1]])
        bm.normal_update()
        self._add(bm, Matrix.Identity(4), color, glow, vary); return self

    def extrude(self, pts, depth, loc=(0, 0, 0), color='wood', rot=(0, 0, 0), vary=.05, glow=0):
        """pts: CCW outline in XZ plane, extruded along Y centred."""
        n = len(pts); d = depth / 2
        bm = bmesh.new()
        a = [bm.verts.new((x, -d, z)) for x, z in pts]; b = [bm.verts.new((x, d, z)) for x, z in pts]
        bm.faces.new(a); bm.faces.new(b[::-1])
        for i in range(n): bm.faces.new((a[(i + 1) % n], a[i], b[i], b[(i + 1) % n]))
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        self._add(bm, Matrix.Translation(loc) @ rotm(rot), color, glow, vary); return self

    # -- output
    def bounds(self):
        lo = Vector((min(v[i] for v in self.v) for i in range(3))); hi = Vector((max(v[i] for v in self.v) for i in range(3)))
        return lo, hi

    def build(self, ao=.55, ao_dist=.9, ground=True, mat=None):
        me = bpy.data.meshes.new(self.name)
        me.from_pydata([v[:] for v in self.v], [], [f[0] for f in self.f])
        me.update()
        verts = list(self.v); polys = [f[0] for f in self.f]
        if ground:
            b = len(verts); z = min(v.z for v in self.v) - .002
            verts += [Vector((-9, -9, z)), Vector((9, -9, z)), Vector((9, 9, z)), Vector((-9, 9, z))]; polys = polys + [(b, b + 1, b + 2, b + 3)]
        tree = BVHTree.FromPolygons(verts, polys) if ao else None
        dirs = []
        g = math.pi * (3 - math.sqrt(5))
        for i in range(20):
            z = (i + .5) / 20; r = math.sqrt(1 - z * z); dirs.append(Vector((math.cos(g * i) * r, math.sin(g * i) * r, z)))
        ca = me.color_attributes.new('Color', 'FLOAT_COLOR', 'CORNER')
        cache = {}
        for p in me.polygons:
            _, col, glow, _b = self.f[p.index]
            n = p.normal
            q = n.to_track_quat('Z', 'Y') if n.length > 0 else None
            for li in p.loop_indices:
                vi = me.loops[li].vertex_index
                k = 1.0
                if tree and not glow and q:
                    key = (vi, round(n.x, 1), round(n.y, 1), round(n.z, 1))
                    if key not in cache:
                        o = self.v[vi].lerp(p.center, .12) + n * .012
                        occ = 0
                        for d in dirs:
                            hit = tree.ray_cast(o, q @ d, ao_dist)
                            if hit[0] is not None: occ += 1 - (hit[3] / ao_dist) * .7
                        cache[key] = 1 - ao * occ / len(dirs)
                    k = cache[key]
                # store linear values
                lin = [((c * 1) / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4) * (k ** 1.6) for c in col]
                ca.data[li].color = (*lin, 1 - glow)
        me.color_attributes.active_color = ca
        me.materials.append(mat or material())
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        ob['tris'] = sum(len(f[0]) - 2 for f in self.f)
        return ob

_mat = None
GLOW_NODES = False
def material():
    global _mat
    try:
        if _mat and _mat.name: return _mat
    except ReferenceError: pass
    m = bpy.data.materials.new('vc'); m.use_nodes = True
    nt = m.node_tree; bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    bsdf.inputs['Roughness'].default_value = .85
    a = nt.nodes.new('ShaderNodeVertexColor'); a.layer_name = 'Color'
    nt.links.new(a.outputs['Color'], bsdf.inputs['Base Color'])
    if GLOW_NODES:  # only for icon renders; the game reads the alpha channel itself
        inv = nt.nodes.new('ShaderNodeMath'); inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1.0
        nt.links.new(a.outputs['Alpha'], inv.inputs[1]); nt.links.new(inv.outputs[0], bsdf.inputs['Emission Strength']); nt.links.new(a.outputs['Color'], bsdf.inputs['Emission Color'])
    _mat = m
    return m

REG = {}
def model(fn):
    REG[fn.__name__] = fn
    return fn

def make(name):
    m = Model(name); kw = REG[name](m) or {}
    return m.build(**kw)

def reset():
    global _mat
    bpy.ops.wm.read_factory_settings(use_empty=True); _mat = None

def export(path, objs, anim=False):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=path, export_format='GLB', use_selection=True, export_normals=False,
        export_texcoords=False, export_vertex_color='ACTIVE', export_all_vertex_colors=False, export_materials='EXPORT',
        export_animations=anim, export_yup=True, **(dict(export_animation_mode='ACTIONS', export_force_sampling=True,
        export_optimize_animation_size=True, export_frame_range=False, export_def_bones=False) if anim else {}))
