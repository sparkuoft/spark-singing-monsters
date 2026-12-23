#include "Timeline.h"
namespace spark {
bool validTrack(Track t) { return static_cast<unsigned>(t) < TRACK_COUNT; }
std::size_t indexOf(Track t) { return static_cast<std::size_t>(t); }
Ms simulatedSampleDuration(std::uint8_t id) {
    // Synthetic timing fixtures only. Replace using real WAV metadata in firmware.
    switch (id) { case 1: return 300; case 2: return 200; case 3: return 400; default: return 0; }
}
const char* nameOf(Track t) {
    switch(t) { case Track::Motor:return "MOTOR"; case Track::Accordion:return "ACCORDION";
    case Track::Brass:return "BRASS"; case Track::Percussion:return "PERCUSSION"; }
    return "INVALID_TRACK";
}
const char* nameOf(Result r) {
    switch(r) {
    case Result::Ok:return "OK"; case Result::InvalidArgument:return "INVALID_ARGUMENT";
    case Result::InvalidTrack:return "INVALID_TRACK"; case Result::Full:return "FULL";
    case Result::Busy:return "BUSY"; case Result::Overlap:return "OVERLAP";
    case Result::WrongTrack:return "WRONG_TRACK"; case Result::NotPlaying:return "NOT_PLAYING";
    case Result::NotLooping:return "NOT_LOOPING"; case Result::NotRecording:return "NOT_RECORDING";
    case Result::Empty:return "EMPTY"; case Result::IdExhausted:return "ID_EXHAUSTED";
    case Result::NotImplemented:return "NOT_IMPLEMENTED";
    }
    return "UNKNOWN";
}
const char* nameOf(Notice n) {
    switch(n) {
    case Notice::VoiceStarted:return "VOICE_STARTED"; case Notice::VoiceStopped:return "VOICE_STOPPED";
    case Notice::PlaybackStarted:return "PLAYBACK_STARTED"; case Notice::PlaybackStopped:return "PLAYBACK_STOPPED";
    case Notice::PlaybackFinished:return "PLAYBACK_FINISHED"; case Notice::LoopRestarted:return "LOOP_RESTARTED";
    case Notice::TrackCommitted:return "TRACK_COMMITTED"; case Notice::MuteChanged:return "MUTE_CHANGED";
    }
    return "UNKNOWN";
}
bool enqueueNotice(NotificationQueue& q, const PlaybackEvent& e) {
    if (q.count == NOTIFICATION_CAPACITY) { ++q.dropped; return false; }
    q.items[(q.head + q.count) % NOTIFICATION_CAPACITY] = e;
    ++q.count;
    return true;
}
bool dequeueNotice(NotificationQueue& q, PlaybackEvent& out) {
    if (q.count == 0) return false;
    out = q.items[q.head];
    q.head = (q.head + 1) % NOTIFICATION_CAPACITY;
    --q.count;
    return true;
}
} // namespace spark
