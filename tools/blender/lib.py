"""Tiny low-poly modelling kit on top of Blender's bmesh.

Conventions: 1 unit = 1 m, +Z up, models face -Y (which glTF turns into +Z).
Every model is one mesh with one material and a corner colour attribute.
Colour alpha encodes glow: 1.0 = normal surface, 0.0 = fully emissive.
"""
import math, random, os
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

from textures import LAYERS
TEX = {n: i for i, n in enumerate(LAYERS)}
# palette name -> material tile, unless a part asks for another one
_MAT = dict(bark='bark', bark2='bark', barkpine='bark', birch='birch', birchmark='bark', wood='wood', wood2='wood', wood3='wood', wooddark='wood', plank='wood', dead='wood', woodend='wood',
            needle='leaf', needle2='leaf', needle3='leaf', pine='leaf', pine2='leaf', leaf='leaf', green='leaf', turf='moss', turf2='moss', snow='snow', snowsh='snow', ice='cliff',
            stone='stone', stone2='stone', stone3='stone', stonedk='cliff', coal='cliff', ore='stone', iron='metal', irondk='metal', steel='metal', gold='metal', rust='metal',
            red='paint', red2='paint', blue='paint', navy='paint', yellow='paint', white='paint', cream='paint', leather='leather', leather2='leather', hide='leather',
            fur='fur', furlt='fur', furdk='fur', skin='skin', skin2='skin', rope='straw', straw='straw', bone='plain', fat='plain', meat='plain', cooked='leather', bread='plain', cheese='plain')

def seg_up(seg, r):
    return seg if seg <= 4 or r < .012 else max(seg, min(20, round(seg * (1.4 if r < .06 else 1.6))))

def _lum(c): return sum(k * (x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4) for k, x in zip((.3, .59, .11), c))
class Model:
    """Collects parts. Each face keeps colour, glow, bone, material tile and metric UVs."""
    def __init__(self, name, seed=None):
        self.name = name; self.rng = random.Random(seed if seed is not None else name)
        self.v = []; self.f = []; self.stack = [Matrix.Identity(4)]; self.bone = None; self.mat = None; self.w = {}; self.hard = 42; self.caps = True
        self.vn = {}; self.pt = (); self.pt2 = (); self.lod = 0; self.nc = 0  # colour names that take the first / second coat of paint
    def coat(self, cn):
        """paint mask for the shader: .5 = never painted, above = first coat, below = second; the offset stores base brightness"""
        return .55 + .45 * _lum(srgb(cn)) if cn in self.pt else .05 + .4 * _lum(srgb(cn)) if cn in self.pt2 else .5
    def push(self, loc=(0, 0, 0), rot=(0, 0, 0), scale=1):
        s = Matrix.Diagonal((*(scale if hasattr(scale, '__len__') else (scale,) * 3), 1))
        self.stack.append(self.stack[-1] @ Matrix.Translation(loc) @ rotm(rot) @ s); return self
    def pop(self): self.stack.pop(); return self
    def tex(self, color): return TEX[self.mat or _MAT.get(color, 'plain')]

    def _add(self, bm, m, color, glow=0, vary=.05, facecol=None, uv=None, mat=None, smooth=True):
        m = self.stack[-1] @ m; base = len(self.v); bm.verts.ensure_lookup_table(); bm.verts.index_update(); bm.normal_update(); flip = m.determinant() < 0
        for v in bm.verts: self.v.append(m @ v.co)
        k = 1 + self.rng.uniform(-vary, vary); ou, ov = self.rng.random(), self.rng.random()
        for f in bm.faces:
            cn = (facecol(f) if facecol else None) or color; col = tuple(min(1, max(0, c * k)) for c in srgb(cn)); t = TEX[mat] if mat else self.tex(cn); n = f.normal; uvs = []
            for v in f.verts:
                p = v.co
                if uv: q = uv(p, n)
                elif abs(n.z) > .6: q = (p.x, p.y)
                elif abs(n.x) > abs(n.y): q = (p.y, p.z)
                else: q = (p.x, p.z)
                if len(q) > 2: t = TEX[q[2]] if cn == 'woodend' or q[2] != 'end' else t; q = q[:2]
                else: q = (q[0] + ou, q[1] + ov)
                uvs.append(q)
            idx = tuple(base + v.index for v in f.verts)
            self.f.append((idx[::-1] if flip else idx, col, glow, self.bone, t, uvs[::-1] if flip else uvs, smooth, self.coat(cn)))
        bm.free()

    def box(self, size, loc=(0, 0, 0), color='wood', rot=(0, 0, 0), bevel=0.0, glow=0, taper=None, vary=.05, facecol=None, mat=None):
        """size full extents, loc = centre. taper=(tx,ty) scales the top. Edges are always eased."""
        bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); mn = min(size)
        for v in bm.verts:
            if taper and v.co.z > 0: v.co.x *= taper[0]; v.co.y *= taper[1]
            v.co.x *= size[0]; v.co.y *= size[1]; v.co.z *= size[2]
        bv = bevel * 1.15 if bevel else (min(mn * .16, .022) if mn > .03 else 0)
        if bv: bmesh.ops.bevel(bm, geom=bm.edges[:], offset=min(bv, mn * .46), segments=3 if bevel >= .03 else 2 if bevel or mn > .12 else 1, affect='EDGES', profile=.5)
        g = max(range(3), key=lambda i: size[i])  # grain follows the longest side
        def uv(p, n):
            a = max(range(3), key=lambda i: abs(n[i])); o = [i for i in range(3) if i != a]
            if g in o: o.remove(g); return (p[o[0]] + (a * .37), p[g])
            return (p[o[0]], p[o[1]])
        self._add(bm, Matrix.Translation(loc) @ rotm(rot), color, glow, vary, facecol, uv, mat); return self

    def _tube(self, r1, r2, h, seg, m, color, glow, vary, cap, jitter=0, facecol=None, rough=0, mat=None):
        bm = bmesh.new(); n = seg_up(seg, max(r1, r2)); big = max(r1, r2); L = max(1, min(4, round(h / .8))) if rough else 1
        s0 = self.rng.random() * 50; rings = []
        for j in range(L + 1):
            t = j / L; r = r1 + (r2 - r1) * t; ring = []
            if r < 1e-3: rings.append([bm.verts.new((0, 0, h * t))]); continue
            for i in range(n):
                a = 2 * math.pi * i / n; k = 1 + (rough * noise.noise((math.cos(a) * 1.3 + s0, math.sin(a) * 1.3, h * t * 1.9)) if rough else 0); x, y = math.cos(a) * r * k, math.sin(a) * r * k
                if jitter: x += self.rng.uniform(-jitter, jitter) * .7; y += self.rng.uniform(-jitter, jitter) * .7
                ring.append(bm.verts.new((x, y, h * t)))
            rings.append(ring)
        U = {}
        circ = 2 * math.pi * big; rep = max(1, round(circ)) if circ > .7 else circ
        for A, B, j in zip(rings, rings[1:], range(L)):
            for i in range(n):
                q = (i + 1) % n; u0, u1, v0, v1 = rep * i / n, rep * (i + 1) / n, h * j / L, h * (j + 1) / L
                if len(A) == 1 and len(B) == 1: continue
                if len(B) == 1: f = bm.faces.new((A[i], A[q], B[0])); U[f] = [(u0, v0), (u1, v0), ((u0 + u1) / 2, v1)]
                elif len(A) == 1: f = bm.faces.new((A[0], B[q], B[i])); U[f] = [((u0 + u1) / 2, v0), (u1, v1), (u0, v1)]
                else: f = bm.faces.new((A[i], A[q], B[q], B[i])); U[f] = [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]
        # rounded cap edges
        for ring, z, up in ((rings[0], 0, -1), (rings[-1], h, 1)):
            if len(ring) < 3 or not self.caps: continue
            r = r1 if up < 0 else r2; e = min(.02, r * .16, h * .3)
            inner = [bm.verts.new((v.co.x * (1 - e / r), v.co.y * (1 - e / r), z + up * e * .55)) for v in ring] if r > .035 else ring
            if inner is not ring:
                for i in range(n):
                    q = (i + 1) % n; f = bm.faces.new((ring[i], ring[q], inner[q], inner[i]) if up > 0 else (ring[q], ring[i], inner[i], inner[q])); U[f] = [(rep * i / n, z)] * 4
            f = bm.faces.new(inner if up > 0 else inner[::-1]); U[f] = 'cap'; 
        bm.normal_update(); bm.faces.ensure_lookup_table(); ou, ov = self.rng.random(), self.rng.random(); base = len(self.v); M = self.stack[-1] @ m; bm.verts.index_update(); flip = M.determinant() < 0
        for v in bm.verts: self.v.append(M @ v.co)
        k = 1 + self.rng.uniform(-vary, vary)
        for f in bm.faces:
            u = U[f]; iscap = u == 'cap'; cn = (facecol(f) if facecol else None) or (cap if cap and (iscap or abs(f.normal.z) > .8 and len(rings) > 1 and r1 > .035 and u != 'cap' and len(set(u)) == 1) else color)
            if iscap: uvs = [(v.co.x / (2.1 * max(r1, r2)) + .5, v.co.y / (2.1 * max(r1, r2)) + .5) if cn == 'woodend' else (v.co.x + ou, v.co.y + ov) for v in f.verts]
            else: uvs = [(a + ou, b + ov) for a, b in u]
            t = TEX['end'] if iscap and cn == 'woodend' else TEX[mat] if mat else self.tex(cn); idx = tuple(base + v.index for v in f.verts); col = tuple(min(1, max(0, c * k)) for c in srgb(cn))
            self.f.append((idx[::-1] if flip else idx, col, glow, self.bone, t, uvs[::-1] if flip else uvs, True, self.coat(cn)))
        bm.free()

    def cyl(self, r1, r2, h, loc=(0, 0, 0), color='wood', rot=(0, 0, 0), seg=8, glow=0, cap=None, vary=.05, jitter=0, facecol=None, mat=None):
        """loc = base centre, grows +Z."""
        self._tube(r1, r2, h, seg, Matrix.Translation(loc) @ rotm(rot), color, glow, vary, cap, jitter, facecol, .05 if self.tex(color) == TEX['bark'] and r1 > .08 else 0, mat); return self
    def rod(self, a, b, r=.04, color='wood', r2=None, seg=6, cap=None, glow=0, vary=.05, rough=None, mat=None):
        a, b = Vector(a), Vector(b); d = b - a; q = d.to_track_quat('Z', 'Y').to_matrix().to_4x4()
        self._tube(r, r if r2 is None else r2, d.length, seg, Matrix.Translation(a) @ q, color, glow, vary, cap, 0, None, rough if rough is not None else (.07 if r > .075 and color in ('bark', 'bark2', 'barkpine', 'birch', 'wood', 'wood2', 'wooddark', 'dead', 'stone', 'stone2') else 0), mat); return self
    def log(self, a, b, r=.12, color='wood2', seg=8): return self.rod(a, b, r, color, seg=seg, cap='woodend', vary=.07)

    def ico(self, r, loc=(0, 0, 0), color='stone', scale=(1, 1, 1), rot=(0, 0, 0), sub=1, jitter=0, glow=0, vary=.05, flat=None, facecol=None, mat=None):
        """flat = local z below which vertices are clamped. jitter = strength of rocky displacement."""
        bm = bmesh.new(); lv = (1 if r < .035 else 2 if r < .3 else 3) if not jitter else (2 if r < .32 else 3 if r < 1.6 else 4)
        if sub == 0: lv = 1 if r < .12 else 2
        bmesh.ops.create_icosphere(bm, subdivisions=lv, radius=1); s0 = self.rng.random() * 60; rocky = color.startswith(('stone', 'coal', 'ore', 'ice'))
        for v in bm.verts:
            if jitter:
                p = v.co * 1.15 + Vector((s0, s0 * .7, 0)); d = noise.noise(p) * 1.5 + noise.noise(p * 2.3) * .7 + noise.noise(p * 5) * .28
                if rocky: d = d * .8 - abs(noise.noise(p * 1.7 + Vector((9, 3, 1)))) * .9
                v.co *= 1 + d * jitter * 1.7
            v.co.x *= r * scale[0]; v.co.y *= r * scale[1]; v.co.z *= r * scale[2]
            if flat is not None: v.co.z = max(v.co.z, flat)
        self._add(bm, Matrix.Translation(loc) @ rotm(rot), color, glow, vary, facecol, None, mat); return self

    def poly(self, verts, faces, color='wood', glow=0, vary=.05, two=False, mat=None):
        bm = bmesh.new(); vs = [bm.verts.new(v) for v in verts]
        for f in faces: bm.faces.new([vs[i] for i in f])
        if two:
            bm.normal_update(); bm.faces.ensure_lookup_table(); nn = [Vector() for _ in verts]
            for f, bf in zip(faces, list(bm.faces)):
                for i in f: nn[i] += bf.normal
            vs2 = [bm.verts.new(Vector(v) - n.normalized() * .025) for v, n in zip(verts, nn)]
            for f in faces: bm.faces.new([vs2[i] for i in f[::-1]])
        self._add(bm, Matrix.Identity(4), color, glow, vary, mat=mat); return self

    def extrude(self, pts, depth, loc=(0, 0, 0), color='wood', rot=(0, 0, 0), vary=.05, glow=0, mat=None, bevel=None):
        """pts: CCW outline in XZ plane, extruded along Y centred, edges eased."""
        n = len(pts); d = depth / 2; bm = bmesh.new()
        a = [bm.verts.new((x, -d, z)) for x, z in pts]; b = [bm.verts.new((x, d, z)) for x, z in pts]; fa = bm.faces.new(a); fb = bm.faces.new(b[::-1])
        for i in range(n): bm.faces.new((a[(i + 1) % n], a[i], b[i], b[(i + 1) % n]))
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); bv = min(depth * .28, .014) if bevel is None else bevel
        if bv > .0015: bmesh.ops.bevel(bm, geom=list(set(fa.edges[:] + fb.edges[:])), offset=bv, segments=2 if depth > .05 else 1, affect='EDGES', profile=.5, clamp_overlap=True)
        self._add(bm, Matrix.Translation(loc) @ rotm(rot), color, glow, vary, mat=mat); return self

    def raw(self, verts, faces, cols, texs, uvs, weights=None, normals=None, glow=0, paint=None):
        """pre-built surface (sculpted bodies, foliage). cols/texs per face, weights {vert: {bone: w}}"""
        base = len(self.v); M = self.stack[-1]
        for v in verts: self.v.append(M @ Vector(v))
        for k, (f, c, t, u) in enumerate(zip(faces, cols, texs, uvs)): self.f.append((tuple(base + i for i in f), c, glow, self.bone, t, u, True) + ((paint[k],) if paint else ()))
        if weights:
            for i, w in weights.items(): self.w[base + i] = w
        if normals is not None:
            for i, n in enumerate(normals): self.vn[base + i] = Vector(n)
        return self

    # -- foliage: a second mesh drawn with the alpha atlas
    @property
    def F(self):
        if not getattr(self, '_F', None): self._F = Model(self.name + '_f'); self._F.stack = self.stack
        return self._F
    def card(self, cell, base, d, L, up=(0, 0, 1), W=.62, droop=.12, fold=.12, shade=(.45, 1), rows=3, nrm=None, puff=.55, crop=.19):
        """a drooping, folded sprig growing from base along d. The distant version keeps every other one, a little larger and flat"""
        if self.lod:
            self.nc += 1
            if self.nc % 2: return self
            L *= 1.34; W *= 1.1; rows = 1
        F = self.F; base, d, up = Vector(base), Vector(d).normalized(), Vector(up); s = d.cross(up).normalized(); u = s.cross(d).normalized(); V = []; UV = []; N = []; C_ = []; cx, cy = cell % 4, 1 - cell // 4; c0 = nrm if nrm is not None else Vector((0, 0, base.z - L * .4))
        for j in range(rows + 1):
            t = j / rows
            for i in (-1, 0, 1):
                p = base + d * L * t - Vector((0, 0, 1)) * droop * L * t * t + s * i * L * W / 2 - u * abs(i) * fold * L * W; V.append(p); UV.append(((cx + .5 + i * (.5 - crop)) / 4, (cy + .004 + t * .99) / 2)); q = (p - Vector(c0)); q = q.normalized() if q.length > 1e-5 else Vector((0, 0, 1)); N.append((q * puff + u * (1 - puff)).normalized()); C_.append(shade[0] + (shade[1] - shade[0]) * t)
        f = []; fu = []; fc = []
        for j in range(rows):
            for i in range(2): a = j * 3 + i; q = (a, a + 1, a + 4, a + 3); f.append(q); fu.append([UV[k] for k in q]); fc.append([C_[k] for k in q])
        k = F.rng.uniform(.9, 1.08); base_i = len(F.v); M = self.stack[-1]
        for v, n in zip(V, N): F.v.append(M @ v); F.vn[len(F.v) - 1] = (M.to_3x3() @ n).normalized()
        for q, uu, cc in zip(f, fu, fc): F.f.append((tuple(base_i + x for x in q), None, 0, self.bone, 31, uu, [min(1, c * k) for c in cc]))
        return self

    def bounds(self):
        lo = Vector((min(v[i] for v in self.v) for i in range(3))); hi = Vector((max(v[i] for v in self.v) for i in range(3))); return lo, hi

    def build(self, ao=.6, ao_dist=.9, ground=True, mat=None):
        me = bpy.data.meshes.new(self.name); me.from_pydata([v[:] for v in self.v], [], [f[0] for f in self.f]); me.update(); verts = list(self.v); polys = [f[0] for f in self.f]
        # area-weighted normals, split at hard edges: flat faces stay flat, bevels catch the light
        fn = [p.normal.copy() for p in me.polygons]; ar = [p.area for p in me.polygons]; vf = [[] for _ in self.v]; cosh = math.cos(math.radians(self.hard))
        for i, f in enumerate(self.f):
            for v in f[0]: vf[v].append(i)
        nors = []; cache = {}
        for i, f in enumerate(self.f):
            for v in f[0]:
                if v in self.vn: nors.append(self.vn[v]); continue
                n = Vector()
                for j in vf[v]:
                    if fn[j].dot(fn[i]) > cosh: n += fn[j] * ar[j]
                nors.append(n.normalized() if n.length > 1e-12 else fn[i])
        if ground:
            b = len(verts); z = min(v.z for v in self.v) - .002; verts += [Vector((-9, -9, z)), Vector((9, -9, z)), Vector((9, 9, z)), Vector((-9, 9, z))]; polys = polys + [(b, b + 1, b + 2, b + 3)]
        tree = BVHTree.FromPolygons(verts, polys) if ao else None; dirs = []; g = math.pi * (3 - math.sqrt(5)); ND = 22
        for i in range(ND): z = (i + .5) / ND; r = math.sqrt(1 - z * z); dirs.append(Vector((math.cos(g * i) * r, math.sin(g * i) * r, z)))
        ca = me.color_attributes.new('Color', 'FLOAT_COLOR', 'CORNER'); u0 = me.uv_layers.new(name='UVMap'); u1 = me.uv_layers.new(name='Layer'); li = 0; cc = []; a0 = []; a1 = []
        for i, f in enumerate(self.f):
            idx, col, glow, _b, tx, uvs, _s, *pm = f; cen = me.polygons[i].center
            for c, v in enumerate(idx):
                k = 1.0
                if tree and not glow:
                    n = nors[li]; key = (v, round(n.x, 1), round(n.y, 1), round(n.z, 1)); k = cache.get(key)
                    if k is None:
                        q = n.to_track_quat('Z', 'Y'); o = self.v[v].lerp(cen, .1) + n * .014; occ = 0
                        for d in dirs:
                            h = tree.ray_cast(o, q @ d, ao_dist)
                            if h[0] is not None: occ += 1 - (h[3] / ao_dist) * .7
                        k = cache[key] = 1 - ao * occ / ND
                p = self.v[v]; m = 1 + .05 * noise.noise(p * 2.1) if not glow else 1
                if col is None: x = _s[c]; cc.extend([x, x, x, 1.0]); a0.extend(uvs[c]); a1.extend(((31 + .5) / 32, .5)); li += 1; continue
                cc.extend([(min(1, x * m) / 12.92 if x * m <= .04045 else ((min(1, x * m) + .055) / 1.055) ** 2.4) * (k ** 1.6) for x in col] + [1 - glow]); a0.extend(uvs[c]); a1.extend(((tx + .5) / 32, pm[0] if pm else .5)); li += 1
        ca.data.foreach_set('color', cc); u0.data.foreach_set('uv', a0); u1.data.foreach_set('uv', a1); me.color_attributes.active_color = ca
        me.polygons.foreach_set('use_smooth', [True] * len(me.polygons)); me.normals_split_custom_set([n[:] for n in nors])
        if PREVIEW:
            used = sorted({f[4] for f in self.f}); slot = {t: i for i, t in enumerate(used)}
            for t in used: me.materials.append(preview(t))
            me.polygons.foreach_set('material_index', [slot[f[4]] for f in self.f])
        else: me.materials.append(mat or material())
        ob = bpy.data.objects.new(self.name, me); bpy.context.scene.collection.objects.link(ob); ob['tris'] = sum(len(f[0]) - 2 for f in self.f); return ob

_mat = None
PREVIEW = False  # contact sheets and icons: one Blender material per tile so textures show
_prev = {}
def preview(t):
    if t in _prev:
        try: _prev[t].name; return _prev[t]
        except ReferenceError: pass
    if t == 31:
        m = bpy.data.materials.new('cards'); m.use_nodes = True; nt = m.node_tree; bs = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'); p = os.path.join(os.environ.get('ASSET_OUT', '/tmp/mk/raw'), 'foliage.webp'); ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = bpy.data.images.load(p); a = nt.nodes.new('ShaderNodeVertexColor'); a.layer_name = 'Color'; mx = nt.nodes.new('ShaderNodeVectorMath'); mx.operation = 'MULTIPLY'; uv = nt.nodes.new('ShaderNodeUVMap'); uv.uv_map = 'UVMap'
        nt.links.new(uv.outputs[0], ti.inputs[0]); nt.links.new(ti.outputs[0], mx.inputs[0]); nt.links.new(a.outputs['Color'], mx.inputs[1]); nt.links.new(mx.outputs[0], bs.inputs['Base Color']); nt.links.new(ti.outputs[1], bs.inputs['Alpha']); bs.inputs['Roughness'].default_value = .8; _prev[t] = m; return m
    import numpy as np, textures
    N = textures.N; T = textures.T[LAYERS[t]]
    def img(a, n, srgb=False):
        im = bpy.data.images.new(n, N, N, float_buffer=True); px = np.ones((N, N, 4), np.float32); px[..., :3] = np.flipud(a)[..., None]; im.colorspace_settings.name = 'Non-Color'; im.pixels.foreach_set(px.ravel()); im.pack(); return im
    m = bpy.data.materials.new(LAYERS[t]); m.use_nodes = True; nt = m.node_tree; L = nt.links; bs = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    bs.inputs['Roughness'].default_value = {'metal': .38, 'ice': .2, 'snow': .7, 'skin': .55, 'leather': .55}.get(LAYERS[t], .82); bs.inputs['Metallic'].default_value = .75 if LAYERS[t] == 'metal' else 0
    a = nt.nodes.new('ShaderNodeVertexColor'); a.layer_name = 'Color'; uv = nt.nodes.new('ShaderNodeUVMap'); uv.uv_map = 'UVMap'
    ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = img(np.clip(T[0], 0, 1), 'a'); L.new(uv.outputs[0], ti.inputs[0]); mul = nt.nodes.new('ShaderNodeVectorMath'); mul.operation = 'SCALE'; mul.inputs[3].default_value = 2; L.new(ti.outputs[0], mul.inputs[0]); mx = nt.nodes.new('ShaderNodeVectorMath'); mx.operation = 'MULTIPLY'; L.new(a.outputs['Color'], mx.inputs[0]); L.new(mul.outputs[0], mx.inputs[1]); out = mx.outputs[0]
    if len(T) > 2:
        tm = nt.nodes.new('ShaderNodeTexImage'); tm.image = img(T[2].astype(np.float32), 'm'); tm.interpolation = 'Closest'; L.new(uv.outputs[0], tm.inputs[0]); mi = nt.nodes.new('ShaderNodeMix'); mi.data_type = 'RGBA'; L.new(tm.outputs[0], mi.inputs[0]); L.new(out, mi.inputs[6]); mi.inputs[7].default_value = (.8, .77, .7, 1); out = mi.outputs[2]
    L.new(out, bs.inputs['Base Color']); th = nt.nodes.new('ShaderNodeTexImage'); th.image = img(np.clip(T[1], 0, 1), 'h'); L.new(uv.outputs[0], th.inputs[0]); bu = nt.nodes.new('ShaderNodeBump'); bu.inputs['Strength'].default_value = .5; bu.inputs['Distance'].default_value = .012; L.new(th.outputs[0], bu.inputs['Height']); L.new(bu.outputs[0], bs.inputs['Normal'])
    inv = nt.nodes.new('ShaderNodeMath'); inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1.0; L.new(a.outputs['Alpha'], inv.inputs[1]); L.new(inv.outputs[0], bs.inputs['Emission Strength']); L.new(a.outputs['Color'], bs.inputs['Emission Color']); _prev[t] = m; return m
def material():
    global _mat
    try:
        if _mat and _mat.name: return _mat
    except ReferenceError: pass
    m = bpy.data.materials.new('vc'); m.use_nodes = True; nt = m.node_tree; bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'); a = nt.nodes.new('ShaderNodeVertexColor'); a.layer_name = 'Color'; nt.links.new(a.outputs['Color'], bsdf.inputs['Base Color']); _mat = m; return m

REG = {}
LOGS_ = ('wood', 'wood2', 'wood3', 'wooddark', 'plank'); W_ = ('wood', 'wood2', 'wood3', 'plank'); RED = ('red', 'red2')
PAINT = {**{k: (LOGS_, RED) for k in ('wall', 'wall_cut', 'wall_door', 'wall_door_cut', 'wall_arch', 'fence', 'stairs', 'railing', 'post')}, 'wall_window': (LOGS_, ('white',)), 'wall_glass': (LOGS_, ('white',)), 'wall_stone': (('stone', 'stone2', 'stone3'), ()), 'door': ((), RED), 'floor': (W_, ()), 'loft': (W_, ()), 'floor_plank': (W_, ()),
         **{k: (LOGS_, ()) for k in ('gable_slope', 'gable_ridge', 'gable_fill', 'up_panel', 'up_panel_d', 'up_panel_w', 'table', 'bookshelf', 'barrel', 'shelf', 'spinningwheel', 'storecrate', 'bigcrate', 'foodbox', 'loom', 'stool', 'longtable', 'desk', 'nightstand', 'dresser', 'kitchen', 'washstand', 'clock', 'coathooks', 'runeboard', 'doghouse', 'mirror', 'bunkbed')}, 'bargeboard': ((), RED), 'chair': (('blue',), ()), 'rockingchair': (('blue',), ()), 'cupboard': (('blue', 'navy'), RED), 'wardrobe': (('green',), ()), 'chest': (('blue',), ()), 'bed': (('red',), ()), 'doublebed': (('blue',), ()), 'rug': (('red2',), ()), 'rug_round': (('red', 'red2'), ()), 'rug_long': (('navy',), ()), 'banner': (('navy',), ()), 'skirack': (RED, ()), 'armchair': (('green',), ()), 'sofa': (('red',), ()), 'plant': (('red',), ()), 'tapestry': (('red2',), ()), 'curtain': (('red', 'red2'), ()), 'shieldwall': (('red',), ()), 'flagpole': (('red',), ())}
def model(fn):
    REG[fn.__name__] = fn
    return fn

LODS = False  # set while exporting: also make the light crowns used at a distance
def make(name):
    m = Model(name); m.pt, m.pt2 = PAINT.get(name, ((), ())); kw = REG[name](m) or {}
    if not m.v: m.rod((0, 0, 0), (0, 0, .05), .004, 'leather2', seg=3)
    ob = m.build(**kw); F = getattr(m, '_F', None)
    if F:
        f = F.build(ao=0, ground=False); f.parent = ob; ob['tris'] += f['tris']
        if LODS and f['tris'] > 200: g = Model(name); g.lod = 1; REG[name](g); G = g._F; G.name = name + '_g'; h = G.build(ao=0, ground=False); h.parent = ob
    return ob
def family(ob): return [ob] + list(ob.children)

def reset():
    global _mat
    bpy.ops.wm.read_factory_settings(use_empty=True); _mat = None; _prev.clear()

def export(path, objs, anim=False):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=path, export_format='GLB', use_selection=True, export_normals=True,
        export_texcoords=True, export_vertex_color='ACTIVE', export_all_vertex_colors=False, export_materials='EXPORT',
        export_animations=anim, export_yup=True, **(dict(export_animation_mode='ACTIONS', export_force_sampling=True,
        export_optimize_animation_size=True, export_frame_range=False, export_def_bones=False) if anim else {}))
