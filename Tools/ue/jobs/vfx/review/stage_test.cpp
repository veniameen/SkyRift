// clang++ -std=c++20 -O2 -I Source/SkyRift/Private -I Tools Tools/ue/jobs/vfx/review/stage_test.cpp -o Saved/stage_test
// Checks Stage outputs with the fallback rig. Unreal sockets, Niagara playback,
// shaders and temporal history still require a real -RiftReplay capture.
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <set>
#include "Playthrough.h"
#include "SkyStage.h"

namespace {
using namespace rift;
constexpr float Aspect = 16.f / 9.f;
constexpr int First = -120, Last = 1020;
constexpr struct { const char* name; Mesh Stage::* data; } Layers[] = {
    {"silk", &Stage::silk}, {"mantle", &Stage::mantle},
    {"lens", &Stage::airLens}, {"debris", &Stage::debris},
    {"sparks", &Stage::fx}, {"mist", &Stage::riverMist}
};

struct Peak {
    size_t count = 0;
    int frame = First;
    void add(size_t n, int index) {
        if (n > count) { count = n; frame = index; }
    }
};

struct Sample {
    bool loss;
    int frame;
    void require(bool ok, const char* check, const char* field = "", size_t index = 0) const {
        if (ok) return;
        std::fprintf(stderr, "%s f=%d FAILED %s %s [%zu]\n",
            loss ? "loss" : "win", frame, check, field, index);
        std::exit(1);
    }
};

bool valid(V v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
bool valid(const Vert& v) {
    return valid(v.p) && valid(v.n) && valid(v.c) && std::isfinite(v.metal)
        && std::isfinite(v.rough) && std::isfinite(v.glow) && std::isfinite(v.opacity);
}

// No epsilon and no struct padding in the comparison.
bool same(float a, float b) {
    return std::bit_cast<uint32_t>(a) == std::bit_cast<uint32_t>(b);
}
bool same(V a, V b) {
    return same(a.x,b.x) && same(a.y,b.y) && same(a.z,b.z);
}
bool same(const Vert& a, const Vert& b) {
    return same(a.p,b.p) && same(a.n,b.n) && same(a.c,b.c) && same(a.metal,b.metal)
        && same(a.rough,b.rough) && same(a.glow,b.glow) && same(a.opacity,b.opacity);
}
void compare(Sample s, const Stage& reference, const Stage& actual, const char* why) {
    s.require(same(reference.t,actual.t), why, "stage time");
    for (const auto& layer : Layers) {
        const auto& a = reference.*layer.data;
        const auto& b = actual.*layer.data;
        s.require(a.v.size() == b.v.size() && a.i == b.i, why, layer.name);
        for (size_t j=0; j<a.v.size(); ++j)
            s.require(same(a.v[j],b.v[j]), why, layer.name, j);
    }
    s.require(reference.emitters.size() == actual.emitters.size(), why, "emitter count");
    for (size_t j=0; j<reference.emitters.size(); ++j) {
        const auto& a = reference.emitters[j];
        const auto& b = actual.emitters[j];
        s.require(a.kind == b.kind && same(a.p,b.p) && same(a.age,b.age), why, "emitter", j);
    }
}

void advance(Duel& d, Playthrough& pilot, int f, bool loss) {
    float dx=0,dy=0;
    const unsigned keys = pilot.action(d,f,30,loss,dx,dy);
    d.look(dx,dy);
    d.step(1.f/30,keys);
    d.prev = keys;
}

// SeekMotion does not build intermediate Stage geometry. A fresh stage must
// agree with the one that has rendered every preceding pilot frame.
void seek(Sample s, const Duel& d, const Stage& ref) {
    Duel cold;
    Playthrough pilot;
    for (int f=First; f<=s.frame; ++f) advance(cold,pilot,f,s.loss);
    s.require(cold.cues == d.cues && cold.state == d.state && cold.ai == d.ai
        && same(cold.t,d.t) && same(cold.clock,d.clock), "seek simulation");
    Stage fresh;
    fresh.build(cold,Aspect);
    compare(s,ref,fresh,"seek");
    fresh.build(cold,Aspect);
    compare(s,ref,fresh,"repeat same pose");
}

void checkPause(Sample s, Duel d, const Stage& ref) {
    // Fork the simulation so the acceptance pilot never receives Pause.
    Duel control = d;
    Stage held;
    d.step(1.f/30,Pause);
    s.require(d.paused, "pause input");
    held.build(d,Aspect);
    compare(s,ref,held,"pause entry");
    for (int i=0; i<10; ++i) d.step(.1,0);
    s.require(same(d.clock,control.clock) && same(d.t,control.t), "pause clock");
    held.build(d,Aspect);
    compare(s,ref,held,"pause hold");
    d.step(1.f/30,Pause);
    control.step(1.f/30,0);
    s.require(!d.paused && same(d.t,control.t), "resume clock");
    Stage uninterrupted;
    uninterrupted.build(control,Aspect);
    held.build(d,Aspect);
    compare(s,uninterrupted,held,"resume");
}

void contactChecks() {
    Duel d;
    Playthrough pilot;
    for (int f=First; f<=114; ++f) advance(d,pilot,f,false);
    Stage view;
    view.build(d,Aspect);
    d.bursts.clear();
    d.elapsed=0;
    const V centre=d.enemy+Y*1.23f;
    const V dir=unit(flat(d.enemy-d.player));
    const Sample s{false,114};
    Stage missed;
    missed.u=view.u;
    missed.t=d.t;
    d.bursts.push_back({centre,dir,d.t-.09f,FX::WaveCast});
    missed.impacts(d);
    s.require(!missed.fx.v.empty() && missed.debris.v.empty() &&
        missed.airLens.v.empty() && missed.emitters.empty(),"miss leaves only wind");
    d.bursts.clear();
    d.lotus=centre;
    const float gain=view.lotusPriority(d);
    d.bursts.push_back({centre,dir,d.t-.11f,FX::Arc});
    s.require(view.lotusPriority(d)<gain,"overlap dims petals");
    d.lotus=centre+X*4.f;
    s.require(same(view.lotusPriority(d),gain),"distant bloom is unaffected");
    Stage contact;
    contact.u=view.u;
    contact.t=d.t;
    contact.impacts(d);
    s.require(!contact.debris.v.empty() && !contact.airLens.v.empty()
        && !contact.silk.v.empty() && !contact.riverMist.v.empty(),"hit opens fracture");
    d.lotus=centre;
    d.t+=.38f;
    s.require(same(view.lotusPriority(d),gain),"petals recover");
    std::puts("contact, miss, overlap, distance, recovery OK");
}

void run(bool loss) {
    Duel d;
    Playthrough pilot;
    Stage stage, stopped;
    Peak layers[std::size(Layers)], triangles, emitters;
    std::set<Intent> attacks;
    std::set<Cue> cues;
    std::set<Stage::Mist> systems;
    int pauses=0, freezes=0, seeks=0;
    const std::set<int> checkpoints = {-30, 114, 137, 140, 143, 153, 184, 232, 243, 300,
        409, 451, 522, 657, 731, 758, 769, 788, 811, 832, 886, 918, 976};
    for (int f=First; f<=Last; ++f) {
        const Sample s{loss,f};
        advance(d,pilot,f,loss);
        stage.build(d,Aspect);
        s.require(std::isfinite(stage.t), "stage time");
        size_t count=0;
        for (size_t k=0; k<std::size(Layers); ++k) {
            const auto& m = stage.*Layers[k].data;
            s.require(m.i.size()%3 == 0, "partial triangle", Layers[k].name);
            for (size_t j=0; j<m.i.size(); ++j)
                s.require(m.i[j]<m.v.size(), "index out of range", Layers[k].name, j);
            for (size_t j=0; j<m.v.size(); ++j)
                s.require(valid(m.v[j]), "nonfinite vertex", Layers[k].name, j);
            layers[k].add(m.i.size()/3,f);
            count += m.i.size()/3;
        }
        triangles.add(count,f);
        emitters.add(stage.emitters.size(),f);
        for (size_t j=0; j<stage.emitters.size(); ++j) {
            const auto& e = stage.emitters[j];
            s.require(valid(e.p) && std::isfinite(e.age) && e.age>=0
                && size_t(e.kind)<size_t(Stage::Mist::Count), "invalid emitter", "emitter", j);
            systems.insert(e.kind);
        }
        if (d.dangerous() && count) attacks.insert(d.ai);
        cues.insert(d.cues.begin(), d.cues.end());
        if (d.state == State::Fight && d.freeze>0 && !d.revealing()) {
            // A real hit-stop advances wall time while holding duel time.
            Duel held = d;
            held.step(1.f/120,0);
            s.require(held.clock > d.clock && same(held.t,d.t), "hit-stop clock");
            stopped.build(held,Aspect);
            compare(s,stage,stopped,"hit-stop");
            ++freezes;
        }
        if (checkpoints.count(f)) {
            seek(s,d,stage);
            ++seeks;
            if (d.state == State::Fight) {
                checkPause(s,d,stage);
                ++pauses;
            }
        }
    }
    const Sample end{loss,Last};
    end.require(freezes && pauses && seeks, "no timing coverage");
    if (loss) {
        end.require(cues.count(Lose) && cues.count(Hurt) && d.state == State::Fight, "loss and retry");
        end.require(attacks.count(Intent::Thrust), "thrust");
    } else {
        end.require(d.state == State::Won && d.broken && d.moons == 2, "victory and fracture");
        for (auto attack : {Intent::Slash,Intent::Crush,Intent::Spears,Intent::Horizon})
            end.require(attacks.count(attack), "missing boss action", "intent", size_t(attack));
        for (auto cue : {Dash,Parry,Cast,Shot,Heavy,Hit1,Hit2,Clash,Charge,Tear,Break,Finish,Win})
            end.require(cues.count(cue), "missing pilot cue", "cue", size_t(cue));
        end.require(emitters.count>0, "no emitters");
        for (size_t k=0; k<std::size(Layers); ++k)
            end.require(layers[k].count>0, "empty throughout", Layers[k].name);
    }
    std::printf("%s frames=%d hit-stop=%d pause/resume=%d seek/repeat=%d\n",
        loss?"loss":"win", Last-First+1, freezes, pauses, seeks);
    std::printf("  peak triangles=%zu (f%d) emitters=%zu (f%d) distinct systems=%zu\n",
        triangles.count,triangles.frame,emitters.count,emitters.frame,systems.size());
    for (size_t k=0; k<std::size(Layers); ++k)
        std::printf("  %s peak triangles=%zu (f%d)\n", Layers[k].name,layers[k].count,layers[k].frame);
}
}

int main() {
    contactChecks();
    run(false);
    run(true);
}
