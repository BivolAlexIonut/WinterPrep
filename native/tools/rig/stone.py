"""Stones as frost and ice leave them: broken along flat planes, edges worn round, a few cracks. Every rough stone of the game is made
here, also those that older models ask for: `Model.ico` with a rough stone colour comes to `rock` instead of a crumpled ball."""
import math, random
import numpy as np
import bpy, bmesh
from mathutils import Matrix, Vector, noise
from mathutils.kdtree import KDTree
import lib
from lib import Model, TEX, rotm, srgb, C
def body(seed, sub, scale, rough=1.0):
    R = np.random.default_rng(seed); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1); P = np.array([v.co for v in bm.verts]); k = 15
    n = R.standard_normal((k, 3)); n /= np.linalg.norm(n, axis=1)[:, None]; n[:, 2] = np.where(np.abs(n[:, 2]) < .25, n[:, 2] * .4, n[:, 2]); n /= np.linalg.norm(n, axis=1)[:, None]; d = R.uniform(.66, 1.0, k); d[0] = .74; n[0] = (.1 * R.standard_normal(), .1 * R.standard_normal(), 1); n[0] /= np.linalg.norm(n[0])
    q = np.maximum(P @ n.T, 1e-3) / d; r = (np.sum(q ** 11, 1) ** (-1 / 11)); r = np.minimum(r, 1.25); s0 = Vector(R.uniform(-40, 40, 3)); ax = Vector(R.standard_normal(3)).normalized(); r /= np.mean(r)
    for i, v in enumerate(bm.verts):
        p = v.co * float(r[i]); a = noise.noise(p * 1.3 + s0) * .055 + noise.noise(p * 3.1 + s0) * .034 + noise.noise(p * 7.0 + s0) * .017; t = (p.dot(ax) * 3.4 + noise.noise(p * 1.1 - s0) * 1.2) % 1; a += (.026 * t if t < .86 else .026 * (1 - t) / .14 * .86) - .012
        w = abs(noise.noise(p * 1.05 + s0 * 1.7)); a -= .075 * max(0, 1 - w / .045) * rough; v.co = p * (1 + a * rough); v.co.x *= scale[0]; v.co.y *= scale[1]; v.co.z *= scale[2]
    return bm
def rock(m, r, loc=(0, 0, 0), color='stone', scale=(1, 1, 1), rot=(0, 0, 0), flat=None, tris=None, mat='stone', vary=.07, rough=1.0):
    tris = tris or int(max(60, min(1500, 760 * r ** 1.15))); hi = body(m.rng.randrange(1 << 30), 5 if r > .45 else 4 if r > .14 else 3, [r * s for s in scale], rough); hi.normal_update()
    if flat is not None:
        for v in hi.verts: v.co.z = max(v.co.z, flat)
    me = bpy.data.meshes.new('t'); hi.to_mesh(me); tree = KDTree(len(hi.verts)); [tree.insert(v.co, v.index) for v in hi.verts]; tree.balance(); hi.verts.ensure_lookup_table(); N = [v.normal.copy() for v in hi.verts]; hi.free()
    ob = bpy.data.objects.new('t', me); bpy.context.scene.collection.objects.link(ob); mod = ob.modifiers.new('d', 'DECIMATE'); mod.ratio = min(1, tris / len(me.polygons)); lo = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(ob); bpy.data.meshes.remove(me)
    M = Matrix.Translation(loc) @ rotm(rot); M3 = M.to_3x3(); base = len(m.v); full = m.stack[-1] @ M; k = 1 + m.rng.uniform(-vary, vary); col = tuple(min(1, c * k) for c in srgb(color)); ou, ov = m.rng.random(), m.rng.random(); t = TEX[m.mat or mat]
    F, U = [], []
    for v in lo.vertices: m.v.append(full @ v.co); m.vn[len(m.v) - 1] = (full.to_3x3() @ N[tree.find(v.co)[1]]).normalized()
    for f in lo.polygons:
        n = f.normal; a = max(range(3), key=lambda i: abs(n[i])); u = [((lo.vertices[i].co[(a + 1) % 3]) + ou, lo.vertices[i].co[(a + 2) % 3] + ov) for i in f.vertices]; m.f.append((tuple(base + i for i in f.vertices), col, 0, m.bone, t, u, True))
    bpy.data.meshes.remove(lo); m.stones = True; return m
_ico = Model.ico
def ico(self, r, loc=(0, 0, 0), color='stone', scale=(1, 1, 1), rot=(0, 0, 0), sub=1, jitter=0, glow=0, vary=.05, flat=None, facecol=None, mat=None):
    stony = mat in ('stone', 'cliff') or (mat is None and self.mat is None and str(color).startswith(('stone', 'coal', 'ore')))
    if jitter and r >= .075 and stony and not glow and not facecol: return rock(self, r * (.98 if jitter < .1 else 1), loc, color, scale, rot, flat, mat='cliff' if color in ('coal',) else mat or 'stone', vary=vary, rough=.7 if jitter < .06 else 1)
    return _ico(self, r, loc, color, scale, rot, sub, jitter, glow, vary, flat, facecol, mat)
Model.ico = ico
