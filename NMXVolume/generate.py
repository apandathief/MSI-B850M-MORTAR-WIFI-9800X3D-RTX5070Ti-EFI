from pathlib import Path
import hashlib, struct, plistlib
driver=Path('/Library/Extensions/NMXAudio.kext/Contents/MacOS/NMXAudio').read_bytes()
if hashlib.sha256(driver).hexdigest()!='61776769f30201caf6aca8d034f912a4b0230277a537808d7987eea8dc29c0d5':
    raise SystemExit('Unverified NMXAudio build')
# Replay the exact single precision divisions used in initHardware.
gain,ratio=struct.unpack_from('<ff',driver,0x352d0)
values=[]
for i in range(100):
    packed=struct.pack('<f',gain)
    values.append(struct.unpack('<I',packed)[0])
    gain=struct.unpack('<f',packed)[0]/ratio
Path('gain.inc').write_text(',\n'.join(map(hex,[0]+values[::-1]))+'\n')
bid='org.hackintosh.audio.NMXVolume'
libs={'com.apple.kpi.'+k:'10.0.0' for k in ['bsd','iokit','libkern','mach','unsupported']}
libs['as.vit9696.Lilu']='1.7.2'
info=dict(CFBundleIdentifier=bid,CFBundleExecutable='NMXVolume',CFBundleName='NMXVolume',
    CFBundleVersion='1.2.0',CFBundleShortVersionString='1.2.0',CFBundlePackageType='KEXT',
    CFBundleInfoDictionaryVersion='6.0',OSBundleRequired='Root',OSBundleLibraries=libs,
    IOKitPersonalities=dict(NMXVolume=dict(CFBundleIdentifier=bid,IOClass='NMXVolume',
    IOMatchCategory='NMXVolume',IOProviderClass='IOResources',IOResourceMatch='IOKit')))
Path('NMXVolume.kext/Contents/Info.plist').write_bytes(plistlib.dumps(info))
