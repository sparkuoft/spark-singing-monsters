#pragma once
#include "Functions.h"
#include <vector>
#include <sstream>
#include <iostream>
#include <stdexcept>

namespace spark::sim {
struct FakeClock : Clock {
    Ms value = 0;
    Ms nowMs() const override { return value; }
    void set(Ms v) { value = v; }
    void advance(Ms d) { value += d; } // Defined unsigned wrap, like millis().
};
struct Command {
    bool start;
    Voice voice;
    Ms offsetMs;
    Ms wallMs;
};
struct FakeOutput : Output {
    FakeClock& clock;
    bool trace = false;
    std::vector<Command> commands; // Host-only; this is not the MCU data model.
    std::vector<Voice> active;
    explicit FakeOutput(FakeClock& c) : clock(c) {}
    static bool sameVoice(const Voice& a, const Voice& b) {
        return a.track == b.track && a.event.id == b.event.id && a.cycle == b.cycle;
    }
    void startVoice(const Voice& v, Ms offset) override {
        if (!v.active || offset >= v.event.durationMs)
            throw std::runtime_error("invalid voice/offset sent to fake output");
        for (const auto& a : active) if (sameVoice(a,v))
            throw std::runtime_error("duplicate START for an already-active voice");
        active.push_back(v);
        commands.push_back({true,v,offset,clock.nowMs()});
        print(commands.back());
    }
    void stopVoice(const Voice& v) override {
        auto it = active.begin();
        for (; it != active.end(); ++it) if (sameVoice(*it,v)) break;
        if (it == active.end()) throw std::runtime_error("STOP for a voice that is not active");
        active.erase(it);
        commands.push_back({false,v,0,clock.nowMs()});
        print(commands.back());
    }
    void print(const Command& c) const {
        if (!trace) return;
        std::cout << "  [wall=" << c.wallMs << " ms] " << (c.start ? "START " : "STOP  ")
                  << nameOf(c.voice.track) << " event=" << c.voice.event.id
                  << " cycle=" << c.voice.cycle;
        if (c.voice.event.kind == Kind::MotorNote)
            std::cout << " motor=" << c.voice.event.motorNum;
        if (c.voice.event.kind == Kind::Sample)
            std::cout << " sample=" << unsigned(c.voice.event.sampleID);
        else
            std::cout << " pitch=" << c.voice.event.frequencyHz << " Hz";
        if (c.start) std::cout << " offset=" << c.offsetMs << " ms"
                             << " remaining=" << c.voice.event.durationMs-c.offsetMs << " ms";
        std::cout << '\n';
    }
};
struct Rig {
    FakeClock clock;
    FakeOutput output;
    SoundProduction sound;
    explicit Rig(bool trace=false) : output(clock), sound(clock,output) { output.trace=trace; }
};
} // namespace spark::sim
