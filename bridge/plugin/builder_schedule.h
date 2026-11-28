#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace df3d_builder {
// Registry at task 03-B dispatch: highest kind 17 plus one.
constexpr size_t kBuilderKindCount=18;
// Explicit synchronous writes do not borrow a read budget. Keep their work
// metrics separately; wide counts must never narrow before this decision.
constexpr uint32_t readCharge(uint32_t remaining,uint64_t measured,bool synchronousWrite) {
    return synchronousWrite ? 0 : uint32_t(std::min(uint64_t(remaining),measured));
}
// Select only enabled domains owned by the request's helper.
template<class Table,class Owns>
uint32_t requestMask(const Table& table,Owns owns) {
    uint32_t mask=0;
    for(const auto& entry:table)
        if(entry.enabled && owns(entry.action))mask|=entry.domainMask;
    return mask;
}
// Entries visited once per update; completion rolls its unused share forward.
// Re-read active bits after each callback, since one Lua owns several kinds.
template<class Table,class Step>
uint32_t advance(const Table& table,uint32_t& active,uint32_t& start,uint32_t budget,Step step) {
    const auto first=start;bool rotated=false;
    const auto initial=budget;
    for(size_t offset=0;offset<table.size() && budget;++offset) {
        const auto kind=(first+offset)%table.size();
        if(!table[kind].enabled || !(active & (1u<<kind)))continue;
        if(!rotated){start=(kind+1)%table.size();rotated=true;}
        uint32_t count=0;
        for(size_t next=offset;next<table.size();++next) {
            const auto k=(first+next)%table.size();
            if(table[k].enabled && (active & (1u<<k)))++count;
        }
        const auto share=(budget+count-1)/count;
        budget-=std::min(share,step(kind,share));
    }
    return initial-budget;
}
// Whether another queued request may be served at this same safe point. Only a
// request that finished at once without changing DF may be followed: a mutation
// ends the batch so later requests observe the game after DF has run a frame, a
// pending request keeps the queue to itself, and a spent step budget leaves
// nothing for the next helper. The count and time caps are soft, consulted
// between requests only.
constexpr bool continueBatch(unsigned servedCount,unsigned maximum,bool served,bool pending,
                             bool mutated,uint32_t remainingSteps,bool withinTime) {
    return servedCount<maximum && served && !pending && !mutated && remainingSteps!=0 && withinTime;
}
// What happens to the request at the head of the queue, given whether its
// client's reply queue has room for a maximal reply. A request is never run
// without that room. It is held unrun, keeping its place, until room appears,
// and dropped unrun once it has waited out its limit. A mailbox that let a
// request wait out its limit is stalled: until it shows room again its later
// requests are dropped at once instead of each holding every other client for
// another full wait.
enum class Admission { Run, Park, Drop };
constexpr Admission admit(bool room,bool waitedOut,bool stalledMailbox) {
    return room ? Admission::Run : (waitedOut || stalledMailbox) ? Admission::Drop : Admission::Park;
}
} // namespace df3d_builder
