#pragma once
// Corrections for confirmed native DF defects that DF3D's own bridge code would
// otherwise copy (ENGINEERING.md, native bug register). Each function is plain
// data in, data out, so tools/test_native_corrections.cpp covers it without DF.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace df3d_corrections {
// Register: Case title "Conspiracy to alow labor". Native formatter 46d660
// misspells crime type 3; only that exact native prefix is rewritten.
inline std::string crimeCaption(std::string native) {
    constexpr std::string_view misspelled="Conspiracy to alow labor";
    if(std::string_view(native).substr(0,misspelled.size())==misspelled)native.insert(15,1,'l');
    return native;
}

struct WitnessDateCaptions {std::string date,reported;};
// Register: Witness "Reported" date uses the event year. Each line pairs its
// own tick caption with its own year; native 473eaa reuses the event year.
inline WitnessDateCaptions witnessDateCaptions(const std::string& eventTick,const std::string& eventYear,
        const std::string& reportedTick,const std::string& reportedYear) {
    return {"Date: "+eventTick+", "+eventYear,"Reported: "+reportedTick+", "+reportedYear};
}

// Register: Tint ingredient captions repeat the source color. The colour after
// the substrate is the tint the order produces; native 2160f5/2161c7 reads the
// source colour again. Every fragment is a native literal or a raw colour name.
inline std::string tintIngredientCaption(const std::string& prefix,const std::string& source,const std::string& substrate,
        const std::string& target,const std::string& joiner,const std::string& dye,const std::string& suffix) {
    return prefix+source+" "+substrate+" "+target+joiner+dye+suffix;
}

// Register: Skin item artwork repeats the first pattern color. The overlay
// layer takes the pattern's second colour; native c7f1d9 packs the first again.
// Returns -1 (no overlay tint) when that colour is not a usable descriptor.
inline int32_t skinOverlayColor(int32_t second,size_t descriptorCount,bool descriptorPresent) {
    return second>=0 && second<255 && size_t(second)<descriptorCount && descriptorPresent?second:-1;
}

struct PainStatus {const char* text;int32_t color;};
// Register: Overview shows Pain twice. Native evaluates pain at 165cfe and
// again at 1662aa; DF3D keeps the first evaluation's row, colour and position.
inline std::optional<PainStatus> painStatus(int32_t pain) {
    if(pain>=100)return PainStatus{"Extreme pain",14};
    if(pain>=50)return PainStatus{"Pain",6};
    return std::nullopt;
}
}
