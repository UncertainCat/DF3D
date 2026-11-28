// Native item masks that span item_flags and item_flags2 (bridge/plugin/item_flag_mask.h).
#include "doctest.h"
#include "../bridge/plugin/item_flag_mask.h"
#include <cstdint>
TEST_CASE("a native 64-bit item mask spans item_flags and item_flags2") {
    using df3d_production::itemFlagsMatch;
    // The lever mechanism mask: eleven item_flags bits plus bit 35, which is
    // item_flags2 bit 3 (location_reserved).
    constexpr uint64_t mask=UINT64_C(0x800e90cb2);
    CHECK_FALSE(itemFlagsMatch(0,0,mask));
    CHECK(itemFlagsMatch(0x2,0,mask));          // in_job
    CHECK(itemFlagsMatch(0x80000,0,mask));      // forbid
    CHECK_FALSE(itemFlagsMatch(0x1,0,mask));    // on_ground is not excluded
    // An item reserved for a display case is excluded although its item_flags
    // are clean; a 32-bit test of the same mask could never see this.
    CHECK(itemFlagsMatch(0,0x8,mask));
    CHECK((uint32_t(mask)&0x8u)==0);
    CHECK_FALSE(itemFlagsMatch(0,0x4,mask));    // other item_flags2 bits are not in the mask
    CHECK_FALSE(itemFlagsMatch(0x8,0,mask));    // item_flags bit 3 is not location_reserved
}
