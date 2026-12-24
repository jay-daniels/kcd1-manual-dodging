"""Package the standalone, non-diagnostic Manual Dodging release."""
from __future__ import annotations
import argparse, hashlib, io, json, pathlib, xml.etree.ElementTree as ET, zipfile

ROOT=pathlib.Path(__file__).resolve().parents[1]
LOADER_HASHES={
 '10 Loader/Bin/Win64/dinput8.dll':'badc560e509eb3dc416b9c0aa9d17541ab297fb38d2fdfae52d9699d8c8aed1b',
 '10 Loader/Bin/Win64/Ultimate_ASI_Loader_LICENSE.txt':'ceca73c504e39084b0b80d2a437aea9988313d1915418d3c629c3e4a8313f5a1',
}

def sha(data:bytes)->str:return hashlib.sha256(data).hexdigest()

def write_zip(path, files):
    with zipfile.ZipFile(path,'w',compression=zipfile.ZIP_DEFLATED) as z:
        for name,data in sorted(files.items()):
            info=zipfile.ZipInfo(name,(1980,1,1,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED
            z.writestr(info,data)
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None and set(z.namelist())==set(files)
        for name,data in files.items(): assert z.read(name)==data

def verify_fomod(config,files):
    root=ET.fromstring(config)
    assert root.findtext('moduleName')=='Manual Dodging 1.0.0 - Native Plugin'
    steps=root.findall('installSteps/installStep');assert len(steps)==2
    checks=[step.find('visible') for step in steps]
    proxy_paths={d.get('file') for d in checks[0]};assert proxy_paths
    assert checks[0].get('operator')=='And' and checks[1].get('operator')=='Or'
    assert {(d.get('file'),d.get('state')) for d in checks[0]}=={(p,'Missing') for p in proxy_paths}
    assert {(d.get('file'),d.get('state')) for d in checks[1]}=={(p,s) for p in proxy_paths for s in ('Active','Inactive')}
    def visible(check,states):
        tests=(states.get(d.get('file'),'Missing')==d.get('state') for d in check)
        return all(tests) if check.get('operator')=='And' else any(tests)
    states=[{}]+[{p:s} for p in proxy_paths for s in ('Active','Inactive')]+[{p:'Active' for p in proxy_paths}]
    for state in states:
        v=[visible(c,state) for c in checks]
        assert sum(v)==1 and v[1]==bool(state)
    for i,step in enumerate(steps):
        group=step.find('optionalFileGroups/group');assert group.get('type')=='SelectExactlyOne'
        plugins=group.findall('plugins/plugin');assert len(plugins)==2 and all(p.find('files') is not None or p.find('conditionFlags') is not None for p in plugins)
        rec=[p for p in plugins if p.find('typeDescriptor/type').get('name')=='Recommended'];assert len(rec)==1
        assert (rec[0].find('files/folder') is not None)==(i==0)
        assert sum(p.find('files/folder') is not None for p in plugins)==1
    for folder in root.iter('folder'):
        assert any(n.startswith(folder.get('source')+'/') for n in files)
    print(f'FOMOD validated: {len(proxy_paths)} proxy names, {len(states)} visibility cases, exactly one recommendation per page')

def main():
    parser=argparse.ArgumentParser();parser.add_argument('loader_archive',type=pathlib.Path);parser.add_argument('build',type=pathlib.Path);args=parser.parse_args()
    build=args.build; output=build/'release';output.mkdir(exist_ok=True)
    manifest=(ROOT/'source/tuning/mod.manifest').read_bytes(); info=ET.fromstring(manifest).find('info');assert info.findtext('name')=='manualdodging' and info.findtext('version')=='1.0.0'
    instruction=(ROOT/'source/INSTALLATION.txt').read_bytes(); changelog=(ROOT/'source/CHANGELOG.txt').read_bytes()
    pak=(build/'manualdodging.pak').read_bytes()
    with zipfile.ZipFile(io.BytesIO(pak)) as z:
        assert z.testzip() is None and z.namelist()==['Libs/Tables/combat/combat_action_perfect_block__manualdodging.xml']
        rows=ET.fromstring(z.read(z.namelist()[0])).findall('table/rows/row');assert len(rows)==42 and all(r.get('action_type_id')=='25' and r.get('input_class_id')=='5' for r in rows)
    data={'mod.manifest':manifest,'Data/manualdodging.pak':pak,'INSTALLATION.txt':instruction,'CHANGELOG.txt':changelog}
    locales=sorted((build/'Localization').glob('*_xml.pak'));assert len(locales)==14
    for p in locales:
        with zipfile.ZipFile(p) as z:
            assert z.testzip() is None and z.namelist()==['text__manualdodging.xml']
            root=ET.fromstring(z.read(z.namelist()[0]));rows=root.findall('.//Row');assert len(rows)==1 and rows[0][0].text=='perk_dodger_desc'
        data['Localization/'+p.name]=p.read_bytes()
    native={'00 Core/Bin/Win64/manual_dodging.asi':(build/'manual_dodging.asi').read_bytes(),'INSTALLATION.txt':instruction,'fomod/ModuleConfig.xml':(ROOT/'source/fomod/fomod/ModuleConfig.xml').read_bytes(),'fomod/info.xml':(ROOT/'source/fomod/fomod/info.xml').read_bytes(),'vortex_override_instructions.json':(ROOT/'source/fomod/vortex_override_instructions.json').read_bytes()}
    loader_name = '10 Loader/Bin/Win64/dinput8.dll'
    license_name = '10 Loader/Bin/Win64/Ultimate_ASI_Loader_LICENSE.txt'
    with zipfile.ZipFile(args.loader_archive) as z:
        # Accept the official x64 archive (or an existing identical distribution).
        matches = [item for item in z.infolist() if item.filename.replace('\\', '/').rsplit('/', 1)[-1].lower() == 'dinput8.dll']
        if len(matches) != 1:
            raise ValueError('Expected exactly one dinput8.dll in the x64 loader archive')
        loader = z.read(matches[0])
    license_bytes = (ROOT / 'source/third_party/Ultimate_ASI_Loader_LICENSE.txt').read_bytes()
    for name, blob in ((loader_name, loader), (license_name, license_bytes)):
        if sha(blob) != LOADER_HASHES[name]:
            raise ValueError(f'Unexpected optional loader asset: {name}')
        native[name] = blob
    assert json.loads(native['vortex_override_instructions.json'])==[{'type':'setmodtype','value':'dinput'}]
    verify_fomod(native['fomod/ModuleConfig.xml'],native)
    for name,files in [('Manual_Dodging_1.0.0.zip',data),('Manual_Dodging_1.0.0_Native.zip',native)]:
        path=output/name;write_zip(path,files);print(f'{path.name}: {sha(path.read_bytes())}')

if __name__=='__main__':main()
