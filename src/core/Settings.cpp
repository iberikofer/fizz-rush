#include "core/Settings.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

namespace {
std::string trim(const std::string &str) {
  const std::string whitespace = " \t\r\n";
  size_t start = str.find_first_not_of(whitespace);
  if (start == std::string::npos)
    return "";
  size_t end = str.find_last_not_of(whitespace);
  return str.substr(start, end - start + 1);
}
} // namespace

void GameSettings::setMusicVolume(int value) {
  musicVolume = std::clamp(value, 0, 100);
  if (musicVolume > 0)
    lastMusicVolume = musicVolume;
  playMusic = (musicVolume > 0);
}

void GameSettings::setSfxVolume(int value) {
  sfxVolume = std::clamp(value, 0, 100);
  if (sfxVolume > 0)
    lastSfxVolume = sfxVolume;
  playSfx = (sfxVolume > 0);
}

void GameSettings::toggleMusicMute() {
  if (musicVolume > 0) {
    lastMusicVolume = musicVolume;
    setMusicVolume(0);
  } else {
    setMusicVolume(lastMusicVolume > 0 ? lastMusicVolume : 100);
  }
}

void GameSettings::toggleSfxMute() {
  if (sfxVolume > 0) {
    lastSfxVolume = sfxVolume;
    setSfxVolume(0);
  } else {
    setSfxVolume(lastSfxVolume > 0 ? lastSfxVolume : 100);
  }
}

void GameSettings::loadFromFile(const std::string &filename) {
  std::ifstream file(filename);
  if (!file.is_open()) {
    saveToFile(filename);
    return;
  }

  bool hasMusicVolume = false;
  bool hasSfxVolume = false;
  bool legacyPlayMusic = playMusic;
  bool legacyPlaySfx = playSfx;

  std::string line;
  while (std::getline(file, line)) {
    std::string trimmedLine = trim(line);
    if (trimmedLine.empty() || trimmedLine[0] == '#')
      continue;

    std::istringstream iss(trimmedLine);
    std::string key;
    if (std::getline(iss, key, '=')) {
      std::string value;
      if (std::getline(iss, value)) {
        key = trim(key);
        value = trim(value);
        try {
          int intValue = std::stoi(value);
          if (key == "difficulty")
            gameDifficulty = static_cast<GameDifficulty>(std::clamp(intValue, 0, 2));
          else if (key == "windowMode")
            windowMode = static_cast<WindowMode>(std::clamp(intValue, 0, 2));
          else if (key == "playMusic")
            legacyPlayMusic = (intValue != 0);
          else if (key == "playSfx")
            legacyPlaySfx = (intValue != 0);
          else if (key == "musicVolume") {
            setMusicVolume(intValue);
            hasMusicVolume = true;
          } else if (key == "sfxVolume") {
            setSfxVolume(intValue);
            hasSfxVolume = true;
          } else if (key == "VSync")
            VSync = (intValue != 0);
          else if (key == "showFps")
            showFps = (intValue != 0);
          else if (key == "showHitbox")
            showHitbox = (intValue != 0);
          else if (key == "ukrainianLanguage")
            ukrainianLanguage = (intValue != 0);
          else if (key == "devMode")
            devMode = (intValue != 0);
          else if (key == "debugResumeDelay")
            debugResumeDelay = std::clamp(intValue, 0, 3);
        } catch (...) {
          // Ignore parsing errors for individual lines
        }
      }
    }
  }

  if (!hasMusicVolume)
    setMusicVolume(legacyPlayMusic ? 100 : 0);
  if (!hasSfxVolume)
    setSfxVolume(legacyPlaySfx ? 100 : 0);
}

void GameSettings::saveToFile(const std::string &filename) const {
  std::ofstream file(filename);
  if (!file.is_open())
    return;

  file << "# 1 - ON, 0 - OFF. difficulty: 0 - easy, 1 - normal, 2 - hard\n";
  file << "# windowMode: 0 - windowed, 1 - borderless, 2 - fullscreen\n";
  file << "# musicVolume / sfxVolume: 0 - 100\n";
  file << "# devMode: 1 - enable F12 / LB+RB+Select debug panel\n\n";

  file << "difficulty=" << static_cast<int>(gameDifficulty) << "\n";
  file << "windowMode=" << static_cast<int>(windowMode) << "\n";
  file << "playMusic=" << playMusic << "\n";
  file << "playSfx=" << playSfx << "\n";
  file << "musicVolume=" << musicVolume << "\n";
  file << "sfxVolume=" << sfxVolume << "\n";
  file << "VSync=" << VSync << "\n";
  file << "showFps=" << showFps << "\n";
  file << "showHitbox=" << showHitbox << "\n";
  file << "ukrainianLanguage=" << ukrainianLanguage << "\n";
  file << "devMode=" << devMode << "\n";
  file << "debugResumeDelay=" << debugResumeDelay << "\n";
}

