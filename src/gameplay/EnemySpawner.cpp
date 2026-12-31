#include "gameplay/EnemySpawner.hpp"
#include <algorithm>
#include <cstdlib>

namespace EnemySpawner {
namespace {
float randomBetween(float minVal, float maxVal) {
  int span = std::max(1, static_cast<int>(maxVal - minVal));
  return minVal + static_cast<float>(std::rand() % span);
}

void spawnVendingCan(float arenaWidth, float machineLeftWall,
                     float machineRightWall, sf::Vector2f playerPos,
                     const SpawnerAssets &assets, GameDifficulty difficulty,
                     bool isMixPhase, std::vector<Enemy> &enemies,
                     float &spawnTimer) {
  if (!assets.canTextures || assets.canTextures->empty())
    return;

  const sf::Texture &tex =
      (*assets.canTextures)[std::rand() % assets.canTextures->size()];
  float finalSpeed = (difficulty == GameDifficulty::Hard) ? 950.0f : 900.0f;

  if (isMixPhase) {
    if (difficulty == GameDifficulty::Easy)
      spawnTimer = 0.5f;
    else if (difficulty == GameDifficulty::Normal)
      spawnTimer = 0.35f;
    else
      spawnTimer = 0.25f;
  } else {
    if (difficulty == GameDifficulty::Easy)
      spawnTimer = 0.7f;
    else if (difficulty == GameDifficulty::Normal)
      spawnTimer = 0.45f;
    else
      spawnTimer = 0.3f;
  }

  float halfWidth = (static_cast<float>(tex.getSize().x) * 0.2f) / 2.0f;
  float spawnX = randomBetween(machineLeftWall + halfWidth,
                               arenaWidth - machineRightWall - halfWidth);
  Enemy enemy(tex, 0, 0);
  enemy.spawn(spawnX, -300.0f, finalSpeed, tex, Type::Can, playerPos);
  enemies.push_back(enemy);
}

void spawnVendingBar(float arenaWidth, float arenaHeight, float machineLeftWall,
                     float machineRightWall, sf::Vector2f playerPos,
                     const SpawnerAssets &assets, GameDifficulty difficulty,
                     bool isMixPhase, std::vector<Enemy> &enemies,
                     float &spawnTimer) {
  bool useFirst = (std::rand() % 2 == 0);
  Type type = useFirst ? Type::Bar : Type::Bar2;
  const sf::Texture *tex = useFirst ? assets.barTexture : assets.bar2Texture;
  if (!tex)
    return;

  float finalSpeed = -700.0f;
  if (difficulty == GameDifficulty::Easy) {
    finalSpeed = -500.0f;
    spawnTimer = isMixPhase ? 0.5f : 0.8f;
  } else if (difficulty == GameDifficulty::Normal) {
    finalSpeed = -700.0f;
    spawnTimer = isMixPhase ? 0.35f : 0.55f;
  } else {
    finalSpeed = -800.0f;
    spawnTimer = isMixPhase ? 0.25f : 0.35f;
  }

  float halfWidth = (static_cast<float>(tex->getSize().x) * 0.2f) / 2.0f;
  float spawnX = randomBetween(machineLeftWall + halfWidth,
                               arenaWidth - machineRightWall - halfWidth);
  Enemy enemy(*tex, 0, 0);
  enemy.spawn(spawnX, arenaHeight + 100.0f, finalSpeed, *tex, type, playerPos);
  enemies.push_back(enemy);
}

void spawnVendingBox(float arenaWidth, float machineLeftWall,
                     float machineRightWall, sf::Vector2f playerPos,
                     const SpawnerAssets &assets, GameDifficulty difficulty,
                     bool isMixPhase, std::vector<Enemy> &enemies,
                     float &spawnTimer) {
  if (!assets.boxTexture)
    return;

  static bool lastSpawnLeft = false;
  bool spawnLeft = !lastSpawnLeft;
  lastSpawnLeft = spawnLeft;

  float spawnX = spawnLeft ? (machineLeftWall + 130.0f)
                           : (arenaWidth - machineRightWall - 105.0f);
  if (isMixPhase) {
    if (difficulty == GameDifficulty::Easy)
      spawnTimer = 0.5f;
    else if (difficulty == GameDifficulty::Normal)
      spawnTimer = 0.35f;
    else
      spawnTimer = 0.25f;
  } else {
    if (difficulty == GameDifficulty::Easy)
      spawnTimer = 2.5f;
    else if (difficulty == GameDifficulty::Normal)
      spawnTimer = 1.8f;
    else
      spawnTimer = 1.2f;
  }

  Enemy enemy(*assets.boxTexture, 0, 0);
  enemy.spawn(spawnX, -150.0f, 350.0f, *assets.boxTexture, Type::Box, playerPos,
              assets.cookieTexture);
  enemies.push_back(enemy);
}
} // namespace

void trySpawn(GameEpisode episode, float episodeTime,
              GameDifficulty difficulty, float arenaWidth, float arenaHeight,
              float machineLeftWall, float machineRightWall,
              sf::Vector2f playerPos, const SpawnerAssets &assets,
              std::vector<Enemy> &enemies, float &spawnTimer) {
  if (spawnTimer >= 0.0f)
    return;

  if (episode == GameEpisode::VendingMachine) {
    // 10 min total: 2m Cans, 2m Bars, 2m Boxes, 4m Mix
    if (episodeTime < 120.0f) {
      spawnVendingCan(arenaWidth, machineLeftWall, machineRightWall, playerPos,
                      assets, difficulty, false, enemies, spawnTimer);
    } else if (episodeTime < 240.0f) {
      spawnVendingBar(arenaWidth, arenaHeight, machineLeftWall,
                      machineRightWall, playerPos, assets, difficulty, false,
                      enemies, spawnTimer);
    } else if (episodeTime < 360.0f) {
      spawnVendingBox(arenaWidth, machineLeftWall, machineRightWall, playerPos,
                      assets, difficulty, false, enemies, spawnTimer);
    } else {
      int roll = std::rand() % 100;
      if (roll < 50)
        spawnVendingCan(arenaWidth, machineLeftWall, machineRightWall,
                        playerPos, assets, difficulty, true, enemies,
                        spawnTimer);
      else if (roll < 80)
        spawnVendingBar(arenaWidth, arenaHeight, machineLeftWall,
                        machineRightWall, playerPos, assets, difficulty, true,
                        enemies, spawnTimer);
      else
        spawnVendingBox(arenaWidth, machineLeftWall, machineRightWall,
                        playerPos, assets, difficulty, true, enemies,
                        spawnTimer);
    }
  } else if (episode == GameEpisode::Survival) {
    // 10 min total: 3m Slow hands, 3m Fast hands, 4m Both
    bool spawnSlow = false;
    if (episodeTime < 180.0f)
      spawnSlow = true;
    else if (episodeTime < 360.0f)
      spawnSlow = false;
    else
      spawnSlow = (std::rand() % 100 < 50);

    Type type = spawnSlow ? Type::HandChaser : Type::HandStraight;
    const sf::Texture *tex =
        spawnSlow ? assets.hand2Texture : assets.hand1Texture;
    if (!tex)
      return;

    float finalSpeed = 800.0f;
    if (spawnSlow) {
      if (difficulty == GameDifficulty::Easy)
        finalSpeed = 100.0f;
      else if (difficulty == GameDifficulty::Normal)
        finalSpeed = 150.0f;
      else
        finalSpeed = 200.0f;
    }

    if (difficulty == GameDifficulty::Easy)
      spawnTimer = 1.0f;
    else if (difficulty == GameDifficulty::Normal)
      spawnTimer = 0.75f;
    else
      spawnTimer = 0.5f;

    if (episodeTime < 180.0f)
      spawnTimer *= 0.75f;

    int side = std::rand() % 4;
    float offset = 100.0f;
    float spawnX = 0.0f;
    float spawnY = 0.0f;

    if (side == 0) {
      spawnX = randomBetween(0.0f, arenaWidth);
      spawnY = -offset;
    } else if (side == 1) {
      spawnX = arenaWidth + offset;
      spawnY = randomBetween(0.0f, arenaHeight);
    } else if (side == 2) {
      spawnX = randomBetween(0.0f, arenaWidth);
      spawnY = arenaHeight + offset;
    } else {
      spawnX = -offset;
      spawnY = randomBetween(0.0f, arenaHeight);
    }

    Enemy enemy(*tex, 0, 0);
    enemy.spawn(spawnX, spawnY, finalSpeed, *tex, type, playerPos);
    enemies.push_back(enemy);
  }
}

void spawnSingle(Type type, GameDifficulty difficulty, float arenaWidth,
                 float arenaHeight, float machineLeftWall,
                 float machineRightWall, sf::Vector2f playerPos,
                 const SpawnerAssets &assets, std::vector<Enemy> &enemies) {
  float dummyTimer = 0.0f;
  switch (type) {
  case Type::Can:
    spawnVendingCan(arenaWidth, machineLeftWall, machineRightWall, playerPos,
                    assets, difficulty, false, enemies, dummyTimer);
    break;
  case Type::Bar:
    if (!assets.barTexture)
      return;
    {
      float speed = (difficulty == GameDifficulty::Easy)
                        ? -500.0f
                        : (difficulty == GameDifficulty::Hard ? -800.0f : -700.0f);
      float halfW = (static_cast<float>(assets.barTexture->getSize().x) * 0.2f) / 2.0f;
      float x = randomBetween(machineLeftWall + halfW,
                              arenaWidth - machineRightWall - halfW);
      Enemy enemy(*assets.barTexture, 0, 0);
      enemy.spawn(x, arenaHeight + 100.0f, speed, *assets.barTexture, Type::Bar,
                  playerPos);
      enemies.push_back(enemy);
    }
    break;
  case Type::Bar2:
    if (!assets.bar2Texture)
      return;
    {
      float speed = (difficulty == GameDifficulty::Easy)
                        ? -500.0f
                        : (difficulty == GameDifficulty::Hard ? -800.0f : -700.0f);
      float halfW = (static_cast<float>(assets.bar2Texture->getSize().x) * 0.2f) / 2.0f;
      float x = randomBetween(machineLeftWall + halfW,
                              arenaWidth - machineRightWall - halfW);
      Enemy enemy(*assets.bar2Texture, 0, 0);
      enemy.spawn(x, arenaHeight + 100.0f, speed, *assets.bar2Texture,
                  Type::Bar2, playerPos);
      enemies.push_back(enemy);
    }
    break;
  case Type::Box:
    spawnVendingBox(arenaWidth, machineLeftWall, machineRightWall, playerPos,
                    assets, difficulty, false, enemies, dummyTimer);
    break;
  case Type::HandStraight:
  case Type::HandChaser: {
    bool isSlow = (type == Type::HandChaser);
    const sf::Texture *tex = isSlow ? assets.hand2Texture : assets.hand1Texture;
    if (!tex)
      return;
    float speed = isSlow
                      ? ((difficulty == GameDifficulty::Easy)
                             ? 100.0f
                             : (difficulty == GameDifficulty::Hard ? 200.0f : 150.0f))
                      : 800.0f;
    int side = std::rand() % 4;
    float offset = 100.0f;
    float spawnX = 0.0f;
    float spawnY = 0.0f;
    if (side == 0) {
      spawnX = randomBetween(0.0f, arenaWidth);
      spawnY = -offset;
    } else if (side == 1) {
      spawnX = arenaWidth + offset;
      spawnY = randomBetween(0.0f, arenaHeight);
    } else if (side == 2) {
      spawnX = randomBetween(0.0f, arenaWidth);
      spawnY = arenaHeight + offset;
    } else {
      spawnX = -offset;
      spawnY = randomBetween(0.0f, arenaHeight);
    }
    Enemy enemy(*tex, 0, 0);
    enemy.spawn(spawnX, spawnY, speed, *tex, type, playerPos);
    enemies.push_back(enemy);
    break;
  }
  }
}
} // namespace EnemySpawner

