#pragma once
namespace realtek {
// Leave all interface names and analog jack handling to AppleUSBAudio.
inline bool shouldHideOptical(unsigned vendor, unsigned product, unsigned config,
                              unsigned cls, unsigned sub, unsigned iface) {
    return vendor == 0x0db0 && product == 0xcc78 && config == 1 &&
           cls == 1 && sub == 2 && iface == 6;
}
}
