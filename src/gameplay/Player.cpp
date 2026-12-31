#include "gameplay/Player.hpp"
#include "core/Logger.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

Player::Player(float winWidth, float winHeight)
    : m_player(m_canTexture), m_aura(m_auraTexture1), m_arrow(m_arrowTexture),
      m_healthSprite(m_fullHeartTexture), m_wallSound(m_wallSoundBuffer),
      m_hitSound(m_hitSoundBuffer), m_rollSound(m_rollSoundBuffer) {
  (void)winWidth;
  (void)winHeight;
  m_rollSound.setLooping(true);
  m_wallSound.setVolume(AudioConfig::PLAYER_WALL);
  m_hitSound.setVolume(AudioConfig::PLAYER_HIT);
  m_rollSound.setVolume(AudioConfig::PLAYER_ROLL);
}

void Player::loadAssets(float startX, float startY) {
  if (!m_auraTexture1.loadFromFile("assets/images/player_aura_1.png"))
    Logger::error("player_aura_1.png load error!");
  if (!m_auraTexture2.loadFromFile("assets/images/player_aura_2.png"))
    Logger::error("player_aura_2.png load error!");
  if (!m_canRollTexture.loadFromFile("assets/images/player_can_rolled.png"))
    Logger::error("player_can_rolled.png load error!");
  if (!m_canTexture.loadFromFile("assets/images/player_can.png"))
    Logger::error("player_can.png load error!");
  if (!m_canRollSlowTexture.loadFromFile(
          "assets/images/player_can_rolled_slowed.png"))
    Logger::error("player_can_rolled_slowed.png load error!");
  if (!m_canSlowTexture.loadFromFile("assets/images/player_can_slowed.png"))
    Logger::error("player_can_slowed.png load error!");
  if (!m_fullHeartTexture.loadFromFile("assets/images/ui_heart_full.png"))
    Logger::error("ui_heart_full.png load error!");
  if (!m_emptyHeartTexture.loadFromFile("assets/images/ui_heart_empty_1.png"))
    Logger::error("ui_heart_empty_1.png load error!");
  if (!m_emptyHeartTexture2.loadFromFile("assets/images/ui_heart_empty_2.png"))
    Logger::error("ui_heart_empty_2.png load error!");
  if (!m_arrowTexture.loadFromFile("assets/images/player_arrow.png"))
    Logger::error("player_arrow.png load error!");
  if (!m_hitSoundBuffer.loadFromFile("assets/audio/sfx/player_hit.ogg"))
    Logger::error("player_hit.ogg load error!");
  if (!m_wallSoundBuffer.loadFromFile("assets/audio/sfx/player_wall.ogg"))
    Logger::error("player_wall.ogg load error!");
  if (!m_rollSoundBuffer.loadFromFile("assets/audio/sfx/player_roll.ogg"))
    Logger::error("player_roll.ogg load error!");

  m_player.setPosition({startX, startY});
  m_player.setTexture(m_canTexture, true);
  sf::FloatRect playerLocalBounds = m_player.getLocalBounds();
  m_player.setOrigin(
      {playerLocalBounds.size.x / 2.0f, playerLocalBounds.size.y / 2.0f});
  m_player.setScale({m_playerWidth, m_playerHeight});

  m_arrow.setPosition({startX, startY - 25.0f});
  m_arrow.setTexture(m_arrowTexture, true);
  sf::FloatRect arrowBounds = m_arrow.getLocalBounds();
  m_arrow.setOrigin({arrowBounds.size.x / 2.0f, arrowBounds.size.y});
  m_arrow.setScale({0.25f, 0.35f});

  m_aura.setPosition({startX, startY});
  m_aura.setTexture(m_auraTexture1, true);
  sf::FloatRect auraLocalBounds = m_aura.getLocalBounds();
  m_aura.setOrigin(
      {auraLocalBounds.size.x / 2.0f, auraLocalBounds.size.y / 2.0f});
  m_aura.setScale({m_playerWidth * 4.0f, m_playerHeight * 4.0f});

  m_healthSprite.setScale({0.15f, 0.15f});
}

void Player::update(sf::Time dt, float winWidth, float winHeight,
                    float machineLeftWall, float machineRightWall,
                    float machineUpWall, float wallPushBack, bool playWallSound,
                    int currentEpisode) {
  m_aura.setPosition(m_player.getPosition());
  m_aura.setRotation(m_player.getRotation());

  float inputX = 0.0f;
  float inputY = 0.0f;

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
    inputX -= 1.0f;
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
    inputX += 1.0f;
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
    inputY -= 1.0f;
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
    inputY += 1.0f;

  bool usingJoystick = false;
  if (inputX == 0.0f && inputY == 0.0f && sf::Joystick::isConnected(0)) {
    float joyX = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::X);
    float joyY = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::Y);
    float deadzone = 20.0f;

    if (std::abs(joyX) > deadzone || std::abs(joyY) > deadzone) {
      inputX = std::abs(joyX) > deadzone ? joyX / 100.0f : 0.0f;
      inputY = std::abs(joyY) > deadzone ? joyY / 100.0f : 0.0f;
      usingJoystick = true;
    }
  }

  if (currentEpisode == 0) {
    float targetRotation = 0.0f;

    if (inputX != 0.0f || inputY != 0.0f) {
      m_playerMoved = true;

      if (!usingJoystick && std::abs(inputX) > std::abs(inputY)) {
        targetRotation = 0.0f;
      } else {
        float angleRad = std::atan2(inputY, inputX);
        float angleDeg = angleRad * 180.0f / 3.14159f;
        targetRotation = angleDeg + 90.0f;
      }

      float length = std::sqrt(inputX * inputX + inputY * inputY);
      if (length > 1.0f) {
        inputX /= length;
        inputY /= length;
      }

      m_player.move(
          {inputX * m_speed * dt.asSeconds(), inputY * m_speed * dt.asSeconds()});
    }

    float currentAngle = m_player.getRotation().asDegrees();
    float diff = targetRotation - currentAngle;
    while (diff < -180.0f)
      diff += 360.0f;
    while (diff > 180.0f)
      diff -= 360.0f;

    float rotationSpeed = 900.0f * dt.asSeconds();
    if (std::abs(diff) < rotationSpeed)
      m_player.setRotation(sf::degrees(targetRotation));
    else
      m_player.setRotation(
          sf::degrees(currentAngle + (diff > 0 ? rotationSpeed : -rotationSpeed)));
  } else if (currentEpisode == 1) {
    m_playerMoved = (inputX != 0.0f || inputY != 0.0f);
    bool isOnCarpet = (m_carpetMultiplier >= 1.0f);
    float effectiveMult =
        isOnCarpet ? 1.0f
                   : (m_isInvincible ? m_invincibilityMultiplier
                                     : m_carpetMultiplier);

    if (m_playerMoved) {
      float length = std::sqrt(inputX * inputX + inputY * inputY);
      if (length > 1.0f) {
        inputX /= length;
        inputY /= length;
      }
      m_player.move({inputX * m_speed * effectiveMult * dt.asSeconds(),
                     inputY * m_speed * effectiveMult * dt.asSeconds()});

      float angleRad = std::atan2(inputY, inputX);
      float targetRotation = angleRad * 180.0f / 3.14159f;
      float currentAngle = m_player.getRotation().asDegrees();
      float diff = targetRotation - currentAngle;
      while (diff < -180.0f)
        diff += 360.0f;
      while (diff > 180.0f)
        diff -= 360.0f;

      float rotationSpeed = 900.0f * dt.asSeconds();
      if (std::abs(diff) < rotationSpeed)
        m_player.setRotation(sf::degrees(targetRotation));
      else
        m_player.setRotation(sf::degrees(
            currentAngle + (diff > 0 ? rotationSpeed : -rotationSpeed)));

      m_rollAnimTimer += dt.asSeconds();
      if (m_rollAnimTimer > 0.1f) {
        m_rollAnimTimer = 0.0f;
        m_isRollTexture = !m_isRollTexture;

        if (isOnCarpet) {
          m_isRollTexture ? m_player.setTexture(m_canRollTexture, true)
                          : m_player.setTexture(m_canTexture, true);
        } else {
          m_isRollTexture ? m_player.setTexture(m_canRollSlowTexture, true)
                          : m_player.setTexture(m_canSlowTexture, true);
        }
      }
    } else {
      float currentAngle = m_player.getRotation().asDegrees();
      if (std::abs(currentAngle) > 1.0f) {
        float diff = 0.0f - currentAngle;
        while (diff < -180.0f)
          diff += 360.0f;
        while (diff > 180.0f)
          diff -= 360.0f;
        m_player.rotate(sf::degrees(diff * 5.0f * dt.asSeconds()));
      }

      m_player.setTexture(isOnCarpet ? m_canTexture : m_canSlowTexture, true);
      m_isRollTexture = false;
    }

    m_velocity = {0.0f, 0.0f};

    if (m_playerMoved) {
      if (m_rollSound.getStatus() != sf::Sound::Status::Playing)
        m_rollSound.play();
      m_rollSound.setPitch(effectiveMult >= 1.0f
                               ? 1.0f
                               : (effectiveMult >= 0.85f ? 0.8f : 0.5f));
    } else {
      m_rollSound.stop();
    }
  } else if (currentEpisode == 2) {
    bool isMovingInput = (inputX != 0.0f || inputY != 0.0f);
    m_playerMoved = isMovingInput;
    m_player.setTexture(m_canTexture, true);
    m_player.setColor(sf::Color::White);

    if (isMovingInput) {
      float length = std::sqrt(inputX * inputX + inputY * inputY);
      if (length > 1.0f) {
        inputX /= length;
        inputY /= length;
      }

      m_velocity.x += inputX * m_acceleration * dt.asSeconds();
      m_velocity.y += inputY * m_acceleration * dt.asSeconds();
    }

    m_velocity -= m_velocity * m_friction * dt.asSeconds();

    float currentSpeed =
        std::sqrt(m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y);
    if (currentSpeed > m_speed) {
      float scale = m_speed / currentSpeed;
      m_velocity *= scale;
      currentSpeed = m_speed;
    }

    m_player.move(m_velocity * dt.asSeconds());

    float spinSpeed = (m_velocity.x < 0) ? -720.0f : 720.0f;
    m_player.rotate(sf::degrees(spinSpeed * dt.asSeconds()));

    if (currentSpeed > 50.0f) {
      if (m_rollSound.getStatus() != sf::Sound::Status::Playing)
        m_rollSound.play();
    } else {
      m_rollSound.stop();
    }
  }

  m_wallSoundTimer += dt.asSeconds();
  checkWorldCollision(winWidth, winHeight, machineLeftWall, machineRightWall,
                      machineUpWall, wallPushBack, playWallSound);

  if (m_isInvincible) {
    m_showAura = true;
    m_invincibilityTimer += dt.asSeconds();

    if (static_cast<int>(m_invincibilityTimer * 10.0f) % 2 == 0)
      m_player.setColor(sf::Color(255, 255, 255, 150));
    else
      m_player.setColor(sf::Color(255, 255, 255, 255));

    float wave = std::sin(m_invincibilityTimer * 20.0f);
    float baseAuraScale = m_playerWidth * 4.0f;
    float wobble = wave * 0.005f;
    m_aura.setScale({baseAuraScale + wobble, baseAuraScale + wobble});

    int auraFrame = static_cast<int>(m_invincibilityTimer * 10.0f);
    m_aura.setTexture((auraFrame % 2 == 0) ? m_auraTexture1 : m_auraTexture2);

    if (m_invincibilityTimer >= m_maxInvincibilityTime) {
      m_isInvincible = false;
      m_showAura = false;
      m_invincibilityTimer = 0.0f;
      m_invincibilityMultiplier = 1.0f;
      m_player.setColor(sf::Color(255, 255, 255, 255));
    }
  }

  if (!m_playerMoved) {
    m_waveTotalTime += dt.asSeconds();
    float bobbing = std::sin(m_waveTotalTime * 15.0f) * 10.0f;
    m_arrow.setPosition(
        {m_player.getPosition().x, m_player.getPosition().y - 70.0f + bobbing});
  } else {
    m_arrow.setColor(sf::Color::Transparent);
  }
}

void Player::stopSound() {
  m_rollSound.stop();
  m_hitSound.stop();
  m_wallSound.stop();
}

void Player::updateSfxVolume(float sfxScale) {
  m_rollSound.setVolume(AudioConfig::PLAYER_ROLL * sfxScale);
  m_hitSound.setVolume(AudioConfig::PLAYER_HIT * sfxScale);
  m_wallSound.setVolume(AudioConfig::PLAYER_WALL * sfxScale);
}

void Player::checkWorldCollision(float winWidth, float winHeight,
                                 float leftWall, float rightWall, float topWall,
                                 float wallPushBack, bool playWallSound) {
  sf::FloatRect spriteBounds = m_player.getGlobalBounds();
  float spriteHalfWidth = spriteBounds.size.x / 2.0f;
  float spriteHalfHeight = spriteBounds.size.y / 2.0f;

  if (m_player.getPosition().x < leftWall + spriteHalfWidth) {
    m_player.setPosition(
        {leftWall + spriteHalfWidth + wallPushBack, m_player.getPosition().y});
    if (m_wallSoundTimer >= m_wallSoundInterval && playWallSound) {
      m_wallSound.play();
      m_wallSoundTimer = 0.0f;
    }
  }
  if (m_player.getPosition().y < topWall + spriteHalfHeight) {
    m_player.setPosition(
        {m_player.getPosition().x, topWall + spriteHalfHeight + wallPushBack});
    if (m_wallSoundTimer >= m_wallSoundInterval && playWallSound) {
      m_wallSound.play();
      m_wallSoundTimer = 0.0f;
    }
  }
  if (m_player.getPosition().x > winWidth - rightWall - spriteHalfWidth) {
    m_player.setPosition(
        {winWidth - rightWall - spriteHalfWidth - wallPushBack,
         m_player.getPosition().y});
    if (m_wallSoundTimer >= m_wallSoundInterval && playWallSound) {
      m_wallSound.play();
      m_wallSoundTimer = 0.0f;
    }
  }
  if (m_player.getPosition().y + spriteHalfHeight > winHeight) {
    m_player.setPosition(
        {m_player.getPosition().x, winHeight - spriteHalfHeight});
    if (m_wallSoundTimer >= m_wallSoundInterval && playWallSound) {
      m_wallSoundTimer = 0.0f;
    }
  }
}

bool Player::hasPlayerMoved() { return m_playerMoved; }

sf::FloatRect Player::getPlayerHitbox() { return m_player.getGlobalBounds(); }

void Player::gainHealth(int amount) {
  if (m_HP < m_maxHP) {
    m_HP += amount;
    if (m_HP > m_maxHP)
      m_HP = m_maxHP;
  }
}

int Player::getHealth() { return m_HP; }

void Player::setHealth(int hp) {
  m_HP = std::clamp(hp, 0, m_maxHP);
}

float Player::getEffectiveSpeed() const {
  bool onCarpet = (m_carpetMultiplier >= 1.0f);
  float mult = onCarpet ? 1.0f
                        : (m_isInvincible ? m_invincibilityMultiplier
                                          : m_carpetMultiplier);
  return m_speed * mult;
}

int Player::loseHealth() {
  if (m_godMode)
    return m_HP;
  if (!m_isInvincible) {
    m_showAura = true;
    --m_HP;
    if (m_HP <= 0) {
      m_HP = 0;
      m_hitSound.stop();
      m_wallSound.stop();
    } else {
      m_hitSound.play();
    }
    if (m_maxInvincibilityTime != 0.0f) {
      m_isInvincible = true;
      m_invincibilityTimer = 0.0f;
    }
  }
  return m_HP;
}

void Player::resetGame(float startPosX, float startPosY, int maxHP,
                       float difficultySpeed, float invincibilityDuration,
                       GameDifficulty difficulty) {
  m_player.setPosition({startPosX, startPosY});
  m_maxHP = maxHP;
  m_HP = maxHP;
  m_isInvincible = false;
  m_invincibilityTimer = 0.0f;
  m_showAura = false;
  m_isDying = false;
  m_playerMoved = false;
  m_basicSpeed = difficultySpeed;
  m_speed = m_basicSpeed;
  m_carpetMultiplier = 1.0f;
  m_invincibilityMultiplier = 1.0f;
  m_player.setRotation(sf::degrees(0));
  m_maxInvincibilityTime = invincibilityDuration;
  m_difficulty = difficulty;
  m_player.setColor(sf::Color::White);
  m_player.setScale({m_playerWidth, m_playerHeight});
  m_arrow.setColor(sf::Color::White);
  m_velocity = {0.0f, 0.0f};
  m_acceleration = 1500.0f;
  m_friction = 2.0f;
}

sf::Vector2f Player::getPosition() { return m_player.getPosition(); }

void Player::startNextEpisode(float startX, float startY) {
  m_player.setPosition({startX, startY});
  m_player.setRotation(sf::degrees(0));
  m_carpetMultiplier = 1.0f;
  m_invincibilityMultiplier = 1.0f;
  m_playerMoved = false;
  m_aura.setPosition({startX, startY});
  m_arrow.setPosition({startX, startY - 70.0f});
  m_arrow.setColor(sf::Color::White);
  m_velocity = {0.0f, 0.0f};
}

void Player::draw(sf::RenderWindow &window, const GameSettings &gameSettings) {
  if (m_showAura)
    window.draw(m_aura);

  window.draw(m_player);

  if (!m_playerMoved)
    window.draw(m_arrow);

  if (!m_isDying) {
    for (int i = 0; i < m_maxHP; i++) {
      if (i < m_HP) {
        m_healthSprite.setTexture(m_fullHeartTexture, true);
      } else {
        if (m_isInvincible && std::sin(m_invincibilityTimer * 20.0f) > 0)
          m_healthSprite.setTexture(m_emptyHeartTexture2, true);
        else
          m_healthSprite.setTexture(m_emptyHeartTexture, true);
      }
      m_healthSprite.setPosition({15.0f, 25.0f + i * 75.0f});
      window.draw(m_healthSprite);
    }
  }

  if (gameSettings.showHitbox) {
    const auto &debugCircles = getHitboxes();
    sf::CircleShape debugShape;
    debugShape.setFillColor(sf::Color::Transparent);
    debugShape.setOutlineColor(sf::Color::Cyan);
    debugShape.setOutlineThickness(3.0f);

    for (const auto &circle : debugCircles) {
      debugShape.setRadius(circle.radius);
      debugShape.setOrigin({circle.radius, circle.radius});
      debugShape.setPosition(circle.center);
      window.draw(debugShape);
    }
  }
}

const std::vector<CollisionCircle> &Player::getHitboxes() {
  m_hitboxes.clear();

  sf::FloatRect localBounds = m_player.getLocalBounds();
  float realWidth = localBounds.size.x * m_player.getScale().x;

  float easyRadius = (realWidth / 2.0f) * 0.75f;
  float normalRadius = (realWidth / 2.0f) * 0.85f;
  float hardRadius = (realWidth / 2.0f) * 0.9f;

  sf::Transform trans = m_player.getTransform();
  float localX = localBounds.size.x / 2.0f;

  if (m_difficulty == GameDifficulty::Easy) {
    m_hitboxes.push_back(
        {trans.transformPoint({localX, localBounds.size.y * 0.3f}), easyRadius});
    m_hitboxes.push_back(
        {trans.transformPoint({localX, localBounds.size.y * 0.7f}), easyRadius});
  } else if (m_difficulty == GameDifficulty::Normal) {
    m_hitboxes.push_back(
        {trans.transformPoint({localX, localBounds.size.y * 0.25f}),
         normalRadius});
    m_hitboxes.push_back(
        {trans.transformPoint({localX, localBounds.size.y * 0.75f}),
         normalRadius});
  } else {
    m_hitboxes.push_back(
        {trans.transformPoint({localX, localBounds.size.y * 0.15f}), hardRadius});
    m_hitboxes.push_back(
        {trans.transformPoint({localX, localBounds.size.y * 0.5f}), hardRadius});
    m_hitboxes.push_back(
        {trans.transformPoint({localX, localBounds.size.y * 0.85f}), hardRadius});
  }

  return m_hitboxes;
}

void Player::updateCarpetSpeed(bool isOnCarpet) {
  if (isOnCarpet) {
    m_carpetMultiplier = 1.0f;
    m_invincibilityMultiplier = 1.0f;
  } else {
    m_carpetMultiplier = (m_difficulty == GameDifficulty::Hard) ? 1.0f : 0.75f;
    m_invincibilityMultiplier =
        (m_difficulty == GameDifficulty::Normal) ? 0.9f : 1.0f;
  }
}

void Player::prepareForDeathAnim() {
  m_player.setTexture(m_canTexture, true);
  m_showAura = false;
  m_isInvincible = false;
  m_invincibilityTimer = 0.0f;
  m_isDying = true;
  stopSound();
}

