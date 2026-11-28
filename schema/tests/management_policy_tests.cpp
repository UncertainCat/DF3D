// Producer-side request policy carried by the shared validator header: which
// actions can change the game, and which work-order scopes may be edited.
#include <doctest.h>
#include <string>
#include "management_util.h"
namespace m=df3d::mirror;
TEST_CASE("the bridge's mutation list covers every write action and no read") {
 using A=m::ManagementAction;
 for(const auto action:{A::Place,A::Remove,A::RemoveConstruction,A::AreaCreate,A::AreaUpdate,A::AreaDelete,A::AreaLink,
      A::ProductionQueue,A::ProductionJobEdit,A::FarmEdit,A::WorkOrderCreate,A::WorkOrderUpdate,A::WorkOrderDelete,
      A::WorkOrderCondition,A::DismissAlert,A::JobSettingsApply,A::WorkDetailSettingsToggle,A::SelectionArtApply,
      A::TradeUpdate,A::TradeBring,A::DisplayCommit,A::StocksItemApply}) {
  CAPTURE(int(action));CHECK(m::mutatingManagementAction(action));
 }
 for(const auto action:{A::Catalog,A::Preview,A::Inspect,A::AreaInspect,A::ProductionInspect,A::WorkOrderList,
      A::WorkOrderInspect,A::WorkOrderCandidates,A::WorkOrderCatalog,A::CitizenList,A::PrepareAlertDismissal,
      A::Selection,A::SelectionArtRead,A::JobSettingsRead,A::WorldHover,A::DisplayRead,A::StocksMenuRead}) {
  CAPTURE(int(action));CHECK_FALSE(m::mutatingManagementAction(action));
 }
 // Retired actions are refused before dispatch and are not mutations.
 for(int value=0;value<=int(A::MAX);++value)
  if(!m::runtimeManagementAction(A(value)))CHECK_FALSE(m::mutatingManagementAction(A(value)));
}

TEST_CASE("an unscoped work-order edit is refused by the request validator") {
 using A=m::ManagementAction;
 const auto build=[](A action,int32_t workshop) {
  flatbuffers::FlatBufferBuilder b;
  m::WorkOrderRequestBuilder w(b);w.add_workshop_id(workshop);const auto order=w.Finish();
  m::ConstructionRequestBuilder r(b);r.add_client_id(1);r.add_seq(1);r.add_world_epoch(7);r.add_action(action);r.add_work_order(order);
  b.Finish(r.Finish());
  const auto error=m::validateConstructionRequest(*flatbuffers::GetRoot<m::ConstructionRequest>(b.GetBufferPointer()));
  return error.value_or("");
 };
 const std::string refusal="work order edit requires a workshop or the global scope";
 for(const auto action:{A::WorkOrderCreate,A::WorkOrderUpdate,A::WorkOrderDelete,A::WorkOrderCondition})
  CHECK(build(action,-1)==refusal);
 // Other scopes are judged by the ordinary rules, never by this refusal.
 for(const auto action:{A::WorkOrderCreate,A::WorkOrderUpdate,A::WorkOrderDelete,A::WorkOrderCondition}) {
  CHECK(build(action,-2)!=refusal);CHECK(build(action,72)!=refusal);
 }
 CHECK(build(A::WorkOrderList,-1)!=refusal);
}
