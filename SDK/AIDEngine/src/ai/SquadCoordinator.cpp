#include "SquadCoordinator.h"
#include <algorithm>
#include <cmath>
namespace aid2d::ai {
void SquadCoordinator::update(Vec2 player,const std::vector<SquadMember>&m){orders_.assign(m.size(),{});std::size_t alive=0;float avgHealth=0;for(const auto&a:m)if(a.alive){++alive;avgHealth+=a.health;}if(alive)avgHealth/=static_cast<float>(alive);std::size_t slot=0;for(std::size_t i=0;i<m.size();++i){const auto&a=m[i];if(!a.alive)continue;const float side=(slot%2==0)?-1.0f:1.0f;const float radius=2.8f+static_cast<float>(slot/2)*1.1f;SquadOrder o{};o.target={player.x+side*radius,player.z+((slot/2)%2==0?-radius:radius)*0.35f};if(a.health<38.0f||avgHealth<30.0f)o.tactic=Tactic::Retreat;else if(slot==0&&a.hasLineOfSight)o.tactic=Tactic::Hold;else o.tactic=(slot%2==0)?Tactic::FlankLeft:Tactic::FlankRight;orders_[i]=o;++slot;}}
SquadOrder SquadCoordinator::order(std::size_t i)const{return i<orders_.size()?orders_[i]:SquadOrder{};}
}
