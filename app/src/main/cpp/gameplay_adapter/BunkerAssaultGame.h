#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace aid2d::bunker_assault {

enum class WeaponId : unsigned char { Pistol, Rifle, SubmachineGun, Shotgun, Knife };
enum class SoldierId : unsigned char { Infantry, Guard, Heavy, Officer };
enum class MissionObjective : unsigned char { EliminateHostiles, ReachExit, ActivateGenerator, DefendPosition, FindIntel };

struct WeaponDefinition {
    WeaponId id;
    std::string_view key;
    std::string_view displayName;
    int magazineSize;
    int startingReserve;
    float damage;
    float fireIntervalSeconds;
    float reloadSeconds;
    float rangeMeters;
    bool automatic;
};

struct SoldierDefinition {
    SoldierId id;
    std::string_view key;
    std::string_view displayName;
    float maxHealth;
    float moveSpeed;
    float detectionRange;
    float attackRange;
    float attackDamage;
    float attackIntervalSeconds;
};

struct MissionDefinition {
    std::string_view id;
    std::string_view title;
    std::string_view levelAsset;
    MissionObjective primaryObjective;
    int requiredKills;
};

const std::array<WeaponDefinition, 5>& weapons();
const std::array<SoldierDefinition, 4>& soldiers();
const std::array<MissionDefinition, 10>& initialMissions();
const WeaponDefinition* findWeapon(std::string_view key);
const SoldierDefinition* findSoldier(std::string_view key);

} // namespace aid2d::bunker_assault
