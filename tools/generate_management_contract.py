"""Generate neutral model enums and Godot names from the existing wire vocabulary.
Run with --check in builds; edit mirror.fbs, then regenerate deliberately.
"""
from pathlib import Path
import argparse
import re

ROOT = Path(__file__).resolve().parents[1]
ENUMS = ("PetAction", "PetOutcome", "PetTrainerMode", "CreatureListTab", "CreatureListKind", "CreatureListSort", "DisplayOutcome", "TradeItemDisposition", "TradeDraftOperation", "TradeSessionOutcome", "DepotGoodsCommitOutcome", "WellStatus", "MachineryStatus", "JusticeGraphKind", "JusticeCandidateColumn", "JusticeCaseResolution", "JusticeOutcome", "ObjectsOutcome", "NoblesOutcome", "PlacesOutcome", "TasksOutcome", "TasksOperation", "StocksMenuOutcome", "StocksFlagAction", "StoneUseOutcome", "KitchenMenuOutcome", "KitchenSortColumn", "ChoresOutcome", "ChoresOperation", "HunterAmmunitionOutcome", "HunterAmmunitionOperation", "StandingOrdersOutcome", "WorkDetailWorkerSort", "JobSettingsEditOutcome", "ResidentsSpecializationOutcome", "ResidentsSort", "WorkOrderPhase", "CreatureAnimalOutcome", "CreatureLocationOutcome", "CreatureWorkshopOutcome", "CreatureKnowledgeOutcome", "CreatureExpelOutcome", "CreatureHeaderOutcome", "ConstructionOutcome", "FarmEditOutcome", "FarmOperation", "ManagementAction", "ManagementStatus", "AreaKind", "AreaCandidateEntity", "AreaOperation", "LocationStaffAssignmentKind", "AreaRoomOutcome", "LocationEntryOutcome", "LocationEditOutcome", "LocationQuantityMode", "LocationNameMode", "LocationRecognitionState", "AlertOperation", "AlertView",
         "SelectionOperation", "SelectionKind", "SelectionSection", "CreatureSectionKind", "ReportView", "ReportTab", "ReportZoom")

DOMAINS = {
    "creature_list_rows": ("CreatureListRowsRead", "CreatureListRowsRead"),
    "pet_action": ("PetActionApply", "PetActionApply"),
    "pet_trainers": ("PetTrainersRead", "PetTrainersRead"),
    "pet_trainer": ("PetTrainerApply", "PetTrainerApply"),
    "pet_knowledge": ("PetKnowledgeRead", "PetKnowledgeRead"),
    "creature_list": ("CreatureListQuery", "CreatureListQuery"),
    "display": ("DisplayRead", "DisplayRemove"),
    "trade_draft": ("TradeDraftRead", "TradeDraftApply"),
    "trade_session": ("TradeSessionOpen", "TradeSessionClose"),
    "trade_catalog": ("TradeCatalogRead", "TradeCatalogRead"),
    "depot_goods": ("DepotGoodsRead", "DepotGoodsCommit"),
    "selection_art": ("SelectionArtRead", "SelectionArtApply"),
    "selection": ("Selection", "Selection"),
    "justice": ("JusticeRead", "JusticeIntelligenceGraphRead"),
    "objects": ("ObjectsRead", "ObjectsLocate"),
    "nobles": ("NoblesRead", "NoblesSymbolsRetire"),
    "places": ("PlacesRead", "PlacesApply"),
    "tasks": ("TasksRead", "TasksApply"),
    "stocks_menu": ("StocksMenuRead", "StocksItemApply"),
    "stone_use": ("StoneUseRead", "StoneUseApply"),
    "kitchen_menu": ("KitchenRead", "KitchenApply"),
    "chores": ("ChoresRead", "ChoresApply"),
    "hunter_ammunition": ("HunterAmmunitionRead", "HunterAmmunitionApply"),
    "standing_orders": ("StandingOrdersRead", "StandingOrdersSet"),
    "work_detail_settings": ("WorkDetailSettingsRead", "WorkDetailSettingsToggle"),
    "work_detail_workers": ("WorkDetailWorkersQuery", "WorkDetailWorkersQuery"),
    "job_settings": ("JobSettingsRead", "JobSettingsApply"),
    "residents_activity": ("ResidentsActivityRead", "ResidentsActivityRead"),
    "residents_specialization": ("ResidentsSpecialize", "ResidentsSpecialize"),
    "residents": ("ResidentsQuery", "ResidentsQuery"),
    "work_detail_rows": ("WorkDetailRowsRead", "WorkDetailRowsRead"),
    "residents_rows": ("ResidentsRowsRead", "ResidentsRowsRead"),
    "creature_animal": ("CreatureAnimalEdit", "CreatureAnimalEdit"),
    "creature_location": ("CreatureLocationRemove", "CreatureLocationRemove"),
    "creature_workshop": ("CreatureWorkshopRemove", "CreatureWorkshopRemove"),
    "creature_knowledge": ("CreatureKnowledgeRead", "CreatureKnowledgeRead"),
    "creature_expel": ("CreatureExpelRead", "CreatureExpelApply"),
    "creature_sheet_location": ("CreatureSheetLocate", "CreatureSheetLocate"),
    "creature_follow": ("CreatureLocate", "CreatureLocate"),
    "creature_header": ("CreatureHeaderRead", "CreatureHeaderEdit"),
    "hover": ("WorldHover", "WorldHover"),
    "construction": ("Catalog", "RemoveConstruction"),
    "areas": ("AreaCatalog", "AreaCandidates"),
    "production": ("ProductionList", "FarmEdit"),
    "work_orders": ("WorkOrderList", "WorkOrderCatalog"),
    "citizens": ("CitizenList", "WorkDetailMode"),
    "reports": ("ReportList", "ReportInspect"),
    "agreements": ("AgreementList", "AgreementInspect"),
    "trade": ("TradeList", "TradeBring"),
}
RETIRED = {
    "trade_exchange": ("TradeExchangeOpen", "TradeExchangeClose"),
    "stocks": ("StocksOpen", "StocksClose"),
    "appointments": ("AppointmentsOpen", "AppointmentsBack"),
    "kitchen": ("KitchenOpen", "KitchenClose"),
    "alert": ("Alert", "Alert"),
}
UNROUTED = {"CreatureInspect"}

def outputs():
    source = (ROOT / "schema/mirror.fbs").read_text(encoding='utf-8')
    values = {}
    for name in ENUMS:
        body = re.search(r"enum " + name + r"\s*:\s*uint8\s*\{([^}]+)\}", source).group(1)
        rows, value = [], 0
        for entry in body.split(","):
            parts = entry.strip().split("=")
            if len(parts) == 2: value = int(parts[1].strip(), 0)
            rows.append((parts[0].strip(), value)); value += 1
        values[name] = rows
    cpp = "// Generated by tools/generate_management_contract.py. Do not edit.\n#pragma once\n#include <cstdint>\nnamespace wm {\n"
    checks = "// Generated exhaustive model/wire correspondence checks.\n"
    gd = "# Generated by tools/generate_management_contract.py. Do not edit.\nextends RefCounted\n"
    for name, rows in values.items():
        cpp += "enum class " + name + " : uint8_t {\n" + "".join(f"  {n} = {v},\n" for n,v in rows) + "};\n"
        gd += "enum " + name + " {\n" + "".join(f"\t{n} = {v},\n" for n,v in rows) + "}\n"
        checks += "".join(f"static_assert(static_cast<int>(wm::{name}::{n}) == static_cast<int>(df3d::mirror::{name}::{n}));\n" for n,v in rows)
        checks += f"static_assert(sizeof(df3d::mirror::EnumValues{name}()) / sizeof(df3d::mirror::{name}) == {len(rows)});\n"
    # Semantic mutation policy is centralized here and emitted with named values.
    mutations=("PetActionApply","PetTrainerApply","DisplayCommit","DisplayRemove","TradeSessionGift","TradeSessionSeize","TradeSessionDismiss","TradeSessionExchange","TradeDraftApply","TradeSessionOpen","TradeSessionClose","DepotGoodsCommit","SelectionArtApply","JusticeInterrogate","JusticeConvict","NoblesSymbolsRetire","NoblesSymbolsApply","NoblesSymbolNameEdit","NoblesSymbolsContinue","NoblesAccounting","NoblesCommit","PlacesApply","TasksApply","StocksItemApply","StocksGroupApply","StoneUseApply","KitchenApply","ChoresApply","HunterAmmunitionApply","StandingOrdersSet","WorkDetailSettingsToggle","JobSettingsApply","ResidentsSpecialize","CreatureAnimalEdit","CreatureLocationRemove","CreatureWorkshopRemove","CreatureExpelApply","CreatureHeaderEdit","Place","Remove","RemoveConstruction","AreaCreate","AreaUpdate","AreaDelete","AreaLink",
        "ProductionQueue","ProductionJobEdit","FarmEdit","WorkOrderCreate","WorkOrderUpdate",
        "WorkOrderDelete","WorkOrderCondition","WorkDetailMembership","WorkDetailMode","WorkDetailCreate","WorkDetailDelete",
        "WorkDetailEdit","CitizenWorkScope","DismissAlert","TradeUpdate","TradeBring")
    if not set(mutations) <= {n for n,v in values["ManagementAction"]}:
        raise SystemExit("Mutation policy contains an unknown ManagementAction")
    actions = dict(values["ManagementAction"])
    def members(ranges):
        return {domain: {n for n, v in actions.items() if actions[first] <= v <= actions[last]}
                for domain, (first, last) in ranges.items()}
    domains, retired = members(DOMAINS), members(RETIRED)
    domains["trade_session"].update(("TradeSessionExchange","TradeSessionDismiss","TradeSessionGift","TradeSessionSeize"))
    domains["construction"].add("ConstructionMaterials")
    domains["citizens"].update({"WorkDetailCreate", "WorkDetailDelete", "WorkDetailEdit", "CitizenWorkScope"})
    domains["reports"].update({"PrepareAlertDismissal", "DismissAlert"})
    partitions = [*domains.values(), *retired.values(), UNROUTED]
    if not all(sum(n in group for group in partitions) == 1 for n in actions):
        raise SystemExit("Every ManagementAction must belong to exactly one domain, retired range, or UNROUTED")
    if "Catalog" in mutations:
        raise SystemExit("Catalog must not be a mutation")
    if not all(sum(n in group for group in domains.values()) == 1 for n in mutations):
        raise SystemExit("Every mutation must belong to exactly one runtime domain")
    runtime = set(actions) - set().union(*retired.values())
    cpp += "constexpr bool isRuntimeAction(ManagementAction action) {\n  switch (action) {\n"
    cpp += "".join(f"  case ManagementAction::{n}: return true;\n" for n in actions if n in runtime)
    cpp += "  default: return false;\n  }\n}\n"
    cpp += "constexpr const char* managementDomain(ManagementAction action) {\n  switch (action) {\n"
    for domain, names in domains.items():
        cpp += "".join(f'  case ManagementAction::{n}: return "{domain}";\n' for n in actions if n in names)
    cpp += '  default: return "";\n  }\n}\n'
    cpp += "constexpr bool isMutationAction(ManagementAction action) {\n  switch (action) {\n"
    cpp += "".join(f"  case ManagementAction::{n}: return true;\n" for n in actions if n in mutations)
    cpp += "  default: return false;\n  }\n}\n} // namespace wm\n"
    checks += "".join(f"static_assert(wm::isRuntimeAction(wm::ManagementAction::{n}) == df3d::mirror::runtimeManagementAction(df3d::mirror::ManagementAction::{n}));\n" for n in actions)
    checks += "".join(f"static_assert(wm::isMutationAction(wm::ManagementAction::{n}) == df3d::mirror::mutatingManagementAction(df3d::mirror::ManagementAction::{n}));\n" for n in actions)
    gd += "\nstatic func domain_of(action: int) -> String:\n\tmatch action:\n"
    for domain, names in domains.items():
        gd += "\t\t" + ", ".join("ManagementAction." + n for n in actions if n in names) + f': return "{domain}"\n'
    gd += '\treturn ""\n'
    gd += "\nstatic func is_runtime(action: int) -> bool:\n\treturn action in [" + ", ".join("ManagementAction." + n for n in actions if n in runtime) + "]\n"
    gd += "\nstatic func is_mutation(action: int) -> bool:\n\treturn action in [" + ", ".join("ManagementAction."+n for n in mutations) + "]\n"

    return {"worldmodel/include/wm/management_enums.h":cpp,
            "worldmodel/src/management_enum_checks.inc":checks,
            "presentations/godot/project/scripts/management_contract.gd":gd}

def main():
    parser=argparse.ArgumentParser();parser.add_argument("--check",action="store_true");args=parser.parse_args()
    for name, content in outputs().items():
        path=ROOT/name
        if args.check:
            if not path.exists() or path.read_text(encoding='utf-8')!=content: raise SystemExit(f"Stale management contract: {name}; run tools/generate_management_contract.py")
        else: path.write_text(content, encoding="utf-8", newline="\n")
    print("MANAGEMENT_CONTRACT_GENERATION_PASS")
if __name__=="__main__": main()
