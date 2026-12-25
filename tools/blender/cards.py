"""Foliage atlas: real sprigs modelled and rendered from above, used as alpha cards.
4 x 2 cells of 512 px. Each sprig grows from the bottom centre of its cell to the top."""
import sys, os, math, random
import lib
from lib import *
CELLS = ['spruce_a', 'spruce_b', 'pine', 'birch', 'juniper', 'lingon', 'grass', 'dead']
def needles(m, a, b, n, L, col, spread=55, r=.0032, flat=1.0, R=random):
    a, b = Vector(a), Vector(b); d = (b - a).normalized(); s = d.cross(Vector((0, 0, 1))).normalized()
    for i in range(n):
        t = (i + R.random()) / n; p = a.lerp(b, t); side = 1 if i % 2 else -1; an = math.radians(spread + R.uniform(-14, 14)); k = L * (1 - .45 * t) * R.uniform(.75, 1.15)
        q = d * math.cos(an) + (s * side * flat + Vector((0, 0, R.uniform(-.35, .55)))) * math.sin(an); m.rod(p, p + q * k, r, col, r2=.0006, seg=3, vary=.22, mat='plain')
def spruce(m, seed):
    R = random.Random(seed); m.rod((0, 0, 0), (0, .97, 0), .011, 'leather2', r2=.003, seg=5, mat='plain'); cols = ['34594a', '3f6b52', '2c4f41', '4a7a58']
    needles(m, (0, .5, 0), (0, .97, 0), 90, .075, cols[1], R=R)
    for i in range(20):
        t = .05 + .88 * i / 20; s = 1 if i % 2 else -1; L = .46 * math.sin(min(1, t * 2.4 + .25) * 1.57) * (1 - t * .72) * R.uniform(.85, 1.1); a = math.radians(52 + R.uniform(-8, 8)); p = Vector((0, t, 0)); e = p + Vector((s * math.sin(a) * L, math.cos(a) * L, -.02)); m.rod(p, e, .005, 'leather2', r2=.0015, seg=3, mat='plain'); needles(m, p, e, int(26 + L * 190), .06, R.choice(cols), R=R)
        for j in range(2):
            u = .4 + .28 * j; q = p.lerp(e, u); w = L * .42 * (1 - u * .5); dd = math.radians(52 - s * 0); e2 = q + Vector((s * math.sin(a * .35 + (.75 if j else -.1)) * w, math.cos(a * .35) * w, 0)); needles(m, q, e2, int(14 + w * 160), .05, R.choice(cols), R=R)
def c_spruce_a(m): spruce(m, 1)
def c_spruce_b(m): spruce(m, 9)
def c_pine(m):
    R = random.Random(3); m.rod((0, 0, 0), (0, .5, 0), .012, 'barkpine', r2=.008, seg=5, mat='plain')
    for k, (x, y, an) in enumerate([(0, .52, 0), (-.16, .42, 40), (.17, .4, -42), (-.08, .28, 62), (.1, .26, -64)]):
        m.rod((0, y * .6, 0), (x, y, 0), .008, 'barkpine', r2=.005, seg=4, mat='plain')
        for i in range(150): a = math.radians(an + R.gauss(0, 58)); L = R.uniform(.22, .34) * (1 if k == 0 else .82); p = Vector((x, y, 0)) + Vector((R.gauss(0, .012), R.gauss(0, .02), 0)); m.rod(p, p + Vector((-math.sin(a) * L, math.cos(a) * L, R.uniform(-.1, .12))), .0032, R.choice(['5a8060', '48694d', '6f9468', '3d5c47']), r2=.0008, seg=3, vary=.2, mat='plain')
def c_birch(m):
    R = random.Random(5)
    def tw(p, a, L, r, d):
        e = p + Vector((math.sin(a) * L, math.cos(a) * L, R.uniform(-.02, .02))); m.rod(p, e, r, '4a3b36' if d < 2 else '6b4a42', r2=r * .55, seg=4, mat='plain')
        if d < 4:
            for i in range(3 if d < 2 else 2): tw(p.lerp(e, .45 + .27 * i), a + (1 if i % 2 else -1) * R.uniform(.32, .68), L * R.uniform(.5, .72), r * .58, d + 1)
        elif R.random() < .16: m.ico(.013, e, 'b07a35', (1, 1.5, .4), mat='plain')
    tw(Vector((0, 0, 0)), 0, .42, .011, 0)
def c_juniper(m):
    R = random.Random(7)
    for i in range(17):
        a = R.uniform(-.75, .75); L = R.uniform(.55, .96) * (1 - abs(a) * .35); p = Vector((a * .06, 0, 0)); e = Vector((math.sin(a * .7) * L * .62, math.cos(a * .6) * L, R.uniform(-.03, .03))); m.rod(p, e, .007, 'leather2', r2=.002, seg=3, mat='plain'); needles(m, p.lerp(e, .15), e, 95, .058, R.choice(['5b8068', '456a56', '71957a']), 42, R=R)
def leaf(m, p, a, L, w, col): d = Vector((math.sin(a), math.cos(a), 0)); s = Vector((d.y, -d.x, 0)); p = Vector(p); pts = [p, p + d * L * .35 + s * w, p + d * L * .75 + s * w * .8, p + d * L, p + d * L * .75 - s * w * .8, p + d * L * .35 - s * w]; m.poly([q + Vector((0, 0, .004 * i)) for i, q in enumerate(pts)], [(0, 1, 2, 3, 4, 5)], col, vary=.2, mat='plain')
def c_lingon(m):
    R = random.Random(8)
    for i in range(8):
        a = R.uniform(-.7, .7); L = R.uniform(.55, .92); e = Vector((math.sin(a) * L * .6, math.cos(a) * L, 0)); m.rod((0, 0, 0), e, .006, '7a4a35', r2=.003, seg=3, mat='plain')
        for j in range(11): t = .2 + .8 * j / 11; leaf(m, e * t + Vector((0, 0, .01 * i)), a + (1 if j % 2 else -1) * R.uniform(.7, 1.2), .13, .036, R.choice(['4c6b38', '6d7f3c', '8a4a34', '3f5b35', '5f7a40']))
def c_grass(m):
    R = random.Random(9)
    for i in range(64):
        x = R.gauss(0, .085); a = R.gauss(0, .26) + x * 1.6; L = R.uniform(.5, .97); p = Vector((x, 0, .002 * i)); pts = [p]; 
        for k in range(5): a += R.uniform(-.02, .11) * (1 if a > 0 else -1); p = p + Vector((math.sin(a), math.cos(a), 0)) * L / 5; pts.append(p)
        col = R.choice(['d8bd72', 'c4a55e', 'b8954f', 'e4cf90', '9c8a4e']);
        for k, (q, w) in enumerate(zip(pts, pts[1:])): m.rod(q, w, .0062 * (1 - k * .16), col, r2=.0062 * (.84 - k * .16), seg=3, mat='plain', vary=.05)
def c_dead(m):
    R = random.Random(12)
    def tw(p, a, L, r, d):
        e = p + Vector((math.sin(a) * L, math.cos(a) * L, 0)); m.rod(p, e, r, '6d5f52', r2=r * .5, seg=4, mat='plain')
        if d < 3:
            for i in range(3): tw(p.lerp(e, .35 + .3 * i), a + (1 if i % 2 else -1) * R.uniform(.5, 1), L * R.uniform(.35, .6), r * .55, d + 1)
        if R.random() < .5: m.ico(.018, e, '8fa08a', (1, 1, .4), jitter=.3, mat='plain')
    tw(Vector((0, 0, 0)), 0, .6, .014, 0)
def render(out, px=512):
    from sheet import setup_render; from PIL import Image
    lib.PREVIEW = True; reset(); s = setup_render(px * 2, px * 2, 24, True, 1.6); w = s.world; bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.93, .96, 1, 1); bg.inputs[1].default_value = .95
    cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = 1.0; co = bpy.data.objects.new('c', cam); co.location = (0, .5, 5); s.collection.objects.link(co); s.camera = co; at = Image.new('RGBA', (px * 4, px * 2))
    for i, n in enumerate(CELLS):
        m = Model(n); globals()['c_' + n](m); ob = m.build(ao=0, ground=False); s.render.filepath = out + '/_c.png'; bpy.ops.render.render(write_still=True); im = Image.open(out + '/_c.png').convert('RGBA').resize((px, px), Image.LANCZOS)
        # bleed colour into transparent texels so mipmaps stay clean
        import numpy as np; from scipy.ndimage import distance_transform_edt; a = np.asarray(im).copy(); mk = a[..., 3] > 90; ix = distance_transform_edt(~mk, return_distances=False, return_indices=True); a[..., :3] = a[ix[0], ix[1], :3]; a[:3, :, 3] = 0; a[:, :3, 3] = 0; a[:, -3:, 3] = 0; at.paste(Image.fromarray(a), (i % 4 * px, i // 4 * px)); bpy.data.objects.remove(ob)
    os.remove(out + '/_c.png'); at.save(out + '/foliage.webp', quality=82, method=6, exact=True); print('OK foliage', os.path.getsize(out + '/foliage.webp') // 1024, 'KB')
if __name__ == '__main__': render(sys.argv[1])
