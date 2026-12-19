#!/bin/bash
set -eu
expected=61776769f30201caf6aca8d034f912a4b0230277a537808d7987eea8dc29c0d5
file=/Library/Extensions/NMXAudio.kext/Contents/MacOS/NMXAudio
actual=$(shasum -a 256 "$file")
if [[ ${actual%% *} != "$expected" ]]; then
    echo '驱动文件与测试版本不一致，请禁用 NMXVolume 并重新评估。'
    exit 1
fi
ioreg -r -c NMXAudioEngine -lw0 | awk '
/^\+-o / {uid="";enabled=0;hidden=0;live=0;name="";mask="-"}
/"IOAudioEngineGlobalUniqueID" =/ {uid=$NF}
/"IOAudioEngineDescription" =/ {name=$0;sub(/^.* = /,"",name)}
/"IOAudioEngineIsHidden" = Yes/ {hidden=1}
/"NMXVolumeLiveScan" = Yes/ {live=1}
/"NMXVolumeDisplayMask" =/ {mask=$NF}
/"NMXVolumeEnabled" = Yes/ {enabled=1}
/^  [| ]*}/ && uid!="" {
 print uid,name,(enabled?"音量已启用":"音量未干预"),(hidden?"隐藏":"显示"),(live?"已扫描":"未扫描"),"mask="mask
 if(live) scanned++
 if(enabled && uid ~ /NMXAudio:01:00.1\/0.0.[0-3]:out/) n++
 else if(enabled) bad++
 uid=""
}
END {if(!n || bad){print "未确认插件正常生效";exit 1} print "已启用的 NVIDIA 输出数",n;if(!scanned) print "未检测到实时显示器扫描，可能还在运行旧版或使用了 -nmxshowall"}'
echo 'Realtek USB 接口属性（还需核对原生声音菜单）'
ioreg -r -n 'USB Audio' -lw0 | grep -E '"(IOAudioEngineIsHidden|bInterfaceNumber)" =' || true
system_profiler SPAudioDataType | awk '/^        [^ ]/ {name=$0} /Output Channels/ {print name,$0}'
