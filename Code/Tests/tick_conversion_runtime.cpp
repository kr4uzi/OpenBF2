// [TEMP] [CHOSEN, not recovered] Numeric-only check; no engine startup or services.
#include "../BF2/Game/Objects/TickConversion.h"
#include <cstdio>
#include <limits>
int main()
{
    using namespace dice::hfe::world::tick_conversion;
    int failures=0;
    auto check=[&](bool pass,const char* name) {
        if (!pass) { ++failures; std::fprintf(stderr,"FAIL %s\n",name); }
    };
    // ELF setReloadTime 0x0825845F..0x0825846D: FSTPS, CVTTSS2SI.
    check(stored(0.7f)==21,"stored positive fraction");
    check(stored(-0.7f)==-21,"stored negative fraction");
    // ELF setRadioMessageDelay 0x08267052..0x08267067: FMUL, FISTPLL.
    check(unspilled(0.7f)==20,"unspilled positive fraction");
    check(unspilled(-0.7f)==-20,"unspilled negative fraction");
    check(stored(2.0f)==60 && unspilled(2.0f)==60,"exact seconds");
    check(stored(0.0f)==0 && unspilled(0.0f)==0,"zero seconds");
    const float nan=std::numeric_limits<float>::quiet_NaN();
    const float infinity=std::numeric_limits<float>::infinity();
    // The same instructions return int32 indefinite or low(int64 indefinite).
    check(stored(nan)==std::numeric_limits<int>::min(),"CVTTSS2SI NaN");
    check(stored(infinity)==std::numeric_limits<int>::min(),"CVTTSS2SI overflow");
    check(unspilled(nan)==0,"FISTPLL NaN low word");
    check(unspilled(infinity)==0,"FISTPLL overflow low word");
    if (!failures) std::puts("tick conversion: 10 image-derived cases passed");
    return failures ? 1 : 0;
}
