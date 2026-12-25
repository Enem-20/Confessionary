from Unity import documents, bake, component, read, save, scene, xy, write_scenes
from Samples import samples, view_settings
from pathlib import Path
import json
import shutil
import struct
import subprocess
import sys
import tempfile

source = Path(sys.argv[1]) / 'Assets'
dest = Path(sys.argv[2])
materials = dest / 'materials'
materials.mkdir(exist_ok=True, parents=True)
(dest / 'dialogues').mkdir(exist_ok=True)
languages = ['ru', 'en']
save(dest / 'dialogue.json', dict(entry='hello_friend', layout='ui/Dialogue.ui.json', font='ui/LiberationSans.fnt',
                                  preview=2,
                                  profiles=[dict(locales=['dialogues/confessions.en.json', 'dialogues/confessions.ru.json'],
                                                 requireEntry=True, sentences=1, minReplies=1, maxReplies=3,
                                                 actions=['forgive', 'banish'])],
                                  locales=[dict(name=lang, path=f'dialogues/{lang}.json') for lang in languages]))
for language in languages:
    shutil.copyfile(source / f'Resources/dialogues_test_{language}.json', dest / f'dialogues/{language}.json')


textures = {}
for meta in (source / 'Resources').glob('*.png.meta'):
    info = read(meta.read_text())
    textures[info['guid']] = (meta.with_suffix(''), info['TextureImporter'])
church = scene(source / 'Scenes/Church.unity')
scripts = {item['m_EditorClassIdentifier'].split('::')[-1]: item
           for obj in church for item in obj.get('scripts', [])}
traces = scripts['ChurchTraces']
sites = {site['anchor']['fileID']: (i, site) for i, site in enumerate(traces['_sites'])}


def confessions():
    path = source / 'Resources/DialogueSystem'
    data = documents(path / 'Confessions.asset')
    ids = [ref['fileID'] for ref in data[11400000][1]['nodes']]
    names = {i: data[i][1]['m_Name'] for i in ids}
    for language in languages:
        def line(item):
            return next(t['value'] for t in item['locals'] if t['key'] == language)
        nodes = []
        for i in ids:
            node = data[i][1]
            options = []
            for reply in node['replies']:
                option = dict(text=line(reply))
                if reply['action']:
                    option['action'] = {1: 'forgive', 2: 'banish'}[reply['action']]
                else:
                    option['id'] = names[reply['next']['fileID']]
                    other = reply['impostorNext']['fileID']
                    if other:
                        option['alternate'] = names[other]
                options.append(option)
            nodes.append(dict(id=names[i], characterId='visitor', entry=bool(node['entry']),
                              sentences=[line(node)], options=options))
        save(dest / f'dialogues/confessions.{language}.json',
             dict(characters=[dict(id='visitor', name='Visitor')], nodes=nodes))
    (dest / 'ui').mkdir(exist_ok=True)
    localization = json.loads((path / 'UI_ru.json').read_text(encoding='utf-8-sig'))
    save(dest / 'ui/Language.ru.json', {entry['en']:entry['text'] for entry in localization['entries']})


confessions()
transforms = {o['GameObject']['m_Component'][0]['component']['fileID']: o for o in church}


def world(obj):
    parent = obj['Transform']['m_Father']['fileID']
    x, y = xy(obj['Transform']['m_LocalPosition'])
    px, py = world(transforms[parent]) if parent else (0, 0)
    return x + px, y + py


def material(name, **params):
    save(materials / (name + '.mat'), params)
    return 'materials/' + name + '.mat'


def surface(name, **kwargs):
    return material(name, texture='materials/' + name + '.png', blend='alpha', filter='nearest', **kwargs)


def placement(name, index, parent, x, y, w, h, order, mat, parts, role='Block'):
    values = [160 + x * 10, 155 - y * 10, w * 10, h * 10]
    px, py, width, height = map(round, values)
    offsets = [v - round(v) for v in values]
    if order is not None:
        parts.append(component('ChurchSprite', order=order, dx=offsets[0], dy=offsets[1],
                               dw=offsets[2], dh=offsets[3]))
    else:
        parts.append(component('Group'))
    return dict(name=name, id=index, parent=parent, role=role, x=px, y=py, width=width, height=height,
                color='#ffffff', material=mat, components=parts)


def build(compiler):
    result = []
    nodes = list(transforms.items())
    ids = {t: i for i, (t, _) in enumerate(nodes, 1)}
    group = material('Empty', a=0.0, blend='alpha')
    for t, o in nodes:
        parent = o['Transform']['m_Father']['fileID']
        name = o['GameObject']['m_Name']
        x, y = world(o)
        w, h, order, mat = .1, .1, None, group
        parts = []
        if 'Camera' in o:
            parts.append(view_settings(o, 155))
        if 'Tilemap' in o:
            x, y, w, h = bake(o['Tilemap'], name, compiler, textures, materials)
            order = -20 if name == 'Floor' else -10
            mat = surface(name)
        if name == 'Player':
            m, f, v = scripts['Movement'], scripts['CameraFollower'], scripts['CharacterVision']
            parts += [component('PlayerInput', player=0),
                      component('Movement', speed=m['maxSpeed'], acceleration=m['maxAcceleration'],
                                deceleration=m['linearDeacceleration']),
                      component('PlayerBody', width=.44, height=.44, radius=.22,
                                offsetX=x-(round(160+x*10)-160)/10,
                                offsetY=y-(155-round(155-(y+17/16)*10))/10),
                      component('CameraFollower', mode=f['followType'], deadZone=f['quadSideRelative'] * 2,
                                smoothSpeed=5, deadZoneSpeed=1),
                      component('Vision', angle=v['_angle'], radius=v['_range'], near=v['_near'],
                                peripheral=v['_peripheral'], eye=v['_offset']['y'])]
            w, h, y, order = 26/16, 36/16, y+17/16, 25
            shutil.copyfile(source / 'Resources/walk_right.png', materials / 'walk_right.png')
            mat = surface('walk_right', scaleU=.125)
        elif 'SpriteRenderer' in o:
            sprite = o['SpriteRenderer']
            src, meta = textures[sprite['m_Sprite']['guid']]
            assert not sprite['m_FlipX'] and not sprite['m_FlipY'] and not sprite['m_DrawMode']
            assert xy(o['Transform']['m_LocalScale']) == (1, 1) and o['Transform']['m_LocalRotation']['w'] == 1
            size = struct.unpack('>II', src.read_bytes()[16:24])
            w, h = (v / meta['spritePixelsToUnits'] for v in size)
            order = sprite['m_SortingOrder']
            shutil.copyfile(src, materials / src.name)
            mat = surface(src.stem)
        for shape in ['BoxCollider2D', 'CapsuleCollider2D']:
            if shape in o and o[shape]['m_Enabled']:
                collider = o[shape]
                dx, dy = xy(collider['m_Offset'])
                sx, sy = xy(collider['m_Size'])
                parts.append(component('Obstacle', x=dx, y=dy, width=sx, height=sy,
                                       capsule=int(shape == 'CapsuleCollider2D')))
        if 'EdgeCollider2D' in o:
            parts.append(component('Boundary'))
            points = o['EdgeCollider2D']['m_Points']
            shape = ',\n'.join('    {%sf, %sf}' % xy(pt) for pt in points)
            compiled = dest.parent / 'src/data'
            compiled.mkdir(parents=True, exist_ok=True)
            (compiled / 'Boundary.inc').write_text(shape + '\n')
        if name == 'BackWall':
            parts.append(component('WindowLight', x=-6.5, y=-2.3, spacing=5, width=1.25,
                                   slope=1.2, drop=8, intensity=.86, height=2.8, openingMask=11))
        if name == 'booth':
            parts.append(component('Interactive', range=1.9))
        if name == 'Church service':
            service = scripts['ConfessionService']
            parts += [component('Spirituality', value=scripts['Spirituality']['_spirituality']),
                      component('Service', visitors=service['_visitors'], minimum=service['_demonsAtFullSpirit'],
                                maximum=service['_demonsAtZeroSpirit'], reward=service['_reward'],
                                penalty=service['_penalty'], streak=service['_blessingStreak'],
                                chance=traces['_leaveChance'], reach=traces['_reach'],
                                brightness=scripts['ChurchLighting']['_brightness'])]
        if t in sites:
            index, site = sites[t]
            px, py = world(o)
            parts.append(component('TraceSite', kind=index, x=px-x+site['offset']['x'],
                                   y=py-y+site['offset']['y'], wall=int(site['wall'])))
        if name.startswith(('church_pew', 'pillar_thin')):
            parts.append(component('ShadowCaster'))
        if name in ('candelabra_0','goblet_0'):
            parts.append(component('Relic', chalice=int(name=='goblet_0')))
        if name.startswith('candlestick') or name.startswith('candelabra'):
            parts.append(component('Candle', brightness=1, seed=ids[t]))
        data = placement(name, ids[t], ids.get(parent, 0), x, y, w, h, order, mat, parts, 'Player' if name == 'Player' else 'Block')
        result.append((order if order is not None else -25, data))
    ordered = [entry for _, entry in sorted(result, key=lambda e:e[0])]
    return dict(scenes=[dict(name='Church', objects=ordered)])


with tempfile.TemporaryDirectory() as temp:
    exe = Path(temp) / 'tiles'
    subprocess.run(['c++', '-std=c++20', str(Path(__file__).with_name('Tilemap.cpp')), '-lpng', '-o', exe], check=True)
    data = build(exe)
    write_scenes(dest, [*data['scenes'], *samples(source, dest, exe)])
    print(len(data['scenes'][0]['objects']), 'objects')
