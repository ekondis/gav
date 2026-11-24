#include "OriginalSound.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <vector>

namespace {
constexpr unsigned sampleRate = 44100;
constexpr unsigned tickFrames = sampleRate / 60;
constexpr unsigned gateFrames = 132;

bool silent(const std::vector<std::int16_t> &pcm, unsigned first, unsigned last) {
  return std::all_of(pcm.begin() + first, pcm.begin() + last,
                     [](std::int16_t sample) { return sample == 0; });
}

unsigned risingCrossings(const std::vector<std::int16_t> &pcm) {
  unsigned count = 0;
  for (std::size_t i = 1; i < pcm.size(); ++i)
    if (pcm[i - 1] < 0 && pcm[i] >= 0)
      ++count;
  return count;
}
} // namespace

int main() {
  original::Sound sound;
  sound.configure(sampleRate);
  for (bool point : {true, false}) {
    for (int tick = 0; tick < 21; ++tick)
      sound.enqueueRallyTick(point, 60);
    std::vector<std::int16_t> pcm(22 * tickFrames);
    // Callback chunks need not line up with either speaker gates or game ticks.
    for (std::size_t pos = 0; pos < pcm.size(); pos += 512)
      sound.mix(pcm.data() + pos, std::min<std::size_t>(512, pcm.size() - pos));
    for (unsigned tick = 0; tick < 21; ++tick) {
      const unsigned start = tick * tickFrames;
      assert(silent(pcm, start, start + gateFrames));
      assert(!silent(pcm, start + gateFrames, start + tickFrames));
      assert(std::equal(pcm.begin(), pcm.begin() + tickFrames, pcm.begin() + start));
    }
    assert(silent(pcm, 21 * tickFrames, 22 * tickFrames));
    const std::vector<std::int16_t> firstTick(pcm.begin(), pcm.begin() + tickFrames);
    const unsigned crossings = risingCrossings(firstTick);
    if (point)
      assert(crossings >= 67 && crossings <= 70);
    else
      assert(crossings >= 1 && crossings <= 2);
    for (auto sample : pcm)
      assert(std::abs(static_cast<int>(sample)) <= 5898);
  }

  sound.enqueueMenuPulse();
  std::vector<std::int16_t> menu(66);
  sound.mix(menu.data(), menu.size());
  assert(!silent(menu, 0, 22));
  assert(silent(menu, 22, menu.size()));
  for (auto sample : menu)
    assert(std::abs(static_cast<int>(sample)) <= 590);

  sound.configure(sampleRate, 512);
  sound.enqueueRallyTick(true, 60);
  std::vector<std::int16_t> delayed(512 + tickFrames);
  sound.mix(delayed.data(), delayed.size());
  assert(silent(delayed, 0, 512 + gateFrames));
  assert(!silent(delayed, 512 + gateFrames, delayed.size()));

  sound.enqueueRallyTick(false, 60);
  sound.clear();
  std::vector<std::int16_t> cleared(512 + tickFrames);
  sound.mix(cleared.data(), cleared.size());
  assert(silent(cleared, 0, cleared.size()));

  // Forty 80Hz ticks last exactly half a second, even with fractional frames.
  sound.configure(sampleRate);
  for (int tick = 0; tick < 40; ++tick)
    sound.enqueueRallyTick(true, 80);
  sound.enqueueMenuPulse();
  std::vector<std::int16_t> fractional(sampleRate / 2 + 22);
  sound.mix(fractional.data(), fractional.size());
  assert(std::equal(menu.begin(), menu.begin() + 22, fractional.end() - 22));
}
