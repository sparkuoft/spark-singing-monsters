#include "Functions.h"
namespace spark {
// These are honest placeholders, not a second implementation of playback.
// Each contract and its test group are documented in docs/FUNCTION_SPECS.md.
Result beginRecording(SoundProduction& s, Track t) {
    (void)s; (void)t; return Result::NotImplemented;
}
Result commitRecording(SoundProduction& s) {
    (void)s; return Result::NotImplemented;
}
Result cancelRecording(SoundProduction& s) {
    (void)s; return Result::NotImplemented;
}
Result startPlayback(SoundProduction& s, bool loop) {
    (void)s; (void)loop; return Result::NotImplemented;
}
Result stopPlayback(SoundProduction& s) {
    (void)s; return Result::NotImplemented;
}
Result setTrackMuted(SoundProduction& s, Track t, bool muted) {
    (void)s; (void)t; (void)muted; return Result::NotImplemented;
}
Result updateSoundProduction(SoundProduction& s) {
    // TODO Aynaz: use unsigned clock deltas, process boundaries, commit takes,
    // stop unwanted voices BEFORE starting desired voices at their current age.
    (void)s; return Result::NotImplemented;
}
Result getPlaybackStatus(const SoundProduction& s, PlaybackStatus& out) {
    out.state = s.state;
    out.loop = s.loop;
    out.positionMs = s.positionMs;
    out.lengthMs = s.timeline.lengthMs;
    out.cycle = s.cycle;
    for (std::size_t i = 0; i < TRACK_COUNT; ++i) {
        out.muted[i] = s.muted[i];
    }
    out.recording = s.recording.active;
    out.pendingCommit = s.recording.pendingCommit;
    out.droppedNotifications = s.notifications.dropped;
    return Result::Ok;
}
Result readPlaybackEvent(SoundProduction& s, PlaybackEvent& out) {
    (void)s; (void)out; return Result::NotImplemented;
}
} // namespace spark
