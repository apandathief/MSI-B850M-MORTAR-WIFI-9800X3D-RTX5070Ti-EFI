#pragma once
#include "realtek.hpp"
namespace realtek {
static IONotifier *watch;
static bool publish(void *,void *,IOService *s,IONotifier *) {
    using routing::Property;
    const auto vendor=Property(s,"idVendor").number();
    if(vendor!=0x0db0 || s->isInactive()) return true;
    if(shouldHideOptical(vendor,Property(s,"idProduct").number(),
        Property(s,"bConfigurationValue").number(),Property(s,"bInterfaceClass").number(),
        Property(s,"bInterfaceSubClass").number(),Property(s,"bInterfaceNumber").number()))
        s->setProperty("IOAudioEngineIsHidden",true);
    return true;
}
static void start() {
    if(checkKernelArgument("-nmxusboff") || checkKernelArgument("-nmxspdif") ||
       checkKernelArgument("-nmxshowall")) return;
    auto d=IOService::serviceMatching("IOUSBHostInterface");
    if(!d) return;
    watch=IOService::addMatchingNotification(gIOFirstPublishNotification,d,publish,nullptr);
    d->release();
    if(!watch) SYSLOG("usb","interface notification failed");
}
}
