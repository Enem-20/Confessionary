from Unity import widgets_from, scene
from pathlib import Path
import shutil
import sys

source = Path(sys.argv[1]) / 'Assets'
assets = Path(sys.argv[2])
builtin = Path(sys.argv[3])
prefabs = source / 'Scripts/UI/Dialogue/Prefabs'
ui = assets / 'ui'
ui.mkdir(parents=True, exist_ok=True)


font = source / 'TextMesh Pro/Fonts'
shutil.copyfile(font / 'LiberationSans - OFL.txt', ui / 'LiberationSans-OFL.txt')
scaler = next(s for obj in scene(source / 'Scenes/Test/TestMole.unity') if 'Canvas' in obj
              for s in obj['scripts'] if 'm_UiScaleMode' in s)
widgets_from([prefabs / 'DialoguePanel.prefab', prefabs / 'DialogueOptionButton.prefab'],
             ui, 'Dialogue', font / 'LiberationSans.ttf', builtin, scaler)
