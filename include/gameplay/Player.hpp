#pragma once
#include "core/Settings.hpp"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>

class Player {
public:
  Player(float winWidth, float winHeight);
  void loadAssets(float startPosX, float startPosY);
  void update(sf::Time dt, float winWidth, float winHeight,
              float machineLeftWall, float machineRightWall,
              float machineUpWall, float wallPushBack, bool playWallSound,
              int currentEpisode);
  void stopSound();
  void checkWorldCollision(float winWidth, float winHeight, float leftWall,
                           float rightWall, float topWall, float wallPushBack,
                           bool playWallSound);
  const std::vector<CollisionCircle> &getHitboxes();
  sf::FloatRect getPlayerHitbox();
  bool hasPlayerMoved();
  int getHealth();
  int getMaxHP() const { return m_maxHP; }
  void setHealth(int hp);
  void refillHealth() { m_HP = m_maxHP; }
  void setGodMode(bool enabled) { m_godMode = enabled; }
  bool isGodMode() const { return m_godMode; }
  bool isOnCarpet() const { return m_carpetMultiplier >= 1.0f; }
  float getEffectiveSpeed() const;
  void gainHealth(int amount);
  int loseHealth();
  void resetGame(float startPosX, float startPosY, int maxHP,
                 float difficultySpeed, float invincibilityDuration,
                 GameDifficulty difficulty);
  sf::Vector2f getPosition();
  void startNextEpisode(float startX, float startY);
  void draw(sf::RenderWindow &window, const GameSettings &gameSettings);
  void updateCarpetSpeed(bool isOnCarpet);
  void updateSfxVolume(float sfxScale);

  bool isInvincible() const { return m_isInvincible; }
  sf::Sprite &getSprite() { return m_player; }
  void prepareForDeathAnim();

private:
  // === GRAPHICS ===
  sf::Texture m_canTexture;
  sf::Texture m_canRollTexture;
  sf::Texture m_canSlowTexture;
  sf::Texture m_canRollSlowTexture;
  sf::Texture m_auraTexture1;
  sf::Texture m_auraTexture2;
  sf::Texture m_arrowTexture;
  sf::Sprite m_player;
  sf::Sprite m_aura;
  sf::Sprite m_arrow;
  sf::Texture m_fullHeartTexture;
  sf::Texture m_emptyHeartTexture;
  sf::Texture m_emptyHeartTexture2;
  sf::Sprite m_healthSprite;
  float m_waveTotalTime = 0.0f;
  float m_rollAnimTimer = 0.0f;
  bool m_isRollTexture = false;

  // === PHYSICS ===
  float m_playerWidth = 0.045f;
  float m_playerHeight = 0.057f;
  float m_speed = 0.0f;
  float m_basicSpeed = 0.0f;
  float m_carpetMultiplier = 1.0f;
  float m_invincibilityMultiplier = 1.0f;
  bool m_playerMoved = false;
  float m_machineLeftWall = 70.0f;
  float m_machineUpWall = 19.0f;
  float m_machineRightWall = 130.0f;
  std::vector<CollisionCircle> m_hitboxes;
  sf::Vector2f m_velocity{0.0f, 0.0f};
  float m_acceleration = 1500.0f;
  float m_friction = 2.0f;

  // === SOUND ===
  sf::SoundBuffer m_wallSoundBuffer;
  sf::Sound m_wallSound;
  sf::SoundBuffer m_hitSoundBuffer;
  sf::Sound m_hitSound;
  sf::SoundBuffer m_rollSoundBuffer;
  sf::Sound m_rollSound;
  float m_wallSoundTimer = 0.5f;
  float m_wallSoundInterval = 0.2f;

  // === GAMING PROCESS ===
  int m_HP = 3;
  int m_maxHP = 3;
  bool m_showAura = false;
  bool m_isDying = false;
  bool m_isInvincible = false;
  bool m_godMode = false;
  float m_invincibilityTimer = 0.0f;
  float m_maxInvincibilityTime = 0.0f;
  GameDifficulty m_difficulty = GameDifficulty::Normal;
};

