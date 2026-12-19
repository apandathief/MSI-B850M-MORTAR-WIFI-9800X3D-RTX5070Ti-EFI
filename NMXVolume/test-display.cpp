#include "display.hpp"
#include "boot.inc"
#include <cassert>
#include <cstdio>
int main(){
    using namespace display;
    uint8_t edid[]={
#include "build/test-edid.inc"
    };
    Name panel{},fallback{};
    if(seedIndex<4) {
        assert(panel.eld(seedELD,sizeof(seedELD)));
        for(size_t len=0;len<4+4U*seedELD[2];++len) assert(!fallback.eld(seedELD,len));
        printf("Live ELD: %u -> %s\n",seedIndex,panel.text);
    }
    if(sizeof(edid)==128) {
        assert(fallback.edid(edid,sizeof(edid)));
        printf("Live EDID: %s\n",fallback.text);
        edid[12]^=1;
        assert(!fallback.edid(edid,sizeof(edid)));
    }
    assert(port("NMXAudio:01:00.1/0.0.0:out")==0);
    assert(port("NMXAudio:10:00.1/0.0.3:out")==7);
    assert(port("NMXAudio:01:00.1/0.0.0:in")==-1 && port(nullptr)==-1);
    assert(port("Realtek USB2.0 Audio")==-1);
    Name a{"Panel A"},b{"Panel B"};
    Map map{};
    for(int i=0;i<8;i++) assert(!map.hide(i,false));
    map.confirmedEmpty=true;
    for(int i=0;i<8;++i) assert(map.hide(i,false) && !map.hide(i,true));
    map.confirmedEmpty=false;
    map.add(0,a);
    for(int i=0;i<8;i++){
        assert(map.hide(i,false)==(i!=0));
        assert(!map.hide(i,true));
    }
    map.add(2,b);
    assert(!map.hide(2,false) && !strcmp(map.label(2).text,"Panel B"));
    map.add(1,a);
    assert(!strcmp(map.label(0).text,"Panel A #1") && !strcmp(map.label(1).text,"Panel A #2"));
    map.add(2,a);
    assert(map.uncertain && !map.hide(3,false) && !map.label(0).text[0]);
    map={};map.add(3,b);
    assert(map.hide(0,false) && !map.hide(3,false));
    map.add(4,b);
    assert(map.uncertain && !map.hide(1,false));
    puts("PASS: single, dual, identical displays, port change, invalid/unknown mappings, active outputs");
}
