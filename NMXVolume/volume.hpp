#pragma once
#include <stdint.h>
#include <string.h>
namespace volume {
constexpr uint32_t gains[] = {
#include "gain.inc"
};
static_assert(sizeof(gains)==101*4, "unexpected gain count");
inline bool enable(uint8_t *p, size_t size) {
    if (size != 0x300 || p[0x128] != 1 || p[0x161] || p[0x160]>1) return false;
    uint32_t level;
    memcpy(&level,p+0x15c,4);
    if (level>100) return false;
    memcpy(p+0x164,gains,sizeof(gains));
    memcpy(p+0x2f8,&gains[p[0x160] ? 0 : level],4);
    __atomic_store_n(p+0x161,1,__ATOMIC_RELEASE);
    return true;
}
}
