"""Build an offline driver directory. Never writes a boot partition."""
import argparse
from hashlib import sha256
from pathlib import Path
import plistlib
import shutil
import zipfile

ROOT = Path(__file__).resolve().parent
ARCHIVE = '544807c016edfa90df71677f898df7a09e2ad3c735e787e374d10c735de0ad4d'
PREFIX = 'WCN7850-macOS-1.0.0-beta.4/'
WIRELESS = {'BlueToolFixup.kext', 'IntelBTPatcher.kext',
            'BluetoothWCN7850.kext', 'AirportWCN7850.kext'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path, help='WCN7850 beta.4 release ZIP')
    parser.add_argument('--base', type=Path, help='Directory of the other upstream kexts')
    parser.add_argument('--output', type=Path, default=ROOT / 'out')
    args = parser.parse_args()
    if sha256(args.archive.read_bytes()).hexdigest() != ARCHIVE:
        parser.error('Unexpected ZIP checksum. Use the beta.4 release asset.')
    entries = plistlib.loads((ROOT / 'Drivers.plist').read_bytes())['Kernel']['Add']
    files = {}
    with zipfile.ZipFile(args.archive) as z:
        for line in (ROOT / 'upstream.sha256').read_text().splitlines():
            digest, path = line.split('  ', 1)
            if path.split('/')[0] in WIRELESS:
                data = z.read(PREFIX + path)
            elif args.base:
                data = (args.base / path).read_bytes()
            else:
                continue
            if sha256(data).hexdigest() != digest:
                parser.error('Unexpected upstream file: ' + path)
            files[path] = data
        for item in z.namelist():
            if item.startswith(PREFIX + 'licenses/') and not item.endswith('/'):
                files['licenses/' + Path(item).name] = z.read(item)
    # A new directory only. Never merge into an existing installation.
    args.output.mkdir(exist_ok=False)
    dest = args.output / 'Kexts'
    for path, data in files.items():
        target = (args.output if path.startswith('licenses/') else dest) / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        if '/MacOS/' in path:
            target.chmod(0o755)
    for name, parent in [('NMXVolume.kext', 'NMXVolume'), ('UTBMap.kext', 'Kexts'),
                         ('SMCNvidiaGPU.kext', 'OpenCore/OC/Kexts')]:
        shutil.copytree(ROOT / parent / name, dest / name)
    shutil.copy(ROOT / 'NMXVolume/Lilu-LICENSE.txt', args.output)
    shutil.copytree(ROOT / 'Notices', args.output / 'Notices')
    shutil.copy(ROOT / 'LICENSE', args.output)
    shutil.copy(ROOT / 'Drivers.plist', args.output)
    for entry in entries:
        kext = dest / entry['BundlePath']
        if not kext.exists() and not args.base:
            print('Supply separately:', kext.name)
            continue
        plistlib.loads((kext / entry['PlistPath']).read_bytes())
        if entry['ExecutablePath'] and not (kext / entry['ExecutablePath']).is_file():
            raise SystemExit('Missing executable in ' + kext.name)
    print('Driver directory ready. Review USB mapping before installation.')


if __name__ == '__main__':
    main()
