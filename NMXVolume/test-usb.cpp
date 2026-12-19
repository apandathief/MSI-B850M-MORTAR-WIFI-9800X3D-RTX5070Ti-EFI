#include "realtek.hpp"
#include <cassert>
#include <cstdio>
int main(){
    using realtek::shouldHideOptical;
    for(unsigned i=0;i<256;++i){
        assert(shouldHideOptical(3504,52344,1,1,2,i)==(i==6));
        assert(!shouldHideOptical(3505,52344,1,1,2,i));
        assert(!shouldHideOptical(3504,52345,1,1,2,i));
        assert(!shouldHideOptical(3504,52344,2,1,2,i));
        assert(!shouldHideOptical(3504,52344,1,3,2,i));
        assert(!shouldHideOptical(3504,52344,1,1,1,i));
    }
    puts("PASS: optical interface isolation");
}
