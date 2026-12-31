#pragma once
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

struct plm_t;

class VideoAudioStream : public sf::SoundStream {
public:
  void configure(unsigned int sampleRate);
  void pushSamples(const float *interleavedStereo, unsigned int frameCount);
  void clear();
  void setEnded(bool ended);

private:
  bool onGetData(Chunk &data) override;
  void onSeek(sf::Time timeOffset) override;

  std::mutex m_mutex;
  std::deque<std::int16_t> m_queue;
  std::vector<std::int16_t> m_chunk;
  bool m_ended = false;
};

class VideoPlayer {
public:
  VideoPlayer();
  ~VideoPlayer();

  VideoPlayer(const VideoPlayer &) = delete;
  VideoPlayer &operator=(const VideoPlayer &) = delete;

  bool open(const std::string &filepath, float volumeScale);
  void update(float dtSeconds);
  void draw(sf::RenderWindow &window, float viewWidth, float viewHeight);

  void pause();
  void resume();
  void stop();
  void setVolume(float volumeScale);

  bool isOpen() const { return m_plm != nullptr; }
  bool isPaused() const { return m_paused; }
  bool hasEnded() const { return m_ended; }

private:
  void onVideoFrame(void *framePtr);
  void onAudioSamples(void *samplesPtr);

  static void videoCallback(plm_t *plm, void *frame, void *user);
  static void audioCallback(plm_t *plm, void *samples, void *user);

  plm_t *m_plm = nullptr;
  sf::Texture m_texture;
  sf::Sprite m_sprite;
  std::vector<std::uint8_t> m_rgbaBuffer;
  unsigned int m_width = 0;
  unsigned int m_height = 0;
  bool m_hasFrame = false;
  bool m_paused = false;
  bool m_ended = true;
  float m_volumeScale = 1.0f;
  VideoAudioStream m_audioStream;
};

