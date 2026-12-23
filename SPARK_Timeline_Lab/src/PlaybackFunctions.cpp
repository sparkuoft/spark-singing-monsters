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
    (void)s; (void)out; return Result::NotImplemented;
}
Result readPlaybackEvent(SoundProduction& s, PlaybackEvent& out) {
    (void)s; (void)out; return Result::NotImplemented;
}
} // namespace spark
