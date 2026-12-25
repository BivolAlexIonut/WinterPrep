"""Organic bodies: blended signed-distance volumes -> marching cubes -> decimated skin with
colours, material tiles and soft bone weights taken from the nearest volumes."""
import numpy as np
from skimage.measure import marching_cubes
from lib import *

def _noise3(p, f, seed=0):
    q = p * f + seed * 7.31; s = np.sin
    return (s(q[:, 0] * 2.1 + s(q[:, 1] * 1.7 + 1.3) * 1.4) + s(q[:, 1] * 2.3 + s(q[:, 2] * 1.9 + .7) * 1.4) + s(q[:, 2] * 2.0 + s(q[:, 0] * 2.2 + 2.1) * 1.4)) / 3
class Sculpt:
    def __init__(self, k=.04): self.P = []; self.k = k; self.bone = 'root'; self.mat = None
    def _add(self, kind, prm, r, color, bone, k, mat, rough, sub, ts, freq): self.P.append(dict(kind=kind, prm=prm, r=r, c=srgb(color), cn=color, b=bone or self.bone, k=self.k if k is None else k, t=TEX[mat or self.mat or _MAT.get(color, 'plain')], rough=rough, sub=sub, ts=ts, fr=freq)); return self
    def cap(self, a, b, ra, rb=None, color='skin', bone=None, k=None, mat=None, rough=0, sub=False, ts=1.5, freq=9): return self._add('cap', (np.array(a, float), np.array(b, float)), (ra, ra if rb is None else rb), color, bone, k, mat, rough, sub, ts, freq)
    def ell(self, c, r, color='skin', bone=None, rot=(0, 0, 0), k=None, mat=None, rough=0, sub=False, ts=1.5, freq=9): return self._add('ell', (np.array(c, float), np.array(rotm(rot).to_3x3())), np.array(r if hasattr(r, '__len__') else (r,) * 3, float), color, bone, k, mat, rough, sub, ts, freq)
    def box(self, c, s, color='wood', bone=None, rot=(0, 0, 0), e=.03, k=None, mat=None, rough=0, sub=False, ts=1.5, freq=9): return self._add('box', (np.array(c, float), np.array(rotm(rot).to_3x3()), e), np.array(s, float) / 2, color, bone, k, mat, rough, sub, ts, freq)
    def d1(self, q, p):
        if q['kind'] == 'cap':
            a, b = q['prm']; ab = b - a; t = np.clip(((p - a) @ ab) / (ab @ ab + 1e-9), 0, 1); d = np.linalg.norm(p - a - t[:, None] * ab, axis=1) - (q['r'][0] + (q['r'][1] - q['r'][0]) * t)
        elif q['kind'] == 'ell':
            c, R = q['prm']; l = (p - c) @ R; r = q['r']; k0 = np.linalg.norm(l / r, axis=1); k1 = np.linalg.norm(l / (r * r), axis=1); d = np.where(k1 > 1e-6, k0 * (k0 - 1) / np.maximum(k1, 1e-6), -r.min())
        else:
            c, R, e = q['prm']; l = np.abs((p - c) @ R) - (q['r'] - e); d = np.linalg.norm(np.maximum(l, 0), axis=1) + np.minimum(l.max(1), 0) - e
        if q['rough']: d = d + q['rough'] * (_noise3(p, q['fr'], 1) + .5 * _noise3(p, q['fr'] * 2.3, 2))
        return d
    def field(self, p):
        d = np.full(len(p), 9.0)
        for q in self.P:
            e = self.d1(q, p); k = max(q['k'], 1e-4)
            if q['sub']: h = np.clip(.5 - .5 * (d + e) / k, 0, 1); d = d * (1 - h) - e * h + k * h * (1 - h)
            else: h = np.clip(.5 + .5 * (e - d) / k, 0, 1); d = e * (1 - h) + d * h - k * h * (1 - h)
        return d
    def bounds(self):
        lo, hi = np.full(3, 9.), np.full(3, -9.)
        for q in self.P:
            if q['sub']: continue
            if q['kind'] == 'cap': r = max(q['r']); a, b = q['prm']; lo = np.minimum(lo, np.minimum(a, b) - r); hi = np.maximum(hi, np.maximum(a, b) + r)
            else: R = np.abs(q['prm'][1]) @ q['r']; lo = np.minimum(lo, q['prm'][0] - R); hi = np.maximum(hi, q['prm'][0] + R)
        return lo - .05, hi + .05
    def into(self, m, tris=2500, cell=.017, soft=.03):
        lo, hi = self.bounds(); n = np.ceil((hi - lo) / cell).astype(int) + 1; g = np.stack(np.meshgrid(*[lo[i] + np.arange(n[i]) * cell for i in range(3)], indexing='ij'), -1).reshape(-1, 3).astype(np.float32)
        f = np.concatenate([self.field(g[i:i + 400000]) for i in range(0, len(g), 400000)]).reshape(n); v, fc, _, _ = marching_cubes(f, 0, spacing=(cell,) * 3); v = v + lo; fc = fc[:, ::-1]
        me = bpy.data.meshes.new('s'); me.from_pydata(v.tolist(), [], fc.tolist()); ob = bpy.data.objects.new('s', me); bpy.context.scene.collection.objects.link(ob); md = ob.modifiers.new('d', 'DECIMATE'); md.ratio = min(1, tris / max(1, len(fc))); dg = bpy.context.evaluated_depsgraph_get(); em = bpy.data.meshes.new_from_object(ob.evaluated_get(dg))
        V = np.array([x.co[:] for x in em.vertices]); F = [tuple(p.vertices) for p in em.polygons]; bpy.data.objects.remove(ob); bpy.data.meshes.remove(me); bpy.data.meshes.remove(em)
        e = .004; N = np.stack([self.field(V + np.eye(3)[i] * e) - self.field(V - np.eye(3)[i] * e) for i in range(3)], 1); N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9
        # winding: outward
        c = V[[f[0] for f in F[:200]]]; 
        def out(f): a, b, d = V[f[0]], V[f[1]], V[f[2]]; return np.dot(np.cross(b - a, d - a), N[f[0]]) > 0
        if sum(out(f) for f in F[:400]) < min(400, len(F)) / 2: F = [f[::-1] for f in F]
        Q = [q for q in self.P if not q['sub']]; D = np.stack([self.d1(q, V) for q in Q], 1); dm = D.min(1, keepdims=True); W = np.exp(-(D - dm) / soft); bones = sorted({q['b'] for q in Q}); BW = np.stack([W[:, [i for i, q in enumerate(Q) if q['b'] == b]].sum(1) for b in bones], 1); BW /= BW.sum(1, keepdims=True); weights = {}
        for i, w in enumerate(BW): o = np.argsort(-w)[:3]; s = sum(w[j] for j in o if w[j] > .04); weights[i] = {bones[j]: float(w[j] / s) for j in o if w[j] > .04}
        near = D.argmin(1); cols, texs, uvs, pts = [], [], [], []
        for f in F:
            o = [near[i] for i in f]; best = max(set(o), key=o.count); q = Q[best]; cols.append(q['c']); pts.append(m.coat(q['cn'])); texs.append(q['t']); n = N[list(f)].sum(0); a = int(np.argmax(np.abs(n))); s = q['ts']; uvs.append([((V[i][1], V[i][2]) if a == 0 else (V[i][0], V[i][2]) if a == 1 else (V[i][0], V[i][1])) for i in f]); uvs[-1] = [(x * s, y * s) for x, y in uvs[-1]]
        m.raw(V.tolist(), F, cols, texs, uvs, weights, N.tolist(), paint=pts); return m
from lib import _MAT
