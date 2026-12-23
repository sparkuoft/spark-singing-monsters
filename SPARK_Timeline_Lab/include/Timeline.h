#pragma once
#include <cstddef>
#include <cstdint>

// Portable C++ types. No Arduino, GPIO, WAV, or FreeRTOS dependency here.
namespace spark {
using Ms = std::uint32_t;
constexpr std::size_t TRACK_COUNT = 4;
constexpr std::size_t EVENTS_PER_TRACK = 16; // Training capacity, NOT a measured ESP32 limit.
constexpr std::size_t MAX_VOICES = TRACK_COUNT * EVENTS_PER_TRACK;
constexpr std::size_t NOTIFICATION_CAPACITY = 32;
constexpr int MOTOR_COUNT = 3;
constexpr Ms DEFAULT_LOOP_MS = 8000;
constexpr Ms MAX_LOOP_MS = 60000;

enum class Track : std::uint8_t { Motor, Accordion, Brass, Percussion };
enum class Kind : std::uint8_t { MotorNote, InstrumentNote, Sample };
enum class Result {
    Ok, InvalidArgument, InvalidTrack, Full, Busy, Overlap, WrongTrack,
    NotPlaying, NotLooping, NotRecording, Empty, IdExhausted, NotImplemented
};
enum class State { Stopped, Playing, Finished };
enum class Notice { VoiceStarted, VoiceStopped, PlaybackStarted, PlaybackStopped,
                    PlaybackFinished, LoopRestarted, TrackCommitted, MuteChanged };

struct Event {
    std::uint32_t id = 0; // Unique within this SoundProduction session; zero is unused.
    Kind kind = Kind::MotorNote;
    int motorNum = 0; // Only for MotorNote; numbering starts at 1.
    double frequencyHz = 0;
    std::uint8_t sampleID = 0;
    Ms startMs = 0;
    Ms durationMs = 0;
};
struct TrackData {
    Event events[EVENTS_PER_TRACK]{};
    std::size_t count = 0; // Only indices [0, count) contain live events.
};
struct Timeline {
    TrackData tracks[TRACK_COUNT]{};
    Ms lengthMs = DEFAULT_LOOP_MS;
    const char* name = "Practice loop"; // Use a string literal or other long-lived storage.
    std::uint32_t nextEventId = 1;
};
struct Recording {
    bool active = false;
    bool pendingCommit = false;
    Track track = Track::Motor;
    TrackData take{}; // A replacement take; the committed track keeps playing.
};
struct Voice {
    bool active = false;
    Track track = Track::Motor;
    Event event{};
    std::uint64_t cycle = 0;
};
struct PlaybackEvent {
    Notice type = Notice::PlaybackStarted;
    Track track = Track::Motor; // Ignore for whole-playback notices.
    std::uint32_t eventId = 0;
    std::uint64_t cycle = 0;
    Ms positionMs = 0;
    Ms offsetMs = 0; // Age within a resumed/late-started sound.
    bool muted = false;
};
struct NotificationQueue {
    PlaybackEvent items[NOTIFICATION_CAPACITY]{};
    std::size_t head = 0;
    std::size_t count = 0;
    std::uint32_t dropped = 0;
};
struct PlaybackStatus {
    State state = State::Stopped;
    bool loop = false;
    Ms positionMs = 0;
    Ms lengthMs = 0;
    std::uint64_t cycle = 0;
    bool muted[TRACK_COUNT]{};
    bool recording = false;
    bool pendingCommit = false;
    std::uint32_t droppedNotifications = 0;
};

// A clock is something that supplies time. The simulator supplies pretend time.
struct Clock {
    virtual ~Clock() = default;
    virtual Ms nowMs() const = 0;
};
// This is the only boundary the eventual scheduler uses to command sound.
// 'offsetMs' is essential: unmute must resume from the correct sound position.
struct Output {
    virtual ~Output() = default;
    virtual void startVoice(const Voice& voice, Ms offsetMs) = 0;
    virtual void stopVoice(const Voice& voice) = 0;
};
struct SoundProduction {
    Clock& clock;
    Output& output;
    Timeline timeline{};
    Recording recording{};
    State state = State::Stopped;
    bool loop = false;
    bool muted[TRACK_COUNT]{};
    Ms lastClockMs = 0;
    std::uint64_t elapsedMs = 0;
    std::uint64_t cycle = 0;
    Ms positionMs = 0;
    Voice voices[MAX_VOICES]{};
    NotificationQueue notifications{};
    SoundProduction(Clock& c, Output& o) : clock(c), output(o) {}
    SoundProduction(const SoundProduction&) = delete;
    SoundProduction& operator=(const SoundProduction&) = delete;
};

// Provided support, not assignments. indexOf is only safe AFTER validTrack.
bool validTrack(Track track);
std::size_t indexOf(Track track);
Ms simulatedSampleDuration(std::uint8_t id);
const char* nameOf(Track track);
const char* nameOf(Result result);
const char* nameOf(Notice notice);
bool enqueueNotice(NotificationQueue& queue, const PlaybackEvent& event);
bool dequeueNotice(NotificationQueue& queue, PlaybackEvent& out);
} // namespace spark
