"""The sharper set of surfaces: 512 dots a metre, each with its brightness, its height and how rough it is.   surfaces.py <out.jpg>
Same recipes as tools/blender/textures.py, drawn twice as fine, with wear, pores and scratches on top."""
import os, sys, numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); BL = os.path.join(HERE, '../../../tools/blender'); src = open(os.path.join(BL, 'textures.py')).read()
def r(a, b):
    global src
    assert a in src, a; src = src.replace(a, b, 1)
r('N = 256', 'N = 512; KK = 2'); r('(sv, su or sv)', '(sv * KK, (su or sv) * KK)'); r('+ dx) % N', '+ dx * KK) % N'); r('+ dy) % N', '+ dy * KK) % N'); r('L, t = R.random() * N, R.random() * N, R.uniform(10, 46), R.uniform(.8, 2.4)', 'L, t = R.random() * N, R.random() * N, R.uniform(20, 92), R.uniform(1.6, 4.8)')
ns = {'__name__': 'surfaces'}; exec(compile(src, 'textures.py', 'exec'), ns); N, T, L, nz, fb, G = ns['N'], ns['T'], ns['LAYERS'], ns['nz'], ns['fb'], ns['G']
base = dict(plain=.72, bark=.93, birch=.8, wood=.7, end=.8, paint=.5, stone=.84, cliff=.86, metal=.36, leather=.52, fur=.95, knit=.97, weave=.92, moss=.98, snow=.66, straw=.88, skin=.52, leaf=.86, selbu=.96)
wear = dict(plain=.10, bark=.12, birch=.18, wood=.26, end=.16, paint=.30, stone=.22, cliff=.24, metal=.46, leather=.34, fur=.06, knit=.05, weave=.10, moss=.05, snow=.42, straw=.14, skin=.16, leaf=.16, selbu=.05)
im = np.zeros((N * 3, N * len(L)), np.float32)
for k, n in enumerate(L):
    b, h = np.clip(T[n][0], 0, 1), np.clip(T[n][1], 0, 1); g = nz(.42, .42, 100 + k) - .5; cav = np.clip((G(h, 5, mode='wrap') - h) * 2.2, -1, 1)
    if n not in ('knit', 'selbu', 'weave', 'fur'): h = np.clip(h + g * (.10 if n in ('stone', 'cliff', 'bark', 'snow', 'moss') else .045), 0, 1); b = np.clip(b + g * .07 - np.clip(cav, 0, 1) * .10, 0, 1)
    ro = base[n] + wear[n] * (nz(16, 16, 200 + k) - .5) + cav * .22 + g * .10
    if n == 'metal': s = nz(26, .45, 300); ro += np.where(s > .80, .22, 0) + (nz(5, 5, 301) > .72) * .20; b = np.clip(b - (nz(5, 5, 301) > .76) * .06, 0, 1)
    if n in ('wood', 'end', 'leather'): ro -= np.clip(-cav, 0, 1) * .20
    if n == 'snow': ro -= (nz(.5, .5, 302) > .74) * .30
    for j, a in enumerate((b, h, np.clip(ro, .04, 1))): im[j * N:(j + 1) * N, k * N:(k + 1) * N] = a
from PIL import Image
Image.fromarray((np.clip(im, 0, 1) * 255).astype(np.uint8), 'L').save(sys.argv[1], quality=86, optimize=True); print('OK surfaces', os.path.getsize(sys.argv[1]) // 1024, 'KB')
