"""Package the standalone, non-diagnostic Manual Dodging release."""
from __future__ import annotations
import argparse, hashlib, io, json, pathlib, xml.etree.ElementTree as ET, zipfile

ROOT=pathlib.Path(__file__).resolve().parents[1]
NATIVE_VERSION = '1.0.1'
STAMINA_CONFIGS = {
    '20 Stamina Enabled/Bin/Win64/manual_dodging.ini': b'[Stamina]\r\nEnabled=1\r\n',
    '21 Stamina Disabled/Bin/Win64/manual_dodging.ini': b'[Stamina]\r\nEnabled=0\r\n',
}


def stamina_payload():
    files = {name: (ROOT / 'source/fomod' / name).read_bytes() for name in STAMINA_CONFIGS}
    if files != STAMINA_CONFIGS:
        raise ValueError('Unexpected stamina installer configuration')
    return files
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

def verify_xml_encoding(data: bytes):
    # Vortex's validator re-encodes XML to UTF-16BE and strips only a
    # double-quoted encoding attribute. Keep the packaged declaration canonical.
    declaration = b'<?xml version="1.0" encoding="utf-8"?>'
    if not data.startswith(declaration):
        raise ValueError('FOMOD XML must begin with a double-quoted UTF-8 declaration, without BOM')
    return ET.fromstring(data.decode('utf-8'))


def verify_fomod(config, files):
    root = verify_xml_encoding(config)
    assert root.findtext('moduleName') == f'Manual Dodging {NATIVE_VERSION} - Native Plugin'
    steps = root.findall('installSteps/installStep')
    assert len(steps) == 2 and all(step.find('visible') is None for step in steps)
    group = steps[0].find('optionalFileGroups/group')
    assert group.get('type') == 'SelectExactlyOne'
    plugins = group.findall('plugins/plugin')
    assert len(plugins) == 2 and all(p.find('files') is not None for p in plugins)
    assert all(p.find('typeDescriptor/type').get('name') == 'Optional' for p in plugins)
    assert plugins[0].get('name') == 'Include Ultimate ASI Loader v10.1.4'
    assert plugins[0].find('files/folder').get('source') == '10 Loader'
    assert plugins[1].get('name') == 'Use existing compatible ASI loader'
    assert plugins[1].find('files/folder') is None
    assert root.find('requiredInstallFiles/folder').get('source') == '00 Core'
    assert not list(root.iter('fileDependency'))
    for folder in root.iter('folder'):
        assert any(n.startswith(folder.get('source') + '/') for n in files)
    stamina = steps[1].find('optionalFileGroups/group')
    assert stamina.get('type') == 'SelectExactlyOne'
    choices = stamina.findall('plugins/plugin')
    assert len(choices) == 2
    assert [p.find('typeDescriptor/type').get('name') for p in choices] == ['Recommended', 'Optional']
    assert [p.find('files/folder').get('source') for p in choices] == ['20 Stamina Enabled', '21 Stamina Disabled']
    assert {name: files[name] for name in STAMINA_CONFIGS} == STAMINA_CONFIGS
    # Every loader/stamina route installs exactly one explicit INI at the same path.
    for loader in plugins:
        for choice in choices:
            installed = {}
            for folder in [root.find('requiredInstallFiles/folder'), *loader.findall('files/folder'), *choice.findall('files/folder')]:
                prefix = folder.get('source') + '/'
                for name, blob in files.items():
                    if name.startswith(prefix):
                        dest = (folder.get('destination').rstrip('/') + '/' + name[len(prefix):]).lstrip('/')
                        assert dest not in installed
                        installed[dest] = blob
            assert 'Bin/Win64/manual_dodging.asi' in installed
            assert installed['Bin/Win64/manual_dodging.ini'] == STAMINA_CONFIGS[choice.find('files/folder').get('source') + '/Bin/Win64/manual_dodging.ini']
            assert ('Bin/Win64/dinput8.dll' in installed) == (loader is plugins[0])
    print('FOMOD validated: four independent loader and stamina routes')


def repack_native(source: pathlib.Path, output: pathlib.Path, native_binary: pathlib.Path):
    """Package a new native build using a verified previous loader distribution."""
    with zipfile.ZipFile(source) as archive:
        if archive.testzip() is not None:
            raise ValueError('Invalid source archive')
        files = {name: archive.read(name) for name in archive.namelist()}
    expected = {
        '00 Core/Bin/Win64/manual_dodging.asi', 'INSTALLATION.txt',
        'fomod/ModuleConfig.xml', 'fomod/info.xml', 'vortex_override_instructions.json',
        *LOADER_HASHES,
    }
    if set(files) != expected:
        raise ValueError('Unexpected native archive layout')
    for name, digest in LOADER_HASHES.items():
        if sha(files[name]) != digest:
            raise ValueError(f'Unexpected loader asset: {name}')
    for name in ('fomod/ModuleConfig.xml', 'fomod/info.xml'):
        files[name] = (ROOT / 'source/fomod' / name).read_bytes()
    files['00 Core/Bin/Win64/manual_dodging.asi'] = native_binary.read_bytes()
    if not files['00 Core/Bin/Win64/manual_dodging.asi'].startswith(b'MZ'):
        raise ValueError('Native build is not a PE binary')
    files['INSTALLATION.txt'] = (ROOT / 'source/INSTALLATION.txt').read_bytes()
    files.update(stamina_payload())
    verify_fomod(files['fomod/ModuleConfig.xml'], files)
    assert verify_xml_encoding(files['fomod/info.xml']).findtext('Version') == NATIVE_VERSION
    if source.resolve() == output.resolve():
        raise ValueError('Installer repack must not overwrite the source archive')
    write_zip(output, files)
    print(f'{output.name}: {sha(output.read_bytes())}')


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('loader_archive', type=pathlib.Path, nargs='?')
    parser.add_argument('build', type=pathlib.Path, nargs='?')
    parser.add_argument('--repack-native', nargs=2, type=pathlib.Path, metavar=('SOURCE', 'OUTPUT'))
    parser.add_argument('--native-binary', type=pathlib.Path)
    args=parser.parse_args()
    if args.repack_native:
        if args.loader_archive or args.build:
            parser.error('--repack-native cannot be combined with a full build')
        if not args.native_binary: parser.error('--repack-native requires an explicitly built --native-binary')
        repack_native(*args.repack_native, args.native_binary)
        return
    if args.native_binary: parser.error('--native-binary requires --repack-native')
    if not args.loader_archive or not args.build:
        parser.error('loader_archive and build are required for a full build')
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
    native.update(stamina_payload())
    verify_fomod(native['fomod/ModuleConfig.xml'],native)
    assert verify_xml_encoding(native['fomod/info.xml']).findtext('Version') == NATIVE_VERSION
    for name,files in [('Manual_Dodging_1.0.0.zip',data),(f'Manual_Dodging_{NATIVE_VERSION}_Native.zip',native)]:
        path=output/name;write_zip(path,files);print(f'{path.name}: {sha(path.read_bytes())}')

if __name__=='__main__':main()
