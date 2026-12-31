#include "ui/VideoPlayer.hpp"
#include "core/Logger.hpp"
#include <algorithm>
#include <cmath>

#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg.h"

namespace {
constexpr std::size_t MAX_AUDIO_CHUNK_SAMPLES = 4096;
constexpr std::size_t SILENCE_FALLBACK_SAMPLES = 1024;
} // namespace

void VideoAudioStream::configure(unsigned int sampleRate) {
  stop();
  clear();
  setEnded(false);
  initialize(2, sampleRate,
             {sf::SoundChannel::FrontLeft, sf::SoundChannel::FrontRight});
}

void VideoAudioStream::pushSamples(const float *interleavedStereo,
                                   unsigned int frameCount) {
  std::lock_guard<std::mutex> lock(m_mutex);
  std::size_t total = static_cast<std::size_t>(frameCount) * 2;
  for (std::size_t i = 0; i < total; ++i) {
    float s = std::clamp(interleavedStereo[i], -1.0f, 1.0f);
    m_queue.push_back(static_cast<std::int16_t>(s * 32767.0f));
  }
}

void VideoAudioStream::clear() {
  std::lock_guard<std::mutex> lock(m_mutex);
  m_queue.clear();
}

void VideoAudioStream::setEnded(bool ended) {
  std::lock_guard<std::mutex> lock(m_mutex);
  m_ended = ended;
}

bool VideoAudioStream::onGetData(Chunk &data) {
  std::lock_guard<std::mutex> lock(m_mutex);
  if (m_queue.empty()) {
    if (m_ended)
      return false;
    m_chunk.assign(SILENCE_FALLBACK_SAMPLES, 0);
    data.samples = m_chunk.data();
    data.sampleCount = m_chunk.size();
    return true;
  }

  std::size_t count = std::min(m_queue.size(), MAX_AUDIO_CHUNK_SAMPLES);
  // Keep stereo frames aligned
  if (count % 2 != 0 && count > 1)
    --count;
  m_chunk.resize(count);
  for (std::size_t i = 0; i < count; ++i) {
    m_chunk[i] = m_queue.front();
    m_queue.pop_front();
  }
  data.samples = m_chunk.data();
  data.sampleCount = m_chunk.size();
  return true;
}

void VideoAudioStream::onSeek(sf::Time) {
  clear();
}

VideoPlayer::VideoPlayer() : m_sprite(m_texture) {}

VideoPlayer::~VideoPlayer() { stop(); }

void VideoPlayer::videoCallback(plm_t *, void *frame, void *user) {
  static_cast<VideoPlayer *>(user)->onVideoFrame(frame);
}

void VideoPlayer::audioCallback(plm_t *, void *samples, void *user) {
  static_cast<VideoPlayer *>(user)->onAudioSamples(samples);
}

void VideoPlayer::onVideoFrame(void *framePtr) {
  auto *frame = static_cast<plm_frame_t *>(framePtr);
  if (!frame || m_rgbaBuffer.empty())
    return;
  plm_frame_to_rgba(frame, m_rgbaBuffer.data(),
                    static_cast<int>(m_width * 4));
  m_texture.update(m_rgbaBuffer.data());
  m_hasFrame = true;
}

void VideoPlayer::onAudioSamples(void *samplesPtr) {
  auto *samples = static_cast<plm_samples_t *>(samplesPtr);
  if (!samples)
    return;
  m_audioStream.pushSamples(samples->interleaved, samples->count);
}

bool VideoPlayer::open(const std::string &filepath, float volumeScale) {
  stop();
  m_volumeScale = std::clamp(volumeScale, 0.0f, 1.0f);

  m_plm = plm_create_with_filename(filepath.c_str());
  if (!m_plm) {
    Logger::error("Failed to open cutscene video: " + filepath);
    m_ended = true;
    return false;
  }

  m_width = static_cast<unsigned int>(plm_get_width(m_plm));
  m_height = static_cast<unsigned int>(plm_get_height(m_plm));
  if (m_width == 0 || m_height == 0) {
    Logger::error("Invalid cutscene video dimensions: " + filepath);
    plm_destroy(m_plm);
    m_plm = nullptr;
    m_ended = true;
    return false;
  }

  if (!m_texture.resize({m_width, m_height})) {
    Logger::error("Failed to allocate video texture: " + filepath);
    plm_destroy(m_plm);
    m_plm = nullptr;
    m_ended = true;
    return false;
  }
  m_texture.setSmooth(true);
  m_sprite.setTexture(m_texture, true);

  // Fill with opaque black (alpha=255), because plm_frame_to_rgba leaves alpha untouched
  m_rgbaBuffer.assign(static_cast<std::size_t>(m_width) * m_height * 4, 255);
  m_hasFrame = false;
  m_paused = false;
  m_ended = false;

  plm_set_video_decode_callback(
      m_plm, reinterpret_cast<plm_video_decode_callback>(videoCallback), this);

  if (plm_get_num_audio_streams(m_plm) > 0) {
    plm_set_audio_enabled(m_plm, 1);
    plm_set_audio_decode_callback(
        m_plm, reinterpret_cast<plm_audio_decode_callback>(audioCallback),
        this);
    plm_set_audio_lead_time(m_plm, 0.12);
    unsigned int sampleRate =
        static_cast<unsigned int>(plm_get_samplerate(m_plm));
    if (sampleRate == 0)
      sampleRate = 44100;
    m_audioStream.configure(sampleRate);
    m_audioStream.setVolume(100.0f * m_volumeScale);
    // Decode initial audio lead-in and first video frame
    plm_decode(m_plm, 0.05);
    m_audioStream.play();
  } else {
    plm_set_audio_enabled(m_plm, 0);
    plm_decode(m_plm, 0.01);
  }

  return true;
}

void VideoPlayer::update(float dtSeconds) {
  if (!m_plm || m_paused || m_ended)
    return;

  plm_decode(m_plm, static_cast<double>(dtSeconds));
  if (plm_has_ended(m_plm)) {
    m_ended = true;
    m_audioStream.setEnded(true);
  }
}

void VideoPlayer::draw(sf::RenderWindow &window, float viewWidth,
                       float viewHeight) {
  if (!m_plm || !m_hasFrame)
    return;

  float scaleX = viewWidth / static_cast<float>(m_width);
  float scaleY = viewHeight / static_cast<float>(m_height);
  float scale = std::min(scaleX, scaleY);
  m_sprite.setScale({scale, scale});
  float drawW = static_cast<float>(m_width) * scale;
  float drawH = static_cast<float>(m_height) * scale;
  m_sprite.setPosition({(viewWidth - drawW) / 2.0f, (viewHeight - drawH) / 2.0f});
  window.draw(m_sprite);
}

void VideoPlayer::pause() {
  if (!m_plm || m_paused)
    return;
  m_paused = true;
  if (m_audioStream.getStatus() == sf::Sound::Status::Playing)
    m_audioStream.pause();
}

void VideoPlayer::resume() {
  if (!m_plm || !m_paused)
    return;
  m_paused = false;
  if (m_audioStream.getStatus() == sf::Sound::Status::Paused)
    m_audioStream.play();
}

void VideoPlayer::stop() {
  m_audioStream.setEnded(true);
  m_audioStream.stop();
  m_audioStream.clear();
  if (m_plm) {
    plm_destroy(m_plm);
    m_plm = nullptr;
  }
  m_rgbaBuffer.clear();
  m_hasFrame = false;
  m_paused = false;
  m_ended = true;
}

void VideoPlayer::setVolume(float volumeScale) {
  m_volumeScale = std::clamp(volumeScale, 0.0f, 1.0f);
  m_audioStream.setVolume(100.0f * m_volumeScale);
}

