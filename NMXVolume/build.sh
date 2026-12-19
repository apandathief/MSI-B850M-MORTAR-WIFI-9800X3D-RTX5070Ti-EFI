#!/bin/bash
set -eu
cd "$(dirname "$0")"
sdk=${SDK_DIR:-deps/MacKernelSDK}
lilu=${LILU_DIR:-deps/Lilu/Lilu}
out=NMXVolume.kext/Contents/MacOS
mkdir -p "$out" build
python3 generate.py
printf '0\n' > build/test-edid.inc
flags=(-arch x86_64 -mmacosx-version-min=26.5 -mkernel -nostdinc -isystem "$sdk/Headers" -DKERNEL -DKERNEL_PRIVATE -DDRIVER_PRIVATE -DAPPLE -DNeXT -O2 -fno-builtin -fno-common)
clang "${flags[@]}" -c module.c -o build/module.o
for src in plugin.cpp "$lilu/Library/plugin_start.cpp"; do
    clang++ "${flags[@]}" -fapple-kext -std=gnu++17 -fno-rtti -fno-exceptions -isystem "$lilu" -DPRODUCT_NAME=NMXVolume -DMODULE_VERSION=1.2.0 -c "$src" -o "build/$(basename "$src").o"
done
clang++ -arch x86_64 -mmacosx-version-min=26.5 -fapple-kext -nostdlib -Wl,-kext,-no_data_const,-ld_classic -L"$sdk/Library/x86_64" build/*.o -lkmodc++ -lkmod -lcc_kext -o "$out/NMXVolume"
plutil -lint NMXVolume.kext/Contents/Info.plist
clang++ -std=c++17 test.cpp -o build/test
build/test
clang++ -std=c++17 -Wall -Wextra -Werror test-display.cpp -o build/test-display
build/test-display
clang++ -std=c++17 -Wall -Wextra -Werror test-usb.cpp -o build/test-usb
build/test-usb
nm "$out/NMXVolume" | grep _NMXVolume_kern_start
