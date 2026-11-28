#include "doctest.h"
#include "../schema/cpp/client_mailbox.h"
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#ifdef _WIN32
namespace {
namespace sh=df3d::shm;
void fail(bool ok,const char* message){if(!ok){std::cerr<<message<<'\n';std::exit(1);}}
struct Message {uint64_t seq;uint64_t check;};
constexpr uint32_t version=918,capacity=512;
}
// Producer / crash child launched by the test below (outside doctest).
int clientMailboxChild(int argc,char** argv) {
    const std::string name=argv[1];
    HANDLE mapping=OpenFileMappingA(FILE_MAP_ALL_ACCESS,FALSE,name.c_str());fail(mapping,"child mapping");
    auto* region=static_cast<sh::RegionHeader*>(MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,0));fail(region,"child view");
    if(argc>2) {
        HANDLE mutex=CreateMutexA(nullptr,FALSE,(name+"_writers_v4_0").c_str());
        fail(WaitForSingleObject(mutex,1000)==WAIT_OBJECT_0,"abandoned writer owns mutex");
        const uint32_t partial=64;std::memcpy(sh::ringData(region),&partial,4);
        // Crash with uncommitted data and held mutex. Windows releases the
        // mutex as abandoned; cmdHead still says no data was published.
        ExitProcess(0);
    }
    sh::CommandWriter writer;fail(writer.open(name),"child writer");
    const auto deadline=GetTickCount64()+10000;
    for(int i=0;i<200;++i) {
        Message value{sh::nextCommandSequence(region),0};value.check=value.seq^0xDEADBEEF;
        while(!writer.push(region,reinterpret_cast<uint8_t*>(&value),sizeof(value))) {
            fail(GetTickCount64()<deadline,"producer deadline");Sleep(0);
        }
        sh::requestEntityFull(region);
    }
    UnmapViewOfFile(region);CloseHandle(mapping);return 0;
}
TEST_CASE("client mailbox: concurrent writers, abandoned mutex, per-client replies") {
    const std::string name="Local\\df3d_multiclient_test_"+std::to_string(GetCurrentProcessId());
    HANDLE mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,DWORD(sh::regionSize(capacity,capacity)),name.c_str());REQUIRE_MESSAGE(mapping,"mapping");
    auto* region=static_cast<sh::RegionHeader*>(MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,0));REQUIRE_MESSAGE(region,"view");sh::initRegion(region,version,capacity,capacity);
    char exe[MAX_PATH];REQUIRE_MESSAGE(GetModuleFileNameA(nullptr,exe,MAX_PATH)!=0,"executable");
    auto launch=[&](bool abandon) {
        std::string command=std::string("\"")+exe+"\" "+name+(abandon?" abandon":"");
        STARTUPINFOA startup{};startup.cb=sizeof(startup);startup.dwFlags=STARTF_USESHOWWINDOW;startup.wShowWindow=SW_HIDE;
        PROCESS_INFORMATION process{};REQUIRE_MESSAGE(CreateProcessA(nullptr,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&process),"child process");
        CloseHandle(process.hThread);return process.hProcess;
    };
    // Keep the kernel mutex alive while its first owner crashes.
    sh::CommandWriter keeper;REQUIRE_MESSAGE(keeper.open(name),"parent writer");
    HANDLE crash=launch(true);REQUIRE_MESSAGE(WaitForSingleObject(crash,5000)==WAIT_OBJECT_0,"crash child completed");CloseHandle(crash);
    CHECK_MESSAGE(sh::atomicLoadAcquire(&region->cmdHead)==0,"partial writer did not commit");
    std::vector<HANDLE> children;for(int i=0;i<4;++i)children.push_back(launch(false));
    std::set<uint64_t> ids;const auto deadline=GetTickCount64()+15000;
    while(ids.size()<800) {
        Message message{};const auto len=sh::popCommand(region,reinterpret_cast<uint8_t*>(&message),sizeof(message));
        REQUIRE_MESSAGE(len!=SIZE_MAX,"ring entry not torn across concurrent writers/wrap");
        if(len){REQUIRE_MESSAGE((len==sizeof(message)&&message.check==(message.seq^0xDEADBEEF)),"payload integrity");REQUIRE_MESSAGE(ids.insert(message.seq).second,"globally unique sequence");}
        else Sleep(0);
        REQUIRE_MESSAGE(GetTickCount64()<deadline,"consumer deadline");
    }
    for(auto child:children){REQUIRE_MESSAGE(WaitForSingleObject(child,5000)==WAIT_OBJECT_0,"producer completed");DWORD code=1;GetExitCodeProcess(child,&code);CHECK_MESSAGE(code==0,"producer passed");CloseHandle(child);}
    CHECK_MESSAGE(sh::atomicLoadAcquire(&region->entityFullRequest)==800,"atomic full requests not lost");
    const uint32_t queue=sh::replyRingCapacity(capacity);
    auto a=sh::ClientMailbox::create(name,99,version,capacity,queue),b=sh::ClientMailbox::create(name,99,version,capacity);
    REQUIRE_MESSAGE((a&&b&&a->id()!=b->id()),"distinct same-process clients");
    auto serverA=sh::ClientMailbox::open(name,99,a->id(),version,capacity,queue);
    // Only a pipelined channel's mailboxes carry a reply queue, and both ends must agree on it.
    CHECK_MESSAGE(b->region()->commandCapacity==sh::kNoReplyQueue,"plain mailbox keeps the minimal ring");
    CHECK_MESSAGE(!sh::ClientMailbox::open(name,99,a->id(),version,capacity),"queue layout mismatch rejected");
    CHECK_MESSAGE(!sh::ClientMailbox::open(name,99,b->id(),version,capacity,queue),"queue layout mismatch rejected");
    auto serverB=sh::ClientMailbox::open(name,99,b->id(),version,capacity);
    REQUIRE_MESSAGE((serverA&&serverB),"validated reply endpoints");
    CHECK_MESSAGE((serverA->accept(1)&&!serverA->accept(1)&&serverB->accept(1)),"dedup is per client");
    CHECK_MESSAGE(!sh::ClientMailbox::open(name,98,a->id(),version,capacity,queue),"old generation cannot attach");
    CHECK_MESSAGE(!sh::ClientMailbox::open(name,99,a->id(),version+1,capacity,queue),"version mismatch rejected");
    const Message answerA{1,11},answerB{1,22};
    CHECK_MESSAGE(sh::publishSnapshot(serverA->region(),reinterpret_cast<const uint8_t*>(&answerA),sizeof(answerA),1),"answer A");
    for(int i=0;i<100;++i)CHECK_MESSAGE(sh::publishSnapshot(serverB->region(),reinterpret_cast<const uint8_t*>(&answerB),sizeof(answerB),i),"answer B");
    Message answer{};CHECK_MESSAGE((sh::readLatestSnapshot(a->region(),reinterpret_cast<uint8_t*>(&answer),sizeof(answer))==sizeof(answer)&&answer.check==11),"A reply survives B publications");
    // Replies queue in completion order beside the latest-publication snapshot.
    CHECK_MESSAGE(a->region()->commandCapacity==queue,"reply queue capacity");
    const Message queued[3]={{2,33},{3,44},{4,55}};
    for(const auto& value:queued)CHECK_MESSAGE(sh::publishReply(serverA->region(),reinterpret_cast<const uint8_t*>(&value),sizeof(value),value.seq,true),"queued reply");
    const Message progress{5,66};
    CHECK_MESSAGE(sh::publishReply(serverA->region(),reinterpret_cast<const uint8_t*>(&progress),sizeof(progress),5,false),"snapshot-only progress");
    for(const auto& value:queued) {
        Message popped{};
        CHECK_MESSAGE((sh::popCommand(a->region(),reinterpret_cast<uint8_t*>(&popped),sizeof(popped))==sizeof(popped)&&popped.seq==value.seq&&popped.check==value.check),"queued replies keep order");
    }
    CHECK_MESSAGE(sh::popCommand(a->region(),reinterpret_cast<uint8_t*>(&answer),sizeof(answer))==0,"progress is not queued");
    CHECK_MESSAGE((sh::readLatestSnapshot(a->region(),reinterpret_cast<uint8_t*>(&answer),sizeof(answer))==sizeof(answer)&&answer.check==66),"snapshot holds the latest publication");
    // Nothing the client could not read back is queued.
    std::vector<uint8_t> oversized(capacity+1,9);
    CHECK_MESSAGE(!sh::publishReply(serverA->region(),oversized.data(),oversized.size(),6,true),"oversized reply refused");
    CHECK_MESSAGE(sh::popCommand(a->region(),reinterpret_cast<uint8_t*>(&answer),sizeof(answer))==0,"oversized reply not queued");
    // The producer checks for room before it runs a request: while that check
    // passes a maximal reply is always queued, wherever the write position is.
    std::vector<uint8_t> large(capacity,7),popped(capacity);size_t held=0,produced=0;
    for(int round=0;round<200;++round) {
        while(sh::replyQueueHasRoom(serverA->region())) {
            REQUIRE_MESSAGE(sh::publishReply(serverA->region(),large.data(),large.size(),100+produced,true),"room check admitted a reply that did not fit");
            ++held;++produced;
        }
        CHECK_MESSAGE(held>=8,"queue holds a pipeline window of maximal replies");
        // The client drains a varying part; odd sizes move the write position.
        const size_t drain=1+size_t(round%7);
        for(size_t k=0;k<drain && held;++k,--held)REQUIRE_MESSAGE(sh::popCommand(a->region(),popped.data(),popped.size())==large.size(),"queued reply intact");
        const Message small{produced,produced};
        if(sh::replyQueueHasRoom(serverA->region())){REQUIRE_MESSAGE(sh::publishReply(serverA->region(),reinterpret_cast<const uint8_t*>(&small),sizeof(small),produced,true),"small reply");
            Message back{};while(held){REQUIRE_MESSAGE(sh::popCommand(a->region(),popped.data(),popped.size())==large.size(),"order kept");--held;}
            REQUIRE_MESSAGE((sh::popCommand(a->region(),reinterpret_cast<uint8_t*>(&back),sizeof(back))==sizeof(back)&&back.seq==produced),"small reply order");}
    }
    // An entry too large for the reader is stepped over alone.
    while(sh::popCommand(a->region(),popped.data(),popped.size())) {}
    const Message before{1,1},after{2,2};
    REQUIRE_MESSAGE(sh::pushCommand(serverA->region(),reinterpret_cast<const uint8_t*>(&before),sizeof(before)),"before");
    REQUIRE_MESSAGE(sh::pushCommand(serverA->region(),large.data(),uint32_t(large.size())),"too large for a small reader");
    REQUIRE_MESSAGE(sh::pushCommand(serverA->region(),reinterpret_cast<const uint8_t*>(&after),sizeof(after)),"after");
    Message read{};
    CHECK_MESSAGE(sh::popCommand(a->region(),reinterpret_cast<uint8_t*>(&read),sizeof(read))==sizeof(read),"entry before");
    CHECK_MESSAGE(sh::popCommand(a->region(),reinterpret_cast<uint8_t*>(&read),sizeof(read))==SIZE_MAX,"oversized entry reported");
    CHECK_MESSAGE(sh::dropCommand(a->region()),"oversized entry stepped over");
    CHECK_MESSAGE((sh::popCommand(a->region(),reinterpret_cast<uint8_t*>(&read),sizeof(read))==sizeof(read)&&read.seq==2),"entry after survives");
    CHECK_MESSAGE(!sh::dropCommand(a->region()),"nothing to step over");
    const auto closedId=b->id();serverB.reset();b.reset();
    CHECK_MESSAGE(!sh::ClientMailbox::open(name,99,closedId,version,capacity),"disconnected client cannot accept work");
    sh::mailboxOwner(a->region())->created=0;
    CHECK_MESSAGE(!sh::ClientMailbox::open(name,99,a->id(),version,capacity,queue),"wrong process creation identity rejected");
    UnmapViewOfFile(region);CloseHandle(mapping);
}
#else
int clientMailboxChild(int,char**){return 0;}
TEST_CASE("client mailbox: Windows IPC test unavailable on this platform"){}
#endif
