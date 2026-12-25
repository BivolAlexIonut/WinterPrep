"""Render a contact sheet of models for review: sheet.py out.png name name ..."""
import sys, math
from lib import *
import nature
for mod in ('buildings', 'items', 'poi', 'homes', 'stuff'):
    try: __import__(mod)
    except ImportError as e: print('skip', mod, e)

def setup_render(w, h, samples=16, transparent=False, sun=3.2):
    s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.device = 'CPU'; s.cycles.samples = samples; s.cycles.use_denoising = False; s.render.threads_mode = 'AUTO'
    s.render.resolution_x, s.render.resolution_y = w, h; s.render.film_transparent = transparent; s.view_settings.view_transform = 'Standard'
    w_ = bpy.data.worlds.new('w'); s.world = w_; w_.use_nodes = True
    bg = next(n for n in w_.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.55, .66, .85, 1); bg.inputs[1].default_value = .75
    l = bpy.data.lights.new('sun', 'SUN'); l.energy = sun; l.color = (1, .93, .82); l.angle = .05
    o = bpy.data.objects.new('sun', l); o.rotation_euler = (math.radians(48), math.radians(8), math.radians(-38)); s.collection.objects.link(o)
    return s

if __name__ == '__main__':
    out, names = sys.argv[1], sys.argv[2:]
    if names == ['all']: names = list(REG)
    elif len(names) == 1 and names[0].startswith('@'): 
        import importlib; mm = importlib.import_module(names[0][1:]); names = [n for n, f in REG.items() if f.__module__ == mm.__name__]
    import lib; lib.PREVIEW = True; reset(); cols = math.ceil(math.sqrt(len(names) * 1.6)); rows = math.ceil(len(names) / cols)
    for i, n in enumerate(names):
        ob = make(n); vs = [v.co for o in family(ob) for v in o.data.vertices]; lo = Vector([min(v[k] for v in vs) for k in range(3)]); hi = Vector([max(v[k] for v in vs) for k in range(3)])
        s = 1.7 / max(hi.x - lo.x, hi.y - lo.y, hi.z - lo.z); c = (lo + hi) / 2
        ob.scale = (s,) * 3; ob.location = (i % cols * 2.1 - c.x * s, -(i // cols) * 2.6 - c.y * s, -lo.z * s)
        print(f"{n:18} tris {ob['tris']:5}  size {hi.x-lo.x:.2f} {hi.y-lo.y:.2f} {hi.z-lo.z:.2f}")
    bpy.ops.mesh.primitive_plane_add(size=200); 
    s = setup_render(int(230 * cols), int(254 * rows), 20)
    cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = max(cols * 2.1, rows * 2.35 * cols * 190 / (rows * 210) * .97) + .1; co = bpy.data.objects.new('c', cam); s.collection.objects.link(co)
    cx, cy = (cols - 1) * 1.05, -(rows - 1) * 1.3; el = math.radians(38)
    co.location = (cx, cy - 40 * math.cos(el), .6 + 40 * math.sin(el)); co.rotation_euler = (math.pi / 2 - el, 0, 0); cam.clip_end = 200; s.camera = co
    s.render.filepath = out; bpy.ops.render.render(write_still=True)
