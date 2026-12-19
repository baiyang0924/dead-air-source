"""Inspect file inventories in a packaged Windows client using the project's UnrealPak."""
from pathlib import Path
import argparse
import csv
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
GAME = 'TidefrontZQ'
EXTENSIONS = set('cpp cc c h hpp cs inl py pyc ps1 bat usf ush pdb obj ilk exp lib gltf glb fbx blend tga psd mov mp4 wav webm zip 7z rar key pem'.split())


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def review(names):
    for entry in names:
        path = Path(entry)
        require(path.suffix.lower().lstrip('.') not in EXTENSIONS, 'Unexpected source or master file '+entry)
        # The stock engine includes this plugin descriptor in shipping builds.
        if entry == 'Engine/Plugins/Tests/InterchangeTests/InterchangeTests.uplugin':
            continue
        require(not re.search(r'(^|/)(Source|Intermediate|Saved|Tests|Tools|Promo|\.work|\.git|Art)(/|$)|xwechat_files|wxid_|[/\\]Users[/\\]|[A-Za-z]:[/\\]', entry, re.I),
                'Unexpected path '+entry)


def run(tool, *args):
    p = subprocess.run([str(tool), *args, '-unattended', '-stdout'], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    log = p.stdout.decode('utf-8-sig', errors='replace')
    require(p.returncode == 0 and 'Error:' not in log, log[-1500:])
    return log


def iostore(tool, path):
    with tempfile.TemporaryDirectory(prefix='inventory-') as work:
        out = Path(work)/'files.csv'
        run(tool, '-ListContainer='+str(path), '-Csv='+str(out))
        with out.open(encoding='utf-8-sig', newline='') as f:
            records = [r['Filename'].removeprefix('../../../') for r in csv.DictReader(f, skipinitialspace=True)]
    require(records, 'No inventory '+str(path))
    review(records)
    return set(records)


def content(tool, windows):
    return iostore(tool, (windows/GAME/'Content'/'Paks'/(GAME+'-Windows.utoc')).resolve(strict=True))


def campus(names):
    return {n for n in names if n.startswith(GAME+'/Content/Promenade/') and n.endswith('.uasset')}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('windows', type=Path, help='Selected Windows directory after extracting a release')
    p.add_argument('--previous', type=Path, help='Previous Windows directory for comparing packaged campus asset names')
    p.add_argument('--engine', type=Path, default=Path(os.getenv('TF_ENGINE', 'F:/UE5/UE_5.9/Engine')))
    args = p.parse_args()
    tool = (args.engine/'Binaries/Win64/UnrealPak.exe').resolve(strict=True)
    windows = args.windows.resolve(strict=True)
    review(f.relative_to(windows).as_posix() for f in windows.rglob('*') if f.is_file())
    packs = windows/GAME/'Content/Paks'
    expect = {GAME+'-Windows'+ext for ext in ('.pak','.ucas','.utoc')} | {'global.ucas','global.utoc'}
    require({f.name for f in packs.iterdir()} == expect, 'Review additional or missing containers')
    info = run(tool, str(packs/(GAME+'-Windows.pak')), '-List')
    listed = re.findall(r'Display: "([^"]+)" offset:', info)
    count = re.search(r'Display: (\d+) files \(', info)
    require(count and len(listed) == int(count[1]) and listed, 'Incomplete PAK listing')
    review(listed)
    iostore(tool, packs/'global.utoc')
    stored = content(tool, windows)
    require(GAME+'/Content/Zhongqiao.umap' in stored, 'Missing school map')
    expected_fields = {GAME+'/'+f.relative_to(ROOT/'Game').as_posix()
                       for f in (ROOT/'Game/Content/Field').rglob('*.uasset')}
    expected_data = {GAME+'/'+f.relative_to(ROOT/'Game').as_posix()
                     for f in (ROOT/'Game/Content/FieldData').rglob('*') if f.is_file()}
    require(expected_fields and expected_fields <= stored, 'Missing game assets '+str(expected_fields-stored))
    require(expected_data and expected_data <= set(listed), 'Missing game data '+str(expected_data-set(listed)))
    maps = campus(stored)
    require(maps, 'Missing campus inventory')
    if args.previous:
        before = campus(content(tool, args.previous))
        require(before == maps, 'Changed cooked campus inventory '+str(before.symmetric_difference(maps)))
        print('Previous and current cooked campus asset names match', len(maps))
    print('Windows / PAK / IoStore filename check PASS')
    print(len(listed), 'PAK entries,',len(expected_fields),'field assets,', len(expected_data),'runtime data files,', len(maps),'cooked campus assets')


if __name__ == '__main__':
    main()
