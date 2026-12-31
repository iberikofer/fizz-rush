#pragma once
#include "core/Settings.hpp"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>

enum class Type { Can, Bar, Bar2, Box, HandStraight, HandChaser };

struct CookieParticle {
  CookieParticle(const sf::Texture &tex) : sprite(tex) {}

  sf::Sprite sprite;
  sf::Vector2f velocity{0.0f, 0.0f};
  bool active = false;
};

class Enemy {
public:
  Enemy(const sf::Texture &texture, float enemyStartX, float enemyStartY);
  void spawn(float startPosX, float startPosY, float difficultyEnemySpeed,
             const sf::Texture &texture, Type type, sf::Vector2f playerPos,
             const sf::Texture *particleTexture = nullptr);
  void update(sf::Time dt, float winWidth, float winHeight,
              float machineLeftWall, float machineRightWall,
              sf::Vector2f playerPos, sf::Sound &shootSound);
  void draw(sf::RenderWindow &window, const GameSettings &gameSettings);
  Type getType() const;
  const std::vector<CollisionCircle> &getHitboxes();
  const std::vector<CookieParticle> &getCookies() const;
  sf::FloatRect getBounds();
  sf::Vector2f getPosition() const;
  bool checkCollision(const CollisionCircle &circle) const;

private:
  sf::Sprite m_enemySprite;
  float m_enemySpeed = 1000.0f;
  std::vector<CollisionCircle> m_hitboxes;
  bool m_hasShot = false;
  float m_shootHeight = 0.0f;
  std::vector<CookieParticle> m_cookies;
  const sf::Texture *m_particleTexturePtr = nullptr;
  Type m_type = Type::Can;
  sf::Vector2f m_velocity{0.0f, 0.0f};
  float m_chaseTimer = 5.0f;
};

