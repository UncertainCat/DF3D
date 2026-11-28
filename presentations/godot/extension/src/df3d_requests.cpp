#include "df3d_world.h"
#include "management_codecs.h"
#include <unordered_set>
#include <algorithm>
#include <godot_cpp/variant/packed_byte_array.hpp>
namespace df3d_godot {
using namespace godot;

Dictionary Df3dWorld::poll_session() {
    Dictionary result;
    std::string error;
    if (!sessionClient_) sessionClient_ = wm::SessionClient::open(error);
    if (!sessionClient_) {
        result["phase"] = 4;
        result["message"] = String::utf8(error.c_str());
        return result;
    }
    sessionClient_->poll();
    const auto& state = sessionClient_->state();
    result["phase"] = int(state.phase);
    result["revision"] = int64_t(state.revision);
    result["request_seq"] = int64_t(state.requestSeq);
    result["request_status"] = int(state.requestStatus);
    result["request_action"] = int(state.requestAction);
    result["fortress_valid"] = state.fortressValid;
    result["paused"] = state.paused;
    result["year"] = state.year;
    result["year_tick"] = state.yearTick;
    result["fort_name"] = String::utf8(state.fortName.c_str());
    result["fort_original_name"] = String::utf8(state.fortOriginalName.c_str());
    result["fortress_rank"] = state.fortressRank;
    result["fortress_capital"] = state.fortressCapital;
    result["moon_phase"] = state.moonPhase;
    result["active_save_id"] = String::utf8(state.activeSaveId.c_str());
    result["saved_save_id"] = String::utf8(state.savedSaveId.c_str());
    result["can_save"] = state.canSave;
    result["can_save_return"] = state.canSaveReturn;
    result["fortress_epoch"]=int64_t(state.fortressEpoch);
    result["request_fortress_epoch"]=int64_t(state.requestFortressEpoch);
    if(state.saveDestinations.receipt) {
        Dictionary catalog;Array destinations;
        catalog["receipt"]=int64_t(state.saveDestinations.receipt);
        catalog["fortress_epoch"]=int64_t(state.saveDestinations.fortressEpoch);
        for(const auto& destination:state.saveDestinations.destinations) {
            Dictionary row;row["id"]=String::utf8(destination.id.c_str());row["folder"]=String::utf8(destination.folder.c_str());destinations.push_back(row);
        }
        catalog["destinations"]=destinations;result["save_destinations"]=catalog;
    }
    Dictionary summary;const auto& f=state.fortressSummary;
    summary["available"]=f.available;summary["population"]=f.population;summary["stress_available"]=f.stressAvailable;
    summary["elevation_offset"]=f.elevationOffset;summary["level_count"]=int64_t(f.levelCount);
    Array stress;for(auto value:f.stressCounts)stress.push_back(int64_t(value));summary["stress_counts"]=stress;
    summary["resources_available"]=f.resourcesAvailable;
    summary["bookkeeper_precision"]=f.bookkeeperPrecision;
    Array resources;for(auto value:f.resourceCounts)resources.push_back(int64_t(value));summary["resource_counts"]=resources;
    result["fortress_summary"]=summary;
    Array notificationGroups;
    for(const auto& group:state.activeNotifications) {
        Dictionary row;row["category"]=int(group.category);
        row["category_name"]=wm::notificationCategoryName(group.category);
        row["report_count"]=int64_t(group.reportCount);row["unit_report_count"]=int64_t(group.unitReportCount);row["complete"]=group.complete;
        Array ids,units;for(auto id:group.reportIds)ids.push_back(id);
        for(auto ref:group.unitReports){Dictionary unit;unit["unit_id"]=ref.unitId;unit["category"]=int(ref.category);units.push_back(unit);}
        row["report_ids"]=ids;row["unit_reports"]=units;notificationGroups.push_back(row);
    }
    result["active_notifications"]=notificationGroups;
    result["active_notifications_complete"]=state.activeNotificationsComplete;
    Array alertIds;for(auto id:state.alertButtonReportIds)alertIds.push_back(id);result["alert_button_report_ids"]=alertIds;
    result["alert_button_report_count"]=int64_t(state.alertButtonReportCount);result["alert_button_complete"]=state.alertButtonComplete;
    const auto& interruption=state.interruption;
    Dictionary notice;notice["kind"]=int(interruption.kind);notice["receipt"]=int64_t(interruption.receipt);notice["text"]=String::utf8(interruption.text.c_str());notice["reason"]=String::utf8(interruption.reason.c_str());notice["popup_count"]=int64_t(interruption.popupCount);notice["can_acknowledge"]=interruption.canAcknowledge;result["interruption"]=notice;
    const auto& p=state.petition;Dictionary petition;
    petition["id"]=p.id;petition["receipt"]=int64_t(p.receipt);petition["can_review"]=p.canReview;petition["can_respond"]=p.canRespond;petition["can_close"]=p.canClose;petition["reason"]=String::utf8(p.reason.c_str());petition["guildhall_value"]=p.guildhallValue;petition["grand_guildhall_value"]=p.grandGuildhallValue;
    if(p.hasAgreement){const auto& a=p.agreement;Dictionary row;row["id"]=a.id;row["status"]=a.status;row["not_approved"]=a.notApproved;row["concluded"]=a.concluded;row["continuing"]=a.continuing;row["complete"]=a.complete;row["summary"]=String::utf8(a.summary.c_str());row["reason"]=String::utf8(a.reason.c_str());Array ds,ps;
      for(const auto& d:a.details){Dictionary v;v["id"]=d.id;v["kind"]=d.kind;v["site_id"]=d.siteId;v["year"]=d.year;v["year_tick"]=d.yearTick;v["applicant_party"]=d.applicantParty;v["government_party"]=d.governmentParty;v["location_type"]=d.locationType;v["tier"]=d.tier;v["profession"]=d.profession;v["deity_type"]=d.deityType;v["deity_id"]=d.deityId;v["description"]=String::utf8(d.description.c_str());ds.push_back(v);}
      for(const auto& q:a.parties){Dictionary v;v["id"]=q.id;v["name"]=String::utf8(q.name.c_str());Array es,hs;for(auto id:q.entityIds)es.push_back(id);for(auto id:q.histfigIds)hs.push_back(id);v["entity_ids"]=es;v["histfig_ids"]=hs;ps.push_back(v);}row["details"]=ds;row["parties"]=ps;petition["agreement"]=row;
    }
    result["petition"]=petition;
    result["message"] = String::utf8(state.message.c_str());
    result["error"] = String::utf8(sessionClient_->lastError().c_str());
    Array saves;
    for (const auto& save : state.saves) {
        Dictionary row;
        row["id"] = String::utf8(save.id.c_str());
        row["fort"] = String::utf8(save.fortName.c_str());
        row["world"] = String::utf8(save.worldName.c_str());
        row["year"] = save.year;
        saves.push_back(row);
    }
    result["saves"] = saves;
    return result;
}

int64_t Df3dWorld::load_fortress(const String& id) {
    return sessionClient_ ? int64_t(sessionClient_->sendLoadSave(id.utf8().get_data())) : 0;
}

Dictionary Df3dWorld::poll_management() { return pollManagement(true); }
Dictionary Df3dWorld::poll_management_header() { return pollManagement(false); }

Dictionary Df3dWorld::management_payload(int64_t epoch, int64_t revision, int64_t sequence) {
    if (!managementClient_ || !managementClient_->transportAlive()) return {};
    const auto* done = managementPipelined_ ? managementClient_->completed() : nullptr;
    const auto& state = done ? *done : managementClient_->state();
    if (managementPipelined_ && !done) return {};
    // A lost reply has no producer revision; it is taken by identity alone.
    if (epoch <= 0 || revision < 0 || sequence <= 0 || (revision == 0 && !state.replyLost) ||
        uint64_t(epoch) != state.worldEpoch || uint64_t(revision) != state.revision ||
        uint64_t(sequence) != state.requestSeq) return {};
    // The main-thread service requests the payload only for the matching terminal
    // receipt. Do not poll again between identity validation and conversion.
    Dictionary result = managementState(state, true);
    // Each retained reply is delivered once, in the order the producer answered.
    if (done) managementClient_->takeCompleted();
    return result;
}

int64_t Df3dWorld::set_management_pipelined(bool enabled) {
    managementPipelined_ = enabled;
    if (managementClient_) managementClient_->setPipelined(enabled);
    return enabled ? int64_t(wm::ManagementClient::kPipelineWindow) : 1;
}

Dictionary Df3dWorld::pollManagement(bool includePayload) {
    PerfScope profile("management.poll", nullptr, df3d::profiling::detailed());
    Dictionary result; std::string error;
    if (!managementClient_) {
        managementClient_=wm::ManagementClient::open(error);
        if (managementClient_) managementClient_->setPipelined(managementPipelined_);
    }
    if (!managementClient_) {result["transport_alive"]=false;result["status"]=int(wm::ManagementStatus::Rejected);result["message"]=String::utf8(error.c_str());return result;}
    { PerfScope profile("management.transport_poll", nullptr, df3d::profiling::detailed()); managementClient_->poll(); }
    if (!managementClient_->transportAlive()) {
        result["transport_alive"]=false;
        result["status"]=int(wm::ManagementStatus::Rejected);
        result["message"]=String::utf8(managementClient_->lastError().c_str());
        // Report this loss before a replacement can reuse its sequence space.
        // Always retire a dead owner, including one lost during recovery.
        managementClient_.reset();
        return result;
    }
    // A pipelined owner sees its oldest untaken reply first; with none waiting,
    // the header carries only the connection's current identity and status.
    const auto* done = managementPipelined_ ? managementClient_->completed() : nullptr;
    Dictionary state = managementState(done ? *done : managementClient_->state(), includePayload && !managementPipelined_);
    if (done) state["retained"]=true;
    return state;
}

Dictionary Df3dWorld::managementState(const wm::ManagementState& s, bool includePayload) const {
    Dictionary result;
    result["transport_alive"]=true;
    if (s.replyLost) result["lost"]=true;
    // The producer could not confirm a change it may have applied: the same
    // unknown outcome the domain codecs report, for every domain.
    if (s.outcomeUnknown) { result["outcome_unknown"]=true; result["outcome"]="unknown"; }
    result["revision"]=int64_t(s.revision);result["world_epoch"]=int64_t(s.worldEpoch);
    result["request_seq"]=int64_t(s.requestSeq);result["action"]=int(s.action);result["status"]=int(s.status);
    result["message"]=String::utf8(s.message.c_str());result["error"]=String::utf8(managementClient_->lastError().c_str());
    if (!includePayload) return result;
    { PerfScope profile("management.convert_construction", nullptr, df3d::profiling::detailed()); management::writeConstruction(result, s); }
    management::writeArea(result, s.area);
    management::writeProduction(result, s.production);
    if(s.creatureExpel) {
        Dictionary expel;expel["outcome"]=int(s.creatureExpel->outcome);
        if(s.creatureExpel->preview) {
            const auto& p=*s.creatureExpel->preview;Dictionary preview;Array units,destinations;
            preview["unit_id"]=p.unitId;preview["eligible"]=p.eligible;preview["reason"]=p.reason;
            for(const auto& v:p.units) {
                Dictionary row,color,icon;Array primary,alternate,pages,palettes,layers;
                row["id"]=v.id;row["name"]=String::utf8(v.name.c_str());
                for(auto c:v.nameColor.color)primary.push_back(int(c));
                for(auto c:v.nameColor.alternate)alternate.push_back(int(c));
                color["color"]=primary;color["alternate"]=alternate;color["effect"]=int(v.nameColor.effect);row["name_color"]=color;
                for(const auto& name:v.sheetIcon.tilePages)pages.push_back(String::utf8(name.c_str()));
                for(const auto& name:v.sheetIcon.palettes)palettes.push_back(String::utf8(name.c_str()));
                for(const auto& l:v.sheetIcon.layers) {Array layer;
                    for(int value:{int(l.page),int(l.tileX),int(l.tileY),int(l.cellsX),int(l.cellsY),int(l.palette),int(l.paletteRow),int(l.paletteKeyRow),int(l.offsetX),int(l.offsetY)})layer.push_back(value);
                    layers.push_back(layer);
                }
                icon["tile_pages"]=pages;icon["palettes"]=palettes;icon["layers"]=layers;row["sheet_icon"]=icon;units.push_back(row);
            }
            for(const auto& v:p.destinations) {Dictionary row;row["id"]=v.id;row["name"]=String::utf8(v.name.c_str());destinations.push_back(row);}
            preview["units"]=units;preview["destinations"]=destinations;expel["preview"]=preview;
        }
        result["creature_expel"]=expel;
    }
    if(s.creatureWorkshop) {
        const auto& w=*s.creatureWorkshop;Dictionary value;
        value["unit_id"]=w.unitId;value["building_id"]=w.buildingId;value["outcome"]=int(w.outcome);
        result["creature_workshop"]=value;
    }
    if(s.creatureLocation) {
        const auto& w=*s.creatureLocation;Dictionary value;
        value["unit_id"]=w.unitId;value["occupation_id"]=w.occupationId;value["outcome"]=int(w.outcome);
        result["creature_location"]=value;
    }
    if(s.creatureList) {
        Dictionary value;Array entries;value["tab"]=int(s.creatureList->tab);
        for(const auto& entry:s.creatureList->entries) {Dictionary row;row["kind"]=int(entry.kind);row["id"]=entry.id;entries.push_back(row);}
        value["entries"]=entries;result["creature_list"]=value;
    }
    const auto creatureColor=[](const wm::AreaNameColor& c) { Dictionary out;Array primary,alternate;
        for(auto v:c.color)primary.push_back(int(v));for(auto v:c.alternate)alternate.push_back(int(v));
        out["color"]=primary;out["alternate"]=alternate;out["effect"]=int(c.effect);return out; };
    const auto petCaption=[](const wm::PetCaption& c) { Dictionary out;out["text"]=String::utf8(c.text.c_str());
        out["foreground"]=int(c.foreground);out["background"]=int(c.background);out["bright"]=c.bright;return out; };
    if(s.creatureListRows) {
        Dictionary value;Array rows;value["tab"]=int(s.creatureListRows->tab);
        for(const auto& v:s.creatureListRows->rows) {
            Dictionary row;row["kind"]=int(v.kind);row["id"]=v.id;
            if(v.nameWarning)row["name_warning"]=petCaption(*v.nameWarning);
            if(v.activityTarget){Dictionary a;a["activity_id"]=v.activityTarget->activityId;a["event_id"]=v.activityTarget->eventId;row["activity_target"]=a;}
            row["first_line"]=String::utf8(v.firstLine.c_str());row["second_line"]=String::utf8(v.secondLine.c_str());
            row["name_color"]=creatureColor(v.nameColor);row["activity"]=petCaption(v.activity);row["can_inspect"]=v.canInspect;
            if(v.portrait)row["portrait"]=management::itemRecipeDictionary(*v.portrait);
            if(v.position)row["position"]=Vector3i(v.position->x,v.position->y,v.position->z);
            if(v.jobTarget){Dictionary j;j["job_id"]=v.jobTarget->jobId;j["building_id"]=v.jobTarget->buildingId;row["job_target"]=j;}
            if(v.pet) {
                Dictionary pet;Array captions,training,owners,controls;pet["revision"]=int64_t(v.pet->revision);
                for(const auto& c:v.pet->captions)captions.push_back(petCaption(c));
                for(const auto& c:v.pet->training)training.push_back(petCaption(c));
                for(const auto& o:v.pet->owners){Dictionary owner;owner["id"]=o.id;owner["first_line"]=String::utf8(o.firstLine.c_str());
                    owner["second_line"]=String::utf8(o.secondLine.c_str());owner["name_color"]=creatureColor(o.nameColor);owners.push_back(owner);}
                for(const auto& c:v.pet->controls){Dictionary control;control["action"]=int(c.action);control["value"]=c.value;
                    control["help_observed"]=c.helpObserved;control["help_text"]=String::utf8(c.helpText.c_str());
                    control["hover_help"]=c.hoverHelp;control["instruction_help"]=c.instructionHelp;controls.push_back(control);}
                pet["captions"]=captions;pet["training"]=training;pet["owners"]=owners;pet["controls"]=controls;row["pet"]=pet;
            }
            rows.push_back(row);
        }
        value["rows"]=rows;result["creature_list_rows"]=value;
    }
    if(s.petEdit) {
        Dictionary value,target;target["kind"]=int(s.petEdit->target.kind);target["id"]=s.petEdit->target.id;
        value["target"]=target;value["outcome"]=int(s.petEdit->outcome);result["pet_edit"]=value;
    }
    if(s.petTrainers) {
        const auto& v=*s.petTrainers;Dictionary value;Array rows;PackedInt32Array ids;
        value["animal_id"]=v.animalId;value["revision"]=int64_t(v.revision);value["assigned"]=v.assigned;
        value["trainer_id"]=v.trainerId;value["any_trainer"]=v.anyTrainer;value["unassigned_only"]=v.unassignedOnly;value["header"]=String::utf8(v.header.c_str());
        for(auto id:v.unitIds)ids.push_back(id);value["unit_ids"]=ids;
        for(const auto& r:v.rows){Dictionary row;Array skills;row["id"]=r.id;row["first_line"]=String::utf8(r.firstLine.c_str());
            row["second_line"]=String::utf8(r.secondLine.c_str());row["name_color"]=creatureColor(r.nameColor);
            if(r.nameWarning)row["name_warning"]=petCaption(*r.nameWarning);
            if(r.portrait)row["portrait"]=management::itemRecipeDictionary(*r.portrait);
            for(const auto& skill:r.skills)skills.push_back(String::utf8(skill.c_str()));row["skills"]=skills;rows.push_back(row);}
        value["rows"]=rows;result["pet_trainers"]=value;
    }
    if(s.petKnowledge) {
        const auto& v=*s.petKnowledge;Dictionary value;Array rows;
        value["max_name_length"]=int64_t(v.maxNameLength);value["max_caption_length"]=int64_t(v.maxCaptionLength);
        value["revision"]=int64_t(v.revision);value["total"]=int64_t(v.total);value["offset"]=int64_t(v.offset);
        for(const auto& r:v.rows){Dictionary row;row["race"]=r.race;row["level"]=r.level;row["name"]=String::utf8(r.name.c_str());
            row["knowledge"]=petCaption(r.knowledge);if(r.portrait)row["portrait"]=management::itemRecipeDictionary(*r.portrait);rows.push_back(row);}
        value["rows"]=rows;result["pet_knowledge"]=value;
    }
    if(s.residents) {
        Dictionary value;PackedInt32Array ids;
        for(auto id:s.residents->unitIds)ids.push_back(id);
        value["unit_ids"]=ids;result["residents"]=value;
    }
    if(s.residentsSpecialization) {
        const auto& v=*s.residentsSpecialization;Dictionary value;
        value["unit_id"]=v.unitId;value["outcome"]=int(v.outcome);value["only_assigned"]=v.onlyAssigned;
        result["residents_specialization"]=value;
    }
    if(s.jobSettingsEdit) {
        const auto& v=*s.jobSettingsEdit;Dictionary value;value["job_id"]=v.jobId;value["building_id"]=v.buildingId;value["unit_id"]=v.unitId;
        value["outcome"]=int(v.outcome);result["job_settings_edit"]=value;
    }
    if(s.jobSettings) {
        const auto& v=*s.jobSettings;Dictionary value;Array options,choices;
        value["job_id"]=v.jobId;value["building_id"]=v.buildingId;value["unit_id"]=v.unitId;value["revision"]=int64_t(v.revision);value["caption"]=String::utf8(v.caption.c_str());
        value["selected_option"]=int(v.selectedOption);value["choices_revision"]=int64_t(v.choicesRevision);value["total"]=int64_t(v.total);value["cursor"]=int64_t(v.cursor);value["next_cursor"]=int64_t(v.nextCursor);
        for(const auto& o:v.options){Dictionary row;row["kind"]=int(o.kind);row["index"]=o.index;row["caption"]=String::utf8(o.caption.c_str());options.push_back(row);}
        for(const auto& c:v.choices){Dictionary row;row["id"]=c.id;row["caption"]=String::utf8(c.caption.c_str());row["estimated"]=c.estimated;if(c.countCaption)row["count_caption"]=String::utf8(c.countCaption->c_str());choices.push_back(row);}
        if(v.currentValue)value["current_value"]=String::utf8(v.currentValue->c_str());
        if(v.settingHeading)value["setting_heading"]=String::utf8(v.settingHeading->c_str());
        if(v.art)value["art"]=df3d_godot::management::writeArtState(*v.art);
        value["options"]=options;value["choices"]=choices;result["job_settings"]=value;
    }
    if(s.residentsActivity) {
        const auto& v=*s.residentsActivity;Dictionary value;Array words,links;
        value["unit_id"]=v.unitId;value["activity_id"]=v.activityId;value["event_id"]=v.eventId;value["columns"]=int(v.columns);value["max_y"]=v.maxY;
        for(const auto& w:v.words){Dictionary word;Array rgb;rgb.push_back(int(w.red));rgb.push_back(int(w.green));rgb.push_back(int(w.blue));
            word["text"]=String::utf8(w.text.c_str());word["rgb"]=rgb;word["link"]=w.link;word["flags"]=int(w.flags);word["x"]=w.x;word["y"]=w.y;words.push_back(word);}
        for(const auto& l:v.links){Dictionary link;link["type"]=l.type;link["id"]=l.id;link["subid"]=l.subid;links.push_back(link);}
        value["words"]=words;value["links"]=links;result["residents_activity"]=value;
    }
    if(s.nobles){const auto& v=*s.nobles;Dictionary value;Array rows,candidates;
        if(v.target){const auto& key=*v.target;Dictionary target;target["entity_id"]=key.entityId;target["position_id"]=key.positionId;target["assignment_id"]=key.assignmentId;target["draft_slot"]=int64_t(key.draftSlot);value["target"]=target;}
        value["candidate_revision"]=int64_t(v.candidateRevision);
        for(const auto& row:v.candidates){Dictionary entry;Array skills;entry["unit_id"]=row.unitId;entry["value"]=row.value;
            entry["caption"]=String::utf8(row.caption.c_str());entry["no_skills"]=String::utf8(row.noSkills.c_str());
            for(const auto& skill:row.skills){Dictionary part;part["id"]=int(skill.id);part["rating"]=skill.rating;part["caption"]=String::utf8(skill.caption.c_str());skills.push_back(part);}
            entry["skills"]=skills;if(row.appearance)entry["appearance"]=management::itemRecipeDictionary(*row.appearance);candidates.push_back(entry);}
        value["candidates"]=candidates;
        const auto office=[](const wm::NoblesOffice& key){Dictionary d;d["entity_id"]=key.entityId;d["position_id"]=key.positionId;d["assignment_id"]=key.assignmentId;d["draft_slot"]=int64_t(key.draftSlot);return d;};
        if(v.symbolTargetCaption)value["symbol_target_caption"]=String::utf8(v.symbolTargetCaption->c_str());
        Array symbols;for(const auto& row:v.symbols){Dictionary d;d["item_id"]=row.itemId;d["item_type"]=int(row.itemType);d["value"]=row.value;d["artifact_mood"]=row.artifactMood;
          d["caption"]=String::utf8(row.caption.c_str());d["office_caption"]=String::utf8(row.officeCaption.c_str());d["value_caption"]=String::utf8(row.valueCaption.c_str());
          if(row.currentOffice)d["current_office"]=office(*row.currentOffice);if(row.selectedOffice)d["selected_office"]=office(*row.selectedOffice);
          if(row.appearance)d["appearance"]=management::itemAppearanceDictionary(*row.appearance);symbols.push_back(d);}
        value["symbols"]=symbols;
        if(v.step){Dictionary d;d["token"]=int64_t(v.step->token);d["naming_artifact_id"]=v.step->namingArtifactId;d["remaining"]=int64_t(v.step->remaining);value["step"]=d;}
        if(v.name){const auto& n=*v.name;Dictionary d,name;const auto integers=[](const auto& values){Array out;for(auto x:values)out.push_back(int64_t(x));return out;};
          d["artifact_id"]=n.artifactId;d["item_id"]=n.itemId;d["revision"]=int64_t(n.revision);d["native_header"]=String::utf8(n.nativeHeader.c_str());d["english_header"]=String::utf8(n.englishHeader.c_str());
          name["first_name_bytes"]=integers(n.value.firstNameBytes);name["nickname_bytes"]=integers(n.value.nicknameBytes);name["words"]=integers(n.value.words);name["parts"]=integers(n.value.parts);
          name["language"]=n.value.language;name["type"]=int(n.value.type);name["has_name"]=n.value.hasName;d["value"]=name;
          d["component"]=int(n.component);d["query_bytes"]=integers(n.queryBytes);d["cursor"]=int64_t(n.cursor);d["total"]=int64_t(n.total);d["next_cursor"]=int64_t(n.nextCursor);
          Array choices;for(const auto& c:n.choices){Dictionary row;row["word"]=c.word;row["part"]=int(c.part);row["english"]=String::utf8(c.english.c_str());row["translated"]=String::utf8(c.translated.c_str());choices.push_back(row);}d["choices"]=choices;value["name"]=d;
        }
        for(const auto& row:v.rows){Dictionary entry;entry["draft_slot"]=int64_t(row.draftSlot);
            entry["entity_id"]=row.entityId;entry["position_id"]=row.positionId;entry["assignment_id"]=row.assignmentId;
            entry["unit_id"]=row.unitId;entry["nemesis_id"]=row.nemesisId;entry["priority"]=row.priority;
            entry["title"]=String::utf8(row.title.c_str());entry["squad_caption"]=String::utf8(row.squadCaption.c_str());entry["holder_caption"]=String::utf8(row.holderCaption.c_str());
            entry["can_appoint"]=row.canAppoint;entry["has_room_assessment"]=row.hasRoomAssessment;
            entry["demand_status"]=int(row.demandStatus);entry["mandate_status"]=int(row.mandateStatus);
            if(row.appearance)entry["appearance"]=management::itemRecipeDictionary(*row.appearance);
            if(row.help){const auto& h=*row.help;Dictionary help;help["description"]=String::utf8(h.description.c_str());
                const auto assessments=[](const auto& src){Array values;for(const auto& p:src){Dictionary part;part["actual"]=String::utf8(p.actual.c_str());part["required"]=String::utf8(p.required.c_str());part["color"]=int(p.color);values.push_back(part);}return values;};
                const auto obligations=[](const auto& src){Array values;for(const auto& p:src){Dictionary part;part["text"]=String::utf8(p.text.c_str());part["color"]=int(p.color);values.push_back(part);}return values;};
                help["rooms"]=assessments(h.rooms);help["furniture"]=assessments(h.furniture);help["demands"]=obligations(h.demands);help["mandates"]=obligations(h.mandates);
                if(h.accounting){const auto& a=*h.accounting;Dictionary value;value["setting"]=int(a.setting);value["level"]=int(a.level);value["title"]=String::utf8(a.title.c_str());value["examples"]=String::utf8(a.examples.c_str());value["attained"]=String::utf8(a.attained.c_str());value["progress"]=String::utf8(a.progress.c_str());help["accounting"]=value;}
                entry["help"]=help;
            }
            Array required,actual,furniture,owned;for(size_t i=0;i<4;++i){required.push_back(row.requiredRooms[i]);actual.push_back(row.actualRooms[i]);furniture.push_back(row.requiredFurniture[i]);owned.push_back(row.actualFurniture[i]);}
            entry["required_rooms"]=required;entry["actual_rooms"]=actual;entry["required_furniture"]=furniture;entry["actual_furniture"]=owned;rows.push_back(entry);
        }
        value["outcome"]=int(v.outcome);value["list_revision"]=int64_t(v.listRevision);value["total"]=int64_t(v.total);value["offset"]=int64_t(v.offset);value["rows"]=rows;result["nobles"]=value;
    }
    if(s.justice){const auto& v=*s.justice;Dictionary value;Array rows;
        value["outcome"]=int(v.outcome);value["tab"]=int(v.tab);value["list_revision"]=int64_t(v.listRevision);
        value["total"]=int64_t(v.total);value["offset"]=int64_t(v.offset);
        for(const auto& r:v.rows){Dictionary row;row["crime_id"]=r.crimeId;row["caption"]=String::utf8(r.caption.c_str());rows.push_back(row);}
        value["rows"]=rows;
        if(v.detail){const auto& d=*v.detail;Dictionary detail;Array witnesses;
            detail["crime_id"]=d.crimeId;detail["resolution"]=int(d.resolution);detail["revision"]=int64_t(d.revision);detail["caption"]=String::utf8(d.caption.c_str());
            detail["status"]=String::utf8(d.status.c_str());if(d.injuredParty)detail["injured_party"]=String::utf8(d.injuredParty->c_str());
            detail["total"]=int64_t(d.total);detail["offset"]=int64_t(d.offset);
            for(const auto& w:d.witnesses){Dictionary row;row["witness"]=String::utf8(w.witness.c_str());row["description"]=String::utf8(w.description.c_str());
                row["date"]=String::utf8(w.date.c_str());row["reported"]=String::utf8(w.reported.c_str());witnesses.push_back(row);}
            detail["witnesses"]=witnesses;value["detail"]=detail;
        }
        if(v.guard){const auto& g=*v.guard;Dictionary page;Array entries;page["caption"]=String::utf8(g.caption.c_str());page["color"]=g.color;
            for(const auto& r:g.rows){Dictionary row;row["unit_id"]=r.unitId;row["rank"]=r.rank;row["first_line"]=String::utf8(r.firstLine.c_str());row["second_line"]=String::utf8(r.secondLine.c_str());
                Dictionary color;Array primary,alternate;for(auto n:r.nameColor.color)primary.push_back(int(n));for(auto n:r.nameColor.alternate)alternate.push_back(int(n));color["color"]=primary;color["alternate"]=alternate;color["effect"]=int(r.nameColor.effect);row["name_color"]=color;
                if(r.sheetIcon)row["sheet_icon"]=management::itemRecipeDictionary(*r.sheetIcon);
                if(r.position)row["position"]=Vector3i(r.position->x,r.position->y,r.position->z);
                entries.push_back(row);}
            page["rows"]=entries;value["guard"]=page;
        }
        if(v.convicts){const auto& g=*v.convicts;Dictionary page;Array entries;
            for(const auto& r:g.rows){Dictionary row;row["unit_id"]=r.unitId;row["rank"]=r.rank;row["first_line"]=String::utf8(r.firstLine.c_str());row["second_line"]=String::utf8(r.secondLine.c_str());
                Dictionary color;Array primary,alternate;for(auto n:r.nameColor.color)primary.push_back(int(n));for(auto n:r.nameColor.alternate)alternate.push_back(int(n));color["color"]=primary;color["alternate"]=alternate;color["effect"]=int(r.nameColor.effect);row["name_color"]=color;
                if(r.sheetIcon)row["sheet_icon"]=management::itemRecipeDictionary(*r.sheetIcon);
                if(r.position)row["position"]=Vector3i(r.position->x,r.position->y,r.position->z);
                entries.push_back(row);}
            page["rows"]=entries;value["convicts"]=page;
        }
        if(v.graph){const auto& p=*v.graph;Dictionary page;Array actors,organizations,plots,nodes;
            page["kind"]=int(p.kind);page["actor_count"]=int64_t(p.actorCount);page["organization_count"]=int64_t(p.organizationCount);page["plot_count"]=int64_t(p.plotCount);page["node_count"]=int64_t(p.nodeCount);
            const auto ids=[](const auto& values){Array result;for(auto id:values)result.push_back(id);return result;};
            for(const auto& r:p.actors){Dictionary row;row["historical_figure"]=r.historicalFigure;row["identity"]=r.identity;row["name"]=String::utf8(r.name.c_str());row["principal_organization"]=r.principalOrganization;row["aliases"]=ids(r.aliases);row["organizations"]=ids(r.organizations);row["plots"]=ids(r.plots);Array lines;for(const auto& line:r.lines)lines.push_back(String::utf8(line.c_str()));row["lines"]=lines;actors.push_back(row);}
            for(const auto& r:p.organizations){Dictionary row;row["name"]=String::utf8(r.name.c_str());row["principal_actor"]=r.principalActor;row["first_node"]=int64_t(r.firstNode);row["node_count"]=int64_t(r.nodeCount);organizations.push_back(row);}
            for(const auto& r:p.plots){Dictionary row;row["agreement"]=r.agreement;row["master"]=r.master;row["organization"]=r.organization;row["name"]=String::utf8(r.name.c_str());plots.push_back(row);}
            for(const auto& r:p.nodes){Dictionary row;row["organization"]=int64_t(r.organization);row["actor"]=r.actor;row["parent"]=r.parent;row["sort"]=r.sort;row["tier"]=r.tier;row["label"]=String::utf8(r.label.c_str());row["name"]=String::utf8(r.name.c_str());row["status"]=String::utf8(r.status.c_str());row["foreground"]=int(r.foreground);row["background"]=int(r.background);row["bright"]=int(r.bright);nodes.push_back(row);}
            page["actors"]=actors;page["organizations"]=organizations;page["plots"]=plots;page["nodes"]=nodes;value["graph"]=page;
        }
        if(v.intelligence){const auto& p=*v.intelligence;Dictionary page;Array rows,lines;page["report_index"]=p.reportIndex;page["text_columns"]=int(p.textColumns);
            for(const auto& r:p.reports){Dictionary row;row["index"]=int64_t(r.index);row["title"]=String::utf8(r.title.c_str());row["officer"]=String::utf8(r.officer.c_str());row["viewed"]=r.viewed;rows.push_back(row);}
            for(const auto& line:p.lines)lines.push_back(String::utf8(line.c_str()));page["reports"]=rows;page["lines"]=lines;value["intelligence"]=page;
        }
        if(v.convictDetail){const auto& d=*v.convictDetail;Dictionary detail;Array sentence,crimes;
            detail["unit_id"]=d.unitId;detail["revision"]=int64_t(d.revision);detail["total"]=int64_t(d.total);detail["offset"]=int64_t(d.offset);
            for(const auto& line:d.sentence)sentence.push_back(String::utf8(line.c_str()));detail["sentence"]=sentence;if(d.officer)detail["officer"]=String::utf8(d.officer->c_str());
            for(const auto& c:d.crimes){Dictionary row;row["crime_id"]=c.crimeId;row["caption"]=String::utf8(c.caption.c_str());if(c.injuredParty)row["injured_party"]=String::utf8(c.injuredParty->c_str());crimes.push_back(row);}detail["crimes"]=crimes;value["convict_detail"]=detail;
        }
        if(v.candidates){const auto& c=*v.candidates;Dictionary page;Array candidates;
            page["interrogate"]=c.interrogate;page["crime_id"]=c.crimeId;page["revision"]=int64_t(c.revision);page["total"]=int64_t(c.total);page["offset"]=int64_t(c.offset);
            for(const auto& r:c.rows){Dictionary row;row["unit_id"]=r.unitId;row["rank"]=r.rank;
                row["interrogation_pending"]=r.interrogationPending;row["counterintelligence"]=r.counterintelligence;
                const auto& d=r.display;Dictionary display,color;Array primary,alternate;
                display["columns"]=int(d.columns);display["name"]=String::utf8(d.name.c_str());
                display["witness_count"]=int64_t(d.witnessCount);display["witness_label"]=String::utf8(d.witnessLabel.c_str());
                display["witness_color"]=int(d.witnessColor);display["deceased"]=String::utf8(d.deceased.c_str());
                for(auto v:d.nameColor.color)primary.push_back(int(v));for(auto v:d.nameColor.alternate)alternate.push_back(int(v));
                color["color"]=primary;color["alternate"]=alternate;color["effect"]=int(d.nameColor.effect);
                display["name_color"]=color;row["display"]=display;
                if(r.sheetIcon)row["sheet_icon"]=management::itemRecipeDictionary(*r.sheetIcon);candidates.push_back(row);}
            page["rows"]=candidates;value["candidates"]=page;
        }
        result["justice"]=value;
    }
    if(s.objects){const auto& v=*s.objects;Dictionary value;Array rows;
        value["outcome"]=int(v.outcome);value["tab"]=int(v.tab);value["list_revision"]=int64_t(v.listRevision);
        value["total"]=int64_t(v.total);value["offset"]=int64_t(v.offset);
        for(const auto& r:v.rows){Dictionary d;d["artifact_id"]=r.artifactId;d["item_id"]=r.itemId;d["item_type"]=int(r.itemType);
            d["native_name"]=String::utf8(r.nativeName.c_str());d["translated_name"]=String::utf8(r.translatedName.c_str());d["ownership"]=String::utf8(r.ownership.c_str());
            if(r.position)d["position"]=Vector3i(r.position->x,r.position->y,r.position->z);
            if(r.appearance)d["appearance"]=management::itemAppearanceDictionary(*r.appearance);rows.push_back(d);}
        if(v.destination){const auto& r=*v.destination;Dictionary d;d["artifact_id"]=r.artifactId;d["item_id"]=r.itemId;
            if(r.position)d["position"]=Vector3i(r.position->x,r.position->y,r.position->z);value["destination"]=d;}
        value["rows"]=rows;result["objects"]=value;
    }
    if(s.places){const auto& v=*s.places;Dictionary value;Array rows;
        value["outcome"]=int(v.outcome);value["tab"]=int(v.tab);value["list_revision"]=int64_t(v.listRevision);
        value["total"]=int64_t(v.total);value["offset"]=int64_t(v.offset);
        for(const auto& r:v.rows){Dictionary d;d["building_id"]=r.buildingId;
            if(r.position)d["position"]=Vector3i(r.position->x,r.position->y,r.position->z);
            d["name"]=String::utf8(r.name.c_str());d["subtitle"]=String::utf8(r.subtitle.c_str());d["job_caption"]=String::utf8(r.jobCaption.c_str());
            d["status_caption"]=String::utf8(r.statusCaption.c_str());d["secondary_status"]=String::utf8(r.secondaryStatus.c_str());
            d["status_overlay"]=String::utf8(r.statusOverlay.c_str());d["operator_caption"]=String::utf8(r.operatorCaption.c_str());
            d["subtitle_location_id"]=r.subtitleLocationId;d["additional_jobs"]=r.additionalJobs;d["siege_action"]=int(r.siegeAction);
            if(r.appearance)d["appearance"]=management::itemRecipeDictionary(*r.appearance);rows.push_back(d);
        }
        value["building_id"]=v.buildingId;value["siege_action"]=int(v.siegeAction);value["rows"]=rows;result["places"]=value;
    }
    if(s.tasks){
        const auto& v=*s.tasks;Dictionary value;Array rows;
        value["outcome"]=int(v.outcome);value["list_revision"]=int64_t(v.listRevision);value["total"]=int64_t(v.total);value["offset"]=int64_t(v.offset);value["job_id"]=v.jobId;
        for(const auto& r:v.rows){Dictionary d;
            d["job_id"]=r.jobId;d["worker_id"]=r.workerId;d["building_id"]=r.buildingId;d["revision"]=int64_t(r.revision);
            d["caption"]=String::utf8(r.caption.c_str());d["worker_name"]=String::utf8(r.workerName.c_str());d["building_caption"]=String::utf8(r.buildingCaption.c_str());
            if(r.workerPosition)d["worker_position"]=Vector3i(r.workerPosition->x,r.workerPosition->y,r.workerPosition->z);
            if(r.buildingPosition)d["building_position"]=Vector3i(r.buildingPosition->x,r.buildingPosition->y,r.buildingPosition->z);
            if(r.workerColor){Dictionary c;Array base,alternate;for(auto n:r.workerColor->color)base.push_back(int(n));for(auto n:r.workerColor->alternate)alternate.push_back(int(n));c["color"]=base;c["alternate"]=alternate;c["effect"]=int(r.workerColor->effect);d["worker_color"]=c;}
            d["can_view_job"]=r.canViewJob;d["can_repeat"]=r.canRepeat;d["can_remove_worker"]=r.canRemoveWorker;d["can_suspend"]=r.canSuspend;d["can_cancel"]=r.canCancel;d["repeating"]=r.repeating;d["suspended"]=r.suspended;
            if(r.workerAppearance)d["worker_appearance"]=management::itemRecipeDictionary(*r.workerAppearance);
            if(r.buildingAppearance)d["building_appearance"]=management::itemRecipeDictionary(*r.buildingAppearance);
            rows.push_back(d);
        }
        value["rows"]=rows;result["tasks"]=value;if(v.outcome==wm::TasksOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.depotCommit){const auto& v=*s.depotCommit;Dictionary value;value["depot_id"]=v.depotId;value["expected_revision"]=int64_t(v.expectedRevision);value["observed_revision"]=int64_t(v.observedRevision);value["outcome"]=int(v.outcome);result["depot_commit"]=value;if(v.outcome==wm::DepotGoodsCommitOutcome::Unknown)result["outcome"]="unknown";}
    if(s.tradeCatalog){const auto& v=*s.tradeCatalog;Dictionary value;Array choices;
        value["depot_id"]=v.depotId;value["title"]=String::utf8(v.title.c_str());value["from_text"]=String::utf8(v.from.c_str());
        for(const auto& row:v.choices){Dictionary item;item["token"]=int64_t(row.token);item["entity_id"]=row.entityId;item["race"]=String::utf8(row.race.c_str());item["name"]=String::utf8(row.name.c_str());choices.append(item);}
        value["choices"]=choices;result["trade_catalog"]=value;
    }
    if(s.tradeDraft){const auto& v=*s.tradeDraft;Dictionary value;value["outcome"]=int(v.outcome);value["session"]=int64_t(v.session);value["revision"]=int64_t(v.revision);
        if(v.page){const auto& p=*v.page;Dictionary page;page["side"]=p.side;page["offset"]=p.offset;page["total"]=p.total;page["query"]=String::utf8(p.query.c_str());if(p.side==2){Array heading;for(const auto& line:p.heading)heading.push_back(String::utf8(line.c_str()));page["heading"]=heading;page["dismiss"]=String::utf8(p.dismiss.c_str());}Array rows;
            for(const auto& r:p.rows){Dictionary row;row["group"]=r.group;row["expanded"]=r.expanded;row["id"]=r.id;row["parent"]=r.parent;row["type"]=r.type;row["subtype"]=r.subtype;row["amount"]=r.amount;row["flags"]=r.flags;row["caption"]=String::utf8(r.caption.c_str());row["value"]=r.value;row["appraisal"]=r.appraisal;row["value_caption"]=String::utf8(r.valueCaption.c_str());row["weight_caption"]=String::utf8(r.weightCaption.c_str());row["disposition"]=int(r.disposition);row["contained_count"]=r.containedCount;row["expandable"]=r.expandable;row["contents_caption"]=String::utf8(r.contentsCaption.c_str());rows.push_back(row);}page["rows"]=rows;value["page"]=page;}
        result["trade_draft"]=value;if(v.outcome==wm::TradeSessionOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.tradeSession){const auto& v=*s.tradeSession;Dictionary value;value["outcome"]=int(v.outcome);value["session"]=int64_t(v.session);value["revision"]=int64_t(v.revision);
        if(v.entry){const auto& e=*v.entry;Dictionary entry;entry["entity_id"]=e.entityId;entry["fortress_trader"]=e.fortressTrader;entry["merchant_trader"]=e.merchantTrader;entry["dialogue"]=e.dialogue;entry["unloading"]=e.unloading;entry["has_speaker"]=e.hasSpeaker;entry["title"]=String::utf8(e.title.c_str());entry["speaker"]=String::utf8(e.speaker.c_str());entry["fortress"]=String::utf8(e.fortress.c_str());entry["place"]=String::utf8(e.place.c_str());value["entry"]=entry;}
        if(v.footer){const auto& f=*v.footer;Dictionary footer;footer["merchant_value"]=String::utf8(f.merchantValue.c_str());footer["fortress_value"]=String::utf8(f.fortressValue.c_str());footer["profit"]=String::utf8(f.profit.c_str());footer["profit_color"]=f.profitColor;footer["capacity"]=String::utf8(f.capacity.c_str());footer["capacity_color"]=f.capacityColor;value["footer"]=footer;}
        if(v.header){const auto& h=*v.header;Dictionary header;header["speaker"]=h.speaker;header["columns"]=h.columns;header["name"]=String::utf8(h.name.c_str());header["mood"]=String::utf8(h.mood.c_str());header["mood_color"]=h.moodColor;header["status_color"]=h.statusColor;Array lines,status;
          for(const auto& line:h.lines)lines.push_back(String::utf8(line.c_str()));for(const auto& line:h.status)status.push_back(String::utf8(line.c_str()));header["lines"]=lines;header["status"]=status;
          if(h.nameColor){const auto& c=*h.nameColor;Dictionary color;Array primary,alternate;for(auto v:c.color)primary.push_back(v);for(auto v:c.alternate)alternate.push_back(v);color["color"]=primary;color["alternate"]=alternate;color["effect"]=c.effect;header["name_color"]=color;}
          if(h.appearance)header["appearance"]=management::itemRecipeDictionary(*h.appearance);value["header"]=header;}
        if(!v.actions.empty()){Array actions;for(const auto& a:v.actions){Dictionary row;row["kind"]=a.kind;row["caption"]=String::utf8(a.caption.c_str());row["enabled"]=a.enabled;actions.push_back(row);}value["actions"]=actions;}
        if(v.conversation){const auto& c=*v.conversation;Dictionary conversation;conversation["dialogue"]=c.dialogue;conversation["counter_offer"]=c.counterOffer;Array ids,lines;for(auto id:c.requestedItems)ids.push_back(id);for(const auto& line:c.announcement)lines.push_back(String::utf8(line.c_str()));conversation["requested_items"]=ids;conversation["announcement"]=lines;value["conversation"]=conversation;}
        result["trade_session"]=value;if(v.outcome==wm::TradeSessionOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.depotGoods){const auto& v=*s.depotGoods;Dictionary value;Array categories,groups,items;
        for(const auto& row:v.categories){Dictionary d;d["type"]=row.type;d["caption"]=String::utf8(row.caption.c_str());categories.append(d);}
        for(const auto& row:v.groups){Dictionary d;d["subtype"]=row.subtype;d["subcat1"]=row.subcat1;d["subcat2"]=row.subcat2;d["amount"]=row.amount;d["caption"]=String::utf8(row.caption.c_str());d["matches"]=row.matches;d["expanded"]=row.expanded;d["flags"]=row.flags;Array ids;for(auto id:row.itemIds)ids.append(id);d["item_ids"]=ids;Array counts;for(auto count:row.containerCounts)counts.append(count);d["container_counts"]=counts;groups.append(d);}
        for(const auto& row:v.items){Dictionary d;d["id"]=row.id;d["caption"]=String::utf8(row.caption.c_str());d["distance"]=row.distance;d["value"]=row.value;d["tag"]=row.tag;d["prohibited"]=row.prohibited;d["value_caption"]=String::utf8(row.valueCaption.c_str());items.append(d);}
        value["depot_id"]=v.depotId;value["revision"]=int64_t(v.revision);value["category"]=v.category;value["categories"]=categories;value["groups"]=groups;value["items"]=items;value["appraisal"]=v.appraisal;if(v.container){const auto& page=*v.container;Dictionary data;Array rows;for(const auto& row:page.items){Dictionary d;d["id"]=row.id;d["type"]=row.type;d["contained_count"]=row.containedCount;d["value"]=row.value;d["prohibited"]=row.prohibited;d["caption"]=String::utf8(row.caption.c_str());d["value_caption"]=String::utf8(row.valueCaption.c_str());rows.append(d);}data["parent_id"]=page.parentId;data["offset"]=page.offset;data["total"]=page.total;data["items"]=rows;value["container"]=data;}result["depot_goods"]=value;
    }
    if(s.stocksMenu) {
        const auto& v=*s.stocksMenu;Dictionary value;Array categories,groups,items;
        for(const auto& row:v.categories){Dictionary d;d["type"]=row.type;d["caption"]=String::utf8(row.caption.c_str());d["stored"]=String::utf8(row.stored.c_str());d["unavailable"]=String::utf8(row.unavailable.c_str());d["matches"]=row.matches;categories.push_back(d);}
        for(const auto& row:v.groups){Dictionary d;d["type"]=row.key.type;d["subtype"]=row.key.subtype;d["subcat1"]=row.key.subcat1;d["subcat2"]=row.key.subcat2;d["amount"]=row.amount;d["caption"]=String::utf8(row.caption.c_str());d["matches"]=row.matches;d["expanded"]=row.expanded;d["flags"]=int(row.flags);d["revision"]=int64_t(row.revision);Array ids;for(auto id:row.itemIds)ids.push_back(id);d["item_ids"]=ids;groups.push_back(d);}
        for(const auto& row:v.items){Dictionary d;d["id"]=row.id;d["type"]=row.type;d["caption"]=String::utf8(row.caption.c_str());d["flags"]=int64_t(row.flags);d["can_dump"]=row.canDump;d["can_melt"]=row.canMelt;d["material_token"]=String::utf8(row.materialToken.c_str());d["subtype_raw"]=String::utf8(row.subtypeRaw.c_str());if(row.appearance)d["appearance"]=management::itemAppearanceDictionary(*row.appearance);
        items.push_back(d);}
        value["outcome"]=int(v.outcome);value["category"]=v.category;value["categories"]=categories;value["groups"]=groups;value["items"]=items;result["stocks_menu"]=value;
        if(v.outcome==wm::StocksMenuOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.display) {
        const auto& v=*s.display;Dictionary value;Array categories,groups,items;
        for(const auto& row:v.categories){Dictionary d;d["type"]=row.type;d["caption"]=String::utf8(row.caption.c_str());d["stored"]=String::utf8(row.stored.c_str());d["unavailable"]=String::utf8(row.unavailable.c_str());d["matches"]=row.matches;categories.push_back(d);}
        for(const auto& row:v.groups){Dictionary d;d["type"]=row.key.type;d["subtype"]=row.key.subtype;d["subcat1"]=row.key.subcat1;d["subcat2"]=row.key.subcat2;d["amount"]=row.amount;d["caption"]=String::utf8(row.caption.c_str());d["matches"]=row.matches;d["expanded"]=row.expanded;d["flags"]=int(row.flags);d["revision"]=int64_t(row.revision);Array ids;for(auto id:row.itemIds)ids.push_back(id);d["item_ids"]=ids;groups.push_back(d);}
        for(const auto& row:v.items){Dictionary d;d["id"]=row.id;d["type"]=row.type;d["caption"]=String::utf8(row.caption.c_str());d["flags"]=int64_t(row.flags);d["can_dump"]=row.canDump;d["can_melt"]=row.canMelt;d["material_token"]=String::utf8(row.materialToken.c_str());d["subtype_raw"]=String::utf8(row.subtypeRaw.c_str());if(row.appearance)d["appearance"]=management::itemAppearanceDictionary(*row.appearance);
        items.push_back(d);}
        value["building_id"]=v.buildingId;value["revision"]=int64_t(v.revision);value["inventory_revision"]=int64_t(v.inventoryRevision);value["removing"]=v.removing;
        Array body;for(const auto& row:v.body){Dictionary d;d["id"]=row.id;d["resolved"]=row.resolved;d["on_display"]=row.onDisplay;d["name"]=String::utf8(row.name.c_str());d["status"]=String::utf8(row.status.c_str());d["status_color"]=row.statusColor;body.append(d);}value["body"]=body;
        value["outcome"]=int(v.outcome);value["category"]=v.category;value["categories"]=categories;value["groups"]=groups;value["items"]=items;result["display"]=value;
        if(v.outcome==wm::DisplayOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.stoneUse) {
        const auto& v=*s.stoneUse;Dictionary value;Array rows,flags;
        for(const auto& row:v.rows){Dictionary d;d["category"]=row.category;d["index"]=row.index;d["restricted"]=row.restricted;
            d["name"]=String::utf8(row.name.c_str());d["uses"]=String::utf8(row.uses.c_str());d["magma_safe"]=row.magmaSafe;d["material_token"]=String::utf8(row.materialToken.c_str());rows.push_back(d);}
        for(auto flag:v.restrictions)flags.push_back(int(flag));
        value["outcome"]=int(v.outcome);value["rows"]=rows;value["restrictions"]=flags;result["stone_use"]=value;
        if(v.outcome==wm::StoneUseOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.kitchenMenu) {
        const auto& v=*s.kitchenMenu;Dictionary value;Array rows,exclusions;
        const auto key=[](const wm::KitchenFoodKey& k){Dictionary d;d["item_type"]=k.itemType;d["item_subtype"]=k.itemSubtype;d["mat_type"]=k.matType;d["mat_index"]=k.matIndex;return d;};
        for(const auto& row:v.rows){Dictionary d,receipt;receipt["key"]=key(row.receipt.key);receipt["count"]=row.receipt.count;receipt["capabilities"]=int(row.receipt.capabilities);
            d["receipt"]=receipt;d["name"]=String::utf8(row.name.c_str());d["count_caption"]=String::utf8(row.countCaption.c_str());d["estimated"]=row.estimated;d["excluded"]=int(row.excluded);d["material_token"]=String::utf8(row.materialToken.c_str());rows.push_back(d);}
        for(const auto& row:v.exclusions){Dictionary d;d["key"]=key(row.key);d["flags"]=int(row.flags);exclusions.push_back(d);}
        value["outcome"]=int(v.outcome);value["rows"]=rows;value["exclusions"]=exclusions;result["kitchen_menu"]=value;
        if(v.outcome==wm::KitchenMenuOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.chores) {
        const auto& v=*s.chores;Dictionary value;value["outcome"]=int(v.outcome);Array children,labors;
        if(v.snapshot){Dictionary snap;PackedInt32Array ids,exempted;Array settings;
            snap["enabled"]=v.snapshot->enabled;
            for(int32_t id:v.snapshot->children)ids.push_back(id);
            for(int32_t id:v.snapshot->exempted)exempted.push_back(id);
            for(const auto& row:v.snapshot->labors){Dictionary entry;entry["id"]=row.id;entry["enabled"]=row.enabled;settings.push_back(entry);}
            snap["children"]=ids;snap["exempted"]=exempted;snap["labors"]=settings;value["snapshot"]=snap;}
        for(const auto& row:v.children){Dictionary entry;entry["id"]=row.id;entry["caption"]=String::utf8(row.caption.c_str());children.push_back(entry);}
        for(const auto& row:v.labors){Dictionary entry;entry["id"]=row.id;entry["caption"]=String::utf8(row.caption.c_str());labors.push_back(entry);}
        value["children"]=children;value["labors"]=labors;result["chores"]=value;
        if(v.outcome==wm::ChoresOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.hunterAmmunition) {
        const auto& v=*s.hunterAmmunition;Dictionary value;Array specs,rules,types,materials;
        value["outcome"]=int(v.outcome);value["item_type"]=v.itemType;value["item_subtype"]=v.itemSubtype;
        for(const auto& row:v.specs){Dictionary item;PackedInt32Array assigned;
            item["item_type"]=row.itemType;item["item_subtype"]=row.itemSubtype;item["material_class"]=row.materialClass;
            item["mattype"]=row.matType;item["matindex"]=row.matIndex;item["amount"]=row.amount;item["flags"]=int64_t(row.flags);
            for(auto id:row.assigned)assigned.push_back(id);item["assigned"]=assigned;specs.push_back(item);}
        for(const auto& row:v.rules){Dictionary item;Array stacks;item["caption"]=String::utf8(row.caption.c_str());item["quantity"]=row.quantity;
            for(const auto& entry:row.items){Dictionary stack,appearance;const auto& a=entry.appearance;
                appearance["material_token"]=String::utf8(a.materialToken.c_str());appearance["subtype_raw"]=String::utf8(a.subtypeRaw.c_str());appearance["color_token"]=String::utf8(a.colorToken.c_str());appearance["stack"]=a.stack;appearance["flags"]=int(a.flags);
                stack["id"]=entry.id;stack["caption"]=String::utf8(entry.caption.c_str());stack["quantity"]=entry.quantity;stack["appearance"]=appearance;stacks.push_back(stack);}
            item["items"]=stacks;rules.push_back(item);}
        for(const auto& row:v.types){Dictionary item;item["item_type"]=row.itemType;item["item_subtype"]=row.itemSubtype;item["foreign"]=row.foreign;item["caption"]=String::utf8(row.caption.c_str());types.push_back(item);}
        for(const auto& row:v.materials){Dictionary item;item["material_class"]=row.materialClass;item["mattype"]=row.matType;item["matindex"]=row.matIndex;item["caption"]=String::utf8(row.caption.c_str());materials.push_back(item);}
        value["specs"]=specs;value["rules"]=rules;value["types"]=types;value["materials"]=materials;result["hunter_ammunition"]=value;
        if(v.outcome==wm::HunterAmmunitionOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.standingOrders) {
        const auto& v=*s.standingOrders;Dictionary value;Array rows;
        value["category"]=v.category;value["outcome"]=int(v.outcome);
        for(const auto& row:v.settings){Dictionary item;item["id"]=row.id;item["value"]=row.value;item["visible"]=row.visible;item["editable"]=row.editable;rows.push_back(item);}
        value["settings"]=rows;result["standing_orders"]=value;
        if(v.outcome==wm::StandingOrdersOutcome::Unknown)result["outcome"]="unknown";
    }
    if(s.workDetailSettings) {
        const auto& v=*s.workDetailSettings;Dictionary value;Array catalog;PackedInt32Array labors;
        value["detail_index"]=v.detailIndex;value["revision"]=int64_t(v.revision);value["editable"]=v.editable;value["no_modify"]=v.noModify;
        for(auto id:v.labors)labors.push_back(id);
        for(const auto& entry:v.catalog){Dictionary row;row["id"]=entry.id;row["caption"]=String::utf8(entry.caption.c_str());catalog.push_back(row);}
        value["labors"]=labors;value["catalog"]=catalog;result["work_detail_settings"]=value;
    }
    if(s.residentsRows) {
        Dictionary value;Array rows;
        for(const auto& v:s.residentsRows->rows) {
            Dictionary row,color,activity;Array primary,alternate;
            if(v.workDetailSkills) {
                Array skills;for(const auto& skill:*v.workDetailSkills){Dictionary value;value["skill"]=skill.skill;value["rating"]=skill.rating;value["caption"]=String::utf8(skill.caption.c_str());skills.push_back(value);}
                row["skills"]=skills;row["member"]=bool(v.detailMember);
            }
            row["id"]=v.id;row["combined"]=String::utf8(v.combined.c_str());row["name"]=String::utf8(v.name.c_str());
            row["profession"]=String::utf8(v.profession.c_str());row["first_line"]=String::utf8(v.firstLine.c_str());
            row["second_line"]=String::utf8(v.secondLine.c_str());
            if(v.assignments) {
                Array entries;
                for(const auto& e:*v.assignments) {Dictionary entry;entry["kind"]=int(e.kind);entry["id"]=e.id;entry["type"]=e.type;entry["subtype"]=e.subtype;entry["custom"]=e.custom;entry["name"]=String::utf8(e.name.c_str());entry["custom_code"]=String::utf8(e.customCode.c_str());entries.push_back(entry);}
                row["assignments"]=entries;
            }
            if(v.specialization) {Dictionary state;state["only_assigned"]=v.specialization->onlyAssigned;state["revision"]=int64_t(v.specialization->revision);row["specialization"]=state;}
            if(v.happiness>=0)row["happiness"]=int(v.happiness);
            if(v.jobTarget){Dictionary target;target["job_id"]=v.jobTarget->jobId;target["building_id"]=v.jobTarget->buildingId;row["job_target"]=target;}
            if(v.activityTarget){Dictionary target;target["activity_id"]=v.activityTarget->activityId;target["event_id"]=v.activityTarget->eventId;row["activity_target"]=target;}
            if(v.position)row["position"]=Vector3i(v.position->x,v.position->y,v.position->z);
            for(auto c:v.nameColor.color)primary.push_back(int(c));
            for(auto c:v.nameColor.alternate)alternate.push_back(int(c));
            color["color"]=primary;color["alternate"]=alternate;color["effect"]=int(v.nameColor.effect);row["name_color"]=color;
            activity["caption"]=String::utf8(v.activity.c_str());activity["fg"]=int(v.activityForeground);
            activity["bg"]=int(v.activityBackground);activity["bright"]=v.activityBright;row["activity"]=activity;
            if(v.sheetIcon) {
                Dictionary icon;Array pages,palettes,layers;
                for(const auto& name:v.sheetIcon->tilePages)pages.push_back(String::utf8(name.c_str()));
                for(const auto& name:v.sheetIcon->palettes)palettes.push_back(String::utf8(name.c_str()));
                for(const auto& l:v.sheetIcon->layers) {
                    Array layer;
                    for(int n:{int(l.page),int(l.tileX),int(l.tileY),int(l.cellsX),int(l.cellsY),int(l.palette),int(l.paletteRow),int(l.paletteKeyRow),int(l.offsetX),int(l.offsetY)})layer.push_back(n);
                    layers.push_back(layer);
                }
                icon["tile_pages"]=pages;icon["palettes"]=palettes;icon["layers"]=layers;row["sheet_icon"]=icon;
            }
            rows.push_back(row);
        }
        value["rows"]=rows;result["residents_rows"]=value;
    }
    if(s.creatureAnimal) {
        const auto& w=*s.creatureAnimal;Dictionary value;
        value["unit_id"]=w.unitId;value["animal_id"]=w.animalId;value["outcome"]=int(w.outcome);value["assigned"]=w.assigned;
        result["creature_animal"]=value;
    }
    if(s.creatureKnowledge) {
        const auto& k=*s.creatureKnowledge;Dictionary value;
        value["unit_id"]=k.unitId;value["kind"]=k.kind;value["id"]=k.id;
        value["outcome"]=int(k.outcome);value["text"]=String::utf8(k.text.c_str());
        result["creature_knowledge"]=value;
    }
    if(s.creaturePosition) {
        const auto& p=*s.creaturePosition;Dictionary value;
        value["unit_id"]=p.unitId;value["position"]=Vector3i(p.position.x,p.position.y,p.position.z);
        result["creature_position"]=value;
    }
    if(s.creatureHeader) {
        const auto& h=*s.creatureHeader;Dictionary header;
        header["outcome"]=int(h.outcome);header["mutated"]=h.mutated;
        if(h.snapshot) {
            const auto& v=*h.snapshot;Dictionary snapshot;
            snapshot["unit_id"]=v.unitId;snapshot["historical_figure_id"]=v.historicalFigureId;
            snapshot["has_figure"]=v.hasFigure;snapshot["revision"]=v.revision;
            snapshot["nickname"]=String::utf8(v.nickname.c_str());snapshot["profession"]=String::utf8(v.profession.c_str());
            snapshot["figure_nickname"]=String::utf8(v.figureNickname.c_str());header["snapshot"]=snapshot;
        }
        result["creature_header"]=header;
    }
    management::writeWorkOrder(result, s.workOrder);
    management::writeCitizen(result, s.citizen);
    management::writeAgreement(result, s.agreement);
    management::writeTrade(result, s.trade);
    management::writeReport(result, s.report);
    management::writeSelection(result,s.selection);
    if(s.selectionArt){const auto& a=*s.selectionArt;Dictionary value;value["receipt"]=int64_t(a.receipt);value["revision"]=int64_t(a.revision);value["applied"]=a.applied;if(a.art)value["art"]=management::writeArtState(*a.art);result["selection_art"]=value;}
    if(s.worldHover) {
        const auto& t=*s.worldHover;Dictionary description;
        description["tile"]=Vector3i(t.x,t.y,t.z);
        Array entries;
        for(const auto& e:t.entries) {
            Dictionary row;row["text"]=String::utf8(e.text.c_str());row["foreground"]=e.foreground;
            row["background"]=e.background;row["bright"]=e.bright;row["kind"]=e.kind;row["object_id"]=e.objectId;
            entries.push_back(row);
        }
        description["entries"]=entries;
        result["world_hover"]=description;
    }
    return result;
}

namespace {
bool validateHover(const Dictionary& data,String& error) {
    if(!data.has("origin") || data["origin"].get_type()!=Variant::VECTOR3I || data.size()!=2) {
        error="World hover requires only action and origin";return false;
    }
    const Vector3i tile=data["origin"];
    if(tile.x<0 || tile.y<0 || tile.z<0 || tile.x>32767 || tile.y>32767 || tile.z>32767) {
        error="Invalid world hover tile";return false;
    }
    return true;
}
bool readHover(const Dictionary& data,wm::ManagementRequest& request,String&) {
    const Vector3i tile=data["origin"];
    request.action=wm::ManagementAction::WorldHover;
    request.x=tile.x;request.y=tile.y;request.z=tile.z;return true;
}
bool validateCreatureWorkshop(const Dictionary& data,String& error) {
    if(data.size()!=4 || !data.has("unit_id") || !data.has("building_id") || !data.has("expected_revision") ||
       data["unit_id"].get_type()!=Variant::INT || data["building_id"].get_type()!=Variant::INT || data["expected_revision"].get_type()!=Variant::INT) {
        error="Invalid creature workshop fields";return false;
    }
    const int64_t unit=data["unit_id"],building=data["building_id"],revision=data["expected_revision"];
    if(unit<0 || unit>INT32_MAX || building<0 || building>INT32_MAX || revision<=0) {
        error="Invalid creature workshop identity or revision";return false;
    }
    return true;
}
bool readCreatureWorkshop(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::CreatureWorkshopRemove;
    request.creatureWorkshop={int32_t(int64_t(data["unit_id"])),int32_t(int64_t(data["building_id"])),uint64_t(int64_t(data["expected_revision"]))};return true;
}
bool validateCreatureLocation(const Dictionary& data,String& error) {
    if(data.size()!=4 || !data.has("unit_id") || !data.has("occupation_id") || !data.has("expected_revision") ||
       data["unit_id"].get_type()!=Variant::INT || data["occupation_id"].get_type()!=Variant::INT || data["expected_revision"].get_type()!=Variant::INT) {
        error="Invalid creature location fields";return false;
    }
    const int64_t unit=data["unit_id"],occupation=data["occupation_id"],revision=data["expected_revision"];
    if(unit<0 || unit>INT32_MAX || occupation<0 || occupation>INT32_MAX || revision<=0) {
        error="Invalid creature location identity or revision";return false;
    }
    return true;
}
bool readCreatureLocation(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::CreatureLocationRemove;
    request.creatureLocation={int32_t(int64_t(data["unit_id"])),int32_t(int64_t(data["occupation_id"])),uint64_t(int64_t(data["expected_revision"]))};return true;
}
bool validateJobSettings(const Dictionary& data,String& error) {
    if(data.has("art")) {
        if(data.size()!=7 || data["art"].get_type()!=Variant::DICTIONARY){error="Invalid job draft fields";return false;}
        for(const char* key:{"job_id","building_id","unit_id","option","expected_revision"})
            if(!data.has(key) || data[key].get_type()!=Variant::INT){error="Invalid job draft authority";return false;}
        const int64_t job=data["job_id"],building=data["building_id"],unit=data["unit_id"],option=data["option"];
        if(job<0 || job>INT32_MAX || building<0 || building>INT32_MAX || unit < -1 || unit>INT32_MAX || option<0 || option>64 || int64_t(data["expected_revision"])<=0){error="Invalid job draft bounds";return false;}
        const Dictionary art=data["art"];
        for(const char* key:{"page","subject","expected_list_revision","cursor","hovered","preview_columns"})
            if(art.has(key) && art[key].get_type()!=Variant::INT){error="Invalid draft field type";return false;}
        if(!art.has("draft") || (art.has("query") && art["query"].get_type()!=Variant::STRING)){error="Invalid draft payload";return false;}
        wm::WorkOrderArtRequest value;
        if(!management::readArtRequest(art,value)){error="Invalid draft payload bounds";return false;}
        return true;
    }
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::JobSettingsApply)) {
        const bool art=data.has("art_page");
        if(data.size()!=(art?10:8)){error="Invalid job edit fields";return false;}
        for(const char* key:{"job_id","building_id","unit_id","option","expected_revision","expected_choices_revision","choice"})
            if(!data.has(key) || data[key].get_type()!=Variant::INT){error="Invalid job edit fields";return false;}
        const int64_t job=data["job_id"],building=data["building_id"],unit=data["unit_id"],option=data["option"],choice=data["choice"];
        if(job<0 || job>INT32_MAX || building<0 || building>INT32_MAX || unit < -1 || unit>INT32_MAX || option<0 || option>64 || choice < -1 || choice>INT32_MAX ||
           int64_t(data["expected_revision"])<=0 || int64_t(data["expected_choices_revision"])<0){error="Invalid job edit bounds";return false;}
        const int64_t receipt=data["expected_choices_revision"];
        if(!art){if(choice<0 || choice>=16384 || receipt<=0){error="Invalid ordinary job choice";return false;}}
        else {
            if(data["art_page"].get_type()!=Variant::INT || !data.has("query") || data["query"].get_type()!=Variant::STRING){error="Invalid artwork edit fields";return false;}
            const int64_t page=data["art_page"];const String query=data["query"];const auto bytes=query.utf8();
            if(bytes.length()>128 || std::string(bytes.get_data(),bytes.length()).find('\0')!=std::string::npos ||
               (page==-1 || page==0 ? (choice!=-1 || bytes.length()!=0 || (page==-1 ? receipt<=0 : receipt!=0)) :
                ((page!=1 && page!=2 && page!=3 && page!=5) || receipt<=0 || choice<0 || (page==5 && choice>=262144)))){error="Invalid artwork edit bounds";return false;}
        }
        return true;
    }
    const bool art=data.has("art_page");
    if(data.size()!=(art?11:7)){error="Invalid job settings fields";return false;}
    for(const char* key:{"job_id","building_id","unit_id","option","cursor"})
        if(!data.has(key) || data[key].get_type()!=Variant::INT){error="Invalid job settings fields";return false;}
    const int64_t job=data["job_id"],building=data["building_id"],unit=data["unit_id"],option=data["option"],cursor=data["cursor"];
    if(job<0 || job>INT32_MAX || building<0 || building>INT32_MAX || unit < -1 || unit>INT32_MAX || option < -1 || option>64 || cursor<0 || cursor>(art?262144:16384) ||
       !data.has("query") || data["query"].get_type()!=Variant::STRING){error="Invalid job settings identity or bounds";return false;}
    const String query=data["query"];const auto bytes=query.utf8();
    if(bytes.length()>128 || std::string(bytes.get_data(),bytes.length()).find('\0')!=std::string::npos){error="Invalid job settings query";return false;}
    if(art) {
        for(const char* key:{"art_page","expected_list_revision","hovered","preview_columns"})if(!data.has(key) || data[key].get_type()!=Variant::INT){error="Invalid job artwork fields";return false;}
        const int64_t page=data["art_page"],revision=data["expected_list_revision"],hovered=data["hovered"],columns=data["preview_columns"];
        if(option<0 || (page!=-1 && page!=1 && page!=2 && page!=3 && page!=5) || revision<0 || hovered < -1 || hovered>INT32_MAX || columns<0 || columns>1024 ||
           (hovered>=0 ? (!revision || !columns) : columns!=0) || (page==-1 && (cursor || bytes.length() || revision || hovered!=-1))){error="Invalid job artwork bounds";return false;}
    }
    return true;
}
bool readJobSettings(const Dictionary& data,wm::ManagementRequest& request,String&) {
    if(data.has("art")) {
        wm::WorkOrderArtRequest art;if(!management::readArtRequest(Dictionary(data["art"]),art))return false;
        request.action=wm::ManagementAction(int64_t(data["action"]));
        if(request.action==wm::ManagementAction::JobSettingsApply) {
            auto& q=request.jobSettingsEdit;q.jobId=int32_t(int64_t(data["job_id"]));q.buildingId=int32_t(int64_t(data["building_id"]));q.unitId=int32_t(int64_t(data["unit_id"]));q.option=int16_t(int64_t(data["option"]));q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));q.art=std::move(art);
        } else {
            auto& q=request.jobSettings;q.jobId=int32_t(int64_t(data["job_id"]));q.buildingId=int32_t(int64_t(data["building_id"]));q.unitId=int32_t(int64_t(data["unit_id"]));q.option=int16_t(int64_t(data["option"]));q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));q.art=std::move(art);
        }
        return true;
    }
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::JobSettingsApply)) {
        request.action=wm::ManagementAction::JobSettingsApply;
        request.jobSettingsEdit={int32_t(int64_t(data["job_id"])),int32_t(int64_t(data["building_id"])),int32_t(int64_t(data["unit_id"])),int16_t(int64_t(data["option"])),uint64_t(int64_t(data["expected_revision"])),uint64_t(int64_t(data["expected_choices_revision"])),int32_t(int64_t(data["choice"]))};
        if(data.has("art_page")){request.jobSettingsEdit.artPage=int16_t(int64_t(data["art_page"]));const String query=data["query"];request.jobSettingsEdit.query=query.utf8().get_data();}
        return true;
    }
    request.action=wm::ManagementAction::JobSettingsRead;
    request.jobSettings.jobId=int32_t(int64_t(data["job_id"]));request.jobSettings.buildingId=int32_t(int64_t(data["building_id"]));request.jobSettings.unitId=int32_t(int64_t(data["unit_id"]));
    request.jobSettings.option=int16_t(int64_t(data["option"]));request.jobSettings.cursor=uint32_t(int64_t(data["cursor"]));
    if(data.has("art_page")){auto& q=request.jobSettings;q.artPage=int16_t(int64_t(data["art_page"]));q.expectedListRevision=uint64_t(int64_t(data["expected_list_revision"]));q.hovered=int32_t(int64_t(data["hovered"]));q.previewColumns=uint16_t(int64_t(data["preview_columns"]));}
    const String query=data["query"];request.jobSettings.query=query.utf8().get_data();return true;
}
bool validateResidentsActivity(const Dictionary& data,String& error) {
    if(data.size()!=5){error="Invalid residents activity fields";return false;}
    for(const char* key:{"unit_id","activity_id","event_id","columns"}) {
        if(!data.has(key) || data[key].get_type()!=Variant::INT){error="Invalid residents activity fields";return false;}
        const int64_t n=data[key];if(n<0 || n>INT32_MAX){error="Invalid residents activity identity";return false;}
    }
    const int64_t columns=data["columns"];if(columns<1 || columns>1024){error="Invalid residents activity width";return false;}
    return true;
}
bool readResidentsActivity(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::ResidentsActivityRead;
    request.residentsActivity={int32_t(int64_t(data["unit_id"])),int32_t(int64_t(data["activity_id"])),int32_t(int64_t(data["event_id"])),uint16_t(int64_t(data["columns"]))};return true;
}
bool validateResidentsSpecialization(const Dictionary& data,String& error) {
    if(data.size()!=4 || !data.has("unit_id") || !data.has("expected_revision") || !data.has("only_assigned") ||
       data["unit_id"].get_type()!=Variant::INT || data["expected_revision"].get_type()!=Variant::INT || data["only_assigned"].get_type()!=Variant::BOOL) {
        error="Invalid residents specialization fields";return false;
    }
    const int64_t id=data["unit_id"],revision=data["expected_revision"];
    if(id<0 || id>INT32_MAX || revision<=0) {error="Invalid residents specialization identity or revision";return false;}
    return true;
}
bool readResidentsSpecialization(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::ResidentsSpecialize;
    request.residentsSpecialization={int32_t(int64_t(data["unit_id"])),uint64_t(int64_t(data["expected_revision"])),bool(data["only_assigned"])};return true;
}
bool validateNobles(const Dictionary& data,String& error) {
    error="Invalid nobles request";
    const auto integer=[](const Dictionary& d,const char* k,int64_t lo,int64_t hi){return d.has(k) && d[k].get_type()==Variant::INT && int64_t(d[k])>=lo && int64_t(d[k])<=hi;};
    const auto office=[&](const Variant& value,int64_t lastSlot){if(value.get_type()!=Variant::DICTIONARY)return false;const Dictionary key=value;
        return key.size()==4 && integer(key,"entity_id",0,INT32_MAX) && integer(key,"position_id",0,INT32_MAX) && integer(key,"assignment_id",-1,INT32_MAX) &&
          integer(key,"draft_slot",0,lastSlot) && (int64_t(key["assignment_id"])==-1 || int64_t(key["draft_slot"])==0);};
    const Array keys=data.keys();for(int i=0;i<keys.size();++i){const String key=keys[i];if(key!="action" && key!="offset" && key!="limit" && key!="expected_list_revision" && key!="choices" && key!="target" && key!="expected_candidate_revision" && key!="expected_setting" && key!="setting" && key!="symbol_choices" && key!="step_token" && key!="expected_name_revision" && key!="name_query" && key!="name_edit")return false;}
    if(!integer(data,"action",int64_t(wm::ManagementAction::NoblesRead),int64_t(wm::ManagementAction::NoblesSymbolsRetire)) ||
       !integer(data,"offset",0,1048576) || !integer(data,"limit",1,64) || !integer(data,"expected_list_revision",0,INT64_MAX))return false;
    Array choices;if(data.has("choices")){if(data["choices"].get_type()!=Variant::ARRAY)return false;choices=data["choices"];}
    if(choices.size()>4096 || (choices.size() && !int64_t(data["expected_list_revision"])))return false;
    for(int i=0;i<choices.size();++i){if(choices[i].get_type()!=Variant::DICTIONARY)return false;const Dictionary choice=choices[i];
        if(choice.size()!=3 || !choice.has("target") || !office(choice["target"],i) || !integer(choice,"expected_unit_id",-1,INT32_MAX) || !integer(choice,"unit_id",-1,INT32_MAX))return false;}
    if(data.has("expected_candidate_revision") && !integer(data,"expected_candidate_revision",0,INT64_MAX))return false;
    const int64_t action=data["action"],offset=data["offset"],revision=data["expected_list_revision"],candidate=data.get("expected_candidate_revision",0);
    for(const char* key:{"expected_setting","setting"})if(data.has(key) && !integer(data,key,-1,4))return false;
    if(action!=int64_t(wm::ManagementAction::NoblesAccounting) && (int64_t(data.get("expected_setting",-1))!=-1 || int64_t(data.get("setting",-1))!=-1))return false;
    const bool symbols=action==int64_t(wm::ManagementAction::NoblesSymbolsRead),apply=action==int64_t(wm::ManagementAction::NoblesSymbolsApply);
    if(action==int64_t(wm::ManagementAction::NoblesSymbolsRetire)){
      if(data.size()!=4 || offset || int64_t(data["limit"])!=32 || revision)return false;
      error=String();return true;
    }
    const bool nameRead=action==int64_t(wm::ManagementAction::NoblesSymbolNameRead),nameEdit=action==int64_t(wm::ManagementAction::NoblesSymbolNameEdit);
    const bool step=action>=int64_t(wm::ManagementAction::NoblesSymbolNameRead);
    if(!apply && data.has("symbol_choices"))return false;
    if(!step && (data.has("step_token") || data.has("expected_name_revision") || data.has("name_query") || data.has("name_edit")))return false;
    if(step){
      if(!integer(data,"step_token",1,INT64_MAX) || revision || candidate || offset || int64_t(data["limit"])!=32 || choices.size() || data.has("target"))return false;
      if(data.has("expected_name_revision") && !integer(data,"expected_name_revision",0,INT64_MAX))return false;
      const int64_t nameRevision=data.get("expected_name_revision",0);
      if(nameRead || nameEdit){
        const char* field=nameRead?"name_query":"name_edit";
        if(!data.has(field) || data[field].get_type()!=Variant::DICTIONARY || data.has(nameRead?"name_edit":"name_query"))return false;
        const Dictionary n=data[field];
        if(!n.has("query_bytes") || n["query_bytes"].get_type()!=Variant::ARRAY)return false;
        const Array bytes=n["query_bytes"];if(bytes.size()>4096)return false;for(int i=0;i<bytes.size();++i)if(bytes[i].get_type()!=Variant::INT || int64_t(bytes[i])<0 || int64_t(bytes[i])>255)return false;
        if(nameRead){if(n.size()!=3 || !integer(n,"component",0,6) || !integer(n,"cursor",0,UINT32_MAX) || (int64_t(n["cursor"]) && !nameRevision))return false;}
        else {
          if(!nameRevision || n.size()!=6 || !integer(n,"mode",0,3) || !integer(n,"target",-1,6) || !integer(n,"displayed",-1,6) || !integer(n,"word",-1,INT32_MAX) || !integer(n,"part",-1,8))return false;
          const int64_t mode=n["mode"],target=n["target"],displayed=n["displayed"],word=n["word"],part=n["part"];
          if(mode==3){if(target!=-1 || displayed!=-1 || word!=-1 || part!=-1 || bytes.size())return false;}
          else if(target<0 || displayed<0 || (mode==1?(target!=displayed || word<0 || part<0):(word!=-1 || part!=-1)))return false;
        }
      }else if(nameRevision || data.has("name_query") || data.has("name_edit"))return false;
      error=String();return true;
    }
    if(symbols || apply){
      if(!revision || !data.has("target") || !office(data["target"],0) || int64_t(Dictionary(data["target"])["assignment_id"])<0 || (offset && !candidate))return false;
      if(apply){
        if(!candidate || offset || int64_t(data["limit"])!=32 || !data.has("symbol_choices") || data["symbol_choices"].get_type()!=Variant::ARRAY)return false;
        const Array edits=data["symbol_choices"];if(!edits.size() || edits.size()>4096)return false;std::unordered_set<int64_t> ids;
        for(int i=0;i<edits.size();++i){if(edits[i].get_type()!=Variant::DICTIONARY)return false;const Dictionary edit=edits[i];
          if(edit.size()!=2 || !integer(edit,"item_id",0,INT32_MAX) || !edit.has("selected") || edit["selected"].get_type()!=Variant::BOOL || !ids.insert(int64_t(edit["item_id"])).second)return false;}
      }
      error=String();return true;
    }
    if(action==int64_t(wm::ManagementAction::NoblesAccounting)){
        if(!revision || offset || int64_t(data["limit"])!=32 || candidate || !data.has("target") || !office(data["target"],choices.size()) ||
           !integer(data,"expected_setting",0,4) || !integer(data,"setting",0,4))return false;
    }else if(action==int64_t(wm::ManagementAction::NoblesCommit)){
        if(!choices.size() || !revision || offset || int64_t(data["limit"])!=32 || data.has("target") || candidate)return false;
    }else if(action==int64_t(wm::ManagementAction::NoblesCandidates)){
        if(!revision || !data.has("target") || !office(data["target"],choices.size()) || (offset && !candidate))return false;
    }else if(offset>65536 || (offset && !revision) || data.has("target") || candidate)return false;
    error=String();return true;
}
bool readNobles(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));
    auto& q=request.nobles;q.offset=uint32_t(int64_t(data["offset"]));q.limit=uint16_t(int64_t(data["limit"]));q.expectedListRevision=uint64_t(int64_t(data["expected_list_revision"]));
    const auto office=[](const Dictionary& d){return wm::NoblesOffice{int32_t(int64_t(d["entity_id"])),int32_t(int64_t(d["position_id"])),int32_t(int64_t(d["assignment_id"])),uint32_t(int64_t(d["draft_slot"]))};};
    if(data.has("choices")){const Array choices=data["choices"];for(int i=0;i<choices.size();++i){const Dictionary choice=choices[i];q.choices.push_back({office(choice["target"]),int32_t(int64_t(choice["expected_unit_id"])),int32_t(int64_t(choice["unit_id"]))});}}
    if(data.has("target"))q.target=office(data["target"]);
    q.expectedCandidateRevision=uint64_t(int64_t(data.get("expected_candidate_revision",0)));
    q.expectedSetting=int8_t(int64_t(data.get("expected_setting",-1)));q.setting=int8_t(int64_t(data.get("setting",-1)));
    q.stepToken=uint64_t(int64_t(data.get("step_token",0)));q.expectedNameRevision=uint64_t(int64_t(data.get("expected_name_revision",0)));
    if(data.has("symbol_choices")){const Array edits=data["symbol_choices"];for(int i=0;i<edits.size();++i){const Dictionary edit=edits[i];q.symbolChoices.push_back({int32_t(int64_t(edit["item_id"])),bool(edit["selected"])});}}
    const auto bytes=[](const Dictionary& n){std::vector<uint8_t> out;const Array values=n["query_bytes"];for(int i=0;i<values.size();++i)out.push_back(uint8_t(int64_t(values[i])));return out;};
    if(data.has("name_query")){const Dictionary n=data["name_query"];q.nameQuery=wm::LocationNameQuery{uint8_t(int64_t(n["component"])),bytes(n),uint32_t(int64_t(n["cursor"]))};}
    if(data.has("name_edit")){const Dictionary n=data["name_edit"];q.nameEdit=wm::LocationNameEdit{wm::LocationNameMode(int64_t(n["mode"])),int8_t(int64_t(n["target"])),int8_t(int64_t(n["displayed"])),int32_t(int64_t(n["word"])),int16_t(int64_t(n["part"])),bytes(n)};}
    return true;
}
bool validateJustice(const Dictionary& data,String& error) {
    error="Invalid justice request";
    const auto integer=[](const Dictionary& d,const char* k,int64_t lo,int64_t hi){return d.has(k) && d[k].get_type()==Variant::INT && int64_t(d[k])>=lo && int64_t(d[k])<=hi;};
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::JusticeIntelligenceGraphRead)){
        if(data.size()!=6 || !integer(data,"tab",5,5) || !integer(data,"offset",0,65536) || !integer(data,"limit",1,64) || !integer(data,"expected_list_revision",0,INT64_MAX) || !integer(data,"graph_kind",1,4) || (int64_t(data["offset"]) && !int64_t(data["expected_list_revision"])))return false;
        error=String();return true;
    }
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::JusticeIntelligenceRead)){
        if(data.size()!=7 || !integer(data,"tab",5,5) || !integer(data,"offset",0,1048576) || !integer(data,"limit",1,64) || !integer(data,"expected_list_revision",0,INT64_MAX) || !integer(data,"report_index",-1,INT32_MAX) || !integer(data,"text_columns",0,512))return false;
        if(int64_t(data["report_index"])==-1 ? int64_t(data["text_columns"])!=0 : !int64_t(data["text_columns"]) || !int64_t(data["expected_list_revision"]))return false;
        if(int64_t(data["offset"]) && !int64_t(data["expected_list_revision"]))return false;
        error=String();return true;
    }
    const bool convicts=int64_t(data["action"])==int64_t(wm::ManagementAction::JusticeConvictsRead),convictDetail=int64_t(data["action"])==int64_t(wm::ManagementAction::JusticeConvictDetailRead);
    if(convicts || convictDetail){
        if(data.size()!=(convictDetail?9:7) || !integer(data,"tab",4,4) || !integer(data,"offset",0,1048576) || !integer(data,"limit",1,64) || !integer(data,"expected_list_revision",convictDetail?1:0,INT64_MAX))return false;
        if(convictDetail && (!integer(data,"unit_id",0,INT32_MAX) || !integer(data,"expected_case_revision",0,INT64_MAX) || (int64_t(data["offset"]) && !int64_t(data["expected_case_revision"]))))return false;
        Dictionary roster=data.duplicate();roster["action"]=int64_t(wm::ManagementAction::JusticeGuardRead);roster["tab"]=3;roster.erase("unit_id");roster.erase("expected_case_revision");
        if(!validateJustice(roster,error))return false;
        const Array sorts=data["sorts"];for(int i=0;i<sorts.size();++i){const Dictionary sort=sorts[i];if(int64_t(sort["column"])>2)return false;}
        error=String();return true;
    }
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::JusticeGuardRead)){
        if(data.size()!=7 || !integer(data,"tab",3,3) || !integer(data,"offset",0,1048576) || !integer(data,"limit",1,64) || !integer(data,"expected_list_revision",0,INT64_MAX) || !data.has("query") || data["query"].get_type()!=Variant::STRING || !data.has("sorts") || data["sorts"].get_type()!=Variant::ARRAY)return false;
        const auto raw=String(data["query"]).utf8();const std::string query(raw.get_data(),raw.length());
        if(query.size()>512 || query.find('\0')!=std::string::npos || (int64_t(data["offset"]) && !int64_t(data["expected_list_revision"])))return false;
        const Array list=data["sorts"];if(list.is_empty() || list.size()>65536)return false;std::array<int8_t,4> directions{-1,-1,-1,-1};
        for(int64_t i=0;i<list.size();++i){if(list[i].get_type()!=Variant::DICTIONARY)return false;const Dictionary sort=list[i];
            if(sort.size()!=2 || !integer(sort,"column",0,3) || !sort.has("reverse") || sort["reverse"].get_type()!=Variant::BOOL)return false;
            auto& direction=directions[size_t(int64_t(sort["column"]))];const bool reverse=sort["reverse"];if(direction>=0 && bool(direction)!=reverse)return false;direction=int8_t(reverse);}
        error=String();return true;
    }
    const bool detail=int64_t(data["action"])==int64_t(wm::ManagementAction::JusticeCaseRead);
    const bool candidates=int64_t(data["action"])==int64_t(wm::ManagementAction::JusticeCandidatesRead);
    const bool interrogate=int64_t(data["action"])==int64_t(wm::ManagementAction::JusticeInterrogate);
    const bool convict=int64_t(data["action"])==int64_t(wm::ManagementAction::JusticeConvict) || interrogate;
    const bool mode=(candidates||convict) && data.has("interrogate");
    const bool selected=interrogate && data.has("expected_selected");
    if(mode && data["interrogate"].get_type()!=Variant::BOOL)return false;
    if(interrogate ? !mode || !bool(data["interrogate"]) || !selected || data["expected_selected"].get_type()!=Variant::BOOL : convict && mode && bool(data["interrogate"]))return false;
    const bool sorts=(candidates||convict) && data.has("sorts");
    if(data.size()!=(convict?10:candidates?9:detail?7:5)+int(sorts)+int(mode)+int(selected) || !integer(data,"tab",0,2) || !integer(data,"offset",0,1048576) || !integer(data,"limit",1,64) ||
        !integer(data,"expected_list_revision",(detail||candidates||convict)?1:0,INT64_MAX))return false;
    if(detail || candidates || convict){if(!integer(data,"crime_id",0,INT32_MAX) || !integer(data,"expected_case_revision",(candidates||convict)?1:0,INT64_MAX) ||
        (int64_t(data["offset"]) && !int64_t(data["expected_case_revision"])))return false;
    }else if(int64_t(data["offset"]) && !int64_t(data["expected_list_revision"]))return false;
    if(candidates || convict){
        if(sorts){
            if(data["sorts"].get_type()!=Variant::ARRAY)return false;
            const Array list=data["sorts"];if(list.is_empty() || list.size()>65536)return false;
            std::array<int8_t,4> directions{-1,-1,-1,-1};
            for(int64_t i=0;i<list.size();++i){if(list[i].get_type()!=Variant::DICTIONARY)return false;
                const Dictionary sort=list[i];if(sort.size()!=2 || !integer(sort,"column",0,3) || !sort.has("reverse") || sort["reverse"].get_type()!=Variant::BOOL)return false;
                auto& direction=directions[size_t(int64_t(sort["column"]))];const bool reverse=sort["reverse"];
                if(direction>=0 && bool(direction)!=reverse)return false;direction=int8_t(reverse);
            }
        }
        if(!data.has("query") || data["query"].get_type()!=Variant::STRING || !integer(data,"expected_candidate_revision",convict?1:0,INT64_MAX))return false;
        const auto raw=String(data["query"]).utf8();const std::string query(raw.get_data(),raw.length());
        if(query.size()>512 || query.find('\0')!=std::string::npos || (int64_t(data["offset"]) && !int64_t(data["expected_candidate_revision"])))return false;
        if(convict && (!integer(data,"unit_id",0,INT32_MAX) || int64_t(data["offset"]) || int64_t(data["limit"])!=32))return false;
    }
    error=String();return true;
}
bool readJustice(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.justice;
    q.tab=uint8_t(int64_t(data["tab"]));q.offset=uint32_t(int64_t(data["offset"]));q.limit=uint16_t(int64_t(data["limit"]));
    q.expectedListRevision=uint64_t(int64_t(data["expected_list_revision"]));
    if(request.action==wm::ManagementAction::JusticeIntelligenceGraphRead){q.graphKind=wm::JusticeGraphKind(int64_t(data["graph_kind"]));return true;}
    if(request.action==wm::ManagementAction::JusticeIntelligenceRead){q.reportIndex=int32_t(int64_t(data["report_index"]));q.textColumns=uint16_t(int64_t(data["text_columns"]));return true;}
    if(request.action==wm::ManagementAction::JusticeConvictsRead || request.action==wm::ManagementAction::JusticeConvictDetailRead){
        q.query=String(data["query"]).utf8().get_data();q.sorts.clear();const Array sorts=data["sorts"];for(int i=0;i<sorts.size();++i){const Dictionary sort=sorts[i];q.sorts.push_back({wm::JusticeCandidateColumn(int64_t(sort["column"])),bool(sort["reverse"])});}
        if(request.action==wm::ManagementAction::JusticeConvictDetailRead){q.unitId=int32_t(int64_t(data["unit_id"]));q.expectedCaseRevision=uint64_t(int64_t(data["expected_case_revision"]));}return true;
    }
    if(request.action!=wm::ManagementAction::JusticeRead && request.action!=wm::ManagementAction::JusticeGuardRead){q.crimeId=int32_t(int64_t(data["crime_id"]));q.expectedCaseRevision=uint64_t(int64_t(data["expected_case_revision"]));}
    if(request.action>=wm::ManagementAction::JusticeCandidatesRead && request.action<=wm::ManagementAction::JusticeGuardRead){
        q.query=String(data["query"]).utf8().get_data();if(request.action!=wm::ManagementAction::JusticeGuardRead)q.expectedCandidateRevision=uint64_t(int64_t(data["expected_candidate_revision"]));
        if(data.has("sorts")){q.sorts.clear();const Array list=data["sorts"];
            for(int64_t i=0;i<list.size();++i){const Dictionary sort=list[i];q.sorts.push_back({wm::JusticeCandidateColumn(int64_t(sort["column"])),bool(sort["reverse"])});}}
        if(data.has("interrogate"))q.interrogate=bool(data["interrogate"]);
        if(data.has("expected_selected"))q.expectedSelected=bool(data["expected_selected"]);
        if(request.action==wm::ManagementAction::JusticeConvict || request.action==wm::ManagementAction::JusticeInterrogate)q.unitId=int32_t(int64_t(data["unit_id"]));
    }
    return true;
}
bool validateObjects(const Dictionary& data,String& error) {
    error="Invalid objects request";
    const auto integer=[](const Dictionary& d,const char* k,int64_t lo,int64_t hi){return d.has(k) && d[k].get_type()==Variant::INT && int64_t(d[k])>=lo && int64_t(d[k])<=hi;};
    if(!integer(data,"tab",0,3))return false;
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::ObjectsRead)){
        if(data.size()!=5 || !integer(data,"offset",0,1048576) || !integer(data,"limit",1,64) ||
          !integer(data,"expected_list_revision",0,INT64_MAX) || (int64_t(data["offset"]) && !int64_t(data["expected_list_revision"])))return false;
    }else if(data.size()!=4 || !integer(data,"artifact_id",0,INT32_MAX) || !integer(data,"expected_list_revision",1,INT64_MAX))return false;
    error=String();return true;
}
bool readObjects(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.objects;
    q.tab=uint8_t(int64_t(data["tab"]));q.expectedListRevision=uint64_t(int64_t(data["expected_list_revision"]));
    if(request.action==wm::ManagementAction::ObjectsRead){q.offset=uint32_t(int64_t(data["offset"]));q.limit=uint16_t(int64_t(data["limit"]));}
    else q.artifactId=int32_t(int64_t(data["artifact_id"]));return true;
}
bool validatePlaces(const Dictionary& data,String& error) {
    error="Invalid places request";
    const auto integer=[](const Dictionary& d,const char* k,int64_t lo,int64_t hi){return d.has(k) && d[k].get_type()==Variant::INT && int64_t(d[k])>=lo && int64_t(d[k])<=hi;};
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::PlacesRead)){
        if(data.size()!=5 || !integer(data,"tab",0,5) || !integer(data,"offset",0,1048576) || !integer(data,"limit",1,64) ||
            !integer(data,"expected_list_revision",0,INT64_MAX) || (int64_t(data["offset"]) && !int64_t(data["expected_list_revision"])))return false;
    }else if(data.size()!=5 || !integer(data,"tab",5,5) || !integer(data,"expected_list_revision",1,INT64_MAX) ||
        !integer(data,"building_id",-1,INT32_MAX) || !integer(data,"siege_action",0,4))return false;
    error=String();return true;
}
bool readPlaces(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.places;q.tab=uint8_t(int64_t(data["tab"]));
    q.expectedListRevision=uint64_t(int64_t(data["expected_list_revision"]));
    if(request.action==wm::ManagementAction::PlacesRead){q.offset=uint32_t(int64_t(data["offset"]));q.limit=uint16_t(int64_t(data["limit"]));}
    else {q.buildingId=int32_t(int64_t(data["building_id"]));q.siegeAction=int8_t(int64_t(data["siege_action"]));}
    return true;
}

bool validateTasks(const Dictionary& data,String& error) {
    error="Invalid tasks request";
    const auto integer=[](const Dictionary& d,const char* k,int64_t lo,int64_t hi){return d.has(k) && d[k].get_type()==Variant::INT && int64_t(d[k])>=lo && int64_t(d[k])<=hi;};
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::TasksRead)){
        if(data.size()!=4 || !integer(data,"offset",0,1048576) || !integer(data,"limit",1,64) || !integer(data,"expected_list_revision",0,INT64_MAX) || (int64_t(data["offset"]) && !int64_t(data["expected_list_revision"])))return false;
    }else{
        if(data.size()!=7 || !integer(data,"job_id",0,INT32_MAX) || !integer(data,"worker_id",-1,INT32_MAX) || !integer(data,"building_id",0,INT32_MAX) || !integer(data,"expected_revision",1,INT64_MAX) || !integer(data,"operation",0,3) || !integer(data,"expected_state",-1,1))return false;
        const int64_t operation=data["operation"],expected=data["expected_state"];
        if((operation<=1?expected<0:expected!=-1) || (operation==2 && int64_t(data["worker_id"])<0))return false;
    }
    error=String();return true;
}
bool readTasks(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.tasks;
    if(request.action==wm::ManagementAction::TasksRead){q.offset=uint32_t(int64_t(data["offset"]));q.limit=uint16_t(int64_t(data["limit"]));q.expectedListRevision=uint64_t(int64_t(data["expected_list_revision"]));}
    else {q.jobId=int32_t(int64_t(data["job_id"]));q.workerId=int32_t(int64_t(data["worker_id"]));q.buildingId=int32_t(int64_t(data["building_id"]));q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));q.operation=wm::TasksOperation(int64_t(data["operation"]));q.expectedState=int8_t(int64_t(data["expected_state"]));}
    return true;
}
bool validateTradeDraft(const Dictionary& data,String& error) {
    error="Invalid trade draft request";
    const auto integer=[](const Dictionary& d,const char* key,int64_t lo,int64_t hi){return d.has(key) && d[key].get_type()==Variant::INT && int64_t(d[key])>=lo && int64_t(d[key])<=hi;};
    if(!integer(data,"session",1,INT64_MAX) || !integer(data,"expected_revision",1,INT64_MAX) || !integer(data,"side",0,int64_t(data["action"])==int64_t(wm::ManagementAction::TradeDraftRead)?2:1))return false;
    const auto action=wm::ManagementAction(int64_t(data["action"]));
    if(action==wm::ManagementAction::TradeDraftRead){if(data.size()!=6 || !integer(data,"offset",0,UINT32_MAX) || !integer(data,"limit",1,64))return false;}
    else {
        if(!integer(data,"operation",0,int64_t(wm::TradeDraftOperation::Filter)))return false;
        const auto op=wm::TradeDraftOperation(int64_t(data["operation"]));
        if(op==wm::TradeDraftOperation::Item || op==wm::TradeDraftOperation::ExpandContainer){if(data.size()!=6 || !integer(data,"item",0,INT32_MAX))return false;}
        else if(op==wm::TradeDraftOperation::Group || op==wm::TradeDraftOperation::ExpandGroup){if(data.size()!=7 || !integer(data,"type",0,92) || !integer(data,"subtype",-1,INT16_MAX))return false;}
        else if(op==wm::TradeDraftOperation::Filter){if(data.size()!=6 || !data.has("query") || data["query"].get_type()!=Variant::STRING || String(data["query"]).utf8().length()>256)return false;}
        else if(data.size()!=5)return false;
    }
    error=String();return true;
}
bool readTradeDraft(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.tradeDraft;q.session=uint64_t(int64_t(data["session"]));q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));q.side=int8_t(int64_t(data["side"]));
    if(request.action==wm::ManagementAction::TradeDraftRead){q.offset=uint32_t(int64_t(data["offset"]));q.limit=uint16_t(int64_t(data["limit"]));}
    else {q.operation=wm::TradeDraftOperation(int64_t(data["operation"]));if(data.has("item"))q.item=int32_t(int64_t(data["item"]));if(data.has("type")){q.type=int32_t(int64_t(data["type"]));q.subtype=int32_t(int64_t(data["subtype"]));}if(data.has("query"))q.query=String(data["query"]).utf8().get_data();}
    return true;
}
bool validateTradeCatalog(const Dictionary& data,String& error) {
    error="Invalid trade catalog request";
    if(data.size()!=2 || !data.has("depot_id") || data["depot_id"].get_type()!=Variant::INT || int64_t(data["depot_id"])<0 || int64_t(data["depot_id"])>INT32_MAX)return false;
    error=String();return true;
}
bool validateTradeSession(const Dictionary& data,String& error) {
    error="Invalid trade session request";
    const auto integer=[](const Dictionary& d,const char* key,int64_t lo,int64_t hi){return d.has(key) && d[key].get_type()==Variant::INT && int64_t(d[key])>=lo && int64_t(d[key])<=hi;};
    const auto action=wm::ManagementAction(int64_t(data["action"]));
    if(action==wm::ManagementAction::TradeSessionOpen){if(data.size()!=3 || !integer(data,"depot_id",0,INT32_MAX) || !integer(data,"choice_token",1,INT64_MAX))return false;}
    else if(((action==wm::ManagementAction::TradeSessionExchange || action==wm::ManagementAction::TradeSessionGift || action==wm::ManagementAction::TradeSessionSeize) || action==wm::ManagementAction::TradeSessionDismiss)){if(data.size()!=3 || !integer(data,"session",1,INT64_MAX) || !integer(data,"expected_revision",1,INT64_MAX))return false;}
    else if(!integer(data,"session",1,INT64_MAX) || (action==wm::ManagementAction::TradeSessionRead ? (data.size()!=4 || !integer(data,"expected_revision",1,INT64_MAX) || !integer(data,"columns",1,512)):data.size()!=2))return false;
    error=String();return true;
}
bool readTradeSession(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.tradeSession;
    if(request.action==wm::ManagementAction::TradeSessionOpen){q.depotId=int32_t(int64_t(data["depot_id"]));q.choiceToken=uint64_t(int64_t(data["choice_token"]));}
    else {q.session=uint64_t(int64_t(data["session"]));if(((request.action==wm::ManagementAction::TradeSessionExchange || request.action==wm::ManagementAction::TradeSessionGift || request.action==wm::ManagementAction::TradeSessionSeize) || request.action==wm::ManagementAction::TradeSessionDismiss))q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));if(request.action==wm::ManagementAction::TradeSessionRead){q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));q.columns=uint16_t(int64_t(data["columns"]));}}
    return true;
}
bool readTradeCatalog(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::TradeCatalogRead;request.tradeCatalog.depotId=int32_t(int64_t(data["depot_id"]));return true;
}
bool validateDepotGoods(const Dictionary& data,String& error) {
    error="Invalid depot goods request";
    const auto integer=[](const Dictionary& d,const char* key,int64_t lo,int64_t hi){return d.has(key) && d[key].get_type()==Variant::INT && int64_t(d[key])>=lo && int64_t(d[key])<=hi;};
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::DepotGoodsCommit)){
        if(data.size()!=4 || !integer(data,"depot_id",0,INT32_MAX) || !integer(data,"expected_revision",1,INT64_MAX) || !data.has("changes") || data["changes"].get_type()!=Variant::ARRAY)return false;
        const Array rows=data["changes"];if(rows.is_empty() || rows.size()>65536)return false;std::unordered_set<int64_t> ids;
        for(int64_t i=0;i<rows.size();++i){if(rows[i].get_type()!=Variant::DICTIONARY)return false;const Dictionary row=rows[i];if(row.size()!=2 || !integer(row,"id",0,INT32_MAX) || !ids.insert(int64_t(row["id"])).second || !row.has("desired") || row["desired"].get_type()!=Variant::BOOL)return false;}
        error=String();return true;
    }
    if((data.size()!=8 && data.size()!=11 && data.size()!=14) || !integer(data,"depot_id",0,INT32_MAX) || !integer(data,"category",-1,92) || !data.has("query") || data["query"].get_type()!=Variant::STRING || String(data["query"]).utf8().length()>2048 || !data.has("item_ids") || data["item_ids"].get_type()!=Variant::ARRAY)return false;
    for(const auto* key:{"sort_by_distance","pending_on_top","exclude_prohibited"})if(!data.has(key) || data[key].get_type()!=Variant::BOOL)return false;
    if(data.size()>=11){
        if(!integer(data,"expected_revision",0,INT64_MAX))return false;
        for(const auto* key:{"draft","sort_draft"}){
            if(!data.has(key) || data[key].get_type()!=Variant::ARRAY)return false;
            const Array rows=data[key];if(rows.size()>65536 || (!rows.is_empty() && int64_t(data["expected_revision"])==0))return false;
            std::unordered_set<int64_t> seen;
            for(int64_t i=0;i<rows.size();++i){if(rows[i].get_type()!=Variant::DICTIONARY)return false;const Dictionary row=rows[i];if(row.size()!=2 || !integer(row,"id",0,INT32_MAX) || !seen.insert(int64_t(row["id"])).second || !row.has("desired") || row["desired"].get_type()!=Variant::BOOL)return false;}
        }
    }
    if(data.size()==14 && (!integer(data,"container_id",0,INT32_MAX) || !integer(data,"container_offset",0,1048576) || !integer(data,"container_limit",1,64) || int64_t(data["expected_revision"])==0 || int64_t(data["category"])<0))return false;
    const Array ids=data["item_ids"];if(ids.size()>64 || (int64_t(data["category"])==-1 && !ids.is_empty()))return false;
    std::unordered_set<int64_t> seen;for(int64_t i=0;i<ids.size();++i)if(ids[i].get_type()!=Variant::INT || int64_t(ids[i])<0 || int64_t(ids[i])>INT32_MAX || !seen.insert(int64_t(ids[i])).second)return false;
    error=String();return true;
}
bool readDepotGoods(const Dictionary& data,wm::ManagementRequest& request,String&) {
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::DepotGoodsCommit)){
        request.action=wm::ManagementAction::DepotGoodsCommit;auto& q=request.depotCommit;q.depotId=int32_t(int64_t(data["depot_id"]));q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));
        const Array rows=data["changes"];for(int64_t i=0;i<rows.size();++i){const Dictionary row=rows[i];q.changes.push_back({int32_t(int64_t(row["id"])),bool(row["desired"])});}return true;
    }
    request.action=wm::ManagementAction::DepotGoodsRead;auto& q=request.depotGoods;
    q.depotId=int32_t(int64_t(data["depot_id"]));q.category=int16_t(int64_t(data["category"]));q.query=String(data["query"]).utf8().get_data();
    q.sortByDistance=bool(data["sort_by_distance"]);q.pendingOnTop=bool(data["pending_on_top"]);q.excludeProhibited=bool(data["exclude_prohibited"]);
    if(data.has("expected_revision")){
        q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));
        const auto read=[](const Array& rows,std::vector<wm::DepotGoodsChange>& out){for(int64_t i=0;i<rows.size();++i){const Dictionary row=rows[i];out.push_back({int32_t(int64_t(row["id"])),bool(row["desired"])});}};
        read(data["draft"],q.draft);read(data["sort_draft"],q.sortDraft);
    }
    if(data.has("container_id")){q.containerId=int32_t(int64_t(data["container_id"]));q.containerOffset=int32_t(int64_t(data["container_offset"]));q.containerLimit=int32_t(int64_t(data["container_limit"]));}
    const Array ids=data["item_ids"];for(int64_t i=0;i<ids.size();++i)q.itemIds.push_back(int32_t(int64_t(ids[i])));return true;
}
bool validateDisplay(const Dictionary& data,String& error) {
    error="Invalid display request";
    const auto integer=[](const Dictionary& d,const char* k,int64_t lo,int64_t hi){return d.has(k) && d[k].get_type()==Variant::INT && int64_t(d[k])>=lo && int64_t(d[k])<=hi;};
    if(!integer(data,"building_id",0,INT32_MAX))return false;
    const auto action=wm::ManagementAction(int64_t(data["action"]));
    const bool read=action==wm::ManagementAction::DisplayRead;
    const char* key=read?"item_ids":"selected_ids";
    if(!data.has(key) || data[key].get_type()!=Variant::ARRAY)return false;
    const Array ids=data[key];if(ids.size()>(read?64:65536) || (!read && ids.is_empty()) || (action==wm::ManagementAction::DisplayRemove && ids.size()!=1))return false;
    std::unordered_set<int64_t> seen;int64_t last=-1;
    for(int64_t i=0;i<ids.size();++i){if(ids[i].get_type()!=Variant::INT || int64_t(ids[i])<0 || int64_t(ids[i])>INT32_MAX || !seen.insert(int64_t(ids[i])).second || (!read && int64_t(ids[i])<=last))return false;last=int64_t(ids[i]);}
    if(read) {
      if(data.size()!=5 || !integer(data,"category",-2,92) || !data.has("query") || data["query"].get_type()!=Variant::STRING || String(data["query"]).utf8().length()>1024 || (int64_t(data["category"])<0 && !String(data["query"]).is_empty()))return false;
    }else if(data.size()!=4 || !integer(data,"expected_revision",1,INT64_MAX))return false;
    error=String();return true;
}
bool readDisplay(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.display;q.buildingId=int32_t(int64_t(data["building_id"]));
    if(request.action==wm::ManagementAction::DisplayRead){q.category=int16_t(int64_t(data["category"]));q.query=String(data["query"]).utf8().get_data();const Array ids=data["item_ids"];for(int64_t i=0;i<ids.size();++i)q.itemIds.push_back(int32_t(int64_t(ids[i])));}
    else {q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));const Array ids=data["selected_ids"];for(int64_t i=0;i<ids.size();++i)q.selectedIds.push_back(int32_t(int64_t(ids[i])));}
    return true;
}
bool validateStocksMenu(const Dictionary& data,String& error) {
    error="Invalid stocks request";
    const bool individual=int64_t(data["action"])==int64_t(wm::ManagementAction::StocksItemApply);
    const auto integer=[](const Dictionary& d,const char* key,int64_t lo,int64_t hi){return d.has(key) && d[key].get_type()==Variant::INT && int64_t(d[key])>=lo && int64_t(d[key])<=hi;};
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::StocksMenuRead)){
        if(data.size()!=4 || !integer(data,"category",-1,92) || !data.has("query") || data["query"].get_type()!=Variant::STRING || String(data["query"]).utf8().length()>4096 || !data.has("item_ids") || data["item_ids"].get_type()!=Variant::ARRAY)return false;
        const Array ids=data["item_ids"];if(ids.size()>64)return false;std::unordered_set<int64_t> seen;
        for(int64_t i=0;i<ids.size();++i)if(ids[i].get_type()!=Variant::INT || int64_t(ids[i])<0 || int64_t(ids[i])>INT32_MAX || !seen.insert(int64_t(ids[i])).second)return false;
    }else if(data.size()!=(individual?9:8) || (individual && !integer(data,"item_id",0,INT32_MAX)) || (!individual && data.has("item_id")) || !integer(data,"category",0,92) || !integer(data,"subtype",-1,INT16_MAX) || !integer(data,"subcat1",-1,INT16_MAX) || !integer(data,"subcat2",-1,INT16_MAX) || !integer(data,"expected_revision",1,INT64_MAX) || !integer(data,"operation",0,3) || !integer(data,"value",0,1))return false;
    error=String();return true;
}
bool readStocksMenu(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.stocksMenu;q.category=int16_t(int64_t(data["category"]));
    if(request.action==wm::ManagementAction::StocksMenuRead){q.query=String(data["query"]).utf8().get_data();const Array ids=data["item_ids"];for(int64_t i=0;i<ids.size();++i)q.itemIds.push_back(int32_t(int64_t(ids[i])));}
    else {q.target=wm::StocksGroupKey{q.category,int16_t(int64_t(data["subtype"])),int16_t(int64_t(data["subcat1"])),int16_t(int64_t(data["subcat2"]))};q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));q.operation=wm::StocksFlagAction(int64_t(data["operation"]));q.value=int8_t(int64_t(data["value"]));if(request.action==wm::ManagementAction::StocksItemApply)q.itemId=int32_t(int64_t(data["item_id"]));}
    return true;
}
bool validateStoneUse(const Dictionary& data,String& error) {
    error="Invalid stone use request";
    if(int64_t(data["action"])==int64_t(wm::ManagementAction::StoneUseRead)){
        if(data.size()!=1)return false;
    }else{
        const auto integer=[](const Dictionary& d,const char* key,int64_t lo,int64_t hi){return d.has(key) && d[key].get_type()==Variant::INT && int64_t(d[key])>=lo && int64_t(d[key])<=hi;};
        if(data.size()!=4 || !integer(data,"category",0,1) || !integer(data,"index",0,65535) || !data.has("expected") || data["expected"].get_type()!=Variant::ARRAY)return false;
        const Array flags=data["expected"];if(flags.size()>65536 || int64_t(data["index"])>=flags.size())return false;
        for(int64_t i=0;i<flags.size();++i)if(flags[i].get_type()!=Variant::INT || int64_t(flags[i])<0 || int64_t(flags[i])>1)return false;
    }
    error=String();return true;
}
bool readStoneUse(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));
    if(request.action==wm::ManagementAction::StoneUseApply){auto& q=request.stoneUse;
        q.category=int32_t(int64_t(data["category"]));q.index=int32_t(int64_t(data["index"]));q.expected.emplace();
        const Array flags=data["expected"];for(int64_t i=0;i<flags.size();++i)q.expected->push_back(uint8_t(int64_t(flags[i])));
    }
    return true;
}
bool validateKitchenMenu(const Dictionary& data,String& error) {
    const auto integer=[](const Dictionary& d,const char* k,int64_t lo,int64_t hi){return d.has(k) && d[k].get_type()==Variant::INT && int64_t(d[k])>=lo && int64_t(d[k])<=hi;};
    const auto key=[&](const Variant& v){if(v.get_type()!=Variant::DICTIONARY)return false;const Dictionary d=v;
        return d.size()==4 && integer(d,"item_type",0,INT16_MAX) && integer(d,"item_subtype",-1,INT16_MAX) && integer(d,"mat_type",-1,INT16_MAX) && integer(d,"mat_index",-1,INT32_MAX);};
    const bool apply=int64_t(data["action"])==int64_t(wm::ManagementAction::KitchenApply);
    error="Invalid kitchen request";
    if(!apply){
        if(data.size()!=5 || !integer(data,"type_filter",-1,3) || !integer(data,"capability_filter",0,3) || !data.has("query") || data["query"].get_type()!=Variant::STRING ||
           String(data["query"]).utf8().length()>4096 || !data.has("sorts") || data["sorts"].get_type()!=Variant::ARRAY)return false;
        const Array sorts=data["sorts"];if(sorts.size()<1 || sorts.size()>65536)return false;
        unsigned seen=0,reversed=0;for(int64_t i=0;i<sorts.size();++i){if(sorts[i].get_type()!=Variant::DICTIONARY)return false;const Dictionary d=sorts[i];
            if(d.size()!=2 || !integer(d,"column",0,4) || !d.has("reverse") || d["reverse"].get_type()!=Variant::BOOL)return false;
            const unsigned bit=1u<<int64_t(d["column"]);if((seen&bit) && bool(reversed&bit)!=bool(d["reverse"]))return false;seen|=bit;if(bool(d["reverse"]))reversed|=bit;}
    }else{
        if(data.size()!=4 || !integer(data,"permission",1,2) || !data.has("target") || data["target"].get_type()!=Variant::DICTIONARY || !data.has("expected") || data["expected"].get_type()!=Variant::ARRAY)return false;
        const Dictionary d=data["target"];if(d.size()!=3 || !d.has("key") || !key(d["key"]) || !integer(d,"count",0,INT32_MAX) || !integer(d,"capabilities",1,3) || !(int64_t(d["capabilities"])&int64_t(data["permission"])))return false;
        const Array expected=data["expected"];if(expected.size()>65536)return false;
        for(int64_t i=0;i<expected.size();++i){if(expected[i].get_type()!=Variant::DICTIONARY)return false;const Dictionary row=expected[i];if(row.size()!=2 || !row.has("key") || !key(row["key"]) || !integer(row,"flags",0,3))return false;}
    }
    error=String();return true;
}
bool readKitchenMenu(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.kitchenMenu;
    if(request.action==wm::ManagementAction::KitchenRead){q.query.emplace();auto& v=*q.query;v.typeFilter=int8_t(int64_t(data["type_filter"]));v.capabilityFilter=uint8_t(int64_t(data["capability_filter"]));v.query=String(data["query"]).utf8().get_data();v.sorts.clear();
        const Array sorts=data["sorts"];for(int64_t i=0;i<sorts.size();++i){const Dictionary d=sorts[i];v.sorts.push_back({wm::KitchenSortColumn(int64_t(d["column"])),bool(d["reverse"])});}
    }else{
        const auto key=[](const Dictionary& d){return wm::KitchenFoodKey{int16_t(int64_t(d["item_type"])),int16_t(int64_t(d["item_subtype"])),int16_t(int64_t(d["mat_type"])),int32_t(int64_t(d["mat_index"]))};};
        const Dictionary d=data["target"];q.target=wm::KitchenFoodReceipt{key(d["key"]),int32_t(int64_t(d["count"])),uint8_t(int64_t(d["capabilities"]))};q.permission=uint8_t(int64_t(data["permission"]));q.expected.emplace();
        const Array rows=data["expected"];for(int64_t i=0;i<rows.size();++i){const Dictionary row=rows[i];q.expected->push_back({key(row["key"]),uint8_t(int64_t(row["flags"]))});}
    }
    return true;
}
bool validateChores(const Dictionary& data,String& error) {
    const bool apply=int64_t(data["action"])==int64_t(wm::ManagementAction::ChoresApply);
    if(data.size()!=(apply?5:1)){error="Invalid chores fields";return false;}
    if(!apply)return true;
    if(!data.has("operation") || data["operation"].get_type()!=Variant::INT || int64_t(data["operation"])<1 || int64_t(data["operation"])>3 ||
       !data.has("id") || data["id"].get_type()!=Variant::INT || int64_t(data["id"])<-1 || int64_t(data["id"])>INT32_MAX ||
       !data.has("value") || data["value"].get_type()!=Variant::BOOL || !data.has("expected") || data["expected"].get_type()!=Variant::DICTIONARY){error="Invalid chores edit";return false;}
    const Dictionary snap=data["expected"];
    if(snap.size()!=4 || !snap.has("enabled") || snap["enabled"].get_type()!=Variant::BOOL ||
       !snap.has("children") || snap["children"].get_type()!=Variant::PACKED_INT32_ARRAY || !snap.has("exempted") || snap["exempted"].get_type()!=Variant::PACKED_INT32_ARRAY ||
       !snap.has("labors") || snap["labors"].get_type()!=Variant::ARRAY){error="Invalid chores receipt";return false;}
    const PackedInt32Array children=snap["children"],exempted=snap["exempted"];const Array labors=snap["labors"];
    if(children.size()>65536 || exempted.size()>65536 || labors.size()!=14){error="Invalid chores receipt size";return false;}
    std::unordered_set<int32_t> ids;for(int64_t i=0;i<children.size();++i)if(children[i]<0 || !ids.insert(children[i]).second){error="Invalid chores child";return false;}
    int32_t prior=-1;for(int64_t i=0;i<exempted.size();++i){if(exempted[i]<=prior){error="Invalid chores exemption";return false;}prior=exempted[i];}
    constexpr int32_t catalog[]={23,37,1,2,6,3,4,5,7,8,74,77,9,75};
    for(int64_t i=0;i<14;++i){if(labors[i].get_type()!=Variant::DICTIONARY){error="Invalid chore labor";return false;}
        const Dictionary row=labors[i];if(row.size()!=2 || !row.has("id") || row["id"].get_type()!=Variant::INT || int64_t(row["id"])!=catalog[i] || !row.has("enabled") || row["enabled"].get_type()!=Variant::BOOL){error="Invalid chore labor";return false;}}
    const int64_t op=data["operation"],id=data["id"];
    if((op==1 && id!=-1) || (op==2 && std::find(std::begin(catalog),std::end(catalog),id)==std::end(catalog)) || (op==3 && !ids.count(int32_t(id)))){error="Invalid chores target";return false;}
    return true;
}
bool readChores(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));if(request.action==wm::ManagementAction::ChoresRead)return true;
    auto& q=request.chores;q.operation=wm::ChoresOperation(int64_t(data["operation"]));q.id=int32_t(int64_t(data["id"]));q.value=bool(data["value"]);
    const Dictionary snap=data["expected"];q.expected.emplace();q.expected->enabled=bool(snap["enabled"]);
    const PackedInt32Array children=snap["children"],exempted=snap["exempted"];const Array labors=snap["labors"];
    for(int64_t i=0;i<children.size();++i)q.expected->children.push_back(children[i]);
    for(int64_t i=0;i<exempted.size();++i)q.expected->exempted.push_back(exempted[i]);
    for(int64_t i=0;i<labors.size();++i){const Dictionary row=labors[i];q.expected->labors.push_back({int32_t(int64_t(row["id"])),bool(row["enabled"])});}
    return true;
}
bool validateHunterAmmunition(const Dictionary& data,String& error) {
    const auto action=wm::ManagementAction(int64_t(data["action"]));
    const bool apply=action==wm::ManagementAction::HunterAmmunitionApply,choices=action==wm::ManagementAction::HunterAmmunitionCandidates;
    const auto integer=[](const Dictionary& row,const char* key,int64_t low,int64_t high){return row.has(key) && row[key].get_type()==Variant::INT && int64_t(row[key])>=low && int64_t(row[key])<=high;};
    if(data.size()!=(apply?11:choices?3:1)){error="Invalid ammunition request fields";return false;}
    if(choices && (!integer(data,"item_type",39,39) || !integer(data,"item_subtype",0,INT16_MAX))){error="Invalid ammunition candidate type";return false;}
    if(!apply)return true;
    if(!integer(data,"operation",1,5) || !integer(data,"index",-1,INT32_MAX) || !integer(data,"item_id",-1,INT32_MAX) ||
       !integer(data,"amount",-1,5000) || !integer(data,"item_type",-1,39) || !integer(data,"item_subtype",-1,INT16_MAX) ||
       !integer(data,"material_class",-1,INT16_MAX) || !integer(data,"mattype",-1,INT16_MAX) || !integer(data,"matindex",-1,INT32_MAX) ||
       !data.has("expected") || data["expected"].get_type()!=Variant::ARRAY){error="Invalid ammunition edit";return false;}
    const Array specs=data["expected"];
    for(int64_t i=0;i<specs.size();++i){
        if(specs[i].get_type()!=Variant::DICTIONARY){error="Invalid ammunition snapshot";return false;}
        const Dictionary row=specs[i];
        if(row.size()!=8 || !integer(row,"item_type",39,39) || !integer(row,"item_subtype",0,INT16_MAX) ||
           !integer(row,"material_class",-1,INT16_MAX) || !integer(row,"mattype",-1,INT16_MAX) || !integer(row,"matindex",-1,INT32_MAX) ||
           !integer(row,"amount",0,INT32_MAX) || !integer(row,"flags",0,3) || !row.has("assigned") || row["assigned"].get_type()!=Variant::PACKED_INT32_ARRAY){error="Invalid ammunition snapshot fields";return false;}
        const PackedInt32Array assigned=row["assigned"];int32_t prior=-1;
        for(int64_t j=0;j<assigned.size();++j){if(assigned[j]<=prior){error="Invalid ammunition assignments";return false;}prior=assigned[j];}
    }
    const int64_t op=data["operation"],index=data["index"],item=data["item_id"],amount=data["amount"],type=data["item_type"],subtype=data["item_subtype"],category=data["material_class"],mat=data["mattype"],matindex=data["matindex"];
    if((op==3?index!=-1:(index<0 || index>=specs.size())) || (op==1?amount<0:amount!=-1) || (op==5?item<0:item!=-1) ||
       (op==3?(type!=39 || subtype<0):(type!=-1 || subtype!=-1)) || (op!=2 && (category!=-1 || mat!=-1 || matindex!=-1))){error="Invalid ammunition operation fields";return false;}
    return true;
}
bool readHunterAmmunition(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));auto& q=request.hunterAmmunition;
    if(request.action==wm::ManagementAction::HunterAmmunitionRead)return true;
    q.itemType=int16_t(int64_t(data["item_type"]));q.itemSubtype=int16_t(int64_t(data["item_subtype"]));
    if(request.action==wm::ManagementAction::HunterAmmunitionCandidates)return true;
    q.operation=wm::HunterAmmunitionOperation(int64_t(data["operation"]));q.index=int32_t(int64_t(data["index"]));q.itemId=int32_t(int64_t(data["item_id"]));q.amount=int32_t(int64_t(data["amount"]));
    q.materialClass=int16_t(int64_t(data["material_class"]));q.matType=int16_t(int64_t(data["mattype"]));q.matIndex=int32_t(int64_t(data["matindex"]));
    const Array specs=data["expected"];
    for(int64_t i=0;i<specs.size();++i){const Dictionary row=specs[i];wm::HunterAmmunitionSpec v;
        v.itemType=int16_t(int64_t(row["item_type"]));v.itemSubtype=int16_t(int64_t(row["item_subtype"]));v.materialClass=int16_t(int64_t(row["material_class"]));
        v.matType=int16_t(int64_t(row["mattype"]));v.matIndex=int32_t(int64_t(row["matindex"]));v.amount=int32_t(int64_t(row["amount"]));v.flags=uint32_t(int64_t(row["flags"]));
        const PackedInt32Array assigned=row["assigned"];for(int64_t j=0;j<assigned.size();++j)v.assigned.push_back(assigned[j]);q.expected.push_back(std::move(v));}
    return true;
}
bool validateStandingOrders(const Dictionary& data,String& error) {
    const bool set=int64_t(data["action"])==int64_t(wm::ManagementAction::StandingOrdersSet);
    if(data.size()!=(set?5:2) || !data.has("category") || data["category"].get_type()!=Variant::INT || (int64_t(data["category"])<0 || int64_t(data["category"])>6 || int64_t(data["category"])==5)){error="Invalid standing orders category";return false;}
    if(set){
        for(const char* key:{"setting_id","expected_value","value"})if(!data.has(key) || data[key].get_type()!=Variant::INT){error="Invalid standing orders value";return false;}
        const int64_t id=data["setting_id"],expected=data["expected_value"],value=data["value"];
        const int64_t category=data["category"];
        if(id<0 || id>=(category==0?11:category==1 || category==4?6:category==6?7:10) || expected<0 || value<0 || expected>(category==3 || category==4 || (category==0 && id==0)?2:category==6 && id==0?3:1) || value>(category==3 || category==4 || (category==0 && id==0)?2:category==6 && id==0?3:1)){error="Invalid standing orders edit";return false;}
    }
    return true;
}
bool readStandingOrders(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));request.standingOrders.category=uint8_t(int64_t(data["category"]));
    if(request.action==wm::ManagementAction::StandingOrdersSet)request.standingOrders={uint8_t(int64_t(data["category"])),int32_t(int64_t(data["setting_id"])),int8_t(int64_t(data["expected_value"])),int8_t(int64_t(data["value"]))};
    return true;
}
bool validateWorkDetailSettings(const Dictionary& data,String& error) {
    const bool toggle=int64_t(data["action"])==int64_t(wm::ManagementAction::WorkDetailSettingsToggle);
    if(data.size()!=(toggle?4:3) || !data.has("detail_index") || !data.has("expected_revision") ||
       data["detail_index"].get_type()!=Variant::INT || data["expected_revision"].get_type()!=Variant::INT ||
       int64_t(data["detail_index"])<0 || int64_t(data["detail_index"])>=128 || int64_t(data["expected_revision"])<=0) {error="Invalid work-detail settings authority";return false;}
    if(toggle){
        if(!data.has("setting_id") || data["setting_id"].get_type()!=Variant::INT){error="Invalid setting identity";return false;}
        const int64_t id=data["setting_id"];
        if(!((id>=-13 && id<=-2) || (id>=1 && id<=93))){error="Invalid setting identity";return false;}
    }
    return true;
}
bool readWorkDetailSettings(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));
    request.workDetailSettings={int32_t(int64_t(data["detail_index"])),uint64_t(int64_t(data["expected_revision"])),data.has("setting_id")?int32_t(int64_t(data["setting_id"])):-1};return true;
}
bool validateWorkDetailWorkers(const Dictionary& data,String& error) {
    if(data.size()!=5 || !data.has("detail_index") || !data.has("expected_revision") || !data.has("sorts") || !data.has("query_bytes") ||
       data["detail_index"].get_type()!=Variant::INT || data["expected_revision"].get_type()!=Variant::INT ||
       data["sorts"].get_type()!=Variant::ARRAY || data["query_bytes"].get_type()!=Variant::PACKED_BYTE_ARRAY) {error="Invalid work-detail worker fields";return false;}
    const int64_t index=data["detail_index"],revision=data["expected_revision"];const PackedByteArray bytes=data["query_bytes"];const Array sorts=data["sorts"];
    if(index<0 || index>=128 || revision<=0 || sorts.is_empty() || sorts.size()>65536 || bytes.size()>128 || bytes.has(0)) {error="Invalid work-detail worker query";return false;}
    std::array<int8_t,4> directions{{-1,-1,-1,-1}};
    for(int64_t i=0;i<sorts.size();++i) {
        if(sorts[i].get_type()!=Variant::DICTIONARY){error="Invalid work-detail sort";return false;}
        const Dictionary sort=sorts[i];
        if(sort.size()!=2 || !sort.has("column") || !sort.has("descending") || sort["column"].get_type()!=Variant::INT || sort["descending"].get_type()!=Variant::BOOL){error="Invalid work-detail sort fields";return false;}
        const int64_t column=sort["column"];const bool reverse=sort["descending"];
        if(column<0 || column>3 || (directions[size_t(column)]!=-1 && directions[size_t(column)]!=int8_t(reverse))){error="Invalid work-detail sort direction";return false;}
        directions[size_t(column)]=int8_t(reverse);
    }
    return true;
}
bool readWorkDetailWorkers(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::WorkDetailWorkersQuery;
    auto& query=request.workDetailWorkers;
    query.detailIndex=int32_t(int64_t(data["detail_index"]));query.expectedRevision=uint64_t(int64_t(data["expected_revision"]));
    query.sorts.clear();const Array sorts=data["sorts"];
    for(int64_t i=0;i<sorts.size();++i){const Dictionary sort=sorts[i];query.sorts.push_back({wm::WorkDetailWorkerSort(int64_t(sort["column"])),bool(sort["descending"])});}
    const PackedByteArray bytes=data["query_bytes"];for(int64_t i=0;i<bytes.size();++i)query.queryBytes.push_back(bytes[i]);
    return true;
}
bool creatureInteger(const Dictionary& data,const char* key,int64_t low,int64_t high) {
    return data.has(key) && data[key].get_type()==Variant::INT && int64_t(data[key])>=low && int64_t(data[key])<=high;
}
bool creatureIdentity(const Dictionary& data) {
    return data.size()==2 && creatureInteger(data,"kind",0,1) && creatureInteger(data,"id",0,INT32_MAX);
}
bool validateCreatureRows(const Dictionary& data,String& error) {
    if(data.size()!=4 || !creatureInteger(data,"tab",1,3) || !creatureInteger(data,"columns",3,30) ||
       !data.has("targets") || data["targets"].get_type()!=Variant::ARRAY) {error="Invalid creature row fields";return false;}
    const Array targets=data["targets"];
    if(targets.is_empty() || targets.size()>64){error="Invalid creature row bounds";return false;}
    for(int64_t i=0;i<targets.size();++i) {
        if(targets[i].get_type()!=Variant::DICTIONARY){error="Invalid creature identity";return false;}
        const Dictionary target=targets[i];
        if(!creatureIdentity(target) || (int64_t(data["tab"])==3 && int64_t(target["kind"])!=0)){error="Invalid creature identity";return false;}
        for(int64_t j=0;j<i;++j){const Dictionary previous=targets[j];if(previous["kind"]==target["kind"] && previous["id"]==target["id"]){error="Duplicate creature identity";return false;}}
    }
    return true;
}
bool readCreatureRows(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::CreatureListRowsRead;auto& q=request.creatureListRows;
    q.tab=wm::CreatureListTab(int64_t(data["tab"]));q.columns=uint16_t(int64_t(data["columns"]));
    const Array targets=data["targets"];for(int64_t i=0;i<targets.size();++i){const Dictionary v=targets[i];q.targets.push_back({wm::CreatureListKind(int64_t(v["kind"])),int32_t(int64_t(v["id"]))});}return true;
}
bool validatePetAction(const Dictionary& data,String& error) {
    if(data.size()!=5 || !data.has("target") || data["target"].get_type()!=Variant::DICTIONARY ||
       !creatureInteger(data,"expected_revision",1,INT64_MAX) || !creatureInteger(data,"pet_action",0,5) ||
       !data.has("desired") || data["desired"].get_type()!=Variant::BOOL){error="Invalid pet edit fields";return false;}
    const Dictionary target=data["target"];const int64_t action=data["pet_action"];
    if(!creatureIdentity(target) || action==3 || (int64_t(target["kind"])==1 && action!=1)){error="Invalid pet edit target";return false;}return true;
}
bool readPetAction(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::PetActionApply;const Dictionary target=data["target"];
    request.petAction={{wm::CreatureListKind(int64_t(target["kind"])),int32_t(int64_t(target["id"]))},uint64_t(int64_t(data["expected_revision"])),wm::PetAction(int64_t(data["pet_action"])),bool(data["desired"])};return true;
}
bool validatePetTrainers(const Dictionary& data,String& error) {
    if(data.size()!=5 || !creatureInteger(data,"animal_id",0,INT32_MAX) || !creatureInteger(data,"expected_revision",1,INT64_MAX) ||
       !creatureInteger(data,"columns",3,30) || !data.has("unit_ids") || data["unit_ids"].get_type()!=Variant::PACKED_INT32_ARRAY){error="Invalid pet trainer fields";return false;}
    const PackedInt32Array ids=data["unit_ids"];if(ids.size()>64){error="Invalid pet trainer bounds";return false;}
    for(int64_t i=0;i<ids.size();++i){if(ids[i]<0){error="Invalid trainer identity";return false;}for(int64_t j=0;j<i;++j)if(ids[i]==ids[j]){error="Duplicate trainer identity";return false;}}return true;
}
bool readPetTrainers(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::PetTrainersRead;auto& q=request.petTrainers;
    q.animalId=int32_t(int64_t(data["animal_id"]));q.expectedRevision=uint64_t(int64_t(data["expected_revision"]));q.columns=uint16_t(int64_t(data["columns"]));
    const PackedInt32Array ids=data["unit_ids"];for(int64_t i=0;i<ids.size();++i)q.unitIds.push_back(ids[i]);return true;
}
bool validatePetTrainer(const Dictionary& data,String& error) {
    if(data.size()!=5 || !creatureInteger(data,"animal_id",0,INT32_MAX) || !creatureInteger(data,"expected_revision",1,INT64_MAX) ||
       !creatureInteger(data,"mode",0,3) || !creatureInteger(data,"trainer_id",-1,INT32_MAX) ||
       (int64_t(data["mode"])==3 ? int64_t(data["trainer_id"])<0 : int64_t(data["trainer_id"])!=-1)){error="Invalid pet trainer edit";return false;}return true;
}
bool readPetTrainer(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::PetTrainerApply;
    request.petTrainer={int32_t(int64_t(data["animal_id"])),uint64_t(int64_t(data["expected_revision"])),wm::PetTrainerMode(int64_t(data["mode"])),int32_t(int64_t(data["trainer_id"]))};return true;
}
bool validatePetKnowledge(const Dictionary& data,String& error) {
    if(data.size()!=4 || !creatureInteger(data,"expected_revision",0,INT64_MAX) || !creatureInteger(data,"offset",0,32767) ||
       !creatureInteger(data,"limit",1,64) || (int64_t(data["offset"])>0 && int64_t(data["expected_revision"])==0)){error="Invalid pet knowledge page";return false;}return true;
}
bool readPetKnowledge(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::PetKnowledgeRead;
    request.petKnowledge={uint64_t(int64_t(data["expected_revision"])),uint32_t(int64_t(data["offset"])),uint16_t(int64_t(data["limit"]))};return true;
}
bool validateCreatureList(const Dictionary& data,String& error) {
    if(data.size()!=5 || !data.has("tab") || !data.has("sort") || !data.has("descending") || !data.has("query_bytes") ||
       data["tab"].get_type()!=Variant::INT || data["sort"].get_type()!=Variant::INT ||
       data["descending"].get_type()!=Variant::BOOL || data["query_bytes"].get_type()!=Variant::PACKED_BYTE_ARRAY) {
        error="Invalid creature list fields";return false;
    }
    const int64_t tab=data["tab"],sort=data["sort"];const PackedByteArray bytes=data["query_bytes"];
    if(tab<1 || tab>3 || sort<0 || sort>5 || sort==3 || (sort==5 && tab!=1) || bytes.size()>128 || bytes.has(0)) {
        error="Invalid creature list query";return false;
    }
    return true;
}
bool readCreatureList(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::CreatureListQuery;
    request.creatureList.tab=wm::CreatureListTab(int64_t(data["tab"]));
    request.creatureList.sort=wm::CreatureListSort(int64_t(data["sort"]));
    request.creatureList.descending=bool(data["descending"]);
    const PackedByteArray bytes=data["query_bytes"];
    for(int64_t i=0;i<bytes.size();++i)request.creatureList.queryBytes.push_back(bytes[i]);
    return true;
}
bool validateResidents(const Dictionary& data,String& error) {
    if(data.size()!=4 || !data.has("sort") || !data.has("descending") || !data.has("query_bytes") ||
       data["sort"].get_type()!=Variant::INT || data["descending"].get_type()!=Variant::BOOL ||
       data["query_bytes"].get_type()!=Variant::PACKED_BYTE_ARRAY) {error="Invalid residents query fields";return false;}
    const int64_t sort=data["sort"];const PackedByteArray bytes=data["query_bytes"];
    if(sort<0 || sort>4 || bytes.size()>128 || bytes.has(0)) {error="Invalid residents query";return false;}
    return true;
}
bool validateResidentsRows(const Dictionary& data,String& error) {
    const bool detail=int64_t(data["action"])==int64_t(wm::ManagementAction::WorkDetailRowsRead);
    if(data.size()!=(detail?6:4) || !data.has("unit_ids") || !data.has("columns") || !data.has("show_gender") ||
       data["unit_ids"].get_type()!=Variant::PACKED_INT32_ARRAY || data["columns"].get_type()!=Variant::INT ||
       data["show_gender"].get_type()!=Variant::BOOL) {error="Invalid residents row fields";return false;}
    if(detail && (!data.has("detail_index") || !data.has("expected_revision") || data["detail_index"].get_type()!=Variant::INT ||
        data["expected_revision"].get_type()!=Variant::INT || int64_t(data["detail_index"])<0 || int64_t(data["detail_index"])>=128 || int64_t(data["expected_revision"])<=0)) {error="Invalid work detail row authority";return false;}
    const PackedInt32Array ids=data["unit_ids"];const int64_t columns=data["columns"];
    if(ids.is_empty() || ids.size()>64 || columns<3 || columns>30) {error="Invalid residents row bounds";return false;}
    for(int64_t i=0;i<ids.size();++i) {
        if(ids[i]<0) {error="Invalid resident identity";return false;}
        for(int64_t j=0;j<i;++j)if(ids[i]==ids[j]) {error="Duplicate resident identity";return false;}
    }
    return true;
}
bool readResidentsRows(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction(int64_t(data["action"]));
    if(request.action==wm::ManagementAction::WorkDetailRowsRead){request.residentsRows.detailIndex=int32_t(int64_t(data["detail_index"]));request.residentsRows.expectedRevision=uint64_t(int64_t(data["expected_revision"]));}
    request.residentsRows.columns=uint16_t(int64_t(data["columns"]));request.residentsRows.showGender=bool(data["show_gender"]);
    const PackedInt32Array ids=data["unit_ids"];
    for(int64_t i=0;i<ids.size();++i)request.residentsRows.unitIds.push_back(ids[i]);
    return true;
}
bool readResidents(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::ResidentsQuery;
    request.residents.sort=wm::ResidentsSort(int64_t(data["sort"]));request.residents.descending=bool(data["descending"]);
    const PackedByteArray bytes=data["query_bytes"];
    for(int64_t i=0;i<bytes.size();++i)request.residents.queryBytes.push_back(bytes[i]);
    return true;
}
bool validateCreatureAnimal(const Dictionary& data,String& error) {
    if(data.size()!=5 || !data.has("assigned") || data["assigned"].get_type()!=Variant::BOOL || !data.has("unit_id") || !data.has("animal_id") || !data.has("expected_revision") ||
       data["unit_id"].get_type()!=Variant::INT || data["animal_id"].get_type()!=Variant::INT || data["expected_revision"].get_type()!=Variant::INT) {
        error="Invalid creature animal fields";return false;
    }
    const int64_t unit=data["unit_id"],occupation=data["animal_id"],revision=data["expected_revision"];
    if(unit<0 || unit>INT32_MAX || occupation<0 || occupation>INT32_MAX || revision<=0) {
        error="Invalid creature animal identity or revision";return false;
    }
    return true;
}
bool readCreatureAnimal(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::CreatureAnimalEdit;
    request.creatureAnimal={int32_t(int64_t(data["unit_id"])),int32_t(int64_t(data["animal_id"])),uint64_t(int64_t(data["expected_revision"])),bool(data["assigned"])};return true;
}
bool validateCreatureKnowledge(const Dictionary& data,String& error) {
    if(data.size()!=4 || !data.has("unit_id") || !data.has("kind") || !data.has("id") ||
       data["unit_id"].get_type()!=Variant::INT || data["kind"].get_type()!=Variant::INT || data["id"].get_type()!=Variant::INT) {
        error="Invalid creature knowledge fields";return false;
    }
    const int64_t unit=data["unit_id"],kind=data["kind"],id=data["id"];
    if(unit<0 || unit>INT32_MAX || kind<14 || kind>17 || id<0 || id>INT32_MAX) {
        error="Invalid creature knowledge identity";return false;
    }
    return true;
}
bool readCreatureKnowledge(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::CreatureKnowledgeRead;
    request.creatureKnowledge={int32_t(int64_t(data["unit_id"])),int32_t(int64_t(data["kind"])),int32_t(int64_t(data["id"]))};return true;
}
bool validateCreatureFollow(const Dictionary& data,String& error) {
    if(data.size()!=2 || !data.has("unit_id") || data["unit_id"].get_type()!=Variant::INT) {
        error="Creature follow requires only action and unit_id";return false;
    }
    const int64_t id=data["unit_id"];
    if(id<0 || id>INT32_MAX){error="Invalid creature follow identity";return false;}
    return true;
}
bool readCreatureFollow(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::CreatureLocate;request.creatureUnitId=int64_t(data["unit_id"]);return true;
}
bool readCreatureSheetLocation(const Dictionary& data,wm::ManagementRequest& request,String&) {
    request.action=wm::ManagementAction::CreatureSheetLocate;request.creatureUnitId=int64_t(data["unit_id"]);return true;
}
bool validateCreatureHeader(const Dictionary& data,String& error) {
    const bool edit=int64_t(data["action"])==int64_t(wm::ManagementAction::CreatureHeaderEdit);
    if(data.size()!=(edit?5:2) || !data.has("unit_id") || data["unit_id"].get_type()!=Variant::INT ||
       (edit && (!data.has("profession") || data["profession"].get_type()!=Variant::BOOL ||
        !data.has("expected_revision") || data["expected_revision"].get_type()!=Variant::INT ||
        !data.has("name") || data["name"].get_type()!=Variant::STRING))) {
        error="Invalid creature header fields";return false;
    }
    return true;
}
bool readCreatureHeader(const Dictionary& data,wm::ManagementRequest& request,String& error) {
    const int64_t id=data["unit_id"],revision=data.get("expected_revision",0);
    const String name=data.get("name",String());
    const auto utf8=name.utf8();
    if(id<0 || id>INT32_MAX || revision<0 || utf8.length()>90 ||
       (int64_t(data["action"])==int64_t(wm::ManagementAction::CreatureHeaderEdit) && !revision)) {
        error="Invalid creature header values";return false;
    }
    request.action=wm::ManagementAction(int64_t(data["action"]));
    request.creatureHeader={int32_t(id),bool(data.get("profession",false)),uint64_t(revision),std::string(utf8.get_data(),utf8.length())};
    return true;
}
bool validateCreatureExpel(const Dictionary& data,String& error) {
    const bool apply=int64_t(data["action"])==int64_t(wm::ManagementAction::CreatureExpelApply);
    if(data.size()!=(apply?4:2) || !data.has("unit_id") || data["unit_id"].get_type()!=Variant::INT ||
       (apply && (!data.has("destination_id") || data["destination_id"].get_type()!=Variant::INT ||
                  !data.has("expected_unit_ids") || data["expected_unit_ids"].get_type()!=Variant::ARRAY))) {
        error="Invalid creature expel fields";return false;
    }
    return true;
}
bool readCreatureExpel(const Dictionary& data,wm::ManagementRequest& request,String& error) {
    const int64_t id=data["unit_id"],destination=data.get("destination_id",-1);
    if(id<0 || id>INT32_MAX || destination < -1 || destination>INT32_MAX) {error="Invalid creature expel identity";return false;}
    request.action=wm::ManagementAction(int64_t(data["action"]));
    auto& e=request.creatureExpel;e.unitId=int32_t(id);e.destinationId=int32_t(destination);
    if(request.action==wm::ManagementAction::CreatureExpelApply) {
        const Array ids=data["expected_unit_ids"];int64_t previous=-1;bool selected=false;
        if(ids.is_empty() || ids.size()>4096) {error="Invalid creature expel group size";return false;}
        for(int i=0;i<ids.size();++i) {
            if(ids[i].get_type()!=Variant::INT) {error="Invalid creature expel group type";return false;}
            const int64_t member=ids[i];
            if(member<=previous || member>INT32_MAX) {error="Invalid creature expel group order";return false;}
            previous=member;selected|=member==id;e.expectedUnitIds.push_back(int32_t(member));
        }
        if(!selected) {error="Creature expel selected unit missing";return false;}
    }
    return true;
}
struct ManagementCodec {
    const char* domain;
    bool (*validate)(const Dictionary&, String&);
    bool (*read)(const Dictionary&, wm::ManagementRequest&, String&);
};
const ManagementCodec managementCodecs[] = {
    {"construction", management::validateConstructionShape, management::readConstruction},
    {"areas", management::validateAreaShape, management::readArea},
    {"production", management::validateProductionShape, management::readProduction},
    {"work_orders", management::validateWorkOrderShape, management::readWorkOrder},
    {"citizens", management::validateCitizenShape, management::readCitizen},
    {"reports", management::validateReportShape, management::readReport},
    {"agreements", management::validateAgreementShape, management::readAgreement},
    {"trade", management::validateTradeShape, management::readTrade},
    {"hover", validateHover, readHover},
    {"selection",management::validateSelectionShape,management::readSelection},
    {"selection_art",management::validateSelectionArtShape,management::readSelectionArt},
    {"creature_header",validateCreatureHeader,readCreatureHeader},
    {"creature_follow",validateCreatureFollow,readCreatureFollow},
    {"creature_sheet_location",validateCreatureFollow,readCreatureSheetLocation},
    {"creature_workshop",validateCreatureWorkshop,readCreatureWorkshop},
    {"creature_location",validateCreatureLocation,readCreatureLocation},
    {"creature_animal",validateCreatureAnimal,readCreatureAnimal},
    {"creature_list",validateCreatureList,readCreatureList},
    {"creature_list_rows",validateCreatureRows,readCreatureRows},
    {"pet_action",validatePetAction,readPetAction},
    {"pet_trainers",validatePetTrainers,readPetTrainers},
    {"pet_trainer",validatePetTrainer,readPetTrainer},
    {"pet_knowledge",validatePetKnowledge,readPetKnowledge},
    {"residents",validateResidents,readResidents},
    {"work_detail_workers",validateWorkDetailWorkers,readWorkDetailWorkers},
    {"residents_rows",validateResidentsRows,readResidentsRows},
    {"work_detail_rows",validateResidentsRows,readResidentsRows},
    {"work_detail_settings",validateWorkDetailSettings,readWorkDetailSettings},
    {"hunter_ammunition",validateHunterAmmunition,readHunterAmmunition},
    {"depot_goods",validateDepotGoods,readDepotGoods},
    {"trade_catalog",validateTradeCatalog,readTradeCatalog},
    {"trade_draft",validateTradeDraft,readTradeDraft},
    {"trade_session",validateTradeSession,readTradeSession},
    {"stocks_menu",validateStocksMenu,readStocksMenu},
    {"display",validateDisplay,readDisplay},
    {"nobles",validateNobles,readNobles},
    {"places",validatePlaces,readPlaces},
    {"objects",validateObjects,readObjects},
    {"justice",validateJustice,readJustice},
    {"tasks",validateTasks,readTasks},
    {"stone_use",validateStoneUse,readStoneUse},
    {"kitchen_menu",validateKitchenMenu,readKitchenMenu},
    {"chores",validateChores,readChores},
    {"standing_orders",validateStandingOrders,readStandingOrders},
    {"residents_specialization",validateResidentsSpecialization,readResidentsSpecialization},
    {"residents_activity",validateResidentsActivity,readResidentsActivity},
    {"job_settings",validateJobSettings,readJobSettings},
    {"creature_knowledge",validateCreatureKnowledge,readCreatureKnowledge},
    {"creature_expel",validateCreatureExpel,readCreatureExpel},
};
}

int64_t Df3dWorld::management_request(const String& domain, const Dictionary& data) {
    const ManagementCodec* codec = nullptr;
    for (const auto& entry : managementCodecs) if (domain == entry.domain) { codec = &entry; break; }
    if (!codec) { lastError_ = "Unknown management domain"; return 0; }
    if (!data.has("action")) { lastError_ = "Missing management field: action"; return 0; }
    if (data["action"].get_type() != Variant::INT) { lastError_ = "Wrong management field type: action"; return 0; }
    const int64_t raw = data["action"];
    if (raw < 0 || raw > static_cast<int64_t>(wm::ManagementAction::PetKnowledgeRead)) {
        lastError_ = "Invalid management action"; return 0;
    }
    const auto action = static_cast<wm::ManagementAction>(raw);
    if (action != wm::ManagementAction::Catalog && domain != wm::managementDomain(action)) {
        lastError_ = "Management action does not match domain"; return 0;
    }
    // Defence in depth: retired actions currently fail the domain check above.
    if (!wm::isRuntimeAction(action)) { lastError_ = "Retired management action"; return 0; }
    if (action == wm::ManagementAction::Catalog) codec = &managementCodecs[0];
    if (!codec->validate(data, lastError_)) return 0;
    if (!managementClient_) { lastError_ = "Management bridge unavailable"; return 0; }
    wm::ManagementRequest request;
    if (!codec->read(data, request, lastError_)) return 0;
    const auto sequence = managementClient_->send(request);
    if (!sequence) lastError_ = String::utf8(managementClient_->lastError().c_str());
    else lastError_ = String();
    return int64_t(sequence);
}

int64_t Df3dWorld::construction_request(const Dictionary& data) { return management_request("construction", data); }
int64_t Df3dWorld::area_request(const Dictionary& data) { return management_request("areas", data); }
int64_t Df3dWorld::work_order_request(const Dictionary& data) { return management_request("work_orders", data); }
int64_t Df3dWorld::save_fortress(bool return_to_menu, const String& checkpoint_name) {
    if (!sessionClient_) { lastError_ = "DF session is unavailable"; return 0; }
    const auto seq = sessionClient_->sendSave(return_to_menu, checkpoint_name.utf8().get_data());
    if (!seq) lastError_ = String::utf8(sessionClient_->lastError().c_str());
    return int64_t(seq);
}

int64_t Df3dWorld::read_save_destinations(int64_t epoch) {
    if(!sessionClient_ || epoch<=0)return 0;
    const auto seq=sessionClient_->sendReadSaveDestinations(uint64_t(epoch));
    lastError_=seq?String():String::utf8(sessionClient_->lastError().c_str());return int64_t(seq);
}
int64_t Df3dWorld::quit_without_saving(int64_t epoch) {
    if(!sessionClient_ || epoch<=0)return 0;
    const auto seq=sessionClient_->sendQuitWithoutSaving(uint64_t(epoch));
    lastError_=seq?String():String::utf8(sessionClient_->lastError().c_str());return int64_t(seq);
}
int64_t Df3dWorld::save_return_explicit(int64_t epoch,int64_t receipt,int mode,const String& id,const PackedByteArray& name) {
    if(!sessionClient_ || epoch<=0 || receipt<=0 || mode<1 || mode>3)return 0;
    std::vector<uint8_t> bytes;
    if(!name.is_empty())bytes.assign(name.ptr(),name.ptr()+name.size());
    const auto seq=sessionClient_->sendSaveReturn(uint64_t(epoch),uint64_t(receipt),wm::SaveReturnMode(mode),id.utf8().get_data(),bytes);
    lastError_=seq?String():String::utf8(sessionClient_->lastError().c_str());return int64_t(seq);
}
int64_t Df3dWorld::save_fortress_bytes(const PackedByteArray& checkpoint_name) {
    if (!sessionClient_) { lastError_ = "DF session is unavailable"; return 0; }
    // Native text editing is byte-oriented and can leave incomplete UTF-8.
    // Preserve the bytes through validation instead of substituting characters.
    std::string name;
    if (!checkpoint_name.is_empty())
        name.assign(reinterpret_cast<const char*>(checkpoint_name.ptr()), checkpoint_name.size());
    const auto seq = sessionClient_->sendSave(false, name);
    if (!seq) lastError_ = String::utf8(sessionClient_->lastError().c_str());
    else lastError_ = String();
    return int64_t(seq);
}

}
