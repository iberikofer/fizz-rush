#include "gameplay/CollisionSystem.hpp"

namespace CollisionSystem {
bool circlesOverlap(const CollisionCircle &a, const CollisionCircle &b) {
  float dx = a.center.x - b.center.x;
  float dy = a.center.y - b.center.y;
  float radiusSum = a.radius + b.radius;
  return (dx * dx + dy * dy) < (radiusSum * radiusSum);
}

bool checkPlayerVsBoss(Player &player, Boss &boss) {
  const auto &playerCircles = player.getHitboxes();
  for (const auto &bCircle : boss.getHandleHitboxes()) {
    for (const auto &pCircle : playerCircles) {
      if (circlesOverlap(bCircle, pCircle))
        return true;
    }
  }
  for (const auto &bCircle : boss.getBrushHitboxes()) {
    for (const auto &pCircle : playerCircles) {
      if (circlesOverlap(bCircle, pCircle))
        return true;
    }
  }
  return false;
}

bool checkPlayerVsEnemies(Player &player, std::vector<Enemy> &enemies) {
  const auto &playerCircles = player.getHitboxes();
  sf::FloatRect playerBox = player.getPlayerHitbox();

  for (auto &enemy : enemies) {
    if (enemy.getType() == Type::Can) {
      for (const auto &pCircle : playerCircles) {
        for (const auto &eCircle : enemy.getHitboxes()) {
          if (circlesOverlap(pCircle, eCircle))
            return true;
        }
      }
    } else if (enemy.getType() == Type::Box) {
      for (const auto &cookie : enemy.getCookies()) {
        if (cookie.active &&
            cookie.sprite.getGlobalBounds().findIntersection(playerBox)) {
          return true;
        }
      }
      for (const auto &pCircle : playerCircles) {
        if (enemy.checkCollision(pCircle))
          return true;
      }
    } else {
      for (const auto &pCircle : playerCircles) {
        if (enemy.checkCollision(pCircle))
          return true;
      }
    }
  }
  return false;
}
} // namespace CollisionSystem

