#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace df3d::stocks_pages {
// Bounds retained serialization independently of the 512 KiB mailbox. Pages
// leave room for their typed envelope. No game objects or native UI are retained.
inline constexpr uint32_t pageBytes = 256 * 1024;
inline constexpr uint32_t retainedBytes = 64 * 1024 * 1024;
struct Identity {
    uint64_t epoch=0, client=0, request=0;
    bool valid() const { return epoch && client && request; }
    bool operator==(const Identity& b) const {
        return epoch==b.epoch && client==b.client && request==b.request;
    }
};
struct Page {
    Identity identity;
    uint32_t total=0, offset=0;
    std::vector<uint8_t> bytes;
};
enum class Family { Stocks, Production, Display };
inline bool valid(const Page& page) {
    return page.identity.valid() && page.total && page.total<=retainedBytes &&
        page.offset<page.total && page.offset%pageBytes==0 &&
        page.bytes.size()==std::min(pageBytes,page.total-page.offset);
}

// A client may keep a window of requests in flight, so each client retains up
// to capturesPerClient captures, keyed by request; its oldest is evicted beyond
// that, and the oldest overall under the global byte budget. A capture is
// retired once its last page is served. A missing capture is a failed read,
// never permission to run it again.
class Store {
    struct Entry { Identity identity;uint64_t age;std::vector<uint8_t> bytes;Family family; };
    std::vector<Entry> entries_;
    size_t bytes_=0;
    uint64_t epoch_=0, age_=0;
    void erase(std::vector<Entry>::iterator it) {
        bytes_-=it->bytes.size();entries_.erase(it);
    }
    template<class Match> bool eraseOldest(Match match) {
        auto oldest=entries_.end();
        for(auto it=entries_.begin();it!=entries_.end();++it)
            if(match(*it) && (oldest==entries_.end() || it->age<oldest->age))oldest=it;
        if(oldest==entries_.end())return false;
        erase(oldest);return true;
    }
public:
    static constexpr size_t capturesPerClient=8;
    void clear() { entries_.clear();bytes_=0;epoch_=0;age_=0; }
    void world(uint64_t epoch) { if(epoch_!=epoch){clear();epoch_=epoch;} }
    void retire(uint64_t client) {
        while(eraseOldest([&](const Entry& e){return e.identity.client==client;})) {}
    }
    void retire(Identity identity) {
        eraseOldest([&](const Entry& e){return e.identity==identity;});
    }
    bool capture(Identity identity,std::vector<uint8_t> bytes,Family family=Family::Stocks) {
        if(!identity.valid() || bytes.empty() || bytes.size()>retainedBytes)return false;
        world(identity.epoch);
        size_t held=0;
        for(const auto& e:entries_)if(e.identity.client==identity.client) {
            // Requests are captured in sequence order; none is captured twice.
            if(e.identity.request>=identity.request)return false;
            ++held;
        }
        const auto sameClient=[&](const Entry& e){return e.identity.client==identity.client;};
        for(;held>=capturesPerClient;--held)eraseOldest(sameClient);
        while(bytes_+bytes.size()>retainedBytes)eraseOldest([](const Entry&){return true;});
        bytes_+=bytes.size();entries_.push_back(Entry{identity,++age_,std::move(bytes),family});
        return true;
    }
    std::optional<Page> read(Identity identity,uint32_t offset,Family family=Family::Stocks) const {
        for(const auto& e:entries_) {
            if(!(e.identity==identity))continue;
            if(e.family!=family)return std::nullopt;
            const auto& bytes=e.bytes;
            if(offset>=bytes.size() || offset%pageBytes)return std::nullopt;
            const auto end=std::min(bytes.size(),size_t(offset)+pageBytes);
            return Page{identity,uint32_t(bytes.size()),offset,{bytes.begin()+offset,bytes.begin()+end}};
        }
        return std::nullopt;
    }
    size_t retained() const { return bytes_; }
    // Clients holding captures, for retiring those whose owner has gone away.
    std::vector<uint64_t> clients() const {
        std::vector<uint64_t> result;
        for(const auto& e:entries_)
            if(std::find(result.begin(),result.end(),e.identity.client)==result.end())result.push_back(e.identity.client);
        return result;
    }
};

// Only a complete capture can leave this assembler. The caller still verifies
// the full FlatBuffer and its original request/action/epoch before decoding it.
class Assembly {
    Identity expected_;
    uint32_t total_=0;
    std::vector<uint8_t> bytes_;
public:
    void reset() { expected_={};total_=0;bytes_.clear(); }
    void begin(Identity expected) { reset();expected_=expected; }
    bool append(const Page& page) {
        if(!valid(page) || !(page.identity==expected_) || page.offset!=bytes_.size() ||
            (total_ && page.total!=total_)) { reset();return false; }
        total_=page.total;
        bytes_.insert(bytes_.end(),page.bytes.begin(),page.bytes.end());
        return true;
    }
    uint32_t nextOffset() const { return uint32_t(bytes_.size()); }
    bool complete() const { return total_ && bytes_.size()==total_; }
    std::optional<std::vector<uint8_t>> take() {
        if(!complete())return std::nullopt;
        auto result=std::move(bytes_);reset();return result;
    }
};
} // namespace df3d::stocks_pages
