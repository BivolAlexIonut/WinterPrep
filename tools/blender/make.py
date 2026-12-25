"""Build every asset. usage: make.py models|icons|<character...> [outdir]
Run via `npm run assets` (needs `pip install bpy pillow numpy scipy scikit-image`)."""
import sys, os, math, json, re
import lib
from lib import *
import nature, buildings, items, poi, homes, stuff
OUT = os.environ.get('ASSET_OUT', os.path.join(os.path.dirname(__file__), '../../assets/raw')); os.makedirs(OUT, exist_ok=True)

def models():
    reset(); obs = [o for n in REG for o in family(make(n))]
    for o in obs: o.parent = None  # flat list: one node per mesh
    export(f'{OUT}/models.glb', obs); print('OK models', len(obs), 'tris', sum(o['tris'] for o in obs))

HIDE = {'dry_fish', 'dry_meat', 'sled_load', 'wall_cut', 'wall_door_cut', 'gable_slope', 'gable_ridge', 'gable_fill', 'bargeboard', 'roof_ridge', 'roof_slope', 'roof_ridge_eave', 'roof_cap', 'varde_wood', 'snare_full', 'crate_open', 'crate', 'backpack', 'chimney', 'pipe', 'blanket', 'shipcrate_open', 'fishtrap_full', 'wall_glass_cut', 'wall_stone_cut', 'gate_leaf'}
TOOLS = {'i_stoneaxe', 'i_ironaxe', 'i_pick', 'i_ironpick', 'i_knife', 'i_hammer', 'i_spear', 'i_ironspear', 'i_arrow', 'i_torch', 'i_rod', 'i_bow', 'i_club', 'i_ironknife', 'i_steelknife', 'i_sword', 'i_steelsword', 'i_battleaxe', 'i_maul', 'i_steelaxe', 'i_steelpick', 'i_steelspear', 'i_harpoon', 'i_longbow', 'i_throwaxe', 'i_bonearrow', 'i_ironarrow', 'i_firearrow', 'i_bolt'}
def icons(px=128):
    from sheet import setup_render
    from PIL import Image
    lib.PREVIEW = True; reset()
    names = [n for n, f in REG.items() if f.__module__ in ('items', 'stuff') or (f.__module__ in ('buildings', 'homes') and n not in HIDE and not re.match(r'up_.*_[dw]$', n))] + ['snowdrift']
    s = setup_render(px * 2, px * 2, 20, True, 3.6); cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; co = bpy.data.objects.new('c', cam); s.collection.objects.link(co); s.camera = co
    d = Vector((-.55, -1, .72)).normalized(); co.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.clip_end = 200
    cols = 12; rows = math.ceil(len(names) / cols); atlas = Image.new('RGBA', (cols * px, rows * px)); idx = {}
    tmp = f'{OUT}/_icon.png'; s.render.filepath = tmp
    right = co.rotation_euler.to_matrix() @ Vector((1, 0, 0)); upv = co.rotation_euler.to_matrix() @ Vector((0, 1, 0))
    for i, n in enumerate(names):
        ob = make(n)
        if n in TOOLS: ob.rotation_euler = (0, math.radians(42), math.radians(-28))
        if n in ('i_bow', 'i_longbow'): ob.rotation_euler = (0, math.radians(35), math.radians(62))
        if n == 'i_skis': ob.rotation_euler = (math.radians(60), 0, math.radians(30))
        bpy.context.view_layer.update(); pts = [o.matrix_world @ v.co for o in family(ob) for v in o.data.vertices]
        xs = [p.dot(right) for p in pts]; ys = [p.dot(upv) for p in pts]; cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
        cam.ortho_scale = max(max(xs) - min(xs), max(ys) - min(ys)) * 1.1; co.location = right * cx + upv * cy + d * 50
        bpy.ops.render.render(write_still=True); im = Image.open(tmp).convert('RGBA').resize((px, px), Image.LANCZOS)
        atlas.paste(im, (i % cols * px, i // cols * px)); idx[n] = i; [bpy.data.objects.remove(o) for o in family(ob)]
    os.remove(tmp); atlas.save(f'{OUT}/icons.webp', quality=88, method=6); json.dump(dict(px=px, cols=cols, rows=rows, idx=idx), open(f'{OUT}/icons.json', 'w')); print('OK icons', len(names))

if __name__ == '__main__':
    for a in sys.argv[1:]:
        if a == 'models': models()
        elif a == 'icons': icons()
        elif a == 'textures': import textures; textures.build(OUT)
        elif a == 'foliage': import cards; cards.render(OUT)
        else:
            import chars; chars.build(a, OUT)
