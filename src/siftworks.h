// GPL-3.0-only. See LICENSING.md for the section 7 runtime linking permission.
#pragma once
#include "sim.h"
#include <algorithm>
#include <array>
#include <limits>
#include <span>

namespace sift {
constexpr float grainRadius = .010f, steelRadius = .014f;
constexpr float dwell = .30f, samplePeriod = .125f, roundSeconds = 42.f;
constexpr float tilt = .59f, chuteY = .78f, gateY = 1.17f;
constexpr float gateDepth = .36f, gateTravel = .39f;
struct Rect {
    float left, right, bottom, top, front, back;
    bool contains(Vec3 p) const {
        return p.x >= left && p.x <= right && p.y >= bottom && p.y <= top && p.z >= front && p.z <= back;
    }
};
constexpr std::array<Rect, 2> bins{{
    {-1.19f, -.53f, 0.f, .26f, -.425f, .425f},
    { .53f, 1.19f, 0.f, .26f, -.425f, .425f}
}};
constexpr float bufferHeight=.67f;
constexpr float fineRadius=.008f, coarseRadius=.023f, barRadius=.011f, barPitch=.044f;
constexpr float screenY=.79f, screenTilt=.70f;
constexpr float reclaimLift=.32f;
constexpr Rect reclaimReceiver{.44f,1.25f,0,.235f,-.49f,.49f};
constexpr std::array<Rect,2> sieveBins{{{-1.17f,.40f,0,.24f,-.49f,.49f},{.44f,1.25f,0,.24f,-.49f,.49f}}};
constexpr std::array<Rect,2> finalBins{{{-1.32f,-.40f,0,.26f,-.53f,.53f},{.40f,1.32f,0,.26f,-.53f,.53f}}};
inline Rect raised(Rect b){ b.bottom+=bufferHeight; b.top+=bufferHeight; return b; }
constexpr Rect retained{-.34f, .34f, 1.16f, 1.54f, -.355f, .355f};

struct Targets {
    std::array<float, 2> gate{};
    float angle = 0;
    unsigned shaker = 0; // 0 off, 1 gentle, 2 boosted cleanout
    std::array<float, 2> discharge{};
    bool reclaimOpen=false, reclaimShake=false;
};
struct Actuators {
    Targets at{};
    float shakePhase=0.f, shakeStrength=0.f, reclaimStrength=0.f, reclaimTravel=0.f;
    static float travel(float value, float target, float limit) {
        return value + std::clamp(target - value, -limit, limit);
    }
    void advance(const Targets& request, SimParams& p, float dt, bool transfer=false, bool sieve=false, bool reclaim=false) {
        for (int i = 0; i < 2; ++i) {
            at.gate[i] = travel(at.gate[i], std::clamp(request.gate[i], 0.f, 1.f), dt * 1.9f);
            const float side = i ? 1.f : -1.f;
            p.grips[i] = {{0.f, gateY, side * (gateDepth / 2 + gateTravel * at.gate[i])}, {0, 0, 0, 1}};
        }
        at.angle = travel(at.angle, std::clamp(request.angle, sieve?-screenTilt:-tilt, sieve?.12f:tilt), dt * 1.75f);
        p.grips[2] = {{0, sieve?screenY:chuteY, 0}, {0, 0, std::sin(at.angle * .5f), std::cos(at.angle * .5f)}};
        // Physical eccentric drive: all pinned rack spheres follow this grip.
        // Ramp in/out so starting/stopping does not teleport a loaded screen.
        if(sieve){
            at.shaker=request.angle<-.02f?0:std::min(request.shaker,2u);
            shakeStrength=travel(shakeStrength,float(at.shaker),dt*3.f);
            shakePhase=std::fmod(shakePhase+dt*6.2831853f*4.f,6.2831853f);
            p.grips[2].center.x+=.010f*shakeStrength*std::sin(shakePhase);
            p.grips[2].center.y+=.008f*shakeStrength*std::cos(shakePhase);
        }
        p.gripCount = 3;
        if(transfer) {
            for(int i=0;i<3;++i) p.grips[i].center.y+=bufferHeight;
            for(int i=0;i<2;++i){
                at.discharge[i]=travel(at.discharge[i],std::clamp(request.discharge[i],0.f,1.f),dt*1.9f);
                const float side=i?1.f:-1.f;
                p.grips[i+3]={{side*(.86f-.76f*at.discharge[i]),bufferHeight+.006f,0},{0,0,0,1}};
            }
            p.gripCount=5;
        }
        if(reclaim){
            for(int i=0;i<3;++i)p.grips[i].center.y+=reclaimLift;
            at.reclaimOpen=request.reclaimOpen;
            at.reclaimShake=request.reclaimOpen&&request.reclaimShake;
            reclaimTravel=travel(reclaimTravel,at.reclaimOpen?1.f:0.f,dt*1.8f);
            reclaimStrength=travel(reclaimStrength,at.reclaimShake?1.f:0.f,dt*3.f);
            p.grips[3]={{.845f+.013f*reclaimStrength*std::sin(shakePhase),reclaimLift+.035f+.012f*reclaimStrength*std::cos(shakePhase),0},{0,0,0,1}};
            p.grips[4]={{.845f-.88f*reclaimTravel,reclaimLift-.006f,0},{0,0,0,1}};
            p.gripCount=5;
        }
    }
};

struct Room { Scene scene; std::array<unsigned, 2> stock; };
inline Room splitHopper() {
    Room room{};
    Scene& s = room.scene;
    s.boxMin = {-1.43f, 0.f, -.68f};
    s.boxMax = { 1.43f, 1.64f, .68f};
    s.focus = {0, .65f, 0};
    s.distance = 3.65f;
    s.substeps = 16;
    s.matCount = 4;
    s.matName[0] = "Citron sand";
    s.matName[1] = "Cobalt grit";
    s.matName[2] = "Cast frame";
    s.matName[3] = "Actuator";
    auto material = [&](int slot, float r, float g, float b, float friction, float rolling) {
        auto& m = s.mat[slot];
        m.color[0] = r; m.color[1] = g; m.color[2] = b;
        m.friction = friction; m.rolling = rolling;
    };
    material(0, .97f, .67f, .19f, .23f, .018f);
    material(1, .12f, .55f, .91f, .48f, .14f);
    material(2, .22f, .29f, .34f, .32f, .0f);
    material(3, .68f, .40f, .19f, .28f, .0f);
    SimParams p;
    Actuators{}.advance({}, p, 0);
    s.grips.assign(p.grips, p.grips + p.gripCount);
    uint32_t rng = 17;
    auto add = [&](float x, float y, float z, float r, unsigned mat, unsigned flags) {
        s.pos.push_back({x,y,z,r});
        s.vel.push_back({});
        rng = rng * 1664525u + 1013904223u;
        s.phase.push_back(makePhase(mat, flags, rng >> 16));
        s.source.push_back(mat + 1);
    };
    // Stock first. Sim::load assigns consecutive IDs starting at 1.
    for (unsigned m = 0; m != 2; ++m) {
        const float side = m ? 1.f : -1.f;
        for (int y = 0; y < 9; ++y)
            for (int x = -12; x <= 12; ++x)
                for (int z = 2; z <= 14; ++z) {
                    add(x * .0215f, 1.205f + y * .0215f, side * (z * .022f), grainRadius, m, 0);
                    ++room.stock[m];
                }
    }
    // Samples of kinematic hardware are ordinary native sphere contacts.
    // Spacing is smaller than the combined stock/steel radii. No animated
    // visual-only collider and no simulation clock performing the sort.
    constexpr float pitch = .021f;
    auto panel = [&](Vec3 a, Vec3 u, Vec3 v, unsigned flags) {
        auto len = [](Vec3 d) { return std::sqrt(d.x*d.x + d.y*d.y + d.z*d.z); };
        const int nu = std::max(1, int(std::ceil(len(u) / pitch)));
        const int nv = std::max(1, int(std::ceil(len(v) / pitch)));
        for (int j = 0; j < nv; ++j)
            for (int i = 0; i < nu; ++i) {
                const float x = (i + .5f) / nu, y = (j + .5f) / nv;
                add(a.x + u.x*x + v.x*y, a.y + u.y*x + v.y*y, a.z + u.z*x + v.z*y,
                    steelRadius, flags == kFlagPinned ? 2u : 3u, flags);
            }
    };
    const unsigned fixed = kFlagPinned;
    // Twin feed cells share a cast central divider and have independent gates.
    for (float z : {-.36f, 0.f, .36f})
        panel({-.34f,1.176f,z},{.68f,0,0},{0,.30f,0},fixed);
    for (float x : {-.34f,.34f})
        panel({x,1.176f,-.36f},{0,0,.72f},{0,.30f,0},fixed);
    for (unsigned i = 0; i < 2; ++i)
        panel({-.35f,gateY,i ? 0.f : -.36f},{.70f,0,0},{0,0,.36f},heldBy(i));

    panel({-.74f,chuteY,-.425f},{1.48f,0,0},{0,0,.85f},heldBy(2));
    for (float z : {-.435f,.435f})
        panel({-.74f,chuteY+.021f,z},{1.48f,0,0},{0,.107f,0},heldBy(2));
    // Cast supports stay beside (not underneath) the landing envelope.
    for (float z : {-.50f,.50f})
        panel({-.073f,.025f,z},{.146f,0,0},{0,.72f,0},fixed);

    for (auto bin : bins) {
        const float width = bin.right - bin.left, depth = bin.back - bin.front;
        for (float z : {bin.front,bin.back})
            panel({bin.left,.013f,z},{width,0,0},{0,bin.top-.013f,0},fixed);
        for (float x : {bin.left,bin.right})
            panel({x,.013f,bin.front},{0,0,depth},{0,bin.top-.013f,0},fixed);
    }
    return room;
}

// Transfer Hall preserves the original Split Hopper and raises its sorting
// stage over two real bottom-discharge buffers and wider dispatch receivers.
inline Room transferHall() {
    Room r=splitHopper(); Scene& s=r.scene;
    for(auto& p:s.pos) p.y+=bufferHeight;
    s.boxMax.y+=bufferHeight;
    s.focus.y+=bufferHeight*.5f;
    s.distance+=.8f;
    SimParams p{}; Actuators{}.advance({},p,0,true);
    s.grips.assign(p.grips,p.grips+p.gripCount);
    auto panel=[&](Vec3 a,Vec3 u,Vec3 v,unsigned flags){
        auto len=[](Vec3 d){return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);};
        int nu=std::max(1,int(std::ceil(len(u)/.021f))),nv=std::max(1,int(std::ceil(len(v)/.021f)));
        for(int j=0;j<nv;++j)for(int i=0;i<nu;++i){
            float x=(i+.5f)/nu,y=(j+.5f)/nv;
            unsigned m=flags==kFlagPinned?2:3;
            s.pos.push_back({a.x+u.x*x+v.x*y,a.y+u.y*x+v.y*y,a.z+u.z*x+v.z*y,steelRadius});
            s.vel.push_back({}); s.phase.push_back(makePhase(m,flags,0)); s.source.push_back(m+1);
        }
    };
    for(int i=0;i<2;++i){
        auto b=bins[i];
        // Entire sliding buffer floor moves using a native grip, no teleport.
        panel({b.left-.013f,bufferHeight+.006f,b.front-.012f},{b.right-b.left+.026f,0,0},{0,0,b.back-b.front+.024f},heldBy(3+i));
        // Cast rear uprights and crossbeam carry the buffer visually and
        // physically; outside both moving grain/plate envelopes.
        const float outer=i?1.27f:-1.32f;
        panel({outer,.025f,-.595f},{.05f,0,0},{0,bufferHeight+.14f,0},kFlagPinned);
        panel({b.left,bufferHeight-.03f,-.595f},{b.right-b.left,0,0},{0,.10f,0},kFlagPinned);
        auto f=finalBins[i]; float w=f.right-f.left,d=f.back-f.front;
        for(float z:{f.front,f.back}) panel({f.left,.013f,z},{w,0,0},{0,f.top-.013f,0},kFlagPinned);
        for(float x:{f.left,f.right}) panel({x,.013f,f.front},{0,0,d},{0,f.top-.013f,0},kFlagPinned);
    }
    panel({-.073f,.025f,-.60f},{.146f,0,0},{0,bufferHeight+.65f,0},kFlagPinned);
    return r;
}
// A physical, dimension-selective grizzly. Both colours share the same feed
// and the same contact law; the gaps admit the small grain radius, not a tag.
// Tilt the entire rack only after fines drain; wet/packed coarse stock can
// back up above the openings and be rolled toward the reject receiver.
inline Room screenHouse() {
    Room r{};auto& s=r.scene;
    s.boxMin={-1.43f,0,-.68f};s.boxMax={1.43f,1.64f,.68f};
    s.focus={0,.65f,0};s.distance=3.65f;s.substeps=20;s.matCount=4;
    s.matName[0]="Fine citron";s.matName[1]="Coarse cobalt";s.matName[2]="Cast frame";s.matName[3]="Sieve bar";
    auto mat=[&](int i,float a,float b,float c){s.mat[i].color[0]=a;s.mat[i].color[1]=b;s.mat[i].color[2]=c;s.mat[i].friction=.25f;s.mat[i].rolling=.007f;};
    mat(0,.98f,.69f,.21f);mat(1,.14f,.56f,.94f);mat(2,.23f,.30f,.35f);mat(3,.64f,.42f,.20f);
    SimParams p{};Actuators{}.advance({},p,0,false,true);s.grips.assign(p.grips,p.grips+p.gripCount);
    uint32_t rng=42;
    auto add=[&](float x,float y,float z,float rad,unsigned m,unsigned flags){
        s.pos.push_back({x,y,z,rad});s.vel.push_back({});
        rng=rng*1664525u+1013904223u;s.phase.push_back(makePhase(m,flags,rng>>16));s.source.push_back(m+1);
    };
    // Fine layers start above the coarse burden; physical screen can blind
    // under full feed, so the operator can meter and rock before dumping.
    for(int y=0;y<2;++y)for(int x=0;x<22;++x)for(int z=0;z<32;++z){
        add(-.278f+x*.018f,1.32f+y*.018f,-.279f+z*.018f,fineRadius,0,0);++r.stock[0];
    }
    for(int y=0;y<2;++y)for(int x=0;x<8;++x)for(int z=0;z<13;++z){
        add(-.275f+x*.05f,1.207f+y*.05f,-.30f+z*.05f,coarseRadius,1,0);++r.stock[1];
    }
    auto panel=[&](Vec3 a,Vec3 u,Vec3 v,unsigned flags){
        auto len=[](Vec3 d){return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);};
        int nu=std::max(1,int(std::ceil(len(u)/.019f))),nv=std::max(1,int(std::ceil(len(v)/.019f)));
        for(int j=0;j<nv;++j)for(int i=0;i<nu;++i){
            float x=(i+.5f)/nu,y=(j+.5f)/nv;unsigned m=flags==kFlagPinned?2:3;
            add(a.x+u.x*x+v.x*y,a.y+u.y*x+v.y*y,a.z+u.z*x+v.z*y,steelRadius,m,flags);
        }
    };
    for(float z:{-.36f,.36f})panel({-.34f,1.176f,z},{.49f,0,0},{0,.30f,0},kFlagPinned);
    for(float x:{-.34f,.15f})panel({x,1.176f,-.36f},{0,0,.72f},{0,.30f,0},kFlagPinned);
    for(int i=0;i<2;++i)panel({-.35f,gateY,i?0.f:-.36f},{.51f,0,0},{0,0,.36f},heldBy(i));
    // 29 bars cross the flow, 22mm clear slit between 22mm diameter
    // rods. Longitudinal spacing closes pinholes along each rod.
    for(int i=-14;i<=14;++i)for(int j=-23;j<=23;++j)
        add(i*barPitch,screenY,j*.018f,barRadius,3,heldBy(2));
    for(float z:{-.435f,.435f})panel({-.63f,screenY,z},{1.26f,0,0},{0,.13f,0},heldBy(2));
    panel({-.63f,screenY,-.435f},{0,0,.87f},{0,.13f,0},heldBy(2));
    // Supports outside the screen sweep and two actual low catch bins.
    for(float z:{-.54f,.54f})panel({-.05f,.025f,z},{.10f,0,0},{0,.80f,0},kFlagPinned);
    for(auto b:sieveBins){
        for(float z:{b.front,b.back})panel({b.left,.013f,z},{b.right-b.left,0,0},{0,b.top-.013f,0},kFlagPinned);
        for(float x:{b.left,b.right})panel({x,.013f,b.front},{0,0,b.back-b.front},{0,b.top-.013f,0},kFlagPinned);
    }
    return r;
}
// The optional rework batch lifts the proven primary separator above a
// second actual grizzly and a lower catch. A closed movable tray retains
// rejected fines until the operator opens it; eccentric secondary motion
// frees lodged material, without modifying IDs, radii, or contact law.
inline Room reclaimHouse() {
    Room r=screenHouse();auto& s=r.scene;
    for(auto& p:s.pos)p.y+=reclaimLift;
    s.boxMax.y+=reclaimLift;s.focus.y+=reclaimLift*.5f;s.distance+=.4f;
    SimParams p{};Actuators{}.advance({},p,0,false,true,true);s.grips.assign(p.grips,p.grips+p.gripCount);
    auto add=[&](float x,float y,float z,float radius,unsigned flags){unsigned mat=flags==kFlagPinned?2:3;
        s.pos.push_back({x,y,z,radius});s.vel.push_back({});s.phase.push_back(makePhase(mat,flags,0));s.source.push_back(mat+1);};
    auto panel=[&](Vec3 a,Vec3 u,Vec3 v,unsigned flags){
        auto len=[](Vec3 d){return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);};
        int nu=std::max(1,int(std::ceil(len(u)/.019f))),nv=std::max(1,int(std::ceil(len(v)/.019f)));
        for(int j=0;j<nv;++j)for(int i=0;i<nu;++i){float x=(i+.5f)/nu,y=(j+.5f)/nv;
            add(a.x+u.x*x+v.x*y,a.y+u.y*x+v.y*y,a.z+u.z*x+v.z*y,steelRadius,flags);}};
    auto left=sieveBins[0];auto right=sieveBins[1];
    panel({left.left,reclaimLift,left.front},{left.right-left.left,0,0},{0,0,left.back-left.front},kFlagPinned);
    // Native secondary screen rods; 22mm opening, same diameters as primary.
    for(int i=0;i<19;++i)for(int j=-27;j<=27;++j)
        add(.449f+i*.044f,reclaimLift+.035f,j*.018f,barRadius,heldBy(3));
    panel({right.left-.008f,reclaimLift-.006f,right.front-.008f},{right.right-right.left+.016f,0,0},{0,0,right.back-right.front+.016f},heldBy(4));
    for(float z:{right.front,right.back}) panel({right.left,.013f,z},{right.right-right.left,0,0},{0,reclaimLift+.04f,0},kFlagPinned);
    for(float x:{right.left,right.right}) panel({x,.013f,right.front},{0,0,right.back-right.front},{0,reclaimLift+.04f,0},kFlagPinned);
    // Solid supporting columns outside its moving shutter envelope.
    for(float z:{-.57f,.57f})panel({left.left,.025f,z},{left.right-left.left,0,0},{0,reclaimLift-.03f,0},kFlagPinned);
    return r;
}
struct Count { unsigned recovered = 0; unsigned correct = 0, wrong = 0, hopper = 0, spill = 0, moving = 0, buffer = 0, bufferWrong = 0, bypass = 0; };
enum class Phase { Ready, Running, Complete, Failed };
class Run {
public:
    Targets target{};
    Actuators actuators{};
    std::array<Count, 2> counts{};
    std::array<unsigned, 2> charge{};
    Phase phase = Phase::Ready;
    float elapsed = 0.f;
    bool valid = true, transfer = false, sieve = false, reclaim = false;

    void reset(std::array<unsigned, 2> stock, bool staged=false, bool separator=false, bool recovery=false) {
        *this = {};
        charge = stock; transfer=staged;sieve=separator;reclaim=recovery;
        paths.resize(size_t(stock[0]) + stock[1] + 1);
        for (int i = 0; i < 2; ++i) counts[i].hopper = charge[i];
    }
    unsigned quota(unsigned m) const {
        return (charge[m] * 82 + 99) / 100;
    }
    void step(SimParams& p, float dt) {
        const bool ended = phase == Phase::Complete || phase == Phase::Failed;
        if (phase == Phase::Ready && (target.gate[0] > 0 || target.gate[1] > 0)) phase = Phase::Running;
        if (phase == Phase::Running) elapsed += dt;
        actuators.advance(ended ? Targets{} : target, p, dt, transfer,sieve,reclaim);
    }
    void observe(std::span<const ParticleSample> grains, float dt) {
        if (phase == Phase::Complete || phase == Phase::Failed) return;
        if (!(dt > 0.f) || paths.empty()) return;
        std::array<Count, 2> next{};
        const auto total = charge[0] + charge[1];
        unsigned seen = 0;
        bool ok = true;
        for (auto& path : paths) path.seen = false;
        for (const auto& g : grains) {
            if (g.material >= 2) continue;
            if (g.id == 0 || g.id > total || (g.id <= charge[0] ? 0u : 1u) != g.material) { ok = false; continue; }
            auto& path = paths[g.id];
            if (path.seen) { ok = false; continue; }
            path.seen = true;
            ++seen;
            auto& c = next[g.material];
            const auto v = g.velocity;
            const bool slow = v.x*v.x + v.y*v.y + v.z*v.z <= .18f*.18f;
            const auto& receivers=sieve?sieveBins:(transfer?finalBins:bins);
            Vec3 test=g.position;if(reclaim)test.y-=reclaimLift;
            int bin = receivers[0].contains(test) ? 0 : receivers[1].contains(test) ? 1 : -1;
            if(reclaim&&reclaimReceiver.contains(g.position))bin=2;
            int buffer=transfer?(raised(bins[0]).contains(g.position)?0:raised(bins[1]).contains(g.position)?1:-1):-1;
            const int resting=bin>=0?bin:(buffer>=0?buffer+2:-1);
            if (resting < 0 || !slow) {
                path.still = 0.f;
                path.bin = -1;
            } else {
                // The interval before a grain's first observed landing does not count.
                path.still = path.bin == resting ? std::min(dwell, path.still + dt) : 0.f;
                path.bin = resting;
                if(transfer&&buffer==int(g.material)&&path.still>=dwell) path.buffered=true;
                if(reclaim&&bin==1&&g.material==0&&path.still>=dwell)path.buffered=true;
            }
            if (bin>=0 && path.still >= dwell) {
                if(reclaim&&bin==2){if(g.material==0&&path.buffered){++c.correct;++c.recovered;}else if(g.material==0)++c.bypass;else ++c.wrong;}
                else if (bin == int(g.material)) {if(!transfer||path.buffered) ++c.correct;else ++c.bypass;}
                else ++c.wrong;
            } else if (buffer>=0 && slow) {
                if(buffer==int(g.material)) ++c.buffer; else ++c.bufferWrong;
            } else if ((transfer?raised(retained):retained).contains(test)) ++c.hopper;
            else if (sieve&&test.y>.36f&&test.y<1.13f&&std::abs(g.position.x)<.69f&&slow) ++c.buffer;
            else if (slow && bin < 0 && g.position.y < .085f) ++c.spill;
            else ++c.moving;
        }
        valid = ok && seen == total;
        if (!valid) {
            // Never award progress from a partial or corrupt readback.
            for (auto& path : paths) { path.bin = -1; path.still = 0; path.buffered=false; }
            return;
        }
        counts = next;
        if (phase != Phase::Running) return;
        const bool made = charge[0] && charge[1] && counts[0].correct >= quota(0) && counts[1].correct >= quota(1);
        // Sizing is a purity order: the wrong-size allowance is 2%,
        // rather than the original routing order's 10% cross-bin tolerance.
        const unsigned purity=sieve?50u:10u;
        const bool clean = counts[0].wrong * purity <= charge[0] && counts[1].wrong * purity <= charge[1];
        if (made && clean) phase = Phase::Complete;
        else if (elapsed >= (transfer||sieve?64.f:roundSeconds)) phase = Phase::Failed;
    }

private:
    struct Path { int bin = -1; float still = 0.f; bool seen = false, buffered=false; };
    std::vector<Path> paths;
};

inline void roomParams(const Scene& scene, SimParams& p) {
    p = {};
    p.boxMin = scene.boxMin; p.boxMax = scene.boxMax;
    p.dt = 1.f / (60.f * scene.substeps);
    std::copy_n(scene.mat, kMaxMaterials, p.mat);
}
}
