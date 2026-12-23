#pragma once
#include "Timeline.h"

namespace spark {
// One shared context holds the timeline, recording state, clock and output.
// Call these only from the ECE3 owner loop/task. Other tasks will send commands.
Result clearTimeline(SoundProduction& sound); // WORKED EXAMPLE: complete.
Result clearTrack(SoundProduction& sound, Track track);
Result setTimelineDuration(SoundProduction& sound, Ms durationMs);
Result addMotorEvent(SoundProduction& sound, int motorNum, double frequencyHz,
                     Ms startMs, Ms durationMs);
Result addInstrumentEvent(SoundProduction& sound, Track instrument, double frequencyHz,
                          Ms startMs, Ms durationMs);
Result addSampleEvent(SoundProduction& sound, std::uint8_t sampleID, Ms startMs);
Result beginRecording(SoundProduction& sound, Track track);
Result commitRecording(SoundProduction& sound);
Result cancelRecording(SoundProduction& sound);
Result startPlayback(SoundProduction& sound, bool loop);
Result stopPlayback(SoundProduction& sound);
Result setTrackMuted(SoundProduction& sound, Track track, bool muted);
Result updateSoundProduction(SoundProduction& sound);
Result getPlaybackStatus(const SoundProduction& sound, PlaybackStatus& out);
Result readPlaybackEvent(SoundProduction& sound, PlaybackEvent& out);
} // namespace spark
