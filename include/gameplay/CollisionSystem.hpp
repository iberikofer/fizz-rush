#pragma once
#include "gameplay/Boss.hpp"
#include "gameplay/Enemies.hpp"
#include "gameplay/Player.hpp"
#include <vector>

namespace CollisionSystem {
bool circlesOverlap(const CollisionCircle &a, const CollisionCircle &b);
bool checkPlayerVsBoss(Player &player, Boss &boss);
bool checkPlayerVsEnemies(Player &player, std::vector<Enemy> &enemies);
} // namespace CollisionSystem

