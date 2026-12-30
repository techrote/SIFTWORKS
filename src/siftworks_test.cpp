// GPL-3.0-only. See LICENSING.md for the section 7 runtime linking permission.
#include "siftworks.h"
#include <cstdlib>
#include <iostream>
#include <set>

static void require(bool ok, const char* detail) {
    if (!ok) { std::cerr << detail << '\n'; std::exit(1); }
}
static ParticleSample grain(unsigned id, unsigned material, float x, float y = .05f) {
    return {id, {x,y,0}, {}, sift::grainRadius, material, material + 1};
}
int main() {
    auto a = sift::splitHopper(), b = sift::splitHopper();
    require(a.stock == std::array<unsigned,2>{2925,2925}, "finite native stock");
    auto& s = a.scene;
    require(s.pos.size() > a.stock[0] + a.stock[1] && s.pos.size() < 18000, "bounded room scale");
    require(s.pos.size() == s.vel.size() && s.pos.size() == s.phase.size() &&
            s.pos.size() == s.source.size(), "native buffer lengths");
    require(s.grips.size() == 3 && s.matCount == 4 && s.mat[0].rolling < s.mat[1].rolling, "named actuators and distinct stock");
    std::set<unsigned> kinematic;
    for (size_t i = 0; i < s.phase.size(); ++i) {
        const auto v = s.pos[i], w = b.scene.pos[i];
        require(v.x == w.x && v.y == w.y && v.z == w.z && v.w == w.w && s.phase[i] == b.scene.phase[i],
                "deterministic room reset recipe");
        require(v.x > s.boxMin.x && v.x < s.boxMax.x && v.y > s.boxMin.y &&
                v.y < s.boxMax.y && v.z > s.boxMin.z && v.z < s.boxMax.z, "room bounds");
        if (i < a.stock[0] + a.stock[1]) {
            require((s.phase[i]&255u) == (i < a.stock[0] ? 0u : 1u) &&
                    !(s.phase[i]&kFlagPinned) && sift::retained.contains({v.x,v.y,v.z}),
                    "finite stock ID/material ordering and containment");
        } else {
            require((s.phase[i]&kFlagPinned) && (s.phase[i]&255u) >= 2u, "hardware excluded from score");
            kinematic.insert(s.phase[i] >> 10 & 15u);
        }
    }
    require(kinematic == std::set<unsigned>{0,1,2,3}, "fixed hardware and all three physical grips");

    sift::Run run;
    SimParams params;
    run.reset({1,1});
    run.target.angle = 99;
    run.step(params, .12f);
    require(run.phase == sift::Phase::Ready && run.elapsed == 0 && params.gripCount == 3 &&
            params.grips[2].rotation.z > 0 && run.actuators.at.angle < sift::tilt, "bounded preparatory tilt without start");
    run.target.gate = {1,0};
    run.step(params, .16f);
    require(run.phase == sift::Phase::Running && params.grips[0].center.z < -.18f &&
            params.grips[1].center.z == .18f, "independent physical gate target");
    std::vector<ParticleSample> live{grain(1,0,-.81f), grain(2,1,.81f), grain(3,2,0)};
    run.observe(live, .125f);
    run.observe(live, .125f);
    require(run.counts[0].correct == 0 && run.counts[0].moving == 1, "first arrival not credited");
    auto duplicate = live;
    duplicate[1] = duplicate[0];
    run.observe(duplicate, .5f);
    require(!run.valid && run.phase == sift::Phase::Running && !run.counts[0].correct, "duplicate/absent identity fails closed");
    for (int i = 0; i < 3; ++i) run.observe(live, .125f);
    require(run.valid && run.phase == sift::Phase::Running, "dwell restarts after bad read");
    run.observe(live, .125f);
    require(run.phase == sift::Phase::Complete && run.counts[0].correct == 1 && run.counts[1].correct == 1,
            "physical receiver sample wins after dwell");
    run.reset({1,1});
    run.target.gate = {1,1};
    run.step(params, .1f);
    live[0].position.x = .8f;
    live[1].position.x = 0;
    for (int i = 0; i < 4; ++i) run.observe(live,.125f);
    require(run.counts[0].wrong == 1 && run.counts[1].spill == 1 && !run.counts[0].correct, "wrong bin and floor separate");
    live[0].velocity.x = 1;
    run.observe(live,.125f);
    require(run.counts[0].wrong == 0 && run.counts[0].moving == 1, "departure removes credit");
    run.step(params,sift::roundSeconds);
    run.observe(live,.125f);
    require(run.phase == sift::Phase::Failed, "deadline independent of physics outcome");
    run.reset({1,1});
    require(run.phase == sift::Phase::Ready && !run.elapsed && run.counts[0].hopper == 1 &&
            run.target.gate[0] == 0 && run.actuators.at.gate[0] == 0, "clean retry");
    auto hall=sift::transferHall();
    require(hall.scene.grips.size()==5&&hall.stock==a.stock,"transfer hall stock and independent buffer grips");
    run.reset({1,1},true);run.target.gate={1,1};run.step(params,.1f);
    require(params.gripCount==5&&params.grips[3].center.x<0&&params.grips[4].center.x>0,"raised physical gates");
    std::vector<ParticleSample> staged{grain(1,0,-.81f,sift::bufferHeight+.05f),grain(2,1,.81f,.05f)};
    for(int i=0;i<4;++i)run.observe(staged,.125f);
    require(run.counts[0].buffer==1&&run.counts[0].correct==0&&run.counts[1].bypass==1&&run.counts[1].correct==0,"unbuffered direct bypass is not accepted");
    run.target.discharge[0]=1;run.step(params,.4f);
    require(params.grips[3].center.x>-.6f&&params.grips[4].center.x==.86f,"one buffer gate moves independently");
    staged[0].position.y=.05f;staged[1].position.y=sift::bufferHeight+.05f;
    for(int i=0;i<4;++i)run.observe(staged,.125f);
    require(run.counts[0].correct==1&&run.counts[1].buffer==1&&run.phase==sift::Phase::Running,"physical intermediate dwell retains per-ID provenance");
    staged[1].position.y=.05f;
    for(int i=0;i<4;++i)run.observe(staged,.125f);
    require(run.counts[1].correct==1&&run.phase==sift::Phase::Complete,"both staged stocks delivered");
    auto screen=sift::screenHouse();
    require(screen.stock==std::array<unsigned,2>{1408,208}&&screen.scene.grips.size()==3,"screen house finite mixed feed");
    require(sift::fineRadius*2<sift::barPitch-2*sift::barRadius&&sift::coarseRadius*2>sift::barPitch-2*sift::barRadius,"physical slit dimension between diameters");
    for(unsigned i=0;i<screen.stock[0]+screen.stock[1];++i)
        require(screen.scene.pos[i].w==(i<screen.stock[0]?sift::fineRadius:sift::coarseRadius),"actual native radii stored in stock");
    sift::Actuators drive; sift::Targets driveTarget;
    driveTarget.shaker=2;
    bool displaced=false;
    for(int i=0;i<60;++i){
        drive.advance(driveTarget,params,1.f/60.f,false,true);
        displaced |= std::abs(params.grips[2].center.x)>.01f;
        require(std::abs(params.grips[2].center.x)<=.021f && std::abs(params.grips[2].center.y-sift::screenY)<=.017f,"bounded real rack translation");
    }
    require(displaced&&drive.shakeStrength==2.f&&params.grips[0].center.y==sift::gateY,"boost moves screening hardware only");
    driveTarget.angle=-sift::screenTilt;
    for(int i=0;i<60;++i)drive.advance(driveTarget,params,1.f/60.f,false,true);
    require(drive.shakeStrength==0&&params.grips[2].center.x==0&&params.grips[2].center.y==sift::screenY,"dump overrides shake with neutral ramp");
    run.reset({50,1},false,true);run.target.gate={1,1};run.step(params,.1f);
    std::vector<ParticleSample> sorted;
    for(unsigned i=1;i<=50;++i)sorted.push_back(grain(i,0,i<=2?.8f:-.2f));
    sorted.push_back(grain(51,1,.8f));
    for(int i=0;i<4;++i)run.observe(sorted,.125f);
    require(run.counts[0].correct==48&&run.counts[0].wrong==2&&run.phase==sift::Phase::Running,"screen purity fails at 4 percent contamination despite quota");
    sorted[1].position.x=-.2f;
    for(int i=0;i<4;++i)run.observe(sorted,.125f);
    require(run.counts[0].correct>=48&&run.counts[0].wrong==1&&run.phase==sift::Phase::Complete,"screen purity accepts only actual settled 98 percent clean result");
    auto recovery=sift::reclaimHouse();
    require(recovery.stock==screen.stock&&recovery.scene.grips.size()==5,"rework contains original finite stock and two extra grips");
    run.reset({3,1},false,true,true);run.target.gate={1,1};run.step(params,.1f);
    require(params.gripCount==5&&params.grips[4].center.x>.8f,"rework tray initially closed");
    std::vector<ParticleSample> rework{grain(1,0,.8f,sift::reclaimLift+.08f),grain(2,0,.8f,.05f),grain(3,0,-.2f,sift::reclaimLift+.05f),grain(4,1,.8f,sift::reclaimLift+.08f)};
    for(int i=0;i<4;++i)run.observe(rework,.125f);
    require(run.counts[0].wrong==1&&run.counts[0].correct==1&&run.counts[0].bypass==1,"direct lower receiver bypass is not accepted");
    run.target.reclaimOpen=true;run.target.reclaimShake=true;
    for(int i=0;i<60;++i)run.step(params,1.f/60.f);
    require(run.actuators.reclaimTravel==1.f&&run.actuators.reclaimStrength==1.f&&params.grips[4].center.x<0,"native independent shutter and drive");
    rework[0].position.y=.05f;
    for(int i=0;i<4;++i)run.observe(rework,.125f);
    require(run.counts[0].correct==2&&run.counts[0].recovered==1&&run.counts[0].wrong==0&&run.counts[0].bypass==1,"actual previously rejected fine recovers once after dwell");
    std::cout << "Split Hopper host checks passed (" << s.pos.size() << " scene points, " << a.stock[0] + a.stock[1]
              << " finite movable grains; GPU contact is not covered by this test).\n";
}
