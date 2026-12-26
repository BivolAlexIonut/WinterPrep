"""Poses worked out from where hands and feet should be, not from guessed angles.

World axes at rest: +Z up, people and animals face -Y, their left is +X. A pose is one turn per bone in
those axes, relative to the parent, plus a shift for the hips. Everything here is plain numpy."""
import math
import numpy as np
R_, D_ = math.radians, math.degrees

def V(*a): return np.array(a[0] if len(a) == 1 else a, float)
def unit(v): n = np.linalg.norm(v); return v / n if n > 1e-9 else v
def rx(a): c, s = math.cos(R_(a)), math.sin(R_(a)); return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
def ry(a): c, s = math.cos(R_(a)), math.sin(R_(a)); return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
def rz(a): c, s = math.cos(R_(a)), math.sin(R_(a)); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
def eul(e): return rz(e[2]) @ ry(e[1]) @ rx(e[0])
def axis(v, a):
    v = unit(V(v)); a = R_(a); K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]]); return np.eye(3) + math.sin(a) * K + (1 - math.cos(a)) * K @ K
def frame(d, h):
    """right-handed axes with the first along d and the second as near h as it can be"""
    d = unit(d); h = unit(h - d * (d @ h)); return np.stack([d, h, np.cross(d, h)], 1)
def quat(m):
    t = np.trace(m)
    if t > 0: s = math.sqrt(t + 1) * 2; q = (s / 4, (m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s)
    else:
        i = int(np.argmax(np.diag(m))); j, k = (i + 1) % 3, (i + 2) % 3; s = math.sqrt(max(1e-12, 1 + m[i, i] - m[j, j] - m[k, k])) * 2; o = [0, 0, 0]; o[i] = s / 4; o[j] = (m[j, i] + m[i, j]) / s; o[k] = (m[k, i] + m[i, k]) / s; q = ((m[k, j] - m[j, k]) / s, *o)
    q = np.array(q); return q / np.linalg.norm(q)
def mat(q): w, x, y, z = q; return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
def slerp(a, b, t):
    d = float(a @ b)
    if d < 0: b, d = -b, -d
    if d > .9995: q = a + (b - a) * t
    else: th = math.acos(min(1, d)); q = (math.sin((1 - t) * th) * a + math.sin(t * th) * b) / math.sin(th)
    return q / np.linalg.norm(q)
def ease(t): t = min(1, max(0, t)); return t * t * (3 - 2 * t)
def mix(a, b, t): return a + (b - a) * t

class Body:
    """joints: {name: (parent, (x, y, z))}. Turn by turn: set() what you know, then reach() with arms and legs."""
    def __init__(self, J): self.J = {k: (p, V(h)) for k, (p, h) in J.items()}; self.reset()
    def reset(self): self.L = {k: np.eye(3) for k in self.J}; self.T = {}; self.dirty(); return self
    def dirty(self): self._g = {}
    def set(self, k, e): self.L[k] = e if isinstance(e, np.ndarray) and e.shape == (3, 3) else eul(e); self.dirty(); return self
    def shift(self, k, d): self.T[k] = V(d); self.dirty(); return self
    def g(self, k):
        """global turn and place of a joint"""
        if k in self._g: return self._g[k]
        p, h = self.J[k]
        if p is None: r, o = self.L[k], h + self.T.get(k, 0)
        else: pr, po = self.g(p); r = pr @ self.L[k]; o = po + pr @ (h - self.J[p][1] + self.T.get(k, 0))
        self._g[k] = (r, o); return self._g[k]
    def turn(self, k, G):
        """give a bone a turn in the world"""
        p = self.J[k][0]; self.set(k, (self.g(p)[0].T if p else np.eye(3)) @ G); return self
    def reach(self, a, b, c, to, pole, bend=-1, hinge=(1, 0, 0)):
        """two bones a, b carry the joint c to a point; pole says where the middle joint goes. Returns how far it fell short"""
        _, s = self.g(a); r0a, r0b = self.J[b][1] - self.J[a][1], self.J[c][1] - self.J[b][1]; la, lb = np.linalg.norm(r0a), np.linalg.norm(r0b); to = V(to); d = to - s; L = np.linalg.norm(d); l = min(max(L, abs(la - lb) + 1e-3), (la + lb) * .9995); u = unit(d); x = (la * la - lb * lb + l * l) / (2 * l); y = math.sqrt(max(0, la * la - x * x)); p = V(pole); p = unit(p - u * (p @ u)); e = s + u * x + p * y; t = s + u * l
        f, g = unit(e - s), unit(t - e); h = np.cross(g, f) * -bend; h = unit(h) if np.linalg.norm(h) > 1e-4 else unit(np.cross(p, u) * bend); H = V(hinge)
        self.turn(a, frame(f, h) @ frame(r0a, H).T); self.turn(b, frame(g, h) @ frame(r0b, H).T); return L - l
    def pose(self): return {k: quat(m) for k, m in self.L.items()}, {k: v.copy() for k, v in self.T.items()}

def blend(A, B, t): return {k: slerp(A[0][k], B[0][k], t) for k in A[0]}, {k: mix(A[1].get(k, np.zeros(3)), B[1].get(k, np.zeros(3)), t) for k in {*A[1], *B[1]}}
def keys(ks, how=ease):
    """[(time, pose or function making one), ...] -> pose at any time; an optional third entry shapes the way there"""
    ks = [(k[0], k[1] if isinstance(k[1], tuple) else k[1](), k[2] if len(k) > 2 else how) for k in ks]
    def f(t):
        for (t0, a, _), (t1, b, h) in zip(ks, ks[1:]):
            if t <= t1 + 1e-6: return blend(a, b, h((t - t0) / max(1e-6, t1 - t0)))
        return ks[-1][1]
    return f
fast = lambda t: 1 - (1 - min(1, max(0, t))) ** 2.4
slow = lambda t: min(1, max(0, t)) ** 2.2
