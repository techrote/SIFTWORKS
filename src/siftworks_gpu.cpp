// GPL-3.0-only. See LICENSING.md for the section 7 runtime linking permission.
#include "fatal.h"
#include "siftworks.h"
#include <cstdio>
#include <stdexcept>

int main() try {
    setFatalQuiet(true);
    auto room = sift::splitHopper();
    Sim sim;
    sim.load(room.scene, true);
    std::vector<ParticleSample> read;
    SimParams p;
    sift::Run run;
    auto reset = [&] {
        sim.reset();
        sift::roomParams(room.scene, p);
        run.reset(room.stock);
    };
    auto frames = [&](int n) {
        const int substeps = room.scene.substeps;
        for (int i = 0; i < n; ++i) {
            run.step(p, 1.f / 60.f);
            sim.step(p, substeps);
            if ((i + 1) % 12 == 0) {
                sim.snapshot(read);
                run.observe(read, .2f);
                if (!run.valid) throw std::runtime_error("Native identity readback lost or duplicated stock");
                if (run.phase == sift::Phase::Complete || run.phase == sift::Phase::Failed) break;
            }
        }
    };
    auto report = [&](const char* arm) {
        printf("%s: stock %u/%u, left and right accepted %u/%u, wrong %u/%u, spill %u/%u, moving %u/%u\n",
               arm, run.counts[0].hopper, run.counts[1].hopper, run.counts[0].correct, run.counts[1].correct,
               run.counts[0].wrong, run.counts[1].wrong, run.counts[0].spill, run.counts[1].spill,
               run.counts[0].moving, run.counts[1].moving);
    };
    reset();
    frames(180);
    report("Sealed");
    for (int i = 0; i < 2; ++i)
        if (run.counts[i].hopper < run.charge[i] * 98 / 100)
            throw std::runtime_error("A closed native gate leaked stock");
    auto route = [&](float tilt, const char* arm) {
        reset();
        run.target.angle = tilt;
        frames(48);
        run.target.gate[0] = 1;
        frames(720);
        report(arm);
        if (run.counts[1].hopper < run.charge[1] * 98 / 100)
            throw std::runtime_error("Locked gate did not retain its own finite charge");
        return run.counts[0];
    };
    const auto west = route(sift::tilt, "Open amber, West");
    const auto east = route(-sift::tilt, "Open amber, East");
    if (west.correct <= east.correct || east.wrong <= west.wrong)
        throw std::runtime_error("Changing the actuator failed to redirect the live native distribution");
    reset();
    run.target.angle = sift::tilt;
    frames(48);
    run.target.gate[0] = 1;
    frames(660);
    run.target.gate[0] = 0;
    run.target.angle = -sift::tilt;
    frames(48);
    run.target.gate[1] = 1;
    frames(960);
    report("Two-charge run");
    if (run.phase != sift::Phase::Complete)
        throw std::runtime_error("The reference choreography did not complete this room: inspect native readback and tune geometry");
    reset();
    frames(12);
    report("Retry");
    if (run.counts[0].hopper != run.charge[0] || run.counts[1].hopper != run.charge[1])
        throw std::runtime_error("Retry did not restore both full charges");
    return 0;
} catch (const std::exception& e) {
    fprintf(stderr, "%s\n", e.what());
    return 1;
}
