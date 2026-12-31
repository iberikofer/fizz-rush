#include "gameplay/Boss.hpp"
#include "core/Logger.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

Boss::Boss()
    : m_boss(m_bossTexture), m_bossWarning(m_bossWarningTexture),
      m_deathSound(deathSoundBuffer), m_attackSound(attackSoundBuffer),
      m_warningSound(warningSoundBuffer),
      m_catLaughSound(m_catLaughSoundBuffer),
      slowBrushSound(slowBrushSoundBuffer),
      fastBrushSound(fastBrushSoundBuffer) {
  m_attackSound.setVolume(AudioConfig::BOSS_ATTACK);
  m_warningSound.setVolume(AudioConfig::BOSS_WARNING);
  m_deathSound.setVolume(AudioConfig::BOSS_DEATH);
  m_catLaughSound.setVolume(AudioConfig::BOSS_CAT_LAUGH);
  slowBrushSound.setVolume(AudioConfig::BOSS_SLOW_BRUSH);
  fastBrushSound.setVolume(AudioConfig::BOSS_FAST_BRUSH);
}

void Boss::loadAssets() {
  if (!m_bossTexture.loadFromFile("assets/images/boss_1.png"))
    Logger::error("boss_1.png load error!");
  if (!m_bossWarningTexture.loadFromFile("assets/images/boss_warning.png"))
    Logger::error("boss_warning.png load error!");
  if (!attackSoundBuffer.loadFromFile("assets/audio/sfx/boss_attack_01.ogg"))
    Logger::error("boss_attack_01.ogg load error!");
  if (!warningSoundBuffer.loadFromFile("assets/audio/sfx/boss_warning.ogg"))
    Logger::error("boss_warning.ogg load error!");
  if (!deathSoundBuffer.loadFromFile("assets/audio/sfx/boss_death.ogg"))
    Logger::error("boss_death.ogg load error!");
  if (!m_ricochetSoundBuffer.loadFromFile("assets/audio/sfx/boss_ricochet.ogg"))
    Logger::error("boss_ricochet.ogg load error!");
  if (!m_catLaughSoundBuffer.loadFromFile("assets/audio/sfx/boss_cat_laugh.ogg"))
    Logger::error("boss_cat_laugh.ogg load error!");
  if (!slowBrushSoundBuffer.loadFromFile("assets/audio/sfx/boss_brush_slow.ogg"))
    Logger::error("boss_brush_slow.ogg load error!");
  if (!fastBrushSoundBuffer.loadFromFile("assets/audio/sfx/boss_brush_fast.ogg"))
    Logger::error("boss_brush_fast.ogg load error!");

  m_ricochetSounds.clear();
  for (int i = 0; i < 5; ++i) {
    sf::Sound s(m_ricochetSoundBuffer);
    s.setVolume(AudioConfig::RICOCHET);
    m_ricochetSounds.push_back(s);
  }

  m_attackSound.setBuffer(attackSoundBuffer);
  m_warningSound.setBuffer(warningSoundBuffer);
  m_deathSound.setBuffer(deathSoundBuffer);
  m_catLaughSound.setBuffer(m_catLaughSoundBuffer);
  slowBrushSound.setBuffer(slowBrushSoundBuffer);
  fastBrushSound.setBuffer(fastBrushSoundBuffer);

  m_boss.setTexture(m_bossTexture, true);
  m_boss.setScale({1.0f, 1.0f});
  m_bossWarning.setTexture(m_bossWarningTexture, true);
  m_warningScaleX = 0.3f;
  m_warningScaleY = 0.3f;
  m_bossWarning.setScale({m_warningScaleX, m_warningScaleY});

  sf::FloatRect bounds = m_boss.getLocalBounds();
  m_boss.setOrigin({bounds.size.x / 2.0f, bounds.size.y / 2.0f});
  bounds = m_bossWarning.getLocalBounds();
  m_bossWarning.setOrigin({bounds.size.x / 2.0f, bounds.size.y / 2.0f});
}

void Boss::spawn(float startX, float startY, const GameSettings &settings) {
  m_bossPhase = BossPhase::Starting;
  m_attackState = AttackState::Idle;
  m_attackTimer = 0.0f;
  m_phaseTimer = 0.0f;
  m_spawnColorTimer = 0.0f;
  m_active = true;
  isBossCentered = false;
  isDescentFinished = false;
  transitionTimer = 0.0f;
  newAlpha = 255.0f;
  m_currentBossScaleX = 1.0f;
  m_boss.setColor(sf::Color::White);
  m_boss.setPosition({startX, startY});
  m_boss.setRotation(sf::degrees(0));
  m_boss.setScale({1.0f, 1.0f});
  m_targetPos = {startX, 400.0f};
  m_upperZoneTimer = 0.0f;
  m_isSpinning360 = false;
  m_spinProgress = 0.0f;
  m_bounceCount = 0;
  m_bounceLimit = 5;
  m_currentDashSpeed = 0.0f;

  if (settings.gameDifficulty == GameDifficulty::Easy) {
    attackSpeed = 7.0f;
    spinSpeed = 400.0f;
    m_currentHP = 50;
    m_speed = 100.0f;
  } else if (settings.gameDifficulty == GameDifficulty::Normal) {
    attackSpeed = 7.5f;
    spinSpeed = 600.0f;
    m_currentHP = 100;
    m_speed = 150.0f;
  } else {
    attackSpeed = 6.0f;
    spinSpeed = 800.0f;
    m_currentHP = 150;
    m_speed = 200.0f;
  }
  m_maxHP = m_currentHP;
}

void Boss::forceState(BossPhase phase, AttackState state, float windowWidth,
                      float windowHeight, const GameSettings &settings) {
  if (!m_active)
    spawn(windowWidth / 2.0f, 400.0f, settings);

  stopSound();
  m_bossPhase = phase;
  m_attackState = state;
  m_attackTimer = 0.0f;
  m_phaseTimer = 0.0f;
  transitionTimer = 0.0f;
  m_bounceCount = 0;
  m_currentDashSpeed = 0.0f;
  isBossCentered = false;
  isDescentFinished = false;
  m_isSpinning360 = false;
  m_spinProgress = 0.0f;
  newAlpha = 255.0f;
  m_boss.setColor(sf::Color::White);
  m_boss.setRotation(sf::degrees(0));
  m_boss.setScale({1.0f, 1.0f});
  m_currentBossScaleX = 1.0f;

  if (phase == BossPhase::Starting) {
    m_boss.setPosition({windowWidth / 2.0f, -500.0f});
    m_targetPos = {windowWidth / 2.0f, 400.0f};
  } else if (phase == BossPhase::Phase1 || phase == BossPhase::Phase3 ||
             phase == BossPhase::Death) {
    m_boss.setPosition({windowWidth / 2.0f, 400.0f});
    m_targetPos = {windowWidth / 2.0f, 400.0f};
  } else if (phase == BossPhase::Phase2) {
    m_boss.setPosition(
        {windowWidth / 2.0f, state == AttackState::PhaseTransition ? -600.0f
                                                                   : windowHeight / 2.0f - 100.0f});
    m_targetPos = {windowWidth / 2.0f, 400.0f};
  }
}

void Boss::update(sf::Time dt, sf::Vector2f playerPos, float windowWidth,
                  float windowHeight, const GameSettings &settings) {
  (void)settings;
  if (!m_active)
    return;

  m_spawnColorTimer += dt.asSeconds();

  if (m_bossPhase != BossPhase::Starting && m_bossPhase != BossPhase::Death) {
    m_phaseTimer += dt.asSeconds();
  }

  switch (m_bossPhase) {
  case BossPhase::Starting: {
    if (static_cast<int>(m_spawnColorTimer * 5.0f) % 2 == 0)
      m_boss.setColor(sf::Color(255, 0, 0));
    else
      m_boss.setColor(sf::Color::White);

    float distance = m_targetPos.y - m_boss.getPosition().y;
    float step = 100.0f * dt.asSeconds();

    if (std::abs(distance) < step) {
      m_boss.setPosition(m_targetPos);
      m_boss.setColor(sf::Color::White);
      m_bossPhase = BossPhase::Phase1;
      m_phaseTimer = 0.0f;
    } else {
      m_boss.move({0.0f, step});
    }
    break;
  }
  case BossPhase::Phase1: {
    if (!m_isSpinning360 && m_attackState != AttackState::Attacking) {
      if (playerPos.y < m_boss.getPosition().y + 100.0f) {
        m_upperZoneTimer += dt.asSeconds();
        if (m_upperZoneTimer >= 2.0f) {
          float scaleX = (m_currentBossScaleX >= 0) ? 1.0f : -1.0f;
          m_boss.setScale({scaleX, 1.0f});
          m_isSpinning360 = true;
          m_spinProgress = 0.0f;
          m_upperZoneTimer = 0.0f;
          m_catLaughSound.play();
        }
      } else {
        m_upperZoneTimer = 0.0f;
      }
    }

    if (m_isSpinning360) {
      float deltaRotation = 1000.0f * dt.asSeconds();
      m_spinProgress += deltaRotation;
      m_boss.rotate(sf::degrees(deltaRotation));
      m_boss.setColor(sf::Color::Red);

      if (m_spinProgress >= 360.0f) {
        m_isSpinning360 = false;
        m_spinProgress = 0.0f;
        m_boss.setRotation(sf::degrees(0));
        m_boss.setColor(sf::Color::White);
      }
      return;
    }

    switch (m_attackState) {
    case AttackState::Idle: {
      if (playerPos.y >= m_boss.getPosition().y + 100.0f) {
        m_attackTimer += dt.asSeconds();
        if (m_attackTimer >= m_currentIdleDuration) {
          m_attackTimer = 0.0f;
          m_attackState = AttackState::Warning;
          m_warningSound.play();
        }
      } else {
        m_attackTimer = 0.0f;
      }

      m_boss.setColor(sf::Color::White);
      float targetX = playerPos.x;
      float currentX = m_boss.getPosition().x;
      float diffX = targetX - currentX;
      float newX = currentX + diffX * 3.0f * dt.asSeconds();
      float sineY = 400.0f + std::sin(m_phaseTimer * 22.0f) * 45.0f;
      m_boss.setPosition({newX, sineY});

      float targetScaleX = (m_currentBossScaleX >= 0) ? 1.0f : -1.0f;
      if (std::abs(diffX) > 20.0f)
        targetScaleX = (diffX > 0) ? 1.0f : -1.0f;
      m_currentBossScaleX +=
          (targetScaleX - m_currentBossScaleX) * 10.0f * dt.asSeconds();
      if (std::abs(m_currentBossScaleX - targetScaleX) < 0.01f)
        m_currentBossScaleX = targetScaleX;
      m_boss.setScale({m_currentBossScaleX, 1.0f});
      break;
    }
    case AttackState::Warning: {
      m_boss.setColor(sf::Color(255, 140, 0));
      m_attackTimer += dt.asSeconds();

      float finalTargetX = (m_currentBossScaleX >= 0) ? 1.0f : -1.0f;
      if (std::abs(m_currentBossScaleX - finalTargetX) > 0.001f) {
        m_currentBossScaleX +=
            (finalTargetX - m_currentBossScaleX) * 15.0f * dt.asSeconds();
        m_boss.setScale({m_currentBossScaleX, 1.0f});
      }

      float shakeOffset = (std::sin(m_attackTimer * 100.0f) -
                           std::sin((m_attackTimer - dt.asSeconds()) * 100.0f)) *
                          15.0f;
      m_boss.move({shakeOffset, 0.0f});

      if (m_attackTimer >= 0.5f) {
        m_attackTimer = 0.0f;
        m_boss.setColor(sf::Color(255, 0, 0));
        m_attackState = AttackState::Attacking;
        m_currentIdleDuration =
            1.0f + static_cast<float>(std::rand()) /
                       (static_cast<float>(RAND_MAX / 2.0f));
        m_attackSound.play();
      }
      break;
    }
    case AttackState::Attacking: {
      m_attackTimer += dt.asSeconds();
      m_boss.setColor(sf::Color::Red);
      float currentAttackSpeed = m_speed * 5.0f;
      float shakeOffset = (std::sin(m_attackTimer * 45.0f) -
                           std::sin((m_attackTimer - dt.asSeconds()) * 45.0f)) *
                          50.0f;
      m_boss.move({shakeOffset, currentAttackSpeed * dt.asSeconds()});

      sf::FloatRect bounds = m_boss.getLocalBounds();
      if (m_boss.getPosition().y > windowHeight + bounds.size.y / 2.0f) {
        m_boss.setPosition({m_boss.getPosition().x, -600.0f});
        m_attackState = AttackState::Returning;
      }
      break;
    }
    case AttackState::Returning: {
      m_boss.setColor(sf::Color::Green);
      m_attackTimer += dt.asSeconds();
      float targetX = m_boss.getPosition().x;
      float targetY = 400.0f;
      float shakeOffset = (std::sin(m_attackTimer * 25.0f) -
                           std::sin((m_attackTimer - dt.asSeconds()) * 25.0f)) *
                          30.0f;

      if (m_boss.getPosition().y < targetY ||
          std::abs(m_boss.getPosition().x - targetX) > 1.0f) {
        m_boss.move({shakeOffset, m_speed * dt.asSeconds() * 4.0f});
      } else {
        m_boss.setPosition({targetX, targetY});
        m_attackState = (m_phaseTimer >= m_phase1Duration)
                            ? AttackState::PhaseTransition
                            : AttackState::Idle;
        m_attackTimer = 0.0f;
        m_currentIdleDuration =
            1.0f + static_cast<float>(std::rand()) /
                       (static_cast<float>(RAND_MAX / 5.5f));
      }
      break;
    }
    case AttackState::PhaseTransition: {
      m_boss.setColor(sf::Color::Magenta);
      float centerX = windowWidth / 2.0f;
      float centerY = windowHeight / 2.0f - 100.0f;
      float dx = centerX - m_boss.getPosition().x;
      float dy = centerY - m_boss.getPosition().y;
      float distance = std::sqrt(dx * dx + dy * dy);

      if (!isBossCentered) {
        if (distance > 5.0f) {
          float angleDeg = std::atan2(dy, dx) * 180.0f / 3.14159f;
          float tiltFactor = std::min(1.0f, distance / 400.0f);
          float targetScaleX = (dx >= 0) ? 1.0f : -1.0f;
          m_currentBossScaleX +=
              (targetScaleX - m_currentBossScaleX) * 10.0f * dt.asSeconds();
          m_boss.setScale({m_currentBossScaleX, 1.0f});

          float finalAngle = angleDeg;
          float tiltOffset = (m_currentBossScaleX >= 0) ? -45.0f : 45.0f;
          if (dx < 0)
            finalAngle -= 180.0f;
          m_boss.setRotation(
              sf::degrees((finalAngle + tiltOffset) * tiltFactor));
          float flySpeed = m_speed * 3.0f;
          m_boss.move({(dx / distance) * flySpeed * dt.asSeconds(),
                       (dy / distance) * flySpeed * dt.asSeconds()});
        } else {
          isBossCentered = true;
          transitionTimer = 0.0f;
          m_boss.setPosition({centerX, centerY});
        }
      } else {
        float targetScaleX = (dx >= 0) ? 1.0f : -1.0f;
        m_currentBossScaleX +=
            (targetScaleX - m_currentBossScaleX) * 20.0f * dt.asSeconds();
        if (std::abs(m_currentBossScaleX - targetScaleX) < 0.01f)
          m_currentBossScaleX = targetScaleX;
        m_boss.setScale({m_currentBossScaleX, 1.0f});
        transitionTimer += dt.asSeconds();

        if (transitionTimer >= 2.0f)
          m_boss.rotate(sf::degrees(1000.0f * dt.asSeconds()));
        if (transitionTimer >= 4.0f)
          m_boss.move({0.0f, -m_speed * 3.0f * dt.asSeconds()});

        if (m_boss.getPosition().y < -500.0f) {
          m_boss.setRotation(sf::degrees(0));
          m_boss.setScale({1.0f, 1.0f});
          m_bossPhase = BossPhase::Phase2;
          m_attackState = AttackState::Idle;
          m_phaseTimer = 0.0f;
          transitionTimer = 0.0f;
          isBossCentered = false;
        }
      }
      break;
    }
    }
    break;
  }
  case BossPhase::Phase2: {
    switch (m_attackState) {
    case AttackState::Idle: {
      m_attackTimer += dt.asSeconds();
      m_boss.setColor(sf::Color::White);

      float curX = m_boss.getPosition().x;
      if (curX < 130.0f)
        m_boss.move({(130.0f - curX) * 5.0f * dt.asSeconds(), 0.0f});
      else if (curX > windowWidth - 130.0f)
        m_boss.move(
            {(windowWidth - 130.0f - curX) * 5.0f * dt.asSeconds(), 0.0f});

      if (m_attackTimer >= m_currentIdleDuration) {
        m_attackTimer = 0.0f;
        m_attackState = AttackState::Warning;
        m_warningSound.play();

        int side = std::rand() % 4;
        float margin = 100.0f;
        float screenEdgeOffset = 80.0f;
        sf::Vector2f startPos;
        int rangeX = std::max(1, static_cast<int>(windowWidth - 2 * margin));
        int rangeY = std::max(1, static_cast<int>(windowHeight - 2 * margin));

        if (side == 0) {
          startPos = {margin + static_cast<float>(std::rand() % rangeX),
                      -500.0f};
          m_bossWarning.setPosition({startPos.x, screenEdgeOffset});
        } else if (side == 1) {
          startPos = {margin + static_cast<float>(std::rand() % rangeX),
                      windowHeight + 500.0f};
          m_bossWarning.setPosition(
              {startPos.x, windowHeight - screenEdgeOffset});
        } else if (side == 2) {
          startPos = {-500.0f,
                      margin + static_cast<float>(std::rand() % rangeY)};
          m_bossWarning.setPosition({screenEdgeOffset, startPos.y});
        } else {
          startPos = {windowWidth + 500.0f,
                      margin + static_cast<float>(std::rand() % rangeY)};
          m_bossWarning.setPosition(
              {windowWidth - screenEdgeOffset, startPos.y});
        }

        m_boss.setPosition(startPos);

        sf::Vector2f direction = playerPos - m_boss.getPosition();
        float length =
            std::sqrt(direction.x * direction.x + direction.y * direction.y);
        m_attackDirection =
            (length > 0.001f) ? (direction / length) : sf::Vector2f(0.0f, 1.0f);
      }
      break;
    }
    case AttackState::Warning: {
      m_attackTimer += dt.asSeconds();
      float currentPulse = 0.3f + std::sin(m_attackTimer * 19.0f) * 0.1f;
      m_bossWarning.setScale({currentPulse, currentPulse});

      if (m_attackTimer >= 0.4f) {
        m_attackTimer = 0.0f;
        m_bossWarning.setScale({0.3f, 0.3f});
        m_attackState = AttackState::Attacking;
        m_attackSound.play();
      }
      break;
    }
    case AttackState::Attacking: {
      m_boss.setColor(sf::Color::Red);
      m_boss.move(m_attackDirection * m_speed * attackSpeed * dt.asSeconds());

      float spinFactor = (m_attackDirection.x >= 0) ? 1.0f : -1.0f;
      m_boss.rotate(sf::degrees(spinFactor * spinSpeed * dt.asSeconds()));

      sf::Vector2f pos = m_boss.getPosition();
      if (pos.x < -500 || pos.x > windowWidth + 500 || pos.y < -500 ||
          pos.y > windowHeight + 500)
        m_attackState = AttackState::Returning;
      break;
    }
    case AttackState::Returning: {
      m_boss.setColor(sf::Color::Green);
      m_boss.move(-m_attackDirection * (m_speed * 3.5f) * dt.asSeconds());

      float spinFactor = (m_attackDirection.x >= 0) ? -1.0f : 1.0f;
      m_boss.rotate(sf::degrees(spinFactor * 200.0f * dt.asSeconds()));

      sf::Vector2f pos = m_boss.getPosition();
      bool hasReturned = false;
      if (m_attackDirection.x > 0 && pos.x < -700)
        hasReturned = true;
      else if (m_attackDirection.x < 0 && pos.x > windowWidth + 700)
        hasReturned = true;
      else if (m_attackDirection.y > 0 && pos.y < -700)
        hasReturned = true;
      else if (m_attackDirection.y < 0 && pos.y > windowHeight + 700)
        hasReturned = true;

      if (hasReturned) {
        m_attackState = (m_phaseTimer >= m_phase2Duration)
                            ? AttackState::PhaseTransition
                            : AttackState::Idle;
        m_attackTimer = 0.0f;
        m_boss.setRotation(sf::degrees(0));
      }
      break;
    }
    case AttackState::PhaseTransition: {
      m_boss.setColor(sf::Color::Magenta);
      float centerX = windowWidth / 2.0f;
      float centerY = windowHeight / 2.0f - 100.0f;

      if (!isBossCentered) {
        m_boss.setPosition({windowWidth / 2.0f, -600.0f});
        isBossCentered = true;
      } else {
        if (m_boss.getPosition().y < centerY && !isDescentFinished) {
          m_boss.rotate(sf::degrees(1000.0f * dt.asSeconds()));
          m_boss.move({0.0f, m_speed * dt.asSeconds()});
        } else {
          if (!isDescentFinished) {
            isDescentFinished = true;
            transitionTimer = 0.0f;
          }
          float waitDuration = 4.0f;
          transitionTimer += dt.asSeconds();

          if (transitionTimer < waitDuration) {
            m_boss.setPosition({centerX, centerY});
            float shake = std::sin(transitionTimer * 10.0f) * 2.0f;
            m_boss.setRotation(sf::degrees(shake));
            return;
          }

          float activeEightTime = transitionTimer - waitDuration;
          float eightDuration = 6.0f;

          float entryLerp = std::min(1.0f, activeEightTime / 2.0f);
          float exitLerp = std::max(
              0.0f, std::min(1.0f, (eightDuration - activeEightTime) / 2.0f));
          float smoothFactor = entryLerp * exitLerp;

          float loops = 3.0f;
          float ampX = 700.0f * smoothFactor;
          float ampY = 200.0f * smoothFactor;
          float freq = (loops * 2.0f * 3.14159f) / eightDuration;
          float offsetX = ampX * std::sin(freq * activeEightTime);
          float offsetY = ampY * std::sin(2.0f * freq * activeEightTime);
          m_boss.setPosition({centerX + offsetX, centerY + offsetY});

          if (smoothFactor > 0.05f) {
            float vx = ampX * freq * std::cos(freq * activeEightTime);
            float vy =
                ampY * 2.0f * freq * std::cos(2.0f * freq * activeEightTime);
            float moveAngle = std::atan2(vy, vx) * 180.0f / 3.14159f;
            m_boss.setRotation(sf::degrees(moveAngle - 90.0f));
          } else {
            float currentRot = m_boss.getRotation().asDegrees();
            m_boss.setRotation(
                sf::degrees(currentRot * std::pow(0.95f, dt.asSeconds() * 60.0f)));
          }

          if (activeEightTime >= eightDuration) {
            m_bossPhase = BossPhase::Phase3;
            m_attackState = AttackState::Idle;
            m_phaseTimer = 0.0f;
            m_attackTimer = 0.0f;
            isBossCentered = false;
            isDescentFinished = false;
          }
        }
      }
      break;
    }
    }
    break;
  }
  case BossPhase::Phase3: {
    switch (m_attackState) {
    case AttackState::Idle: {
      m_attackTimer += dt.asSeconds();
      m_boss.setColor(sf::Color::White);

      float curX = m_boss.getPosition().x;
      if (curX < 130.0f)
        m_boss.move({(130.0f - curX) * 5.0f * dt.asSeconds(), 0.0f});
      else if (curX > windowWidth - 130.0f)
        m_boss.move(
            {(windowWidth - 130.0f - curX) * 5.0f * dt.asSeconds(), 0.0f});

      sf::Vector2f bossPos = m_boss.getPosition();
      sf::Vector2f dir = playerPos - bossPos;
      float distance = std::sqrt(dir.x * dir.x + dir.y * dir.y);
      if (distance > 5.0f) {
        sf::Vector2f unitDir = dir / distance;
        m_boss.move(unitDir * m_speed * 0.90f * dt.asSeconds());
      }

      float currentAngle = m_boss.getRotation().asDegrees();
      float baseAngle = std::atan2(dir.y, dir.x) * 180.0f / 3.14159f;
      float currentOffset = (m_currentBossScaleX >= 0) ? -72.5f : -107.5f;
      float angleDiff = (baseAngle + currentOffset) - currentAngle;
      while (angleDiff < -180.0f)
        angleDiff += 360.0f;
      while (angleDiff > 180.0f)
        angleDiff -= 360.0f;
      m_boss.setRotation(
          sf::degrees(currentAngle + angleDiff * 2.5f * dt.asSeconds()));

      float targetScaleX = (dir.x >= 0) ? 1.0f : -1.0f;
      m_currentBossScaleX +=
          (targetScaleX - m_currentBossScaleX) * 8.0f * dt.asSeconds();
      m_boss.setScale({m_currentBossScaleX, 1.0f});

      if (m_attackTimer >= 5.0f) {
        m_attackState = AttackState::Warning;
        m_attackTimer = 0.0f;
        m_warningSound.play();
      }
      break;
    }
    case AttackState::Warning: {
      m_attackTimer += dt.asSeconds();
      m_boss.setColor(sf::Color(255, 140, 0));
      sf::Vector2f dirToPlayer = playerPos - m_boss.getPosition();

      if (m_attackTimer < 1.2f) {
        float baseAngle =
            std::atan2(dirToPlayer.y, dirToPlayer.x) * 180.0f / 3.14159f;
        float currentOffset = (m_currentBossScaleX >= 0) ? -72.5f : -107.5f;
        m_boss.setRotation(sf::degrees(baseAngle + currentOffset));

        float targetScaleX = (dirToPlayer.x >= 0) ? 1.0f : -1.0f;
        m_currentBossScaleX +=
            (targetScaleX - m_currentBossScaleX) * 8.0f * dt.asSeconds();
        m_boss.setScale({m_currentBossScaleX, 1.0f});

        float dist = std::sqrt(dirToPlayer.x * dirToPlayer.x +
                               dirToPlayer.y * dirToPlayer.y);
        sf::Vector2f unitDir =
            (dist > 0.1f) ? dirToPlayer / dist : sf::Vector2f(0.0f, 0.0f);
        m_boss.move(-unitDir * 200.0f * dt.asSeconds());

        float shake = std::sin(m_attackTimer * 150.0f) * 3.0f;
        m_boss.move({shake, shake});
        m_targetPos = playerPos;
      } else {
        m_boss.setColor(sf::Color(255, 75, 0));
        float targetScaleX = (dirToPlayer.x >= 0) ? 1.0f : -1.0f;
        m_boss.setScale({targetScaleX, 1.0f});

        float shakeX = std::sin(m_attackTimer * 180.0f) * 14.0f;
        float shakeY = std::cos(m_attackTimer * 180.0f * 1.2f) * 14.0f;
        m_boss.move({shakeX, shakeY});
      }

      if (m_attackTimer >= 2.0f) {
        m_attackTimer = 0.0f;
        m_attackState = AttackState::Attacking;
        m_attackSound.play();
        m_bounceCount = 0;
        m_bounceLimit = 2 + (std::rand() % 4);
        m_currentDashSpeed = 0.0f;
      }
      break;
    }
    case AttackState::Attacking: {
      m_attackTimer += dt.asSeconds();
      m_boss.setColor(sf::Color::Red);
      m_boss.setScale({m_currentBossScaleX, 1.0f});

      float currentOffset = (m_currentBossScaleX >= 0) ? -72.5f : -107.5f;

      if (m_currentDashSpeed == 0.0f) {
        m_currentDashSpeed = m_speed * 7.0f;
        sf::Vector2f dir = m_targetPos - m_boss.getPosition();
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        m_dashVelocity = (len > 0.1f) ? (dir / len) * m_currentDashSpeed
                                      : sf::Vector2f(m_currentDashSpeed, 0.0f);

        float targetAngle =
            std::atan2(m_dashVelocity.y, m_dashVelocity.x) * 180.0f / 3.14159f;
        m_boss.setRotation(sf::degrees(targetAngle + currentOffset));
      }

      sf::Vector2f dirToPlayer = playerPos - m_boss.getPosition();
      float dist = std::sqrt(dirToPlayer.x * dirToPlayer.x +
                             dirToPlayer.y * dirToPlayer.y);
      if (dist > 0.1f) {
        sf::Vector2f unitDirToPlayer = dirToPlayer / dist;
        float homingStrength = 1.15f * 60.0f * dt.asSeconds();
        m_dashVelocity += unitDirToPlayer * homingStrength;

        float currentLen = std::sqrt(m_dashVelocity.x * m_dashVelocity.x +
                                     m_dashVelocity.y * m_dashVelocity.y);
        if (currentLen > 0.001f)
          m_dashVelocity = (m_dashVelocity / currentLen) * m_currentDashSpeed;
      }

      m_boss.move(m_dashVelocity * dt.asSeconds());

      sf::Vector2f pos = m_boss.getPosition();
      bool bounced = false;
      if (pos.x < 50.0f || pos.x > windowWidth - 50.0f) {
        m_dashVelocity.x = -m_dashVelocity.x;
        bounced = true;
      }
      if (pos.y < 50.0f || pos.y > windowHeight - 50.0f) {
        m_dashVelocity.y = -m_dashVelocity.y;
        bounced = true;
      }

      if (bounced) {
        m_bounceCount++;
        m_currentDashSpeed *= 1.10f;

        float len = std::sqrt(m_dashVelocity.x * m_dashVelocity.x +
                              m_dashVelocity.y * m_dashVelocity.y);
        if (len > 0.001f)
          m_dashVelocity = (m_dashVelocity / len) * m_currentDashSpeed;

        if (m_bounceCount < m_bounceLimit)
          playRicochetSound();

        m_boss.setPosition({std::clamp(pos.x, 51.0f, windowWidth - 51.0f),
                            std::clamp(pos.y, 51.0f, windowHeight - 51.0f)});

        if (m_bounceCount >= m_bounceLimit) {
          m_attackState = AttackState::Idle;
          m_attackTimer = 0.0f;
          m_bounceCount = 0;
          m_currentDashSpeed = 0.0f;
          m_boss.setColor(sf::Color::White);
        }
      }

      float currentRotation = m_boss.getRotation().asDegrees();
      float targetRotation =
          std::atan2(m_dashVelocity.y, m_dashVelocity.x) * 180.0f / 3.14159f +
          currentOffset;
      float rotationDiff = targetRotation - currentRotation;
      while (rotationDiff < -180.0f)
        rotationDiff += 360.0f;
      while (rotationDiff > 180.0f)
        rotationDiff -= 360.0f;

      m_boss.setRotation(
          sf::degrees(currentRotation + rotationDiff * 25.0f * dt.asSeconds()));
      break;
    }
    case AttackState::Returning:
    case AttackState::PhaseTransition:
      break;
    }
    break;
  }
  case BossPhase::Death: {
    sf::Vector2f targetDeathPos = {windowWidth / 2.0f,
                                   windowHeight / 2.0f - 100.0f};
    sf::Vector2f currentPos = m_boss.getPosition();
    sf::Vector2f diff = targetDeathPos - currentPos;
    float distance = std::sqrt(diff.x * diff.x + diff.y * diff.y);

    float lerpFactor = 3.0f * dt.asSeconds();
    m_boss.setPosition({currentPos.x + diff.x * lerpFactor,
                        currentPos.y + diff.y * lerpFactor});

    if (distance < 5.0f) {
      if (m_deathSound.getStatus() != sf::Sound::Status::Playing)
        m_deathSound.play();

      float wave = std::sin(m_spawnColorTimer * 10.0f) * 5.0f;
      m_boss.setRotation(sf::degrees(wave));

      newAlpha = std::max(0.0f, newAlpha - 30.0f * dt.asSeconds());
      sf::Color currentBossColor =
          (static_cast<int>(m_spawnColorTimer * 2.25f) % 2 == 0)
              ? sf::Color(255, 255, 255, static_cast<uint8_t>(newAlpha))
              : sf::Color(255, 0, 0, static_cast<uint8_t>(newAlpha));
      m_boss.setColor(currentBossColor);

      if (newAlpha <= 0.0f)
        m_active = false;
    }
    break;
  }
  }
}

void Boss::draw(sf::RenderWindow &window, const GameSettings &settings) {
  if (!m_active)
    return;

  window.draw(m_boss);
  if (m_bossPhase == BossPhase::Phase2 &&
      m_attackState == AttackState::Warning)
    window.draw(m_bossWarning);

  if (settings.showHitbox) {
    sf::CircleShape hitboxCircle;
    hitboxCircle.setFillColor(sf::Color::Transparent);
    hitboxCircle.setOutlineColor(sf::Color::Cyan);
    hitboxCircle.setOutlineThickness(2.0f);

    for (const auto &circle : getHandleHitboxes()) {
      hitboxCircle.setRadius(circle.radius);
      hitboxCircle.setOrigin({circle.radius, circle.radius});
      hitboxCircle.setPosition(circle.center);
      window.draw(hitboxCircle);
    }
    for (const auto &circle : getBrushHitboxes()) {
      hitboxCircle.setRadius(circle.radius);
      hitboxCircle.setOrigin({circle.radius, circle.radius});
      hitboxCircle.setPosition(circle.center);
      window.draw(hitboxCircle);
    }
  }
}

sf::FloatRect Boss::getBounds() { return m_boss.getGlobalBounds(); }

void Boss::loseHealth() {
  m_currentHP--;
  if (m_currentHP <= 0)
    m_active = false;
}

int Boss::getHealth() const { return m_currentHP; }

bool Boss::isAlive() const { return m_active; }

const std::vector<CollisionCircle> &Boss::getHandleHitboxes() {
  m_handleHitboxes.clear();

  sf::Transform t = m_boss.getTransform();
  sf::FloatRect bounds = m_boss.getLocalBounds();
  sf::Vector2f localStart = {bounds.size.x * 0.03f, bounds.size.y * 0.017f};
  sf::Vector2f localEnd = {bounds.size.x * 0.68f, bounds.size.y * 0.77f};

  int circlesCount = 10;
  float radius = 10.0f;

  for (int i = 0; i <= circlesCount; i++) {
    float tVal = static_cast<float>(i) / circlesCount;
    float localX = localStart.x + (localEnd.x - localStart.x) * tVal;
    float localY = localStart.y + (localEnd.y - localStart.y) * tVal;
    m_handleHitboxes.push_back({t.transformPoint({localX, localY}), radius});
  }

  return m_handleHitboxes;
}

const std::vector<CollisionCircle> &Boss::getBrushHitboxes() {
  m_brushHitboxes.clear();
  sf::Transform t = m_boss.getTransform();
  sf::FloatRect b = m_boss.getLocalBounds();
  float circleStartPointX = 0.565f;
  float circlePadding = 0.165f;
  float circleRadius = 43.0f;
  float tiltY = 0.035f;

  for (int x = 0; x < 3; ++x) {
    sf::Vector2f localPos = {b.size.x * (circleStartPointX + x * circlePadding),
                             b.size.y * (0.93f - (x * tiltY))};
    m_brushHitboxes.push_back({t.transformPoint(localPos), circleRadius});
  }

  return m_brushHitboxes;
}

void Boss::stopSound() {
  m_attackSound.stop();
  m_warningSound.stop();
  m_deathSound.stop();
  m_catLaughSound.stop();
  slowBrushSound.stop();
  fastBrushSound.stop();
}

void Boss::updateSfxVolume(float sfxScale, float multiplier) {
  float scale = sfxScale * multiplier;
  m_deathSound.setVolume(AudioConfig::BOSS_DEATH * scale);
  m_attackSound.setVolume(AudioConfig::BOSS_ATTACK * scale);
  m_warningSound.setVolume(AudioConfig::BOSS_WARNING * scale);
  m_catLaughSound.setVolume(AudioConfig::BOSS_CAT_LAUGH * scale);
  slowBrushSound.setVolume(AudioConfig::BOSS_SLOW_BRUSH * scale);
  fastBrushSound.setVolume(AudioConfig::BOSS_FAST_BRUSH * scale);
  for (auto &s : m_ricochetSounds)
    s.setVolume(AudioConfig::RICOCHET * scale);
}

void Boss::playRicochetSound() {
  for (auto &s : m_ricochetSounds) {
    if (s.getStatus() != sf::Sound::Status::Playing) {
      s.play();
      return;
    }
  }
}

BossPhase Boss::getPhase() const { return m_bossPhase; }

AttackState Boss::getAttackState() const { return m_attackState; }

