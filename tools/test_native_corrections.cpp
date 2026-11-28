// Native bug register corrections made in the bridge's own caption/selector
// code (bridge/plugin/native_corrections.h). Fixtures keep the native captures.
#include "doctest.h"
#include "../bridge/plugin/native_corrections.h"
#include <string>

using namespace df3d_corrections;

TEST_CASE("register: Case title \"Conspiracy to alow labor\" is spelled allow") {
    CHECK(crimeCaption("Conspiracy to alow labor")=="Conspiracy to allow labor");
    // Only that native prefix changes; any native suffix is retained.
    CHECK(crimeCaption("Conspiracy to alow labor of Urist")=="Conspiracy to allow labor of Urist");
    CHECK(crimeCaption("Conspiracy to allow labor")=="Conspiracy to allow labor");
    CHECK(crimeCaption("Disorderly conduct")=="Disorderly conduct");
    CHECK(crimeCaption("")=="");
}

TEST_CASE("register: witness Reported date uses the reported year") {
    // native_justice.json.witness_dates_reference: native shows year 106 on the
    // Reported line after reported_year alone is changed to 107.
    const auto captions=witnessDateCaptions("14th Slate","106","15th Slate","107");
    CHECK(captions.date=="Date: 14th Slate, 106");
    CHECK(captions.reported=="Reported: 15th Slate, 107");
    CHECK(witnessDateCaptions("14th Slate","106","15th Slate","106").reported=="Reported: 15th Slate, 106");
}

TEST_CASE("register: tint ingredient caption names the tint, not the source twice") {
    // Native shows "Tint white cloth white using midnight blue dye" for cerulean.
    CHECK(tintIngredientCaption("Tint ","white","cloth","cerulean"," using ","midnight blue"," dye")==
        "Tint white cloth cerulean using midnight blue dye");
}

TEST_CASE("register: skin overlay takes the pattern's second colour") {
    // STRIPES_ORANGE_BLACK: first colour 3 (base), second colour 7 (overlay).
    CHECK(skinOverlayColor(7,20,true)==7);
    CHECK(skinOverlayColor(7,20,false)==-1);   // descriptor slot is null
    CHECK(skinOverlayColor(30,20,false)==-1);  // outside the descriptor vector
    CHECK(skinOverlayColor(-1,20,false)==-1);
    CHECK(skinOverlayColor(255,300,true)==-1); // native packs one byte; 255 is its sentinel
}

TEST_CASE("register: Overview reports pain once") {
    CHECK_FALSE(painStatus(49));
    const auto pain=painStatus(50);
    REQUIRE(pain);
    CHECK(std::string(pain->text)=="Pain");
    CHECK(pain->color==6);
    const auto extreme=painStatus(100);
    REQUIRE(extreme);
    CHECK(std::string(extreme->text)=="Extreme pain");
    CHECK(extreme->color==14);
}
