"""Build every asset. usage: make.py models|icons|<character...> [outdir]
Run via `npm run assets` (needs `pip install bpy pillow numpy scipy scikit-image`)."""
import sys, os, math, json, re
import lib
from lib import *
import nature, buildings, items, poi, homes, stuff
OUT = os.environ.get('ASSET_OUT', os.path.join(os.path.dirname(__file__), '../../assets/raw')); os.makedirs(OUT, exist_ok=True)

def models():
    lib.LODS = True; reset(); obs = [o for n in REG for o in family(make(n))]
    for o in obs: o.parent = None  # flat list: one node per mesh
    export(f'{OUT}/models.glb', obs); print('OK models', len(obs), 'tris', sum(o['tris'] for o in obs))

HIDE = {'dry_fish', 'dry_meat', 'sled_load', 'wall_cut', 'wall_door_cut', 'gable_slope', 'gable_ridge', 'gable_fill', 'bargeboard', 'roof_ridge', 'roof_slope', 'roof_ridge_eave', 'roof_cap', 'varde_wood', 'snare_full', 'crate_open', 'crate', 'backpack', 'chimney', 'pipe', 'blanket', 'shipcrate_open', 'fishtrap_full', 'wall_glass_cut', 'wall_stone_cut', 'gate_leaf'}
TOOLS = {'i_stoneaxe', 'i_ironaxe', 'i_pick', 'i_ironpick', 'i_knife', 'i_hammer', 'i_spear', 'i_ironspear', 'i_arrow', 'i_torch', 'i_rod', 'i_bow', 'i_club', 'i_ironknife', 'i_steelknife', 'i_sword', 'i_steelsword', 'i_battleaxe', 'i_maul', 'i_steelaxe', 'i_steelpick', 'i_steelspear', 'i_harpoon', 'i_longbow', 'i_throwaxe', 'i_bonearrow', 'i_ironarrow', 'i_firearrow', 'i_bolt'}
HEROES = dict(astrid='d9b26a', bjorn='b0532a', tuva='7a4a2c', halvard='e6e3dc', sigrid='8a5a34', runa='cfd3da', eirik='4a3527', magnus='9a948a', ylva='3b3230', roald='b98a52')
def crew():
    """the survivors in their rest pose, for portraits"""
    import chars; r = chars.human(); o = {m.name.split('.')[0]: m for m in r.meshes}
    for m in r.meshes: m.modifiers.clear(); m.parent = None; m.hide_render = True
    for n, h in HEROES.items():
        c = [x ** 2.2 for x in srgb(h)]
        for p in ('hair_', 'tail_', 'beard_'):
            if p + n in o:
                for d in o[p + n].data.color_attributes['Color'].data: v = d.color; d.color = (v[0] * c[0], v[1] * c[1], v[2] * c[2], v[3])
    return o
def portrait(o, n, cam, co, s, tmp):
    on = [o[k] for k in ('face_' + n, 'tail_' + n, 'beard_' + n, 'coat_' + n, 'hat_' + n if 'hat_' + n in o else 'hair_' + n) if k in o]
    for m in on: m.hide_render = False
    d = Vector((-.42, -1, .16)).normalized(); rot = co.rotation_euler.copy(); co.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.ortho_scale = .78 if n not in ('runa',) else .86; co.location = Vector((0, 0, 1.5 if n != 'runa' else 1.56)) + d * 50; bpy.ops.render.render(write_still=True); co.rotation_euler = rot
    for m in on: m.hide_render = True
def icons(px=128, fresh=True):
    """fresh=False keeps the pictures already in the sheet and draws only what is missing"""
    from sheet import setup_render
    from PIL import Image
    lib.PREVIEW = True; reset()
    names = [n for n, f in REG.items() if f.__module__ in ('items', 'stuff') or (f.__module__ in ('buildings', 'homes') and n not in HIDE and not re.match(r'up_.*_[dw]$', n))] + ['snowdrift']
    s = setup_render(px * 2, px * 2, 20, True, 3.6); cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; co = bpy.data.objects.new('c', cam); s.collection.objects.link(co); s.camera = co
    d = Vector((-.55, -1, .72)).normalized(); co.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.clip_end = 200
    names += ['h_' + n for n in HEROES]; idx = {}; old = None
    if not fresh and os.path.exists(f'{OUT}/icons.json'): idx = {k: v for k, v in json.load(open(f'{OUT}/icons.json'))['idx'].items() if not k.startswith('h_')}; old = Image.open(f'{OUT}/icons.webp').convert('RGBA')
    todo = [n for n in names if n not in idx]; free = (i for i in range(9999) if i not in set(idx.values())); todo = [(n, next(free)) for n in todo]
    cols = 12; rows = math.ceil((max([*idx.values(), *[i for _, i in todo]]) + 1) / cols); atlas = Image.new('RGBA', (cols * px, rows * px)); old and atlas.paste(old, (0, 0))
    tmp = f'{OUT}/_icon.png'; s.render.filepath = tmp
    right = co.rotation_euler.to_matrix() @ Vector((1, 0, 0)); upv = co.rotation_euler.to_matrix() @ Vector((0, 1, 0))
    people = None
    for n, i in todo:
        if n.startswith('h_'):
            people = people or crew(); portrait(people, n[2:], cam, co, s, tmp); im = Image.open(tmp).convert('RGBA').resize((px, px), Image.LANCZOS); atlas.paste(im, (i % cols * px, i // cols * px)); idx[n] = i; continue
        ob = make(n)
        if n in TOOLS: ob.rotation_euler = (0, math.radians(42), math.radians(-28))
        if n in ('i_bow', 'i_longbow'): ob.rotation_euler = (0, math.radians(35), math.radians(62))
        if n == 'i_skis': ob.rotation_euler = (math.radians(60), 0, math.radians(30))
        bpy.context.view_layer.update(); pts = [o.matrix_world @ v.co for o in family(ob) for v in o.data.vertices]
        xs = [p.dot(right) for p in pts]; ys = [p.dot(upv) for p in pts]; cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
        cam.ortho_scale = max(max(xs) - min(xs), max(ys) - min(ys)) * 1.1; co.location = right * cx + upv * cy + d * 50
        bpy.ops.render.render(write_still=True); im = Image.open(tmp).convert('RGBA').resize((px, px), Image.LANCZOS)
        atlas.paste(im, (i % cols * px, i // cols * px)); idx[n] = i; [bpy.data.objects.remove(o) for o in family(ob)]
    os.remove(tmp); atlas.save(f'{OUT}/icons.webp', quality=88, method=6); json.dump(dict(px=px, cols=cols, rows=rows, idx=idx), open(f'{OUT}/icons.json', 'w')); print('OK icons', len(todo), 'of', len(names))

if __name__ == '__main__':
    for a in sys.argv[1:]:
        if a == 'models': models()
        elif a == 'icons': icons()
        elif a == 'icons+': icons(fresh=False)
        elif a == 'textures': import textures; textures.build(OUT)
        elif a == 'foliage': import cards; cards.render(OUT)
        else:
            import chars; chars.build(a, OUT)
