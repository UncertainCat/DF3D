#include "wm/management_client.h"

#include <algorithm>
#include <chrono>
#include <deque>

#include "management_codecs.h"
#include "management_enum_checks.inc"
#include "request_channel.h"
namespace wm {
namespace m = df3d::mirror;
struct ManagementClient::Impl {
#ifdef _WIN32
  std::unique_ptr<detail::RequestChannel> channel;
  std::vector<uint8_t> publicScratch;
#endif
  // One sent request. While its oversized reply is fetched page by page,
  // transportSeq..transportLast are the continuation requests still awaiting
  // their page, in order; otherwise both equal seq. done holds a terminal reply
  // that waits for earlier requests so replies leave in send order.
  struct Flight {
    uint64_t seq=0, transportSeq=0, transportLast=0;
    ManagementAction action=ManagementAction::Catalog;
    bool paging=false;
    df3d::stocks_pages::Assembly assembly;
    std::optional<ManagementState> done;
  };
  std::vector<uint8_t> scratch;
  std::vector<uint8_t> assembled;
  std::deque<Flight> flights;
  std::deque<ManagementState> completed;
  bool pipelined=false;
  // Reply pages a pipelined owner has requested and not yet received, over all
  // its transfers: with a full window of maximal replies they still fit the
  // mailbox queue.
  static constexpr uint32_t kPageWindow=12;
  void reset() { flights.clear();completed.clear();assembled.clear(); }
};
ManagementClient::ManagementClient() : impl_(new Impl) {}
ManagementClient::~ManagementClient() = default;
bool ManagementClient::transportAlive() const {
#ifdef _WIN32
  return impl_->channel && impl_->channel->alive();
#else
  return false;
#endif
}
std::unique_ptr<ManagementClient> ManagementClient::open(std::string& error,
                                                         const std::string& name) {
#ifdef _WIN32
  std::unique_ptr<ManagementClient> c(new ManagementClient);
  auto& i = *c->impl_;
  i.channel = detail::RequestChannel::open(
      name.empty() ? m::kManagementRegionName : name,
      {m::kManagementVersion, m::kManagementCapacity, m::kManagementCommandCapacity,
       "Management bridge unavailable", "Cannot map management bridge",
       "Unexpected management capacity", "DF process ended",
       "Cannot create management client transport",
       df3d::shm::replyRingCapacity(m::kManagementCapacity)},
      error);
  if (!i.channel)
    return {};
  c->clientId_ = i.channel->clientId();
  c->seq_ = 0;
  i.publicScratch.resize(m::kManagementCapacity);
  i.scratch.resize(m::kManagementCapacity);
  error.clear();
  return c;
#else
  error = "Management bridge requires Windows";
  return {};
#endif
}
void ManagementClient::setPipelined(bool enabled) { impl_->pipelined=enabled; }
size_t ManagementClient::inFlight() const { return impl_->flights.size(); }
const ManagementState* ManagementClient::completed() const {
  return impl_->completed.empty() ? nullptr : &impl_->completed.front();
}
void ManagementClient::takeCompleted() {
  if (!impl_->completed.empty()) impl_->completed.pop_front();
}
void ManagementClient::abandon(uint64_t seq) {
  auto& flights = impl_->flights;
  for (auto it = flights.begin(); it != flights.end(); ++it)
    if (it->seq == seq && !it->done) { flights.erase(it); break; }
  // Replies that were only waiting behind it may leave now.
  while (!flights.empty() && flights.front().done) {
    auto done = std::move(*flights.front().done); flights.pop_front();
    if (impl_->pipelined) impl_->completed.push_back(std::move(done));
    else state_ = std::move(done);
  }
}
bool ManagementClient::poll() {
#ifdef _WIN32
  auto& i = *impl_;
  using Flight = Impl::Flight;
  if (!i.channel->alive()) {
    state_ = {};
    state_.status = ManagementStatus::Rejected;
    error_ = state_.message = "DF process or management bridge ended";
    i.reset();
    return false;
  }
  // Public metadata announces world changes; private replies survive other clients.
  auto publicLen = i.channel->readPublic(i.publicScratch.data(), i.publicScratch.size());
  const m::ManagementState* broadcast = nullptr;
  if (publicLen) {
    flatbuffers::Verifier verify(i.publicScratch.data(), publicLen);
    if (verify.VerifyBuffer<m::ManagementState>(nullptr)) {
      auto* candidate = flatbuffers::GetRoot<m::ManagementState>(i.publicScratch.data());
      if (!m::validateManagementState(*candidate))
        broadcast = candidate;
    }
  }
  if (broadcast && state_.worldEpoch != broadcast->world_epoch()) {
    i.reset();
    catalogReady_ = false;
    state_ = {};
    state_.worldEpoch = broadcast->world_epoch();
    state_.status = ManagementStatus::Idle;
    state_.message = "World changed; refresh catalog";
    return true;
  }
  const auto unknownWrite=[](ManagementState& value,ManagementAction action) {
    if(action==ManagementAction::StocksGroupApply || action==ManagementAction::StocksItemApply) {
      value.stocksMenu.emplace();value.stocksMenu->outcome=StocksMenuOutcome::Unknown;
    }
    if(action==ManagementAction::DisplayCommit || action==ManagementAction::DisplayRemove) {
      value.display.emplace();value.display->outcome=DisplayOutcome::Unknown;
    }
  };
  // Replies leave in send order. A pipelined owner takes them from the queue;
  // otherwise the newest replaces state().
  const auto release=[&] {
    while(!i.flights.empty() && i.flights.front().done) {
      auto done=std::move(*i.flights.front().done);i.flights.pop_front();
      if(!i.pipelined){state_=std::move(done);continue;}
      state_={};state_.worldEpoch=done.worldEpoch;state_.revision=done.revision;state_.requestSeq=done.requestSeq;
      state_.action=done.action;state_.status=done.status;state_.message=done.message;
      state_.replyLost=done.replyLost;state_.outcomeUnknown=done.outcomeUnknown;
      i.completed.push_back(std::move(done));
    }
  };
  // `queued`: taken from the reply queue. Terminal replies and reply pages
  // arrive only there, in the order the producer served this client. The
  // snapshot is the latest publication, which may be several replies ahead of
  // what was read from the queue, so it contributes non-terminal progress only.
  const auto consume=[&](const uint8_t* bytes,size_t n,bool queued)->bool {
    flatbuffers::Verifier v(bytes, n);
    if (!v.VerifyBuffer<m::ManagementState>(nullptr)) {
      error_ = "Malformed management state";
      return false;
    }
    auto* s = flatbuffers::GetRoot<m::ManagementState>(bytes);
    if (auto e = m::validateManagementState(*s)) {
      error_ = *e;
      return false;
    }
    if (s->client_id() != clientId_)
      return false;
    if (broadcast && s->world_epoch() != broadcast->world_epoch())
      return false;
    const bool carriesPage = s->stocks_page() || s->production_page() || s->display_page();
    if (!queued && (carriesPage || s->status() != m::ManagementStatus::Pending))
      return false;
    bool skipped = false;
    if (queued) {
      // The producer answers this client's requests, continuations included,
      // in the order they were sent. A queued reply to a later one means every
      // earlier request still waiting was passed over: its reply, or the page
      // it was waiting for, will never come. Its outcome is unknown.
      for (auto& f : i.flights) {
        if (f.done || f.transportSeq >= s->request_seq()) continue;
        ManagementState lost;lost.worldEpoch=state_.worldEpoch;lost.requestSeq=f.seq;lost.action=f.action;
        lost.status=ManagementStatus::Rejected;lost.replyLost=true;
        lost.message="Management reply was lost; the outcome is unknown";
        unknownWrite(lost,f.action);
        f.paging=false;f.assembly.reset();f.done=std::move(lost);skipped=true;
      }
      if (skipped) release();
    }
    // The producer publishes a reply page only after it ran the request, so a
    // transfer that fails has an unknown outcome, never a definite rejection.
    // Like a lost reply it carries no producer revision: the page or assembled
    // buffer that failed is not evidence of one.
    const auto failTransfer=[&](Flight& f,const char* why) {
      ManagementState failed;failed.worldEpoch=state_.worldEpoch;
      failed.requestSeq=f.seq;failed.action=f.action;failed.status=ManagementStatus::Rejected;
      failed.replyLost=true;failed.message=why;
      unknownWrite(failed,f.action);
      error_=why;f.paging=false;f.assembly.reset();i.assembled.clear();
      f.done=std::move(failed);release();return true;
    };
    const auto byTransport=[&](uint64_t seq)->Flight* {
      for(auto& f:i.flights)if(f.transportSeq==seq)return &f;
      return nullptr;
    };
    if(carriesPage) {
      Flight* f=byTransport(s->request_seq());
      if(!f || f->done)return skipped;
      const bool production=f->action==ManagementAction::ProductionInspect ||
          f->action==ManagementAction::ProductionQueue || f->action==ManagementAction::ProductionJobEdit;
      const bool display=f->action>=ManagementAction::DisplayRead && f->action<=ManagementAction::DisplayRemove;
      const bool stocks=f->action==ManagementAction::StocksMenuRead ||
          f->action==ManagementAction::StocksGroupApply || f->action==ManagementAction::StocksItemApply;
      if((production && !s->production_page()) || (stocks && !s->stocks_page()) || (display && !s->display_page()) || (!production && !stocks && !display))
        return failTransfer(*f,"Mismatched reply family");
      const auto continuationAction=display?ManagementAction::DisplayRead:production?ManagementAction::ProductionInspect:ManagementAction::StocksMenuRead;
      df3d::stocks_pages::Page part;
      const auto copyPage=[&](const auto* page) {
        part={{s->world_epoch(),s->client_id(),page->request_seq()},page->total(),page->offset(),
          {page->bytes()->begin(),page->bytes()->end()}};
      };
      if(display)copyPage(s->display_page());else if(production)copyPage(s->production_page());else copyPage(s->stocks_page());
      if(part.identity.request!=f->seq || s->world_epoch()!=state_.worldEpoch ||
         s->action()!=m::ManagementAction(f->paging?continuationAction:f->action))return failTransfer(*f,"Mismatched reply page");
      if(!f->assembly.append(part))return failTransfer(*f,"Invalid reply sequence");
      f->paging=true;
      if(!f->assembly.complete()) {
        // Later pages of this round are already requested and arrive in order.
        if(f->transportSeq<f->transportLast){++f->transportSeq;return false;}
        // The capture is immutable, so every missing page is known now. A
        // pipelined owner requests them together and the producer serves them
        // at one safe point; otherwise one page per request, as before.
        const uint32_t offset=f->assembly.nextOffset();
        const uint32_t missing=(part.total-offset+df3d::stocks_pages::pageBytes-1)/df3d::stocks_pages::pageBytes;
        uint32_t awaited=0;
        for(const auto& other:i.flights)
          if(&other!=f && other.paging && !other.done)awaited+=uint32_t(other.transportLast-other.transportSeq+1);
        const uint32_t allowance=awaited<Impl::kPageWindow?Impl::kPageWindow-awaited:0;
        const uint32_t count=i.pipelined?std::max(1u,std::min(missing,allowance)):1u;
        uint64_t first=0;
        for(uint32_t k=0;k<count;++k) {
          const uint32_t at=offset+k*df3d::stocks_pages::pageBytes;
          ManagementRequest continuation;continuation.action=continuationAction;
          if(display) {
            continuation.displayReplyRequest=f->seq;continuation.displayReplyOffset=at;
          } else if(production) {
            continuation.productionReplyRequest=f->seq;continuation.productionReplyOffset=at;
          } else {
            continuation.stocksMenu.pageRequest=f->seq;continuation.stocksMenu.pageOffset=at;
          }
          flatbuffers::FlatBufferBuilder command;
          detail::management::encodeRequest(command,continuation,clientId_,seq_+1,state_.worldEpoch);
          if(m::validateConstructionRequest(*flatbuffers::GetRoot<m::ConstructionRequest>(command.GetBufferPointer())) ||
             !i.channel->push(command.GetBufferPointer(),command.GetSize())) {
            if(!first)return failTransfer(*f,"Reply continuation unavailable");
            break; // The pages already requested still arrive; ask again after them.
          }
          ++seq_;if(!first)first=seq_;
        }
        f->transportSeq=first;f->transportLast=seq_;return false;
      }
      i.assembled=std::move(*f->assembly.take());
      flatbuffers::Verifier complete(i.assembled.data(),i.assembled.size());
      if(!complete.VerifyBuffer<m::ManagementState>(nullptr))return failTransfer(*f,"Malformed complete reply");
      s=flatbuffers::GetRoot<m::ManagementState>(i.assembled.data());
      if(s->stocks_page() || s->production_page() || s->display_page() || m::validateManagementState(*s) || s->client_id()!=clientId_ || s->world_epoch()!=state_.worldEpoch ||
         s->request_seq()!=f->seq || s->action()!=m::ManagementAction(f->action) ||
         (display?!s->display():production?!s->production():!s->stocks_menu()))return failTransfer(*f,"Mismatched complete reply");
      f->paging=false;
    } else {
      // Anything but a page in answer to a requested page ends that transfer.
      for(auto& f:i.flights)
        if(f.paging && !f.done && f.transportSeq<=s->request_seq() && s->request_seq()<=f.transportLast)
          return failTransfer(f,"Reply capture unavailable");
      // A lone request being fetched ignores every other publication.
      if(!i.pipelined && !i.flights.empty() && i.flights.front().paging)return false;
    }
    if (s->revision() == state_.revision)
      return skipped;
    if (state_.worldEpoch && state_.worldEpoch != s->world_epoch()) {
      i.reset();
      catalogReady_ = false;
      state_ = {};
    }
    ManagementState next = detail::management::decodeState(s);
    const uint64_t front = i.flights.empty() ? 0 : i.flights.front().seq;
    Flight* answered = nullptr;
    if (front && next.requestSeq < front) {
      next.requestSeq = front;
      next.status = ManagementStatus::Pending;
    } else if (front && next.status != ManagementStatus::Pending) {
      for (auto& f : i.flights)
        if (f.seq == next.requestSeq) { answered = &f; break; }
      if (answered && answered->done) return skipped;
    }
    if (s->client_id() == clientId_ && next.action == ManagementAction::Catalog &&
        next.status == ManagementStatus::Ok)
      catalogReady_ = true;
    if (answered) answered->done = std::move(next);
    release();
    if (!answered) state_ = std::move(next);
    error_.clear();
    return true;
  };
  bool changed = false;
  for (;;) {
    const auto n = i.channel->popReply(i.scratch.data(), i.scratch.size());
    if (n == SIZE_MAX) {
      error_ = "Malformed management reply queue";
      // An entry too large to read is stepped over alone; the request it
      // answered resolves as lost when a later reply arrives. Only a corrupt
      // queue is abandoned as a whole.
      if (i.channel->dropReply()) continue;
      i.channel->discardReplies();
      break;
    }
    if (!n) break;
    changed = consume(i.scratch.data(), n, true) || changed;
  }
  const auto n = i.channel->readReply(i.scratch.data(), i.scratch.size());
  if (n) changed = consume(i.scratch.data(), n, false) || changed;
  return changed;
#else
  return false;
#endif
}
uint64_t ManagementClient::send(const ManagementRequest& r) {
#ifdef _WIN32
  auto& i = *impl_;
  if (!i.channel->alive()) {
    error_ = "DF process ended";
    return 0;
  }
  if (!wm::isRuntimeAction(r.action)) {
    error_ = "Retired management action";
    return 0;
  }
  if (i.flights.size() >= (i.pipelined ? kPipelineWindow : size_t(1))) {
    error_ = "Wait for the current management request";
    return 0;
  }
  if (r.action != ManagementAction::Catalog && (!state_.worldEpoch || !catalogReady_)) {
    error_ = "Refresh the management catalog first";
    return 0;
  }
  flatbuffers::FlatBufferBuilder b;
  detail::management::encodeRequest(b, r, clientId_, seq_ + 1, state_.worldEpoch);
  if (auto e = m::validateConstructionRequest(
          *flatbuffers::GetRoot<m::ConstructionRequest>(b.GetBufferPointer()))) {
    error_ = *e;
    return 0;
  }
  if (!i.channel->push(b.GetBufferPointer(), b.GetSize())) {
    error_ = "Management queue full";
    return 0;
  }
  Impl::Flight flight;
  flight.seq = flight.transportSeq = flight.transportLast = ++seq_;
  flight.action = r.action;
  flight.assembly.begin({state_.worldEpoch, clientId_, seq_});
  i.flights.push_back(std::move(flight));
  state_.requestSeq = seq_;
  state_.status = ManagementStatus::Pending;
  error_.clear();
  return seq_;
#else
  return 0;
#endif
}
}  // namespace wm
