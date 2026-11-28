#pragma once
// How a management request that did not succeed is reported once it may have
// written to game state. Sent is not succeeded, and an unknown outcome is never
// replayed: after the first write no failure is a definite rejection, the
// request is not run again, and the world is refreshed. A failure before any
// write stays a definite rejection, which the viewer may offer to retry.
//
// The dispatcher (management.cpp) owns the evidence and applies these rules at
// its failure exits; they are kept free of DF and wire types so the policy is
// testable on its own (tools/test_mutation_outcome.cpp).
namespace df3d_outcome {
// Evidence about one request. It is reset when a request is accepted and kept
// across the updates of a request left pending, so a chunk committed at an
// earlier safe point still counts.
struct Evidence {
  // A helper declared its first write: Lua mark_write(), or a native adapter's
  // write flag.
  bool marked=false;
  // The dispatcher recorded a change to DF for this request.
  bool changed=false;
  // Work ran whose effects the dispatcher cannot observe when it fails, such
  // as a synchronous area write or a placement helper.
  bool opaque=false;
  constexpr bool any() const { return marked || changed || opaque; }
};
enum class Report { Rejected, Unknown };
// The handler composed its own refusal. It is definite unless the handler had
// already declared a write or itself reported work of unknown effect. A change
// the handler recorded and then describes (a partial placement, a rolled-back
// creation) does not make its refusal uncertain.
constexpr Report refused(const Evidence& evidence,bool handlerUncertain) {
  return evidence.marked || handlerUncertain ? Report::Unknown : Report::Rejected;
}
// The handler did not finish: it raised, broke its reply contract, or its
// reply could not be published. Nothing it reported can be trusted, so any
// evidence of a write makes the outcome unknown.
constexpr Report failed(const Evidence& evidence) {
  return evidence.any() ? Report::Unknown : Report::Rejected;
}
// A native handler published a rejection after the dispatcher recorded a
// change. Native handlers record a change only for an applied or uncertain
// effect, so for a request that mutates this is an unknown outcome unless the
// handler said its refusal is definite (`describes`, as in refused()).
constexpr Report rejectedAfterChange(bool mutationRequest,bool changed,bool describes) {
  return mutationRequest && changed && !describes ? Report::Unknown : Report::Rejected;
}
// A pending request was cut short by its time limit, a save or a world change.
constexpr Report interrupted(const Evidence& evidence) { return failed(evidence); }
// An exception escaped a handler's own guards. With no guard there is no
// record of where it was thrown, so a request that mutates cannot be shown to
// have written nothing.
constexpr Report threw(const Evidence& evidence,bool mutationRequest) {
  return mutationRequest ? Report::Unknown : failed(evidence);
}
// update() runs a stored request again only while it is pending. An unknown
// outcome is terminal: it must never be stored as pending.
constexpr bool runsAgain(bool pending,Report report) {
  return pending && report!=Report::Unknown;
}
}  // namespace df3d_outcome
