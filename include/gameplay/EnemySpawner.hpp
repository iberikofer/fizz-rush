#pragma once
#include "core/Settings.hpp"
#include "gameplay/Enemies.hpp"
#include <SFML/Graphics.hpp>
#include <vector>

struct SpawnerAssets {
  const std::vector<sf::Texture> *canTextures = nullptr;
  const sf::Texture *barTexture = nullptr;
  const sf::Texture *bar2Texture = nullptr;
  const sf::Texture *boxTexture = nullptr;
  const sf::Texture *cookieTexture = nullptr;
  const sf::Texture *hand1Texture = nullptr;
  const sf::Texture *hand2Texture = nullptr;
};

namespace EnemySpawner {
void trySpawn(GameEpisode episode, float episodeTime,
              GameDifficulty difficulty, float arenaWidth, float arenaHeight,
              float machineLeftWall, float machineRightWall,
              sf::Vector2f playerPos, const SpawnerAssets &assets,
              std::vector<Enemy> &enemies, float &spawnTimer);

void spawnSingle(Type type, GameDifficulty difficulty, float arenaWidth,
                 float arenaHeight, float machineLeftWall,
                 float machineRightWall, sf::Vector2f playerPos,
                 const SpawnerAssets &assets, std::vector<Enemy> &enemies);
} // namespace EnemySpawner

