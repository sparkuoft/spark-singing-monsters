#include "Functions.h"
#include <cmath> // std::isfinite for frequency validation in your future functions.
#include <limits>

namespace spark {
// WORKED EXAMPLE. Read docs/GM_GUIDE.md before changing this function.
Result clearTimeline(SoundProduction& sound) {
    // 1. Check the precondition BEFORE changing any data.
    if (sound.state == State::Playing || sound.recording.active || sound.recording.pendingCommit) {
        return Result::Busy;
    }

    // 2. count says how many entries are in use. Clearing counts makes each track
    //    empty; the fixed arrays stay allocated for the next recording.
    for (std::size_t i = 0; i < TRACK_COUNT; ++i) {
        sound.timeline.tracks[i].count = 0;
    }

    // 3. Preserve name, length, ID counter, mute settings and playback status.
    //    Do not call a speaker/motor function: this is a data-only operation.
    return Result::Ok;
}
Result clearTrack(SoundProduction& sound, Track track) {
    if (validTrack(track) == false){
        return Result::InvalidTrack;
    }

    if (sound.state == State::Playing || sound.recording.active || sound.recording.pendingCommit) {
        return Result::Busy;
    }

    sound.timeline.tracks[indexOf(track)].count = 0;
    return Result::Ok;
}
Result setTimelineDuration(SoundProduction& sound, Ms durationMs) {
    // TODO: stopped-only; positive <= MAX_LOOP_MS; reject cutting existing events.
    (void)sound; (void)durationMs;
    return Result::NotImplemented;
}
Result addMotorEvent(SoundProduction& sound, int motorNum, double frequencyHz, Ms startMs, Ms durationMs) {
    // TODO Aynaz: choose committed vs recording buffer, validate, check same-motor
    // overlap, capacity and ID, then append. Failed calls must change nothing.
    (void)sound; (void)motorNum; (void)frequencyHz; (void)startMs; (void)durationMs;
    return Result::NotImplemented;
}
Result addInstrumentEvent(SoundProduction& sound, Track instrument, double frequencyHz, Ms startMs, Ms durationMs) {
    // TODO Aynaz: only Accordion or Brass. Simulated pitched voices may overlap.
    (void)sound; (void)instrument; (void)frequencyHz; (void)startMs; (void)durationMs;
    return Result::NotImplemented;
}
Result addSampleEvent(SoundProduction& sound, std::uint8_t sampleID, Ms startMs) {
    // TODO Sidney, later assignment: use simulatedSampleDuration(sampleID),
    // shared input-buffer routing, bounds and capacity checks; append one event.
    (void)sound; (void)sampleID; (void)startMs;
    return Result::NotImplemented;
}
} // namespace spark
