"""Assemble the sanitized EFI tree. Never mount disks or upload local files."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import plistlib
import shutil
import subprocess
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent


def check(condition, message):
    if not condition:
        raise SystemExit(message)


def verify(efi, manifest):
    actual = {str(p.relative_to(efi)) for p in efi.rglob('*') if p.is_file()}
    check(actual == set(manifest), 'Unexpected file list')
    for name, digest in manifest.items():
        check(sha256((efi / name).read_bytes()).hexdigest() == digest, 'Checksum failed: ' + name)
    oc = efi / 'OC'
    config = plistlib.loads((oc / 'config.plist').read_bytes())
    identity = config['PlatformInfo']['Generic']
    check(not any(identity[k] for k in ('MLB', 'SystemUUID', 'SystemSerialNumber'))
          and identity['ROM'] == bytes(6), 'Expected blank identity')
    for entry in config['Kernel']['Add']:
        kext = oc / 'Kexts' / entry['BundlePath']
        plistlib.loads((kext / entry['PlistPath']).read_bytes())
        if entry['ExecutablePath']:
            check((kext / entry['ExecutablePath']).is_file(), str(kext))
    for folder, entries in [('Drivers', config['UEFI']['Drivers']), ('ACPI', config['ACPI']['Add'])]:
        for entry in entries:
            if entry['Enabled']:
                check((oc / folder / entry['Path']).is_file(), entry['Path'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'out-efi')
    parser.add_argument('--offline', type=Path, help='Folder containing the seven upstream ZIPs named by source key')
    args = parser.parse_args()
    check(not args.output.exists(), 'Output already exists. Choose a new --output directory.')
    sources = json.loads((ROOT / 'sources.json').read_text())
    manifest = json.loads((ROOT / 'efi-files.json').read_text())
    for path in manifest:
        check(not Path(path).is_absolute() and '..' not in Path(path).parts, 'Invalid destination')
    with tempfile.TemporaryDirectory(dir=args.output.parent) as tmp:
        staging = Path(tmp) / 'kit'
        efi = staging / 'EFI'
        for path in manifest:
            src = ROOT / 'OpenCore' / path
            if src.is_file():
                (efi / path).parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(src, efi / path)
        for name, source in sources.items():
            print('Checking', name, flush=True)
            archive = (args.offline or Path(tmp)) / (name + '.zip')
            if not args.offline:
                subprocess.run(['curl', '-q', '--proto', '=https', '--proto-redir', '=https',
                                '-fsSL', '--max-time', '180', '--retry', '2', '-o', str(archive),
                                source['url']], check=True)
            with ZipFile(archive) as z:
                for path, member in source['files'].items():
                    check(path in manifest, 'Unexpected destination')
                    check(z.getinfo(member).file_size < 32 * 1024**2, 'Unexpected file size')
                    data = z.read(member)
                    check(sha256(data).hexdigest() == manifest[path], 'Upstream mismatch: ' + path)
                    target = efi / path
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_bytes(data)
        for path in manifest:
            if '/MacOS/' in path or path.lower().endswith('.efi'):
                (efi / path).chmod(0o755)
        (efi / 'OC/Tools').mkdir(exist_ok=True)
        verify(efi, manifest)
        shutil.copytree(ROOT / 'Notices', staging / 'Notices')
        for filename in ('README.md', 'LICENSE', 'efi-files.json', 'sources.json'):
            shutil.copyfile(ROOT / filename, staging / filename)
        check(not args.output.exists(), 'Output appeared during build')
        staging.rename(args.output)
    print('Verified', len(manifest), 'files in', args.output / 'EFI')
    print('Before booting, set your own SMBIOS identity and itlwm_cc. Read README.md.')


if __name__ == '__main__':
    main()
