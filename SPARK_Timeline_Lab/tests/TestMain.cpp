#include "Fakes.h"
#include <functional>
#include <cstring>
#include <limits>
#include <string>
#include <algorithm>

using namespace spark;
using namespace spark::sim;
namespace {
bool traceEnabled = false;
struct Pending : std::runtime_error { using std::runtime_error::runtime_error; };
void check(bool condition, const char* expression, int line) {
    if (!condition) throw std::runtime_error(std::string("line ")+std::to_string(line)+": "+expression);
}
#define CHECK(expression) check((expression), #expression, __LINE__)
void expect(Result got, Result wanted, const char* function) {
    if (got == Result::NotImplemented) throw Pending(function);
    if (got != wanted) throw std::runtime_error(std::string(function)+": expected "+nameOf(wanted)+", got "+nameOf(got));
}
#define EXPECT(call, wanted) expect((call), (wanted), #call)
#define OK(call) EXPECT(call, Result::Ok)
struct Test { const char* group; const char* name; std::function<void()> body; };
std::vector<Test> tests;
void test(const char* group, const char* name, std::function<void()> body) { tests.push_back({group,name,body}); }

// Fixtures prepare the STARTING state directly. They never decide a test result.
// This lets clearTrack be tested before addMotorEvent/startPlayback are written.
Event seed(Rig& r, Track t, Ms start=0, Ms duration=1000, int motor=1) {
    Event e;
    e.id=r.sound.timeline.nextEventId++;
    e.kind=t==Track::Motor ? Kind::MotorNote : t==Track::Percussion ? Kind::Sample : Kind::InstrumentNote;
    e.motorNum=t==Track::Motor ? motor : 0;
    e.frequencyHz=t==Track::Percussion ? 0 : 440;
    e.sampleID=t==Track::Percussion ? 1 : 0;
    e.startMs=start; e.durationMs=duration;
    auto& data=r.sound.timeline.tracks[indexOf(t)];
    if(data.count==EVENTS_PER_TRACK) throw std::runtime_error("bad test fixture");
    data.events[data.count++]=e;
    return e;
}
void playing(Rig& r, bool loop=true, Ms length=4000) {
    r.sound.timeline.lengthMs=length;
    r.sound.state=State::Playing; r.sound.loop=loop;
    r.sound.lastClockMs=r.clock.nowMs();
}
void recording(Rig& r, Track track) {
    playing(r); r.sound.recording.active=true; r.sound.recording.track=track;
}
void active(Rig& r, Track track, const Event& e) {
    for(auto& v:r.sound.voices) if(!v.active) {
        v={true,track,e,r.sound.cycle};
        r.output.startVoice(v,0); r.output.commands.clear(); return;
    }
    throw std::runtime_error("bad active fixture");
}
std::size_t notices(const SoundProduction& s, Notice type) {
    std::size_t result=0;
    for(std::size_t i=0;i<s.notifications.count;++i)
        if(s.notifications.items[(s.notifications.head+i)%NOTIFICATION_CAPACITY].type==type) ++result;
    return result;
}

void registerTests() {
    test("infrastructure","clock advances instantly and wraps at uint32",[]{
        FakeClock c; c.set(std::numeric_limits<Ms>::max()-4); Ms before=c.nowMs(); c.advance(10);
        CHECK(c.nowMs()==5); CHECK(Ms(c.nowMs()-before)==10);
    });
    test("infrastructure","notification FIFO, overflow signal and slot reuse",[]{
        NotificationQueue q; PlaybackEvent e,out;
        for(std::size_t i=0;i<NOTIFICATION_CAPACITY;++i){e.eventId=unsigned(i+1); CHECK(enqueueNotice(q,e));}
        CHECK(!enqueueNotice(q,e)); CHECK(q.dropped==1);
        for(std::size_t i=0;i<NOTIFICATION_CAPACITY;++i){CHECK(dequeueNotice(q,out)); CHECK(out.eventId==i+1);}
        out.eventId=777; CHECK(!dequeueNotice(q,out)); CHECK(out.eventId==777);
        e.eventId=888; CHECK(enqueueNotice(q,e)); CHECK(dequeueNotice(q,out)); CHECK(out.eventId==888);
    });
    test("infrastructure","fake output captures offset and rejects duplicate start",[]{
        Rig r(traceEnabled); Event e=seed(r,Track::Accordion,0,1000); Voice v{true,Track::Accordion,e,0};
        r.clock.set(400); r.output.startVoice(v,400);
        CHECK(r.output.commands.size()==1); CHECK(r.output.commands[0].offsetMs==400);
        bool caught=false; try{r.output.startVoice(v,0);}catch(const std::runtime_error&){caught=true;}
        CHECK(caught); r.output.stopVoice(v); CHECK(r.output.active.empty());
    });

    test("clearTimeline","clears all tracks and preserves configuration",[]{
        Rig r; for(Track t:{Track::Motor,Track::Accordion,Track::Brass,Track::Percussion}) seed(r,t);
        r.sound.timeline.lengthMs=6000; r.sound.timeline.name="Keep this name"; r.sound.muted[1]=true;
        auto next=r.sound.timeline.nextEventId;
        OK(clearTimeline(r.sound));
        for(const auto& t:r.sound.timeline.tracks) CHECK(t.count==0);
        CHECK(r.sound.timeline.lengthMs==6000); CHECK(std::strcmp(r.sound.timeline.name,"Keep this name")==0);
        CHECK(r.sound.timeline.nextEventId==next); CHECK(r.sound.muted[1]); CHECK(r.output.commands.empty());
    });
    test("clearTimeline","empty and repeated clears succeed",[]{Rig r; OK(clearTimeline(r.sound)); OK(clearTimeline(r.sound));});
    test("clearTimeline","playing returns BUSY and preserves events",[]{
        Rig r; auto e=seed(r,Track::Motor); playing(r);
        EXPECT(clearTimeline(r.sound),Result::Busy); CHECK(r.sound.timeline.tracks[0].count==1);
        CHECK(r.sound.timeline.tracks[0].events[0].id==e.id); CHECK(r.sound.state==State::Playing);
    });
    test("clearTimeline","unfinished recording is protected",[]{
        Rig r; seed(r,Track::Brass); r.sound.recording.active=true;
        EXPECT(clearTimeline(r.sound),Result::Busy); CHECK(r.sound.timeline.tracks[2].count==1); CHECK(r.sound.recording.active);
    });
    test("clearTimeline","pending replacement is protected",[]{
        Rig r; seed(r,Track::Percussion); r.sound.recording.pendingCommit=true;
        EXPECT(clearTimeline(r.sound),Result::Busy); CHECK(r.sound.timeline.tracks[3].count==1);
    });

    test("clearTrack","clears one musical part and preserves the others",[]{
        Rig r; for(Track t:{Track::Motor,Track::Accordion,Track::Brass,Track::Percussion}) seed(r,t);
        auto next=r.sound.timeline.nextEventId; OK(clearTrack(r.sound,Track::Brass));
        CHECK(r.sound.timeline.tracks[2].count==0);
        CHECK(r.sound.timeline.tracks[0].count==1); CHECK(r.sound.timeline.tracks[1].count==1); CHECK(r.sound.timeline.tracks[3].count==1);
        CHECK(r.sound.timeline.nextEventId==next); CHECK(r.sound.timeline.lengthMs==DEFAULT_LOOP_MS); CHECK(r.output.commands.empty());
    });
    test("clearTrack","Motor means all motor lanes",[]{
        Rig r; seed(r,Track::Motor,0,100,1); seed(r,Track::Motor,0,100,2); seed(r,Track::Motor,0,100,3);
        OK(clearTrack(r.sound,Track::Motor)); CHECK(r.sound.timeline.tracks[0].count==0);
    });
    test("clearTrack","invalid track is rejected without mutation",[]{
        Rig r; seed(r,Track::Motor); EXPECT(clearTrack(r.sound,static_cast<Track>(99)),Result::InvalidTrack);
        CHECK(r.sound.timeline.tracks[0].count==1);
    });
    test("clearTrack","playing and pending data cannot be cleared",[]{
        Rig r; seed(r,Track::Accordion); playing(r); EXPECT(clearTrack(r.sound,Track::Accordion),Result::Busy);
        CHECK(r.sound.timeline.tracks[1].count==1); r.sound.state=State::Stopped; r.sound.recording.pendingCommit=true;
        EXPECT(clearTrack(r.sound,Track::Accordion),Result::Busy); CHECK(r.sound.timeline.tracks[1].count==1);
    });
    test("clearTrack","repeating a clear is safe",[]{Rig r; OK(clearTrack(r.sound,Track::Motor)); OK(clearTrack(r.sound,Track::Motor));});

    test("setTimelineDuration","changes length while stopped",[]{Rig r; OK(setTimelineDuration(r.sound,12000)); CHECK(r.sound.timeline.lengthMs==12000);});
    test("setTimelineDuration","rejects zero and excessive lengths",[]{
        Rig r; EXPECT(setTimelineDuration(r.sound,0),Result::InvalidArgument); EXPECT(setTimelineDuration(r.sound,MAX_LOOP_MS+1),Result::InvalidArgument);
        CHECK(r.sound.timeline.lengthMs==DEFAULT_LOOP_MS);
    });
    test("setTimelineDuration","does not truncate existing note or sample",[]{
        Rig r; seed(r,Track::Percussion,900,300); EXPECT(setTimelineDuration(r.sound,1000),Result::InvalidArgument);
        CHECK(r.sound.timeline.lengthMs==DEFAULT_LOOP_MS); OK(setTimelineDuration(r.sound,1200));
    });
    test("setTimelineDuration","playing is BUSY",[]{Rig r; playing(r); EXPECT(setTimelineDuration(r.sound,8000),Result::Busy); CHECK(r.sound.timeline.lengthMs==4000);});

    test("addSampleEvent","stores percussion data and allocates an ID",[]{
        Rig r; OK(addSampleEvent(r.sound,2,1000)); auto& t=r.sound.timeline.tracks[3];
        CHECK(t.count==1); CHECK(t.events[0].kind==Kind::Sample); CHECK(t.events[0].sampleID==2);
        CHECK(t.events[0].startMs==1000); CHECK(t.events[0].durationMs==200); CHECK(t.events[0].id==1);
        CHECK(r.sound.timeline.nextEventId==2); CHECK(t.events[0].frequencyHz==0); CHECK(t.events[0].motorNum==0); CHECK(r.output.commands.empty());
    });
    test("addSampleEvent","rejects unknown samples and boundary overflow",[]{
        Rig r; EXPECT(addSampleEvent(r.sound,0,0),Result::InvalidArgument); EXPECT(addSampleEvent(r.sound,4,0),Result::InvalidArgument);
        EXPECT(addSampleEvent(r.sound,1,DEFAULT_LOOP_MS-299),Result::InvalidArgument);
        EXPECT(addSampleEvent(r.sound,1,std::numeric_limits<Ms>::max()),Result::InvalidArgument);
        CHECK(r.sound.timeline.tracks[3].count==0); CHECK(r.sound.timeline.nextEventId==1);
        OK(addSampleEvent(r.sound,1,DEFAULT_LOOP_MS-300));
    });
    test("addSampleEvent","full buffer does not overwrite or consume ID",[]{
        Rig r; for(std::size_t i=0;i<EVENTS_PER_TRACK;++i) seed(r,Track::Percussion,0,300);
        auto id=r.sound.timeline.nextEventId; auto last=r.sound.timeline.tracks[3].events[EVENTS_PER_TRACK-1].id;
        EXPECT(addSampleEvent(r.sound,1,0),Result::Full); CHECK(r.sound.timeline.nextEventId==id);
        CHECK(r.sound.timeline.tracks[3].events[EVENTS_PER_TRACK-1].id==last);
    });
    test("addSampleEvent","recording appends to take while old track survives",[]{
        Rig r; seed(r,Track::Percussion,0,300); recording(r,Track::Percussion);
        OK(addSampleEvent(r.sound,3,700)); CHECK(r.sound.recording.take.count==1);
        CHECK(r.sound.recording.take.events[0].sampleID==3); CHECK(r.sound.timeline.tracks[3].count==1);
    });
    test("addSampleEvent","wrong recording track and unarmed playback are rejected",[]{
        Rig r; recording(r,Track::Accordion); EXPECT(addSampleEvent(r.sound,1,0),Result::WrongTrack);
        r.sound.recording.active=false; EXPECT(addSampleEvent(r.sound,1,0),Result::Busy);
        CHECK(r.sound.timeline.tracks[3].count==0); CHECK(r.sound.recording.take.count==0);
    });
    test("addSampleEvent","overlapping percussion stays as separate voices",[]{
        Rig r; OK(addSampleEvent(r.sound,1,0)); OK(addSampleEvent(r.sound,2,0)); CHECK(r.sound.timeline.tracks[3].count==2);
        CHECK(r.sound.timeline.tracks[3].events[0].id!=r.sound.timeline.tracks[3].events[1].id);
    });
    test("addSampleEvent","pending take is immutable and ID exhaustion is explicit",[]{
        Rig r; r.sound.recording.pendingCommit=true; EXPECT(addSampleEvent(r.sound,1,0),Result::Busy);
        r.sound.recording.pendingCommit=false; r.sound.timeline.nextEventId=std::numeric_limits<std::uint32_t>::max();
        EXPECT(addSampleEvent(r.sound,1,0),Result::IdExhausted); CHECK(r.sound.timeline.tracks[3].count==0);
    });

    test("addMotorEvent","valid note uses Motor track",[]{
        Rig r; OK(addMotorEvent(r.sound,2,440,500,1000)); const auto& t=r.sound.timeline.tracks[0];
        CHECK(t.count==1); CHECK(t.events[0].motorNum==2); CHECK(t.events[0].frequencyHz==440);
        CHECK(t.events[0].startMs==500); CHECK(t.events[0].durationMs==1000); CHECK(t.events[0].kind==Kind::MotorNote);
    });
    test("addMotorEvent","rejects motor, frequency and duration errors atomically",[]{
        Rig r; EXPECT(addMotorEvent(r.sound,0,440,0,100),Result::InvalidArgument);
        EXPECT(addMotorEvent(r.sound,MOTOR_COUNT+1,440,0,100),Result::InvalidArgument);
        EXPECT(addMotorEvent(r.sound,1,0,0,100),Result::InvalidArgument);
        EXPECT(addMotorEvent(r.sound,1,std::numeric_limits<double>::quiet_NaN(),0,100),Result::InvalidArgument);
        EXPECT(addMotorEvent(r.sound,1,std::numeric_limits<double>::infinity(),0,100),Result::InvalidArgument);
        EXPECT(addMotorEvent(r.sound,1,440,0,0),Result::InvalidArgument);
        EXPECT(addMotorEvent(r.sound,1,440,1,std::numeric_limits<Ms>::max()),Result::InvalidArgument);
        CHECK(r.sound.timeline.tracks[0].count==0); CHECK(r.sound.timeline.nextEventId==1);
    });
    test("addMotorEvent","overlap is per physical motor and endpoints may touch",[]{
        Rig r; seed(r,Track::Motor,100,200,1);
        EXPECT(addMotorEvent(r.sound,1,330,200,100),Result::Overlap); CHECK(r.sound.timeline.tracks[0].count==1);
        OK(addMotorEvent(r.sound,1,330,300,100)); OK(addMotorEvent(r.sound,2,330,100,200)); CHECK(r.sound.timeline.tracks[0].count==3);
    });
    test("addMotorEvent","capacity and end boundary are checked",[]{
        Rig r; OK(addMotorEvent(r.sound,1,440,DEFAULT_LOOP_MS-100,100));
        EXPECT(addMotorEvent(r.sound,2,440,DEFAULT_LOOP_MS-100,101),Result::InvalidArgument);
        for(std::size_t i=1;i<EVENTS_PER_TRACK;++i) seed(r,Track::Motor,Ms(i*10),1,1);
        EXPECT(addMotorEvent(r.sound,2,440,0,1),Result::Full); CHECK(r.sound.timeline.tracks[0].count==EVENTS_PER_TRACK);
    });
    test("addMotorEvent","new take is separate from old overlapping motor notes",[]{
        Rig r; seed(r,Track::Motor,0,1000,1); recording(r,Track::Motor);
        OK(addMotorEvent(r.sound,1,330,0,1000)); CHECK(r.sound.recording.take.count==1);
        CHECK(r.sound.timeline.tracks[0].events[0].frequencyHz==440);
    });

    test("addInstrumentEvent","Accordion and Brass support overlapping pitched voices",[]{
        Rig r; OK(addInstrumentEvent(r.sound,Track::Accordion,440,0,1000)); OK(addInstrumentEvent(r.sound,Track::Accordion,660,0,1000));
        OK(addInstrumentEvent(r.sound,Track::Brass,220,0,1000)); CHECK(r.sound.timeline.tracks[1].count==2);
        CHECK(r.sound.timeline.tracks[2].count==1); CHECK(r.sound.timeline.tracks[1].events[0].kind==Kind::InstrumentNote);
    });
    test("addInstrumentEvent","invalid instrument/frequency rejected",[]{
        Rig r; EXPECT(addInstrumentEvent(r.sound,Track::Motor,440,0,100),Result::InvalidTrack);
        EXPECT(addInstrumentEvent(r.sound,Track::Percussion,440,0,100),Result::InvalidTrack);
        EXPECT(addInstrumentEvent(r.sound,Track::Brass,-1,0,100),Result::InvalidArgument);
        EXPECT(addInstrumentEvent(r.sound,Track::Brass,440,0,0),Result::InvalidArgument); CHECK(r.sound.timeline.nextEventId==1);
    });
    test("addInstrumentEvent","stages only the armed instrument",[]{
        Rig r; recording(r,Track::Brass); OK(addInstrumentEvent(r.sound,Track::Brass,220,500,1000));
        EXPECT(addInstrumentEvent(r.sound,Track::Accordion,220,500,1000),Result::WrongTrack);
        CHECK(r.sound.recording.take.count==1); CHECK(r.sound.timeline.tracks[2].count==0);
    });

    test("beginRecording","requires playing and looping",[]{
        Rig r; EXPECT(beginRecording(r.sound,Track::Motor),Result::NotPlaying);
        playing(r,false); EXPECT(beginRecording(r.sound,Track::Motor),Result::NotLooping); CHECK(!r.sound.recording.active);
    });
    test("beginRecording","arms empty take without touching existing music or clock",[]{
        Rig r; seed(r,Track::Accordion); playing(r); r.sound.elapsedMs=500; r.sound.positionMs=500;
        OK(beginRecording(r.sound,Track::Accordion)); CHECK(r.sound.recording.active);
        CHECK(r.sound.recording.track==Track::Accordion); CHECK(r.sound.recording.take.count==0);
        CHECK(r.sound.timeline.tracks[1].count==1); CHECK(r.sound.positionMs==500); CHECK(r.output.commands.empty());
    });
    test("beginRecording","one take at a time, including pending takes",[]{
        Rig r; recording(r,Track::Brass); EXPECT(beginRecording(r.sound,Track::Motor),Result::Busy);
        CHECK(r.sound.recording.track==Track::Brass); r.sound.recording.active=false; r.sound.recording.pendingCommit=true;
        EXPECT(beginRecording(r.sound,Track::Motor),Result::Busy);
    });
    test("beginRecording","invalid track rejected",[]{Rig r; playing(r); EXPECT(beginRecording(r.sound,static_cast<Track>(4)),Result::InvalidTrack);});
    test("commitRecording","queues replacement without exposing partial take",[]{
        Rig r; auto old=seed(r,Track::Brass); recording(r,Track::Brass);
        r.sound.recording.take.events[0]=old; r.sound.recording.take.events[0].id=99; r.sound.recording.take.count=1;
        OK(commitRecording(r.sound)); CHECK(!r.sound.recording.active); CHECK(r.sound.recording.pendingCommit);
        CHECK(r.sound.timeline.tracks[2].events[0].id==old.id); CHECK(r.sound.recording.take.events[0].id==99);
    });
    test("commitRecording","no take rejected; empty take can intentionally replace a track",[]{
        Rig r; playing(r); EXPECT(commitRecording(r.sound),Result::NotRecording);
        r.sound.recording.active=true; OK(commitRecording(r.sound)); CHECK(r.sound.recording.pendingCommit);
    });
    test("cancelRecording","discards active or pending take, preserves committed music",[]{
        Rig r; seed(r,Track::Motor); recording(r,Track::Motor); r.sound.recording.take.count=1;
        OK(cancelRecording(r.sound)); CHECK(!r.sound.recording.active); CHECK(!r.sound.recording.pendingCommit); CHECK(r.sound.recording.take.count==0);
        CHECK(r.sound.timeline.tracks[0].count==1); CHECK(r.sound.state==State::Playing);
        r.sound.recording.pendingCommit=true; OK(cancelRecording(r.sound)); CHECK(!r.sound.recording.pendingCommit); OK(cancelRecording(r.sound));
    });

    test("startPlayback","fresh clock and one start notice; mute settings preserved",[]{
        Rig r; r.clock.set(1234); r.sound.muted[2]=true; r.sound.elapsedMs=999; r.sound.positionMs=999;
        OK(startPlayback(r.sound,true)); CHECK(r.sound.state==State::Playing); CHECK(r.sound.loop);
        CHECK(r.sound.lastClockMs==1234); CHECK(r.sound.elapsedMs==0); CHECK(r.sound.positionMs==0); CHECK(r.sound.cycle==0);
        CHECK(r.sound.muted[2]); CHECK(notices(r.sound,Notice::PlaybackStarted)==1); CHECK(r.output.commands.empty());
    });
    test("startPlayback","repeated call cannot restart the shared clock",[]{
        Rig r; playing(r); r.sound.positionMs=500; r.sound.elapsedMs=500; r.sound.lastClockMs=500;
        EXPECT(startPlayback(r.sound,false),Result::Busy); CHECK(r.sound.positionMs==500); CHECK(r.sound.lastClockMs==500); CHECK(r.sound.loop);
    });
    test("startPlayback","validates duration and accepts an empty loop",[]{
        Rig r; r.sound.timeline.lengthMs=0; EXPECT(startPlayback(r.sound,true),Result::InvalidArgument); CHECK(r.sound.state==State::Stopped);
        r.sound.timeline.lengthMs=4000; OK(startPlayback(r.sound,false)); CHECK(!r.sound.loop);
    });
    test("stopPlayback","stops all voices, discards take and retains saved music",[]{
        Rig r(traceEnabled); auto a=seed(r,Track::Motor); auto b=seed(r,Track::Accordion); playing(r);
        active(r,Track::Motor,a); active(r,Track::Accordion,b); r.sound.recording.pendingCommit=true; r.sound.recording.take.count=1;
        r.sound.muted[2]=true; r.clock.set(500); OK(stopPlayback(r.sound));
        CHECK(r.output.active.empty()); CHECK(r.sound.state==State::Stopped); CHECK(r.sound.positionMs==0); CHECK(r.sound.elapsedMs==0);
        CHECK(!r.sound.recording.active); CHECK(!r.sound.recording.pendingCommit); CHECK(r.sound.recording.take.count==0);
        CHECK(r.sound.timeline.tracks[0].count==1); CHECK(r.sound.muted[2]); CHECK(notices(r.sound,Notice::PlaybackStopped)==1);
        for(const auto& v:r.sound.voices) CHECK(!v.active);
    });
    test("stopPlayback","already stopped is harmless",[]{Rig r; OK(stopPlayback(r.sound)); CHECK(r.output.commands.empty()); CHECK(r.sound.notifications.count==0);});
    test("setTrackMuted","changes only one musical track, no clock reset",[]{
        Rig r; playing(r); r.sound.positionMs=500; r.sound.elapsedMs=500;
        OK(setTrackMuted(r.sound,Track::Accordion,true)); CHECK(r.sound.muted[1]); CHECK(!r.sound.muted[0]); CHECK(!r.sound.muted[2]); CHECK(!r.sound.muted[3]);
        CHECK(r.sound.positionMs==500); CHECK(r.sound.elapsedMs==500); CHECK(notices(r.sound,Notice::MuteChanged)==1);
        OK(setTrackMuted(r.sound,Track::Accordion,true)); CHECK(notices(r.sound,Notice::MuteChanged)==1);
        OK(setTrackMuted(r.sound,Track::Accordion,false)); CHECK(!r.sound.muted[1]);
    });
    test("setTrackMuted","invalid track cannot alter mute flags",[]{Rig r; EXPECT(setTrackMuted(r.sound,static_cast<Track>(99),true),Result::InvalidTrack); for(bool m:r.sound.muted) CHECK(!m);});
    test("getPlaybackStatus","returns snapshot without consuming or changing state",[]{
        Rig r; playing(r); r.sound.positionMs=500; r.sound.elapsedMs=4500; r.sound.cycle=1; r.sound.muted[2]=true; r.sound.recording.active=true;
        r.sound.notifications.dropped=3; PlaybackStatus status;
        OK(getPlaybackStatus(r.sound,status)); CHECK(status.state==State::Playing); CHECK(status.positionMs==500); CHECK(status.cycle==1);
        CHECK(status.lengthMs==4000); CHECK(status.muted[2]); CHECK(status.recording); CHECK(status.droppedNotifications==3);
        CHECK(r.sound.elapsedMs==4500); CHECK(r.sound.notifications.dropped==3);
    });
    test("readPlaybackEvent","FIFO and EMPTY leave output unchanged",[]{
        Rig r; PlaybackEvent a,b,out; a.eventId=10; b.eventId=20; enqueueNotice(r.sound.notifications,a); enqueueNotice(r.sound.notifications,b);
        OK(readPlaybackEvent(r.sound,out)); CHECK(out.eventId==10); OK(readPlaybackEvent(r.sound,out)); CHECK(out.eventId==20);
        EXPECT(readPlaybackEvent(r.sound,out),Result::Empty); CHECK(out.eventId==20); CHECK(r.sound.notifications.count==0);
    });

    test("updateSoundProduction","starts due notes once and stops at exact endpoint",[]{
        Rig r(traceEnabled); seed(r,Track::Motor,100,200); playing(r);
        r.clock.set(99); OK(updateSoundProduction(r.sound)); CHECK(r.output.commands.empty());
        r.clock.set(100); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.size()==1); CHECK(r.output.commands.back().offsetMs==0);
        OK(updateSoundProduction(r.sound)); CHECK(r.output.commands.size()==1);
        r.clock.set(300); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.empty()); CHECK(r.output.commands.size()==2);
        CHECK(notices(r.sound,Notice::VoiceStarted)==1); CHECK(notices(r.sound,Notice::VoiceStopped)==1);
    });
    test("updateSoundProduction","stops before starting the next note on same motor",[]{
        Rig r(traceEnabled); seed(r,Track::Motor,0,500); seed(r,Track::Motor,500,500); playing(r);
        OK(updateSoundProduction(r.sound)); r.clock.set(500); OK(updateSoundProduction(r.sound));
        CHECK(r.output.commands.size()==3); CHECK(!r.output.commands[1].start); CHECK(r.output.commands[2].start);
        CHECK(r.output.commands[2].voice.event.id!=r.output.commands[0].voice.event.id);
    });
    test("updateSoundProduction","four musical parts play simultaneously",[]{
        Rig r(traceEnabled); for(Track t:{Track::Motor,Track::Accordion,Track::Brass,Track::Percussion}) seed(r,t,0,1000); playing(r);
        OK(updateSoundProduction(r.sound)); CHECK(r.output.active.size()==4);
    });
    test("updateSoundProduction","unmute restores current note at elapsed offset",[]{
        Rig r(traceEnabled); seed(r,Track::Accordion,0,1000); seed(r,Track::Brass,0,1000); playing(r);
        OK(updateSoundProduction(r.sound)); r.sound.muted[1]=true; r.clock.set(200); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.size()==1);
        r.sound.muted[1]=false; r.clock.set(600); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.size()==2);
        const auto& last=r.output.commands.back(); CHECK(last.start); CHECK(last.voice.track==Track::Accordion); CHECK(last.offsetMs==600);
        CHECK(r.sound.positionMs==600); r.clock.set(1000); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.empty());
    });
    test("updateSoundProduction","sample tail resumes at offset; expired hits do not replay",[]{
        Rig r(traceEnabled); seed(r,Track::Percussion,0,300); playing(r); r.sound.muted[3]=true;
        r.clock.set(100); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.empty());
        r.sound.muted[3]=false; r.clock.set(150); OK(updateSoundProduction(r.sound)); CHECK(r.output.commands.back().offsetMs==150);
        r.clock.set(300); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.empty());
        r.sound.muted[3]=true; r.clock.set(350); OK(updateSoundProduction(r.sound)); r.sound.muted[3]=false; r.clock.set(500); OK(updateSoundProduction(r.sound));
        CHECK(r.output.commands.size()==2);
    });
    test("updateSoundProduction","muting Motor stops every motor lane only",[]{
        Rig r(traceEnabled); seed(r,Track::Motor,0,1000,1); seed(r,Track::Motor,0,1000,2); seed(r,Track::Brass,0,1000); playing(r);
        OK(updateSoundProduction(r.sound)); r.sound.muted[0]=true; r.clock.set(100); OK(updateSoundProduction(r.sound));
        CHECK(r.output.active.size()==1); CHECK(r.output.active[0].track==Track::Brass);
    });
    test("updateSoundProduction","loop boundary stops old cycle and starts new cycle",[]{
        Rig r(traceEnabled); seed(r,Track::Motor,0,4000); playing(r); OK(updateSoundProduction(r.sound));
        r.clock.set(4000); OK(updateSoundProduction(r.sound)); CHECK(r.sound.cycle==1); CHECK(r.sound.positionMs==0);
        CHECK(r.output.commands.size()==3); CHECK(!r.output.commands[1].start); CHECK(r.output.commands[2].voice.cycle==1);
        CHECK(notices(r.sound,Notice::LoopRestarted)==1);
    });
    test("updateSoundProduction","one-shot keeps trailing silence and finishes at declared length",[]{
        Rig r(traceEnabled); seed(r,Track::Motor,0,100); playing(r,false,4000); OK(updateSoundProduction(r.sound));
        r.clock.set(1000); OK(updateSoundProduction(r.sound)); CHECK(r.sound.state==State::Playing); CHECK(r.output.active.empty());
        r.clock.set(4000); OK(updateSoundProduction(r.sound)); CHECK(r.sound.state==State::Finished); CHECK(r.sound.positionMs==4000);
        CHECK(notices(r.sound,Notice::PlaybackFinished)==1); OK(updateSoundProduction(r.sound)); CHECK(notices(r.sound,Notice::PlaybackFinished)==1);
    });
    test("updateSoundProduction","recording cannot leak uncommitted take into playback",[]{
        Rig r(traceEnabled); auto old=seed(r,Track::Brass,0,2000); recording(r,Track::Brass);
        Event fresh=old; fresh.id=99; fresh.frequencyHz=330; r.sound.recording.take.events[0]=fresh; r.sound.recording.take.count=1;
        r.clock.set(500); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.size()==1); CHECK(r.output.active[0].event.id==old.id);
    });
    test("updateSoundProduction","pending take replaces only target at next loop boundary",[]{
        Rig r(traceEnabled); auto old=seed(r,Track::Accordion,0,4000); seed(r,Track::Brass,0,4000); playing(r);
        Event fresh=old; fresh.id=99; fresh.frequencyHz=330; r.sound.recording.take.events[0]=fresh; r.sound.recording.take.count=1;
        r.sound.recording.track=Track::Accordion; r.sound.recording.pendingCommit=true;
        r.clock.set(3999); OK(updateSoundProduction(r.sound)); CHECK(r.sound.timeline.tracks[1].events[0].id==old.id);
        r.clock.set(4000); OK(updateSoundProduction(r.sound)); CHECK(r.sound.timeline.tracks[1].events[0].id==99);
        CHECK(r.sound.timeline.tracks[2].count==1); CHECK(!r.sound.recording.pendingCommit); CHECK(r.sound.recording.take.count==0);
        CHECK(notices(r.sound,Notice::TrackCommitted)==1); CHECK(r.output.active.size()==2);
    });
    test("updateSoundProduction","skipped cycles commit once and resume only current voices",[]{
        Rig r(traceEnabled); auto old=seed(r,Track::Brass,0,2000); playing(r);
        r.sound.recording.track=Track::Brass; r.sound.recording.pendingCommit=true;
        auto fresh=old; fresh.id=99; r.sound.recording.take.events[0]=fresh; r.sound.recording.take.count=1;
        r.clock.set(8500); OK(updateSoundProduction(r.sound)); CHECK(r.sound.cycle==2); CHECK(r.sound.positionMs==500);
        CHECK(r.output.commands.size()==1); CHECK(r.output.commands.back().voice.event.id==99); CHECK(r.output.commands.back().offsetMs==500);
        CHECK(notices(r.sound,Notice::TrackCommitted)==1); CHECK(notices(r.sound,Notice::LoopRestarted)==1);
    });
    test("updateSoundProduction","unsigned clock rollover advances correctly",[]{
        Rig r(traceEnabled); r.clock.set(std::numeric_limits<Ms>::max()-49); playing(r); seed(r,Track::Motor,100,200);
        r.clock.advance(100); OK(updateSoundProduction(r.sound)); CHECK(r.sound.positionMs==100); CHECK(r.output.active.size()==1);
    });
    test("updateSoundProduction","missed whole notes stay silent, active notes seek forward",[]{
        Rig r(traceEnabled); seed(r,Track::Accordion,0,100); seed(r,Track::Brass,0,1000); playing(r);
        r.clock.set(500); OK(updateSoundProduction(r.sound)); CHECK(r.output.commands.size()==1);
        CHECK(r.output.commands[0].voice.track==Track::Brass); CHECK(r.output.commands[0].offsetMs==500);
    });
    test("updateSoundProduction","stopped update never issues output",[]{Rig r; seed(r,Track::Motor); r.clock.set(100); OK(updateSoundProduction(r.sound)); CHECK(r.output.commands.empty());});

    test("integration","record new accordion while motor plays, commit then unmute in sync",[]{
        Rig r(traceEnabled); OK(setTimelineDuration(r.sound,4000)); OK(addMotorEvent(r.sound,1,440,0,4000));
        OK(startPlayback(r.sound,true)); OK(updateSoundProduction(r.sound)); OK(beginRecording(r.sound,Track::Accordion));
        r.clock.set(500); OK(updateSoundProduction(r.sound)); OK(addInstrumentEvent(r.sound,Track::Accordion,330,0,2000));
        CHECK(r.output.active.size()==1); OK(commitRecording(r.sound)); r.clock.set(4000); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.size()==2);
        OK(setTrackMuted(r.sound,Track::Accordion,true)); OK(updateSoundProduction(r.sound)); CHECK(r.output.active.size()==1);
        r.clock.set(4600); OK(setTrackMuted(r.sound,Track::Accordion,false)); OK(updateSoundProduction(r.sound));
        CHECK(r.output.commands.back().offsetMs==600); CHECK(r.output.active.size()==2);
        OK(stopPlayback(r.sound)); CHECK(r.output.active.empty());
    });
}
void demo() {
    std::cout << "WORKED FUNCTION DEMO: real clearTimeline()\n";
    Rig r; seed(r,Track::Motor); seed(r,Track::Accordion); seed(r,Track::Percussion);
    std::cout << "Before: MOTOR=1 ACCORDION=1 BRASS=0 PERCUSSION=1\n";
    auto result=clearTimeline(r.sound);
    std::cout << "clearTimeline -> " << nameOf(result) << "\nAfter: ";
    for(std::size_t i=0;i<TRACK_COUNT;++i) std::cout << nameOf(static_cast<Track>(i)) << '=' << r.sound.timeline.tracks[i].count << ' ';
    std::cout << "\nLength retained: " << r.sound.timeline.lengthMs << " ms\n\n";
    std::cout << "OUTPUT-ADAPTER DEMO ONLY (manual commands, NOT scheduler verification):\n";
    r.output.trace=true; auto e=seed(r,Track::Accordion,0,1000); Voice v{true,Track::Accordion,e,0};
    r.clock.set(600); r.output.startVoice(v,600); r.clock.set(1000); r.output.stopVoice(v);
    std::cout << "No real time elapsed, no audio played. Run --all for honest PASS/FAIL/INCOMPLETE results.\n";
}
} // namespace
int main(int argc,char** argv) {
    registerTests(); std::string group; bool list=false, runDemo=false, forceFailure=false;
    for(int i=1;i<argc;++i) {
        std::string a=argv[i];
        if(a=="--trace") traceEnabled=true;
        else if(a=="--demo") runDemo=true;
        else if(a=="--list") list=true;
        else if(a=="--all") {}
        else if(a=="--group" && i+1<argc) group=argv[++i];
        else if(a=="--self-check-failure") forceFailure=true;
        else {std::cerr<<"Usage: spark_tests [--all | --group NAME | --list | --demo] [--trace]\n"; return 64;}
    }
    if(runDemo) {demo(); return 0;}
    if(forceFailure) {std::cerr<<"[FAIL] Intentional harness check: failure exit code must be 1.\n"; return 1;}
    int passed=0,failed=0,pending=0,selected=0;
    for(const auto& t:tests) {
        if(!group.empty() && group!=t.group) continue;
        ++selected;
        if(list){std::cout<<t.group<<" :: "<<t.name<<'\n'; continue;}
        try {t.body(); ++passed; std::cout<<"[PASS] ";}
        catch(const Pending& e){++pending; std::cout<<"[INCOMPLETE: "<<e.what()<<"] ";}
        catch(const std::exception& e){++failed; std::cout<<"[FAIL: "<<e.what()<<"] ";}
        std::cout<<t.group<<" :: "<<t.name<<'\n';
    }
    if(selected==0){std::cerr<<"Unknown/empty group. Use --list.\n"; return 64;}
    if(list) return 0;
    std::cout<<"\nSUMMARY: "<<passed<<" PASS, "<<failed<<" FAIL, "<<pending<<" INCOMPLETE ("<<selected<<" tests)\n";
    if(pending) std::cout<<"INCOMPLETE means a required function still returns NotImplemented. It is not a pass.\n";
    return failed?1:pending?2:0;
}
