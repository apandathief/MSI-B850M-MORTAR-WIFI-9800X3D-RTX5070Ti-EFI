#include "volume.hpp"
#include "guards.hpp"
#include <cassert>
#include <fstream>
#include <vector>
#include <cmath>
#include <cstdio>
int main(){
    std::ifstream f("/Library/Extensions/NMXAudio.kext/Contents/MacOS/NMXAudio", std::ios::binary);
    std::vector<char> data((std::istreambuf_iterator<char>(f)),{});
    auto h=reinterpret_cast<mach_header_64 *>(data.data());
    assert(matches(h,data.size()) && !matches(h,32));
    auto c=reinterpret_cast<load_command *>(h+1);
    while(c->cmd!=LC_UUID) c=reinterpret_cast<load_command *>(reinterpret_cast<char *>(c)+c->cmdsize);
    reinterpret_cast<uuid_command *>(c)->uuid[0]^=1;
    assert(!matches(h,data.size()));
    assert(selected("NMXAudio:01:00.1/0.0.0:out") && selected("NMXAudio:01:00.1/0.0.3:out"));
    assert(!selected("NMXAudio:10:00.1/0.0.0:out") && !selected("NMXAudio:01:00.1/0.0.0:in"));
    for(unsigned level=0;level<=100;level++) for(unsigned mute=0;mute<2;mute++){
        uint8_t p[0x300]={};
        p[0x128]=1; p[0x160]=mute; p[0x15c]=level;
        assert(volume::enable(p,sizeof p));
        assert(p[0x161]==1 && !volume::enable(p,sizeof p));
        float g;
        memcpy(&g,p+0x2f8,4);
        double expected=mute||!level?0:pow(1.07646f,double(level)-100);
        assert(fabs(g-expected)<0.000001 && (g==0 || fabs(20*log10(g)-(double(level)-100)*0.64)<0.005));
    }
    uint8_t p[0x300]={};
    assert(!volume::enable(p,sizeof p));
    p[0x128]=1;
    assert(!volume::enable(p,sizeof p-1));
    p[0x15c]=101;
    assert(!volume::enable(p,sizeof p));
    puts("PASS: driver UUID, output filters, 202 gain/mute states, rejection guards");
}
