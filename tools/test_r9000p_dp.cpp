#include "../kexts/NVRMFB/fb/r9000p_dp.h"
#include <cassert>
#include <cstdio>
int main() {
    for (unsigned flags=0;flags<256;++flags) {
        bool got=r9Reserve(!(flags&1),flags&2?2:1,!(flags&4),flags&8?0x400:0x2000,
                           flags&16?5:6,flags&32?2:4,flags&64?5:6,flags&128?1:4,false);
        assert(got==(flags==0));
    }
    assert(!r9Reserve(true,1,true,0x2000,6,4,6,4,true));
    assert(!r9Reserve(true,0,true,0x2000,6,4,6,4,false));
    assert(r9HdmiStandby(0, true) == 0);
    assert(r9HdmiStandby(0x400, true) == 0);
    assert(r9HdmiStandby(0x400, false) == 0x400);
    assert(r9HdmiStandby(0x800, true) == 0x800);
    assert(r9HdmiStandby(0x800, false) == 0x800);
    auto rate=[](unsigned hz,bool pref){return r9Score(true,3840,2160,594000000,hz,false,pref);};
    assert(rate(59997,true)>rate(120000,false));
    assert(rate(120000,false)>rate(60000,false));
    assert(!rate(144000,true) && !rate(0,false));
    assert(!r9Score(false,3840,2160,594000000,60000,false,true));
    assert(!r9Score(true,3840,2160,0,60000,false,true));
    assert(!r9Score(true,3840,2160,594000000,60000,true,true));
    assert(!r9Score(true,7680,4320,594000000,60000,false,true));
    puts("R9DP: 270 assertions passed");
}
