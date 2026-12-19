#include <Headers/plugin_start.hpp>
#include <Headers/kern_api.hpp>
#include "guards.hpp"
#include "volume.hpp"
#include "routing.hpp"
#include "usb.hpp"
namespace {
const char *paths[]={"/Library/Extensions/NMXAudio.kext/Contents/MacOS/NMXAudio"};
KernelPatcher::KextInfo target {"com.nullmoth.NMXAudio",paths,1,{true,false,false,false,true}};
const char *off[]={"-nmxvoloff"};
IONotifier *listener;
bool published(void *,void *,IOService *s,IONotifier *) {
    auto uid=OSDynamicCast(OSString,s->getProperty("IOAudioEngineGlobalUniqueID"));
    auto name=OSDynamicCast(OSString,s->getProperty("IOAudioEngineDescription"));
    auto clients=OSDynamicCast(OSNumber,s->getProperty("IOAudioEngineNumActiveUserClients"));
    auto state=OSDynamicCast(OSNumber,s->getProperty("IOAudioEngineState"));
    if (!uid || !name) return true;
    const char *u=uid->getCStringNoCopy();
    const int i=display::port(u);
    if (i<0 || !name->isEqualTo(routing::original(i))) return true;
    if (selected(u) && !(clients && clients->unsigned32BitValue()) &&
        !(state && state->unsigned32BitValue()) &&
        volume::enable(reinterpret_cast<uint8_t *>(s),s->getMetaClass()->getClassSize())) {
        s->setProperty("NMXVolumeEnabled",true);
        SYSLOG("audio","software volume enabled on %s",u);
    }
    routing::publish(s,i);
    return true;
}
void loaded(void *,KernelPatcher &,size_t index,mach_vm_address_t base,size_t size) {
    if (index!=target.loadIndex || listener) return;
    if (!matches(reinterpret_cast<const mach_header_64 *>(base),size)) {
        SYSLOG("audio","unknown NMXAudio UUID or missing header, skipped");
        return;
    }
    routing::start();
    auto dict=IOService::serviceMatching("NMXAudioEngine");
    if (!dict) return;
    listener=IOService::addMatchingNotification(gIOFirstPublishNotification,dict,published,nullptr);
    dict->release();
    if (!listener) SYSLOG("audio","notification registration failed");
}
void begin() {
    realtek::start();
    if (lilu.onKextLoad(&target,1,loaded,nullptr)!=LiluAPI::Error::NoError)
        SYSLOG("audio","failed to register driver callback");
}
}
PluginConfiguration ADDPR(config) {"NMXVolume",parseModuleVersion("1.2.0"),LiluAPI::AllowNormal,
    off,1,nullptr,0,nullptr,0,KernelVersion::Tahoe,KernelVersion::Tahoe,begin};
