"""Render poses for review: animsheet.py out.png char anim[:t] ..."""
import sys, math
from chars import *
from sheet import setup_render
out, name, specs = sys.argv[1], sys.argv[2], sys.argv[3:]
import nature, lib; lib.PREVIEW = True; reset(); r = ALL[name](); show = {'base', 'hair', 'coat_anorak', 'mitt_wool', 'boot_leather', 'scarf', 'pack', 'hat_wool', 'hairlow'}
n = len(specs); cols = min(n, 8); rows = math.ceil(n / cols); sp = {'human': 1.9, 'troll': 4, 'moose': 3.6, 'bear': 3, 'reindeer': 2.6, 'wolf': 2, 'fox': 1.2, 'hare': .8, 'polarbear': 3.2, 'muskox': 3.2, 'seal': 2, 'walrus': 3.6, 'lynx': 1.7, 'wolverine': 1.5, 'arcticfox': 1.1, 'roedeer': 1.9, 'stoat': .55, 'otter': 1.2, 'dog': 1.6, 'ptarmigan': .8, 'raven': 1.1}.get(name, 2); mine = []
for i, s in enumerate(specs):
    a, _, t = s.partition(':'); wear = show
    if '/' in a: a, x = a.split('/'); wear = set(x.split('+'))
    act = bpy.data.actions[a]; r.ob.animation_data.action = act
    if act.slots: r.ob.animation_data.action_slot = act.slots[0]
    f0, f1 = act.frame_range; bpy.context.scene.frame_set(int(f0 + (f1 - f0) * float(t or 0))); dg = bpy.context.evaluated_depsgraph_get()
    for o in r.meshes:
        if name == 'human' and o.name not in wear: continue
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); no = bpy.data.objects.new('x', me); no.location = (i % cols * sp, -(i // cols) * sp * 1.25, 0); no.rotation_euler = (0, 0, math.radians(-35)); mine.append(no)
for o in r.meshes: o.hide_render = True
for o in mine: bpy.context.scene.collection.objects.link(o)
bpy.ops.mesh.primitive_plane_add(size=200); s = setup_render(260 * cols, 300 * rows, 20); cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = max(cols, rows * 1.15 * 300 / 299) * sp; co = bpy.data.objects.new('c', cam); s.collection.objects.link(co)
el = math.radians(35); co.location = ((cols - 1) * sp / 2, -(rows - 1) * sp * .62 - 40 * math.cos(el), sp * .3 + 40 * math.sin(el)); co.rotation_euler = (math.pi / 2 - el, 0, 0); cam.clip_end = 200; s.camera = co; s.render.filepath = out; bpy.ops.render.render(write_still=True)
