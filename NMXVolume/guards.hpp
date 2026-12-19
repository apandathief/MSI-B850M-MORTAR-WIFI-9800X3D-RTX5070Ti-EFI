#pragma once
#include <mach-o/loader.h>
#include <string.h>
bool matches(const mach_header_64 *h,size_t size) {
    constexpr uint8_t id[]={0x17,0x37,0xd9,0xf3,0xc9,0xd8,0x3d,0x72,0xac,0xcf,0x51,0x4c,0x4c,0x18,0xfe,0x48};
    if (!h || size<sizeof(*h) || h->magic!=MH_MAGIC_64 || h->sizeofcmds>size-sizeof(*h)) return false;
    auto p=reinterpret_cast<const uint8_t *>(h+1);
    size_t left=h->sizeofcmds;
    for (unsigned i=0;i<h->ncmds && left>=sizeof(load_command);++i) {
        auto c=reinterpret_cast<const load_command *>(p);
        if (c->cmdsize<sizeof(*c) || c->cmdsize>left) return false;
        if (c->cmd==LC_UUID) return c->cmdsize==sizeof(uuid_command) &&
            !memcmp(reinterpret_cast<const uuid_command *>(p)->uuid,id,sizeof(id));
        left-=c->cmdsize;
        p+=c->cmdsize;
    }
    return false;
}
bool selected(const char *u) {
    constexpr char prefix[]="NMXAudio:01:00.1/0.0.";
    constexpr size_t n=sizeof(prefix)-1;
    if (!u || strncmp(u,prefix,n) || u[n]<'0' || u[n]>'3' || strcmp(u+n+1,":out")) return false;
    return true;
}
