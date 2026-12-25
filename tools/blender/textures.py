"""Tileable greyscale material tiles made with numpy.
Rows: brightness (0.5 = neutral), height (normals are derived in the game), mask (blends to white).
1 tile = 1 m. Grain runs along V."""
import os, numpy as np
from scipy.ndimage import gaussian_filter as G
from scipy.spatial import cKDTree
N = 256
LAYERS = ['plain', 'bark', 'birch', 'wood', 'end', 'paint', 'stone', 'cliff', 'metal', 'leather', 'fur', 'knit', 'weave', 'moss', 'snow', 'straw', 'skin', 'leaf', 'selbu']
R = np.random.default_rng(5)
Y, X = np.mgrid[0:N, 0:N] / N
n01 = lambda a: (a - a.min()) / (np.ptp(a) + 1e-9)
def nz(sv, su=None, seed=None): # smooth periodic noise, 0..1, sigma in px along v and u
    r = np.random.default_rng(seed) if seed is not None else R; a = G(r.standard_normal((N, N)), (sv, su or sv), mode='wrap'); a = (a - a.mean()) / a.std(); return np.clip(a * .22 + .5, 0, 1)
def fb(s, o=4, an=1): return sum(nz(s * an / 2 ** i, s / 2 ** i) * .5 ** i for i in range(o)) / sum(.5 ** i for i in range(o))
def worley(n, sx=1, sy=1, k=2, seed=1):
    r = np.random.default_rng(seed); p = r.random((n, 2)) * (sx, sy); q = np.stack([(X * sx).ravel(), (Y * sy).ravel()], 1) % (sx, sy); d, i = cKDTree(p, boxsize=(sx, sy)).query(q, k=k); return d.reshape(N, N, k), i.reshape(N, N, k)
def warp(a, dx, dy): x = ((np.arange(N)[None] + dx) % N).astype(int); y = ((np.arange(N)[:, None] + dy) % N).astype(int); return a[y, x]
c = lambda a, b, v: np.clip((v - a) / (b - a), 0, 1)
sm = lambda a, b, v: (lambda t: t * t * (3 - 2 * t))(c(a, b, v))
T = {}
f = fb(18, 5); T['plain'] = (.5 + (f - .5) * .22, f * .3 + .35)
d, _ = worley(60, 2.6, 1, 2, 3); e = d[..., 1] - d[..., 0]; w = warp(e, (nz(20, 20) - .5) * 26, 0); h = sm(.0, .16, w) * .75 + fb(6, 4, 3) * .35; T['bark'] = (.24 + h * .36, n01(h))
b = fb(24, 4); marks = np.zeros((N, N)); 
for i in range(26): x0, y0, L, t = R.random() * N, R.random() * N, R.uniform(10, 46), R.uniform(.8, 2.4); dx = np.abs((np.arange(N) - x0 + N / 2) % N - N / 2)[None]; dy = np.abs((np.arange(N) - y0 + N / 2) % N - N / 2)[:, None]; marks = np.maximum(marks, np.clip(1.3 - (dx / L) ** 4 - (dy / t) ** 2, 0, 1))
T['birch'] = (.5 + (b - .5) * .2 - marks * .34, .6 - marks * .5 + (nz(1.2, 14) - .5) * .3)
g = nz(60, 5, 4); r = np.sin((g * 9 + nz(80, 14, 6) * 4) * 6.283) * .5 + .5; fine = nz(24, .8); w = r * .5 + fine * .5; T['wood'] = (.40 + w * .2 - (nz(30, 1.2) < .16) * .13, w * .55 + .2)
rr = np.hypot(X - .5, Y - .5) * 2; an = np.arctan2(Y - .5, X - .5); ring = np.sin((rr * 9 + (nz(26) - .5) * 1.1) * 6.283) * .5 + .5; crack = np.exp(-((((an * 3 / 6.283 + .13) % 1) - .5) * 3 / 6.283 * rr * 60) ** 2) * (rr > .25); T['end'] = (np.where(rr > .9, .30, .46 + ring * .1) - crack * .2 - sm(.85, .5, rr) * 0, .5 + ring * .2 - crack * .5)
p = sm(.30, .36, nz(9, 5) * .5 + nz(40, 2) * .5); T['paint'] = (.46 + (nz(34, 1.6) - .5) * .16 + p * .03, .45 + p * .18 + (nz(30, 1.1) - .5) * .4)
d, i = worley(46, 1, 1, 2, 8); s = fb(30, 6); e = d[..., 1] - d[..., 0]; T['stone'] = (.42 + s * .2 - np.exp(-(e * 60) ** 2) * .0 + (fb(3, 3) - .5) * .12, s * .7 + fb(4, 3) * .3)
st = nz(6, 70); s = fb(26, 6); d, _ = worley(20, 1, 1.6, 2, 4); e = np.exp(-((d[..., 1] - d[..., 0]) * 26) ** 2); T['cliff'] = (.36 + s * .2 + st * .1 - e * .16, s * .55 + st * .3 - e * .45)
d, i = worley(130, 1, 1, 1, 9); ham = d[..., 0]; T['metal'] = (.42 + fb(20, 5) * .18 + (nz(1, 20) - .5) * .06, n01(ham) * .5 + fb(10, 3) * .2)
d, _ = worley(420, 1, 1, 2, 11); e = d[..., 1] - d[..., 0]; T['leather'] = (.42 + fb(26, 5) * .18 - np.exp(-(e * 120) ** 2) * .06, sm(0, .03, e) * .6 + fb(20, 3) * .3)
st = nz(13, 1.1); cl = nz(20, 7); T['fur'] = (.3 + st * .26 + cl * .18, st * .7 + cl * .4)
# knit: rows of V stitches
kn = 24; u = (X * kn) % 1; v = (Y * kn * 1.0 + np.abs(u - .5) * .9) % 1; stitch = np.sqrt(np.clip(1 - ((u - .5 - np.sign(u - .5) * .25) / .25) ** 2, 0, 1)) * np.sqrt(np.clip(1 - ((v - .5) / .5) ** 2, 0, 1)); T['knit'] = (.36 + stitch * .18 + (fb(16, 3) - .5) * .1, stitch * .9)
wv = 36; a = np.abs(np.sin(X * wv * 3.1416)); bb = np.abs(np.sin(Y * wv * 3.1416)); over = ((np.floor(X * wv) + np.floor(Y * wv)) % 2) > 0; h = np.where(over, a * (.6 + .4 * bb), bb * (.6 + .4 * a)); T['weave'] = (.4 + h * .14 + (fb(14, 4) - .5) * .12, h * .8)
d, _ = worley(260, 1, 1, 1, 13); m = np.clip(1 - d[..., 0] * 13, 0, 1); T['moss'] = (.27 + m * .24 + fb(22, 5) * .16, m * .7 + fb(5, 3) * .3)
s = fb(34, 5); T['snow'] = (.47 + s * .06, s * .6 + nz(2) * .16)
st = nz(28, 1.5); T['straw'] = (.3 + st * .4, st)
T['skin'] = (.48 + fb(20, 4) * .05, .45 + nz(2) * .1)
d, i = worley(330, 1, 1.0, 1, 17); m = np.clip(1 - d[..., 0] * 15, 0, 1); T['leaf'] = (.24 + m * .3 + (i[..., 0] % 7) / 7 * .1, m)
# selburose: knit plus a white star mask, 4 stars per metre
star = ["......xx......", ".....xxxx.....", "x...xxxxxx...x", "xx..xxxxxx..xx", "xxx..xxxx..xxx", "xxxx..xx..xxxx", ".xxxx....xxxx.", ".xxxx....xxxx.", "xxxx..xx..xxxx", "xxx..xxxx..xxx", "xx..xxxxxx..xx", "x...xxxxxx...x", ".....xxxx.....", "......xx......"]
M = np.array([[ch == 'x' for ch in r] for r in star]); K = 16; cell = np.zeros((K, K)); cell[1:15, 1:15] = M; mask = np.zeros((N, N)); q = 4; ci = ((X * q % 1) * K).astype(int); cj = ((Y * q % 1) * K).astype(int); mask = cell[cj, ci]
T['selbu'] = (*T['knit'], mask)
def build(out):
    from PIL import Image
    L = len(LAYERS); im = np.zeros((N * 3, N * L), np.float32)
    for k, n in enumerate(LAYERS):
        t = T[n]; im[:N, k * N:(k + 1) * N] = np.clip(t[0], 0, 1); im[N:2 * N, k * N:(k + 1) * N] = np.clip(t[1], 0, 1)
        if len(t) > 2: im[2 * N:, k * N:(k + 1) * N] = t[2]
    Image.fromarray((im * 255).astype(np.uint8)).save(f'{out}/materials.webp', quality=84, method=6); print('OK textures', os.path.getsize(f'{out}/materials.webp') // 1024, 'KB')
if __name__ == '__main__':
    import sys; build(sys.argv[1])
