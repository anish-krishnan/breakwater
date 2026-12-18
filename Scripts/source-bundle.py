"""Create a portable source snapshot without signing information or Unreal binaries."""
from pathlib import Path
import argparse
import zipfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, default=root / 'BuildOutput' / 'Breakwater-Waterfront-source.zip')
out = parser.parse_args().output
out.parent.mkdir(exist_ok=True)
include = ('Source', 'Scripts', 'Tests', 'Preview', 'Content/Python', 'Content/Crowd',
           'Build/Type', 'Build/Surfaces', 'Build/Crowd', 'Build/Lighting', 'Content/Lighting')
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=1) as z:
    for folder in include:
        for file in sorted((root / folder).rglob('*')):
            if not file.is_file() or 'xcuserdata' in file.parts or '__pycache__' in file.parts or file.name.startswith('.'):
                continue
            z.write(file, file.relative_to(root))
    for name in ('Breakwater.uproject','WHARF.md','README.md','DEVELOPMENT.md','Config/DefaultGame.ini','Config/DefaultDeviceProfiles.ini','Config/Mac/MacEngine.ini','Config/DefaultInput.ini','Build/T_Sunset.tga'):
        z.write(root / name,name)
    ini=(root/'Config/DefaultEngine.ini').read_text().split('[/Script/AndroidFileServerEditor.')[0]
    clean = [line.replace('com.anishkrishnan','com.example') for line in ini.splitlines()
             if not line.startswith(('CodeSigningTeam=', 'IOSTeamID='))]
    z.writestr('Config/DefaultEngine.ini','\n'.join(clean)+'\n')
with zipfile.ZipFile(out) as z:
    assert z.testzip() is None
    for file in ('Source/Breakwater/IOS/AppleTV_UPL.xml', 'Source/Breakwater/IOS/AppleTV.mm',
                 'Source/Breakwater/Runoff.h','Source/Breakwater/TireSpray.h','Tests/RunoffTests.cpp',
                 'Content/Python/runoff.py','Scripts/StreetLight.inl','Source/Breakwater/DisplayRoute.h', 'Source/Breakwater/Encounters.h', 'Tests/EncounterTests.cpp', 'Source/Breakwater/Orbit.h', 'Source/Breakwater/PlayerGait.h',
                 'Source/Breakwater/VehicleFinish.h', 'Source/Breakwater/FacadeDetail.h',
                 'Source/Breakwater/DrivingControls.h', 'Source/Breakwater/OnFoot.h', 'Source/Breakwater/StreetWear.h', 'Tests/CheckAirPlay.py'):
        assert z.getinfo(file).file_size>0
    assert not any(k in z.read('Config/DefaultEngine.ini') for k in
                   (b'SecurityToken=', b'IOSTeamID=', b'CodeSigningTeam='))
    assert z.getinfo("Build/Crowd/T_Tailor.tga").file_size == 18+1024*1024*4
    assert z.getinfo("Build/Crowd/T_Groom.tga").file_size == 18+512*512*4
    for item in ("Source/Breakwater/Interiors.h", "Source/Breakwater/Complexion.h",
                 "Scripts/Groom.cpp","Tests/ComplexionTests.cpp","Content/Lighting/Hardware.bwl"):
        assert z.getinfo(item).file_size > 0
    assert sum(x.endswith('.bwl') for x in z.namelist())==13
    for part in ('Solid','Hardware','Panes','Street','Paving'):
        assert z.getinfo(f'Content/Lighting/Wharf{part}.bwl').file_size>8
    for name in ('Scripts/WharfMirror.inl','Scripts/wharf-cast.py','Content/Python/wharf_glass.py',
                 'Build/Surfaces/Kloofendal.hdr','Content/Lighting/WharfActors.bwp',
                 'Content/Lighting/WharfSunset.bws'):
        assert z.getinfo(name).file_size>0
    assert z.getinfo('Build/Lighting/T_WharfFigures.tga').file_size==18+2048*4096*4
    assert z.getinfo('Build/Lighting/T_WharfMirror.tga').file_size==18+4096*2048*4
    assert z.getinfo('Build/Lighting/T_WharfType.tga').file_size==18+4096*4096*3
    assert z.getinfo('Content/Lighting/WharfTypography.txt').file_size>50000
    assert sum(p.startswith('Build/Type/') and p.endswith('.ttf') for p in z.namelist())==16
    assert z.getinfo('Build/Lighting/T_WharfPlumage.tga').file_size==18+512*512*3
    assert z.getinfo('Build/Lighting/T_WharfPrints.tga').file_size==18+1024*1024*3
    assert z.getinfo('Build/Lighting/T_WharfVapour.tga').file_size==18+256*256*3
    assert z.getinfo('Build/Lighting/T_WharfScuff.tga').file_size==18+2048*2048*3
    assert z.getinfo("Build/Crowd/T_Cornea.tga").file_size==18+256*128*3
    assert z.getinfo("Content/Lighting/Actors.bwp").file_size==580697
    assert z.getinfo("Content/Lighting/Sunset.bws").file_size == 8 + 1536 * 384 * 2
    for item in ("Scripts/scan-riprap.py", "Scripts/frame-report.py", "Scripts/SolarVisibility.inl",
                 "Source/Breakwater/RiprapProfiles.inl", "Source/Breakwater/WetStreet.inl",
                 "Source/Breakwater/PhoneReplay.h", "Source/Breakwater/FacialDetail.h",
                 "Source/Breakwater/StaticCorners.h", "Source/Breakwater/Optics.h",
                 "Source/Breakwater/ReplayStill.h", "Tests/ReplayStillTests.cpp"):
        assert z.getinfo(item).file_size > 0
    assert z.getinfo("Build/Lighting/T_CarSky.tga").file_size>0
    assert sum(x.endswith('.bwc') for x in z.namelist())==10
    for i in range(10):
        for suffix in ('', '_N', '_ORM'):
            assert z.getinfo(f'Build/Crowd/T_Walker{i}{suffix}.jpg').file_size > 0
    for material in ("Tarmac","Belgian","Promenade","SheetMetal","Patina"):
        for suffix in ("Color","Roughness","NormalDX"):
            assert z.getinfo(f"Build/Surfaces/T_{material}_{suffix}.jpg").file_size>0
    assert z.getinfo("Build/Lighting/T_Depressions.tga").file_size==18+2048*512*3
    assert z.getinfo("Build/Lighting/T_StreetSky.tga").file_size==18+2048*1024*3
    print(out.name,len(z.namelist()),'files',out.stat().st_size,'bytes. CRC verified.')
