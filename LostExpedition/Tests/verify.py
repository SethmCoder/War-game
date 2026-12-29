"""Offline tests. No Unreal installation or project writes required."""
import json
import sys
from pathlib import Path
import re
import subprocess
import tempfile
import wave
import struct
from PIL import Image

root = Path(__file__).resolve().parents[1]
art = root/'Art'
assert json.loads((root/'LostExpedition.uproject').read_text())['EngineAssociation']=='5.5'
for path in art.glob('*.py'):
    compile(path.read_text(), str(path), 'exec')
for name in ['concrete','forest_floor']:
    assert 'CC0' in (art/name/'LICENSE.md').read_text()
    for channel in ['diff','rough','nor_gl']:
        with Image.open(art/name/(name+'_'+channel+'_1k.jpg')) as image:
            image.load()
            assert image.size==(1024,1024)
            assert len(set(image.convert('L').getdata()))>20
for name in ['Vale','Officer','Machinist','Colonel','LabNote','Impact','Blade','Pattern','Receiver','Carbine','Step','LeafStep','Canopy','Breakers','Monsoon','Propeller']:
    # A development handoff omits the five uncleared recordings and inventory rows.
    if name in {'Vale','Officer','Machinist','Colonel','LabNote'} and not (art/(name+'.wav')).exists():
        continue
    with wave.open(str(art/(name+'.wav')),'rb') as clip:
        assert clip.getparams()[:3]==(1,2,24000)
        samples=struct.unpack('<%dh'%clip.getnframes(),clip.readframes(clip.getnframes()))
        assert 1000<max(map(abs,samples))<32767
        if name in ('Canopy','Breakers','Monsoon','Propeller'):
            assert len(samples)==24000*12
            assert abs(samples[0]-samples[-1])<max(abs(x-y) for x,y in zip(samples,samples[1:]))
bindings=re.findall(r'ActionName="([^"]+)",Key=(\w+)',(root/'Config/DefaultInput.ini').read_text())
assert len(bindings)==len(set(key for _,key in bindings))
for i in range(8):
    assert 'Cut'+str(i) in dict(bindings)
source=root/'Source/LostExpedition'
cpp='\n'.join(path.read_text() for path in source.glob('*.cpp'))
actions=set(re.findall(r'BindAction\("([^"]+)"',cpp))
assert 'TEXT("Cut%d")' in cpp
actions.update('Cut'+str(i) for i in range(8))
assert actions==set(dict(bindings)), actions.symmetric_difference(dict(bindings))
axes=set(re.findall(r'AxisName="([^"]+)"',(root/'Config/DefaultInput.ini').read_text()))
assert axes==set(re.findall(r'BindAxis\("([^"]+)"',cpp))
subprocess.run([sys.executable,str(root/'Tests/Assets.py')],check=True)
subprocess.run([sys.executable,str(root/'Tests/NamarraArt.py')],check=True)
subprocess.run([sys.executable,str(root/'Tests/CityModels.py')],check=True)
catalog=(source/'ExpeditionAssets.h').read_text()
island=(source/'IslandEnvironment.cpp').read_text()
assert 'ExpeditionAssets::Sounds' in island
for wavepath in art.glob('*.wav'):
    active=wavepath.stem not in {'Vale','Officer','Machinist','Colonel','LabNote'}
    assert ('TEXT("'+wavepath.stem+'")' in catalog)==active
# Source contracts only. These checks do not simulate an Unreal world.
assert {key for action,key in bindings if action=='Interact'}=={'E','ThumbMouseButton','Gamepad_RightShoulder'}
keyboard={action:key for action,key in bindings if not key.startswith('Gamepad_')}
pad={action:key for action,key in bindings if key.startswith('Gamepad_')}
assert keyboard['Map']=='M' and keyboard['Photograph']=='P'
assert keyboard['QuickWheel']=='V' and pad['QuickWheel']=='Gamepad_LeftShoulder'
assert {'Inventory','Tablet','Map','OptionLeft','OptionRight','OptionUp','OptionDown','BeginRaid','Pause'}<=pad.keys()
assert 'SetPause(Name=="Inquiry" || Name=="Title" || Name=="Paused" || Name=="Settings" || Name=="Confirm")' in cpp
assert 'Care::Advance(' in cpp
# Parts 1–3 are played on foot. Old save fields must never enable aircraft access.
runtime='\n'.join(p.read_text() for p in source.iterdir() if p.suffix in ('.cpp','.h') and p.name!='FieldSaveTest.cpp')
for token in ('BoardLift','FlightTick','RestoreFlight','Lift::Step','Lift trainer','Trainer last log','LOWER GEAR','Study flight card','LiftRules.h'):
    assert token not in runtime, token
assert 'Lift card' not in (source/'FieldCatalog.h').read_text()
assert not any(re.search('aircraft|pilot|throttle|flight|landinggear',name,re.I) for name in actions|axes)
assert 'RemoveRetiredCard()' in cpp and 'Save->Records.Flight.Aboard=false' in cpp
assert 'R.File(Key,' in cpp and 'Log.Reviewed.AddUnique' in cpp
assert 'Image.Pixels' in cpp and 'R.Photos.FindOrAdd' in cpp
assert 'StartCityShot(' in cpp and 'Ward->EnableInput(PC)' in cpp
assert 'Aegis::BuildPlatforms(' in cpp and 'Aegis::OnWatch(' in cpp
assert [dict(bindings)['Cut'+str(i)] for i in range(8)]==['I','J','L','K','U','O','N','Comma']
hud=(source/'ExpeditionHUD.cpp').read_text()
pawn=(source/'ExpeditionCharacter.cpp').read_text()
assert 'AExpeditionPickup' not in hud and 'FocusPrompt(Prompt)' in hud
assert 'Execute_GetPrompt' in pawn and 'FocusFrame==GFrameCounter' in pawn
assert 'Execute_Interact' in pawn and 'IsGamePaused(this)' in pawn
assert 'Namarra dossier' not in hud and 'FieldCatalog.h' in hud
assert hud.index('Raid->InScene()')<hud.index('Player->FocusPrompt')
assert 'NotifyHitBoxClick' in hud and 'PC->Activate(BoxName)' in hud
navigation=(source/'PanelNavigation.cpp').read_text()
assert navigation.index('if (Id=="Back")') < navigation.index('if (Panel=="Settings")')
assert 'Panels::ReturnTo(Panel,ReturnPanel,OverlayParent)' in navigation
for name in ('FortFixture','ArchiveDoor','ExpeditionPickup','SeaStation','CitySite','ArchiveGuard'):
    actor=(source/(name+'.cpp')).read_text()
    assert 'GetPrompt_Implementation' in actor and 'Interact_Implementation' in actor, name
assert 'Save->Explored=Explored' in cpp and 'Explored=Save->Explored' in cpp
assert 'Save->EquippedGear=Player->EquippedGear' in cpp and 'Player->SetGear(Save->EquippedGear)' in cpp
disk=(source/'ExpeditionGameInstance.cpp').read_text()
assert 'Save->CampaignEvents=CampaignEvents' in disk and 'CampaignEvents=Save->CampaignEvents' in disk
assert 'Generation<4 ? TEXT("") : Generation==4 ? TEXT("v4_") : TEXT("v5_")' in disk
assert 'Save->Records=Records' in disk and 'Records=Save->Records' in disk
assert 'FieldOps::Sources' in disk and 'Records.Same(Baseline->Records)' in disk
assert 'State->HasCampaignEvent' in (source/'FieldTablet.cpp').read_text()
assert dict(bindings)['Tablet']=='T' and dict(bindings)['SwitchWeapon']=='X'
assert 'Pin(Goal' not in (source/'LocalMap.cpp').read_text() and 'Dist2D(Here,Goal)' not in hud
assert 'SaveGameToSlot(Save,SlotName(Slot,Copy),0)' in disk
assert disk.index('CampaignBridge::Replay(Candidate') < disk.index('Player->SetActorTransform')
assert 'if (ChapterOnly()) Slot+=2' in disk and 'Chapter!=(Slot>=2)' in disk
assert 'LatestSlot(2)' in navigation and 'Raid->StartDeadCalm()' in navigation
assert 'SeaTick(Delta,P)' in cpp and 'SeaRoute::Layout(Zone' in cpp
for text in re.findall(r'"([^"\n]*)"',cpp+'\n'+'\n'.join(p.read_text() for p in source.glob('*.h'))):
    assert not re.search(r'\b(Hale|HALE|Marcus|Daniel Rook|Elena Voss)\b', text), text
assert 'State->ResetTrail()' in (source/'BlackTide.cpp').read_text()
assert 'Baseline=Save' in cpp and 'Save->Inventory = Player->Inventory' in cpp
assert 'Player->Inventory = Save->Inventory' in cpp and 'SetCollected(CollectedPickups.Contains' in cpp
assert 'GetPrompt_Implementation' in (source/'ArchiveDoor.cpp').read_text()
assert 'Pose.bParried' in cpp and 'Pose.CutDirection' in cpp and 'AnimateStride(' in pawn
for key in ('Sensitivity','Volume','InvertPitch','Subtitles','SmoothCamera'):
    assert cpp.count('TEXT("'+key+'")')>=2, key
print('Verified art sources, audio and',len(actions),'actions plus',len(axes),'axes')
flags=['-fsanitize=address,undefined','-fno-sanitize-recover=all'] if '--sanitize' in sys.argv else []
with tempfile.TemporaryDirectory() as tmp:
    for test in sorted((root/'Tests').glob('*.cpp')):
        exe=Path(tmp)/test.stem
        subprocess.run(['clang++',*flags,'-std=c++17','-Wall','-Wextra','-Werror',str(test),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
        print(test.stem,'passed')
