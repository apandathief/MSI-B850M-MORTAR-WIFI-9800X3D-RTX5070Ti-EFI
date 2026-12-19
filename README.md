# MSI MAG B850M MORTAR WIFI · Ryzen 7 9800X3D · RTX 5070 Ti

**[直接下载完整 EFI 1.0.0（ZIP）](https://github.com/apandathief/MSI-B850M-MORTAR-WIFI-9800X3D-RTX5070Ti-EFI/releases/download/efi-1.0.0/B850M-MORTAR-WIFI-EFI-1.0.0.zip)** · [发布说明](https://github.com/apandathief/MSI-B850M-MORTAR-WIFI-9800X3D-RTX5070Ti-EFI/releases/tag/efi-1.0.0) · [配置预览](OpenCore/OC/config.plist) · [文件校验表](efi-files.json)

适用于 macOS Tahoe 26.7.3（25G342）和 OpenCore 1.0.9。完整包内含 **EFI/BOOT 和 EFI/OC**，解压即可配置，无需运行组装脚本或另行下载引导组件。请先填写自己的 SMBIOS 身份，再用备用 U 盘测试。系统层 NVIDIA 驱动仍需独立安装。

> **安全提示**　配置保留了测试环境的 AMFI 放宽参数、`csr-active-config = 430A0000`、`SecureBootModel = Disabled` 和调试参数。会降低系统保护，且部分 NVRAM 设置可能在拔掉 U 盘后保留。请先检查配置，备份现有 EFI 与重要数据。若无法接受这些设置，请勿直接使用。

## 硬件与兼容范围

| 项目 | 测试配置 | 注意事项 |
| --- | --- | --- |
| 主板 | 微星 MAG B850M MORTAR WIFI | 其他型号、BIOS 或插槽布局可能需要重做 ACPI、USB 和 PCI 路径 |
| CPU / 内存 | AMD Ryzen 7 9800X3D，8 核 16 线程，48 GB | AMD 内核补丁按 8 个物理核心配置，换 CPU 需核对核心数 |
| 显卡 | NVIDIA GeForce RTX 5070 Ti 16 GB | 核显在配置中禁用。系统层 NullMoth 3.4.1、NMXAudio 1.0.0 需要单独安装 |
| 显示器 | DELL U2725QE，3840 × 2160 | 插件从运行时显示数据读取名称，没有随包提供显示器快照 |
| 音频 | Realtek ALC4080 USB、NVIDIA HDMI/DP | NMXVolume 1.2.0，保留系统原生名称 |
| 网络 | Realtek RTL8126、Qualcomm WCN7850 | RTL812xLucy、WCN7850 beta.4，蓝牙使用内部 USB |
| 存储 | 致态 TiPlus7100 2 TB、1 TB、4 TB | macOS 位于 2 TB 盘，其他用户无需相同盘序或容量 |
| 引导 | OpenCore 1.0.9，MacPro7,1 | 4 张 SSDT、5 个启用的 UEFI 驱动、15 个启用的 Kext，另保留 3 个禁用项 |

已验证原机的 Wi-Fi、蓝牙、iPhone 热点连接、显示器音量调节和基本 Metal 操作。AirDrop 可发现设备，文件传输有成功也有失败。睡眠唤醒、多屏、所有 USB 端口及系统升级未经完整验证。未在其他电脑实机测试。

## 从下载到首次启动

### 1. 下载并解压

选择 Releases 附件 `B850M-MORTAR-WIFI-EFI-1.0.0.zip`，解压后应看到 `EFI/BOOT/BOOTx64.efi`、`EFI/OC/OpenCore.efi` 和 `EFI/OC/config.plist`。GitHub 自动生成的 Source code 压缩包仅用于查看源码和自行组装。

本次更新修正了包内 README 和来源声明中的仓库链接，111 个 EFI 文件保持不变。请以此处的 SHA-256 核对新下载的 ZIP。

```text
b13f1cc25740c609c463c947d7b08ae0bf09d71eb3beccf99a87ef9b57310447
```

<details>
<summary>可选：从源码重新组装同一份 EFI</summary>


下载 [源码 ZIP](https://github.com/apandathief/MSI-B850M-MORTAR-WIFI-9800X3D-RTX5070Ti-EFI/archive/refs/tags/efi-1.0.0.zip) 并解压，在解压目录中打开终端。使用 Python 3.9 或更新版本及 curl，无需第三方 Python 包或管理员权限。

```sh
python3 build_efi.py
```

看到 `Verified 111 files` 后，使用 **out-efi/EFI**。脚本只下载 [sources.json](sources.json) 列出的七个公开 ZIP，从中选取指定文件。它逐个核对 SHA-256、配置引用和身份占位符，无需上传本机信息，也不会挂载或修改磁盘。已存在的输出目录不会被覆盖，可用 `python3 build_efi.py --output another-kit` 另建一份。

网络受限时，按 sources.json 中的 URL 手工下载，依次以对应键名保存为 `amfi.zip`、`ethernet.zip`、`mce.zip`、`oc.zip`、`qwz.zip`、`usb.zip`、`wcn.zip`，再运行 `python3 build_efi.py --offline /path/to/archives`。校验失败时请排查文件版本，勿略过验证。

</details>

### 2. 填写本机身份

用 [ProperTree](https://github.com/corpnewt/ProperTree) 打开解压后的 `EFI/OC/config.plist`。使用 [GenSMBIOS](https://github.com/corpnewt/GenSMBIOS) 或 OpenCore 自带的 macserial 为 MacPro7,1 准备独立身份。已有同机型正常配置的用户可沿用自己的原有身份。

| PlatformInfo → Generic | 应填内容 |
| --- | --- |
| SystemSerialNumber | 本机独有的系统序列号，String |
| MLB | 与机型匹配的主板序列号，String |
| SystemUUID | 独立 UUID，String，可用 uuidgen 生成 |
| ROM | 固定的 6 字节 Data，不能保留全零占位符 |

不要公开填写后的文件。仓库版本已清空上述身份，移除地区码及键盘语言偏好，关闭 OpenCore 敏感数据输出。配置中保留的固定 GUID 是通用 NVRAM 命名空间。

- 在 NVRAM → Add → 7C436110-AB2A-4BBB-A880-FE41995C9F82 → boot-args 末尾添加当地无线地区码，例如中国大陆用 `itlwm_cc=CN`。核对 DeviceProperties 里的 Wi-Fi、核显和网卡 PCI 路径。
- 核对 UTBMap 后再测试。若 Wi-Fi 正常而蓝牙消失，先检查内部 USB 端口。首次排障可暂时移除 `-qcaadv` 和五个 AWDL 参数。不要同时启用备用的 QwzWifi、QwzAirport 和正在使用的 AirportWCN7850。
- EFI 内的 SMCNvidiaGPU 仅用于传感器，不能替代显卡驱动。请先阅读 [NullMoth 3.4.1](https://github.com/nullmoth/nvidia-macos-driver/releases/tag/v3.4.1) 的系统要求。目标系统没有匹配驱动时，不能保证图形加速或正常显示。
- 用 [OpenCorePkg 1.0.9](https://github.com/acidanthera/OpenCorePkg/releases/tag/1.0.9) 同版本的 ocvalidate 检查修改后的**完整**配置。文件清单适用于修改前的模板，填好身份后 config.plist 的哈希会变化。

### 3. 先从备用 U 盘测试

1. 保留独立的可启动回退盘。将配置好的 EFI 目录复制到备用 FAT32 引导分区根目录，确认路径为 `EFI/BOOT/BOOTx64.efi`、`EFI/OC/OpenCore.efi` 和 `EFI/OC/config.plist`，避免多套一层 EFI。
2. 从主板一次性启动菜单选择 UEFI U 盘，进入 OpenCore 后选择已有 macOS。保留原系统盘引导不动。依次检查显示、键鼠、存储、音量、网卡、蓝牙、重启及冷启动。
3. 如果失败，拔掉测试盘，改用原来的引导盘。需要迁移时仅替换已备份目标盘上的 BOOT 与 OC，保留 APPLE、Microsoft 等其他引导目录。不要根据别人的 disk 编号操作自己的磁盘。

### 发布范围

基准为实机 EFI 的 BOOT 和 OC 目录共 111 个文件。107 个与原件字节一致，差异限于 config.plist、UTBMap 的 Info.plist、NMXVolume 的 Info.plist 和重编译的可执行文件。系统维护的 APPLE 更新目录、历史备份、日志、磁盘分区信息和图形驱动安装包不在范围内。当前公开版经过文件校验、配置检查和插件单元测试，尚未用新身份实际启动。

## 仅使用驱动套件

如已有可用的 OpenCore 配置，可只提取下列组件。Drivers.plist 是合并参考片段，**不能覆盖完整 config.plist**。

## 获取驱动

| 文件 | 用途 |
| --- | --- |
| [NMXVolume](NMXVolume/) | 1.2.0 原生名称版源码、测试和[脱敏重编译的插件](NMXVolume/NMXVolume.kext/) |
| [UTBMap](Kexts/UTBMap.kext/) | USBToolBox 端口映射示例，按控制器和端口匹配。部分外置端口未经验证，请按自己的主板重新映射 |
| [Drivers.plist](Drivers.plist) | 15 个已启用的 Kernel → Add 条目及图形、蓝牙、AWDL 参数片段 |
| [upstream.sha256](upstream.sha256) | 实测的第三方 Kext 文件校验值 |
| [assemble.py](assemble.py) | 在新目录离线组装并验证驱动，不访问引导分区 |

从 [WCN7850-macOS beta.4](https://github.com/Marc051297/WCN7850-macOS/releases/tag/v1.0.0-beta.4) 下载包含四个 Kext 的发行 ZIP，保留原压缩包，勿用源码 ZIP。Python 3.9 或更高版本可运行以下命令。

```sh
python3 assemble.py /path/to/beta4.zip
```

默认生成 out/Kexts，包含四个无线组件、NMXVolume、UTBMap 和 SMCNvidiaGPU，终端会列出仍需提供的组件。要复现实测的完整 15 项组合，可将其余八个同版本驱动放在同一目录，再执行以下命令。脚本逐文件校验，版本或文件不符会停止，不会覆盖已有输出目录。

```sh
python3 assemble.py /path/to/beta4.zip --base /path/to/Kexts --output out-full
```

### 单独集成驱动与验证

1. 按 [OpenCore 指南](https://dortania.github.io/OpenCore-Install-Guide/) 先准备适合自己硬件的可启动 EFI。自行配置机型、身份、ACPI、CPU 补丁与安全策略。系统层显卡驱动另行安装。
2. 检查 USB 映射，保证蓝牙与 USB 音频所在端口可用。替换已有同名组件，按 Drivers.plist 的顺序合并条目，不要重复加载。不要同时加载 QwzWifi、QwzAirport 或其他无线网卡驱动来接管同一个设备。
3. 将需要的参数**合并**到自己的 boot-args。按所在地设置 `itlwm_cc`，值为两字母地区码。参考[上游安装说明](https://github.com/Marc051297/WCN7850-macOS/blob/v1.0.0-beta.4/INSTALL.md)，在自己核实的 Wi-Fi PCI 路径设置数字型 `pci-aspm-default = 0`。检查蓝牙 NVRAM 条目的 Add 和 Delete。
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

## 许可与第三方声明

[Notices](Notices/) 保留上游声明。SMCNvidiaGPU 2.6 来自 NullMoth 3.4.1，按 [PolyForm Noncommercial 1.0.0](Notices/NullMoth-3.4.1.txt) 提供，仅限许可允许的用途。Required Notice: Copyright (c) 2026 NullMoth Systems (<https://nullmothsystems.com>)。 [OpenCore](Notices/OpenCorePkg.txt) 和随包的 Acidanthera 组件保留各自的 BSD 许可。第三方组件的版本、来源与授权不受根目录 MIT 许可替代。

原创代码、脚本和文档使用 [MIT](LICENSE)。NMXVolume 链接了 Lilu 插件启动代码，分发时请保留 [Lilu 版权及许可声明](NMXVolume/Lilu-LICENSE.txt)。其余第三方驱动、固件和依赖遵循各自的许可，未随仓库重新授权。无线发行包包含 GPL、MIT 及独立固件条款，详见完整包的 Notices/WCN7850 目录。
