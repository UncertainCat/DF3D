// Isolated fake producer for the Godot adapter contract test. Never attaches to DF.
#include "management_util.h"
#include "client_mailbox.h"
#include <chrono>
#include <iostream>
#include <fstream>
#include <thread>
#include <stdexcept>
#include <filesystem>
namespace m=df3d::mirror;
namespace sh=df3d::shm;
constexpr uint64_t epoch=9007199254740993ULL;
void require(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
// Synthetic schema-boundary observations for the appended area codec. These
// prove transport fidelity, not native effects or area-builder acceptance.
void verifyAreaOperation(const m::AreaRequest& q) {
  const auto op=int(q.operation());
  if(op==38 || op==39 || op==40) {
    require(q.kind()==m::AreaKind::Zone && q.location_site_id()==651 && q.location_id()==0 && q.unit_id()==5813,"specialization target");
    require(q.expected_revision()==(op==39?9007199254740993ULL:0),"specialization revision");return;
  }
  if(op>=35 && op<=37) {
    require(q.kind()==m::AreaKind::Zone && q.id()==-1 && q.location_site_id()==651 && q.location_id()==0,"religious selection target");
    require(q.religious_entity_id()==383 && q.religious_assignment_id()==2 && q.religious_holder_id()==-1,"religious selection identity");
    require(q.unit_id()==(op==35?-1:7123),"religious selected unit");
    require(q.expected_list_revision()==(op==35?0:9007199254740993ULL),"religious list revision");
    require(q.expected_revision()==(op==37?9007199254740995ULL:0),"religious candidate revision");return;
  }
  if(op==33 || op==34) {
    require(q.kind()==m::AreaKind::Zone && q.id()==-1 && q.location_site_id()==651 && q.location_id()==0,"religious target");
    require(q.religious_entity_id()==383 && q.religious_assignment_id()==2 && q.religious_holder_id()==(op==34?9375:-1),"religious assignment");
    require(q.expected_revision()==(op==33?0:9007199254740993ULL),"religious revision");return;
  }
  if(op==31 || op==32) {
    require(q.kind()==m::AreaKind::Zone && q.id()==-1 && q.location_site_id()==651 && q.location_id()==0,"recognition target");
    require(q.expected_revision()==(op==31?0:9007199254740993ULL),"recognition revision");return;
  }
  if(op>=28 && op<=30) {
    require(q.kind()==m::AreaKind::Zone && q.id()==-1 && q.location_site_id()==651 && q.location_id()==0,"name target");
    require(q.expected_revision()==(op==28?0:9007199254740993ULL),"name revision");
    if(op==29)require(q.name_query() && q.name_query()->component()==6 && q.name_query()->cursor()==37 &&
        q.name_query()->query_bytes()->size()==2 && q.name_query()->query_bytes()->Get(1)==255,"name query bytes");
    if(op==30) {
      const auto* e=q.name_edit();require(e && int(e->mode())<=3,"name edit mode");
      const bool whole=e->mode()==m::LocationNameMode::RandomWhole,select=e->mode()==m::LocationNameMode::SelectWord;
      require(e->target()==(whole?-1:6) && e->displayed()==(whole?-1:6) && e->word()==(select?0:-1) &&
          e->part()==(select?1:-1) && e->query_bytes()->size()==(whole?0:2),"name edit payload");
    }
    return;
  }
  if(op==14 && q.candidate_kind()==3) {
    require(q.id()==7 && q.kind()==m::AreaKind::Zone && q.sort()==0 && !q.sort_descending() &&
      q.query() && q.query()->size()==0 && !q.query_bytes(),"squad symbol request");
    return;
  }
  if(op==14 && q.candidate_kind()==2) {
    require(q.id()==7 && q.kind()==m::AreaKind::Zone && q.sort()==2 && !q.sort_descending() &&
      q.query() && q.query()->size()==0 && !q.query_bytes(),"animal display request");
    return;
  }
  if(op==27) {
    require(q.kind()==m::AreaKind::Zone && q.id()==-1 && q.location_site_id()==651 && q.location_id()==0 && q.expected_revision()==9007199254740993ULL,"quantity target and revision");
    require(q.quantity_id()==10 && q.quantity_mode()<=m::LocationQuantityMode::Decrease && q.quantity_value()==(q.quantity_mode()==m::LocationQuantityMode::Set?999:0),"quantity payload");return;
  }
  if(op==25) {
    require(q.kind()==m::AreaKind::Zone && q.id()==-1 && q.location_site_id()==651 &&
        q.location_id()==0 && q.occupation_id()==87,"staff edit target");
    require(q.cursor()==0 && q.expected_revision()==9007199254740993ULL &&
        q.expected_list_revision()==INT64_MAX && (q.unit_id()==-1 || q.unit_id()==INT32_MAX),"staff edit receipts and worker");
    return;
  }
  if(op==24) {
    require(q.kind()==m::AreaKind::Zone && q.id()==-1 && q.location_site_id()==651 &&
        q.location_id()==0 && q.occupation_id()==87,"staff candidate target");
    require(q.cursor()==128 && q.expected_list_revision()==INT64_MAX,"staff candidate receipt");
    return;
  }
  if(op==19) {
    require(q.kind()==m::AreaKind::Zone && q.id()==-1 && q.zone_type()==92 && q.paint_z()==32767,
        "paint count target");
    require(!q.origin() && !q.interaction_id() && !q.undo_token(),"count read has no mutation identity");
    const auto variant=uint64_t(INT64_MAX)-q.count_generation();require(variant<=2,"count generation precision");
    if(!variant)require(!q.paint_preview() && (!q.spans() || !q.spans()->size()),"empty local draft");
    else require(q.spans() && q.spans()->size()==2 && q.spans()->Get(0)->y()==12 && q.spans()->Get(0)->x()==11 &&
        q.spans()->Get(0)->length()==2 && q.spans()->Get(1)->y()==13 && q.spans()->Get(1)->x()==11 &&
        q.spans()->Get(1)->length()==2 && q.paint_preview() && q.paint_preview()->x()==11 && q.paint_preview()->y()==12 &&
        q.paint_preview()->width()==4 && q.paint_preview()->height()==3,"count geometry");
    return;
  }
  if(op>=16 && op<=18) {
    require(op<=18 && q.kind()==m::AreaKind::Zone && q.id()==-1 && !q.expected_revision(),"Multi operation identity");
    require(q.interaction_id()==uint64_t(INT64_MAX),"Multi interaction precision");
    require(q.undo_token()==uint64_t(op==17?INT64_MAX:0),"Multi Undo token precision");
    if(op==16)require(q.origin() && q.origin()->x()==0 && q.origin()->y()==0 && q.origin()->z()==32767 &&
        q.width()==32768 && q.height()==32768 && q.room_furniture()==1,"Multi complete selection");
    else require(!q.origin() && !q.room_furniture(),"Multi non-selection fields");
    return;
  }
  require(!q.origin() && q.expected_revision()==INT64_MAX,"area origin/revision");
  require(q.query() && q.query()->str()==(op==14?"":"native") && q.cursor()==17,"area query/cursor");
  if(op==14)require(q.query_bytes() && q.query_bytes()->size()==1 && q.query_bytes()->Get(0)==195,"partial UTF-8 owner query");
  require(q.id()==7 && q.owner_id()==-2 && q.barrels()==-1 && q.active()==-1,"area operation sentinels");
  require(q.expected_list_revision()==uint64_t(op==1 || op==6 || op==10 || op==14?INT64_MAX:0),"area list revision");
  switch(op) {
    case 1: require(q.list_key()->str()=="food/meat" && q.category_opening(),"area settings page opening context");break;
    case 2: require(q.list_key()->str()=="food/meat" && q.row_key()->str()=="material:4" && q.scope()==1 && q.value()==2,"area settings set");break;
    case 3: require(q.preset()==19,"area preset");break;
    case 4: require(q.name()->str()=="Native name","area rename");break;
    case 5: require(q.paint_mode()==1 && q.paint_z()==17 && q.zone_type()==1 && q.spans()->size()==2 &&
        q.spans()->Get(0)->x()==15 && q.spans()->Get(0)->y()==14 && q.spans()->Get(0)->length()==128 &&
        q.spans()->Get(1)->x()==15 && q.spans()->Get(1)->y()==15 && q.spans()->Get(1)->length()==256,"area paint spans");break;
    case 6: break;
    case 7: require(q.location_id()==-1,"area location removal");break;
    case 8: require(q.location_kind()==2 && q.profession()==-1 && q.deity_kind()==3 && q.deity_id()==900,"area location creation");break;
    case 9: {const auto* z=q.zone_settings();require(z && z->pond_mode()==2 && z->facing()==4 && z->tomb_citizens()==0 && z->tomb_pets()==1 && z->gather_trees()==1 && z->gather_shrubs()==0 && z->gather_fallen()==1,"area zone settings");break;}
    case 10: break;
    case 11: require(q.unit_id()==0 && q.assign()==0,"area unassign");break;
    case 12: require(q.squad_id()==0 && q.squad_use()==0,"area squad removal");break;
    case 13: require(q.organic()==0 && q.inorganic()==1,"area toggles");break;
    case 14: require(q.candidate_kind()==1 && q.sort()==3 && q.sort_descending(),"area candidate sort");break;
    case 15: require(q.kind()==m::AreaKind::Workshop && q.link_id()==8 && !q.give() && q.unlink(),"area workshop unlink");break;
    default: throw std::runtime_error("unexpected area operation");
  }
}
flatbuffers::Offset<m::AreaState> areaOperationFixture(flatbuffers::FlatBufferBuilder& b,const m::AreaRequest& q) {
  if(q.operation()==m::AreaOperation::LocationStaffAssignmentsRead) {
    std::vector<flatbuffers::Offset<m::LocationStaffAssignment>> entries;
    if(q.occupation_id()<0)for(int k=0;k<4;++k)entries.push_back(m::CreateLocationStaffAssignment(b,m::LocationStaffAssignmentKind(k),k, k==1?13:k==2?5:1,k==1?23:k==2?0:-1,k==1?7:-1,b.CreateString(k==3?"Synthetic detail":""),b.CreateString(k==1?"SYNTHETIC_WORKSHOP":"")));
    const auto r=m::CreateLocationStaffAssignments(b,651,0,q.occupation_id(),q.religious_entity_id(),q.religious_assignment_id(),5813,9375,9007199254740993ULL,b.CreateVector(entries));
    m::AreaStateBuilder a(b);a.add_operation(q.operation());a.add_location_staff_assignments(r);return a.Finish();
  }
  if(q.operation()==m::AreaOperation::LocationSpecializationRead || q.operation()==m::AreaOperation::LocationSpecializationSet) {
    const bool apply=q.operation()==m::AreaOperation::LocationSpecializationSet;
    const auto r=m::CreateLocationSpecialization(b,651,0,q.occupation_id(),q.religious_entity_id(),q.religious_assignment_id(),5813,9375,9007199254740993ULL,true,apply?q.value()!=0:true);
    m::AreaStateBuilder a(b);a.add_operation(q.operation());a.add_location_specialization(r);
    if(apply)a.add_location_edit_outcome(m::LocationEditOutcome::Completed);return a.Finish();
  }
  if(q.operation()>=m::AreaOperation::LocationReligiousCandidates && q.operation()<=m::AreaOperation::LocationReligiousAssign) {
    const bool apply=q.operation()==m::AreaOperation::LocationReligiousAssign;
    const auto target=m::CreateLocationReligiousStaff(b,651,0,383,2,0,apply?10379:-1,apply?7123:-1,9007199254740994ULL,apply);
    flatbuffers::Offset<m::LocationReligiousCandidates> candidates;
    flatbuffers::Offset<m::LocationReligiousAssignment> assignment;
    if(q.operation()==m::AreaOperation::LocationReligiousCandidates) {
      const auto skill=m::CreateLocationStaffSkill(b,70,3,25,1);
      const auto row=m::CreateLocationStaffCandidate(b,7123,10379,b.CreateString("Synthetic candidate"),3,b.CreateVector(std::vector{skill}),b.CreateString("Synthetic"),b.CreateString("candidate"),13,true,0,809,100000,b.CreateVector(std::vector<uint8_t>{97,255}),b.CreateVector(std::vector<uint8_t>{128,0}));
      candidates=m::CreateLocationReligiousCandidates(b,target,9007199254740993ULL,0,0,1,b.CreateVector(std::vector{row}));
    }
    if(q.operation()==m::AreaOperation::LocationReligiousAssignmentRead)assignment=m::CreateLocationReligiousAssignment(b,target,7123,10379,7120,9007199254740995ULL,9007199254740993ULL,true);
    m::AreaStateBuilder area(b);area.add_operation(q.operation());
    if(candidates.o)area.add_location_religious_candidates(candidates);
    if(assignment.o)area.add_location_religious_assignment(assignment);
    if(apply){area.add_location_religious_staff(target);area.add_location_edit_outcome(m::LocationEditOutcome::Completed);}
    return area.Finish();
  }

  if(q.operation()==m::AreaOperation::LocationReligiousStaffRead || q.operation()==m::AreaOperation::LocationReligiousStaffRemove) {
    const bool apply=q.operation()==m::AreaOperation::LocationReligiousStaffRemove;
    const auto receipt=m::CreateLocationReligiousStaff(b,651,0,383,2,0,apply?-1:9375,apply?-1:5813,9007199254740993ULL,!apply);
    m::AreaStateBuilder area(b);area.add_operation(q.operation());area.add_location_religious_staff(receipt);
    if(apply)area.add_location_edit_outcome(m::LocationEditOutcome::Completed);
    return area.Finish();
  }
  if(q.operation()==m::AreaOperation::LocationRecognitionRead || q.operation()==m::AreaOperation::LocationRecognize) {
    const auto receipt=m::CreateLocationRecognition(b,651,0,383,9007199254740993ULL,2,1,53,10,25,
        m::LocationRecognitionState::RecognizeHighPriest,b.CreateVector(std::vector<int32_t>{41,42}));
    m::AreaStateBuilder area(b);area.add_operation(q.operation());area.add_location_recognition(receipt);
    if(q.operation()==m::AreaOperation::LocationRecognize)area.add_location_edit_outcome(m::LocationEditOutcome::Completed);
    return area.Finish();
  }
  if(q.operation()>=m::AreaOperation::LocationNameRead && q.operation()<=m::AreaOperation::LocationNameEdit) {
    const auto value=m::CreateLocationNameValue(b,b.CreateVector(std::vector<uint8_t>{130,255}),b.CreateVector(std::vector<uint8_t>{}),
        b.CreateVector(std::vector<int32_t>{0,-1,-1,-1,-1,-1,-1}),b.CreateVector(std::vector<int16_t>{0,8,0,0,0,0,0}),0,28,true);
    const auto snapshot=m::CreateLocationNameSnapshot(b,651,0,1,245,0,9007199254740993ULL,value,b.CreateString("Synthetic native header"),b.CreateString("Synthetic English header"));
    flatbuffers::Offset<m::LocationNamePage> page;
    if(q.operation()==m::AreaOperation::LocationNameChoices) {
      const auto first=m::CreateLocationNameChoice(b,0,0,b.CreateString("Synthetic noun"),b.CreateString("Synthetic native"));
      const auto second=m::CreateLocationNameChoice(b,0,1,b.CreateString("Synthetic plural"),b.CreateString("Synthetic native"));
      page=m::CreateLocationNamePage(b,snapshot,6,b.CreateVector(std::vector<uint8_t>{130,255}),37,39,0,false,b.CreateVector(std::vector{first,second}));
    }
    m::AreaStateBuilder area(b);area.add_operation(q.operation());
    if(page.o)area.add_location_name_page(page);else area.add_location_name(snapshot);
    if(q.operation()==m::AreaOperation::LocationNameEdit)area.add_location_edit_outcome(m::LocationEditOutcome::Completed);
    return area.Finish();
  }
  if(q.operation()==m::AreaOperation::LocationStaffEdit || q.operation()==m::AreaOperation::LocationQuantity) {
    std::vector<flatbuffers::Offset<m::LocationSupplyQuantity>> supplies;
    for(uint8_t i=0;i<10;++i)supplies.push_back(m::CreateLocationSupplyQuantity(b,i,0,0));
    const auto details=m::CreateLocationDetails(b,651,0,2,b.CreateString("Synthetic temple"),INT64_MAX,2,false,false,false,-1,0,0,0,false,b.CreateVector(supplies));
    m::AreaStateBuilder area(b);area.add_operation(q.operation());
    area.add_location_edit_outcome(m::LocationEditOutcome::Completed);area.add_location_details(details);return area.Finish();
  }
  if(q.operation()==m::AreaOperation::LocationStaffCandidates) {
    const auto skill=m::CreateLocationStaffSkill(b,58,3,2000000,1);
    const auto row=m::CreateLocationStaffCandidate(b,100,900,b.CreateString("Synthetic candidate"),3,b.CreateVector(std::vector{skill}),b.CreateString("Synthetic"),b.CreateString("candidate"),13,true,128,809,100000,b.CreateVector(std::vector<uint8_t>{97,255}),b.CreateVector(std::vector<uint8_t>{128,0}));
    const auto page=m::CreateLocationStaffCandidates(b,651,0,87,8,INT64_MAX,128,0,129,b.CreateVector(std::vector{row}));
    m::AreaStateBuilder area(b);area.add_operation(q.operation());area.add_location_staff_candidates(page);return area.Finish();
  }
  if(q.operation()==m::AreaOperation::PaintCounts) {
    const auto variant=uint64_t(INT64_MAX)-q.count_generation();
    m::AreaStateBuilder area(b);area.add_operation(q.operation());area.add_count_generation(q.count_generation());
    area.add_painted_count(variant==0?0:variant==1?4:-1);area.add_preview_count(variant==0?0:variant==1?8:2);
    area.add_captured_tick(9876543210);return area.Finish();
  }
  if(q.operation()>=m::AreaOperation::MultiCreate && q.operation()<=m::AreaOperation::MultiFinish) {
    m::AreaStateBuilder area(b);area.add_operation(q.operation());area.add_interaction_id(q.interaction_id());
    area.add_room_outcome(m::AreaRoomOutcome::Completed);
    if(q.operation()==m::AreaOperation::MultiCreate) {
      area.add_undo_token(INT64_MAX);area.add_rooms_created(129);area.add_rooms_in_use(1000);area.add_rooms_unenclosed(2000);
      area.add_rooms_dormitories(7);
    }
    if(q.operation()==m::AreaOperation::MultiUndo)area.add_rooms_removed(129);
    return area.Finish();
  }
  const auto name=b.CreateString("observed"),key=b.CreateString("food/meat");
  const auto zone=m::CreateAreaZoneSettings(b,2,4,0,1,1,0,1);
  const auto extent=b.CreateVector(std::vector<uint8_t>{1});m::TilePos pos(11,12,13);
  m::AreaInfoBuilder info(b);info.add_id(7);info.add_name(name);info.add_origin(&pos);info.add_width(1);info.add_height(1);
  info.add_extents(extent);info.add_revision(INT64_MAX);info.add_zone_label(name);info.add_location_id(99);
  info.add_location_name(name);info.add_religion(name);info.add_organic(0);info.add_inorganic(1);
  info.add_kind(m::AreaKind::Zone);info.add_overlapping(1);info.add_zone_settings(zone);info.add_tile_count(1);info.add_assigned_count(4);
  const auto record=info.Finish();const auto areas=b.CreateVector(std::vector{record});
  const auto setting=m::CreateAreaSettingRow(b,key,5,name,4,3,true);const auto settings=b.CreateVector(std::vector{setting});
  const auto location=m::CreateAreaLocationRow(b,99,name,2,name);const auto locations=b.CreateVector(std::vector{location});
  flatbuffers::Offset<m::AreaOwnerDisplay> ownerDisplay;
  if(q.operation()==m::AreaOperation::CandidateList && q.candidate_kind()==1)
    ownerDisplay=m::CreateAreaOwnerDisplay(b,45,b.CreateString("Native first line"),b.CreateString("Native second line"),b.CreateString("Has Quarters"),343,
      m::CreateAreaNameColor(b,3,3,1,0,3,0,1));
  flatbuffers::Offset<m::SelectionAppearance> ownerIcon;
  if(q.operation()==m::AreaOperation::CandidateList && q.candidate_kind()==1)
    ownerIcon=m::CreateSelectionAppearance(b,b.CreateVectorOfStrings(std::vector<std::string>{"OWNER_PAGE"}),
      b.CreateVectorOfStrings(std::vector<std::string>{"OWNER_PALETTE"}),
      b.CreateVectorOfStructs(std::vector<m::AppearanceLayer>{m::AppearanceLayer(0,2,3,1,1,0,4,5,-1,2)}));
  flatbuffers::Offset<m::AreaAnimalDisplay> animalDisplay;
  const bool animal=q.operation()==m::AreaOperation::CandidateList && q.candidate_kind()==2;
  if(animal)animalDisplay=m::CreateAreaAnimalDisplay(b,27,b.CreateString(""),b.CreateString("Shortened profession"),false,
    b.CreateString("Grazer: requires pasture"),m::CreateAreaNameColor(b,6,0,0,6,0,0,0));
  flatbuffers::Offset<m::AreaAnimalStatus> animalStatus;
  flatbuffers::Offset<m::AreaAnimalContainer> animalContainer;
  if(animal) {
    const auto occupant=m::CreateSelectionAppearance(b,b.CreateVectorOfStrings(std::vector<std::string>{"TEST_OCCUPANT"}),
      b.CreateVectorOfStrings(std::vector<std::string>{}),b.CreateVectorOfStructs(std::vector<m::AppearanceLayer>{m::AppearanceLayer(0,2,3,1,1,65535,0,0,-1,2)}));
    animalStatus=m::CreateAreaAnimalStatus(b,4,2,17);
    animalContainer=m::CreateAreaAnimalContainer(b,1,b.CreateString("TEST_COLOR"),1,9,occupant);
  }
  const bool squad=q.operation()==m::AreaOperation::CandidateList && q.candidate_kind()==3;
  const auto symbol=squad?m::CreateAreaSquadSymbol(b,22,0,127,255,233,61,7):flatbuffers::Offset<m::AreaSquadSymbol>{};
  const auto candidate=m::CreateAreaCandidateRow(b,8,name,name,1,7,true,true,15,ownerDisplay,ownerIcon,
    squad?m::AreaCandidateEntity::Squad:animal?m::AreaCandidateEntity::Unit:m::AreaCandidateEntity::Unknown,animalDisplay,animalStatus,animalContainer,{}, {},symbol);std::vector<flatbuffers::Offset<m::AreaCandidateRow>> candidateRows{candidate};
  if(animal) {
    const auto restraint=m::CreateAreaAnimalRestraint(b,true,b.CreateString("TEST_ROPE_COLOR"));
    const auto status=m::CreateAreaAnimalStatus(b,4,1,18);
    candidateRows.push_back(m::CreateAreaCandidateRow(b,9,name,name,1,0,false,false,-1,{}, {},m::AreaCandidateEntity::Unit,{},status,{},restraint));
    const auto itemColor=m::CreateAreaAnimalItemColor(b,2,3,1);
    candidateRows.push_back(m::CreateAreaCandidateRow(b,10,name,{},-1,0,false,false,-1,{}, {},m::AreaCandidateEntity::Item,{},{},{},{},itemColor));
  }
  const auto candidates=b.CreateVector(candidateRows);
  const auto link=m::CreateAreaLinkRow(b,9,m::AreaKind::Workshop,2,name);const auto links=b.CreateVector(std::vector{link});
  const auto query=b.CreateString(q.query()->str());
  const auto queryBytes=q.query_bytes()?b.CreateVector(q.query_bytes()->data(),q.query_bytes()->size()):flatbuffers::Offset<flatbuffers::Vector<uint8_t>>{};
  m::AreaStateBuilder area(b);area.add_areas(areas);area.add_operation(q.operation());area.add_area_id(7);
  area.add_list_key(key);area.add_candidate_kind(q.candidate_kind());area.add_sort(q.sort());area.add_sort_descending(q.sort_descending());
  area.add_query_bytes(queryBytes);area.add_query(query);area.add_list_revision(INT64_MAX);area.add_captured_tick(9876543210);area.add_omitted(2);area.add_next_cursor(128);
  if(q.operation()==m::AreaOperation::SettingsPage)area.add_settings(settings);
  if(q.operation()==m::AreaOperation::LocationList)area.add_locations(locations);
  if(q.operation()==m::AreaOperation::CandidateList)area.add_candidates(candidates);
  if(q.operation()==m::AreaOperation::Links)area.add_links(links);
  return area.Finish();
}
flatbuffers::Offset<m::WorkOrderState> workOrderFixture(flatbuffers::FlatBufferBuilder& b,bool progress=false) {
  if(progress) {
    // work_orders.lua:651-653,676: filtering progress never includes rows.
    m::WorkOrderStateBuilder domain(b);domain.add_build_phase(3);
    domain.add_build_done(17);domain.add_build_total(128);return domain.Finish();
  }
  // Field provenance: tools/test_work_orders_adapter.py fixture producibility table.
  auto countDescription=b.CreateString("BLOCKS LessThan 10; DF3D estimate: 6 matching (rule met)");
  auto conditionTraits=b.CreateVectorOfStrings(std::vector<std::string>{"f1:0","rc:X"});
  m::WorkOrderConditionBuilder count(b);count.add_kind(0);count.add_index(0);count.add_description(countDescription);
  count.add_editable(true);count.add_compare(3);count.add_threshold(10);count.add_item_type(2);count.add_item_subtype(3);count.add_mat_type(419);count.add_mat_index(7);
  count.add_traits(conditionTraits);count.add_satisfaction(2);count.add_satisfied(true);count.add_estimated(true);count.add_estimate_count(6);auto countRecord=count.Finish();
  auto depDescription=b.CreateString("Order #9 Completed; Satisfied for next check");
  m::WorkOrderConditionBuilder dependency(b);dependency.add_kind(1);dependency.add_index(0);
  dependency.add_description(depDescription);dependency.add_target_order(9);dependency.add_dependency(1);
  dependency.add_satisfaction(2);dependency.add_satisfied(true);dependency.add_editable(true);auto dependencyRecord=dependency.Finish();
  auto conditions=b.CreateVector(std::vector<flatbuffers::Offset<m::WorkOrderCondition>>{countRecord,dependencyRecord});
  auto generated=b.CreateVector(std::vector<int32_t>{555});auto name=b.CreateString("Make wooden bed");
  auto reason=b.CreateString("Finish outstanding jobs before editing");
  auto input=m::CreateWorkOrderInput(b,0,b.CreateString(""),0,5,false);
  auto inputs=b.CreateVector(std::vector{input});
  m::WorkOrderInfoBuilder order(b);order.add_id(0);order.add_revision(epoch);order.add_name(name);
  order.add_total(12);order.add_remaining(3);order.add_frequency(1);order.add_validated(true);order.add_active(false);
  order.add_finished_year(106);order.add_finished_tick(400000);order.add_workshop_id(4);order.add_max_workshops(2);
  order.add_generated_jobs(generated);order.add_conditions(conditions);order.add_editable(false);order.add_reason(reason);
  order.add_position(0);order.add_detail_kind(2);order.add_size_raw(42);order.add_encrust_flags(1092);
  order.add_mat_type(0);order.add_mat_index(5);order.add_material_category(2);order.add_inputs(inputs);
  auto orderRecord=order.Finish();
  auto offices=b.CreateVector(std::vector<int32_t>{1492,1493});auto managerName=b.CreateString("Urist");
  auto position=b.CreateString("Manager");auto job=b.CreateString("Validate work orders");
  m::ManagerRoleBuilder manager(b);manager.add_unit_id(42);manager.add_name(managerName);
  manager.add_position(position);manager.add_offices(offices);manager.add_job(job);auto managerRecord=manager.Finish();
  auto anyName=b.CreateString("Any shop order"), anyReason=b.CreateString("Your manager approves new or changed orders");
  m::WorkOrderInfoBuilder any(b);any.add_id(9);any.add_revision(17);any.add_name(anyName);
  any.add_total(0);any.add_remaining(0);any.add_frequency(4);any.add_active(true);
  any.add_workshop_id(-1);any.add_max_workshops(0);any.add_editable(true);any.add_reason(anyReason);
  any.add_position(1);auto anyRecord=any.Finish();
  auto recipe=m::CreateProductionRecipe(b,b.CreateString("Carpenters:10:-1"),b.CreateString("make bed"));
  auto recipes=b.CreateVector(std::vector<flatbuffers::Offset<m::ProductionRecipe>>{recipe});
  auto choice=m::CreateAreaChoice(b,4,b.CreateString("Carpenter's Workshop #4"));
  auto choices=b.CreateVector(std::vector<flatbuffers::Offset<m::AreaChoice>>{choice});
  auto detail=b.CreateString("Role and office presence are observations, not approval.");
  auto orders=b.CreateVector(std::vector<flatbuffers::Offset<m::WorkOrderInfo>>{orderRecord,anyRecord});
  auto managers=b.CreateVector(std::vector<flatbuffers::Offset<m::ManagerRole>>{managerRecord});
  auto mat=m::CreateWorkOrderMaterial(b,0,5,b.CreateString("material"));auto mats=b.CreateVector(std::vector{mat});
  auto trait=m::CreateWorkOrderTrait(b,b.CreateString("rc:X"),b.CreateString(""));auto traits=b.CreateVector(std::vector{trait});
  auto type=m::CreateWorkOrderItemType(b,2,3,b.CreateString("type"));auto types=b.CreateVector(std::vector{type});
  auto group=m::CreateWorkOrderGroup(b,0,0,-1,b.CreateString("Carpenter's Workshop"),1);auto groups=b.CreateVector(std::vector{group});
  auto task=m::CreateWorkOrderTask(b,b.CreateString("0:1:a0:0:0:1:/1:21:0"),b.CreateString("Bed order -1"),10,b.CreateString(""),-1,-1,-1,-1);auto tasks=b.CreateVector(std::vector{task});
  m::WorkOrderStateBuilder domain(b);domain.add_materials(mats);domain.add_traits(traits);domain.add_types(types);domain.add_groups(groups);domain.add_tasks(tasks);
  domain.add_total(128);domain.add_list_revision(INT64_MAX);domain.add_build_phase(0);domain.add_build_done(0);domain.add_build_total(0);
  domain.add_orders(orders);domain.add_managers(managers);
  domain.add_recipes(recipes);domain.add_choices(choices);domain.add_detail(detail);
  domain.add_next_cursor(71);return domain.Finish();
}
// Synthetic native records: two named definitions, paging filler and codec sentinels.
flatbuffers::Offset<m::CitizenState> citizenFixture(flatbuffers::FlatBufferBuilder& b,
    const m::ConstructionRequest& request) {
  using A=m::ManagementAction;
  const auto action=request.action();const auto* q=request.citizen();
  if(action==A::WorkDetailEdit && q->name() && q->name()->str()=="UnknownMarker") {
    m::CitizenStateBuilder c(b);c.add_outcome_unknown(true);return c.Finish();
  }
  if(action>=A::WorkDetailCreate && action<=A::CitizenWorkScope) {
    // Boundary observations are assembled from citizens.lua:55-62 (overflow), 63-75 (check_row).
    // INT64_MAX is a transport boundary, not a claim about a recorded hash.
    auto empty=b.CreateString("");auto error=b.CreateString("Row exceeds name cap");
    auto labors=b.CreateVector(std::vector<int16_t>{});auto names=b.CreateVectorOfStrings(std::vector<std::string>{});
    auto members=b.CreateVector(std::vector<int32_t>{});
    std::vector<flatbuffers::Offset<m::WorkDetailInfo>> ds;
    std::vector<flatbuffers::Offset<m::CitizenInfo>> us;
    if(action!=A::WorkDetailDelete && action!=A::CitizenWorkScope) {
      auto name=b.CreateString(action==A::WorkDetailCreate?"Custom Detail 0":"");
      m::WorkDetailInfoBuilder d(b);d.add_index(0);d.add_revision(INT64_MAX);d.add_name(name);d.add_reason(empty);
      d.add_labors(labors);d.add_labor_names(names);d.add_assigned_units(members);d.add_mode(1);
      d.add_editable(true);d.add_mode_editable(true);
      d.add_icon(action==A::WorkDetailCreate?10:q->edit()==1?-2:q->edit()==2?-1:18);
      if(action==A::WorkDetailEdit)d.add_row_error(error);
      ds.push_back(d.Finish());
    }
    if(action==A::CitizenWorkScope) {
      m::TilePos origin(0,0,0);m::CitizenInfoBuilder u(b);u.add_id(q->unit_id());u.add_origin(&origin);
      u.add_name(empty);u.add_profession(empty);u.add_job(empty);u.add_reason(empty);u.add_labors(labors);u.add_labor_names(names);
      u.add_eligible(true);
      u.add_revision(INT64_MAX);u.add_only_assigned_jobs(q->only_assigned()==1);u.add_row_error(error);u.add_portrait_state(3);
      us.push_back(u.Finish());
    }
    auto details=b.CreateVector(ds);auto citizens=b.CreateVector(us);
    auto recalc=b.CreateString(action==A::WorkDetailDelete?"Native recalculation failed; labors may be stale":"");
    m::CitizenStateBuilder c(b);c.add_details(details);c.add_citizens(citizens);c.add_detail_list_revision(INT64_MAX);
    if(action==A::WorkDetailCreate || action==A::WorkDetailEdit)c.add_selected_detail(0);
    if(action==A::CitizenWorkScope)c.add_selected_unit(q->unit_id());
    c.add_recalc_done(1);c.add_recalc_total(5000);c.add_recalc_error(recalc);
    return c.Finish();
  }
  const bool sentinels=q->query() && q->query()->str()=="codec sentinels";
  std::vector<flatbuffers::Offset<m::WorkDetailInfo>> details;
  std::vector<flatbuffers::Offset<m::CitizenInfo>> people;
  auto detail=[&](int index) {
    auto name=b.CreateString(index==0?"Miners":index==1?"Custom":"Detail "+std::to_string(index));
    auto reason=b.CreateString(sentinels?"An external labor controller owns assignments":"");
    auto labors=b.CreateVector(index==0?std::vector<int16_t>{0}:std::vector<int16_t>{0,1});
    auto labels=b.CreateVectorOfStrings(index==0?std::vector<std::string>{"Mining"}:std::vector<std::string>{"Mining","Stone Hauling"});
    std::vector<int32_t> memberIds=index==1?std::vector<int32_t>{0}:std::vector<int32_t>{};
    if(action==A::WorkDetailMembership && index==q->detail_index())
      memberIds=q->member()==1?std::vector<int32_t>{q->unit_id()}:std::vector<int32_t>{};
    auto members=b.CreateVector(memberIds);
    m::WorkDetailInfoBuilder d(b);d.add_index(index);d.add_revision(7);d.add_name(name);
    d.add_mode(action==A::WorkDetailMode && !(q->mode()==1 && index==0)?q->mode():index==1?1:3);d.add_no_modify(index==0);d.add_cannot_be_everybody(index==0);
    d.add_editable(!sentinels);d.add_mode_editable(!sentinels);d.add_reason(reason);
    d.add_labors(labors);d.add_labor_names(labels);d.add_assigned_units(members);
    details.push_back(d.Finish());
  };
  auto person=[&](int id,bool inspect) {
    auto name=b.CreateString("Citizen "+std::to_string(id));auto profession=b.CreateString(id==0?"Carpenter":"Miner");
    auto job=b.CreateString(sentinels?"Socialize":id==0?"Dig":"No current job");auto reason=b.CreateString("");
    auto labors=b.CreateVector(inspect?std::vector<int16_t>{0,1}:std::vector<int16_t>{});
    auto labels=b.CreateVectorOfStrings(inspect?std::vector<std::string>{"Mining","Stone Hauling"}:std::vector<std::string>{});
    std::vector<flatbuffers::Offset<m::CitizenRole>> roles;
    if(inspect)roles.push_back(m::CreateCitizenRole(b,b.CreateString("Manager"),250));
    auto roleRows=b.CreateVector(roles);
    std::vector<flatbuffers::Offset<m::CitizenWorkDetail>> assigned;
    if(action==A::WorkDetailMembership && id==q->unit_id()) {
      if(q->member()==1)assigned.push_back(m::CreateCitizenWorkDetail(b,q->detail_index(),9,
          b.CreateString(q->detail_index()==1?"Custom":"Detail "+std::to_string(q->detail_index()))));
    } else if(id==0)assigned.push_back(m::CreateCitizenWorkDetail(b,1,9,b.CreateString(inspect?"Custom":"")));
    auto assignments=b.CreateVector(assigned);m::TilePos pos(1,2,3);
    m::CitizenInfoBuilder u(b);u.add_id(id);u.add_name(name);u.add_profession(profession);
    u.add_job(job);u.add_reason(reason);u.add_age(42);u.add_has_stress(true);u.add_stress(10);
    u.add_origin(&pos);u.add_can_focus(true);u.add_eligible(true);u.add_labors(labors);
    u.add_labor_names(labels);u.add_roles(roleRows);u.add_assigned_details(assignments);
    u.add_only_assigned_jobs(id==1);u.add_profession_color(id==0?14:7);u.add_profession_id(id==0?2:0);
    u.add_social_activity(sentinels);u.add_job_type(sentinels?-1:id==0?5:-1);people.push_back(u.Finish());
  };
  uint32_t next=0;int selectedUnit=-1,selectedDetail=-1;
  if(action==A::WorkDetailList) {
    for(int i=q->cursor();i<18 && details.size()<16;++i)detail(i);
    if(q->cursor()+details.size()<18)next=q->cursor()+details.size();
  } else if(action==A::CitizenList) {
    for(int i=q->cursor();i<34 && people.size()<32;++i)person(i,false);
    if(q->cursor()+people.size()<34)next=q->cursor()+people.size();
  } else if(action==A::CitizenInspect) {person(q->unit_id(),true);selectedUnit=q->unit_id();}
  else {
    detail(q->detail_index());selectedDetail=q->detail_index();
    if(q->unit_id()>=0){person(q->unit_id(),true);selectedUnit=q->unit_id();}
  }
  auto rows=b.CreateVector(details);auto citizens=b.CreateVector(people);
  auto info=b.CreateString("Roles and office ownership are read-only; appointments are not exposed.");
  m::CitizenStateBuilder c(b);c.add_details(rows);c.add_citizens(citizens);
  c.add_selected_unit(selectedUnit);c.add_selected_detail(selectedDetail);c.add_next_cursor(next);
  c.add_external_controller(sentinels);c.add_detail(info);return c.Finish();
}
// Synthetic adapter-producible observations, using the Kitchen two-input template
// exercised in test_production_adapter.py; no native screen data is involved.
flatbuffers::Offset<m::ProductionState> productionFixture(flatbuffers::FlatBufferBuilder& b,const m::ConstructionRequest& request) {
  using A=m::ManagementAction;
  const auto action=request.action();const auto* q=request.production();
  if(action==A::ProductionInspect && q->locate_item()) {
    const m::TilePos pos(123,456,17);auto target=m::CreateItemPosition(b,q->item_id(),&pos);
    m::ProductionStateBuilder p(b);p.add_item_position(target);return p.Finish();
  }
  if(action==A::ProductionInspect && q->item_id()>=0) {
    auto row=m::CreateBuildingContentsItem(b,q->item_id(),2,b.CreateString("Synthetic item"),true,false,false,true,true,false,false,true,53,b.CreateString("PLANT:POD_SWEET:SEED"),b.CreateString(""));
    flatbuffers::Offset<m::ItemBuildingHolder> holder;
    if(q->item_id()==47492)holder=m::CreateItemBuildingHolder(b,968,4,b.CreateString("Synthetic holder"));
    auto item=m::CreateBuildingItemSnapshot(b,968,9007199254740993ULL,true,false,row,b.CreateString("<1"),b.CreateString("Synthetic description"),holder);
    m::ProductionStateBuilder p(b);p.add_selected_building(968);p.add_item(item);return p.Finish();
  }
  if((action==A::ProductionInspect && q->building_id()==3) || action==A::FarmEdit) {
    std::vector<flatbuffers::Offset<m::NativeFarmCrop>> rows{
      m::CreateNativeFarmCrop(b,176,b.CreateString("Sweet pods"),false,true,b.CreateString("POD_SWEET")),
      m::CreateNativeFarmCrop(b,175,b.CreateString("Plump helmets"),true,false,b.CreateString("MUSHROOM_HELMET_PLUMP"))};
    std::vector<int32_t> seasons{175,-1,176,-1};
    if(action==A::FarmEdit && q->farm_operation()==m::FarmOperation::Crop)seasons.at(q->season())=q->crop_id();
    auto farm=m::CreateFarmSnapshot(b,3,9007199254740993ULL,action==A::FarmEdit?q->season():1,1,
      b.CreateVector(seasons),b.CreateVector(rows),4,29,
      q->farm_operation()==m::FarmOperation::FertilizationToggle?25:2,
      q->farm_operation()==m::FarmOperation::SeasonalFertilization?q->seasonal_fertilization()!=0:true,b.CreateString(q->farm_operation()==m::FarmOperation::Rename?q->farm_name()->str():"test farm"),b.CreateString("Test farm"),false,false,false);
    m::ProductionStateBuilder p(b);p.add_selected_building(3);p.add_farm(farm);
    if(action==A::FarmEdit)p.add_farm_edit_outcome(m::FarmEditOutcome::Completed);
    return p.Finish();
  }
  const bool list=action==A::ProductionList;
  const bool farm=!list && q->building_id()==3;
  std::vector<flatbuffers::Offset<m::ProductionBuilding>> buildings;
  auto building=[&](int id,const char* name,const char* kind,int queue) {
    m::TilePos pos(5,6,2);
    buildings.push_back(m::CreateProductionBuilding(b,id,b.CreateString(name),b.CreateString(kind),&pos,(list || action==A::ProductionInspect)?2:3,3,queue));
  };
  // A scan of 512 buildings can yield two visible production rows, then resume
  // at id 1024; the intervening rows are hidden or not production buildings.
  if(list) {
    if(q->cursor()==1024)building(1024,"Carpenters","Carpenters",0);
    else {building(0,"Carpenters","Carpenters",0);building(3,"Farm","FarmPlot",0);}
  }
  else if(farm)building(3,"Farm","FarmPlot",0);
  else building(q->building_id(),"Kitchen","Kitchen",action==A::ProductionQueue?3:2);
  std::vector<flatbuffers::Offset<m::ProductionRecipe>> recipes;
  std::vector<flatbuffers::Offset<m::ProductionJob>> jobs;
  std::vector<flatbuffers::Offset<m::FarmCrop>> crops;
  std::vector<int32_t> seasons;
  std::string detail;
  if(!list && !farm) {
    // workshops.lua:325-331; production.lua:23-34; DFHack bitfields iterate by bit index.
    // NONE prose is a native gap escalated to 06-B; preserve the emitted text.
    auto first=m::CreateProductionRequirement(b,b.CreateString("NONE, unrotten, cookable, solid"),1,-1);
    auto second=m::CreateProductionRequirement(b,b.CreateString("NONE, unrotten, cookable"),1,-1);
    auto needs=b.CreateVector(std::vector{first,second});
    recipes.push_back(m::CreateProductionRecipe(b,b.CreateString("builtin:114:2"),b.CreateString("prepare easy meal"),needs));
    // Queue appends a new awaiting job; the existing assigned/suspended pair stays.
    for(int i=0;i<(action==A::ProductionQueue?3:2);++i) {
      const int jobId=action==A::ProductionJobEdit && !q->cancel() && i==0?q->job_id():10+i;
      auto name=b.CreateString("job "+std::to_string(jobId));
      const bool editing=action==A::ProductionJobEdit && !q->cancel() && i==0;
      const bool suspended=i==1 || (editing && q->suspend()==1);
      const bool assigned=i==0 && !suspended;
      const bool repeating=i==2?q->repeat()==1:i==0 && (!editing || q->repeat()!=0);
      auto worker=b.CreateString(assigned?"Worker":"");
      auto status=b.CreateString(suspended?"Suspended by native state":assigned?"Worker assigned":"Awaiting worker or inputs; native cause is not exposed");
      m::ProductionJobBuilder j(b);j.add_id(jobId);j.add_name(name);j.add_job_type(114);
      j.add_repeat(repeating);j.add_suspended(suspended);
      j.add_worker_id(assigned?7:-1);j.add_worker_name(worker);j.add_completion_timer(i==0?17:-1);
      j.add_attached_items(i==0?1:0);j.add_editable(true);j.add_status(status);j.add_requirements(needs);
      jobs.push_back(j.Finish());
    }
    detail="Native workers select and haul inputs; queueing does not guarantee materials or labor. Work orders are not yet exposed. Workshop restricts workers (2).";
  } else if(farm) {
    crops.push_back(m::CreateFarmCrop(b,0,b.CreateString("allseason"),15,600));
    crops.push_back(m::CreateFarmCrop(b,1,b.CreateString("spring only"),1,0));
    seasons={0,-1,0,-1};
    detail="Seasonal crop selection; seed counts are informational. Fertilization and new farm placement are not yet exposed.";
  }
  auto bs=b.CreateVector(buildings);auto rs=b.CreateVector(recipes);auto js=b.CreateVector(jobs);
  auto cs=b.CreateVector(crops);auto ss=b.CreateVector(seasons);auto text=b.CreateString(detail);
  m::ProductionStateBuilder p(b);p.add_buildings(bs);p.add_recipes(rs);p.add_jobs(js);p.add_crops(cs);
  p.add_seasonal_crops(ss);p.add_current_season(farm?0:-1);p.add_selected_building(list?-1:q->building_id());
  p.add_created_job(action==A::ProductionQueue?12:-1);p.add_next_cursor(list && q->cursor()==0?1024:0);p.add_detail(text);
  return p.Finish();
}
// reports.lua:11-23,31,57-68: native keys, blank detail and exclusive cursor.
flatbuffers::Offset<m::ReportState> reportFixture(flatbuffers::FlatBufferBuilder& b,const m::ConstructionRequest& request) {
  const auto& q=*request.report();
  std::vector<int32_t> ids;
  int32_t next=-1;
  if(request.action()==m::ManagementAction::ReportInspect) {
    if(q.id()!=999999)ids.push_back(q.id());
  } else if(!q.query() || q.query()->size()==0) {
    // build/evidence/native/e7/findings.md:36: native is oldest-first; pin current bridge newest-first for 08-B.
    for(int id=1099;id>=1083;--id)if(q.before_id()<0 || id<q.before_id())ids.push_back(id);
    for(int id:{41,0})if(q.before_id()<0 || id<q.before_id())ids.push_back(id);
    if(ids.size()>16){ids.resize(16);next=ids.back();}
  }
  std::vector<flatbuffers::Offset<m::ReportInfo>> rows;
  for(auto id:ids) {
    const int kind=id==1098?1:id==1097?2:0;
    auto category=b.CreateString(kind==0?"CANCEL_JOB":kind==1?"MOOD_BUILDING_CLAIMED":"Unknown");
    auto text=b.CreateString(id==1096?std::string(16384,'x'):"Doren Thosbutalath, Dwarven Child cancels Store item in stockpile: Item inaccessible.");
    m::ReportInfoBuilder row(b);row.add_id(id);row.add_category(category);row.add_text(text);
    row.add_year(106);row.add_year_tick(139200);row.add_repeat_count(2);row.add_continuation(id==1099);
    row.add_text_complete(id!=1096);
    if(kind!=2){row.add_x(2);row.add_y(3);row.add_z(4);row.add_position_visible(true);}
    if(kind==0){row.add_x2(5);row.add_y2(6);row.add_z2(7);row.add_position2_visible(true);}
    rows.push_back(row.Finish());
  }
  // reports.lua:30 and management.cpp:616: missing reports omit announcements_only (false).
  const bool missing=request.action()==m::ManagementAction::ReportInspect && q.id()==999999;
  return m::CreateReportState(b,b.CreateVector(rows),next,!missing && q.announcements_only(),b.CreateString(""));
}
int validateReportFixtures() {
  try {
    int checked=0;
    for(int variant=0;variant<10;++variant) {
      flatbuffers::FlatBufferBuilder rb;
      const bool inspect=variant>=6;
      auto payload=m::CreateReportRequest(rb,inspect?(variant==6?0:variant==7?41:variant==8?999999:INT32_MAX):-1,
          variant==1?1084:variant==4?0:variant==5?INT32_MAX:-1,
          rb.CreateString(variant==3?std::string(128,'q'):""),variant!=2);
      m::ConstructionRequestBuilder r(rb);r.add_schema_version(m::kManagementVersion);r.add_client_id(1);
      r.add_seq(1);r.add_world_epoch(epoch);r.add_action(inspect?m::ManagementAction::ReportInspect:m::ManagementAction::ReportList);r.add_report(payload);
      rb.Finish(r.Finish());auto* q=flatbuffers::GetRoot<m::ConstructionRequest>(rb.GetBufferPointer());
      if(auto error=m::validateConstructionRequest(*q))throw std::runtime_error(*error);
      flatbuffers::FlatBufferBuilder b;auto report=reportFixture(b,*q);
      auto message=b.CreateString(variant==8?"Report no longer exists":inspect?"Native report":"Native reports");
      m::ManagementStateBuilder state(b);state.add_schema_version(m::kManagementVersion);state.add_revision(1);
      state.add_world_epoch(epoch);state.add_client_id(1);state.add_request_seq(1);state.add_action(q->action());
      state.add_status(variant==8?m::ManagementStatus::Rejected:m::ManagementStatus::Ok);state.add_message(message);state.add_report(report);
      b.Finish(state.Finish());
      flatbuffers::Verifier verifier(b.GetBufferPointer(),b.GetSize());require(verifier.VerifyBuffer<m::ManagementState>(nullptr),"report fixture shape");
      if(auto error=m::validateManagementState(*flatbuffers::GetRoot<m::ManagementState>(b.GetBufferPointer())))throw std::runtime_error(*error);
      ++checked;
    }
    std::cout<<"REPORT_CONTRACT_FIXTURES_PASS "<<checked<<"\n";return 0;
  } catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}
}
int sessionNotifications(const char* path) {
#ifdef _WIN32
  HANDLE mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,
      DWORD(sh::regionSize(m::kSessionCapacity,m::kSessionCommandCapacity)),m::kSessionRegionName);
  if(!mapping || GetLastError()==ERROR_ALREADY_EXISTS) {
    if(mapping)CloseHandle(mapping);
    std::ofstream(path)<<"incomplete";return 77;
  }
  auto* region=static_cast<sh::RegionHeader*>(MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,0));
  if(!region){CloseHandle(mapping);std::ofstream(path)<<"failed";return 1;}
  int result=0;
  try {
    sh::initRegion(region,m::kSessionVersion,m::kSessionCapacity,m::kSessionCommandCapacity);
    auto* owner=m::sessionOwner(region);
    sh::atomicStoreRelease(&owner->created,sh::processCreated(GetCurrentProcess()));
    sh::atomicStoreRelease(&owner->generation,1);sh::atomicStoreRelease(&owner->pid,GetCurrentProcessId());
    flatbuffers::FlatBufferBuilder b;
    std::vector<flatbuffers::Offset<m::ActiveNotificationGroup>> groups;
    // notification_groups.h:26-40: counts retain source sizes, refs cap at 256.
    std::vector<flatbuffers::Offset<m::UnitReportReference>> units;
    groups.push_back(m::CreateActiveNotificationGroup(b,m::NotificationCategory::JobFailed,
        b.CreateVector(std::vector<int32_t>{0,41}),2,b.CreateVector(units),0,true));
    units={m::CreateUnitReportReference(b,17,m::UnitReportCategory::Combat),m::CreateUnitReportReference(b,18,m::UnitReportCategory::Sparring)};
    groups.push_back(m::CreateActiveNotificationGroup(b,m::NotificationCategory::Combat,
        b.CreateVector(std::vector<int32_t>{}),0,b.CreateVector(units),2,true));
    std::vector<int32_t> ids;for(int id=0;id<256;++id)ids.push_back(id);
    units.clear();groups.push_back(m::CreateActiveNotificationGroup(b,m::NotificationCategory::Weather,
        b.CreateVector(ids),300,b.CreateVector(units),0,false));
    auto records=b.CreateVector(groups);
    m::SessionStateBuilder state(b);state.add_schema_version(m::kSessionVersion);state.add_revision(1);
    state.add_phase(m::SessionPhase::Ready);state.add_fortress_valid(true);state.add_fortress_epoch(epoch);
    state.add_active_notifications(records);state.add_active_notifications_complete(true);b.Finish(state.Finish());
    if(auto error=m::validateSessionState(*flatbuffers::GetRoot<m::SessionState>(b.GetBufferPointer())))throw std::runtime_error(*error);
    require(sh::publishSnapshot(region,b.GetBufferPointer(),b.GetSize(),0),"session publish");
    {std::ofstream(path)<<"ready";}
    const auto stop=std::chrono::steady_clock::now()+std::chrono::seconds(30);
    while(std::chrono::steady_clock::now()<stop && std::filesystem::exists(path))
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
  } catch(const std::exception& error){std::ofstream(path)<<"failed";std::cerr<<error.what()<<"\n";result=1;}
  UnmapViewOfFile(region);CloseHandle(mapping);return result;
#else
  std::ofstream(path)<<"unsupported";
  std::cout<<"QA_INCOMPLETE: Windows shared memory required\n";return 77;
#endif
}
// agreements.lua:19-21,33-90,98-104: synthetic native records, not UI prose.
// e8/findings.md Native wording and e12/findings.md items 2,4,5: pin current
// enum descriptions and continuing membership; native captions/link need 07-B.
constexpr const char* agreementDetail="Pending means a native unapproved petition. Accepted and concluded are native states; no denial or expiry is inferred.";
flatbuffers::Offset<m::AgreementState> agreementFixture(flatbuffers::FlatBufferBuilder& b,const m::ConstructionRequest& request) {
  const auto* q=request.agreement();const bool inspect=request.action()==m::ManagementAction::AgreementInspect;
  std::vector<flatbuffers::Offset<m::AgreementInfo>> rows;
  for(int source:{212,205,190,150,120}) {
    if(inspect && source!=212)continue;
    if(!inspect) {
      if(q->before_id()>=0 && source>=q->before_id())continue;
      if(q->pending_only() && source!=212 && source!=190)continue;
      const auto query=q->query()?q->query()->str():"";
      if(!query.empty() && !(query=="guild" && (source==212 || source==120)) && query!=std::to_string(source))continue;
    }
    const bool pending=source==212 || source==190, partial=source==190 || source==150;
    const bool temple=source==205;
    auto description=b.CreateString(partial?(source==190?"Residency":"Citizenship"):
        temple?"TEMPLE tier 1 / The Bejeweled Creed":"GUILDHALL tier 1 for MASON");
    m::AgreementDetailBuilder term(b);term.add_id(0);term.add_kind(partial?(source==190?2:3):12);
    term.add_site_id(378);term.add_year(106);term.add_year_tick(168260);term.add_applicant_party(0);term.add_government_party(1);
    if(!partial){term.add_location_type(temple?2:11);term.add_tier(1);term.add_profession(temple?-1:9);term.add_deity_type(temple?1:-1);term.add_deity_id(temple?2210:-1);}
    term.add_description(description);auto terms=b.CreateVector(std::vector{term.Finish()});
    auto applicant=m::CreateAgreementParty(b,0,b.CreateVector(partial?std::vector<int32_t>{}:std::vector<int32_t>{temple?2210:780}),
        b.CreateVector(partial?std::vector<int32_t>{5120}:std::vector<int32_t>{}),
        b.CreateString(partial?"Urist Lorbamoth":temple?"The Bejeweled Creed":"The Whiskered Guild"));
    auto government=m::CreateAgreementParty(b,1,b.CreateVector(std::vector<int32_t>{483}),b.CreateVector(std::vector<int32_t>{}),b.CreateString("The Iron Realm"));
    auto parties=b.CreateVector(std::vector{applicant,government});
    std::string reason=partial?"Partial record: some native subject terms are not yet displayed":"";
    if(pending)reason+=(partial?"; ":"")+std::string("Pending native petition; response controls are not yet verified");
    auto why=b.CreateString(reason);
    m::AgreementInfoBuilder row(b);row.add_id(inspect?q->id():source);
    row.add_status(pending?m::AgreementStatus::Pending:source==150?m::AgreementStatus::Unapproved:source==120?m::AgreementStatus::Concluded:m::AgreementStatus::Accepted);
    row.add_not_approved(pending || source==150);row.add_concluded(source==120);row.add_continuing(temple);
    row.add_complete(!partial);row.add_summary(description);row.add_reason(why);row.add_details(terms);row.add_parties(parties);rows.push_back(row.Finish());
  }
  return m::CreateAgreementState(b,b.CreateVector(rows),-1,q->pending_only(),b.CreateString(agreementDetail));
}
int validateAgreementFixtures() {
  try {
    for(int variant=0;variant<8;++variant) {
      flatbuffers::FlatBufferBuilder rb;const bool inspect=variant>=5;
      auto payload=m::CreateAgreementRequest(rb,inspect?(variant==5?212:variant==6?0:2147483000):-1,
          variant==4?205:-1,rb.CreateString(variant==2?"guild":variant==3?"205":""),variant==1);
      m::ConstructionRequestBuilder r(rb);r.add_schema_version(m::kManagementVersion);r.add_client_id(1);r.add_seq(1);r.add_world_epoch(epoch);
      r.add_action(inspect?m::ManagementAction::AgreementInspect:m::ManagementAction::AgreementList);r.add_agreement(payload);rb.Finish(r.Finish());
      auto* q=flatbuffers::GetRoot<m::ConstructionRequest>(rb.GetBufferPointer());
      if(auto error=m::validateConstructionRequest(*q))throw std::runtime_error(*error);
      flatbuffers::FlatBufferBuilder b;auto fixture=agreementFixture(b,*q);auto message=b.CreateString("Native agreements");
      m::ManagementStateBuilder state(b);state.add_schema_version(m::kManagementVersion);state.add_revision(1);state.add_world_epoch(epoch);
      state.add_client_id(1);state.add_request_seq(1);state.add_action(q->action());state.add_status(m::ManagementStatus::Ok);state.add_message(message);state.add_agreement(fixture);
      b.Finish(state.Finish());flatbuffers::Verifier verifier(b.GetBufferPointer(),b.GetSize());
      require(verifier.VerifyBuffer<m::ManagementState>(nullptr),"agreement fixture shape");
      if(auto error=m::validateManagementState(*flatbuffers::GetRoot<m::ManagementState>(b.GetBufferPointer())))throw std::runtime_error(*error);
    }
    std::cout<<"AGREEMENT_CONTRACT_FIXTURES_PASS 8\n";return 0;
  } catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}
}
int main(int argc,char** argv) {
  if(argc>1 && std::string(argv[1])=="--validate-agreement-fixtures")return validateAgreementFixtures();
  if(argc>1 && std::string(argv[1])=="--validate-report-fixtures")return validateReportFixtures();
  if(argc==3 && std::string(argv[1])=="--session-notifications")return sessionNotifications(argv[2]);
  if(argc>1 && std::string(argv[1])=="--validate-production-fixtures") {
    try {
      int checked=0;
      for(int action=15;action<=19;++action)for(int variant=0;variant<(action==19?8:action==18?5:2);++variant) {
        flatbuffers::FlatBufferBuilder rb;
        auto payload=m::CreateProductionRequest(rb,action==15?-1:action==19 || (action==16 && variant==1)?3:1,
            action==18?(variant==4?12:10):-1,rb.CreateString(action==17?"builtin:114:2":""),rb.CreateString(action==15 && variant==1?"#1024":""),action==15 && variant==1?1024:0,
            action==17?variant:action==18 && variant<2?variant:-1,
            action==18 && variant>=2 && variant<4?variant-2:-1,action==18 && variant==4,
            action==19?variant/2:-1,action==19 && variant<4 && variant%2==0?0:-1,action==19?9007199254740993ULL:0,
            action==19 && variant>=4?(variant==4 || variant==7?m::FarmOperation::FertilizationToggle:m::FarmOperation::SeasonalFertilization):m::FarmOperation::Crop,
            action==19 && (variant==5 || variant==6)?variant-5:-1);
        m::ConstructionRequestBuilder request(rb);request.add_schema_version(m::kManagementVersion);
        request.add_client_id(1);request.add_seq(1);request.add_world_epoch(epoch);
        request.add_action(static_cast<m::ManagementAction>(action));request.add_production(payload);rb.Finish(request.Finish());
        auto* q=flatbuffers::GetRoot<m::ConstructionRequest>(rb.GetBufferPointer());
        if(auto error=m::validateConstructionRequest(*q))throw std::runtime_error(*error);
        flatbuffers::FlatBufferBuilder b;auto fixture=productionFixture(b,*q);
        m::ManagementStateBuilder state(b);state.add_schema_version(m::kManagementVersion);state.add_revision(1);
        state.add_world_epoch(epoch);state.add_client_id(1);state.add_request_seq(1);state.add_action(q->action());
        state.add_status(m::ManagementStatus::Ok);state.add_production(fixture);b.Finish(state.Finish());
        flatbuffers::Verifier verifier(b.GetBufferPointer(),b.GetSize());
        require(verifier.VerifyBuffer<m::ManagementState>(nullptr),"production fixture shape");
        if(auto error=m::validateManagementState(*flatbuffers::GetRoot<m::ManagementState>(b.GetBufferPointer())))throw std::runtime_error(*error);
        ++checked;
      }
      std::cout<<"PRODUCTION_CONTRACT_FIXTURES_PASS "<<checked<<"\n";return 0;
    } catch(const std::exception& error) {std::cerr<<error.what()<<"\n";return 1;}
  }
  // Validate the same response builder without opening a shared-memory channel.
  if(argc>1 && std::string(argv[1])=="--validate-fixtures") {
    try {
      int checked=0;
      for(int action=28;action<=33;++action)for(int variant=0;variant<3;++variant) {
        flatbuffers::FlatBufferBuilder requestBuffer;
        auto payload=m::CreateCitizenRequest(requestBuffer,action==28 || action==30?-1:0,
            action==33 && variant==0?0:action>=31?1:-1,action>=32?7:0,
            action==28?variant*16:action==30?variant*8:0,
            requestBuffer.CreateString(action==31 && variant==2?"codec sentinels":""),action==32?variant%2:-1,action==33?variant+1:-1,0,0,0,-1,action==30 && variant>0?7:0);
        m::ConstructionRequestBuilder request(requestBuffer);request.add_schema_version(m::kManagementVersion);
        request.add_client_id(1);request.add_seq(1);request.add_world_epoch(epoch);
        request.add_action(static_cast<m::ManagementAction>(action));request.add_citizen(payload);
        requestBuffer.Finish(request.Finish());
        auto* q=flatbuffers::GetRoot<m::ConstructionRequest>(requestBuffer.GetBufferPointer());
        if(auto error=m::validateConstructionRequest(*q))throw std::runtime_error(*error);
        flatbuffers::FlatBufferBuilder b;auto fixture=citizenFixture(b,*q);
        m::ManagementStateBuilder state(b);state.add_schema_version(m::kManagementVersion);
        state.add_revision(1);state.add_world_epoch(epoch);state.add_client_id(1);state.add_request_seq(1);
        state.add_action(q->action());state.add_status(m::ManagementStatus::Ok);state.add_citizen(fixture);
        b.Finish(state.Finish());
        if(auto error=m::validateManagementState(*flatbuffers::GetRoot<m::ManagementState>(b.GetBufferPointer())))
          throw std::runtime_error(*error);
        if(action==31 && variant==2) {
          const auto* c=flatbuffers::GetRoot<m::ManagementState>(b.GetBufferPointer())->citizen();
          require(c->external_controller() && !c->details()->Get(0)->editable() && !c->details()->Get(0)->mode_editable(),"external controller sentinel flags");
          require(c->details()->Get(0)->reason()->str()=="An external labor controller owns assignments","external controller sentinel reason");
          require(c->citizens()->Get(0)->social_activity() && c->citizens()->Get(0)->job_type()==-1 && c->citizens()->Get(0)->job()->str()=="Socialize","social activity sentinel");
        }
        if(action==33 && variant==0)
          require(flatbuffers::GetRoot<m::ManagementState>(b.GetBufferPointer())->citizen()->details()->Get(0)->mode()==3,
              "cannot-be-everybody fixture preserves stored mode");
        ++checked;
      }
      for(int action=64;action<=67;++action)for(int edit=1;edit<=(action==66?3:1);++edit) {
        flatbuffers::FlatBufferBuilder rb;
        auto name=rb.CreateString(action==66 && edit==1?"MinersX":"");
        auto labors=rb.CreateVector(action==66 && edit==2?std::vector<int16_t>{1}:std::vector<int16_t>{});
        m::CitizenRequestBuilder c(rb);c.add_expected_revision(INT64_MAX);c.add_name(name);c.add_labors(labors);
        if(action==65 || action==66)c.add_detail_index(0);
        if(action==66)c.add_edit(edit);
        if(action==67){c.add_unit_id(0);c.add_only_assigned(1);}
        auto payload=c.Finish();m::ConstructionRequestBuilder request(rb);request.add_client_id(1);request.add_seq(1);
        request.add_world_epoch(epoch);request.add_action(static_cast<m::ManagementAction>(action));request.add_citizen(payload);
        rb.Finish(request.Finish());auto* q=flatbuffers::GetRoot<m::ConstructionRequest>(rb.GetBufferPointer());
        if(auto error=m::validateConstructionRequest(*q))throw std::runtime_error(*error);
        flatbuffers::FlatBufferBuilder b;auto fixture=citizenFixture(b,*q);m::ManagementStateBuilder s(b);
        s.add_revision(1);s.add_action(q->action());s.add_status(m::ManagementStatus::Ok);s.add_citizen(fixture);b.Finish(s.Finish());
        if(auto error=m::validateManagementState(*flatbuffers::GetRoot<m::ManagementState>(b.GetBufferPointer())))throw std::runtime_error(*error);
        ++checked;
      }
      for(int action=20;action<=27;++action) {
        flatbuffers::FlatBufferBuilder b;auto fixture=workOrderFixture(b,action==27);
        m::ManagementStateBuilder state(b);state.add_revision(1);state.add_world_epoch(epoch);
        state.add_action(static_cast<m::ManagementAction>(action));state.add_status(m::ManagementStatus::Ok);state.add_work_order(fixture);
        b.Finish(state.Finish());
        flatbuffers::Verifier verifier(b.GetBufferPointer(),b.GetSize());
        require(verifier.VerifyBuffer<m::ManagementState>(nullptr),"work-order fixture shape");
        if(auto error=m::validateManagementState(*flatbuffers::GetRoot<m::ManagementState>(b.GetBufferPointer())))
          throw std::runtime_error(*error);
      }
      std::cout<<"WORK_ORDER_CONTRACT_FIXTURES_PASS 8\n";
      std::cout<<"CITIZEN_CONTRACT_FIXTURES_PASS "<<checked<<"\n";return 0;
    } catch(const std::exception& error) {std::cerr<<error.what()<<"\n";return 1;}
  }
  auto signal=[&](const char* value){if(argc>1)std::ofstream(argv[1])<<value;};
#ifdef _WIN32
  const auto size=sh::regionSize(m::kManagementCapacity,m::kManagementCommandCapacity);
  HANDLE mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,DWORD(size),m::kManagementRegionName);
  if(!mapping || GetLastError()==ERROR_ALREADY_EXISTS) {
    if(mapping)CloseHandle(mapping);
    signal("incomplete");std::cout<<"QA_INCOMPLETE: management channel already exists or cannot be created\n";return 77;
  }
  auto* region=static_cast<sh::RegionHeader*>(MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,0));
  if(!region){CloseHandle(mapping);return 1;}
  int result=0;
  try {
    sh::initRegion(region,m::kManagementVersion,m::kManagementCapacity,m::kManagementCommandCapacity);
    auto* owner=m::sessionOwner(region);
    sh::atomicStoreRelease(&owner->created,sh::processCreated(GetCurrentProcess()));
    sh::atomicStoreRelease(&owner->generation,1);
    sh::atomicStoreRelease(&owner->pid,GetCurrentProcessId());
    std::unique_ptr<sh::ClientMailbox> reply;
    auto publish=[&](uint64_t revision,const m::ConstructionRequest* request) {
      flatbuffers::FlatBufferBuilder b;
      auto text=b.CreateString("contract result");
      auto name=b.CreateString("contract area");auto empty=b.CreateString("");
      std::vector<uint8_t> mask{1};auto extent=b.CreateVector(mask);
      m::TilePos pos(11,12,13);
      m::AreaInfoBuilder area(b);area.add_id(2147483000);area.add_origin(&pos);
      area.add_kind(m::AreaKind::Zone);area.add_width(1);area.add_height(1);
      area.add_name(name);area.add_owner_name(empty);area.add_extents(extent);area.add_owner_id(-1);
      auto row=area.Finish();auto rows=b.CreateVector(std::vector<flatbuffers::Offset<m::AreaInfo>>{row});
      auto areas=m::CreateAreaState(b,rows,0,UINT32_MAX,false);
      if(request && request->area() && request->area()->operation()!=m::AreaOperation::None)
        areas=areaOperationFixture(b,*request->area());
      flatbuffers::Offset<m::WorkOrderState> work;
      if(request && request->action()>=m::ManagementAction::WorkOrderList &&
          request->action()<=m::ManagementAction::WorkOrderCatalog)work=workOrderFixture(b,request->action()==m::ManagementAction::WorkOrderCatalog);
      flatbuffers::Offset<m::CitizenState> citizens;
      if(request && ((request->action()>=m::ManagementAction::CitizenList &&
          request->action()<=m::ManagementAction::WorkDetailMode) ||
          (request->action()>=m::ManagementAction::WorkDetailCreate && request->action()<=m::ManagementAction::CitizenWorkScope)))citizens=citizenFixture(b,*request);
      flatbuffers::Offset<m::ProductionState> production;
      if(request && request->action()>=m::ManagementAction::ProductionList &&
          request->action()<=m::ManagementAction::FarmEdit)production=productionFixture(b,*request);

      flatbuffers::Offset<m::AgreementState> agreements;
      if(request && (request->action()==m::ManagementAction::AgreementList || request->action()==m::ManagementAction::AgreementInspect)) {
        agreements=agreementFixture(b,*request);text=b.CreateString("Native agreements");
      }
      flatbuffers::Offset<m::ReportState> reports;
      if(request && (request->action()==m::ManagementAction::PrepareAlertDismissal || request->action()==m::ManagementAction::DismissAlert)) {
        m::ReportStateBuilder report(b);report.add_list_revision(request->action()==m::ManagementAction::PrepareAlertDismissal ? 9007199254740993ull : request->report()->expected_list_revision());
        report.add_total(4);reports=report.Finish();
      }
      const bool isReport=request && (request->action()==m::ManagementAction::ReportList || request->action()==m::ManagementAction::ReportInspect);
      const bool missing=isReport && request->action()==m::ManagementAction::ReportInspect && request->report()->id()==999999;
      if(isReport){reports=reportFixture(b,*request);text=b.CreateString(missing?"Report no longer exists":request->action()==m::ManagementAction::ReportInspect?"Native report":"Native reports");}
      flatbuffers::Offset<m::ConstructionState> construction;
      if(request && (request->action()==m::ManagementAction::ConstructionMaterials || request->action()==m::ManagementAction::Preview)) {
        const auto key=b.CreateString(request->definition()->str());
        const auto f=m::CreateConstructionFilter(b,0,-1,-1,empty,empty,1);
        const auto fs=b.CreateVector(std::vector{f});
        const auto fp=m::CreateConstructionFootprint(b,request->retracting()?4:request->direction(),1,1,0,0);
        m::ConstructionStateBuilder c(b);c.add_building_key(key);c.add_filter(request->filter());
        c.add_filters(fs);c.add_list_revision(INT64_MAX);c.add_footprint(fp);construction=c.Finish();
      }
      flatbuffers::Offset<m::CreatureKnowledgeState> knowledge;
      bool knowledgeRejected=false;
      if(request && request->action()==m::ManagementAction::CreatureKnowledgeRead) {
        const auto* k=request->creature_knowledge();
        require(k && k->unit_id()==86 && k->id()==42,"Knowledge complete identity");
        knowledgeRejected=k->kind()==15 || k->kind()==16;
        const auto outcome=k->kind()==15?m::CreatureKnowledgeOutcome::Unavailable:k->kind()==16?m::CreatureKnowledgeOutcome::Rejected:m::CreatureKnowledgeOutcome::Ready;
        knowledge=m::CreateCreatureKnowledgeState(b,k->unit_id(),k->kind(),k->id(),outcome,b.CreateString(knowledgeRejected?"":"[B]Synthetic detail"));
      }
      flatbuffers::Offset<m::WorkDetailSettingsState> settings;
      if(request && (request->action()==m::ManagementAction::WorkDetailSettingsRead || request->action()==m::ManagementAction::WorkDetailSettingsToggle)) {
        const auto* q=request->work_detail_settings();const bool toggle=request->action()==m::ManagementAction::WorkDetailSettingsToggle;
        require(q && q->detail_index()==7 && q->expected_revision()==9007199254740993ull && q->setting_id()==(toggle?-2:-1),"settings authority and target");
        std::vector<flatbuffers::Offset<m::WorkDetailSetting>> catalog;
        for(int id=-13;id<=-2;++id)catalog.push_back(m::CreateWorkDetailSetting(b,id,b.CreateString("Synthetic group")));
        for(int id=1;id<=79;++id)catalog.push_back(m::CreateWorkDetailSetting(b,id,b.CreateString("Synthetic labor")));
        settings=m::CreateWorkDetailSettingsState(b,7,9007199254740993ull,true,false,
            b.CreateVector(std::vector<int16_t>{11,59}),b.CreateVector(catalog));
      }
      flatbuffers::Offset<m::ResidentsState> workers;
      if(request && request->action()==m::ManagementAction::WorkDetailWorkersQuery) {
        const auto* q=request->work_detail_workers();
        require(q && q->detail_index()==7 && q->expected_revision()==9007199254740993ull &&
            q->sorts()->size()==3 && q->sorts()->Get(0)->column()==m::WorkDetailWorkerSort::Skills && q->sorts()->Get(0)->descending() &&
            q->sorts()->Get(1)->column()==m::WorkDetailWorkerSort::Name && !q->sorts()->Get(1)->descending() &&
            q->sorts()->Get(2)->column()==m::WorkDetailWorkerSort::Skills && q->sorts()->Get(2)->descending(),"work-detail query identity and ordered duplicates");
        require(q->query_bytes()->size()==2 && q->query_bytes()->Get(0)=='T' && q->query_bytes()->Get(1)==0xc3,"work-detail query bytes");
        workers=m::CreateResidentsState(b,b.CreateVector(std::vector<int32_t>{7,2,9}));
      }
      flatbuffers::Offset<m::StandingOrdersState> standing;
      bool standingUnknown=false;
      if(request && (request->action()==m::ManagementAction::StandingOrdersRead || request->action()==m::ManagementAction::StandingOrdersSet)) {
        const auto* q=request->standing_orders();const bool set=request->action()==m::ManagementAction::StandingOrdersSet;
        require(q && m::standingCategoryCount(q->category()),"standing orders category");
        standingUnknown=set && q->category()==0 && q->setting_id()==0;
        if(set)require(q->setting_id()==(standingUnknown?0:1) && q->expected_value()==(standingUnknown?2:0) && q->value()==(standingUnknown?0:1),"standing orders expected value and target");
        std::vector<flatbuffers::Offset<m::StandingOrderSetting>> rows;
        if(!standingUnknown)for(int id=0;id<m::standingCategoryCount(q->category());++id) {
          const bool visible=q->category()!=0 || id<8;
          const bool editable=visible && !(q->category()==2 && id==2 && !set);
          rows.push_back(m::CreateStandingOrderSetting(b,id,id==0?(q->category()==0?2:1):(id==1 && set?1:0),visible,editable));
        }
        standing=m::CreateStandingOrdersState(b,q->category(),standingUnknown?m::StandingOrdersOutcome::Unknown:set?m::StandingOrdersOutcome::Applied:m::StandingOrdersOutcome::None,b.CreateVector(rows));
      }
      flatbuffers::Offset<m::StocksMenuState> stocksMenu;bool stocksUnknown=false;
      if(request && (request->action()==m::ManagementAction::StocksMenuRead || request->action()==m::ManagementAction::StocksGroupApply || request->action()==m::ManagementAction::StocksItemApply)){
        const auto* q=request->stocks_menu();require(q && q->category()==39,"stocks category");const bool read=request->action()==m::ManagementAction::StocksMenuRead;
        if(read)require(q->query()->str()=="iron" && q->item_ids()->size()==1 && q->item_ids()->Get(0)==17,"stocks row request");
        else require(q->target() && q->target()->type()==39 && q->target()->subtype()==0 && q->target()->subcat1()==0 && q->target()->subcat2()==0 && q->expected_revision()==INT64_MAX && q->operation()==m::StocksFlagAction::Forbid,"stocks edit identity");
        require(q->item_id()==(request->action()==m::ManagementAction::StocksItemApply?17:-1),"stocks item identity");
        stocksUnknown=!read && q->value()==0;
        std::vector<flatbuffers::Offset<m::StocksCategoryRow>> categories;std::vector<flatbuffers::Offset<m::StocksGroupRow>> groups;std::vector<flatbuffers::Offset<m::StocksItemRow>> items;
        if(!stocksUnknown){
          for(int i=0;i<93;++i)categories.push_back(m::CreateStocksCategoryRow(b,int16_t(i),b.CreateString("fixture category"),b.CreateString("~20"),b.CreateString(""),i==39));
          groups.push_back(m::CreateStocksGroupRow(b,m::CreateStocksGroupKey(b,39,0,0,0),3,b.CreateString("fixture group [3]"),true,true,read?240:241,read?uint64_t(INT64_MAX):uint64_t(INT64_MAX)-1,b.CreateVector(std::vector<int32_t>{42,17})));
          if(read)items.push_back(m::CreateStocksItemRow(b,17,39,b.CreateString("fixture item"),0,true,true,b.CreateString("INORGANIC:IRON"),b.CreateString("BOLT"),m::CreateItemInspectionAppearance(b,b.CreateString("INORGANIC:IRON"),b.CreateString("BOLT"),b.CreateString("fixture color"),27,32)));
        }
        stocksMenu=m::CreateStocksMenuState(b,stocksUnknown?m::StocksMenuOutcome::Unknown:read?m::StocksMenuOutcome::None:m::StocksMenuOutcome::Applied,stocksUnknown?-1:39,b.CreateVector(categories),b.CreateVector(groups),b.CreateVector(items));
      }
      flatbuffers::Offset<m::DepotGoodsCommitResult> depotCommit;
      if(request && request->action()==m::ManagementAction::DepotGoodsCommit){
        const auto* q=request->depot_commit();require(q && q->depot_id()==54 && q->expected_revision()==uint64_t(INT64_MAX) && q->changes()->size()==2,"depot commit receipt");
        const auto index=q->changes()->Get(0)->id()-296;require(index>=0 && index<4 && q->changes()->Get(0)->desired()==1 && q->changes()->Get(1)->id()==400 && q->changes()->Get(1)->desired()==0,"depot mixed choices");
        depotCommit=m::CreateDepotGoodsCommitResult(b,54,INT64_MAX,index==2?uint64_t(INT64_MAX)-1:uint64_t(INT64_MAX),m::DepotGoodsCommitOutcome(index));
      }
      flatbuffers::Offset<m::DepotGoodsState> depotGoods;
      if(request && request->action()==m::ManagementAction::DepotGoodsRead){
        const auto* q=request->depot_goods();require(q && q->depot_id()==54 && q->category()==45 && q->query()->str()=="IRON" && q->sort_by_distance() && q->pending_on_top() && !q->exclude_prohibited() && q->item_ids()->size()==1 && q->item_ids()->Get(0)==296,"depot goods read identity");
        require(q->expected_revision()==uint64_t(INT64_MAX) && q->draft() && q->draft()->size()==1 && q->draft()->Get(0)->id()==296 && q->draft()->Get(0)->desired()==0 && q->sort_draft() && q->sort_draft()->size()==1 && q->sort_draft()->Get(0)->id()==296 && q->sort_draft()->Get(0)->desired()==1,"depot draft and sort identity");
        const auto cat=m::CreateDepotGoodsCategory(b,45,b.CreateString("fixture category"));
        const auto group=m::CreateDepotGoodsGroup(b,-1,0,0,2,b.CreateString("fixture group"),true,true,2,b.CreateVector(std::vector<int32_t>{296,28425}),b.CreateVector(std::vector<int32_t>{2,0}));
        const auto item=m::CreateDepotGoodsItem(b,296,b.CreateString("fixture item"),6,100,-2,false,b.CreateString("fixture value"));
        require(q->container_id()==296 && q->container_offset()==1 && q->container_limit()==1,"depot container request");
        const auto child=m::CreateDepotContainedItem(b,7565,2,0,42,false,b.CreateString("fixture child"),b.CreateString("fixture child value"));
        const auto container=m::CreateDepotContainerPage(b,296,1,2,b.CreateVector(std::vector<flatbuffers::Offset<m::DepotContainedItem>>{child}));
        depotGoods=m::CreateDepotGoodsState(b,54,INT64_MAX,45,b.CreateVector(std::vector<flatbuffers::Offset<m::DepotGoodsCategory>>{cat}),b.CreateVector(std::vector<flatbuffers::Offset<m::DepotGoodsGroup>>{group}),b.CreateVector(std::vector<flatbuffers::Offset<m::DepotGoodsItem>>{item}),16,container);
      }
      flatbuffers::Offset<m::StoneUseState> stone;bool stoneUnknown=false;
      if(request && (request->action()==m::ManagementAction::StoneUseRead || request->action()==m::ManagementAction::StoneUseApply)){
        const auto* q=request->stone_use();require(q,"stone use request");const bool read=request->action()==m::ManagementAction::StoneUseRead;
        stoneUnknown=!read && q->category()==1;
        if(!read)require(q->index()==1 && q->expected() && q->expected()->size()==3 && q->expected()->Get(0)==0 && q->expected()->Get(1)==1 && q->expected()->Get(2)==0,"stone full restrictions");
        std::vector<flatbuffers::Offset<m::StoneUseRow>> rows;std::vector<uint8_t> flags;
        if(read){flags={0,1,0};rows.push_back(m::CreateStoneUseRow(b,0,1,true,b.CreateString("fixture stone"),b.CreateString("fixture use"),true,b.CreateString("INORGANIC:FIXTURE")));}
        stone=m::CreateStoneUseState(b,stoneUnknown?m::StoneUseOutcome::Unknown:read?m::StoneUseOutcome::None:m::StoneUseOutcome::Applied,b.CreateVector(rows),b.CreateVector(flags));
      }
      flatbuffers::Offset<m::KitchenMenuState> kitchen;bool kitchenUnknown=false;
      if(request && (request->action()==m::ManagementAction::KitchenRead || request->action()==m::ManagementAction::KitchenApply)){
        const auto* q=request->kitchen_menu();require(q,"kitchen request");const bool read=request->action()==m::ManagementAction::KitchenRead;
        kitchenUnknown=!read && q->permission()==2;
        if(read){require(q->query() && q->query()->type_filter()==-1 && q->query()->query()->str()=="plump" && q->query()->sorts()->size()==8 &&
          q->query()->sorts()->Get(0)->column()==m::KitchenSortColumn::Name && q->query()->sorts()->Get(0)->reverse() && q->query()->sorts()->Get(1)->column()==m::KitchenSortColumn::Number,"kitchen query order");}
        else{require(q->target() && q->target()->key()->item_type()==54 && q->target()->key()->mat_type()==419 && q->target()->count()==12 && q->target()->capabilities()==3,"kitchen target");
          require(q->expected() && q->expected()->size()==2 && q->expected()->Get(0)->key()->item_type()==53 && q->expected()->Get(0)->flags()==1 && q->expected()->Get(1)->key()->item_type()==54 && q->expected()->Get(1)->flags()==2,"kitchen ordered exclusions");}
        std::vector<flatbuffers::Offset<m::KitchenMenuRow>> rows;std::vector<flatbuffers::Offset<m::KitchenExclusion>> exclusions;
        if(read){const auto food=m::CreateKitchenFoodKey(b,54,-1,419,0);const auto receipt=m::CreateKitchenFoodReceipt(b,food,12,3);
          rows.push_back(m::CreateKitchenMenuRow(b,receipt,b.CreateString("fixture food"),b.CreateString("12?"),true,2,b.CreateString("PLANT_MAT:MUSHROOM_HELMET_PLUMP:STRUCTURAL")));
          exclusions.push_back(m::CreateKitchenExclusion(b,m::CreateKitchenFoodKey(b,53,-1,419,0),1));exclusions.push_back(m::CreateKitchenExclusion(b,food,2));}
        kitchen=m::CreateKitchenMenuState(b,kitchenUnknown?m::KitchenMenuOutcome::Unknown:read?m::KitchenMenuOutcome::None:m::KitchenMenuOutcome::Applied,b.CreateVector(rows),b.CreateVector(exclusions));
      }
      flatbuffers::Offset<m::ChoresState> chores;bool choresUnknown=false;
      if(request && (request->action()==m::ManagementAction::ChoresRead || request->action()==m::ManagementAction::ChoresApply)){
        const auto* q=request->chores();require(q,"chores request");const bool read=request->action()==m::ManagementAction::ChoresRead;
        choresUnknown=!read && q->operation()==m::ChoresOperation::Enabled && !q->value();
        if(!read){const auto* expected=q->expected();require(expected && expected->enabled() && expected->children()->size()==2 && expected->children()->Get(0)==42 && expected->children()->Get(1)==7 && expected->exempted()->size()==1 && expected->exempted()->Get(0)==7,"chores full receipt");
          for(const auto* row:*expected->labors())require(row->enabled(),"chores expected labor value");
          if(q->operation()==m::ChoresOperation::Labor)require(q->id()==23 && !q->value(),"chores labor intent");
          if(q->operation()==m::ChoresOperation::Exempt)require(q->id()==42 && q->value(),"chores exemption intent");}
        flatbuffers::Offset<m::ChoresSnapshot> snap;std::vector<flatbuffers::Offset<m::ChoresCaption>> children,labels;
        if(!choresUnknown){std::vector<flatbuffers::Offset<m::ChoreLabor>> rows;
          for(int id:{23,37,1,2,6,3,4,5,7,8,74,77,9,75}){rows.push_back(m::CreateChoreLabor(b,id,read || q->operation()!=m::ChoresOperation::Labor || id!=23));
            if(read)labels.push_back(m::CreateChoresCaption(b,id,b.CreateString("fixture labor")));}
          std::vector<int32_t> exempted{7};if(!read && q->operation()==m::ChoresOperation::Exempt)exempted.push_back(42);
          snap=m::CreateChoresSnapshot(b,true,b.CreateVector(std::vector<int32_t>{42,7}),b.CreateVector(exempted),b.CreateVector(rows));
          if(read)for(int id:{42,7})children.push_back(m::CreateChoresCaption(b,id,b.CreateString("fixture child")));}
        chores=m::CreateChoresState(b,choresUnknown?m::ChoresOutcome::Unknown:read?m::ChoresOutcome::None:m::ChoresOutcome::Applied,snap,b.CreateVector(children),b.CreateVector(labels));
      }
      flatbuffers::Offset<m::HunterAmmunitionState> hunter;bool hunterUnknown=false;
      if(request && request->action()>=m::ManagementAction::HunterAmmunitionRead && request->action()<=m::ManagementAction::HunterAmmunitionApply){
        const auto* q=request->hunter_ammunition();require(q,"hunter request");
        const bool read=request->action()==m::ManagementAction::HunterAmmunitionRead,choices=request->action()==m::ManagementAction::HunterAmmunitionCandidates;
        hunterUnknown=!read && !choices && q->amount()==126;
        if(choices)require(q->item_type()==39 && q->item_subtype()==0,"hunter choice target");
        if(!read && !choices){
          require(q->expected() && q->expected()->size()==1,"hunter receipt count");const auto* v=q->expected()->Get(0);
          require(v->item_type()==39 && v->item_subtype()==0 && v->material_class()==-1 && v->mattype()==-1 && v->matindex()==-1 && v->amount()==100 && v->flags()==3 && v->assigned()->size()==1 && v->assigned()->Get(0)==13119,"hunter receipt contents");
          using O=m::HunterAmmunitionOperation;
          require(q->index()==(q->operation()==O::Add?-1:0),"hunter rule index");
          if(q->operation()==O::Amount)require(q->amount()==(hunterUnknown?126:125),"hunter amount");
          if(q->operation()==O::Material)require(q->material_class()==3 && q->mattype()==-1 && q->matindex()==-1,"hunter material");
          if(q->operation()==O::Add)require(q->item_type()==39 && q->item_subtype()==0,"hunter add");
          if(q->operation()==O::Remove)require(q->item_id()==13119,"hunter remove");
        }
        std::vector<flatbuffers::Offset<m::HunterAmmunitionSpec>> specs;
        std::vector<flatbuffers::Offset<m::HunterAmmunitionRule>> rules;
        std::vector<flatbuffers::Offset<m::HunterAmmunitionType>> types;
        std::vector<flatbuffers::Offset<m::HunterAmmunitionMaterial>> materials;
        if(!choices && !hunterUnknown)specs.push_back(m::CreateHunterAmmunitionSpec(b,39,0,-1,-1,-1,100,3,b.CreateVector(std::vector<int32_t>{13119})));
        if(read){
          auto appearance=m::CreateItemInspectionAppearance(b,b.CreateString("INORGANIC:SILVER"),b.CreateString("ITEM_AMMO_BOLTS"),b.CreateString(""),30,0);
          auto stack=m::CreateHunterAmmunitionStack(b,13119,b.CreateString("fixture stack"),30,appearance);
          rules.push_back(m::CreateHunterAmmunitionRule(b,b.CreateString("fixture bolts"),30,b.CreateVector(std::vector{stack})));
          types.push_back(m::CreateHunterAmmunitionType(b,39,0,false,b.CreateString("fixture bolts")));
        }
        if(choices)materials.push_back(m::CreateHunterAmmunitionMaterial(b,3,-1,-1,b.CreateString("fixture wood bolts")));
        hunter=m::CreateHunterAmmunitionState(b,hunterUnknown?m::HunterAmmunitionOutcome::Unknown:read || choices?m::HunterAmmunitionOutcome::None:m::HunterAmmunitionOutcome::Applied,
          choices?39:-1,choices?0:-1,b.CreateVector(specs),b.CreateVector(rules),b.CreateVector(types),b.CreateVector(materials));
      }
      m::ManagementStateBuilder state(b);state.add_depot_goods(depotGoods);state.add_depot_commit(depotCommit);state.add_stocks_menu(stocksMenu);state.add_stone_use(stone);state.add_kitchen_menu(kitchen);state.add_chores(chores);state.add_hunter_ammunition(hunter);state.add_work_detail_settings(settings);state.add_standing_orders(standing);state.add_residents(workers);state.add_agreement(agreements);state.add_report(reports);state.add_production(production);state.add_construction(construction);state.add_citizen(citizens);state.add_work_order(work);state.add_schema_version(m::kManagementVersion);
      state.add_revision(revision);state.add_world_epoch(epoch);state.add_client_id(request?request->client_id():0);
      state.add_request_seq(request?request->seq():0);state.add_action(request?request->action():m::ManagementAction::Catalog);
      state.add_creature_knowledge(knowledge);
      const bool citizenUnknown=request && request->action()==m::ManagementAction::WorkDetailEdit && request->citizen()->name()->str()=="UnknownMarker";
      // The producer's own unknown outcome: a rejection whose request may have applied.
      const bool bridgeUnknown=request && request->action()==m::ManagementAction::WorkDetailEdit && request->citizen()->name()->str()=="BridgeUnknownMarker";
      state.add_outcome_unknown(bridgeUnknown);
      state.add_status((missing || knowledgeRejected || citizenUnknown || bridgeUnknown || standingUnknown || hunterUnknown || choresUnknown || kitchenUnknown || stoneUnknown || stocksUnknown)?m::ManagementStatus::Rejected:m::ManagementStatus::Ok);state.add_message(text);
      state.add_building_id(2147483000);state.add_build_stage(-1);state.add_max_stage(-1);state.add_area(areas);
      auto finished=state.Finish();b.Finish(finished);
      const auto* value=flatbuffers::GetRoot<m::ManagementState>(b.GetBufferPointer());
      if(auto error=m::validateManagementState(*value))throw std::runtime_error(*error);
      require(sh::publishSnapshot(region,b.GetBufferPointer(),b.GetSize(),0),"publish");
      // As the plugin does: a terminal reply is delivered through the reply queue.
      if(request){reply=sh::ClientMailbox::open(m::kManagementRegionName,1,request->client_id(),m::kManagementVersion,m::kManagementCapacity,sh::replyRingCapacity(m::kManagementCapacity));
        require(bool(reply),"reply mailbox");require(sh::publishReply(reply->region(),b.GetBufferPointer(),b.GetSize(),0,true),"reply publish");}
    };
    using A=m::ManagementAction;
    const std::vector<A> expectations{A::Catalog,A::AreaUpdate,A::Place,A::Catalog,A::Catalog,
        A::ProductionJobEdit,A::WorkOrderUpdate,A::WorkDetailMembership,A::ReportInspect,
        A::AgreementInspect,A::TradeUpdate,
        A::WorkOrderList,A::WorkOrderInspect,A::WorkOrderCreate,A::WorkOrderUpdate,
        A::WorkOrderDelete,A::WorkOrderCondition,A::WorkOrderCondition,A::WorkOrderCondition,
        A::WorkOrderCandidates,A::WorkOrderCandidates,A::WorkOrderCandidates,A::WorkOrderCatalog,A::WorkOrderList,
        A::WorkDetailList,A::WorkDetailList,A::WorkDetailInspect,A::WorkDetailInspect,
        A::CitizenList,A::CitizenList,A::CitizenInspect,A::WorkDetailMembership,A::WorkDetailMembership,
        A::WorkDetailMode,A::WorkDetailMode,A::WorkDetailMode,A::WorkDetailInspect,
        A::WorkOrderUpdate,A::WorkOrderUpdate,A::WorkOrderCondition,
        A::ConstructionMaterials,A::Preview,A::Preview,
        A::ProductionList,A::ProductionInspect,A::ProductionInspect,A::ProductionQueue,A::ProductionQueue,
        A::ProductionJobEdit,A::ProductionJobEdit,A::ProductionJobEdit,A::ProductionJobEdit,A::ProductionJobEdit,
        A::FarmEdit,A::FarmEdit,A::FarmEdit,A::FarmEdit,A::FarmEdit,A::FarmEdit,A::FarmEdit,A::FarmEdit,A::ProductionList,
        A::ReportList,A::ReportList,A::ReportList,A::ReportList,A::ReportList,A::ReportList,
        A::ReportInspect,A::ReportInspect,A::ReportInspect,A::ReportInspect,
        A::AgreementList,A::AgreementList,A::AgreementList,A::AgreementList,A::AgreementList,
        A::AgreementInspect,A::AgreementInspect,A::AgreementInspect,A::AgreementList,
        A::AgreementList,A::AgreementList,A::AgreementInspect,
        A::WorkDetailCreate,A::WorkDetailDelete,A::WorkDetailEdit,A::WorkDetailEdit,A::WorkDetailEdit,A::CitizenWorkScope,A::WorkDetailEdit,A::WorkDetailEdit,
        A::AreaCreate,A::AreaUpdate,A::AreaUpdate,
        A::AreaInspect,A::AreaUpdate,A::AreaUpdate,A::AreaUpdate,A::AreaCreate,A::AreaInspect,
        A::AreaUpdate,A::AreaUpdate,A::AreaUpdate,A::AreaInspect,A::AreaUpdate,A::AreaUpdate,
        A::AreaUpdate,A::AreaCandidates,A::AreaLink,A::AreaCandidates,A::AreaCandidates,A::AreaInspect,A::AreaInspect,A::AreaInspect,A::AreaInspect,A::AreaUpdate,A::AreaUpdate,A::AreaUpdate,A::AreaUpdate,A::AreaUpdate,A::AreaInspect,A::AreaInspect,A::AreaUpdate,A::AreaUpdate,A::AreaUpdate,A::AreaUpdate,A::AreaInspect,A::AreaUpdate,A::AreaInspect,A::AreaUpdate,A::AreaInspect,A::AreaInspect,A::AreaUpdate,A::AreaInspect,A::AreaUpdate,A::AreaInspect,A::AreaUpdate,A::AreaInspect,A::AreaInspect,A::PrepareAlertDismissal,A::DismissAlert,A::ProductionInspect,A::ProductionInspect,A::ProductionInspect,A::CreatureKnowledgeRead,A::CreatureKnowledgeRead,A::CreatureKnowledgeRead,A::CreatureKnowledgeRead,A::WorkDetailWorkersQuery,A::WorkDetailSettingsRead,A::WorkDetailSettingsToggle,A::StandingOrdersRead,A::StandingOrdersSet,A::StandingOrdersSet,A::StandingOrdersRead,A::StandingOrdersSet,A::StandingOrdersRead,A::StandingOrdersSet,A::StandingOrdersRead,A::StandingOrdersSet,A::StandingOrdersRead,A::StandingOrdersSet,A::StandingOrdersRead,A::StandingOrdersSet,A::HunterAmmunitionRead,A::HunterAmmunitionCandidates,A::HunterAmmunitionApply,A::HunterAmmunitionApply,A::HunterAmmunitionApply,A::HunterAmmunitionApply,A::HunterAmmunitionApply,A::HunterAmmunitionApply,A::ChoresRead,A::ChoresApply,A::ChoresApply,A::ChoresApply,A::ChoresApply,A::KitchenRead,A::KitchenApply,A::KitchenApply,A::StoneUseRead,A::StoneUseApply,A::StoneUseApply,A::StocksMenuRead,A::StocksGroupApply,A::StocksGroupApply,A::StocksItemApply,A::StocksItemApply,A::DepotGoodsRead,A::DepotGoodsCommit,A::DepotGoodsCommit,A::DepotGoodsCommit,A::DepotGoodsCommit};
    publish(1,nullptr);signal("ready");size_t received=0;
    const auto stop=std::chrono::steady_clock::now()+std::chrono::seconds(30);
    std::vector<uint8_t> bytes(m::kManagementCommandCapacity);
    while(std::chrono::steady_clock::now()<stop) {
      auto count=sh::popCommand(region,bytes.data(),bytes.size());
      if(count && count!=SIZE_MAX) {
        flatbuffers::Verifier verifier(bytes.data(),count);require(verifier.VerifyBuffer<m::ConstructionRequest>(nullptr),"request buffer");
        auto* r=flatbuffers::GetRoot<m::ConstructionRequest>(bytes.data());
        require(!m::validateConstructionRequest(*r),"request contract");
        require(received<expectations.size(),"malformed request reached transport");
        require(r->action()==expectations[received],"ordered request action");
        ++received;
        if(received>1)require(r->world_epoch()==epoch,"64-bit world identity");
        if(r->area() && r->area()->operation()!=m::AreaOperation::None)verifyAreaOperation(*r->area());
        else switch(r->action()) {
        case A::PrepareAlertDismissal:
          require(r->report() && r->report()->expected_list_revision()==0,"prepare alert dismissal defaults");break;
        case A::DismissAlert:
          require(r->report() && r->report()->expected_list_revision()==9007199254740993ull,"dismissal receipt precision");break;
        case A::WorkDetailCreate: case A::WorkDetailDelete: case A::WorkDetailEdit: case A::CitizenWorkScope: {
          const auto* c=r->citizen();require(c && c->expected_revision()==INT64_MAX,"work detail revision boundary");
          if(r->action()==A::WorkDetailEdit) {
            require(c->edit()>=1 && c->edit()<=3,"work detail edit selector");
            require(c->name()->str()==(c->edit()==1?"MinersX":"") || (c->edit()==1 && (c->name()->str()=="UnknownMarker" || c->name()->str()=="BridgeUnknownMarker")),"rename payload");
            require(c->labors()->size()==(c->edit()==2?1:0),"labor payload");
            if(c->edit()==2)require(c->labors()->Get(0)==1,"labor identity");
          }
          if(r->action()==A::CitizenWorkScope)require(c->unit_id()==0 && c->only_assigned()==1,"scope payload");
          break;
        }
        case A::Catalog:
          require(r->building_id()==-1 && r->width()==1 && r->height()==1 && r->direction()==0 &&
              r->origin() && r->origin()->x()==0 && r->origin()->y()==0 && r->origin()->z()==0 &&
              r->cursor()==0 && (!r->items() || r->items()->size()==0) &&
              (!r->definition() || r->definition()->size()==0) &&
              !r->area() && !r->production() && !r->work_order() && !r->citizen() &&
              !r->report() && !r->agreement() && !r->trade(),"construction catalog defaults");
          break;
        case A::AreaUpdate: {
          auto* a=r->area();require(a && a->id()==2147483000 && a->expected_revision()==9007199254740993ULL && a->owner_id()==-2 && a->barrels()==-1 && a->active()==-1,"area identity/sentinels");break;
        }
        case A::Place:
          require(r->selections() && r->selections()->size()==1 && r->selections()->Get(0)->filter()==0 && r->selections()->Get(0)->count()==1 && r->selections()->Get(0)->expected_list_revision()==INT64_MAX,"material selection");
          require(r->origin() && r->origin()->x()==11 && r->origin()->y()==12 && r->origin()->z()==13,"placement origin");
          require(r->definition() && r->definition()->str()=="Chair","definition");break;

        case A::ConstructionMaterials:
          require(r->definition()->str()=="Chair" && r->filter()==0 && r->expected_list_revision()==INT64_MAX,"construction materials request");break;
        case A::Preview:
          if(received==42)require(r->definition()->str()=="Construction:Stairs" && r->depth()==3 && !r->retracting(),"stair depth");
          else require(received==43 && r->definition()->str()=="Bridge" && r->depth()==1 && r->retracting() && r->direction()==0,"retracting bridge");
          break;
        case A::ProductionJobEdit: {
          auto* v=r->production();
          if(received>43) {
            int variant=int(received)-49;
            require(v && v->building_id()==1 && v->job_id()==(variant==4?12:10) &&
                v->repeat()==(variant<2?variant:-1) && v->suspend()==(variant>=2 && variant<4?variant-2:-1) &&
                v->cancel()==(variant==4),"production edit variants");break;
          }
          require(v && v->building_id()==2147483000 && v->job_id()==2147483001 && v->repeat()==1 && v->suspend()==-1 && !v->cancel(),"production payload");break;
        }
        case A::ProductionList:
          require(r->production()->query()->str()==(received==62?"#1024":"") && r->production()->cursor()==(received==62?1024:0),"production list payload");break;
        case A::ProductionInspect:
          if(r->production()->locate_item()) {
            require(r->production()->building_id()==-1 && r->production()->item_id()==47492,"item position payload");break;
          }
          if(r->production()->item_id()>=0) {
            require(r->production()->building_id()==968 && (r->production()->item_id()==47492 || r->production()->item_id()==47493),"item inspection payload");break;
          }
          require(r->production()->building_id()==(received==45?1:3),"production inspect payload");break;
        case A::ProductionQueue:
          require(r->production()->building_id()==1 && r->production()->recipe()->str()=="builtin:114:2" &&
              r->production()->repeat()==int(received)-47,"production queue payload");break;
        case A::FarmEdit:
          require(r->production()->building_id()==3 && r->production()->season()==int(received-54)/2 &&
              r->production()->crop_id()==(received<58 && received%2==0?0:-1) && r->production()->expected_revision()==9007199254740993ULL &&
              int(r->production()->farm_operation())==(received<58?0:received==58?1:received==61?3:2) &&
              (received!=61 || (r->production()->farm_name() && r->production()->farm_name()->str()=="new farm")) &&
              r->production()->seasonal_fertilization()==(received==59?0:received==60?1:-1),"farm edit payload");break;
        case A::WorkOrderUpdate: {
          auto* v=r->work_order();
          if(received==38){require(v && v->id()==0 && v->expected_revision()==epoch && v->move()==-1 && v->expected_neighbor()==9 && v->expected_list_revision()==INT64_MAX && !v->traits(),"move fields");break;}
          if(received==39){require(v && v->id()==0 && v->expected_revision()==epoch && v->input_index()==0 && v->mat_type()==0 && v->mat_index()==5 && v->encrust_flags()==1092 && !v->traits(),"input fields");break;}
          require(v && v->id()==2147483000 && v->expected_revision()==epoch && v->remaining()==12 && v->workshop_id()==-2 && (received==7 || (v->frequency()==4 && v->max_workshops()==3)),"work order payload");break;
        }
        case A::WorkOrderList: {
          auto* v=r->work_order();
          if(received==24)require(v && v->query()->str()==std::string(64,'x') && v->cursor()==0,"64-byte query");
          else require(v && v->query()->str()=="bed" && v->cursor()==71,"list paging");
          break;
        }
        case A::WorkOrderInspect:
          require(r->work_order()->id()==0,"inspect identity");break;
        case A::WorkOrderCreate: {
          auto* v=r->work_order();require(v && v->recipe()->str()=="Carpenters:10:-1" &&
              v->remaining()==0 && v->frequency()==2 && v->workshop_id()==4 && v->max_workshops()==3,"create fields");break;
        }
        case A::WorkOrderDelete:
          require(r->work_order()->id()==0 && r->work_order()->expected_revision()==epoch,"delete identity");break;
        case A::WorkOrderCondition: {
          auto* v=r->work_order();require(v && v->id()==0 && v->expected_revision()==epoch,"condition identity");
          if(received==40){require(v->traits() && v->traits()->size()==0 && v->item_type()==-1 && v->compare()==0 && v->threshold()==0,"explicit empty traits");break;}
          if(received==17)require(v->condition_kind()==0 && v->condition_index()==-1 && !v->remove_condition() &&
              v->compare()==3 && v->threshold()==10 && v->item_type()==2 && v->item_subtype()==3 && v->mat_type()==419 && v->mat_index()==7 &&
              v->traits() && v->traits()->size()==2 && v->traits()->Get(0)->str()=="f1:0" && v->traits()->Get(1)->str()=="rc:X","item condition");
          else if(received==18)require(v->condition_kind()==1 && v->condition_index()==0 && !v->remove_condition() &&
              v->target_order()==9 && v->dependency()==1,"order condition");
          else require(received==19 && v->condition_index()==0 && v->remove_condition(),"condition removal");
          break;
        }
        case A::WorkOrderCandidates: {
          auto* v=r->work_order();require(v && v->candidate_kind()==received-20 &&
              v->cursor()==4 && v->query()->str()=="bed","candidate fields");break;
        }
        case A::WorkOrderCatalog:
          require(r->work_order()->id()==-1 && r->work_order()->expected_revision()==0 && r->work_order()->group_type()==0 &&
              r->work_order()->group_subtype()==0 && r->work_order()->group_custom()==-1 &&
              r->work_order()->expected_list_revision()==INT64_MAX,"catalog identities");break;
        case A::WorkDetailMembership: {
          auto* v=r->citizen();if(received>24){require(v && v->mode()==-1 && v->unit_id()==0 && v->detail_index()==1 && v->expected_revision()==7 && v->member()==(received==32?1:0),"membership payload");break;}require(v && v->unit_id()==2147483000 && v->detail_index()==127 && v->expected_revision()==epoch && v->member()==1 && v->mode()==-1,"citizen payload");break;
        }
        case A::WorkDetailList: case A::CitizenList: {
          if(r->action()==A::WorkDetailList && r->citizen()->cursor()>0)
            require(r->citizen()->expected_list_revision()==INT64_MAX,"list revision boundary");
          auto* v=r->citizen();require(v->query()->str()==(r->action()==A::CitizenList?"Citizen":"") &&
              v->cursor()==(received==26?16:received==30?32:0),"citizen paging payload");break;
        }
        case A::CitizenInspect: require(r->citizen()->unit_id()==0,"citizen inspect");break;
        case A::WorkDetailInspect: require(r->citizen()->detail_index()==1 &&
            r->citizen()->unit_id()==(received==27?-1:0) &&
            (received!=37 || r->citizen()->query()->str()=="codec sentinels"),"detail inspect");break;
        case A::WorkDetailMode: require(r->citizen()->detail_index()==1 &&
            r->citizen()->expected_revision()==7 && r->citizen()->mode()==int(received)-33,"mode payload");break;
        case A::ReportList: case A::ReportInspect:
          if(received>62){
            const int variant=int(received)-63;const auto* q=r->report();require(q!=nullptr,"report payload");
            require(q->id()==(variant<6?-1:variant==6?0:variant==7?41:variant==8?999999:INT32_MAX),"report identity");
            require(q->before_id()==(variant==1?1084:variant==4?0:variant==5?INT32_MAX:-1),"report cursor");
            require(q->announcements_only()==(variant!=2),"report source");
            require((q->query()?q->query()->size():0)==(variant==3?128:0),"report query bytes");break;
          }
          require(r->report() && r->report()->id()==2147483000 && r->report()->before_id()==-1,"report payload");break;
        case A::AgreementList: case A::AgreementInspect:
          if(received>72) {
            const int variant=int(received)-73;const auto* q=r->agreement();require(q!=nullptr,"agreement payload");
            require(q->id()==(variant==5?212:variant==6?0:variant==7?2147483000:variant==11?INT32_MAX:-1),"agreement id");
            require(q->before_id()==(variant==4?205:variant==9?0:variant==10?INT32_MAX:-1),"agreement cursor");
            require(q->pending_only()==(variant==1),"agreement filter");
            require((q->query()?q->query()->str():"")==(variant==2?"guild":variant==3?"205":variant==8?std::string(128,'q'):""),"agreement query");break;
          }
          require(r->agreement() && r->agreement()->id()==2147483000 && r->agreement()->before_id()==-1 && !r->agreement()->pending_only(),"agreement payload");break;
        case A::TradeUpdate: {
          auto* v=r->trade();require(v && v->depot_id()==2147483000 && v->expected_revision()==epoch && v->requested()==1 && v->anyone()==-1 && v->item_id()==-1,"trade payload");break;
        }
        case A::CreatureKnowledgeRead: case A::WorkDetailWorkersQuery: case A::WorkDetailSettingsRead: case A::WorkDetailSettingsToggle: case A::StandingOrdersRead: case A::StandingOrdersSet: case A::HunterAmmunitionRead: case A::HunterAmmunitionCandidates: case A::HunterAmmunitionApply: case A::ChoresRead: case A::ChoresApply: case A::KitchenRead: case A::KitchenApply: case A::StoneUseRead: case A::StoneUseApply: case A::StocksMenuRead: case A::StocksGroupApply: case A::StocksItemApply: case A::DepotGoodsRead: case A::DepotGoodsCommit: break; // Full identity is checked while constructing the reply.
        default: throw std::runtime_error("unexpected action");
        }
        publish(received+1,r);
        if(received==expectations.size())signal("passed");
        if(received==expectations.size())std::cout<<"MANAGEMENT_CONTRACT_HOST_PASS\n"<<std::flush;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    require(received==expectations.size(),"adapter requests did not finish");
  } catch(const std::exception& error) {signal("failed");std::cerr<<"CONTRACT_HOST_FAILURE: "<<error.what()<<"\n";result=1;}
  UnmapViewOfFile(region);CloseHandle(mapping);return result;
#else
  std::cout<<"QA_INCOMPLETE: Windows shared memory required\n";return 77;
#endif
}
