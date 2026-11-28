// How the bridge reports a management request that did not succeed
// (bridge/plugin/mutation_outcome.h).
#include "doctest.h"
#include "../bridge/plugin/mutation_outcome.h"

namespace o = df3d_outcome;

TEST_CASE("a failure before any write is a definite rejection") {
    const o::Evidence none;
    CHECK(o::failed(none)==o::Report::Rejected);
    CHECK(o::refused(none,false)==o::Report::Rejected);
    CHECK(o::interrupted(none)==o::Report::Rejected);
    CHECK(o::threw(none,false)==o::Report::Rejected);
    CHECK(o::rejectedAfterChange(true,false,false)==o::Report::Rejected);
}

TEST_CASE("a handler that did not finish is unknown on any evidence of a write") {
    for(int bits=1;bits<8;++bits) {
        const o::Evidence evidence{(bits&1)!=0,(bits&2)!=0,(bits&4)!=0};
        CAPTURE(bits);
        // Raised, broke its contract, or its reply could not be published.
        CHECK(o::failed(evidence)==o::Report::Unknown);
        // Cut short by its time limit, a save or a world change.
        CHECK(o::interrupted(evidence)==o::Report::Unknown);
    }
}

TEST_CASE("a handler's own refusal stands unless it declared a write or reported uncertain work") {
    // A partial placement or a rolled-back creation: DF changed, the handler
    // describes it, and the refusal is definite.
    CHECK(o::refused({false,true,false},false)==o::Report::Rejected);
    CHECK(o::refused({false,true,true},false)==o::Report::Rejected);
    // After mark_write, or with work the handler could not account for, it is not.
    CHECK(o::refused({true,false,false},false)==o::Report::Unknown);
    CHECK(o::refused({false,false,false},true)==o::Report::Unknown);
    CHECK(o::refused({false,true,false},true)==o::Report::Unknown);
}

TEST_CASE("a native rejection after a recorded change is unknown for a mutation only") {
    CHECK(o::rejectedAfterChange(true,true,false)==o::Report::Unknown);
    // The handler said its refusal is definite.
    CHECK(o::rejectedAfterChange(true,true,true)==o::Report::Rejected);
    // A read that lazily initialised something is still a failed read.
    CHECK(o::rejectedAfterChange(false,true,false)==o::Report::Rejected);
}

TEST_CASE("an exception that escaped a handler cannot prove a mutation wrote nothing") {
    CHECK(o::threw({},true)==o::Report::Unknown);
    CHECK(o::threw({false,true,false},false)==o::Report::Unknown);
    CHECK(o::threw({},false)==o::Report::Rejected);
}

TEST_CASE("an unknown outcome is terminal and never run again") {
    // update() runs a stored request again only while it is pending.
    CHECK(o::runsAgain(true,o::Report::Rejected));
    CHECK_FALSE(o::runsAgain(true,o::Report::Unknown));
    CHECK_FALSE(o::runsAgain(false,o::Report::Unknown));
    CHECK_FALSE(o::runsAgain(false,o::Report::Rejected));
}
