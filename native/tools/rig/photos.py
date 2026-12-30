"""The surfaces of the valley. What can be photographed is photographed (Poly Haven, CC0); what the game must be able to dye or knit is
still worked out by surfaces.py. Every layer becomes two pictures of 1024 dots:
  a_NN.jpg  colour as sqrt(albedo / mean) / 2 for things that are coloured by their model, sqrt(albedo) for the ground
  n_NN.jpg  slope right, slope up, and roughness for things or height for the ground
photos.py <folder with the Poly Haven 1k maps> <out folder>"""
import glob, json, os, sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter as G, zoom
from concurrent.futures import ProcessPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); N = 1024
# layer: source, how much of its own colour it keeps, how strong its relief is, how much of the large light and dark goes, darker cracks
THINGS = {1: ('pine_bark', .55, 1.15, .7, .8), 3: ('rough_wood', .35, 1.0, .75, .7), 6: ('rock_boulder_dry', .55, 1.0, .6, .8), 7: ('rock_face_04', .25, 1.0, .75, .8), 9: ('leather_white', .3, .8, .8, .6),
          12: ('hessian_230', .3, 1.0, .9, .6), 13: ('forest_leaves_02', .45, 1.0, .8, .8), 15: ('reed_roof_04', .4, 1.1, .8, .8)}
# layer: source, brightness it should have, saturation, relief, flatten
GROUND = {22: ('forest_leaves_04', .115, .62, 1.1, .7), 23: ('forest_leaves_02', .105, .62, 1.0, .7), 24: ('gray_rocks', .20, .7, 1.2, .5), 25: ('brown_mud_03', .105, .8, 1.1, .6), 26: ('withered_grass', .27, .95, 1.2, .5),
          27: ('ganges_river_pebbles', .22, .75, 1.2, .4), 28: ('mossy_rock', .17, .75, 1.0, .4), 29: ('burned_ground_01', .045, .5, 1.1, .5), 30: ('leaves_forest_ground', .15, .8, 1.2, .5), 31: ('dry_riverbed_rock', .20, .35, 1.2, .5)}
WORKED = dict(plain=0, birch=2, end=4, paint=5, metal=8, fur=10, knit=11, skin=16, leaf=17, selbu=18)
STR = dict(plain=1, birch=1.3, end=1.6, paint=1.2, metal=1.1, fur=2.4, knit=2.6, skin=.5, leaf=2.4, selbu=2.6)
lin = lambda a: np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4)
LUM = np.array([.2126, .7152, .0722], np.float32)
def load(src, name, *kinds):
    for k in kinds:
        f = [p for p in glob.glob(f'{src}/{name}_*') if f'_{k}_' in os.path.basename(p)[len(name):]]
        if f:
            im = Image.open(f[0])
            if im.size != (N, N): im = (im if im.mode in ('RGB', 'L') else im.convert('F')).resize((N, N), Image.LANCZOS) # some were photographed a few rows short
            a = np.asarray(im, np.float32); a = a / (65535 if a.max() > 255 else 255)
            return a[..., 0] if a.ndim == 3 and k in ('rough', 'ao', 'disp') else a
    return None
def flat(a, k):
    """less of the large light and dark, which the eye would find again in every tile"""
    l = a @ LUM; m = l.mean(); b = G(l, N / 7, mode='wrap'); return a * ((m / np.maximum(b, 1e-4)) ** k)[..., None]
def sat(a, k): l = (a @ LUM)[..., None]; return np.maximum(0, l + (a - l) * k)
def save(out, i, a, nx, ny, z):
    assert a.shape[:2] == nx.shape == ny.shape == z.shape == (N, N), i
    q = lambda v: (np.clip(v, 0, 1) * 255 + .5).astype(np.uint8)
    Image.fromarray(q(a)).save(f'{out}/a_{i:02d}.jpg', quality=84, subsampling=1, optimize=True); Image.fromarray(np.dstack([q(nx * .5 + .5), q(ny * .5 + .5), q(z)])).save(f'{out}/n_{i:02d}.jpg', quality=82, subsampling=0, optimize=True)
def photo(job):
    src, out, i = job
    if i in THINGS: name, keep, rel, fl, cr = THINGS[i]
    else: name, want, keep, rel, fl = GROUND[i]; cr = .8
    a = lin(load(src, name, 'diff', 'diffuse', 'col', 'col_01', 'col_1')[..., :3]).astype(np.float32); n = load(src, name, 'nor_gl')[..., :2] * 2 - 1; r = load(src, name, 'rough'); ao = load(src, name, 'ao'); h = load(src, name, 'disp')
    if ao is None: ao = np.ones(r.shape, np.float32)
    a = flat(a, fl) * (ao ** cr)[..., None]; a = sat(a, keep)
    if h is None: h = G(a @ LUM, 1.5, mode='wrap')
    lo, hi = np.percentile(h, (1, 99)); h = np.clip((h - lo) / max(hi - lo, 1e-4), 0, 1)
    if i in THINGS: e = np.sqrt(a / (a @ LUM).mean()) / 2; z = r
    else: e = np.sqrt(np.clip(a * want / (a @ LUM).mean(), 0, 1)); z = h
    save(out, i, e, np.clip(n[..., 0] * rel, -1, 1), np.clip(n[..., 1] * rel, -1, 1), z); return f'{i} {name} mean {(a @ LUM).mean():.3f} rough {r.mean():.2f}'
def slope(h, k): return (np.roll(h, 1, 1) - np.roll(h, -1, 1)) * k, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * k
def noise(seed, sv, su=None): r = np.random.default_rng(seed); a = G(r.standard_normal((N, N)).astype(np.float32), (sv, su or sv), mode='wrap'); return a / a.std()
def worked(out):
    src = open(f'{HERE}/surfaces.py').read(); src = src[:src.index('from PIL import Image\n')].replace("'N = 512; KK = 2'", "'N = 1024; KK = 4'").replace('R.uniform(20, 92), R.uniform(1.6, 4.8)', 'R.uniform(40, 184), R.uniform(3.2, 9.6)')
    ns = {'__file__': f'{HERE}/surfaces.py', '__name__': 'x'}; exec(compile(src, 'surfaces.py', 'exec'), ns); im, L = ns['im'], ns['L']
    wood = None
    for n, i in WORKED.items():
        k = L.index(n); b, h, r = (im[j * N:(j + 1) * N, k * N:(k + 1) * N] for j in range(3)); nx, ny = slope(h, STR[n] * 3.1)
        if n == 'birch': # paper that peels in thin bands, with a blush under it
            p = noise(31, 3.2, 60); q = noise(32, 40, 40); b = np.clip(b * (1 + .05 * p) + .02 * q, 0, 1); e = np.sqrt(np.dstack([b * 2 * (1 + .03 * q), b * 2, b * 2 * (1 - .05 * q)]).clip(0, 4)) / 2; nx2, ny2 = slope(p, .10); ny = ny + ny2
        else: e = np.sqrt(np.clip(np.dstack([b * 2] * 3), 0, 4)) / 2
        save(out, i, e, np.clip(nx, -1, 1), np.clip(ny, -1, 1), ns['T']['selbu'][2] if n == 'selbu' else r)
def snow(out):
    """14 the snow on things, 20 new snow, 21 snow the wind has packed: long low waves with a sharp lee"""
    gr = noise(1, .7) * .5 + noise(2, 1.6) * .35; soft = noise(3, 9) * .6 + noise(4, 26) * .8 + noise(5, 70) * .7
    lump = np.maximum(0, noise(6, 5) - 1.1) * .5
    h = soft * .55 + gr * .06 + lump * .25; nx, ny = slope(h, 1.05); a = .90 + .018 * soft + .02 * gr; c = np.dstack([a * .985, a * .995, a * 1.005])
    save(out, 20, np.sqrt(np.clip(c, 0, 1)), nx, ny, np.clip(.5 + h * .16, 0, 1)); save(out, 14, np.sqrt(np.clip(c / a.mean(), 0, 4)) / 2, nx, ny, np.clip(.72 + gr * .05, 0, 1))
    y, x = np.mgrid[0:N, 0:N] / N; w = noise(7, 60, 34) * .055 + noise(8, 22, 14) * .016; t = ((y * 7 + w * 7 + .35 * np.sin(2 * np.pi * x)) % 1).astype(np.float32); ridge = np.where(t < .8, (t / .8) ** 1.6, ((1 - t) / .2)) # rises slowly, falls away
    amp = np.clip(.55 + .5 * noise(9, 34, 60), 0, 1.5); g = G(ridge * amp, (2.2, 3.4), mode='wrap') + noise(10, 2.2, 9) * .05 + noise(11, 12, 40) * .12; nx, ny = slope(g, 4.2); a = .875 + .05 * (g - g.mean()) + .018 * gr; c = np.dstack([a * .97, a * .99, a * 1.015])
    save(out, 21, np.sqrt(np.clip(c, 0, 1)), np.clip(nx + slope(gr, .18)[0], -1, 1), np.clip(ny + slope(gr, .18)[1], -1, 1), np.clip(.3 + g * .45, 0, 1))
def filler(out):
    Image.open(f'{out}/a_06.jpg').save(f'{out}/a_19.jpg', quality=84); Image.open(f'{out}/n_06.jpg').save(f'{out}/n_19.jpg', quality=82, subsampling=0)
if __name__ == '__main__':
    src, out = sys.argv[1:3]; os.makedirs(out, exist_ok=True)
    with ProcessPoolExecutor(4) as X:
        f = [X.submit(worked, out), X.submit(snow, out)]
        for l in X.map(photo, [(src, out, i) for i in (*THINGS, *GROUND)]): print(l)
        [q.result() for q in f]
    filler(out); s = [os.path.getsize(p) for p in glob.glob(out + '/*.jpg')]; print('OK photos', len(s), sum(s) // 1024, 'KB')
