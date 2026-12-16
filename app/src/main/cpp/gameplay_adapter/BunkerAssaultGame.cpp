#include "BunkerAssaultGame.h"

namespace aid2d::bunker_assault {
namespace {
constexpr std::array<WeaponDefinition, 5> kWeapons{{
    {WeaponId::Pistol, "pistol", "Service Pistol", 12, 48, 24.0f, 0.32f, 1.35f, 35.0f, false},
    {WeaponId::Rifle, "rifle", "Bolt-action Rifle", 5, 30, 78.0f, 0.82f, 2.10f, 90.0f, false},
    {WeaponId::SubmachineGun, "smg", "Submachine Gun", 30, 120, 19.0f, 0.095f, 1.85f, 42.0f, true},
    {WeaponId::Shotgun, "shotgun", "Combat Shotgun", 6, 36, 12.0f, 0.72f, 2.30f, 22.0f, false},
    {WeaponId::Knife, "knife", "Combat Knife", 0, 0, 45.0f, 0.55f, 0.0f, 2.2f, false}
}};
constexpr std::array<SoldierDefinition, 4> kSoldiers{{
    {SoldierId::Infantry, "infantry", "Infantryman", 100.0f, 1.65f, 13.0f, 10.0f, 8.0f, 1.25f},
    {SoldierId::Guard, "guard", "Bunker Guard", 125.0f, 1.35f, 16.0f, 12.0f, 10.0f, 1.35f},
    {SoldierId::Heavy, "heavy", "Heavy Gunner", 210.0f, 0.92f, 18.0f, 16.0f, 7.0f, 0.42f},
    {SoldierId::Officer, "officer", "Field Officer", 150.0f, 1.80f, 20.0f, 14.0f, 13.0f, 1.10f}
}};
constexpr std::array<MissionDefinition, 10> kMissions{{
    {"bunker_001", "Operation Iron Passage", "maps/levels/level_001.json", MissionObjective::EliminateHostiles, 3},
    {"bunker_002", "The Armory Breach", "maps/levels/level_002.json", MissionObjective::EliminateHostiles, 3},
    {"bunker_003", "Silent Communications", "maps/levels/level_003.json", MissionObjective::EliminateHostiles, 3},
    {"bunker_004", "Generator Blackout", "maps/levels/level_004.json", MissionObjective::EliminateHostiles, 3},
    {"bunker_005", "The Medical Wing", "maps/levels/level_005.json", MissionObjective::EliminateHostiles, 3},
    {"bunker_006", "Command Bunker", "maps/levels/level_006.json", MissionObjective::EliminateHostiles, 3},
    {"bunker_007", "Steel Corridor", "maps/levels/level_007.json", MissionObjective::EliminateHostiles, 3},
    {"bunker_008", "The Underground Depot", "maps/levels/level_008.json", MissionObjective::EliminateHostiles, 3},
    {"bunker_009", "Fortress Perimeter", "maps/levels/level_009.json", MissionObjective::EliminateHostiles, 3},
    {"bunker_010", "Last Stand at Dawn", "maps/levels/level_010.json", MissionObjective::EliminateHostiles, 3}
}};
}

const std::array<WeaponDefinition, 5>& weapons() { return kWeapons; }
const std::array<SoldierDefinition, 4>& soldiers() { return kSoldiers; }
const std::array<MissionDefinition, 10>& initialMissions() { return kMissions; }

const WeaponDefinition* findWeapon(std::string_view key) {
    for (const auto& item : kWeapons) if (item.key == key) return &item;
    return nullptr;
}

const SoldierDefinition* findSoldier(std::string_view key) {
    for (const auto& item : kSoldiers) if (item.key == key) return &item;
    return nullptr;
}

} // namespace aid2d::bunker_assault
