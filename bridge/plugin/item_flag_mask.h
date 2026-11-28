#pragma once
#include <cstdint>
// Native item eligibility checks test item_flags and the adjacent item_flags2
// as one 64-bit word (df::item: `flags` then `flags2`, both uint32). A native
// mask therefore spans both: bit 35 is item_flags2 bit 3, location_reserved.
// Testing such a mask against `flags.whole` alone silently drops the upper
// word's exclusions.
namespace df3d_production {
constexpr bool itemFlagsMatch(uint32_t flags,uint32_t flags2,uint64_t nativeMask) {
    return ((uint64_t(flags) | (uint64_t(flags2)<<32)) & nativeMask)!=0;
}
} // namespace df3d_production
