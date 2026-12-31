"""What the mouse looks like in the valley: an arrowhead of bone tied on with red yarn, a knitted mitten that points and one that holds,
a staff for writing, a ring for aiming, and the same mitten when it has nothing to do. cursors.py <out folder> writes cursors.png: cells of
96 dots in the order of CUR, and prints where each one points."""
import math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); BL = os.path.join(HERE, '../../../tools/blender'); sys.path[:0] = [BL, HERE]
import lib
from lib import *
S, Co, PI = math.sin, math.cos, math.pi; PX = 96
def c_arrow(m):
    """drawn pointing up, then turned to lie along the diagonal like every pointer since the first"""
    m.push((.035, 0, .965), (0, -45, 0)); m.push((0, 0, -1.0))
    m.extrude([(0, 1.0), (-.155, .60), (-.215, .44), (-.075, .50), (-.055, .40), (.055, .40), (.075, .50), (.215, .44), (.155, .60)], .09, (0, 0, 0), 'e9dfc8', bevel=.035, mat='plain')
    m.extrude([(0, .93), (-.028, .62), (0, .50), (.028, .62)], .115, (0, 0, 0), 'd2c3a2', bevel=.02, mat='plain')
    m.rod((0, 0, .44), (0, 0, -.10), .046, 'wood2', seg=12, cap='woodend')
    for i in range(6): m.rod((-.07, -.052, .335 + .03 * i), (.07, -.052, .345 + .03 * i), .019, 'b3261f' if i != 3 else 'f2e8d2', seg=7, mat='weave')
    for s in (-1, 1): m.rod((s * .03, -.06, .34), (s * .13, -.07, .20), .013, 'b3261f', r2=.008, seg=6, mat='weave')
    m.pop(); m.pop()
def cuff(m, z, w): m.box((w, .20, .13), (0, 0, z), 'b3261f', bevel=.05, mat='knit'); [m.box((.035, .03, .05), (-w / 2 + w * (i + .5) / 5, -.10, z), 'f2e8d2', (0, 45, 0), bevel=.008, mat='knit') for i in range(5)]; m.box((w * 1.02, .21, .035), (0, 0, z + .075), 'f2e8d2', bevel=.015, mat='knit')
def star(m, x, z, r, y=-.135):
    for i in range(8): a = i * PI / 4; m.box((r * .30, .025, r * .74), (x + S(a) * r * .46, y, z + Co(a) * r * .46), 'b3261f', (0, math.degrees(a), 0), bevel=.012, mat='knit', taper=(.35, 1))
def c_hand(m):
    """points up and a little to the left"""
    m.push((.40, 0, .96), (0, -9, 0)); m.push((0, 0, -.96)); W = 'f2e8d2'
    m.rod((0, 0, .885), (0, 0, .46), .066, W, r2=.076, seg=14, mat='knit'); m.ico(.066, (0, 0, .885), W, sub=2, mat='knit')
    for i, (x, h) in enumerate(((.13, .565), (.25, .54), (.355, .50))): m.rod((x, -.03, h), (x, -.02, .36), .066, W, r2=.07, seg=12, mat='knit'); m.ico(.066, (x, -.03, h), W, sub=2, mat='knit')
    m.box((.46, .19, .33), (.17, 0, .335), W, bevel=.085, mat='knit'); m.rod((-.055, -.02, .27), (-.17, -.05, .47), .062, W, r2=.055, seg=12, mat='knit'); m.ico(.055, (-.17, -.05, .47), W, sub=2, mat='knit'); star(m, .18, .325, .125)
    m.push((.17, 0, 0)); cuff(m, .13, .43); m.pop(); m.pop(); m.pop()
def c_grab(m):
    W = 'f2e8d2'; m.push((.5, 0, .08)); m.box((.56, .22, .38), (0, 0, .42), W, bevel=.10, mat='knit')
    for i in range(4): x = -.205 + .137 * i; m.rod((x, -.09, .60), (x, -.115, .42), .070, W, r2=.066, seg=12, mat='knit'); m.ico(.070, (x, -.09, .60), W, sub=2, mat='knit'); m.ico(.066, (x, -.115, .42), W, sub=2, mat='knit')
    m.rod((-.27, -.10, .33), (.02, -.16, .38), .062, W, seg=12, mat='knit'); m.ico(.062, (.02, -.16, .38), W, sub=2, mat='knit'); cuff(m, .15, .46); m.pop()
def c_text(m):
    m.rod((.5, 0, .12), (.5, 0, .88), .028, 'wood3', seg=10); [m.rod((.5 + s * .13, 0, z + .05 * k), (.5, 0, z), .026, 'e9dfc8', seg=9, mat='plain') for z, k in ((.88, 1), (.12, -1)) for s in (-1, 1)]; m.rod((.46, 0, .5), (.54, 0, .5), .036, 'b3261f', seg=9, mat='weave')
def c_aim(m):
    for i in range(24): a, b = i * PI / 12, (i + 1) * PI / 12; m.rod((.5 + S(a) * .33, 0, .5 + Co(a) * .33), (.5 + S(b) * .33, 0, .5 + Co(b) * .33), .021, 'e9dfc8' if i % 6 else 'b3261f', seg=8, mat='plain')
    for a in (0, PI / 2, PI, PI * 1.5): m.rod((.5 + S(a) * .45, 0, .5 + Co(a) * .45), (.5 + S(a) * .20, 0, .5 + Co(a) * .20), .024, 'b3261f', r2=.008, seg=8, mat='paint')
    m.ico(.026, (.5, 0, .5), 'b3261f', sub=1, mat='paint')
CUR = [('arrow', c_arrow, (.035, .035)), ('hand', c_hand, (.395, .045)), ('grab', c_grab, (.5, .36)), ('text', c_text, (.5, .5)), ('aim', c_aim, (.5, .5))]
def render(out):
    from sheet import setup_render; from PIL import Image, ImageFilter; import numpy as np; from scipy.ndimage import binary_dilation, gaussian_filter
    lib.PREVIEW = True; reset(); q = PX * 4; s = setup_render(q, q, 48, True, 3.4); cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = 1.0; co = bpy.data.objects.new('c', cam); co.location = (.5, -5, .5); co.rotation_euler = (PI / 2, 0, 0); s.collection.objects.link(co); s.camera = co; at = Image.new('RGBA', (PX * len(CUR), PX))
    for i, (n, f, hot) in enumerate(CUR):
        m = Model(n); f(m); ob = m.build(ao=.5, ground=False); s.render.filepath = out + '/_c.png'; bpy.ops.render.render(write_still=True); a = np.asarray(Image.open(out + '/_c.png').convert('RGBA'), np.float32) / 255; al = a[..., 3]
        # a dark edge all round, so that it is seen on snow and in the night alike, and a soft shade under it
        r = 7; yy, xx = np.mgrid[-r:r + 1, -r:r + 1]; edge = gaussian_filter(binary_dilation(al > .5, xx * xx + yy * yy <= r * r).astype(np.float32), 1.6); shade = np.roll(gaussian_filter(edge, 9), (9, 7), (0, 1)) * .45; under = np.maximum(edge, shade * (1 - edge)); A = al + under * (1 - al); C = (a[..., :3] * al[..., None] + np.array([.055, .07, .12]) * (under * (1 - al))[..., None]) / np.maximum(A, 1e-4)[..., None]
        im = Image.fromarray((np.clip(np.dstack([C, A]), 0, 1) * 255 + .5).astype(np.uint8)).resize((PX, PX), Image.LANCZOS); at.paste(im, (i * PX, 0)); bpy.data.objects.remove(ob); print('CUR', n, hot)
    os.remove(out + '/_c.png'); at.save(out + '/cursors.png', optimize=True); print('OK cursors', os.path.getsize(out + '/cursors.png') // 1024, 'KB')
if __name__ == '__main__': render(sys.argv[1])
