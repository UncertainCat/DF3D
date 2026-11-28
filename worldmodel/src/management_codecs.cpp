#include "management_codecs.h"
namespace wm::detail::management {
namespace m = df3d::mirror;

ManagementState decodeState(const m::ManagementState* s) {
  ManagementState next;
  next.revision = s->revision();
  next.worldEpoch = s->world_epoch();
  next.requestSeq = s->request_seq();
  next.action = ManagementAction(s->action());
  next.status = ManagementStatus(s->status());
  next.outcomeUnknown = s->outcome_unknown();

  if (s->message())
    next.message = s->message()->str();
  decodeConstruction(s, next);
  next.area = decodeArea(s->area());
  next.creature = decodeCreature(s->creature());
  if(const auto* e=s->creature_expel()) {
    CreatureExpelState state;state.outcome=CreatureExpelOutcome(e->outcome());
    if(const auto* p=e->preview()) {
      state.preview.emplace();auto& out=*state.preview;
      out.unitId=p->unit_id();out.eligible=p->eligible();out.reason=p->reason();
      for(const auto* v:*p->units()) {
        CreatureExpelUnit row;row.id=v->id();row.name=v->name()->str();const auto* c=v->name_color();
        row.nameColor={{c->foreground(),c->background(),c->bright()},
          {c->alternate_foreground(),c->alternate_background(),c->alternate_bright()},c->effect()};
        const auto* icon=v->sheet_icon();
        for(const auto* t:*icon->tile_pages())row.sheetIcon.tilePages.push_back(t->str());
        for(const auto* t:*icon->palettes())row.sheetIcon.palettes.push_back(t->str());
        for(const auto* l:*icon->layers())row.sheetIcon.layers.push_back({l->page(),l->tile_x(),l->tile_y(),l->cells_x(),l->cells_y(),
          l->palette(),l->palette_row(),l->palette_key_row(),l->offset_x(),l->offset_y()});
        out.units.push_back(std::move(row));
      }
      for(const auto* v:*p->destinations())out.destinations.push_back({v->id(),v->name()->str()});
    }
    next.creatureExpel=std::move(state);
  }
  if(const auto* w=s->creature_workshop())next.creatureWorkshop=CreatureWorkshopState{w->unit_id(),w->building_id(),CreatureWorkshopOutcome(w->outcome())};
  if(const auto* w=s->creature_location())next.creatureLocation=CreatureLocationState{w->unit_id(),w->occupation_id(),CreatureLocationOutcome(w->outcome())};
  if(const auto* w=s->creature_animal())next.creatureAnimal=CreatureAnimalState{w->unit_id(),w->animal_id(),CreatureAnimalOutcome(w->outcome()),w->assigned()};
  if(const auto* k=s->creature_knowledge())next.creatureKnowledge=CreatureKnowledgeState{k->unit_id(),k->kind(),k->id(),CreatureKnowledgeOutcome(k->outcome()),k->text()->str()};
  if(const auto* p=s->creature_position())next.creaturePosition=CreaturePosition{p->unit_id(),{p->position()->x(),p->position()->y(),p->position()->z()}};
  if(const auto* h=s->creature_header()) {
    CreatureHeaderState header;header.outcome=CreatureHeaderOutcome(h->outcome());header.mutated=h->mutated();
    if(const auto* v=h->snapshot())header.snapshot=CreatureHeaderSnapshot{v->unit_id(),v->historical_figure_id(),v->has_figure(),v->revision(),v->nickname()->str(),v->profession()->str(),v->figure_nickname()->str()};
    next.creatureHeader=std::move(header);
  }
  if(const auto* r=s->creature_list()) {
    CreatureListState result;result.tab=CreatureListTab(r->tab());
    result.entries.reserve(r->ids()->size());
    for(flatbuffers::uoffset_t i=0;i<r->ids()->size();++i)result.entries.push_back({CreatureListKind(r->kinds()->Get(i)),r->ids()->Get(i)});
    next.creatureList=std::move(result);
  }
  if(const auto* r=s->residents())next.residents=ResidentsState{{r->unit_ids()->begin(),r->unit_ids()->end()}};
  const auto petCaption=[](const m::PetCaption* v) { return PetCaption{v->text()->str(),v->foreground(),v->background(),v->bright()}; };
  const auto creatureColor=[](const m::AreaNameColor* v) { return AreaNameColor{{v->foreground(),v->background(),v->bright()},
    {v->alternate_foreground(),v->alternate_background(),v->alternate_bright()},v->effect()}; };
  if(const auto* r=s->creature_list_rows()) {
    auto& out=next.creatureListRows.emplace();out.tab=CreatureListTab(r->tab());
    for(const auto* v:*r->rows()) {
      CreatureListRow row;row.kind=CreatureListKind(v->kind());row.id=v->id();
      row.firstLine=v->first_line()->str();row.secondLine=v->second_line()->str();row.nameColor=creatureColor(v->name_color());
      row.activity=petCaption(v->activity());row.canInspect=v->can_inspect();
      if(v->name_warning())row.nameWarning=petCaption(v->name_warning());
      if(const auto* a=v->activity_target())row.activityTarget=ResidentActivityTarget{a->activity_id(),a->event_id()};
      if(v->portrait())row.portrait=decodeItemRecipe(v->portrait());
      if(const auto* p=v->position())row.position=TilePos{p->x(),p->y(),p->z()};
      if(const auto* j=v->job_target())row.jobTarget=ResidentJobTarget{j->job_id(),j->building_id()};
      if(const auto* p=v->pet()) {
        auto& pet=row.pet.emplace();pet.revision=p->revision();
        for(const auto* c:*p->captions())pet.captions.push_back(petCaption(c));
        for(const auto* c:*p->training())pet.training.push_back(petCaption(c));
        for(const auto* o:*p->owners())pet.owners.push_back({o->id(),o->first_line()->str(),o->second_line()->str(),creatureColor(o->name_color())});
        for(const auto* c:*p->controls())pet.controls.push_back({PetAction(c->action()),c->value(),c->help_observed(),c->help_text()->str(),c->hover_help(),c->instruction_help()});
      }
      out.rows.push_back(std::move(row));
    }
  }
  if(const auto* r=s->pet_edit())next.petEdit=PetEditState{{CreatureListKind(r->target()->kind()),r->target()->id()},PetOutcome(r->outcome())};
  if(const auto* r=s->pet_trainers()) {
    auto& out=next.petTrainers.emplace();out.animalId=r->animal_id();out.revision=r->revision();out.assigned=r->assigned();
    out.trainerId=r->trainer_id();out.anyTrainer=r->any_trainer();out.unassignedOnly=r->unassigned_only();out.header=r->header()->str();
    out.unitIds.assign(r->unit_ids()->begin(),r->unit_ids()->end());
    for(const auto* v:*r->rows()) {
      PetTrainerRow row;row.id=v->id();row.firstLine=v->first_line()->str();row.secondLine=v->second_line()->str();row.nameColor=creatureColor(v->name_color());
      if(v->name_warning())row.nameWarning=petCaption(v->name_warning());
      if(v->portrait())row.portrait=decodeItemRecipe(v->portrait());
      for(const auto* skill:*v->skills())row.skills.push_back(skill->str());
      out.rows.push_back(std::move(row));
    }
  }
  if(const auto* r=s->pet_knowledge()) {
    auto& out=next.petKnowledge.emplace();out.revision=r->revision();out.total=r->total();out.offset=r->offset();
    out.maxNameLength=r->max_name_length();out.maxCaptionLength=r->max_caption_length();
    for(const auto* v:*r->rows()) {
      PetKnowledgeRow row;row.race=v->race();row.level=v->level();row.name=v->name()->str();row.knowledge=petCaption(v->knowledge());
      if(v->portrait())row.portrait=decodeItemRecipe(v->portrait());
      out.rows.push_back(std::move(row));
    }
  }
  if(const auto* r=s->nobles()) {
    auto& out=next.nobles.emplace();out.outcome=NoblesOutcome(r->outcome());out.listRevision=r->list_revision();out.total=r->total();out.offset=r->offset();
    out.candidateRevision=r->candidate_revision();
    if(r->symbol_target_caption())out.symbolTargetCaption=r->symbol_target_caption()->str();
    if(const auto* key=r->target())out.target=NoblesOffice{key->entity_id(),key->position_id(),key->assignment_id(),key->draft_slot()};
    if(const auto* step=r->step())out.step=NoblesSymbolStep{step->token(),step->naming_artifact_id(),step->remaining()};
    if(const auto* n=r->name()){
      auto& name=out.name.emplace();name.artifactId=n->artifact_id();name.itemId=n->item_id();name.revision=n->revision();
      name.nativeHeader=n->native_header()->str();name.englishHeader=n->english_header()->str();name.component=n->component();
      name.queryBytes.assign(n->query_bytes()->begin(),n->query_bytes()->end());name.cursor=n->cursor();name.total=n->total();name.nextCursor=n->next_cursor();
      const auto& v=*n->value();name.value.firstNameBytes.assign(v.first_name_bytes()->begin(),v.first_name_bytes()->end());
      name.value.nicknameBytes.assign(v.nickname_bytes()->begin(),v.nickname_bytes()->end());
      name.value.words.assign(v.words()->begin(),v.words()->end());name.value.parts.assign(v.parts()->begin(),v.parts()->end());
      name.value.language=v.language();name.value.type=v.type();name.value.hasName=v.has_name();
      for(const auto* c:*n->choices())name.choices.push_back({c->word(),c->part(),c->english()->str(),c->translated()->str()});
    }
    if(r->symbols())for(const auto* row:*r->symbols()){
      NoblesSymbol v;v.itemId=row->item_id();v.itemType=row->item_type();v.value=row->value();v.artifactMood=row->artifact_mood();
      v.caption=row->caption()->str();v.officeCaption=row->office_caption()->str();v.valueCaption=row->value_caption()->str();
      const auto office=[](const m::NoblesOffice* key)->std::optional<NoblesOffice>{if(!key)return {};return NoblesOffice{key->entity_id(),key->position_id(),key->assignment_id(),key->draft_slot()};};
      v.currentOffice=office(row->current_office());v.selectedOffice=office(row->selected_office());
      if(row->appearance())v.appearance=decodeInspectionAppearance(row->appearance());
      out.symbols.push_back(std::move(v));
    }
    if(r->candidates())for(const auto* row:*r->candidates()){
      NoblesCandidate v;v.unitId=row->unit_id();v.value=row->value();v.caption=row->caption()->str();v.noSkills=row->no_skills()->str();
      for(const auto* skill:*row->skills())v.skills.push_back({skill->id(),skill->rating(),skill->caption()->str()});
      if(row->appearance())v.appearance=decodeItemRecipe(row->appearance());
      out.candidates.push_back(std::move(v));
    }
    for(const auto* row:*r->rows()){
      NoblesRow v;v.draftSlot=row->draft_slot();v.entityId=row->entity_id();v.positionId=row->position_id();v.assignmentId=row->assignment_id();
      v.unitId=row->unit_id();v.nemesisId=row->nemesis_id();v.priority=row->priority();
      v.title=row->title()->str();v.squadCaption=row->squad_caption()->str();v.holderCaption=row->holder_caption()->str();
      v.canAppoint=row->can_appoint();v.hasRoomAssessment=row->has_room_assessment();v.demandStatus=row->demand_status();v.mandateStatus=row->mandate_status();
      if(row->appearance())v.appearance=decodeItemRecipe(row->appearance());
      if(const auto* h=row->help()){auto& help=v.help.emplace();help.description=h->description()->str();
        const auto assessments=[](const auto* src,auto& dst){for(size_t i=0;i<4;++i){const auto* part=src->Get(i);dst[i]={part->actual()->str(),part->required()->str(),part->color()};}};
        assessments(h->rooms(),help.rooms);assessments(h->furniture(),help.furniture);
        for(const auto* item:*h->demands())help.demands.push_back({item->text()->str(),item->color()});
        for(const auto* item:*h->mandates())help.mandates.push_back({item->text()->str(),item->color()});
        if(const auto* a=h->accounting())help.accounting=NoblesAccountingHelp{a->setting(),a->level(),a->title()->str(),a->examples()->str(),a->attained()->str(),a->progress()->str()};
      }
      for(size_t i=0;i<4;++i){v.requiredRooms[i]=row->required_rooms()->Get(i);v.actualRooms[i]=row->actual_rooms()->Get(i);
        v.requiredFurniture[i]=row->required_furniture()->Get(i);v.actualFurniture[i]=row->actual_furniture()->Get(i);}
      out.rows.push_back(std::move(v));
    }
  }
  if(const auto* r=s->justice()) {
    auto& out=next.justice.emplace();out.outcome=JusticeOutcome(r->outcome());out.tab=r->tab();
    out.listRevision=r->list_revision();out.total=r->total();out.offset=r->offset();
    if(const auto* g=r->guard()){
      auto& page=out.guard.emplace();page.caption=g->caption()->str();page.color=g->color();
      for(const auto* row:*g->rows()){
        JusticeUnitRow value;value.unitId=row->unit_id();value.rank=row->rank();value.firstLine=row->first_line()->str();value.secondLine=row->second_line()->str();
        const auto* c=row->name_color();value.nameColor={{c->foreground(),c->background(),c->bright()},{c->alternate_foreground(),c->alternate_background(),c->alternate_bright()},c->effect()};
        if(row->sheet_icon())value.sheetIcon=decodeItemRecipe(row->sheet_icon());
        if(const auto* p=row->position())value.position=TilePos{p->x(),p->y(),p->z()};
        page.rows.push_back(std::move(value));
      }
    }
    if(const auto* g=r->convicts()){
      auto& page=out.convicts.emplace();
      for(const auto* row:*g->rows()){
        JusticeUnitRow value;value.unitId=row->unit_id();value.rank=row->rank();value.firstLine=row->first_line()->str();value.secondLine=row->second_line()->str();
        const auto* c=row->name_color();value.nameColor={{c->foreground(),c->background(),c->bright()},{c->alternate_foreground(),c->alternate_background(),c->alternate_bright()},c->effect()};
        if(row->sheet_icon())value.sheetIcon=decodeItemRecipe(row->sheet_icon());
        if(const auto* p=row->position())value.position=TilePos{p->x(),p->y(),p->z()};
        page.rows.push_back(std::move(value));
      }
    }
    if(const auto* p=r->graph()){
      auto& value=out.graph.emplace();value.kind=JusticeGraphKind(p->kind());value.actorCount=p->actor_count();value.organizationCount=p->organization_count();value.plotCount=p->plot_count();value.nodeCount=p->node_count();
      for(const auto* row:*p->actors())value.actors.push_back({row->historical_figure(),row->identity(),row->principal_organization(),row->name()->str(),{row->aliases()->begin(),row->aliases()->end()},{row->organizations()->begin(),row->organizations()->end()},{row->plots()->begin(),row->plots()->end()},{}});
      for(size_t i=0;i<value.actors.size();++i)for(const auto* line:*p->actors()->Get(flatbuffers::uoffset_t(i))->lines())value.actors[i].lines.push_back(line->str());
      for(const auto* row:*p->organizations())value.organizations.push_back({row->name()->str(),row->principal_actor(),row->first_node(),row->node_count()});
      for(const auto* row:*p->plots())value.plots.push_back({row->agreement(),row->master(),row->name()->str(),row->organization()});
      for(const auto* row:*p->nodes())value.nodes.push_back({row->organization(),row->actor(),row->parent(),row->sort(),row->tier(),row->label()->str(),row->name()->str(),row->status()->str(),row->foreground(),row->background(),row->bright()});
    }
    if(const auto* p=r->intelligence()){
      auto& value=out.intelligence.emplace();value.reportIndex=p->report_index();value.textColumns=p->text_columns();
      for(const auto* row:*p->reports())value.reports.push_back({row->index(),row->title()->str(),row->officer()->str(),row->viewed()});
      for(const auto* line:*p->lines())value.lines.push_back(line->str());
    }
    if(const auto* d=r->convict_detail()){
      auto& value=out.convictDetail.emplace();value.unitId=d->unit_id();value.revision=d->revision();value.total=d->total();value.offset=d->offset();
      for(const auto* line:*d->sentence())value.sentence.push_back(line->str());if(d->officer())value.officer=d->officer()->str();
      for(const auto* row:*d->crimes()){JusticeConvictCrime c;c.crimeId=row->crime_id();c.caption=row->caption()->str();if(row->injured_party())c.injuredParty=row->injured_party()->str();value.crimes.push_back(std::move(c));}
    }
    if(const auto* c=r->candidates()){
      auto& page=out.candidates.emplace();page.crimeId=c->crime_id();page.revision=c->revision();page.total=c->total();page.offset=c->offset();page.interrogate=c->interrogate();
      for(const auto* row:*c->rows()){
        JusticeCandidateRow value;value.unitId=row->unit_id();value.rank=row->rank();
        if(row->sheet_icon())value.sheetIcon=decodeItemRecipe(row->sheet_icon());
        value.interrogationPending=row->interrogation_pending();value.counterintelligence=row->counterintelligence();
        const auto* d=row->display();const auto* color=d->name_color();auto& display=value.display;
        display.columns=d->columns();display.name=d->name()->str();display.witnessCount=d->witness_count();
        display.witnessLabel=d->witness_label()->str();display.witnessColor=d->witness_color();display.deceased=d->deceased()->str();
        display.nameColor={{color->foreground(),color->background(),color->bright()},
          {color->alternate_foreground(),color->alternate_background(),color->alternate_bright()},color->effect()};
        page.rows.push_back(std::move(value));
      }
    }
    for(const auto* row:*r->rows())out.rows.push_back({row->crime_id(),row->caption()->str()});
    if(const auto* d=r->detail()){
      auto& v=out.detail.emplace();v.crimeId=d->crime_id();v.resolution=JusticeCaseResolution(d->resolution());v.revision=d->revision();v.caption=d->caption()->str();
      if(d->injured_party())v.injuredParty=d->injured_party()->str();
      v.status=d->status()->str();v.total=d->total();v.offset=d->offset();
      for(const auto* w:*d->witnesses())v.witnesses.push_back({w->witness()->str(),w->description()->str(),w->date()->str(),w->reported()->str()});
    }
  }
  if(const auto* r=s->objects()) {
    auto& out=next.objects.emplace();out.outcome=ObjectsOutcome(r->outcome());out.tab=r->tab();
    out.listRevision=r->list_revision();out.total=r->total();out.offset=r->offset();
    for(const auto* row:*r->rows()){
      ObjectsRow v;v.artifactId=row->artifact_id();v.itemId=row->item_id();v.itemType=row->item_type();
      v.nativeName=row->native_name()->str();v.translatedName=row->translated_name()->str();v.ownership=row->ownership()->str();
      if(const auto* p=row->position())v.position=TilePos{p->x(),p->y(),p->z()};
      if(row->appearance())v.appearance=decodeInspectionAppearance(row->appearance());
      out.rows.push_back(std::move(v));
    }
    if(const auto* d=r->destination()){
      auto& v=out.destination.emplace();v.artifactId=d->artifact_id();v.itemId=d->item_id();
      if(const auto* p=d->position())v.position=TilePos{p->x(),p->y(),p->z()};
    }
  }
  if(const auto* r=s->places()) {
    auto& out=next.places.emplace();out.outcome=PlacesOutcome(r->outcome());out.tab=r->tab();
    out.listRevision=r->list_revision();out.total=r->total();out.offset=r->offset();
    out.buildingId=r->building_id();out.siegeAction=r->siege_action();
    for(const auto* row:*r->rows()) {
      PlacesRow v;v.buildingId=row->building_id();v.subtitleLocationId=row->subtitle_location_id();
      if(const auto* p=row->position())v.position=TilePos{p->x(),p->y(),p->z()};
      v.name=row->name()->str();v.subtitle=row->subtitle()->str();v.jobCaption=row->job_caption()->str();
      v.statusCaption=row->status_caption()->str();v.secondaryStatus=row->secondary_status()->str();
      v.statusOverlay=row->status_overlay()->str();v.operatorCaption=row->operator_caption()->str();
      v.additionalJobs=row->additional_jobs();v.siegeAction=row->siege_action();
      if(row->appearance())v.appearance=decodeItemRecipe(row->appearance());
      out.rows.push_back(std::move(v));
    }
  }
  if(const auto* r=s->tasks()) {
    auto& out=next.tasks.emplace();out.outcome=TasksOutcome(r->outcome());out.listRevision=r->list_revision();
    out.total=r->total();out.offset=r->offset();out.jobId=r->job_id();
    for(const auto* row:*r->rows()) {
      TasksRow v;v.jobId=row->job_id();v.workerId=row->worker_id();v.buildingId=row->building_id();v.revision=row->revision();
      v.caption=row->caption()->str();v.workerName=row->worker_name()->str();v.buildingCaption=row->building_caption()->str();
      if(const auto* p=row->worker_position())v.workerPosition=TilePos{p->x(),p->y(),p->z()};
      if(const auto* p=row->building_position())v.buildingPosition=TilePos{p->x(),p->y(),p->z()};
      if(const auto* c=row->worker_color())v.workerColor=AreaNameColor{{c->foreground(),c->background(),c->bright()},
        {c->alternate_foreground(),c->alternate_background(),c->alternate_bright()},c->effect()};
      v.canViewJob=row->can_view_job();v.canRepeat=row->can_repeat();v.canRemoveWorker=row->can_remove_worker();
      v.canSuspend=row->can_suspend();v.canCancel=row->can_cancel();v.repeating=row->repeating();v.suspended=row->suspended();
      if(row->worker_appearance())v.workerAppearance=decodeItemRecipe(row->worker_appearance());
      if(row->building_appearance())v.buildingAppearance=decodeItemRecipe(row->building_appearance());
      out.rows.push_back(std::move(v));
    }
  }
  if(const auto* r=s->depot_commit())next.depotCommit=DepotGoodsCommitResult{r->depot_id(),r->expected_revision(),r->observed_revision(),DepotGoodsCommitOutcome(r->outcome())};
  if(const auto* r=s->trade_catalog()) {
    next.tradeCatalog.emplace();auto& out=*next.tradeCatalog;out.depotId=r->depot_id();out.title=r->title()->str();out.from=r->from_text()->str();
    for(const auto* row:*r->choices())out.choices.push_back({row->token(),row->entity_id(),row->race()->str(),row->name()->str()});
  }
  if(const auto* r=s->trade_draft()) {
    next.tradeDraft.emplace();auto& out=*next.tradeDraft;out.outcome=TradeSessionOutcome(r->outcome());out.session=r->session();out.revision=r->revision();
    if(const auto* p=r->page()){out.page.emplace();auto& page=*out.page;page.side=p->side();page.offset=p->offset();page.total=p->total();page.query=p->query()->str();if(p->heading())for(const auto* line:*p->heading())page.heading.push_back(line->str());if(p->dismiss())page.dismiss=p->dismiss()->str();
      for(const auto* row:*p->rows())page.rows.push_back({row->group(),row->expanded(),row->id(),row->parent(),row->type(),row->subtype(),row->amount(),row->flags(),row->caption()->str(),row->value(),row->appraisal(),row->value_caption()->str(),row->weight_caption()->str(),TradeItemDisposition(row->disposition()),row->contained_count(),row->expandable(),row->contents_caption()->str()});}
  }
  if(const auto* r=s->trade_session()) {
    next.tradeSession.emplace();auto& out=*next.tradeSession;out.outcome=TradeSessionOutcome(r->outcome());out.session=r->session();out.revision=r->revision();
    if(const auto* actions=r->actions())for(const auto* a:*actions)out.actions.push_back({a->kind(),a->caption()->str(),a->enabled()});
    if(const auto* c=r->conversation()){out.conversation.emplace();auto& v=*out.conversation;v.dialogue=c->dialogue();v.counterOffer=c->counter_offer();v.requestedItems.assign(c->requested_items()->begin(),c->requested_items()->end());for(const auto* line:*c->announcement())v.announcement.push_back(line->str());}
    if(const auto* h=r->header()){out.header.emplace();auto& v=*out.header;v.speaker=h->speaker();v.columns=h->columns();v.name=h->name()->str();v.mood=h->mood()->str();v.moodColor=h->mood_color();v.statusColor=h->status_color();
      for(const auto* line:*h->lines())v.lines.push_back(line->str());for(const auto* line:*h->status())v.status.push_back(line->str());
      if(const auto* c=h->name_color())v.nameColor=AreaNameColor{{c->foreground(),c->background(),c->bright()},{c->alternate_foreground(),c->alternate_background(),c->alternate_bright()},c->effect()};
      if(h->appearance())v.appearance=decodeItemRecipe(h->appearance());}
    if(const auto* f=r->footer())out.footer=TradeFooter{f->merchant_value()->str(),f->fortress_value()->str(),f->profit()->str(),f->profit_color(),f->capacity()->str(),f->capacity_color()};
    if(const auto* e=r->entry())out.entry=TradeSessionEntry{e->entity_id(),e->fortress_trader(),e->merchant_trader(),e->dialogue(),e->unloading(),e->has_speaker(),e->title()->str(),e->speaker()->str(),e->fortress()->str(),e->place()->str()};
  }
  if(const auto* r=s->depot_goods()) {
    next.depotGoods.emplace();auto& out=*next.depotGoods;out.depotId=r->depot_id();out.revision=r->revision();out.category=r->category();out.appraisal=r->appraisal();
    for(const auto* row:*r->categories())out.categories.push_back({row->type(),row->caption()->str()});
    for(const auto* row:*r->groups()){DepotGoodsGroup group{row->subtype(),row->subcat1(),row->subcat2(),row->amount(),row->caption()->str(),row->matches(),row->expanded(),row->flags()};group.itemIds.assign(row->item_ids()->begin(),row->item_ids()->end());group.containerCounts.assign(row->container_counts()->begin(),row->container_counts()->end());out.groups.push_back(std::move(group));}
    for(const auto* row:*r->items())out.items.push_back({row->id(),row->caption()->str(),row->distance(),row->value(),row->tag(),row->prohibited(),row->value_caption()->str()});
    if(const auto* page=r->container()){out.container.emplace();auto& target=*out.container;target.parentId=page->parent_id();target.offset=page->offset();target.total=page->total();for(const auto* row:*page->items())target.items.push_back({row->id(),row->type(),row->contained_count(),row->value(),row->prohibited(),row->caption()->str(),row->value_caption()->str()});}
  }
  if(const auto* r=s->stocks_menu()) {
    next.stocksMenu.emplace();auto& out=*next.stocksMenu;out.outcome=StocksMenuOutcome(r->outcome());out.category=r->category();
    for(const auto* row:*r->categories())out.categories.push_back({row->type(),row->caption()->str(),row->stored()->str(),row->unavailable()->str(),row->matches()});
    for(const auto* row:*r->groups()){const auto* k=row->key();StocksGroupRow group;group.key={k->type(),k->subtype(),k->subcat1(),k->subcat2()};group.amount=row->amount();group.caption=row->caption()->str();group.matches=row->matches();group.expanded=row->expanded();group.flags=row->flags();group.revision=row->revision();group.itemIds.assign(row->item_ids()->begin(),row->item_ids()->end());out.groups.push_back(std::move(group));}
    for(const auto* row:*r->items()){
      StocksItemRow item{row->id(),row->type(),row->caption()->str(),row->flags(),row->can_dump(),row->can_melt(),row->material_token()->str(),row->subtype_raw()->str()};
      if(const auto* a=row->appearance())item.appearance=decodeInspectionAppearance(a);
      out.items.push_back(std::move(item));
    }
  }
  if(const auto* r=s->display()) {
    next.display.emplace();auto& out=*next.display;out.outcome=DisplayOutcome(r->outcome());out.category=r->category();out.buildingId=r->building_id();out.revision=r->revision();out.inventoryRevision=r->inventory_revision();out.removing=r->removing();
    for(const auto* row:*r->body())out.body.push_back({row->id(),row->resolved(),row->on_display(),row->name()->str(),row->status()->str(),row->status_color()});
    for(const auto* row:*r->categories())out.categories.push_back({row->type(),row->caption()->str(),row->stored()->str(),row->unavailable()->str(),row->matches()});
    for(const auto* row:*r->groups()){const auto* k=row->key();StocksGroupRow group;group.key={k->type(),k->subtype(),k->subcat1(),k->subcat2()};group.amount=row->amount();group.caption=row->caption()->str();group.matches=row->matches();group.expanded=row->expanded();group.flags=row->flags();group.revision=row->revision();group.itemIds.assign(row->item_ids()->begin(),row->item_ids()->end());out.groups.push_back(std::move(group));}
    for(const auto* row:*r->items()){
      StocksItemRow item{row->id(),row->type(),row->caption()->str(),row->flags(),row->can_dump(),row->can_melt(),row->material_token()->str(),row->subtype_raw()->str()};
      if(const auto* a=row->appearance())item.appearance=decodeInspectionAppearance(a);
      out.items.push_back(std::move(item));
    }
  }
  if(const auto* r=s->stone_use()) {
    next.stoneUse.emplace();auto& out=*next.stoneUse;out.outcome=StoneUseOutcome(r->outcome());
    for(const auto* row:*r->rows())out.rows.push_back({row->category(),row->index(),row->restricted(),row->name()->str(),row->uses()->str(),row->magma_safe(),row->material_token()->str()});
    out.restrictions.assign(r->restrictions()->begin(),r->restrictions()->end());
  }
  if(const auto* r=s->kitchen_menu()) {
    next.kitchenMenu.emplace();auto& out=*next.kitchenMenu;out.outcome=KitchenMenuOutcome(r->outcome());
    const auto key=[](const m::KitchenFoodKey* k){return KitchenFoodKey{k->item_type(),k->item_subtype(),k->mat_type(),k->mat_index()};};
    for(const auto* row:*r->rows()){const auto* v=row->receipt();out.rows.push_back({{key(v->key()),v->count(),v->capabilities()},row->name()->str(),row->count_caption()->str(),row->estimated(),row->excluded(),row->material_token()->str()});}
    for(const auto* row:*r->exclusions())out.exclusions.push_back({key(row->key()),row->flags()});
  }
  if(const auto* r=s->chores()) {
    next.chores.emplace();auto& out=*next.chores;out.outcome=ChoresOutcome(r->outcome());
    if(const auto* v=r->snapshot()) {out.snapshot.emplace();auto& snap=*out.snapshot;
      snap.enabled=v->enabled();snap.children.assign(v->children()->begin(),v->children()->end());snap.exempted.assign(v->exempted()->begin(),v->exempted()->end());
      for(const auto* row:*v->labors())snap.labors.push_back({row->id(),row->enabled()});}
    for(const auto* row:*r->children())out.children.push_back({row->id(),row->caption()->str()});
    for(const auto* row:*r->labors())out.labors.push_back({row->id(),row->caption()->str()});
  }
  if(const auto* r=s->hunter_ammunition()) {
    next.hunterAmmunition.emplace();auto& out=*next.hunterAmmunition;
    out.outcome=HunterAmmunitionOutcome(r->outcome());out.itemType=r->item_type();out.itemSubtype=r->item_subtype();
    for(const auto* v:*r->specs())out.specs.push_back({v->item_type(),v->item_subtype(),v->material_class(),v->mattype(),v->matindex(),v->amount(),v->flags(),{v->assigned()->begin(),v->assigned()->end()}});
    for(const auto* v:*r->rules()){
      HunterAmmunitionRule row{v->caption()->str(),v->quantity(),{}};
      for(const auto* item:*v->items()){
        const auto* a=item->appearance();
        row.items.push_back({item->id(),item->caption()->str(),item->quantity(),{a->material_token()->str(),a->subtype_raw()->str(),a->color_token()->str(),a->stack(),a->flags()}});
      }
      out.rules.push_back(std::move(row));
    }
    for(const auto* v:*r->types())out.types.push_back({v->item_type(),v->item_subtype(),v->foreign(),v->caption()->str()});
    for(const auto* v:*r->materials())out.materials.push_back({v->material_class(),v->mattype(),v->matindex(),v->caption()->str()});
  }
  if(const auto* r=s->standing_orders()) {
    next.standingOrders.emplace();auto& out=*next.standingOrders;
    out.category=r->category();out.outcome=StandingOrdersOutcome(r->outcome());
    for(const auto* row:*r->settings())out.settings.push_back({row->id(),row->value(),row->visible(),row->editable()});
  }
  if(const auto* r=s->work_detail_settings()) {
    next.workDetailSettings.emplace();auto& out=*next.workDetailSettings;
    out.detailIndex=r->detail_index();out.revision=r->revision();out.editable=r->editable();out.noModify=r->no_modify();
    out.labors.assign(r->labors()->begin(),r->labors()->end());
    for(const auto* entry:*r->catalog())out.catalog.push_back({entry->id(),entry->caption()->str()});
  }
  if(const auto* r=s->residents_rows()) {
    next.residentsRows.emplace();
    for(const auto* v:*r->rows()) {
      ResidentRow row;row.detailMember=v->detail_member();
      if(const auto* skills=v->work_detail_skills()) {
        row.workDetailSkills.emplace();
        for(const auto* skill:*skills)row.workDetailSkills->push_back({skill->skill(),skill->rating(),skill->caption()->str()});
      }
      if(const auto* t=v->job_target())row.jobTarget=ResidentJobTarget{t->job_id(),t->building_id()};
      if(const auto* t=v->activity_target())row.activityTarget=ResidentActivityTarget{t->activity_id(),t->event_id()};
      if(const auto* p=v->position())row.position=TilePos{p->x(),p->y(),p->z()};
      if(const auto* state=v->specialization())row.specialization=ResidentSpecialization{state->only_assigned(),state->revision()};
      if(const auto* entries=v->assignments()) {
        row.assignments.emplace();
        for(const auto* e:*entries)row.assignments->push_back({LocationStaffAssignmentKind(e->kind()),e->id(),e->type(),e->subtype(),e->custom(),e->name()->str(),e->custom_code()->str()});
      }
      row.id=v->id();row.happiness=v->happiness();row.combined=v->combined()->str();row.name=v->name()->str();
      row.profession=v->profession()->str();row.firstLine=v->first_line()->str();row.secondLine=v->second_line()->str();
      const auto* c=v->name_color();
      row.nameColor={{c->foreground(),c->background(),c->bright()},
                     {c->alternate_foreground(),c->alternate_background(),c->alternate_bright()},c->effect()};
      row.activity=v->activity()->str();row.activityForeground=v->activity_foreground();
      row.activityBackground=v->activity_background();row.activityBright=v->activity_bright();
      if(const auto* icon=v->sheet_icon()) {
        row.sheetIcon.emplace();
        for(const auto* t:*icon->tile_pages())row.sheetIcon->tilePages.push_back(t->str());
        for(const auto* t:*icon->palettes())row.sheetIcon->palettes.push_back(t->str());
        for(const auto* l:*icon->layers())row.sheetIcon->layers.push_back({l->page(),l->tile_x(),l->tile_y(),l->cells_x(),l->cells_y(),
          l->palette(),l->palette_row(),l->palette_key_row(),l->offset_x(),l->offset_y()});
      }
      next.residentsRows->rows.push_back(std::move(row));
    }
  }
  if(const auto* v=s->residents_specialization())
    next.residentsSpecialization=ResidentsSpecializationState{v->unit_id(),ResidentsSpecializationOutcome(v->outcome()),v->only_assigned()};
  if(const auto* v=s->job_settings_edit())next.jobSettingsEdit=JobSettingsEditState{v->job_id(),v->building_id(),v->unit_id(),JobSettingsEditOutcome(v->outcome())};
  if(const auto* v=s->job_settings()) {
    JobSettingsState value;value.jobId=v->job_id();value.buildingId=v->building_id();value.unitId=v->unit_id();value.revision=v->revision();value.caption=v->caption()->str();
    value.selectedOption=v->selected_option();value.choicesRevision=v->choices_revision();value.total=v->total();value.cursor=v->cursor();value.nextCursor=v->next_cursor();
    for(const auto* o:*v->options())value.options.push_back({o->kind(),o->index(),o->caption()->str()});
    for(const auto* c:*v->choices())value.choices.push_back({c->id(),c->caption()->str(),c->count_caption()?std::optional<std::string>(c->count_caption()->str()):std::nullopt,c->estimated()});
    if(v->current_value())value.currentValue=v->current_value()->str();
    if(v->setting_heading())value.settingHeading=v->setting_heading()->str();
    if(v->art())value.art=decodeArtState(*v->art());
    next.jobSettings=std::move(value);
  }
  if(const auto* v=s->residents_activity()) {
    ResidentsActivityState value;value.unitId=v->unit_id();value.activityId=v->activity_id();value.eventId=v->event_id();value.columns=v->columns();value.maxY=v->max_y();
    for(const auto* w:*v->words())value.words.push_back({w->text()->str(),w->red(),w->green(),w->blue(),w->link(),w->flags(),w->x(),w->y()});
    for(const auto* l:*v->links())value.links.push_back({l->type(),l->id(),l->subid()});
    next.residentsActivity=std::move(value);
  }
  next.citizen = decodeCitizen(s->citizen());
  next.appointments = decodeAppointments(s->appointments());
  next.production = decodeProduction(s->production());
  next.workOrder = decodeWorkOrder(s->work_order());
  next.kitchen = decodeKitchen(s->kitchen());
  next.stocks = decodeStocks(s->stocks());
  next.trade = decodeTrade(s->trade());
  next.agreement = decodeAgreement(s->agreement());
  next.selection = decodeSelection(s->selection());
  if(const auto* a=s->selection_art()){SelectionArtState value;value.receipt=a->receipt();value.revision=a->revision();value.applied=a->applied();if(a->art())value.art=decodeArtState(*a->art());next.selectionArt=std::move(value);}
  next.alert = decodeAlert(s->alert());
  next.report = decodeReport(s->report());
  if (const auto* t=s->world_hover()) {
    WorldHover hover;hover.x=t->tile()->x();hover.y=t->tile()->y();hover.z=t->tile()->z();
    for(const auto* e:*t->entries()) hover.entries.push_back({e->text()->str(),e->foreground(),e->background(),e->bright(),e->kind(),e->object_id()});
    next.worldHover=std::move(hover);
  }
  return next;
}

void encodeRequest(flatbuffers::FlatBufferBuilder& b, const ManagementRequest& r, uint64_t clientId,
                   uint64_t sequence, uint64_t worldEpoch) {
  m::TilePos p(r.x, r.y, r.z);
  flatbuffers::Offset<m::AreaRequest> area;
  if (r.action >= ManagementAction::AreaCatalog && r.action <= ManagementAction::AreaCandidates) {
    area = encodeArea(b, r.area);
  }
  flatbuffers::Offset<m::ProductionRequest> production;
  if (!r.productionReplyRequest && r.action >= ManagementAction::ProductionList && r.action <= ManagementAction::FarmEdit) {
    production = encodeProduction(b, r.production);
  }
  flatbuffers::Offset<m::WorkOrderRequest> workOrder;
  if (r.action >= ManagementAction::WorkOrderList &&
      r.action <= ManagementAction::WorkOrderCatalog) {
    workOrder = encodeWorkOrder(b, r.workOrder);
  }
  flatbuffers::Offset<m::CitizenRequest> citizen;
  if ((r.action >= ManagementAction::CitizenList && r.action <= ManagementAction::WorkDetailMode) ||
      (r.action >= ManagementAction::WorkDetailCreate && r.action <= ManagementAction::CitizenWorkScope)) {
    citizen = encodeCitizen(b, r.citizen);
  }
  flatbuffers::Offset<m::SelectionRequest> selection;
  if (r.action == ManagementAction::Selection) {
    selection = encodeSelection(b, r.selection);
  }
  flatbuffers::Offset<m::AlertRequest> alert;
  if (r.action == ManagementAction::Alert) {
    alert = encodeAlert(b, r.alert);
  }
  flatbuffers::Offset<m::KitchenRequest> kitchen;
  if (r.action >= ManagementAction::KitchenOpen && r.action <= ManagementAction::KitchenClose) {
    kitchen = encodeKitchen(b, r.kitchen);
  }
  flatbuffers::Offset<m::AppointmentsRequest> appointments;
  if (r.action >= ManagementAction::AppointmentsOpen &&
      r.action <= ManagementAction::AppointmentsBack) {
    appointments = encodeAppointments(b, r.appointments);
  }
  flatbuffers::Offset<m::StocksRequest> stocks;
  if (r.action >= ManagementAction::StocksOpen && r.action <= ManagementAction::StocksClose) {
    stocks = encodeStocks(b, r.stocks);
  }
  flatbuffers::Offset<m::TradeRequest> trade;
  if (r.action >= ManagementAction::TradeList && r.action <= ManagementAction::TradeExchangeClose) {
    trade = encodeTrade(b, r.trade);
  }
  flatbuffers::Offset<m::AgreementRequest> agreement;
  if (r.action >= ManagementAction::AgreementList &&
      r.action <= ManagementAction::AgreementInspect) {
    agreement = encodeAgreement(b, r.agreement);
  }
  flatbuffers::Offset<m::ReportRequest> report;
  if ((r.action >= ManagementAction::ReportList && r.action <= ManagementAction::ReportInspect) || r.action==ManagementAction::PrepareAlertDismissal || r.action==ManagementAction::DismissAlert) {
    report = encodeReport(b, r.report);
  }
  std::vector<flatbuffers::Offset<m::ConstructionSelection>> selections;
  for(const auto& v:r.selections) {
    const auto ids=v.itemIds ? b.CreateVector(*v.itemIds) : flatbuffers::Offset<flatbuffers::Vector<int32_t>>{};
    selections.push_back(m::CreateConstructionSelection(b,v.filter,v.itemType,v.itemSubtype,v.matType,v.matIndex,v.count,v.expectedListRevision,ids,v.individualId));
  }
  flatbuffers::Offset<m::ConnectedTrackOptions> connectedTrack;
  if (r.connectedTrackDestination) {
    const auto& end=*r.connectedTrackDestination;
    const m::TilePos destination(end.x,end.y,end.z);
    connectedTrack=m::CreateConnectedTrackOptions(b,&destination);
  }
  const auto anchor=r.materialAnchor.value_or(TilePos{r.x,r.y,r.z});
  const m::TilePos materialAnchor(anchor.x,anchor.y,anchor.z);
  flatbuffers::Offset<m::NoblesRequest> nobles;
  if(r.action>=ManagementAction::NoblesRead && r.action<=ManagementAction::NoblesSymbolsRetire){
    std::vector<flatbuffers::Offset<m::NoblesChoice>> choices;
    for(const auto& choice:r.nobles.choices){const auto& key=choice.target;m::NoblesOffice target(key.entityId,key.positionId,key.assignmentId,key.draftSlot);
      choices.push_back(m::CreateNoblesChoice(b,&target,choice.expectedUnitId,choice.unitId));}
    std::optional<m::NoblesOffice> target;
    if(r.nobles.target){const auto& key=*r.nobles.target;target.emplace(key.entityId,key.positionId,key.assignmentId,key.draftSlot);}
    std::vector<flatbuffers::Offset<m::NoblesSymbolChoice>> symbols;
    for(const auto& choice:r.nobles.symbolChoices)symbols.push_back(m::CreateNoblesSymbolChoice(b,choice.itemId,choice.selected));
    flatbuffers::Offset<m::LocationNameQuery> query;
    if(r.nobles.nameQuery){const auto& q=*r.nobles.nameQuery;query=m::CreateLocationNameQuery(b,q.component,b.CreateVector(q.queryBytes),q.cursor);}
    flatbuffers::Offset<m::LocationNameEdit> edit;
    if(r.nobles.nameEdit){const auto& e=*r.nobles.nameEdit;edit=m::CreateLocationNameEdit(b,m::LocationNameMode(e.mode),e.target,e.displayed,e.word,e.part,b.CreateVector(e.queryBytes));}
    nobles=m::CreateNoblesRequest(b,r.nobles.offset,r.nobles.limit,r.nobles.expectedListRevision,b.CreateVector(choices),target?&*target:nullptr,r.nobles.expectedCandidateRevision,r.nobles.expectedSetting,r.nobles.setting,
      b.CreateVector(symbols),r.nobles.stepToken,r.nobles.expectedNameRevision,query,edit);
  }
  flatbuffers::Offset<m::JusticeRequest> justice;
  if(r.action>=ManagementAction::JusticeRead && r.action<=ManagementAction::JusticeIntelligenceGraphRead){const auto& q=r.justice;
    const bool candidates=r.action>=ManagementAction::JusticeCandidatesRead && r.action<=ManagementAction::JusticeConvictDetailRead;
    std::vector<flatbuffers::Offset<m::JusticeSort>> sorts;
    if(candidates)for(const auto& sort:q.sorts)sorts.push_back(m::CreateJusticeSort(b,m::JusticeCandidateColumn(sort.column),sort.reverse));
    justice=m::CreateJusticeRequest(b,q.tab,q.offset,q.limit,q.expectedListRevision,q.crimeId,q.expectedCaseRevision,
      candidates?b.CreateString(q.query):0,q.expectedCandidateRevision,q.unitId,candidates?b.CreateVector(sorts):0,q.interrogate,q.expectedSelected,q.reportIndex,q.textColumns,m::JusticeGraphKind(q.graphKind));}
  flatbuffers::Offset<m::ObjectsRequest> objects;
  if(r.action==ManagementAction::ObjectsRead || r.action==ManagementAction::ObjectsLocate){const auto& q=r.objects;
    objects=m::CreateObjectsRequest(b,q.tab,q.offset,q.limit,q.expectedListRevision,q.artifactId);}
  flatbuffers::Offset<m::PlacesRequest> places;
  if(r.action==ManagementAction::PlacesRead || r.action==ManagementAction::PlacesApply){const auto& q=r.places;
    places=m::CreatePlacesRequest(b,q.tab,q.offset,q.limit,q.expectedListRevision,q.buildingId,q.siegeAction);}
  flatbuffers::Offset<m::TasksRequest> tasks;
  if(r.action==ManagementAction::TasksRead || r.action==ManagementAction::TasksApply){
    const auto& q=r.tasks;
    tasks=m::CreateTasksRequest(b,q.offset,q.limit,q.expectedListRevision,q.jobId,q.workerId,q.buildingId,
      q.expectedRevision,m::TasksOperation(q.operation),q.expectedState);
  }
  flatbuffers::Offset<m::StocksMenuRequest> stocksMenu;
  if(r.action==ManagementAction::StocksMenuRead || r.action==ManagementAction::StocksGroupApply || r.action==ManagementAction::StocksItemApply){
    const auto& q=r.stocksMenu;flatbuffers::Offset<m::StocksGroupKey> target;
    if(q.target){const auto& k=*q.target;target=m::CreateStocksGroupKey(b,k.type,k.subtype,k.subcat1,k.subcat2);}
    stocksMenu=m::CreateStocksMenuRequest(b,q.category,b.CreateString(q.query),b.CreateVector(q.itemIds),target,q.expectedRevision,m::StocksFlagAction(q.operation),q.value,q.itemId,q.pageRequest,q.pageOffset);
  }
  flatbuffers::Offset<m::StoneUseRequest> stoneUse;
  if(r.action==ManagementAction::StoneUseRead || r.action==ManagementAction::StoneUseApply){
    const auto& q=r.stoneUse;flatbuffers::Offset<flatbuffers::Vector<uint8_t>> expected;
    if(q.expected)expected=b.CreateVector(*q.expected);
    stoneUse=m::CreateStoneUseRequest(b,q.category,q.index,expected);
  }
  flatbuffers::Offset<m::KitchenMenuRequest> kitchenMenu;
  if(r.action==ManagementAction::KitchenRead || r.action==ManagementAction::KitchenApply){
    const auto& q=r.kitchenMenu;
    const auto key=[&](const KitchenFoodKey& k){return m::CreateKitchenFoodKey(b,k.itemType,k.itemSubtype,k.matType,k.matIndex);};
    flatbuffers::Offset<m::KitchenMenuQuery> query;flatbuffers::Offset<m::KitchenFoodReceipt> target;
    flatbuffers::Offset<flatbuffers::Vector<flatbuffers::Offset<m::KitchenExclusion>>> expected;
    if(q.query){const auto& v=*q.query;std::vector<flatbuffers::Offset<m::KitchenSort>> sorts;
      for(const auto& s:v.sorts)sorts.push_back(m::CreateKitchenSort(b,m::KitchenSortColumn(s.column),s.reverse));
      query=m::CreateKitchenMenuQuery(b,v.typeFilter,v.capabilityFilter,b.CreateString(v.query),b.CreateVector(sorts));}
    if(q.target){const auto& v=*q.target;target=m::CreateKitchenFoodReceipt(b,key(v.key),v.count,v.capabilities);}
    if(q.expected){std::vector<flatbuffers::Offset<m::KitchenExclusion>> rows;for(const auto& v:*q.expected)rows.push_back(m::CreateKitchenExclusion(b,key(v.key),v.flags));expected=b.CreateVector(rows);}
    kitchenMenu=m::CreateKitchenMenuRequest(b,query,target,q.permission,expected);
  }
  flatbuffers::Offset<m::ChoresRequest> chores;
  if(r.action==ManagementAction::ChoresRead || r.action==ManagementAction::ChoresApply){
    const auto& q=r.chores;flatbuffers::Offset<m::ChoresSnapshot> expected;
    if(q.expected){const auto& v=*q.expected;std::vector<flatbuffers::Offset<m::ChoreLabor>> labors;
      for(const auto& row:v.labors)labors.push_back(m::CreateChoreLabor(b,row.id,row.enabled));
      expected=m::CreateChoresSnapshot(b,v.enabled,b.CreateVector(v.children),b.CreateVector(v.exempted),b.CreateVector(labors));}
    chores=m::CreateChoresRequest(b,m::ChoresOperation(q.operation),q.id,q.value,expected);
  }
  flatbuffers::Offset<m::WorkDetailWorkersRequest> detailWorkers;
  if(r.action==ManagementAction::WorkDetailWorkersQuery) {
    const auto& q=r.workDetailWorkers;std::vector<flatbuffers::Offset<m::WorkDetailSort>> sorts;
    for(const auto& sort:q.sorts)sorts.push_back(m::CreateWorkDetailSort(b,m::WorkDetailWorkerSort(sort.column),sort.descending));
    detailWorkers=m::CreateWorkDetailWorkersRequest(b,q.detailIndex,q.expectedRevision,b.CreateVector(sorts),b.CreateVector(q.queryBytes));
  }
  flatbuffers::Offset<m::HunterAmmunitionRequest> hunter;
  if(r.action>=ManagementAction::HunterAmmunitionRead && r.action<=ManagementAction::HunterAmmunitionApply){
    const auto& q=r.hunterAmmunition;
    flatbuffers::Offset<flatbuffers::Vector<flatbuffers::Offset<m::HunterAmmunitionSpec>>> expected;
    if(r.action==ManagementAction::HunterAmmunitionApply){
      std::vector<flatbuffers::Offset<m::HunterAmmunitionSpec>> specs;
      for(const auto& v:q.expected)specs.push_back(m::CreateHunterAmmunitionSpec(b,v.itemType,v.itemSubtype,v.materialClass,v.matType,v.matIndex,v.amount,v.flags,b.CreateVector(v.assigned)));
      expected=b.CreateVector(specs);
    }
    hunter=m::CreateHunterAmmunitionRequest(b,m::HunterAmmunitionOperation(q.operation),q.index,q.itemId,q.amount,q.itemType,q.itemSubtype,q.materialClass,q.matType,q.matIndex,expected);
  }
  auto request = m::CreateConstructionRequest(
      b, m::kManagementVersion, clientId, sequence, worldEpoch, m::ManagementAction(r.action),
      b.CreateString(r.definition), &p, r.width, r.height, r.direction, b.CreateVector(r.items),
      r.cursor, r.buildingId, area, production, workOrder, citizen, report, agreement, trade,
      stocks, appointments, kitchen, alert, selection,
      (r.action == ManagementAction::CreatureInspect || r.action == ManagementAction::CreatureLocate || r.action == ManagementAction::CreatureSheetLocate) ? m::CreateCreatureRequest(b, r.creatureUnitId)
                                                    : flatbuffers::Offset<m::CreatureRequest>{},
      r.depth,r.retracting,r.filter,b.CreateVector(selections),uint64_t(r.expectedListRevision),r.rollerSpeed,
      r.trackStop?m::CreateTrackStopOptions(b,r.trackStop->friction,r.trackStop->dumpDirection):flatbuffers::Offset<m::TrackStopOptions>{},
      r.pressurePlate?m::CreatePressurePlateOptions(b,r.pressurePlate->units,r.pressurePlate->water,r.pressurePlate->magma,
          r.pressurePlate->citizens,r.pressurePlate->resets,r.pressurePlate->track,r.pressurePlate->unitMin,r.pressurePlate->unitMax,
          r.pressurePlate->waterMin,r.pressurePlate->waterMax,r.pressurePlate->magmaMin,r.pressurePlate->magmaMax,
          r.pressurePlate->trackMin,r.pressurePlate->trackMax):flatbuffers::Offset<m::PressurePlateOptions>{},connectedTrack,r.materialAnchor ? &materialAnchor : nullptr,r.cancelRemoval,
      (r.action==ManagementAction::CreatureHeaderRead || r.action==ManagementAction::CreatureHeaderEdit)?
          m::CreateCreatureHeaderRequest(b,r.creatureHeader.unitId,r.creatureHeader.profession,r.creatureHeader.expectedRevision,b.CreateString(r.creatureHeader.name)):
          flatbuffers::Offset<m::CreatureHeaderRequest>{},
      (r.action==ManagementAction::CreatureExpelRead || r.action==ManagementAction::CreatureExpelApply)?
          m::CreateCreatureExpelRequest(b,r.creatureExpel.unitId,r.creatureExpel.destinationId,b.CreateVector(r.creatureExpel.expectedUnitIds)):
          flatbuffers::Offset<m::CreatureExpelRequest>{},
      r.action==ManagementAction::CreatureKnowledgeRead?
          m::CreateCreatureKnowledgeRequest(b,r.creatureKnowledge.unitId,r.creatureKnowledge.kind,r.creatureKnowledge.id):
          flatbuffers::Offset<m::CreatureKnowledgeRequest>{},
      r.action==ManagementAction::CreatureWorkshopRemove?
          m::CreateCreatureWorkshopRequest(b,r.creatureWorkshop.unitId,r.creatureWorkshop.buildingId,r.creatureWorkshop.expectedRevision):
          flatbuffers::Offset<m::CreatureWorkshopRequest>{},
      r.action==ManagementAction::CreatureLocationRemove?
          m::CreateCreatureLocationRequest(b,r.creatureLocation.unitId,r.creatureLocation.occupationId,r.creatureLocation.expectedRevision):
          flatbuffers::Offset<m::CreatureLocationRequest>{},
      r.action==ManagementAction::CreatureAnimalEdit?
          m::CreateCreatureAnimalRequest(b,r.creatureAnimal.unitId,r.creatureAnimal.animalId,r.creatureAnimal.expectedRevision,r.creatureAnimal.assigned):
          flatbuffers::Offset<m::CreatureAnimalRequest>{},
      r.action==ManagementAction::ResidentsQuery?
          m::CreateResidentsRequest(b,m::ResidentsSort(r.residents.sort),r.residents.descending,b.CreateVector(r.residents.queryBytes)):
          flatbuffers::Offset<m::ResidentsRequest>{},
      (r.action==ManagementAction::ResidentsRowsRead || r.action==ManagementAction::WorkDetailRowsRead)?
          m::CreateResidentsRowsRequest(b,b.CreateVector(r.residentsRows.unitIds),r.residentsRows.columns,r.residentsRows.showGender,r.residentsRows.detailIndex,r.residentsRows.expectedRevision):
          flatbuffers::Offset<m::ResidentsRowsRequest>{},
      r.action==ManagementAction::ResidentsSpecialize?
          m::CreateResidentsSpecializationRequest(b,r.residentsSpecialization.unitId,r.residentsSpecialization.expectedRevision,r.residentsSpecialization.onlyAssigned):
          flatbuffers::Offset<m::ResidentsSpecializationRequest>{},
      r.action==ManagementAction::ResidentsActivityRead?
          m::CreateResidentsActivityRequest(b,r.residentsActivity.unitId,r.residentsActivity.activityId,r.residentsActivity.eventId,r.residentsActivity.columns):
          flatbuffers::Offset<m::ResidentsActivityRequest>{},
      r.action==ManagementAction::JobSettingsRead?
          m::CreateJobSettingsRequest(b,r.jobSettings.jobId,r.jobSettings.buildingId,r.jobSettings.unitId,r.jobSettings.option,b.CreateString(r.jobSettings.query),r.jobSettings.cursor,r.jobSettings.artPage,r.jobSettings.expectedListRevision,r.jobSettings.hovered,r.jobSettings.previewColumns,r.jobSettings.expectedRevision,r.jobSettings.art?encodeArtRequest(b,*r.jobSettings.art):0):
          flatbuffers::Offset<m::JobSettingsRequest>{},
      r.action==ManagementAction::JobSettingsApply?
          m::CreateJobSettingsEditRequest(b,r.jobSettingsEdit.jobId,r.jobSettingsEdit.buildingId,r.jobSettingsEdit.unitId,r.jobSettingsEdit.option,r.jobSettingsEdit.expectedRevision,r.jobSettingsEdit.expectedChoicesRevision,r.jobSettingsEdit.choice,r.jobSettingsEdit.artPage,b.CreateString(r.jobSettingsEdit.query),r.jobSettingsEdit.art?encodeArtRequest(b,*r.jobSettingsEdit.art):0):
          flatbuffers::Offset<m::JobSettingsEditRequest>{},
      detailWorkers,
      (r.action==ManagementAction::WorkDetailSettingsRead || r.action==ManagementAction::WorkDetailSettingsToggle)?
          m::CreateWorkDetailSettingsRequest(b,r.workDetailSettings.detailIndex,r.workDetailSettings.expectedRevision,r.workDetailSettings.settingId):
          flatbuffers::Offset<m::WorkDetailSettingsRequest>{},
      (r.action==ManagementAction::StandingOrdersRead || r.action==ManagementAction::StandingOrdersSet)?
          m::CreateStandingOrdersRequest(b,r.standingOrders.category,r.standingOrders.settingId,r.standingOrders.expectedValue,r.standingOrders.value):
          flatbuffers::Offset<m::StandingOrdersRequest>{},hunter,chores,kitchenMenu,stoneUse,stocksMenu,tasks,places,nobles,objects,justice,
      r.productionReplyRequest?m::CreateProductionReplyRequest(b,r.productionReplyRequest,r.productionReplyOffset):flatbuffers::Offset<m::ProductionReplyRequest>{},
      (r.action==ManagementAction::SelectionArtRead || r.action==ManagementAction::SelectionArtApply)?
        m::CreateSelectionArtRequest(b,r.selectionArt.receipt,r.selectionArt.expectedRevision,encodeArtRequest(b,r.selectionArt.art)):flatbuffers::Offset<m::SelectionArtRequest>{},
      r.action==ManagementAction::DepotGoodsRead?[&](){const auto& q=r.depotGoods;
        const auto changes=[&](const std::vector<DepotGoodsChange>& rows){std::vector<m::DepotGoodsChange> out;for(const auto& row:rows)out.emplace_back(row.id,uint8_t(row.desired));return b.CreateVectorOfStructs(out);};
        return m::CreateDepotGoodsRequest(b,q.depotId,q.category,b.CreateString(q.query),q.sortByDistance,q.pendingOnTop,q.excludeProhibited,b.CreateVector(q.itemIds),q.expectedRevision,changes(q.draft),changes(q.sortDraft),q.containerId,q.containerOffset,q.containerLimit);}():flatbuffers::Offset<m::DepotGoodsRequest>{},
      r.action==ManagementAction::DepotGoodsCommit?[&](){std::vector<m::DepotGoodsChange> changes;for(const auto& row:r.depotCommit.changes)changes.emplace_back(row.id,uint8_t(row.desired));return m::CreateDepotGoodsCommitRequest(b,r.depotCommit.depotId,r.depotCommit.expectedRevision,b.CreateVectorOfStructs(changes));}():flatbuffers::Offset<m::DepotGoodsCommitRequest>{},
      r.action==ManagementAction::TradeCatalogRead?m::CreateTradeCatalogRequest(b,r.tradeCatalog.depotId):flatbuffers::Offset<m::TradeCatalogRequest>{},
      ((r.action>=ManagementAction::TradeSessionOpen && r.action<=ManagementAction::TradeSessionClose) || ((r.action==ManagementAction::TradeSessionExchange || r.action==ManagementAction::TradeSessionGift || r.action==ManagementAction::TradeSessionSeize) || r.action==ManagementAction::TradeSessionDismiss))?m::CreateTradeSessionRequest(b,r.tradeSession.depotId,r.tradeSession.choiceToken,r.tradeSession.session,r.tradeSession.expectedRevision,r.tradeSession.columns):flatbuffers::Offset<m::TradeSessionRequest>{},
      r.action==ManagementAction::TradeDraftRead || r.action==ManagementAction::TradeDraftApply?m::CreateTradeDraftRequest(b,r.tradeDraft.session,r.tradeDraft.expectedRevision,r.tradeDraft.side,r.tradeDraft.offset,r.tradeDraft.limit,m::TradeDraftOperation(r.tradeDraft.operation),r.tradeDraft.item,r.tradeDraft.type,r.tradeDraft.subtype,b.CreateString(r.tradeDraft.query)):flatbuffers::Offset<m::TradeDraftRequest>{},
      !r.displayReplyRequest && r.action>=ManagementAction::DisplayRead && r.action<=ManagementAction::DisplayRemove?
        m::CreateDisplayRequest(b,r.display.buildingId,r.display.category,b.CreateString(r.display.query),b.CreateVector(r.display.itemIds),r.display.expectedRevision,b.CreateVector(r.display.selectedIds)):flatbuffers::Offset<m::DisplayRequest>{},
      r.displayReplyRequest?m::CreateDisplayReplyRequest(b,r.displayReplyRequest,r.displayReplyOffset):flatbuffers::Offset<m::DisplayReplyRequest>{},
      r.action==ManagementAction::CreatureListQuery?m::CreateCreatureListRequest(b,m::CreatureListTab(r.creatureList.tab),m::CreatureListSort(r.creatureList.sort),r.creatureList.descending,b.CreateVector(r.creatureList.queryBytes)):flatbuffers::Offset<m::CreatureListRequest>{},
      r.action==ManagementAction::CreatureListRowsRead?[&](){std::vector<flatbuffers::Offset<m::CreatureListIdentity>> targets;
        for(const auto& v:r.creatureListRows.targets)targets.push_back(m::CreateCreatureListIdentity(b,m::CreatureListKind(v.kind),v.id));
        return m::CreateCreatureListRowsRequest(b,m::CreatureListTab(r.creatureListRows.tab),b.CreateVector(targets),r.creatureListRows.columns);}():flatbuffers::Offset<m::CreatureListRowsRequest>{},
      r.action==ManagementAction::PetActionApply?m::CreatePetActionRequest(b,m::CreateCreatureListIdentity(b,m::CreatureListKind(r.petAction.target.kind),r.petAction.target.id),r.petAction.expectedRevision,m::PetAction(r.petAction.action),r.petAction.desired):flatbuffers::Offset<m::PetActionRequest>{},
      r.action==ManagementAction::PetTrainersRead?m::CreatePetTrainersRequest(b,r.petTrainers.animalId,r.petTrainers.expectedRevision,b.CreateVector(r.petTrainers.unitIds),r.petTrainers.columns):flatbuffers::Offset<m::PetTrainersRequest>{},
      r.action==ManagementAction::PetTrainerApply?m::CreatePetTrainerRequest(b,r.petTrainer.animalId,r.petTrainer.expectedRevision,m::PetTrainerMode(r.petTrainer.mode),r.petTrainer.trainerId):flatbuffers::Offset<m::PetTrainerRequest>{},
      r.action==ManagementAction::PetKnowledgeRead?m::CreatePetKnowledgeRequest(b,r.petKnowledge.expectedRevision,r.petKnowledge.offset,r.petKnowledge.limit):flatbuffers::Offset<m::PetKnowledgeRequest>{});
  b.Finish(request);
}
}  // namespace wm::detail::management
