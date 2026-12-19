# Hackintosh 驱动套件 · NMXVolume 与 WCN7850

面向 macOS Tahoe 26.7.3（25G342）与 OpenCore 1.0.9 的驱动配置参考。重点是 NVIDIA 显示器音量控制、Realtek USB 音频、Qualcomm WCN7850 Wi-Fi、蓝牙和 AirDrop。

**这是驱动套件，不能直接作为 EFI 启动。** 请保留现有可启动 EFI 并先用备用 U 盘验证。仓库不含 SMBIOS 身份、主板序列号、ROM、网络凭据、实机显示器快照、ACPI 表或整机配置。不要用 Drivers.plist 覆盖 config.plist。

## 获取驱动

| 文件 | 用途 |
| --- | --- |
| [NMXVolume](NMXVolume/) | 1.2.0 原生名称版源码、测试和[脱敏重编译的插件](NMXVolume/NMXVolume.kext/) |
| [UTBMap](Kexts/UTBMap.kext/) | USBToolBox 端口映射示例，按控制器和端口匹配。部分外置端口未经验证，请按自己的主板重新映射 |
| [Drivers.plist](Drivers.plist) | 14 个已启用的 Kernel → Add 条目及图形、蓝牙、AWDL 参数片段 |
| [upstream.sha256](upstream.sha256) | 实测的第三方 Kext 文件校验值 |
| [assemble.py](assemble.py) | 在新目录离线组装并验证驱动，不访问引导分区 |

从 [WCN7850-macOS beta.4](https://github.com/Marc051297/WCN7850-macOS/releases/tag/v1.0.0-beta.4) 下载包含四个 Kext 的发行 ZIP，保留原压缩包，勿用源码 ZIP。Python 3.9 或更高版本可运行以下命令。

```sh
python3 assemble.py /path/to/beta4.zip
```

默认生成 out/Kexts，包含四个无线组件、NMXVolume 和 UTBMap，终端会列出仍需提供的组件。要复现实测的完整 14 项组合，可将其余八个同版本驱动放在同一目录，再执行以下命令。脚本逐文件校验，版本或文件不符会停止，不会覆盖已有输出目录。

```sh
python3 assemble.py /path/to/beta4.zip --base /path/to/Kexts --output out-full
```

## 集成与验证

1. 按 [OpenCore 指南](https://dortania.github.io/OpenCore-Install-Guide/) 先准备适合自己硬件的可启动 EFI。自行配置机型、身份、ACPI、CPU 补丁与安全策略。此处未提供安装图形驱动需要的系统修改。
2. 检查 USB 映射，保证蓝牙与 USB 音频所在端口可用。替换已有同名组件，按 Drivers.plist 的顺序合并条目，不要重复加载。不要同时加载 QwzWifi、QwzAirport 或其他无线网卡驱动来接管同一个设备。
3. 将需要的参数**合并**到自己的 boot-args。按所在地设置 `itlwm_cc`，例如用实际两字母地区码替代 `XX`。参考[上游安装说明](https://github.com/Marc051297/WCN7850-macOS/blob/v1.0.0-beta.4/INSTALL.md)，在自己核实的 Wi-Fi PCI 路径设置数字型 `pci-aspm-default = 0`。检查蓝牙 NVRAM 条目的 Add 和 Delete。
4. 首次启动建议先省略 `-qcaadv` 和五个参数名包含 `awdl` 的开关。确认普通 Wi-Fi 和蓝牙后，再按片段启用。更新系统前按上游要求先移除 `-qcaadv` 并启动一次。实验性补丁有系统构建号限制。
5. 用与 OpenCore 版本匹配的 ocvalidate 检查合并后的完整配置。保留回退盘。启动后可用以下命令检查加载状态。

```sh
kmutil showloaded | grep -Ei 'WCN7850|NMXVolume|NMXAudio|BlueToolFixup|IntelBTPatcher'
ioreg -l -w0 | grep -E '"QcaContinuityBuildAllowed"|"QwzAWDLRadioBuild"'
ifconfig awdl0
bash NMXVolume/check.sh
```

## NMXVolume 1.2.0

为指定版本 NMXAudio 的 NVIDIA 输出补充软件音量和静音，根据实时 ELD/EDID 识别显示器。Realtek 沿用系统名称。光纤接口隐藏请求可能被 macOS 忽略。公开版本使用通用 Bundle ID，移除了编译机的显示器引导快照，显示器发布前可能短暂显示额外输出。不要同时加载原版和公开版。

仅适配经过检查的 NMXAudio 1.0.0 构建，依赖私有结构及端点编号。驱动构建标识与哈希用于版本检查。硬件布局不同或驱动升级后应重新评估。可用 `-nmxshowall` 跳过显示过滤，或用 `-nmxvoloff` 停用插件处理。无法启动时从备用 EFI 禁用插件。

构建需 macOS、Xcode Command Line Tools、Python 3 和匹配的 NMXAudio。SDK_DIR 指向含 Headers 与 Library 的目录，LILU_DIR 指向含 Headers 与 Library/plugin_start.cpp 的目录。

```sh
cd NMXVolume
git clone https://github.com/acidanthera/MacKernelSDK.git deps/MacKernelSDK
git clone https://github.com/acidanthera/Lilu.git deps/Lilu
git -C deps/Lilu checkout 05001c3997eb2d7f342ebf006068702732710e37
bash build.sh
```

构建会执行软件音量、路由和 USB 接口测试。公开版已编译和运行单元测试，未经单独重启验证。原测试环境中普通 Wi-Fi、蓝牙和 iPhone 热点可连接。AirDrop 有发送成功及失败记录，双向传输、睡眠唤醒和多显示器稳定性仍需验证。

## 上游项目与致谢

| 项目 | 用途及实测版本 |
| --- | --- |
| [OpenCorePkg](https://github.com/acidanthera/OpenCorePkg) · [OcBinaryData](https://github.com/acidanthera/OcBinaryData) · [AMD Vanilla](https://github.com/AMD-OSX/AMD_Vanilla) | 引导、相关资源及 AMD 平台补丁参考 |
| [Lilu](https://github.com/acidanthera/Lilu) · [MacKernelSDK](https://github.com/acidanthera/MacKernelSDK) | Lilu 1.7.3 与插件构建依赖 |
| [VirtualSMC](https://github.com/acidanthera/VirtualSMC) · [WhateverGreen](https://github.com/acidanthera/WhateverGreen) · [RestrictEvents](https://github.com/acidanthera/RestrictEvents) | 1.3.9、1.7.2、1.1.7 |
| [USBToolBox](https://github.com/USBToolBox/kext) · [映射工具](https://github.com/USBToolBox/tool) | USBToolBox 1.2.0 与端口映射 |
| [RTL812xLucy](https://github.com/Mieze/RTL812xLucy) | Realtek 以太网 1.1.302 |
| [OpenCore Legacy Patcher](https://github.com/dortania/OpenCore-Legacy-Patcher) · [Dortania AMD 指南](https://dortania.github.io/OpenCore-Install-Guide/AMD/zen.html) | AMFIPass 1.4.1 和 AppleMCEReporterDisabler 1.2 的相关项目与配置参考 |
| [NullMoth NVIDIA 驱动](https://github.com/nullmoth/nvidia-macos-driver) · [音量问题 #501](https://github.com/nullmoth/nvidia-macos-driver/issues/501) | 图形栈 3.4.1、NMXAudio 1.0.0，需独立安装 |
| [Marc051297/WCN7850-macOS](https://github.com/Marc051297/WCN7850-macOS) | beta.4 配套 AirportWCN7850 0.0.2（w11）、BluetoothWCN7850 1.1.0、BlueToolFixup 2.7.3、IntelBTPatcher 2.5.0 |
| [BrcmPatchRAM](https://github.com/acidanthera/BrcmPatchRAM) · [IntelBluetoothFirmware](https://github.com/OpenIntelWireless/IntelBluetoothFirmware) · [itlwm](https://github.com/OpenIntelWireless/itlwm) | 无线组件的上游项目，组装使用 beta.4 定制版 |
| [f0xeri/qwz-macos](https://github.com/f0xeri/qwz-macos) | 早期对照测试项目，当前组合未启用 |

## 许可

原创代码、脚本和文档使用 [MIT](LICENSE)。NMXVolume 链接了 Lilu 插件启动代码，分发时请保留 [Lilu 版权及许可声明](NMXVolume/Lilu-LICENSE.txt)。其余第三方驱动、固件和依赖遵循各自的许可，未随仓库重新授权。无线发行包包含 GPL、MIT 及独立固件条款，详见发行 ZIP 的 licenses 目录。组装工具会将这些文件一并提取到输出目录。
