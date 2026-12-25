from pathlib import Path
import shutil
import subprocess
import tempfile
from Unity import bake, cell_data, component, documents, read, resources, save, scene, xy


def number(n):
    value = format(float(n), '.9g')
    return value + ('f' if '.' in value or 'e' in value else '.0f')


def points(values):
    return ','.join('{' + number(v['x']) + ',' + number(v['y']) + '}' for v in values)


def curves(source):
    def animation(name):
        return documents(source / 'Animation/Animations' / (name + '.anim'))[7400000][1]
    pounce = animation('Pounce')
    camp = animation('Campfire')
    out = ''
    for key, group, axis in [('shiftX', 'Position', 'x'), ('shiftY', 'Position', 'y'),
                             ('tilt', 'Euler', 'z'), ('stretchX', 'Scale', 'x'), ('stretchY', 'Scale', 'y')]:
        frames = pounce['m_' + group + 'Curves'][0]['curve']['m_Curve']
        entries = []
        for item in frames:
            values = [item['time']] + [item[field][axis] for field in ('value', 'inSlope', 'outSlope')]
            entries.append('{' + ','.join(map(number, values)) + '}')
        out += 'inline constexpr Alpha::Engine::CurveKey ' + key + '[]{' + ','.join(entries) + '};\n'
    atlas = read((source / 'Sprites/Test/Campfire.png.meta').read_text())['TextureImporter']
    sprites = {s['internalID']: int(s['rect']['x'] // s['rect']['width']) for s in atlas['spriteSheet']['sprites']}
    entries = ['{%s,%s}' % (number(item['time']), sprites[item['value']['fileID']])
               for item in camp['m_PPtrCurves'][0]['curve']]
    out += 'inline constexpr Alpha::Engine::SpriteKey fire[]{' + ','.join(entries) + '};\n'
    return out + 'inline constexpr float duration = ' + number(camp['m_AnimationClipSettings']['m_StopTime']) + ';\n'


def heights(source, dest, tilemap):
    tiles = resources(source / 'Sprites', '*.asset')
    names = []
    for ref in tilemap['m_TileAssetArray']:
        guid = ref['m_Data'].get('guid')
        names.append(tiles[guid][0].stem if guid in tiles else '')
    left, bottom = xy(tilemap['m_Origin'])
    w, h = xy(tilemap['m_Size'])
    data = [f'{w} {h}']
    grid = [0] * (w * h)
    for x, y, tile in cell_data(tilemap):
        name = names[tile['m_TileIndex']]
        height = next((i for i in range(8) if str(i) in name), 255)
        kind = next((i for i, k in enumerate(('RB', 'LT', 'RT', 'LB'), 2) if 'Diagonal' + k in name), 0)
        grid[(y - bottom) * w + x - left] = height + (kind << 8)
        data.append(' '.join(map(str, [x-left, y-bottom, height, kind])))
    with tempfile.TemporaryDirectory() as temp:
        exe = Path(temp) / 'height'
        subprocess.run(['c++', '-std=c++20', Path(__file__).with_name('Heightmap.cpp'), '-lpng', '-o', exe], check=True)
        subprocess.run([exe, dest / 'materials/heightmap.png'],
                       input='\n'.join(data), text=True, check=True)
    save(dest / 'materials/heightmap.json', dict(realWidth=w, realHeight=h, worldMinX=left, worldMinY=bottom,
                                                   assetPath='materials/heightmap.png'))
    return (f'inline constexpr unsigned short cells[]{{' + ','.join(map(str, grid)) + '};\n'
            f'inline constexpr Alpha::Engine::HeightField2D terrain{{{left},{bottom},{w},{h},cells}};\n')


def view_settings(obj, origin_y=120):
    cam = obj['Camera']
    c = cam['m_BackGroundColor']
    return component('View2D', originY=origin_y, halfHeight=cam['orthographic size'], r=c['r'], g=c['g'], b=c['b'],
                     cameraZ=obj['Transform']['m_LocalPosition']['z'], sky=int(cam['m_ClearFlags']==1),
                     fov=0 if cam['orthographic'] else cam['field of view'])


def samples(source, dest, compiler):
    material = dest / 'materials'
    for image in ['Shroom', 'Campfire']:
        shutil.copyfile(source / 'Sprites/Test' / (image + '.png'), material / (image + '.png'))
        save(material / (image + '.mat'), dict(texture=f'materials/{image}.png', blend='alpha',
                                               filter='nearest', scaleU=1/7 if image == 'Campfire' else 1))
    save(material / 'Square.mat', dict(blend='alpha', a=1.0))
    lit = read((source / 'Materials/TestSpriteLitMat.mat.meta').read_text())['guid']
    animation = curves(source)
    for file in ['Test/TestMole', 'Test/TestEnem', 'Test/TestAsuart', 'SampleScene']:
        path = source / 'Scenes' / (file + '.unity')
        nodes = scene(path)
        ids = {o['GameObject']['m_Component'][0]['component']['fileID']: i for i, o in enumerate(nodes, 1)}
        result = []
        for index, o in enumerate(nodes, 1):
            name = o['GameObject']['m_Name']
            transform = o.get('Transform', o.get('RectTransform'))
            parent = ids.get(transform['m_Father']['fileID'], 0)
            x, y = xy(transform['m_LocalPosition'])
            if 'RectTransform' in o:
                x = y = 0
            owner = parent
            seen = set()
            while owner:
                if owner in seen:
                    raise ValueError('Cyclic hierarchy')
                seen.add(owner)
                t = nodes[owner-1].get('Transform')
                if not t:
                    break
                dx, dy = xy(t['m_LocalPosition'])
                x, y = x + dx, y + dy
                owner = ids.get(t['m_Father']['fileID'], 0)
            parts = []
            texture = 'Empty'
            w = h = .1
            role = 'Block'
            if 'Camera' in o:
                parts.append(view_settings(o))
            if 'SpriteRenderer' in o:
                material_id = o['SpriteRenderer']['m_Materials'][0].get('guid')
                if material_id == lit:
                    parts.append(component('LitSprite'))
            if 'BoxCollider2D' in o:
                w, h = xy(o['BoxCollider2D']['m_Size'])
                texture = 'Shroom'
                if 'Rigidbody2D' in o:
                    role = 'Player'
                    parts.append(component('PlayerBody', width=w, height=h,
                                           offsetX=x-(round(160+x*10)-160)/10,
                                           offsetY=y-(120-round(120-y*10))/10))
                else:
                    dx, dy = xy(o['BoxCollider2D']['m_Offset'])
                    parts.append(component('Obstacle', x=dx, y=dy, width=w, height=h, capsule=0))
                    parts.append(component('Interactive', range=.02))
            if name == 'ShroomSprite':
                texture, w, h = 'Shroom', .5, .5
                parts.append(component('Pounce'))
            if name == 'Square':
                texture, w, h = 'Square', 10, 10
            if name == 'Campfire_0':
                texture, w, h = 'Campfire', 1, 1
                parts.append(component('Campfire', offset=.37))
            if name == 'Canvas' and path.stem == 'TestMole':
                parts.append(component('DialoguePanel', autoStart=1))
            if 'Tilemap' in o:
                animation += heights(source, dest, o['Tilemap'])
                textures = {guid: (png, data['TextureImporter'])
                            for guid, (png, data) in resources(source / 'Sprites', '*.png').items()}
                texture = 'HeightLayer'
                _, _, w, h = bake(o['Tilemap'], texture, compiler, textures, material)
                w, h = min(w, 32), min(h, 24)
                save(material / 'HeightLayer.mat', dict(texture='materials/HeightLayer.png', filter='nearest',
                                                         blend='alpha', a=o['Tilemap']['m_Color']['a']))
                parts.append(component('HeightLayer'))
            for script in o.get('scripts', []):
                if (script.get('m_EditorClassIdentifier') or '').endswith('.TextMeshPro'):
                    parts.append(component('InteractionText', offset=transform['m_AnchoredPosition']['y'],
                                           size=script['m_fontSize']))
                if 'maxSpeed' in script:
                    parts.append(component('PlayerInput', player=0))
                    parts.append(component('Movement', speed=script['maxSpeed'], acceleration=script['maxAcceleration'],
                                           deceleration=script['linearDeacceleration']))
                if 'followType' in script:
                    zone = 2 * script['quadSideRelative']
                    if not o['Camera']['orthographic'] and script['target']['fileID'] in ids:
                        target = nodes[ids[script['target']['fileID']]-1]
                        z = target['Transform']['m_LocalPosition']['z']
                        depth = abs(z - transform['m_LocalPosition']['z'])
                        zone *= abs(z) / max(depth, .001)
                    parts.append(component('CameraFollower', mode=script['followType'], deadZone=zone,
                                smoothSpeed=5, deadZoneSpeed=1))
                if '_selectionMode' in script:
                    parts.append(component('Interactor', mode=script['_selectionMode'], radius=script['_interactionRange']))
                if 'waypoints' in script:
                    animation += 'inline constexpr Alpha::Engine::Point2D path[]{' + points(script['waypoints']) + '};\n'
                    parts.append(component('FollowPath', speed=script['speed'], rotate=script['faceMovementDirection'],
                                           turnSpeed=script['turnSpeed']))
                if 'm_LightType' in script:
                    c = script['m_Color']
                    parts.append(component('Light2D', kind=script['m_LightType'], r=c['r'], g=c['g'], b=c['b'],
                                           intensity=script['m_Intensity'], inner=script['m_PointLightInnerRadius'],
                                           radius=script['m_PointLightOuterRadius']))
                    if script['m_LightType'] == 1:
                        animation += 'inline constexpr Alpha::Engine::Point2D polygon[]{' + points(script['m_ShapePath']) + '};\n'
                if 'angleOffsetDegrees' in script:
                    parts.append(component('LightCone', angleOffset=script['angleOffsetDegrees'], width=1, radius=5))
                if 'radiusAmplitude' in script:
                    parts.append(component('Flicker', radiusDelta=script['radiusAmplitude'],
                                           intensityDelta=script['intensityAmplitude'], rate=script['noiseSpeed']*script['noiseScale'],
                                           secondary=script['secondaryNoiseMix']))
                    parts.append(component('Light2D', kind=3, r=1, g=.45, b=.1, intensity=2, inner=0, radius=2.5))
            if not o['GameObject']['m_IsActive']:
                parts.append(component('Inactive', value=1))
            if texture == 'Empty':
                parts.append(component('Group'))
            px, py = x*10+160, 120-y*10
            parts.append(component('SpriteOffset', dx=px-round(px), dy=py-round(py), dw=w*10-round(w*10), dh=h*10-round(h*10), z=transform['m_LocalPosition']['z']))
            result.append(dict(id=index, parent=parent, name=name, role=role, x=round(px), y=round(py),
                               width=round(w*10), height=round(h*10), color='#ffffff',
                               material='materials/' + texture + '.mat', components=parts))
        if path.stem == 'TestMole':
            prefab = source / 'Scripts/UI/Dialogue/Prefabs/DialogueSystem.prefab'
            data = scene(prefab)[0]
            panel = next(o for o in result if o['name'] == 'Canvas')
            binding = next(c for c in panel['components'] if c['type'] == 'DialoguePanel')
            panel['components'].remove(binding)
            result.append(dict(id=len(result)+1, parent=0, name=data['GameObject']['m_Name'], role='Block',
                               x=160, y=120, width=1, height=1, color='#ffffff', material='materials/Empty.mat',
                               components=[component('Group'), binding]))
        yield dict(name=path.stem, objects=result)
    compiled = dest.parent / 'src/data'
    compiled.mkdir(parents=True, exist_ok=True)
    (compiled / 'Clips.inc').write_text(animation)
