#pragma once
#include <IOKit/IOMessage.h>
#include <kern/clock.h>
#include <kern/thread_call.h>
#include "display.hpp"
#include "boot.inc"

namespace routing {
static thread_call_t worker;
static IONotifier *arrival,*departure;
static unsigned retries;
static bool busy;
static const char *original(int i) {
    return i<4?"NVIDIA (0x00ab) (HDMI/DP 8ch)":"ATI R6xx (HDMI)";
}
// copyProperty keeps data alive across display detach and power changes.
struct Property {
    OSObject *value;
    Property(IORegistryEntry *r,const char *key):value(r->copyProperty(key)){}
    Property(const Property&)=delete;
    ~Property(){if(value) value->release();}
    unsigned number(unsigned fallback=0) const {
        auto n=OSDynamicCast(OSNumber,value);
        return n?n->unsigned32BitValue():fallback;
    }
    const char *text() const {
        auto s=OSDynamicCast(OSString,value);
        return s?s->getCStringNoCopy():nullptr;
    }
    bool readName(display::Name &name,bool eld) const {
        auto d=OSDynamicCast(OSData,value);
        if(!d) return false;
        auto b=static_cast<const uint8_t *>(d->getBytesNoCopy());
        return eld?name.eld(b,d->getLength()):name.edid(b,d->getLength());
    }
};
static OSIterator *services(const char *name) {
    auto d=IOService::serviceMatching(name);
    if(!d) return nullptr;
    auto it=IOService::getMatchingServices(d);
    d->release();
    return it;
}
static display::Map scan() {
    display::Map map{};
    auto it=services("IODisplay");
    if(!it) {map.uncertain=true;return map;}
    while(auto obj=it->getNextObject()){
        auto panel=OSDynamicCast(IOService,obj);
        if(!panel || panel->isInactive()) continue;
        auto connector=panel->copyParentEntry(gIOServicePlane);
        auto fb=connector?connector->copyParentEntry(gIOServicePlane):nullptr;
        if(connector) connector->release();
        if(!fb) {map.uncertain=true;continue;}
        Property bundle(fb,"CFBundleIdentifier");
        if(bundle.text() && !strcmp(bundle.text(),"com.nullmoth.NVRMFB")){
            display::Name name{};
            if(!Property(fb,"nvda-eld").readName(name,true) &&
               !Property(panel,"IODisplayEDID").readName(name,false)) name={};
            map.add(Property(fb,"IOFBDependentIndex").number(4),name);
        } else map.uncertain=true;
        fb->release();
    }
    if(!it->isValid()) map.uncertain=true;
    it->release();
    return map;
}
static bool renameKey(IORegistryEntry *r,const char *key,const char *name) {
    Property old(r,key);
    if(old.text() && !strcmp(old.text(),name)) return false;
    return r->setProperty(key,name);
}
static void apply(IOService *s,int i,const display::Map &map,bool initial) {
    if(i<0 || i>=8 || s->isInactive()) return;
    const bool active=Property(s,"IOAudioEngineState").number() ||
                      Property(s,"IOAudioEngineNumActiveUserClients").number();
    const bool hide=map.hide(i,active);
    bool changed=false;
    Property hidden(s,"IOAudioEngineIsHidden");
    if(hide && hidden.value!=kOSBooleanTrue)
        changed=s->setProperty("IOAudioEngineIsHidden",true);
    else if(!hide && hidden.value==kOSBooleanTrue) {
        s->removeProperty("IOAudioEngineIsHidden");
        changed=true;
    }
    auto label=map.label(i);
    const char *name=label.text[0]?label.text:original(i);
    changed|=renameKey(s,"IOAudioEngineDescription",name);
    auto device=s->copyParentEntry(gIOServicePlane);
    if(device){
        if(!strcmp(device->getMetaClass()->getClassName(),"NMXAudioDevice")){
            changed|=renameKey(device,"IOAudioDeviceName",name);
            changed|=renameKey(device,"IOAudioDeviceShortName",name);
        }
        device->release();
    }
    if(initial) s->setProperty("NMXVolumeLiveScan",false);
    if(changed && !initial) s->messageClients(kIOMessageServicePropertyChange);
}
static void schedule(unsigned ms) {
    uint64_t deadline;
    clock_interval_to_deadline(ms,1000000,&deadline);
    thread_call_enter_delayed(worker,deadline);
}
static void refresh(thread_call_param_t,thread_call_param_t) {
    if(__atomic_exchange_n(&busy,true,__ATOMIC_ACQUIRE)) {schedule(250);return;}
    auto map=scan();
    unsigned remaining=__atomic_load_n(&retries,__ATOMIC_RELAXED);
    map.confirmedEmpty=!remaining && !map.mask && !map.uncertain;
    // Allow transient disconnects while the display link comes up.
    if((map.mask && !map.uncertain) || !remaining) {
        auto engines=services("NMXAudioEngine");
        if(engines){
            while(auto obj=engines->getNextObject()){
                auto s=OSDynamicCast(IOService,obj);
                if(!s || !s->getProperty("NMXVolumeManaged")) continue;
                Property uid(s,"IOAudioEngineGlobalUniqueID");
                apply(s,display::port(uid.text()),map,false);
                s->setProperty("NMXVolumeLiveScan",true);
                s->setProperty("NMXVolumeDisplayMask",map.uncertain?0U:map.mask,32);
            }
            engines->release();
        }
    }
    if(remaining && __atomic_compare_exchange_n(&retries,&remaining,remaining-1,false,__ATOMIC_RELAXED,__ATOMIC_RELAXED))
        schedule(remaining>3?500:2000);
    __atomic_store_n(&busy,false,__ATOMIC_RELEASE);
}
static void rescan() {
    __atomic_store_n(&retries,6U,__ATOMIC_RELAXED);
    schedule(150);
}
static bool event(void *,void *,IOService *,IONotifier *) {
    rescan();
    return true;
}
static void start() {
    if(checkKernelArgument("-nmxshowall")) return;
    auto d=IOService::serviceMatching("IODisplay");
    if(!d) return;
    worker=thread_call_allocate(refresh,nullptr);
    if(worker){
        arrival=IOService::addMatchingNotification(gIOFirstPublishNotification,d,event,nullptr);
        departure=IOService::addMatchingNotification(gIOTerminatedNotification,d,event,nullptr);
    }
    d->release();
}
static void publish(IOService *s,int i) {
    if(!arrival || !departure || i<0 || i>=8) return;
    display::Map seed{};
    display::Name name{};
    if(seedIndex<4 && name.eld(seedELD,sizeof(seedELD))) seed.add(seedIndex,name);
    apply(s,i,seed,true);
    s->setProperty("NMXVolumeManaged",true);
    rescan();
}
}
