#pragma once
#include "core/Settings.hpp"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>

enum class BossPhase { Starting, Phase1, Phase2, Phase3, Death };

enum class AttackState {
  Idle,
  Warning,
  Attacking,
  Returning,
  PhaseTransition
};

class Boss {
public:
  Boss();
  void loadAssets();
  void spawn(float startX, float startY, const GameSettings &settings);
  void forceState(BossPhase phase, AttackState state, float windowWidth,
                  float windowHeight, const GameSettings &settings);
  void update(sf::Time dt, sf::Vector2f playerPos, float windowWidth,
              float windowHeight, const GameSettings &settings);
  void draw(sf::RenderWindow &window, const GameSettings &settings);
  void stopSound();
  void playRicochetSound();
  void updateSfxVolume(float sfxScale, float multiplier = 1.0f);

  const std::vector<CollisionCircle> &getHandleHitboxes();
  const std::vector<CollisionCircle> &getBrushHitboxes();
  sf::FloatRect getBounds();
  void loseHealth();
  int getHealth() const;
  int getMaxHP() const { return m_maxHP; }
  float getPhaseTimer() const { return m_phaseTimer; }
  float getAttackTimer() const { return m_attackTimer; }
  int getBounceCount() const { return m_bounceCount; }
  int getBounceLimit() const { return m_bounceLimit; }
  bool isAlive() const;
  BossPhase getPhase() const;
  AttackState getAttackState() const;

private:
  sf::Texture m_bossTexture;
  sf::Sprite m_boss;
  sf::Texture m_bossWarningTexture;
  sf::Sprite m_bossWarning;
  std::vector<CollisionCircle> m_handleHitboxes;
  std::vector<CollisionCircle> m_brushHitboxes;

  int m_maxHP = 50;
  int m_currentHP = 50;
  float m_speed = 150.0f;
  bool m_active = false;
  bool isBossCentered = false;
  bool isDescentFinished = false;

  sf::SoundBuffer deathSoundBuffer;
  sf::Sound m_deathSound;
  sf::SoundBuffer attackSoundBuffer;
  sf::Sound m_attackSound;
  sf::SoundBuffer warningSoundBuffer;
  sf::Sound m_warningSound;
  sf::SoundBuffer m_catLaughSoundBuffer;
  sf::Sound m_catLaughSound;
  sf::SoundBuffer slowBrushSoundBuffer;
  sf::Sound slowBrushSound;
  sf::SoundBuffer fastBrushSoundBuffer;
  sf::Sound fastBrushSound;
  sf::SoundBuffer m_ricochetSoundBuffer;
  std::vector<sf::Sound> m_ricochetSounds;

  BossPhase m_bossPhase = BossPhase::Starting;
  AttackState m_attackState = AttackState::Idle;
  float m_phaseTimer = 0.0f;
  float transitionTimer = 0.0f;
  float m_spawnColorTimer = 0.0f;
  sf::Vector2f m_targetPos{0.0f, 0.0f};
  sf::Vector2f m_attackDirection{0.0f, 1.0f};
  float m_warningScaleX = 0.3f;
  float m_warningScaleY = 0.3f;
  float m_currentIdleDuration = 1.5f;
  float m_attackTimer = 0.0f;
  float attackSpeed = 0.0f;
  float spinSpeed = 0.0f;
  float m_phase1Duration = 100.0f;
  float m_phase2Duration = 100.0f;
  float m_phase3Duration = 100.0f;
  float m_currentBossScaleX = 1.0f;
  float newAlpha = 255.0f;
  float m_upperZoneTimer = 0.0f;
  bool m_isSpinning360 = false;
  float m_spinProgress = 0.0f;
  int m_bounceCount = 0;
  int m_bounceLimit = 5;
  sf::Vector2f m_dashVelocity{0.0f, 0.0f};
  float m_currentDashSpeed = 0.0f;
};

