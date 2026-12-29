"""Blender background entry point. Outputs stay in a fresh private trial."""
import hashlib
import json
import os
from pathlib import Path
import re
import sys
import bpy

sys.dont_write_bytecode = True
HERE = Path(__file__).absolute().parent
ROOT = HERE.parents[1]
ART = ROOT / 'Art'
CAST = ART / 'Lakeside'
GEAR = ART / 'CarryingGear'
SHELLS = ('Basket', 'Pack')
FITS = {'Mara': 0, 'MaraWinter': 1, 'Finn': 4, 'FinnWinter': 5}
STAGES = ('create', 'export', 'audit', 'preview')


def guard(path):
    if path.resolve() != path or path.is_symlink() or os.path.isjunction(path):
        raise ValueError(f'Linked path refused: {path}')
    return path


def digest(path):
    return hashlib.sha256(guard(path).read_bytes()).hexdigest()


def create(out, gear):
    from basket import load
    if gear == 'Pack':
        from pack import shell
    else:
        from basket import shell
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = .01
    body = shell()
    insert = load()
    assert body.name == gear and insert.name == 'Load'
    bpy.data.materials['Paint'].node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = .85
    bpy.ops.wm.save_as_mainfile(filepath=str(out / (gear + '.blend')), compress=True)


def export(out, parts):
    for name in parts:
        bpy.ops.object.select_all(action='DESELECT')
        obj = bpy.data.objects[name]
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.fbx(filepath=str(out / (name + '.fbx')),
                                 use_selection=True, object_types={'MESH'},
                                 axis_forward='-Y', axis_up='Z',
                                 apply_scale_options='FBX_SCALE_UNITS',
                                 mesh_smooth_type='FACE', colors_type='SRGB',
                                 bake_anim=False, path_mode='STRIP')


def main():
    args = sys.argv[sys.argv.index('--') + 1:]
    stage, label, gear = [*args, 'Basket'] if len(args) == 2 else args
    if gear not in SHELLS:
        raise ValueError('Expected Basket or Pack')
    parts = (gear, 'Load')
    if not bpy.app.background or bpy.app.version != (5, 3, 1) or not __debug__:
        raise RuntimeError('Use Blender 5.3.1 background with Python checks enabled')
    if stage not in STAGES or not re.fullmatch('[a-zA-Z0-9_-]{1,32}', label):
        raise ValueError('Expected create/export/audit/preview and a short trial name')
    for folder in (ROOT, ROOT / 'Tools', HERE, ART, CAST, GEAR):
        guard(folder)
    if HERE != ROOT / 'Tools' / 'CarryingGear' or not (ROOT / 'Genisis.uproject').is_file():
        raise ValueError('Unexpected project layout')
    sys.path[:0] = [str(HERE), str(GEAR), str(CAST)]
    parent = guard(guard(ROOT / 'Saved') / 'CarryingGear')
    out = guard(parent / (gear + '-' + label))
    if stage == 'create':
        parent.mkdir(parents=True, exist_ok=True)
        out.mkdir(exist_ok=False)
    guard(out)
    sources = [HERE / name for name in ('Pilot.py', 'Audit.py', 'Preview.py')]
    sources.extend([GEAR / 'basket.py', CAST / 'forms.py'])
    if gear == 'Pack':
        sources.append(GEAR / 'pack.py')
    sources.extend(CAST / (name + '.blend') for name in FITS)
    inputs = {str(p.relative_to(ROOT)): digest(p) for p in sources}
    files = {'create': [gear + '.blend'], 'export': [n + '.fbx' for n in parts],
             'audit': [], 'preview': [n + '.png' for n in FITS]}
    expected = set()
    for previous in STAGES[:STAGES.index(stage)]:
        receipt = previous + '.json'
        data = json.loads(guard(out / receipt).read_text(encoding='utf-8'))
        assert data['inputs'] == inputs and data['stage'] == previous
        assert data['gear'] == gear and data['blender'] == bpy.app.version_string
        expected.add(receipt)
        assert set(data['outputs']) == set(files[previous])
        for name in files[previous]:
            assert digest(out / name) == data['outputs'][name]
            expected.add(name)
    if {p.name for p in out.iterdir()} != expected:
        raise FileExistsError('Unexpected trial files. Preserve the trial and start a fresh label.')
    for name in files[stage] + [stage + '.json']:
        if os.path.lexists(guard(out / name)):
            raise FileExistsError(name)
    evidence = {}
    if stage == 'create':
        create(out, gear)
    else:
        bpy.ops.wm.open_mainfile(filepath=str(out / (gear + '.blend')), load_ui=False,
                                 use_scripts=False)
        if stage == 'export':
            export(out, parts)
        elif stage == 'audit':
            from Audit import audit
            evidence = audit(out, parts)
        else:
            from Preview import preview
            evidence = preview(out, CAST, FITS, parts)
    assert inputs == {str(p.relative_to(ROOT)): digest(p) for p in sources}
    outputs = {name: digest(out / name) for name in files[stage]}
    assert all((out / name).stat().st_size for name in outputs)
    with (out / (stage + '.json')).open('x', encoding='utf-8') as log:
        json.dump(dict(stage=stage, gear=gear, blender=bpy.app.version_string, inputs=inputs,
                       outputs=outputs, evidence=evidence), log, indent=2)
    print(gear.upper(), stage, 'complete', out)


main()
