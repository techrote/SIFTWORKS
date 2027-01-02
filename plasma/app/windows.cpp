// SPDX-License-Identifier: GPL-3.0-only
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <windowsx.h>
#include "app/workflow_report.hpp"
#include "app/chamber_viewport.hpp"
#include "app/field_projection_view.hpp"
#include "app/region_layout.hpp"
#include "app/readout_cache.hpp"
#include "app/film_patch_inspection.hpp"
#include "app/picture_edge_inspection.hpp"
#include "app/picture_change_inspection.hpp"
#include "app/picture_motif_view.hpp"
#include "app/paired_picture_inspection.hpp"
#include "app/experiment_card.hpp"
#include "app/coating_observation.hpp"
#include "app/activity_chronicle_view.hpp"
#include "app/endpoint_compare_view.hpp"
#include "app/virtual_authoring.hpp"
#include "app/fresh_picture_authoring.hpp"
#include "processes/picture_column_trace.hpp"
#include <charconv>
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace sift::plasma;
using namespace sift::plasma::app;
constexpr COLORREF bg=RGB(17,22,29), panel=RGB(32,40,50), edge=RGB(60,75,88), ink=RGB(231,240,246),
 muted=RGB(151,177,191), accent=RGB(51,179,178), active=RGB(37,118,123);
enum class Action { Run, Step, Reset, Save, Open, InP, Mesa, Sealed, SiCDamaged, SiCClean, SiCSealed, Trench, SealedTrench, Coating, NanoSeeded, NanoUnseeded, BeamSample, EditMask, RefEtch, ICP, RIE, PE, Film, PolishOrd, PolishSel, DRIE, Unprotected, Smooth, PECVD, ICPCVD, ALD, NanoCVD, IBE, IBD, Endpoint, DamageOverlay, FieldOff, FieldDome, FieldPlate, FieldCloud, FieldSpot, Checkpoint, Regions, Compare, Detail, ExportReport, LayoutWhole, LayoutThirds, LayoutBands, ExperimentCard, CoatingObservation, ActivityChronicle, CompareSaves, Sequence, Gallery, FilmPatches, PairedPictures, FreshPicture, PictureEdges, PictureChanges, PictureColumn, PictureMotif, BeginnerGuide, WorkspaceView, DashboardSpecimens, DashboardProcesses, DashboardField, DashboardDiagnostics, DashboardWorkflow, DashboardLegacy };
bool dashboardAction(Action a){return a>=Action::DashboardSpecimens&&a<=Action::DashboardWorkflow;}
bool modeAction(Action a){return a>=Action::RefEtch&&a<=Action::IBD;}
Mode selectedMode(Action a){return static_cast<Mode>(static_cast<unsigned>(a)-static_cast<unsigned>(Action::RefEtch));}
bool layoutAction(Action a){return a>=Action::LayoutWhole&&a<=Action::LayoutBands;}
WorkflowLayout layoutKind(Action a){return static_cast<WorkflowLayout>(static_cast<unsigned>(a)-static_cast<unsigned>(Action::LayoutWhole));}
bool sampleAction(Action a){return a>=Action::InP&&a<=Action::BeamSample;}
struct App {
    Session session;
    mutable ReadoutCache readouts;
    mutable FilmPatchInspection filmPatches;
    mutable PairedPictureInspection pairedPictures;
    mutable PictureChangeInspection pictureChanges;
    CardPlan cardPlan;
    bool running=false, editMask=false,damageOverlay=true,editRegions=false,compareEtched=true,pictureWorkspace=false;
    int dragging=-1, mouseX=-1,mouseY=-1,chamberScroll=0;
    unsigned detail=0;
    Action dashboardPage=Action::DashboardLegacy; // retained old own-app layout fixtures; normal launch selects Processes
    std::string message="Ready | Guide (F1) explains model scope, material cross-sections and diagnostics.";
    void knob(int n,unsigned value){
        if(!session.knob(static_cast<unsigned>(n),value)&&session.sequence())message="Authored sequence owns its mode and controls; pause/clear to edit manually.";
    }
    void advance(){
        if(session.sequence()&&session.sequenceProgress().state!=SequenceState::Ready){
            running=false;message=session.sequenceText();return;
        }
        if(!session.remaining()){running=false;message="Selected phase reservoir exhausted; save or reset the trial.";return;}
        editMask=false;
        try{const auto previousMode=session.mode();auto d=session.step();
            if(previousMode!=session.mode())chamberScroll=0;
            if(session.sequence()){
                message=session.sequenceText();
                if(session.sequenceProgress().state!=SequenceState::Ready)running=false;
                return;
            }
            if(session.mode()==Mode::ALD){message="Next: "+std::string(surfacePhaseName(session.surfacePhase()))+" | committed "+std::to_string(d.deposited)+" film cells";if(!session.knobs().source)running=false;return;}
            message="Last step: "+std::to_string(d.emitted)+" source; "+std::to_string(d.etched+d.deposited)+" actual changes.";
            if(!d.emitted&&(session.knobs().source==0||(session.field()&&session.field()->retained==0))){running=false;message="Source or toy field is dark. No geometry or inventory changes.";}
        }catch(const std::exception& e){message=e.what();running=false;}
    }
    void apply(Action a){
        if(dashboardAction(a)){dashboardPage=a;return;}
        if(modeAction(a)){
            chamberScroll=0;running=false;if(!session.select(selectedMode(a))){message="Workflow frozen: choose reference or continuous film; otherwise finish pending ALD or reset incompatible trial.";return;}if(polishMode(session.mode())&&session.lab().reference().count()[static_cast<unsigned>(Material::SiC)]==0)message="Select a SiC sample; this qualitative mode removes SiC only.";else if(deepMode(session.mode()))message="Virtual trial; choose a Si trench sample. Phase changes occur on emitting ticks.";else message="Operation changed; specimen, histories and stocks retained.";return;
        }
        if(sampleAction(a)){
            chamberScroll=0;running=false;editMask=false;editRegions=false;
            if(session.sequence()){message="Clear the authored sequence before replacing the specimen.";return;}
            if(session.pendingSurface()){message="Finish pending ALD cycle or Reset before replacing specimen.";return;}
            session.sample(static_cast<Sample>(static_cast<unsigned>(a)-static_cast<unsigned>(Action::InP)));cardPlan.clear();pairedPictures.clear();damageOverlay=true;
            message="Fresh specimen loaded; selected tool settings retained.";return;
        }
        if(a>=Action::FieldOff&&a<=Action::FieldSpot){
            chamberScroll=0;running=false;
            std::optional<processes::FieldSpec> f;
            if(a!=Action::FieldOff){f.emplace();f->family=static_cast<processes::FieldFamily>(static_cast<unsigned>(a)-static_cast<unsigned>(Action::FieldDome));}
            if(!session.setField(f))message="Reset before changing field; choose reference, named etch or continuous film.";
            else message=f?"Toy field applied to launch columns and direction.":"Legacy uniform launch restored.";
            return;
        }
        if(layoutAction(a)){
            running=false;editMask=false;editRegions=false;
            const auto available=processes::referenceLayouts(session.lab().reference());
            const auto* choice=findLayout(available,layoutKind(a));
            message=choice&&applyRegionLayout(session,choice->kind)?
                std::string("Measurement windows set: ")+choice->name+". Trial unchanged.":
                "This layout is not applicable to the reference. Existing windows retained.";
            return;
        }
        switch(a){
        case Action::WorkspaceView:
            // Pausing the UI timer does not alter, reset or replace Session.
            running=false;editMask=false;editRegions=false;dragging=-1;
            pictureWorkspace=!pictureWorkspace;
            message=pictureWorkspace?"Cross-section inspection. F2 returns to the simulator.":"Scientific workspace. F2 opens optional cross-section inspection.";
            break;
        case Action::Checkpoint:running=false;editMask=false;
            try{message=session.captureAfterEtch()?"After-etch checkpoint frozen. Choose continuous film and inspect the regional readout.":"Checkpoint requires etch-only history; one capture per trial.";}catch(const std::exception& e){message=e.what();}break;
        case Action::Regions:running=false;editMask=false;editRegions=!editRegions;
            if(editRegions&&!enableRegionEditing(session)){
                editRegions=false;message="Split edit requires three adjacent regions. Choose thirds explicitly; current windows retained.";
            }else message=editRegions?"Click nearest boundary on the reference image to adjust region split.":"Region edit off.";break;
        case Action::Compare:compareEtched=!compareEtched;break;
        case Action::Detail:if(session.afterEtch()){
            detail=(detail+1)%workflowDetailCount;
            message="Regional view: "+std::string(workflowDetailName(detail));
            if(detail==workflowAccess||detail==workflowClosure)message+=" | Orthogonal Empty paths to top image edge; virtual cells only, not physical porosity.";
        }else message="Freeze after etch to inspect details.";break;
        case Action::Run:
            editMask=false;editRegions=false;
            if(session.sequence()){
                if(running){session.pauseSequence();running=false;}
                else running=session.resumeSequence();
                message=session.sequenceText();
            }else{running=!running;message=running?"Running normalized steps.":"Paused.";}
            break;
        case Action::Step:
            running=false;
            if(session.sequence()){
                if(session.resumeSequence()){advance();session.pauseSequence();}
                message=session.sequenceText();
            }else advance();
            break;
        case Action::Reset:chamberScroll=0;running=false;editMask=false;editRegions=false;session.reset();cardPlan.clear();pairedPictures.clear();message="Reference restored; source stock and history reset.";break;
        case Action::EditMask:running=false;editRegions=false;
            editMask=session.canEditMask()&&!editMask;if(editMask)pairedPictures.clear();message=editMask?"Mask edit: click a reference column to toggle its row-17 mask.":"Mask edit off (only fresh layered specimens).";break;
        case Action::DamageOverlay:damageOverlay=!damageOverlay;break;
        case Action::FilmPatches:filmPatches.toggle();if(filmPatches.enabled()){pairedPictures.clear();pictureChanges.disable();}message=filmPatches.enabled()?"Film picture patches: click committed live Film to inspect; original-coordinate counts, pending excluded.":"Film picture patch view off.";break;
        case Action::PictureChanges:
            pictureChanges.toggle();
            if(pictureChanges.enabled()){pairedPictures.clear();if(filmPatches.enabled())filmPatches.toggle();}
            message=pictureWorkspace?(pictureChanges.enabled()?"Changes highlighted on the right. Turn off to see regular colours.":"Regular colours restored."):(pictureChanges.enabled()?"Committed colour changes in active windows; hover a live cell for its whole snapshot group.":"Picture change view off.");
            break;
        case Action::Endpoint:running=false;editMask=false;
            try{auto e=session.runPolishEndpoint();message=std::string(e.reached?"Endpoint reached: ":"Endpoint not reached: ")+std::to_string(e.accepted)+" / "+std::to_string(e.target)+" cells; emitted "+std::to_string(e.emitted)+".";}catch(const std::exception& e){message=e.what();}break;
        default:break;
        }
    }
};
struct Button { RECT box; Action action; const char* label; };
struct Layout {
    std::vector<Button> btn;
    RECT bars[3], original{}, current{}, originalImage{}, currentImage{}, chamber{}, chamberClip{}, chamberContent{}, chamberUp{}, chamberDown{}, readouts{};
    ChamberViewport viewport{};
};
RECT box(int x,int y,int w,int h){return {x,y,x+w,y+h};}
int width(RECT r){return r.right-r.left;}int height(RECT r){return r.bottom-r.top;}
bool contains(RECT r,int x,int y){return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;}
RECT fit(RECT card,const Section& s){
    const int availW=std::max(1,width(card)-20),availH=std::max(1,height(card)-84);
    const double scale=std::min(double(availW)/s.width,double(availH)/s.height);
    const int w=std::max(1,int(s.width*scale)),h=std::max(1,int(s.height*scale));
    return box(card.left+(width(card)-w)/2,card.top+32+(availH-h)/2,w,h);
}
bool pictureWorkspaceCanDraw(const App& a){
    // Same fresh eligibility as FreshPictureDraft::begin; no snapshot needed to draw the shell.
    const auto& s=a.session;
    return !s.sequence()&&!s.pendingSurface()&&!s.lab().tick()&&!s.afterEtch()&&s.lab().reference().damage.empty();
}
Layout pictureWorkspaceLayout(const App& a,int w,int h){
    Layout l;
    l.btn.push_back({box(w-330,12,140,32),Action::BeginnerGuide,"Model guide [F1]"});
    l.btn.push_back({box(w-185,12,165,32),Action::WorkspaceView,"Simulator [F2]"});
    int x=20;
    auto add=[&](int n,Action action,const char* label){l.btn.push_back({box(x,72,n,36),action,label});x+=n+10;};
    add(148,Action::FreshPicture,"Edit section");add(100,Action::Open,"Open saved");add(100,Action::Save,"Save current");
    add(148,Action::PictureChanges,a.pictureChanges.enabled()?"Changes on [C]":"Show changes [C]");
    const int paneW=(w-54)/2,paneH=std::max(180,h-304);
    l.original=box(20,174,paneW,paneH);l.current=box(34+paneW,174,paneW,paneH);
    l.originalImage=fit(l.original,a.session.lab().reference());l.currentImage=fit(l.current,a.session.lab().section());
    l.readouts=box(20,l.current.bottom+10,w-40,112);
    return l;
}
std::pair<const char*,const char*> dashboardRowLabels(Action page){
    switch(page){
    case Action::DashboardSpecimens:return {"Reference","Geometry"};
    case Action::DashboardProcesses:return {"Removal / polish","Film / variants"};
    case Action::DashboardField:return {"Field model","Inspection"};
    case Action::DashboardDiagnostics:return {"Observation","Measurement"};
    case Action::DashboardWorkflow:return {"Experiments","History"};
    default:return {"",""};
    }
}
const char* dashboardHint(Action page){
    switch(page){
    case Action::DashboardSpecimens:return "Starting material geometry";
    case Action::DashboardProcesses:return "Select qualitative model assumptions";
    case Action::DashboardField:return "Modeled transport weights";
    case Action::DashboardDiagnostics:return "Inspect committed lattice cell quantities";
    case Action::DashboardWorkflow:return "Existing experiment states and history";
    default:return "";
    }
}
Layout dashboardLayout(const App& a,int w,int h){
    Layout l;int x=20,y=68;
    l.btn.push_back({box(w-310,10,140,28),Action::BeginnerGuide,"Model guide [F1]"});
    l.btn.push_back({box(w-160,10,140,28),Action::WorkspaceView,"Sections [F2]"});
    auto add=[&](int n,Action action,const char* label){l.btn.push_back({box(x,y,n,28),action,label});x+=n+6;};
    add(100,Action::Run,a.running?"Pause [Space]":"Run [Space]");add(73,Action::Step,"Step [N]");
    add(78,Action::Reset,"Reset [R]");add(65,Action::Save,"Save");add(65,Action::Open,"Open");
    x=20;y=100;
    add(145,Action::DashboardSpecimens,"01  Specimens");
    add(145,Action::DashboardProcesses,"02  Processes");
    add(145,Action::DashboardField,"03  Field");
    add(145,Action::DashboardDiagnostics,"04  Diagnostics");
    add(145,Action::DashboardWorkflow,"05  Workflow");
    x=136;y=132;
    auto second=[&](){x=136;y=164;};
    switch(a.dashboardPage){
    case Action::DashboardSpecimens:
        add(80,Action::InP,"InP ridge");add(90,Action::Mesa,"GaN mesa");add(94,Action::Sealed,"GaN sealed");
        add(112,Action::SiCDamaged,"SiC damaged");add(83,Action::SiCClean,"SiC clean");add(89,Action::SiCSealed,"SiC sealed");
        add(104,Action::Trench,"Si trenches");add(95,Action::SealedTrench,"Si sealed");
        second();add(90,Action::Coating,"Coating");add(151,Action::NanoSeeded,"Nano seeded sample");add(160,Action::NanoUnseeded,"Unseeded control");
        add(118,Action::BeamSample,"Beam terrace");add(95,Action::EditMask,"Mask edit");add(102,Action::FreshPicture,"Edit section");break;
    case Action::DashboardProcesses:
        add(115,Action::RefEtch,"Reference etch");add(117,Action::ICP,"Cobra ICP-RIE");add(115,Action::RIE,"Capacitive RIE");
        add(110,Action::PE,"Capacitive PE");add(100,Action::DRIE,"Cyclic DRIE");add(111,Action::PolishOrd,"Ordinary SiC");add(121,Action::PolishSel,"Selective PPDE");
        second();add(120,Action::Unprotected,"Unprotected");add(95,Action::Smooth,"Straight-ray");
        add(105,Action::Film,"Reference film");add(72,Action::PECVD,"PECVD");add(74,Action::ICPCVD,"ICPCVD");
        add(56,Action::ALD,"ALD");add(92,Action::NanoCVD,"NanoCVD");add(99,Action::IBE,"IBE removal");add(99,Action::IBD,"IBD transfer");break;
    case Action::DashboardField:
        add(83,Action::FieldOff,"Field off");add(70,Action::FieldDome,"Dome");add(70,Action::FieldPlate,"Plate");
        add(70,Action::FieldCloud,"Cloud");add(70,Action::FieldSpot,"Spot");
        second();add(112,Action::Detail,"Next detail");add(106,Action::ExportReport,"Report CSV");break;
    case Action::DashboardDiagnostics:
        add(102,Action::Compare,a.compareEtched?"Show original":"Show etched");add(118,Action::Checkpoint,"Freeze after etch");
        add(104,Action::DamageOverlay,a.damageOverlay?"Damage on":"Damage off");
        add(110,Action::PictureChanges,a.pictureChanges.enabled()?"Changes on [C]":"Changes [C]");
        add(105,Action::FilmPatches,a.filmPatches.enabled()?"Patches on":"Film patches");
        add(88,Action::PictureEdges,"Edges [E]");add(98,Action::PictureColumn,"Column [T]");add(95,Action::PictureMotif,"Motif [J]");
        second();add(95,Action::Regions,"Edit regions");add(100,Action::LayoutWhole,"Use whole");add(104,Action::LayoutThirds,"Use thirds");
        add(134,Action::LayoutBands,"Use visible bands");add(108,Action::PairedPictures,a.pairedPictures.enabled()?"Pair on":"Pair windows");
        add(102,Action::Endpoint,"+300 cells");add(102,Action::Detail,"Next detail");add(100,Action::ExportReport,"Report CSV");break;
    case Action::DashboardWorkflow:
        add(132,Action::Sequence,"Virtual sequence");add(120,Action::Gallery,"Layer gallery");add(134,Action::ExperimentCard,"Experiment card");
        add(158,Action::CoatingObservation,"Coating observation");
        second();add(139,Action::ActivityChronicle,"Activity chronicle");add(122,Action::CompareSaves,"Compare saves");break;
    default:break;
    }
    const int col=(w-60)/3;
    for(int i=0;i<3;i++)l.bars[i]=box(22+i*(col+10),217,col-4,15);
    const int chamberW=250,paneW=(w-64-chamberW)/2,paneH=std::max(150,h-262-(a.session.afterEtch()?210:137));
    l.original=box(20,262,paneW,paneH);l.current=box(32+paneW,262,paneW,paneH);
    l.chamber=box(44+paneW*2,262,chamberW,paneH);
    const auto* field=a.session.field();
    const auto* nano=a.session.nanoGrowth();
    l.viewport=chamberViewport(paneH,chamberContentHeight(a.session.mode(),
        field?int(field->spec.radius)*2+1:0,nano?int(nano->seeds().size()):0),a.chamberScroll);
    l.chamberClip=box(l.chamber.left,l.chamber.top,chamberW,l.viewport.visibleHeight);
    l.chamberContent=box(l.chamber.left,l.chamber.top-l.viewport.offset,chamberW,l.viewport.contentHeight);
    if(l.viewport.scrollable()){
        l.chamberUp=box(l.chamber.right-112,l.chamberClip.bottom+2,56,24);
        l.chamberDown=box(l.chamber.right-56,l.chamberClip.bottom+2,56,24);
    }
    l.originalImage=fit(l.original,a.session.lab().reference());l.currentImage=fit(l.current,a.session.lab().section());
    l.readouts=box(20,l.current.bottom+10,w-40,a.session.afterEtch()?190:116);
    return l;
}
Layout layout(const App& a,int w,int h){
    if(a.pictureWorkspace)return pictureWorkspaceLayout(a,w,h);
    if(dashboardAction(a.dashboardPage))return dashboardLayout(a,w,h);
    Layout l;int x=20,y=68;
    l.btn.push_back({box(w-310,10,140,28),Action::BeginnerGuide,"Model guide [F1]"});
    l.btn.push_back({box(w-160,10,140,28),Action::WorkspaceView,"Sections [F2]"});
    auto add=[&](int n,Action action,const char* label){l.btn.push_back({box(x,y,n,28),action,label});x+=n+6;};
    add(100,Action::Run,a.running?"Pause [Space]":"Run [Space]");add(73,Action::Step,"Step [N]");
    add(78,Action::Reset,"Reset [R]");add(65,Action::Save,"Save");add(65,Action::Open,"Open");
    x+=16;add(70,Action::InP,"InP ridge");add(86,Action::Mesa,"GaN mesa");add(92,Action::Sealed,"GaN sealed");add(108,Action::SiCDamaged,"SiC damaged");add(72,Action::SiCClean,"SiC clean");add(80,Action::SiCSealed,"SiC sealed");add(78,Action::EditMask,"Mask edit");
    x=20;y=100;add(117,Action::RefEtch,"Reference etch");add(133,Action::ICP,"Cobra ICP-RIE");
    add(123,Action::RIE,"Capacitive RIE");add(122,Action::PE,"Capacitive PE");add(112,Action::Film,"Reference film");add(116,Action::PolishOrd,"Ordinary SiC");add(128,Action::PolishSel,"Selective PPDE");add(102,Action::Endpoint,"+300 cells");add(96,Action::DamageOverlay,a.damageOverlay?"Damage on":"Damage off");
    x=20;y=132;add(110,Action::Trench,"Si trenches");add(110,Action::SealedTrench,"Si sealed");x+=16;add(128,Action::DRIE,"Cyclic DRIE");add(154,Action::Unprotected,"Unprotected etch");add(122,Action::Smooth,"Straight-ray");add(90,Action::Coating,"Coating");add(74,Action::PECVD,"PECVD");add(77,Action::ICPCVD,"ICPCVD");add(66,Action::ALD,"ALD");add(110,Action::PictureChanges,a.pictureChanges.enabled()?"Changes on [C]":"Changes [C]");
    x=20;y=164;add(150,Action::NanoSeeded,"Nano seeded sample");add(165,Action::NanoUnseeded,"Nano unseeded control");add(111,Action::NanoCVD,"NanoCVD");add(125,Action::BeamSample,"Beam terrace");add(95,Action::IBE,"IBE removal");add(95,Action::IBD,"IBD transfer");add(142,Action::Sequence,"Virtual sequence");add(106,Action::Gallery,"Layer gallery");add(78,Action::PictureEdges,"Edges [E]");
    x=20;y=196;add(72,Action::FieldOff,"Field off");add(60,Action::FieldDome,"Dome");add(60,Action::FieldPlate,"Plate");add(60,Action::FieldCloud,"Cloud");add(55,Action::FieldSpot,"Spot");add(118,Action::Checkpoint,"Freeze after etch");add(98,Action::Regions,"Edit regions");add(102,Action::Compare,a.compareEtched?"Show original":"Show etched");
    add(100,Action::Detail,"Next detail");add(106,Action::ExportReport,"Report CSV");add(112,Action::FilmPatches,a.filmPatches.enabled()?"Patches on":"Film patches");add(112,Action::FreshPicture,"Edit section");
    x=20;y=228;add(124,Action::LayoutWhole,"Use whole");add(126,Action::LayoutThirds,"Use thirds");add(142,Action::LayoutBands,"Use visible bands");add(138,Action::ExperimentCard,"Experiment card");add(166,Action::CoatingObservation,"Coating observation");add(142,Action::ActivityChronicle,"Activity chronicle");add(130,Action::CompareSaves,"Compare saves");add(106,Action::PairedPictures,a.pairedPictures.enabled()?"Pair on":"Pair windows");
    l.btn.push_back({box(w-244,258,108,20),Action::PictureMotif,"Motif [J]"});
    l.btn.push_back({box(w-128,258,108,20),Action::PictureColumn,"Column [T]"});
    const int col=(w-60)/3;
    for(int i=0;i<3;i++)l.bars[i]=box(22+i*(col+10),301,col-4,15);
    const int chamberW=250,paneW=(w-64-chamberW)/2,paneH=std::max(150,h-346-(a.session.afterEtch()?210:137));
    l.original=box(20,341,paneW,paneH);l.current=box(32+paneW,341,paneW,paneH);
    l.chamber=box(44+paneW*2,341,chamberW,paneH);
    const auto* field=a.session.field();
    const auto* nano=a.session.nanoGrowth();
    l.viewport=chamberViewport(paneH,chamberContentHeight(a.session.mode(),
        field?int(field->spec.radius)*2+1:0,nano?int(nano->seeds().size()):0),a.chamberScroll);
    l.chamberClip=box(l.chamber.left,l.chamber.top,chamberW,l.viewport.visibleHeight);
    l.chamberContent=box(l.chamber.left,l.chamber.top-l.viewport.offset,chamberW,l.viewport.contentHeight);
    if(l.viewport.scrollable()){
        l.chamberUp=box(l.chamber.left,l.chamberClip.bottom+2,56,24);
        l.chamberDown=box(l.chamber.right-56,l.chamberClip.bottom+2,56,24);
    }
    l.originalImage=fit(l.original,a.session.lab().reference());l.currentImage=fit(l.current,a.session.lab().section());
    l.readouts=box(20,l.current.bottom+10,w-40,a.session.afterEtch()?190:116);
    return l;
}
void fill(HDC dc,RECT r,COLORREF c){HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
void lineText(HDC dc,RECT r,const std::string& text,COLORREF c){
    SetTextColor(dc,c);SetBkMode(dc,TRANSPARENT);
    DrawTextA(dc,text.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
}
void bordered(HDC dc,RECT r,COLORREF c){fill(dc,r,edge);++r.left;++r.top;--r.right;--r.bottom;fill(dc,r,c);}
const char* matName(Material m){
    static const char* names[]={"Empty","InP","Protected mask","Film","SiC","GaN","AlGaN","Si"};
    return names[static_cast<unsigned>(m)];
}
COLORREF matColor(Material m){
    static constexpr COLORREF colors[]={RGB(12,16,24),RGB(40,131,142),RGB(212,172,84),RGB(179,130,222),
        RGB(100,145,154),RGB(46,154,105),RGB(50,122,103),RGB(118,124,152)};
    return colors[static_cast<unsigned>(m)];
}
void pixels(HDC dc,RECT r,const Section& s,bool overlay,const processes::FilmPatchView* patches=nullptr,std::size_t selected=0,const processes::PairedPictureView* pairs=nullptr,const PictureChangeInspection* changes=nullptr){
    std::vector<std::uint32_t> image(s.cells.size());
    static constexpr COLORREF patchColors[]={RGB(179,130,222),RGB(99,199,212),RGB(233,160,115),RGB(155,208,134),RGB(220,135,175),RGB(144,165,237)};
    const bool show=patches&&patches->width==s.width&&patches->height==s.height&&patches->labels.size()==s.cells.size();
    static constexpr COLORREF pairColors[]={RGB(78,153,107),RGB(236,178,72),RGB(77,206,218),RGB(189,133,224)};
    const bool paired=pairs&&pairs->height==s.height&&pairs->right.end<=s.width;
    for(std::size_t i=0;i<s.cells.size();i++){
        auto c=matColor(s.cells[i]);if(overlay&&!s.damage.empty()&&s.damage[i]){const unsigned d=s.damage[i];c=RGB((GetRValue(c)*(255-d)+242*d)/255,(GetGValue(c)*(255-d)+82*d)/255,(GetBValue(c)*(255-d)+51*d)/255);}if(show&&s.cells[i]==Material::Film&&patches->labels[i]){
            const auto id=patches->labels[i];c=(id==selected)?RGB(255,235,112):patchColors[(id-1)%std::size(patchColors)];
        }
        // Only the explicitly paired windows replace their material colours.
        if(paired)if(const auto mapped=PairedPictureInspection::coordinateAt(*pairs,int(i%s.width),int(i/s.width))){
            const auto cls=static_cast<unsigned>(pairs->pairs[mapped->index].equality);
            if(cls<std::size(pairColors))c=pairColors[cls];
        }
        if(changes){
            switch(changes->classification(i)){
            case PictureChangeClass::Removed:c=RGB(255,96,105);break;
            case PictureChangeClass::Added:c=RGB(77,218,230);break;
            case PictureChangeClass::Replaced:c=RGB(250,201,84);break;
            default:break;
            }
        }
        image[i]=(GetRValue(c)<<16)|(GetGValue(c)<<8)|GetBValue(c);
    }
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=s.width;bi.bmiHeader.biHeight=-s.height;bi.bmiHeader.biPlanes=1;
    bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    SetStretchBltMode(dc,COLORONCOLOR);
    StretchDIBits(dc,r.left,r.top,width(r),height(r),0,0,s.width,s.height,image.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
}
void legend(HDC dc,RECT card,const Section& s,bool overlay){
    const auto counts=s.count();int x=card.left+10,y=card.bottom-42;
    for(unsigned i=0;i<material_count;i++)if(counts[i]){
        if(x+82>card.right){x=card.left+10;y+=18;}
        const auto m=static_cast<Material>(i);fill(dc,box(x,y+3,10,10),matColor(m));
        lineText(dc,box(x+13,y,74,16),m==Material::Mask?"Mask":matName(m),muted);x+=82;
    }
    if(!s.damage.empty()&&overlay){const int yy=card.bottom-21;fill(dc,box(card.left+10,yy+4,12,12),matColor(Material::SiC));fill(dc,box(card.left+25,yy+4,12,12),RGB(170,114,100));fill(dc,box(card.left+40,yy+4,12,12),RGB(242,82,51));lineText(dc,box(card.left+58,yy,width(card)-68,20),"Stored damage: 0 to 255 severity",muted);}
}
RECT fieldMap(RECT card,const processes::Field& f){
    const int span=int(f.spec.radius)*2+1;
    const int unit=std::max(1,std::min(width(card)-24,height(card)-300)/span);
    const int size=unit*span;
    return box(card.left+(width(card)-size)/2,card.top+31,size,size);
}
void chamber(HDC dc,RECT card,const Session& s){
    if(auto f=s.field()){
        bordered(dc,card,panel);lineText(dc,box(card.left+10,card.top+5,width(card)-20,22),std::string("FIELD DIAGNOSTIC / ")+fieldName(f->spec.family),ink);
        const int span=int(f->spec.radius)*2+1,r=f->spec.radius;
        const auto map=fieldMap(card,*f);
        const int size=width(map),unit=size/span,left=map.left,top=map.top;
        std::uint64_t peak=0;for(auto q:f->sites)peak=std::max(peak,q.retained);
        for(auto q:f->sites){
            unsigned v=peak?unsigned(q.retained*210/peak):0;
            fill(dc,box(left+(q.x+r)*unit,top+(q.y+r)*unit,unit,unit),RGB(v/3,20+v,30+v));
        }
        const auto mark=[&](int x,int y,COLORREF c){int xx=left+(x+r)*unit,yy=top+(y+r)*unit;fill(dc,box(xx,yy,unit,unit),c);};
        mark(f->spec.sourceX,f->spec.sourceY,RGB(255,215,88));
        if(f->spec.sinkWeight)mark(f->spec.sinkX,f->spec.sinkY,RGB(240,88,185));
        const int y=top+size+6,w=width(card)-20;
        lineText(dc,box(card.left+10,y,w,22),"Source "+std::to_string(f->source)+" / sink "+std::to_string(f->sink),ink);
        lineText(dc,box(card.left+10,y+22,w,22),"Retained "+std::to_string(f->retained),muted);
        lineText(dc,box(card.left+10,y+44,w,22),"L/N/R "+std::to_string(f->directions[0])+"/"+std::to_string(f->directions[1])+"/"+std::to_string(f->directions[2]),muted);
        lineText(dc,box(card.left+10,y+66,w,22),"Section input L/N/R",accent);
        const auto& columns=s.fieldColumns();
        std::uint64_t columnPeak=0;for(auto col:columns)columnPeak=std::max(columnPeak,weightSum(col));
        const int gx=card.left+10,gy=y+94,gh=32;
        fill(dc,box(gx,gy,w,gh),RGB(15,19,26));
        if(columnPeak)for(std::size_t i=0;i<columns.size();++i){
            const int x0=gx+int(i*w/columns.size()),x1=gx+int((i+1)*w/columns.size());
            int bottom=gy+gh;const COLORREF colors[]={RGB(104,167,235),RGB(85,218,165),RGB(244,176,86)};
            std::uint64_t sum=0;for(unsigned d=0;d<3;++d){
                sum+=columns[i][d];const int t=gy+gh-int(sum*gh/columnPeak);
                if(t<bottom&&x1>x0)fill(dc,box(x0,t,x1-x0,bottom-t),colors[d]);
                bottom=t;
            }
        }
        const auto projection=observeFieldProjection(s);
        int yy=gy+gh+4;
        auto row=[&](std::string msg){lineText(dc,box(gx,yy,w,20),msg,muted);yy+=20;};
        row("Blue L / green N / amber R");
        for(std::size_t i=0;i<projection.regions.size();++i){
            const auto b=s.regions()[i];
            row("["+std::to_string(b.begin)+","+std::to_string(b.end)+") "+projectedWeights(projection.regions[i]));
        }
        row("Other "+projectedWeights(projection.unassigned));
        row(weightSum(projection.total)?"Input weights, not arrivals":"Dark: no projected weight");
        return;
    }
    bordered(dc,card,panel);const auto m=s.mode();
    lineText(dc,box(card.left+10,card.top+5,width(card)-20,23),"VIRTUAL CHAMBER",ink);
    if(beamMode(m)){
        int yy=card.top+39;
        auto row=[&](std::string msg,COLORREF color=muted){lineText(dc,box(card.left+10,yy,width(card)-20,20),msg,color);yy+=20;};
        row(m==Mode::BeamEtch?"Virtual sample removal":"Separate donor transfer",accent);
        if(auto b=s.beamExchange()){
            auto c=s.beamControls();auto d=b->ledger();std::uint64_t donor=0;for(auto v:b->target())donor+=v;
            row("Source / donor left "+std::to_string(b->remaining())+" / "+std::to_string(donor));
            row("Lattice tilt "+std::to_string(c.tilt)+(c.facesSample?" toward sample":" toward wall"));
            row("Issued "+std::to_string(d.issued));
            row("Removed / deposited "+std::to_string(d.removed)+" / "+std::to_string(d.deposited));
            row("Shadow / wall / escape");row(std::to_string(d.blocked)+" / "+std::to_string(d.wall)+" / "+std::to_string(d.escaped));
            row("Donor released "+std::to_string(d.targetReleased));
            row("Target off / empty "+std::to_string(d.targetOff)+" / "+std::to_string(d.targetEmpty));
            row(b->balanced()?"Balanced virtual ledger":"UNBALANCED",ink);
        }row("No real machine settings");return;
    }
    if(m==Mode::NanoCVD){
        int yy=card.top+39;
        auto row=[&](std::string msg,COLORREF color=muted){lineText(dc,box(card.left+10,yy,width(card)-20,20),msg,color);yy+=22;};
        row("Patterned growth proxy",accent);
        row(s.nanoShape()==processes::NanoShape::Axial?"Axial / narrow":"Fanned / lateral",ink);
        if(auto g=s.nanoGrowth()){
            row("Precursor remaining "+std::to_string(g->remaining()));auto d=g->ledger();
            row("Emitted / grown / unused");row(std::to_string(d.emitted)+" / "+std::to_string(d.deposited)+" / "+std::to_string(d.unused));
            row("Site: cells / height / width",ink);unsigned i=0;
            for(auto v:g->metrics())row(std::to_string(++i)+": "+std::to_string(v.occupied)+" / "+std::to_string(v.height)+" / "+std::to_string(v.width));
            if(g->seeds().empty())row("No seed sites - control");
        }
        row("Film = illustrative ZnO");return;
    }
    if(depositionMode(m)){
        int yy=card.top+40;
        auto row=[&](std::string msg,COLORREF color=muted){lineText(dc,box(card.left+10,yy,width(card)-20,20),msg,color);yy+=24;};
        row(m==Mode::PECVD?"Parallel plate virtual source":m==Mode::ICPCVD?"Remote inductive source":"Cyclic surface-site model",accent);
        if(m==Mode::ALD){
            row(std::string("Next: ")+surfacePhaseName(s.surfacePhase()),ink);
            row("Committed cycles "+std::to_string(s.lab().surfaceCycles()));
            row("A / B stock "+std::to_string(s.surfaceRemainingA())+" / "+std::to_string(s.surfaceRemainingB()));
            if(auto p=s.pendingSurface()){
                row("Activated / converted "+std::to_string(p->activated())+" / "+std::to_string(p->converted()));
                row("Emitted A / B "+std::to_string(p->ledgerA().emitted)+" / "+std::to_string(p->ledgerB().emitted));
            }
            row("Film commits after Purge B");row("One cell per exposed site/cycle");
        }else{auto p=s.profile();row("Direct share "+std::to_string(p.directFraction)+"%");row("Spread D/N "+std::to_string(p.directSpread)+"/"+std::to_string(p.neutralSpread));row("Continuous finite film stock");}
        if(s.lab().reference()==examples::coatingTopography()){
            auto f=examples::measureCoating(s.lab().reference(),s.lab().section());
            row("Film upper/wall/floor",ink);row(std::to_string(f.upper)+" / "+std::to_string(f.wall)+" / "+std::to_string(f.floor));row("Enclosed "+std::to_string(f.enclosed));
        }
        row("Qualitative model only");return;
    }
    if(deepMode(m)){
        const auto c=s.deepCursor(); auto p=s.profile();
        int yy=card.top+40;
        auto row=[&](std::string msg,COLORREF color=muted){lineText(dc,box(card.left+10,yy,width(card)-20,20),msg,color);yy+=23;};
        row("Estrelas-inspired virtual proxy",accent);
        row(std::string("Next: ")+phaseName(c.phase)+" "+std::to_string(c.phaseTick)+"/"+std::to_string(s.deepPhaseLimit()),ink);
        row("Completed cycles "+std::to_string(c.completedCycles));
        row("Direct share "+std::to_string(p.directFraction)+"%");
        row("Model ticks C/C/R: 2/4/6");
        if(auto d=s.trenchMetrics()){
            row("Si loss "+std::to_string(d->siRemoved)+" / mask loss "+std::to_string(d->maskLost),ink);
            row("Film retained "+std::to_string(d->retainedFilm));
            row("Side/floor film "+std::to_string(d->sidewallFilm)+"/"+std::to_string(d->floorFilm));
            for(unsigned i=0;i<2;i++){
                const auto& f=d->feature[i];row(std::string(i?"Wide":"Narrow")+" depth "+std::to_string(f.depth)+" / width "+std::to_string(f.maximumWidth));
                row("Under mask "+std::to_string(f.underMaskRemoved)+" / turns "+std::to_string(f.edgeTurns));
            }
        }
        return;
    }
    if(polishMode(m)){
        auto p=s.profile();
        lineText(dc,box(card.left+10,card.top+41,width(card)-20,23),m==Mode::PolishSelective?"PPDE-inspired preference":"Ordinary SiC control",accent);
        lineText(dc,box(card.left+10,card.top+68,width(card)-20,20),"Matched transport law",ink);
        lineText(dc,box(card.left+10,card.top+93,width(card)-20,20),"Base acceptance "+std::to_string(p.etchYield[static_cast<unsigned>(Material::SiC)])+"%",muted);
        lineText(dc,box(card.left+10,card.top+117,width(card)-20,20),"Damage bonus "+std::to_string(p.damageBonus[static_cast<unsigned>(Material::SiC)])+"%",muted);
        lineText(dc,box(card.left+10,card.top+141,width(card)-20,20),"Direct share "+std::to_string(p.directFraction)+"%",muted);
        lineText(dc,box(card.left+10,card.top+165,width(card)-20,20),"Spread D/N "+std::to_string(p.directSpread)+"/"+std::to_string(p.neutralSpread),muted);
        lineText(dc,box(card.left+10,card.top+193,width(card)-20,20),"+300: exact removal endpoint",ink);
        lineText(dc,box(card.left+10,card.top+218,width(card)-20,20),"Reset for matched specimen/seed",muted);
        lineText(dc,box(card.left+10,card.top+246,width(card)-20,20),"No calibrated process settings",muted);
        return;
    }
    if(!named(m)){
        lineText(dc,box(card.left+10,card.top+43,width(card)-20,22),"Reference transport only",accent);
        lineText(dc,box(card.left+10,card.top+68,width(card)-20,22),"No chamber topology assigned",muted);
        lineText(dc,box(card.left+10,card.top+93,width(card)-20,22),m==Mode::ReferenceDeposit?"Finite generic film source":"Finite reference etchant",muted);
        return;
    }
    const auto mode=processMode(m);const auto& t=processes::tool(mode);auto c=s.effectiveControls();auto p=s.profile();
    const int side=std::max(80,std::min(width(card)-24,height(card)-151));
    const RECT region=box(card.left+(width(card)-side)/2,card.top+33,side,side);
    using processes::ChamberRole;using processes::DriveRole;
    for(auto part:processes::schematic(mode)){
        auto r=box(region.left+int(part.x)*side/100,region.top+int(part.y)*side/100,std::max(1,int(part.width)*side/100),std::max(1,int(part.height)*side/100));
        if(part.role==ChamberRole::Envelope){bordered(dc,r,bg);continue;}
        COLORREF color=edge;
        if(part.role==ChamberRole::Wafer)color=matColor(Material::GaN);
        else if(part.role==ChamberRole::ObservationPlane)color=muted;
        else if(part.drive!=DriveRole::Passive){
            const auto strength=part.drive==DriveRole::IndependentBias?c.bias:c.source;
            color=RGB(40+strength,70+strength,81+strength);
        }else if(part.role==ChamberRole::UpperPlate||part.role==ChamberRole::LowerPlate)color=RGB(93,105,117);
        bordered(dc,r,color);
        if(part.drive!=DriveRole::Passive&&height(r)>=17)lineText(dc,r,part.drive==DriveRole::IndependentBias?"BIAS":part.drive==DriveRole::Source?"SOURCE":"DRIVE",ink);
    }
    int yy=region.bottom+4;
    lineText(dc,box(card.left+10,yy,width(card)-20,20),std::string(t.driveLabel)+" "+std::to_string(c.source)+"%",accent);yy+=20;
    lineText(dc,box(card.left+10,yy,width(card)-20,20),m==Mode::CobraICP?"Independent lower bias "+std::to_string(c.bias)+"%":m==Mode::CapacitiveRIE?"Lower source/bias coupled":"Upper drive; passive wafer support",muted);yy+=20;
    lineText(dc,box(card.left+10,yy,width(card)-20,20),"Direct share "+std::to_string(p.directFraction)+"%",ink);yy+=20;
    lineText(dc,box(card.left+10,yy,width(card)-20,20),"Spread D/N "+std::to_string(p.directSpread)+"/"+std::to_string(p.neutralSpread),muted);yy+=20;
    lineText(dc,box(card.left+10,yy,width(card)-20,20),"Teal wafer / gray support",muted);
}
// Visual comparison only: exact stored colour IDs. Different grids do
// not invent a positional correspondence.
struct WorkspacePictureComparison {
    bool aligned=false, linked=false;
    int x=0,y=0;
    std::size_t changed=0;
    Material before{},after{};
};
WorkspacePictureComparison workspacePictureComparison(const Section& before,const Section& after,
                                                       RECT left,RECT right,int mx,int my){
    WorkspacePictureComparison c;
    c.aligned=before.width==after.width&&before.height==after.height&&before.cells.size()==after.cells.size();
    if(!c.aligned||before.width<=0||before.height<=0)return c;
    for(std::size_t i=0;i<before.cells.size();++i)c.changed+=before.cells[i]!=after.cells[i];
    RECT hovered{};
    if(contains(left,mx,my))hovered=left;
    else if(contains(right,mx,my))hovered=right;
    else return c;
    if(width(hovered)<=0||height(hovered)<=0)return c;
    c.x=(mx-hovered.left)*before.width/width(hovered);
    c.y=(my-hovered.top)*before.height/height(hovered);
    c.before=before.at(c.x,c.y);c.after=after.at(c.x,c.y);c.linked=true;
    return c;
}
// Paired notches stay strictly outside the picture: no source pixels change.
void workspacePictureNotches(HDC dc,RECT image,const Section& picture,const WorkspacePictureComparison& c){
    if(!c.linked)return;
    const int x=image.left+(2*c.x+1)*width(image)/(2*picture.width);
    const int y=image.top+(2*c.y+1)*height(image)/(2*picture.height);
    const COLORREF colour=c.before==c.after?accent:RGB(250,201,84);
    fill(dc,box(std::max(int(image.left),x-1),image.top-5,2,4),colour);
    fill(dc,box(image.left-5,std::max(int(image.top),y-1),4,2),colour);
}
void renderPictureWorkspace(HDC dc,const App& a,int w,int h){
    const auto l=pictureWorkspaceLayout(a,w,h);fill(dc,box(0,0,w,h),bg);
    HFONT title=CreateFontA(-25,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    HFONT body=CreateFontA(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    HFONT cardTitle=CreateFontA(-19,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    auto old=SelectObject(dc,title);
    lineText(dc,box(20,9,w-350,35),"SIFTWORKS  /  CROSS-SECTION INSPECTION",ink);
    SelectObject(dc,body);
    lineText(dc,box(20,45,w-40,20),"Material occupancy comparison | 2-D lattice cells | F2 returns to the scientific simulator.",muted);
    const bool canDraw=pictureWorkspaceCanDraw(a);
    for(const auto& b:l.btn){
        const bool disabled=b.action==Action::FreshPicture&&!canDraw;
        const bool primary=b.action==Action::FreshPicture&&canDraw;
        const bool on=b.action==Action::PictureChanges&&a.pictureChanges.enabled();
        bordered(dc,b.box,primary||on?active:panel);auto r=b.box;r.left+=10;
        // Preserve exact labels and disabled-state contrast.
        lineText(dc,r,b.label,disabled?muted:ink);
    }
    const auto status=box(20,120,w-40,42);bordered(dc,status,panel);
    fill(dc,box(status.left+1,status.top+1,4,height(status)-2),accent);
    lineText(dc,box(32,121,w-64,20),canDraw?"UNWORKED REFERENCE  |  Section editing available.":"COMMITTED CROSS-SECTION  |  Edit availability depends on the existing session state.",accent);
    lineText(dc,box(32,140,w-64,20),"The reference and current occupancy are shown side by side. Save/Open preserve the session.",muted);
    const auto& reference=a.session.lab().reference();const auto& current=a.session.lab().section();
    const auto* changes=a.pictureChanges.enabled()?a.pictureChanges.view(a.session):nullptr;
    for(const auto& card:{l.original,l.current})bordered(dc,card,panel);
    SelectObject(dc,cardTitle);
    lineText(dc,box(l.original.left+14,l.original.top+5,width(l.original)-28,26),"REFERENCE / starting occupancy",ink);
    lineText(dc,box(l.current.left+14,l.current.top+5,width(l.current)-28,26),"CURRENT / committed occupancy",ink);
    SelectObject(dc,body);
    // Pure stored palette by default. A requested changes overlay is clearly labelled.
    pixels(dc,l.originalImage,reference,false);
    pixels(dc,l.currentImage,current,false,nullptr,0,nullptr,changes?&a.pictureChanges:nullptr);
    const auto comparison=workspacePictureComparison(reference,current,l.originalImage,l.currentImage,a.mouseX,a.mouseY);
    workspacePictureNotches(dc,l.originalImage,reference,comparison);
    workspacePictureNotches(dc,l.currentImage,current,comparison);
    auto caption=[&](const Section& picture,RECT card,const char* fallback){
        std::string text=std::to_string(picture.width)+" x "+std::to_string(picture.height)+" lattice cells";
        if(comparison.linked){
            text="Cell ("+std::to_string(comparison.x)+", "+std::to_string(comparison.y)+")   |   material "
                +std::string(matName(picture.at(comparison.x,comparison.y)))
                +(comparison.before==comparison.after?"   |   Same":"   |   Changed");
        }else text+="  |  "+std::string(fallback);
        lineText(dc,box(card.left+14,card.bottom-40,width(card)-28,20),text,comparison.linked?ink:muted);
    };
    caption(reference,l.original,"reference material occupancy");
    caption(current,l.current,changes?"change classification":"current material occupancy");
    const std::string diff=comparison.aligned?
        "Whole section: "+std::to_string(comparison.changed)+" / "+std::to_string(reference.cells.size())+" cells differ":
        "Different grid sizes — no linked cell comparison";
    lineText(dc,box(l.original.left+14,l.original.bottom-21,width(l.original)-28,18),diff,
        comparison.changed?RGB(250,201,84):muted);
    if(changes)lineText(dc,box(l.current.left+14,l.current.bottom-21,width(l.current)-28,18),
        "Red: removed  /  Cyan: added  /  Gold: replaced (active windows)",ink);
    else lineText(dc,box(l.current.left+14,l.current.bottom-21,width(l.current)-28,18),
        comparison.linked?"Linked coordinate in reference and current sections.":"Hover either section to compare matching cells.",muted);
    const RECT shelf=l.readouts; bordered(dc,shelf,panel);
    SelectObject(dc,cardTitle);lineText(dc,box(shelf.left+12,shelf.top+5,width(shelf)-24,23),"MATERIAL KEY  /  lattice occupants",ink);SelectObject(dc,body);
    const int column=(width(shelf)-24)/int(material_count);
    for(unsigned i=0;i<material_count;++i){
        const int x=shelf.left+12+int(i)*column,y=shelf.top+31;
        bordered(dc,box(x,y,30,22),matColor(static_cast<Material>(i)));
        lineText(dc,box(x+36,y,column-40,22),std::string(matName(static_cast<Material>(i))),ink);
    }
    lineText(dc,box(shelf.left+12,shelf.top+61,width(shelf)-24,20),"Material occupancy is categorical; a lattice cell is not a calibrated physical length.",muted);
    lineText(dc,box(shelf.left+12,shelf.top+84,width(shelf)-24,20),a.message,ink);
    SelectObject(dc,old);DeleteObject(title);DeleteObject(body);DeleteObject(cardTitle);
}
void render(HDC dc,const App& a,int w,int h){
    if(a.pictureWorkspace){renderPictureWorkspace(dc,a,w,h);return;}
    auto l=layout(a,w,h);fill(dc,box(0,0,w,h),bg);
    const bool dashboard=dashboardAction(a.dashboardPage);
    HFONT normal=CreateFontA(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    HFONT heading=CreateFontA(-24,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    auto old=SelectObject(dc,heading);
    lineText(dc,box(20,8,w-340,31),"SIFTWORKS  /  SEMICONDUCTOR LAB",ink);
    SelectObject(dc,normal);
    const auto& lab=a.session.lab();const auto mode=a.session.mode();const auto c=a.session.effectiveControls();
    lineText(dc,box(20,41,w-40,22),"Qualitative 2-D lattice model | normalized inputs; no equipment calibration | "+lab.reference().specimen,muted);
    const auto& cached=a.readouts.live(a.session);
    const auto& availableLayouts=cached.layouts;
    for(auto b:l.btn){
        const auto* choice=layoutAction(b.action)?findLayout(availableLayouts,layoutKind(b.action)):nullptr;
        bool on=(dashboard&&b.action==a.dashboardPage)||(choice&&sameWindows(a.session.regions(),choice->windows))||(b.action==Action::FieldOff&&!a.session.field())||(a.session.field()&&b.action>=Action::FieldDome&&b.action<=Action::FieldSpot&&static_cast<unsigned>(b.action)-static_cast<unsigned>(Action::FieldDome)==static_cast<unsigned>(a.session.field()->spec.family))||(b.action==Action::Run&&a.running)||(modeAction(b.action)&&selectedMode(b.action)==mode)||(b.action==Action::Regions&&a.editRegions)||(b.action==Action::Checkpoint&&a.session.afterEtch())||(b.action==Action::EditMask&&a.editMask)||(b.action==Action::DamageOverlay&&a.damageOverlay&&!lab.reference().damage.empty())||(b.action==Action::FilmPatches&&a.filmPatches.enabled())||(b.action==Action::PairedPictures&&a.pairedPictures.enabled())||(b.action==Action::PictureChanges&&a.pictureChanges.enabled());
        bool disabled=(layoutAction(b.action)&&!choice)||(b.action>=Action::FieldOff&&b.action<=Action::FieldSpot&&(lab.tick()!=0||(b.action!=Action::FieldOff&&!fieldMode(mode))))||(b.action==Action::EditMask&&!a.session.canEditMask())||(b.action==Action::Endpoint&&!polishMode(mode))||(b.action==Action::DamageOverlay&&lab.reference().damage.empty())||((b.action==Action::Detail||b.action==Action::ExportReport)&&!a.session.afterEtch());
        bordered(dc,b.box,on?active:panel);RECT r=b.box;r.left+=8;lineText(dc,r,b.label,disabled?muted:ink);
    }
    if(dashboard){
        const auto labels=dashboardRowLabels(a.dashboardPage);
        lineText(dc,box(790,100,w-810,28),dashboardHint(a.dashboardPage),muted);
        lineText(dc,box(20,132,112,28),labels.first,accent);
        lineText(dc,box(20,164,112,28),labels.second,accent);
        lineText(dc,box(460,68,w-480,28),"Active model: "+std::string(shortName(mode))+" | "+regionLayoutStatus(a.session,availableLayouts),muted);
    }else lineText(dc,box(20,258,w-276,20),"Regions: "+regionLayoutStatus(a.session,availableLayouts)+
        (findLayout(availableLayouts,WorkflowLayout::TwoVisibleBands)?" | masked two-band layout available":" | visible bands unavailable"),muted);
    const unsigned val[]={c.source,deepMode(mode)?0u:polishMode(mode)?(mode==Mode::PolishSelective?a.session.knobs().bias:0u):c.bias,(polishMode(mode)||deepMode(mode))?0u:c.spread};
    const std::string names[]={named(mode)?std::string(processes::tool(processMode(mode)).driveLabel):"Source (packets)",
        beamMode(mode)?"Aim: <25 target off; <50 wall; else sample":(depositionMode(mode)||mode==Mode::NanoCVD)?"No independent bias":deepMode(mode)?"Phase-specific direction (fixed)":mode==Mode::PolishSelective?"Virtual damage preference":mode==Mode::PolishOrdinary?"No damage preference":mode==Mode::CobraICP?"Independent substrate bias":mode==Mode::CapacitiveRIE?"Coupled bias (derived)":mode==Mode::CapacitivePE?"No independent wafer bias":"Reference bias proxy",
        beamMode(mode)?"Signed lattice tilt (-2 to +2)":mode==Mode::NanoCVD?"Growth shape <50 axial, >=50 fanned":depositionMode(mode)?"Mode-specific access (fixed)":deepMode(mode)?"Phase-specific spread (fixed)":polishMode(mode)?"Transport spread fixed (D/N 8/55)":"Angular spreading"};
    for(int i=0;i<3;i++){
        const auto b=l.bars[i];bool disabled=(i==1&&!biasEditable(mode))||(i==2&&!spreadEditable(mode));
        lineText(dc,box(b.left,b.top-21,width(b),20),names[i]+((deepMode(mode)&&i>0)||(i==2&&polishMode(mode))?std::string{}:"  "+std::to_string(val[i])+"%"),disabled?muted:ink);
        bordered(dc,b,bg);if(val[i])fill(dc,box(b.left+2,b.top+2,(width(b)-4)*static_cast<int>(val[i])/100,height(b)-4),disabled?edge:accent);
    }
    lineText(dc,box(20,dashboard?235:318,w-40,20),a.editRegions?"REGION EDIT: click a column on the left image to move the nearest split.":a.editMask?"MASK EDIT ACTIVE: click a reference column to toggle mask row 17; new trial only.":beamMode(mode)?"Virtual beam; choose fresh terrace, compare source/target off and signed tilt.":mode==Mode::NanoCVD?"Seeded and unseeded trials; amber marks seed locations; Save to resume.":deepMode(mode)?"Source is adjustable; Save and Reset before changing deep-etch mode.":a.session.field()?(lab.tick()==0?"Fresh trial: click disk = source; Shift+click = sink; Ctrl+click = sink off.":"Field snapshot fixed for this modeled trial."):"Normalized model controls; reference and current show categorical material occupancy.",muted);
    bordered(dc,l.original,panel);bordered(dc,l.current,panel);
    const auto* cp=a.session.afterEtch();
    const bool showEtched=cp&&a.compareEtched;
    const auto& reference=showEtched?cp->section():lab.reference();
    lineText(dc,box(l.original.left+10,l.original.top+5,width(l.original)-20,22),a.editMask?"REFERENCE / edit mask":showEtched?"AFTER ETCH / frozen step "+std::to_string(cp->tick()):"REFERENCE / original occupancy",ink);
    const auto* patches=a.filmPatches.view(a.session);
    const auto* selected=patches?a.filmPatches.selected(*patches):nullptr;
    const auto* pairs=a.pairedPictures.view(a.session);
    const bool changes=a.pictureChanges.view(a.session)!=nullptr;
    lineText(dc,box(l.current.left+10,l.current.top+5,width(l.current)-20,22),
        "LIVE / step "+std::to_string(lab.tick())+(patches?" | "+std::to_string(patches->patches.size())+" Film patches"+(patches->pendingSurface?" | pending excluded":""): "")+(pairs?" | paired picture colours":"")+(changes?" | changes vs original":""),ink);
    pixels(dc,l.originalImage,reference,a.damageOverlay);pixels(dc,l.currentImage,lab.section(),a.damageOverlay,patches,selected?selected->id:0,pairs,changes?&a.pictureChanges:nullptr);
    for(auto r:a.session.regions())for(auto im:{l.originalImage,l.currentImage}){
        const int x=im.left+r.begin*width(im)/reference.width;
        const int xx=im.left+r.end*width(im)/reference.width;
        fill(dc,box(x,im.top,2,height(im)),accent);
        fill(dc,box(xx-2,im.top,2,height(im)),accent);
    }
    if(auto g=a.session.nanoGrowth()){
        for(auto seed:g->seeds())for(auto im:{l.originalImage,l.currentImage}){
            const auto& sec=lab.section();
            int xx=im.left+(seed.x*width(im))/sec.width, yy=im.top+(seed.y*height(im))/sec.height;
            int dx=std::max(2,width(im)/sec.width),dy=std::max(2,height(im)/sec.height);
            fill(dc,box(xx,yy,dx,dy),RGB(250,165,45));
        }
    }legend(dc,l.original,reference,a.damageOverlay);legend(dc,l.current,lab.section(),a.damageOverlay);
    const int clip=SaveDC(dc);
    if(clip){
        IntersectClipRect(dc,l.chamberClip.left,l.chamberClip.top,l.chamberClip.right,l.chamberClip.bottom);
        chamber(dc,l.chamberContent,a.session);
        RestoreDC(dc,clip);
    }
    if(l.viewport.scrollable()){
        bordered(dc,l.chamberUp,panel);bordered(dc,l.chamberDown,panel);
        lineText(dc,box(l.chamberUp.left+8,l.chamberUp.top,48,24),"Up",l.viewport.offset?ink:muted);
        lineText(dc,box(l.chamberDown.left+8,l.chamberDown.top,48,24),"Down",l.viewport.offset<l.viewport.maxOffset?ink:muted);
        lineText(dc,box(l.chamberUp.right+6,l.chamberUp.top,width(l.chamber)-124,24),
            "Scroll "+std::to_string(l.viewport.offset*100/l.viewport.maxOffset)+"%",accent);
    }
    auto r=l.readouts;bordered(dc,r,panel);
    const auto& ld=lab.ledger();const auto& d=cached.diagnostics;
    lineText(dc,box(r.left+12,r.top+3,width(r)-24,24),
      std::string(shortName(mode))+" | stock left: etch "+std::to_string(lab.etchRemaining())+"    film "+std::to_string(lab.filmRemaining())+
      "    | ledger "+(cached.balanced?std::string("BALANCED"):std::string("ERROR")),ink);
    lineText(dc,box(r.left+12,r.top+27,width(r)-24,21),
      "Cumulative trial ledger (from original): removed "+std::to_string(ld.acceptedEtch)+"    deposited "+std::to_string(ld.acceptedFilm)+
      "    | escaped "+std::to_string(ld.escaped)+"    blocked "+std::to_string(ld.blocked)+"    rejected "+std::to_string(ld.rejected),ink);
    if(!lab.reference().damage.empty()){
      lineText(dc,box(r.left+12,r.top+49,width(r)-24,21),
        "Damage: "+std::to_string(d.referenceDamagedCells)+"->"+std::to_string(d.damagedCells)+" cells; severity "+std::to_string(d.referenceSeveritySum)+"->"+std::to_string(d.severitySum)+
        " | depth bins 0 / 1-2 / 3-5 / 6+: "+std::to_string(d.damageDepthBins[0])+"/"+std::to_string(d.damageDepthBins[1])+"/"+
        std::to_string(d.damageDepthBins[2])+"/"+std::to_string(d.damageDepthBins[3])+" | outer/substrate range "+std::to_string(d.surfaceRange)+"/"+std::to_string(d.substrateRange),muted);
    }else lineText(dc,box(r.left+12,r.top+49,width(r)-24,21),
      "Modelled top recess/growth (cells) "+std::to_string(d.maxNetRecess)+"/"+std::to_string(d.maxNetGrowth)+" | outer/substrate range "+std::to_string(d.surfaceRange)+"/"+std::to_string(d.substrateRange)+" | AlGaN/GaN "+
      std::to_string(d.occupancy[static_cast<unsigned>(Material::AlGaN)])+"/"+std::to_string(d.occupancy[static_cast<unsigned>(Material::GaN)]),muted);
    std::string info=a.message;
    if(patches)info=(selected?FilmPatchInspection::describe(*patches,*selected):
        std::string("Committed film patches: ")+std::to_string(patches->patches.size())+" | click live Film to select.")+
        (patches->pendingSurface?" Pending excluded.":" Committed picture only.");
    if(pairs)info=PairedPictureInspection::summary(*pairs);
    if(changes)info="Original -> live | "+a.pictureChanges.summary();
    for(int j=0;j<2;j++){
        const auto im=j?l.currentImage:l.originalImage;const auto& sec=j?lab.section():reference;
        if(contains(im,a.mouseX,a.mouseY)){
            int xx=(a.mouseX-im.left)*sec.width/width(im), yy=(a.mouseY-im.top)*sec.height/height(im);
            info=std::string(j?"Live":showEtched?"Frozen after etch":"Reference")+" cell ("+std::to_string(xx)+","+std::to_string(yy)+"): "+matName(sec.at(xx,yy));
            if(!sec.damage.empty())info+=" | stored damage "+std::to_string(sec.damageAt(xx,yy));
            if(!j&&a.editMask)info+=" | click to toggle mask at this column";
            if(j&&changes){
                info=a.pictureChanges.detail(lab.reference(),lab.section(),xx,yy);
                if(info.rfind("Original -> live",0)!=0)info="Original -> live | "+info;
            }
            if(j&&pairs){
                if(auto coord=PairedPictureInspection::coordinateAt(*pairs,xx,yy))info=PairedPictureInspection::detail(*pairs,*coord);
                else info+=" | outside paired windows";
            }
            if(j&&patches){
                const auto cell=FilmPatchInspection::pixelCell(*patches,im.left,im.top,width(im),height(im),a.mouseX,a.mouseY);
                if(cell){
                    if(const auto* patch=FilmPatchInspection::patchAt(*patches,*cell))
                        info=FilmPatchInspection::describe(*patches,*patch)+(patches->pendingSurface?" Pending excluded.":" Committed section.");
                    else if(patches->pendingSurface)info+=" | Pending excluded.";
                }
            }
        }
    }
    lineText(dc,box(r.left+12,r.top+76,width(r)-24,22),info,accent);
    if(cp){
        int y=r.top+98;
        for(const auto& m:a.readouts.workflow(a.session)){
            lineText(dc,box(r.left+12,y,width(r)-24,22),workflowLine(m,a.detail),ink);y+=24;
        }
    }
    SelectObject(dc,old);DeleteObject(normal);DeleteObject(heading);
}
void fileAction(HWND wnd,App& a,bool save,const wchar_t* title=nullptr){
    a.running=false;a.editMask=false;a.editRegions=false; wchar_t path[MAX_PATH]=L"";
    OPENFILENAMEW d{};d.lStructSize=sizeof(d);d.hwndOwner=wnd;d.lpstrFilter=a.pictureWorkspace?L"SIFTWORKS picture (*.siftplasma)\0*.siftplasma\0All files\0*.*\0":L"Plasma specimen (*.siftplasma)\0*.siftplasma\0All files\0*.*\0";d.lpstrTitle=title;
    d.lpstrFile=path;d.nMaxFile=MAX_PATH;d.lpstrDefExt=L"siftplasma";d.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(save?GetSaveFileNameW(&d):GetOpenFileNameW(&d)))return;
    try{
        const std::filesystem::path p(path);
        if(save){std::ofstream f(p);a.session.save(f);f.close();if(!f)throw std::runtime_error("snapshot write failed");}
        else{std::ifstream f(p);bool legacy=false;auto next=Session::load(f,legacy);a.session=std::move(next);a.chamberScroll=0;a.cardPlan.clear();a.pairedPictures.clear();a.message=a.session.sequence()?a.session.sequenceText():legacy?"Legacy model opened in reference mode; named tool identity not stored.":"Named-tool session restored.";}
        if(save)a.message=a.pictureWorkspace?"Picture saved. Open this file later.":"Session saved, including mode settings, specimen and exact history.";
        else if(a.pictureWorkspace)a.message="Picture opened. Left is the starting picture; right is the current picture.";
    }catch(const std::exception& e){a.message=e.what();MessageBoxA(wnd,e.what(),"Snapshot failed",MB_OK|MB_ICONERROR);}
}
// The popup selects only the advisory view. Actual mode/step/checkpoint remain
// independent normal controls; no plan selection can write Session state.
void experimentAction(HWND wnd,App& a,int x,int y){
    a.running=false;
    const auto t=examples::experimentTemplate(a.session.lab().reference());
    if(t){
        const auto c=a.cardPlan.resolve(*t);
        HMENU menu=CreatePopupMenu(),prep=CreatePopupMenu(),coat=CreatePopupMenu();
        for(unsigned i=0;i<t->preparationChoices.size();++i)
            AppendMenuA(prep,MF_STRING|(t->preparationChoices[i]==c.preparation?MF_CHECKED:0),100+i,shortName(t->preparationChoices[i]));
        for(unsigned i=0;i<t->coatingChoices.size();++i)
            AppendMenuA(coat,MF_STRING|(t->coatingChoices[i]==c.coating?MF_CHECKED:0),200+i,shortName(t->coatingChoices[i]));
        AppendMenuA(menu,MF_STRING,1,"Inspect card and actual history");
        AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(prep),"Plan preparation (view only)");
        AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(coat),"Plan coating (view only)");
        AppendMenuA(menu,MF_STRING,2,"Clear view plan");
        POINT pt{x,y};ClientToScreen(wnd,&pt);
        const auto cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,wnd,nullptr);
        DestroyMenu(menu);
        if(!cmd)return;
        if(cmd==2)a.cardPlan.clear();
        else if(cmd>=100&&cmd<100+t->preparationChoices.size())a.cardPlan.choice=CardChoice{t->preparationChoices[cmd-100],c.coating};
        else if(cmd>=200&&cmd<200+t->coatingChoices.size())a.cardPlan.choice=CardChoice{c.preparation,t->coatingChoices[cmd-200]};
    }
    const auto info=experimentCardText(a.session,a.cardPlan);
    MessageBoxA(wnd,info.c_str(),"Virtual experiment card - advisory only",MB_OK|MB_ICONINFORMATION);
    a.message="Experiment card inspected; no simulation or measurement changes.";
}
// One standard modal editor for the two distinct authoring transactions.
// Draft values live here, not in App or Session. Cancel destroys them.
struct AuthoringDialog {
    bool gallery=false;
    SequencePlan plan{};
    examples::GalleryDrawing drawing{};
    HWND modes[2]{}, values[2][3]{}, opens[2]{};
    static constexpr Mode prepModes[]={Mode::ReferenceEtch,Mode::CobraICP,Mode::CapacitiveRIE,
        Mode::CapacitivePE,Mode::PolishOrdinary,Mode::PolishSelective};
    static constexpr Mode coatModes[]={Mode::ReferenceDeposit,Mode::PECVD,Mode::ICPCVD};
};
HWND authorControl(HWND wnd,const char* cls,const char* text,DWORD style,int x,int y,int w,int h,int id=0){
    RECT r{x,y,x+w,y+h};MapDialogRect(wnd,&r);
    const auto ex=std::string_view(cls)=="EDIT"?WS_EX_CLIENTEDGE:0;
    auto c=CreateWindowExA(ex,cls,text,WS_CHILD|WS_VISIBLE|style,r.left,r.top,
        width(r),height(r),wnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
    if(c)SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
    return c;
}
std::string authorText(HWND ctrl){
    int n=GetWindowTextLengthA(ctrl);
    if(n<1||n>64)return {};
    char buffer[65]{};
    GetWindowTextA(ctrl,buffer,65);
    return buffer;
}
INT_PTR CALLBACK authorProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* d=reinterpret_cast<AuthoringDialog*>(GetWindowLongPtrW(wnd,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<AuthoringDialog*>(lp);
        SetWindowLongPtrW(wnd,DWLP_USER,reinterpret_cast<LONG_PTR>(d));
        SetWindowTextA(wnd,d->gallery?"Author virtual layer gallery":"Author two-stage virtual sequence");
        auto label=[&](const char* t,int x,int y,int w){return authorControl(wnd,"STATIC",t,SS_LEFT,x,y,w,12);};
        label(d->gallery?"Edit the two drawing bays. All distances are arbitrary grid cells.":"Choose modes and independent limits for each virtual stage.",10,8,340);
        label(d->gallery?"Bay":"Stage",10,28,50);
        if(!d->gallery)label("Virtual mode",66,28,126);
        label(d->gallery?"Half width":"Source %",198,28,48);
        label(d->gallery?"Shallow":"Goal cells",251,28,48);
        label(d->gallery?"Extra":"Max turns",304,28,50);
        for(int row=0;row<2;++row){
            int y=43+row*29;
            label(d->gallery?(row?"Right":"Left"):(row?"Coating":"Preparation"),10,y+4,55);
            unsigned numbers[3]{};
            if(d->gallery){
                const auto& bay=row?d->drawing.right:d->drawing.left;
                numbers[0]=bay.halfWidth;numbers[1]=bay.shallow;numbers[2]=bay.extra;
                d->opens[row]=authorControl(wnd,"BUTTON","Cap open",BS_AUTOCHECKBOX|WS_TABSTOP,73,y,110,16,110+row);
                SendMessageW(d->opens[row],BM_SETCHECK,bay.open?BST_CHECKED:BST_UNCHECKED,0);
            }else{
                const auto& stage=row?d->plan.coating:d->plan.preparation;
                numbers[0]=stage.source;numbers[1]=stage.goal;numbers[2]=stage.turnLimit;
                d->modes[row]=authorControl(wnd,"COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,66,y,127,96,110+row);
                auto add=[&](Mode m){
                    const auto idx=SendMessageA(d->modes[row],CB_ADDSTRING,0,reinterpret_cast<LPARAM>(shortName(m)));
                    if(idx>=0){
                        SendMessageW(d->modes[row],CB_SETITEMDATA,idx,static_cast<LPARAM>(id(m)));
                        if(m==stage.mode)SendMessageW(d->modes[row],CB_SETCURSEL,idx,0);
                    }
                };
                if(row)for(auto m:AuthoringDialog::coatModes)add(m);
                else for(auto m:AuthoringDialog::prepModes)add(m);
            }
            for(int col=0;col<3;++col)
                d->values[row][col]=authorControl(wnd,"EDIT",std::to_string(numbers[col]).c_str(),
                    ES_AUTOHSCROLL|WS_TABSTOP,198+col*53,y,48,17,120+row*3+col);
        }
        label(d->gallery?"Bounds: half width 3-9; shallow and extra depth 2-5.":"Bounds: source 0-100, accepted cells 1-10000, turns 1-1000.",10,103,345);
        label(d->gallery?"Apply starts a fresh reference; the middle pocket stays enclosed.":"These are toy simulation limits, not real equipment settings.",10,119,345);
        authorControl(wnd,"BUTTON",d->gallery?"Load drawing":"Author paused plan",BS_DEFPUSHBUTTON|WS_TABSTOP,194,140,91,19,IDOK);
        authorControl(wnd,"BUTTON","Cancel",BS_PUSHBUTTON|WS_TABSTOP,292,140,63,19,IDCANCEL);
        for(int row=0;row<2;++row){
            if(!(d->gallery?d->opens[row]:d->modes[row])||!d->values[row][0]||!d->values[row][1]||!d->values[row][2]){
                EndDialog(wnd,IDCANCEL);return TRUE;
            }
        }
        return TRUE;
    }
    if(!d)return FALSE;
    if(msg==WM_CLOSE){EndDialog(wnd,IDCANCEL);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    if(LOWORD(wp)==IDCANCEL){EndDialog(wnd,IDCANCEL);return TRUE;}
    if(LOWORD(wp)!=IDOK)return FALSE;
    bool valid=true;
    if(d->gallery){
        examples::GalleryDrawing next;
        for(int row=0;row<2;++row){
            auto bay=galleryRow(authorText(d->values[row][0]),authorText(d->values[row][1]),
                authorText(d->values[row][2]),SendMessageW(d->opens[row],BM_GETCHECK,0,0)==BST_CHECKED);
            if(!bay){valid=false;break;}
            (row?next.right:next.left)=*bay;
        }
        if(valid)d->drawing=next;
    }else{
        SequencePlan next;
        for(int row=0;row<2;++row){
            const auto i=SendMessageW(d->modes[row],CB_GETCURSEL,0,0);
            const auto m=i==CB_ERR?CB_ERR:SendMessageW(d->modes[row],CB_GETITEMDATA,i,0);
            if(m<0||m>=modeCount){valid=false;break;}
            auto stage=sequenceRow(static_cast<Mode>(m),row!=0,authorText(d->values[row][0]),
                authorText(d->values[row][1]),authorText(d->values[row][2]));
            if(!stage){valid=false;break;}
            (row?next.coating:next.preparation)=*stage;
        }
        if(valid)d->plan=next;
    }
    if(!valid){MessageBoxA(wnd,"Enter complete whole numbers within the displayed bounds. Existing trial unchanged.",
        "Invalid virtual authoring row",MB_OK|MB_ICONWARNING);return TRUE;}
    EndDialog(wnd,IDOK);return TRUE;
}
// Standard template with empty menu/class/title, no resource file.
struct alignas(DWORD) NativeAuthorTemplate {
    DLGTEMPLATE dialog{}; WORD menu=0,klass=0,title=0;
    NativeAuthorTemplate(){
        dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
        dialog.cdit=0;dialog.cx=365;dialog.cy=169;
    }
};
static_assert(offsetof(NativeAuthorTemplate,menu)==sizeof(DLGTEMPLATE));
bool editAuthoring(HWND owner,AuthoringDialog& data){
    NativeAuthorTemplate t;
    return DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,owner,authorProc,
        reinterpret_cast<LPARAM>(&data))==IDOK;
}
// Native view-only editor: explicit left/right starts, equal span and orientation.
// Draft values are not stored in App until the user accepts valid input.
struct PairDialog {
    PairPlan plan;
    int width=0;
    bool canClear=false;
    HWND left{},right{},span{},reflected{};
};
INT_PTR CALLBACK pairProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* d=reinterpret_cast<PairDialog*>(GetWindowLongPtrW(wnd,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<PairDialog*>(lp);SetWindowLongPtrW(wnd,DWLP_USER,reinterpret_cast<LONG_PTR>(d));
        SetWindowTextA(wnd,"Paired virtual picture motifs - view only");
        auto label=[&](const char* t,int x,int y,int w){authorControl(wnd,"STATIC",t,SS_LEFT,x,y,w,12);};
        label("Compare two explicit, equal-width column intervals in this toy picture.",10,8,345);
        label("Left start",10,34,90);label("Right start",115,34,90);label("Columns per side",220,34,130);
        d->left=authorControl(wnd,"EDIT",std::to_string(d->plan.left.begin).c_str(),ES_AUTOHSCROLL|WS_TABSTOP,10,48,85,17,210);
        d->right=authorControl(wnd,"EDIT",std::to_string(d->plan.right.begin).c_str(),ES_AUTOHSCROLL|WS_TABSTOP,115,48,85,17,211);
        d->span=authorControl(wnd,"EDIT",std::to_string(d->plan.left.end-d->plan.left.begin).c_str(),ES_AUTOHSCROLL|WS_TABSTOP,220,48,85,17,212);
        d->reflected=authorControl(wnd,"BUTTON","Reflect right interval (otherwise Forward)",BS_AUTOCHECKBOX|WS_TABSTOP,10,75,340,18,213);
        SendMessageW(d->reflected,BM_SETCHECK,d->plan.orientation==processes::PairOrientation::Reflected?BST_CHECKED:BST_UNCHECKED,0);
        label(("Columns 0.."+std::to_string(d->width-1)+". Intervals must be ordered and disjoint.").c_str(),10,96,345);
        label("Green both equal; amber original only; cyan live only; violet neither.",10,112,345);
        label("No alignment, resampling or measurement-window edits.",10,126,345);
        if(d->canClear)authorControl(wnd,"BUTTON","Turn off",BS_PUSHBUTTON|WS_TABSTOP,10,140,72,19,IDNO);
        authorControl(wnd,"BUTTON","Inspect pair",BS_DEFPUSHBUTTON|WS_TABSTOP,194,140,91,19,IDOK);
        authorControl(wnd,"BUTTON","Cancel",BS_PUSHBUTTON|WS_TABSTOP,292,140,63,19,IDCANCEL);
        if(!d->left||!d->right||!d->span||!d->reflected){EndDialog(wnd,IDCANCEL);return TRUE;}
        return TRUE;
    }
    if(!d)return FALSE;
    if(msg==WM_CLOSE){EndDialog(wnd,IDCANCEL);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    if(LOWORD(wp)==IDCANCEL){EndDialog(wnd,IDCANCEL);return TRUE;}
    if(LOWORD(wp)==IDNO&&d->canClear){EndDialog(wnd,IDNO);return TRUE;}
    if(LOWORD(wp)!=IDOK)return FALSE;
    auto plan=parsePairPlan(authorText(d->left),authorText(d->right),authorText(d->span),d->width,
        SendMessageW(d->reflected,BM_GETCHECK,0,0)==BST_CHECKED);
    if(!plan){MessageBoxA(wnd,"Enter whole-number starts and equal positive width; ordered disjoint intervals must fit the picture.","Invalid picture pair",MB_OK|MB_ICONWARNING);return TRUE;}
    d->plan=*plan;EndDialog(wnd,IDOK);return TRUE;
}
void pairedPicturesAction(HWND wnd,App& a){
    a.running=false;
    const auto initial=a.pairedPictures.plan()?a.pairedPictures.plan():defaultPairPlan(a.session);
    if(!initial){a.message="Picture too narrow for separate paired windows.";return;}
    PairDialog draft{*initial,a.session.lab().reference().width,a.pairedPictures.enabled()};NativeAuthorTemplate t;
    const auto result=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,pairProc,reinterpret_cast<LPARAM>(&draft));
    if(result==IDNO){a.pairedPictures.clear();a.message="Paired picture view off.";return;}
    if(result!=IDOK){a.message="Paired picture selection cancelled.";return;}
    if(!a.pairedPictures.configure(a.session,draft.plan)){a.message="Pair refused; existing inspection retained.";return;}
    if(a.filmPatches.enabled())a.filmPatches.toggle();
    a.pictureChanges.disable();
    a.editMask=false;a.editRegions=false;
    a.message="Paired picture colours are visual equality classes, not material colours. Hover either live interval.";
}
// Shared visual treatment for the fictional picture guide and drawing editor.
struct PictureTheme {
    HBRUSH background=CreateSolidBrush(bg),edit=CreateSolidBrush(panel);
    HFONT heading=CreateFontA(-16,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
    ~PictureTheme(){DeleteObject(background);DeleteObject(edit);DeleteObject(heading);}
};
PictureTheme& pictureTheme(){static PictureTheme value;return value;}
INT_PTR pictureThemeMessage(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    auto& theme=pictureTheme();
    if(msg==WM_CTLCOLORDLG)return reinterpret_cast<INT_PTR>(theme.background);
    if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORBTN||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX){
        auto dc=reinterpret_cast<HDC>(wp);auto ctl=reinterpret_cast<HWND>(lp);const int id=GetDlgCtrlID(ctl);
        const bool field=msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX;
        const bool heading=id==410||id==412||id==414||id==500||id==501||id==502;
        SetTextColor(dc,heading?accent:ink);SetBkColor(dc,field?panel:bg);
        SetBkMode(dc,field?OPAQUE:TRANSPARENT);
        return reinterpret_cast<INT_PTR>(field?theme.edit:theme.background);
    }
    if(msg==WM_DRAWITEM){
        auto* item=reinterpret_cast<DRAWITEMSTRUCT*>(lp);
        if(!item||item->CtlType!=ODT_BUTTON)return FALSE;
        const bool primary=item->CtlID==330||item->CtlID==IDOK||item->CtlID==417;
        const bool disabled=(item->itemState&ODS_DISABLED)!=0;
        const bool pressed=(item->itemState&ODS_SELECTED)!=0;
        const bool focus=(item->itemState&ODS_FOCUS)!=0;
        RECT r=item->rcItem;
        fill(item->hDC,r,focus?accent:edge);InflateRect(&r,-1,-1);
        fill(item->hDC,r,disabled?bg:pressed?RGB(24,84,89):primary?active:panel);
        auto font=reinterpret_cast<HFONT>(SendMessageW(item->hwndItem,WM_GETFONT,0,0));
        auto old=font?SelectObject(item->hDC,font):nullptr;
        char label[128]{};GetWindowTextA(item->hwndItem,label,int(sizeof label));
        SetTextColor(item->hDC,disabled?muted:ink);SetBkMode(item->hDC,TRANSPARENT);
        InflateRect(&r,-4,-1);DrawTextA(item->hDC,label,-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX);
        if(focus){InflateRect(&r,1,0);DrawFocusRect(item->hDC,&r);}
        if(old)SelectObject(item->hDC,old);return TRUE;
    }
    return FALSE;
}
HWND pictureThemeControl(HWND wnd,const char* cls,const char* text,DWORD style,int x,int y,int w,int h,int id=0){
    if(std::string_view(cls)=="BUTTON"&&(style&BS_TYPEMASK)==BS_PUSHBUTTON)
        style=(style&~BS_TYPEMASK)|BS_OWNERDRAW;
    auto ctl=authorControl(wnd,cls,text,style,x,y,w,h,id);
    if(id==410||id==412||id==414||id==500||id==501||id==502)
        SendMessageW(ctl,WM_SETFONT,reinterpret_cast<WPARAM>(pictureTheme().heading),TRUE);
    return ctl;
}
struct PictureControlPlacement {HWND control;RECT units;bool right=false,bottom=false,growWidth=false;};
struct PictureDialog {
    FreshPictureDraft draft;
    std::array<HWND,8> fields{};
    HWND status=nullptr;
    HWND undo=nullptr,redo=nullptr;
    HWND seedX=nullptr,seedY=nullptr,boundary=nullptr,clipboard=nullptr,pasteRule=nullptr;
    std::optional<examples::FreshPicturePreview> preview;
    std::vector<PictureControlPlacement> positions;
    bool beginnerSample=false;
};
constexpr int pictureDialogWidth=520,pictureDialogHeight=330;
RECT pictureDialogMinimum(HWND wnd){
    RECT r{0,0,pictureDialogWidth,pictureDialogHeight};MapDialogRect(wnd,&r);return r;
}
RECT pictureDialogOuterMinimum(HWND wnd){
    auto r=pictureDialogMinimum(wnd);
    AdjustWindowRectEx(&r,static_cast<DWORD>(GetWindowLongPtrW(wnd,GWL_STYLE)),FALSE,
        static_cast<DWORD>(GetWindowLongPtrW(wnd,GWL_EXSTYLE)));return r;
}
void growPictureDialog(HWND wnd){
    // Keep old host fixtures valid while ordinary modal windows open larger.
    SetWindowLongPtrW(wnd,GWL_STYLE,GetWindowLongPtrW(wnd,GWL_STYLE)|WS_THICKFRAME);
    RECT r{};GetWindowRect(wnd,&r);const auto m=pictureDialogOuterMinimum(wnd);
    const int w=std::max(width(r),width(m)),h=std::max(height(r),height(m));
    int x=r.left+(width(r)-w)/2,y=r.top+(height(r)-h)/2;
    MONITORINFO mi{sizeof(mi)};
    if(GetMonitorInfoW(MonitorFromWindow(wnd,MONITOR_DEFAULTTONEAREST),&mi)){
        x=std::clamp(x,int(mi.rcWork.left),std::max(int(mi.rcWork.left),int(mi.rcWork.right)-w));
        y=std::clamp(y,int(mi.rcWork.top),std::max(int(mi.rcWork.top),int(mi.rcWork.bottom)-h));
    }
    SetWindowPos(wnd,nullptr,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
}
POINT pictureDialogExtra(HWND wnd){
    RECT client{};GetClientRect(wnd,&client);const auto m=pictureDialogMinimum(wnd);
    return {std::max(0,width(client)-width(m)),std::max(0,height(client)-height(m))};
}
RECT picturePreviewRect(HWND wnd){
    RECT r{10,34,306,204};MapDialogRect(wnd,&r);const auto extra=pictureDialogExtra(wnd);
    r.right+=extra.x;r.bottom+=extra.y;return r;
}
void placePictureControls(HWND wnd,PictureDialog& d){
    const auto extra=pictureDialogExtra(wnd);
    for(const auto& c:d.positions){
        RECT r=c.units;MapDialogRect(wnd,&r);
        if(c.right)OffsetRect(&r,extra.x,0);
        if(c.bottom)OffsetRect(&r,0,extra.y);
        if(c.growWidth)r.right+=extra.x;
        MoveWindow(c.control,r.left,r.top,width(r),height(r),TRUE);
    }
    InvalidateRect(wnd,nullptr,FALSE);
}
HWND drawingControl(HWND wnd,PictureDialog& d,const char* cls,const char* text,DWORD style,
        int x,int y,int w,int h,int id=0,bool right=false,bool bottom=false,bool growWidth=false){
    auto ctl=pictureThemeControl(wnd,cls,text,style,x,y,w,h,id);
    d.positions.push_back({ctl,{x,y,x+w,y+h},right,bottom,growWidth});return ctl;
}
void updatePictureDraft(HWND wnd,PictureDialog& d){
    d.preview=d.draft.preview();
    const auto text=d.preview?std::to_string(d.preview->strokes.size())+(d.draft.hasNonStencil()?" edits / ":" strokes / ")+
        std::to_string(d.preview->changedCoordinates)+" changed / "+std::to_string(d.draft.redoCount())+" redo (draft only)":"Invalid draft.";
    SetWindowTextA(d.status,text.c_str());
    EnableWindow(d.undo,d.draft.canUndo());EnableWindow(d.redo,d.draft.canRedo());
    InvalidateRect(wnd,nullptr,FALSE);
}
std::optional<std::string> pictureClipboardText(HWND ctrl){
    int n=GetWindowTextLengthW(ctrl);
    if(n<1||std::size_t(n)>examples::pictureClipboardMaxBytes)return {};
    std::wstring buf(std::size_t(n)+1,L'\0');
    if(GetWindowTextW(ctrl,buf.data(),n+1)!=n)return {};
    std::string text;text.reserve(n);
    for(int i=0;i<n;++i){if(buf[i]>127||buf[i]==0)return {};text+=char(buf[i]);}
    return text;
}
void setPictureClipboardText(HWND ctrl,const std::string& text){
    std::string native;native.reserve(text.size());
    for(char c:text){if(c=='\n')native+='\r';native+=c;}
    SetWindowTextA(ctrl,native.c_str());
}
struct CanvasFrameDialog {
    Section source;
    std::array<HWND,4> fields{};
    HWND status=nullptr,consent=nullptr,apply=nullptr;
    std::optional<examples::CanvasPreview> reviewed;
    std::optional<examples::CanvasFrame> submitted;
    bool allowCrop=false;
};
std::optional<examples::CanvasFrame> canvasFields(const CanvasFrameDialog& d){
    return pictureCanvasFrame(authorText(d.fields[0]),authorText(d.fields[1]),
        authorText(d.fields[2]),authorText(d.fields[3]));
}
void invalidateCanvasReview(HWND wnd,CanvasFrameDialog& d){
    d.reviewed.reset();d.submitted.reset();d.allowCrop=false;
    SendMessageW(d.consent,BM_SETCHECK,BST_UNCHECKED,0);
    EnableWindow(d.consent,FALSE);EnableWindow(d.apply,FALSE);
    SetWindowTextA(d.status,"Frame changed; review again.");
    InvalidateRect(wnd,nullptr,FALSE);
}
std::string canvasCensus(const examples::CanvasPreview& p){
    std::string s="Padding: "+std::to_string(p.emptyPadding)+"; discarded occupied: "+
        std::to_string(p.occupiedDiscarded)+"\r\nDiscarded by colour:";
    for(unsigned i=0;i<material_count;++i)s+=" "+std::to_string(i)+":"+std::to_string(p.discarded[i]);
    return s;
}
INT_PTR CALLBACK canvasFrameProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* d=reinterpret_cast<CanvasFrameDialog*>(GetWindowLongPtrW(wnd,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<CanvasFrameDialog*>(lp);SetWindowLongPtrW(wnd,DWLP_USER,reinterpret_cast<LONG_PTR>(d));
        SetWindowTextA(wnd,"Review fictional canvas frame");
        authorControl(wnd,"STATIC","Negative X/Y pad; positive X/Y crop. No scaling.",SS_LEFT,10,7,345,12);
        const char* labels[]={"Origin X","Origin Y","Width","Height"};
        const std::string values[]={"0","0",std::to_string(d->source.width),std::to_string(d->source.height)};
        for(int i=0;i<4;++i){
            authorControl(wnd,"STATIC",labels[i],SS_LEFT,10+75*i,23,70,12);
            d->fields[i]=authorControl(wnd,"EDIT",values[i].c_str(),ES_AUTOHSCROLL|WS_TABSTOP,10+75*i,36,70,17,380+i);
        }
        authorControl(wnd,"BUTTON","Review",BS_PUSHBUTTON|WS_TABSTOP,310,36,45,17,384);
        d->status=authorControl(wnd,"STATIC","Review the frame before staging.",SS_LEFT,10,109,345,29);
        d->consent=authorControl(wnd,"BUTTON","Allow reviewed occupied crop",BS_AUTOCHECKBOX|WS_TABSTOP,10,143,180,17,385);
        d->apply=authorControl(wnd,"BUTTON","Stage frame",BS_PUSHBUTTON|WS_TABSTOP,209,143,76,19,IDOK);
        authorControl(wnd,"BUTTON","Cancel",BS_PUSHBUTTON|WS_TABSTOP,299,143,56,19,IDCANCEL);
        EnableWindow(d->consent,FALSE);EnableWindow(d->apply,FALSE);return TRUE;
    }
    if(!d)return FALSE;
    if(msg==WM_PAINT){
        PAINTSTRUCT ps{};auto dc=BeginPaint(wnd,&ps);RECT r{10,57,355,105};MapDialogRect(wnd,&r);fill(dc,r,RGB(30,35,44));
        if(d->reviewed){const auto& p=d->reviewed->picture;
            const double scale=std::min(double(width(r))/p.width,double(height(r))/p.height);
            const int iw=std::max(1,int(p.width*scale)),ih=std::max(1,int(p.height*scale));
            pixels(dc,box(r.left+(width(r)-iw)/2,r.top+(height(r)-ih)/2,iw,ih),p,false);}
        EndPaint(wnd,&ps);return TRUE;
    }
    if(msg!=WM_COMMAND)return FALSE;
    if(LOWORD(wp)>=380&&LOWORD(wp)<=383&&HIWORD(wp)==EN_CHANGE){
        if(d->status)invalidateCanvasReview(wnd,*d);
        return TRUE;
    }
    switch(LOWORD(wp)){
    case 384:{
        invalidateCanvasReview(wnd,*d);
        const auto f=canvasFields(*d);
        if(f)d->reviewed=examples::previewFreshCanvas(d->source,*f);
        if(!d->reviewed){SetWindowTextA(d->status,"Invalid or non-overlapping frame.");return TRUE;}
        SetWindowTextA(d->status,canvasCensus(*d->reviewed).c_str());
        EnableWindow(d->consent,d->reviewed->occupiedDiscarded!=0);
        EnableWindow(d->apply,d->reviewed->occupiedDiscarded==0);InvalidateRect(wnd,nullptr,FALSE);return TRUE;
    }
    case 385:
        EnableWindow(d->apply,d->reviewed&&(!d->reviewed->occupiedDiscarded||
            SendMessageW(d->consent,BM_GETCHECK,0,0)==BST_CHECKED));return TRUE;
    case IDOK:{
        auto actual=canvasFields(*d);
        const bool consent=SendMessageW(d->consent,BM_GETCHECK,0,0)==BST_CHECKED;
        if(!d->reviewed||!actual||*actual!=d->reviewed->frame){invalidateCanvasReview(wnd,*d);return TRUE;}
        if(d->reviewed->occupiedDiscarded&&!consent){SetWindowTextA(d->status,canvasCensus(*d->reviewed).c_str());return TRUE;}
        d->submitted=*actual;d->allowCrop=consent;EndDialog(wnd,IDOK);return TRUE;
    }
    case IDCANCEL:EndDialog(wnd,IDCANCEL);return TRUE;
    }
    return FALSE;
}
struct WrapPictureDialog {
    Section source;
    std::array<HWND,6> fields{};
    HWND status=nullptr,apply=nullptr;
    std::optional<examples::PictureWrapPreview> reviewed;
    std::optional<examples::PictureWrap> submitted;
};
std::optional<examples::PictureWrap> wrapPictureFields(const WrapPictureDialog& d){
    std::array<std::string,6> values{};
    for(std::size_t i=0;i<values.size();++i)values[i]=authorText(d.fields[i]);
    return pictureWrapRequest(values,d.source);
}
void invalidateWrapReview(HWND wnd,WrapPictureDialog& d){
    d.reviewed.reset();d.submitted.reset();
    EnableWindow(d.apply,FALSE);SetWindowTextA(d.status,"Selection or shift changed; review again.");
    InvalidateRect(wnd,nullptr,FALSE);
}
INT_PTR CALLBACK wrapPictureProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* d=reinterpret_cast<WrapPictureDialog*>(GetWindowLongPtrW(wnd,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<WrapPictureDialog*>(lp);SetWindowLongPtrW(wnd,DWLP_USER,reinterpret_cast<LONG_PTR>(d));
        SetWindowTextA(wnd,"Review fictional palette wrap");
        authorControl(wnd,"STATIC","Wrap pixels within selection only. Positive X/Y moves right/down.",SS_LEFT,10,7,345,12);
        const char* labels[]={"X","Y","Width","Height","Shift X","Shift Y"};
        const std::string values[]={"0","0",std::to_string(d->source.width),std::to_string(d->source.height),"1","0"};
        for(int i=0;i<6;++i){
            authorControl(wnd,"STATIC",labels[i],SS_LEFT,10+49*i,23,46,12);
            d->fields[i]=authorControl(wnd,"EDIT",values[i].c_str(),ES_AUTOHSCROLL|WS_TABSTOP,10+49*i,36,46,17,390+i);
        }
        authorControl(wnd,"BUTTON","Review",BS_PUSHBUTTON|WS_TABSTOP,310,36,45,17,396);
        d->status=authorControl(wnd,"STATIC","Review before staging.",SS_LEFT,10,110,345,29);
        d->apply=authorControl(wnd,"BUTTON","Stage wrap",BS_PUSHBUTTON|WS_TABSTOP,209,143,76,19,IDOK);
        authorControl(wnd,"BUTTON","Cancel",BS_PUSHBUTTON|WS_TABSTOP,299,143,56,19,IDCANCEL);
        EnableWindow(d->apply,FALSE);return TRUE;
    }
    if(!d)return FALSE;
    if(msg==WM_PAINT){
        PAINTSTRUCT ps{};auto dc=BeginPaint(wnd,&ps);RECT r{10,57,355,105};MapDialogRect(wnd,&r);fill(dc,r,RGB(30,35,44));
        if(d->reviewed){const auto& p=d->reviewed->picture;
            const double scale=std::min(double(width(r))/p.width,double(height(r))/p.height);
            const int iw=std::max(1,int(p.width*scale)),ih=std::max(1,int(p.height*scale));
            pixels(dc,box(r.left+(width(r)-iw)/2,r.top+(height(r)-ih)/2,iw,ih),p,false);}
        EndPaint(wnd,&ps);return TRUE;
    }
    if(msg!=WM_COMMAND)return FALSE;
    if(LOWORD(wp)>=390&&LOWORD(wp)<=395&&HIWORD(wp)==EN_CHANGE){
        if(d->status)invalidateWrapReview(wnd,*d);return TRUE;
    }
    switch(LOWORD(wp)){
    case 396:{
        invalidateWrapReview(wnd,*d);
        auto op=wrapPictureFields(*d);
        if(op)d->reviewed=examples::previewFreshPictureWrap(d->source,*op);
        if(!d->reviewed||!d->reviewed->changed){
            d->reviewed.reset();SetWindowTextA(d->status,"Invalid selection or unchanged picture.");return TRUE;
        }
        const auto& p=*d->reviewed;
        const auto status=std::to_string(p.changed)+" changed / "+std::to_string(p.selected)+" selected; offset "+
            std::to_string(p.wrappedX)+","+std::to_string(p.wrappedY)+". Colour counts preserved.";
        SetWindowTextA(d->status,status.c_str());EnableWindow(d->apply,TRUE);InvalidateRect(wnd,nullptr,FALSE);return TRUE;
    }
    case IDOK:{
        auto op=wrapPictureFields(*d);
        if(!op||!d->reviewed||*op!=d->reviewed->operation){invalidateWrapReview(wnd,*d);return TRUE;}
        d->submitted=*op;EndDialog(wnd,IDOK);return TRUE;
    }
    case IDCANCEL:EndDialog(wnd,IDCANCEL);return TRUE;
    }
    return FALSE;
}
INT_PTR CALLBACK pictureProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* d=reinterpret_cast<PictureDialog*>(GetWindowLongPtrW(wnd,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<PictureDialog*>(lp);SetWindowLongPtrW(wnd,DWLP_USER,reinterpret_cast<LONG_PTR>(d));
        SetWindowTextA(wnd,d->beginnerSample?"Lantern Valley - separate sample":"Fresh fictional colour picture");
        growPictureDialog(wnd);
        auto left=[&](const char* cls,const char* text,DWORD style,int x,int y,int w,int h,int id=0,bool bottom=false,bool grow=false){
            return drawingControl(wnd,*d,cls,text,style,x,y,w,h,id,false,bottom,grow);
        };
        auto right=[&](const char* cls,const char* text,DWORD style,int x,int y,int w,int h,int id=0,bool bottom=false){
            return drawingControl(wnd,*d,cls,text,style,x+316,y,w,h,id,true,bottom,false);
        };
        left("STATIC","YOUR PICTURE",SS_LEFT,10,6,296,14,500,false,true);
        left("STATIC","Draft preview. Changes are not kept until you accept.",SS_LEFT,10,20,296,12,0,false,true);
        right("STATIC","DRAW A SHAPE",SS_LEFT,0,6,194,14,501);
        const char* labels[]={"Shape","X","Y","W","H","Colour","Match","Reflection"};
        const int xs[]={0,0,49,98,147,98,0,98};
        const int ys[]={23,61,61,61,61,23,99,99};
        const int ws[]={94,45,45,45,47,96,94,96};
        const char* defaults[]={"rect","0","0","1","1","3","any","single"};
        for(int i=0;i<8;i++){
            right("STATIC",labels[i],SS_LEFT,xs[i],ys[i],ws[i],12);
            d->fields[i]=right("EDIT",defaults[i],ES_AUTOHSCROLL|WS_TABSTOP,xs[i],ys[i]+13,ws[i],17,300+i);
        }
        right("STATIC","rect / ellipse / diamond. Colour 0-7. Match: any or ID. Reflection: single or mirror.",SS_LEFT,0,131,194,21);
        right("BUTTON","Add stroke",BS_PUSHBUTTON|WS_TABSTOP,0,153,194,20,330);
        d->undo=right("BUTTON","Undo",BS_PUSHBUTTON|WS_TABSTOP,0,177,94,19,331);
        d->redo=right("BUTTON","Redo",BS_PUSHBUTTON|WS_TABSTOP,98,177,96,19,332);
        right("STATIC","FILL A REGION (OPTIONAL)",SS_LEFT,0,202,194,14,502);
        right("STATIC","Uses X/Y/W/H and Colour. Seed is the starting square.",SS_LEFT,0,218,194,20);
        right("STATIC","Seed X",SS_LEFT,0,239,45,12);
        right("STATIC","Seed Y",SS_LEFT,49,239,45,12);
        d->seedX=right("EDIT","0",ES_AUTOHSCROLL|WS_TABSTOP,0,252,45,17,308);
        d->seedY=right("EDIT","0",ES_AUTOHSCROLL|WS_TABSTOP,49,252,45,17,309);
        d->boundary=right("BUTTON","Allow boundary",BS_AUTOCHECKBOX|WS_TABSTOP,98,252,96,17,310);
        right("BUTTON","Add bucket",BS_PUSHBUTTON|WS_TABSTOP,0,272,194,17,333);
        right("BUTTON","Wrap selection...",BS_PUSHBUTTON|WS_TABSTOP,0,291,94,17,339);
        right("BUTTON","Canvas frame...",BS_PUSHBUTTON|WS_TABSTOP,98,291,96,17,338);
        right("BUTTON",d->beginnerSample?"Keep sample...":"Accept fresh",BS_PUSHBUTTON|WS_TABSTOP,0,310,122,17,IDOK,true);
        right("BUTTON","Cancel",BS_PUSHBUTTON|WS_TABSTOP,126,310,68,17,IDCANCEL,true);
        d->status=left("STATIC","",SS_LEFT,10,226,296,13,0,true,true);
        left("STATIC","Palette text (optional): copy a selection or stamp using X/Y.",SS_LEFT,10,242,296,12,0,true,true);
        RECT clipBox{10,256,306,291};MapDialogRect(wnd,&clipBox);
        d->clipboard=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_AUTOVSCROLL|ES_AUTOHSCROLL|WS_HSCROLL|WS_VSCROLL|WS_TABSTOP,
            clipBox.left,clipBox.top,width(clipBox),height(clipBox),wnd,reinterpret_cast<HMENU>(311),GetModuleHandleW(nullptr),nullptr);
        d->positions.push_back({d->clipboard,{10,256,306,291},false,true,true});
        SendMessageW(d->clipboard,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
        SendMessageW(d->clipboard,EM_SETLIMITTEXT,examples::pictureClipboardMaxBytes,0);
        left("BUTTON","Copy all",BS_PUSHBUTTON|WS_TABSTOP,10,295,53,19,334,true);
        left("BUTTON","Copy crop",BS_PUSHBUTTON|WS_TABSTOP,67,295,57,19,335,true);
        d->pasteRule=left("COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,128,295,70,75,312,true);
        for(const char* v:{"Replace","Skip empty","Into empty"})SendMessageA(d->pasteRule,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(v));
        SendMessageW(d->pasteRule,CB_SETCURSEL,0,0);
        left("BUTTON","Stamp text",BS_PUSHBUTTON|WS_TABSTOP,202,295,56,19,336,true);
        left("BUTTON","New ref",BS_PUSHBUTTON|WS_TABSTOP,262,295,44,19,337,true);
        placePictureControls(wnd,*d);
        updatePictureDraft(wnd,*d);return TRUE;
    }
    if(!d)return FALSE;
    if(msg==WM_GETMINMAXINFO){auto* mm=reinterpret_cast<MINMAXINFO*>(lp);auto r=pictureDialogOuterMinimum(wnd);
        mm->ptMinTrackSize={width(r),height(r)};return TRUE;}
    if(msg==WM_SIZE){placePictureControls(wnd,*d);return TRUE;}
    if(auto themed=pictureThemeMessage(wnd,msg,wp,lp))return themed;
    if(msg==WM_PAINT){
        PAINTSTRUCT ps{};auto dc=BeginPaint(wnd,&ps);
        RECT r=picturePreviewRect(wnd);bordered(dc,r,RGB(24,31,42));InflateRect(&r,-2,-2);
        if(d->preview){
            const auto& p=d->preview->picture;
            const double scale=std::min(double(width(r))/p.width,double(height(r))/p.height);
            const int iw=std::max(1,int(p.width*scale)),ih=std::max(1,int(p.height*scale));
            pixels(dc,box(r.left+(width(r)-iw)/2,r.top+(height(r)-ih)/2,iw,ih),p,false);
        }
        for(unsigned i=0;i<material_count;++i){
            const auto extra=pictureDialogExtra(wnd);
            RECT swatch{10+int(i)*36,209,27+int(i)*36,222};MapDialogRect(wnd,&swatch);OffsetRect(&swatch,0,extra.y);
            fill(dc,swatch,matColor(static_cast<Material>(i)));
            RECT label{29+int(i)*36,209,45+int(i)*36,222};MapDialogRect(wnd,&label);OffsetRect(&label,0,extra.y);
            lineText(dc,label,std::to_string(i),ink);
        }
        EndPaint(wnd,&ps);return TRUE;
    }
    if(msg!=WM_COMMAND)return FALSE;
    switch(LOWORD(wp)){
    case 330:{
        auto r=pictureStroke(authorText(d->fields[0]),authorText(d->fields[1]),authorText(d->fields[2]),
            authorText(d->fields[3]),authorText(d->fields[4]),authorText(d->fields[5]),authorText(d->fields[6]),
            authorText(d->fields[7]),d->preview->picture);
        if(!r||!d->draft.add(*r)){SetWindowTextA(d->status,"Invalid stroke; existing draft retained.");return TRUE;}
        updatePictureDraft(wnd,*d);return TRUE;
    }
    case 333:{
        const bool allow=SendMessageW(d->boundary,BM_GETCHECK,0,0)==BST_CHECKED;
        SendMessageW(d->boundary,BM_SETCHECK,BST_UNCHECKED,0);
        auto op=pictureBucket(authorText(d->fields[1]),authorText(d->fields[2]),authorText(d->fields[3]),
            authorText(d->fields[4]),authorText(d->seedX),authorText(d->seedY),authorText(d->fields[5]),allow,d->preview->picture);
        if(!op){SetWindowTextA(d->status,"Invalid bucket; draft retained.");return TRUE;}
        auto p=d->draft.bucketPreview(*op);
        if(p.status==examples::BucketStatus::Boundary){
            auto status="Boundary refused: "+std::to_string(p.selected.size())+" selected. Draft unchanged.";
            SetWindowTextA(d->status,status.c_str());return TRUE;
        }
        if(!d->draft.addBucket(*op)){SetWindowTextA(d->status,"Invalid, same-colour or full draft; unchanged.");return TRUE;}
        updatePictureDraft(wnd,*d);return TRUE;
    }
    case 334:case 335:{
        std::optional<examples::PictureRect> crop;
        if(LOWORD(wp)==335){
            auto x=authoringNumber(authorText(d->fields[1]),0,512),y=authoringNumber(authorText(d->fields[2]),0,512);
            auto w=authoringNumber(authorText(d->fields[3]),1,512),h=authoringNumber(authorText(d->fields[4]),1,512);
            if(!x||!y||!w||!h){SetWindowTextA(d->status,"Invalid crop; text and draft retained.");return TRUE;}
            crop=examples::PictureRect{int(*x),int(*y),int(*w),int(*h)};
        }
        auto text=d->draft.copyClipboard(crop);
        if(!text){SetWindowTextA(d->status,"Invalid crop; text and draft retained.");return TRUE;}
        setPictureClipboardText(d->clipboard,*text);
        SetWindowTextA(d->status,"Palette text copied to text box; draft unchanged.");return TRUE;
    }
    case 336:case 337:{
        auto text=pictureClipboardText(d->clipboard);
        const bool fresh=LOWORD(wp)==337;
        auto x=fresh?std::optional<unsigned>(0):authoringNumber(authorText(d->fields[1]),0,512);
        auto y=fresh?std::optional<unsigned>(0):authoringNumber(authorText(d->fields[2]),0,512);
        auto rule=SendMessageW(d->pasteRule,CB_GETCURSEL,0,0);
        if(!text||!x||!y||rule<0||rule>2||
            !d->draft.addClipboard({std::move(*text),int(*x),int(*y),static_cast<examples::MotifPaste>(rule),fresh})){
            SetWindowTextA(d->status,"Invalid, no-op or out-of-bounds picture text; draft retained.");return TRUE;
        }
        updatePictureDraft(wnd,*d);return TRUE;
    }
    case 338:{
        if(!d->preview)return TRUE;
        CanvasFrameDialog frame{d->preview->picture};NativeAuthorTemplate t;t.dialog.cy=169;
        const auto result=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,canvasFrameProc,reinterpret_cast<LPARAM>(&frame));
        if(result==IDOK&&frame.reviewed&&frame.submitted){
            if(d->draft.stageCanvas(frame.source,*frame.reviewed,*frame.submitted,frame.allowCrop))updatePictureDraft(wnd,*d);
            else SetWindowTextA(d->status,"No-op, stale or invalid frame; draft unchanged.");
        }
        return TRUE;
    }
    case 339:{
        if(!d->preview)return TRUE;
        WrapPictureDialog wrap{d->preview->picture};NativeAuthorTemplate t;t.dialog.cy=169;
        const auto result=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,wrapPictureProc,reinterpret_cast<LPARAM>(&wrap));
        if(result==IDOK&&wrap.reviewed&&wrap.submitted){
            if(d->draft.stagePictureWrap(wrap.source,*wrap.reviewed,*wrap.submitted))updatePictureDraft(wnd,*d);
            else SetWindowTextA(d->status,"No-op, stale or invalid wrap; draft unchanged.");
        }
        return TRUE;
    }
    case 331:d->draft.undo();updatePictureDraft(wnd,*d);return TRUE;
    case 332:d->draft.redo();updatePictureDraft(wnd,*d);return TRUE;
    case IDOK:
        if(!d->preview||!d->preview->changedCoordinates){SetWindowTextA(d->status,"No net edits to accept.");return TRUE;}
        if(MessageBoxA(wnd,d->beginnerSample?"Keep this separate sample and choose a save file? Your current picture will not change.":
                       "Accept this drawing as a fresh toy picture? Default session state and thirds replace the current unworked setup.",
                       d->beginnerSample?"Confirm separate sample":"Confirm fresh fictional drawing",MB_OKCANCEL|MB_ICONQUESTION)!=IDOK)return TRUE;
        EndDialog(wnd,IDOK);return TRUE;
    case IDCANCEL:EndDialog(wnd,IDCANCEL);return TRUE;
    }
    return FALSE;
}
void pictureAction(HWND wnd,App& a){
    a.running=false;
    auto draft=FreshPictureDraft::begin(a.session);
    if(!draft){a.message=a.pictureWorkspace?"This picture cannot be edited as fresh. Save it or open a fresh picture.":"Fresh undamaged tick-zero picture required; worked trial retained.";return;}
    PictureDialog edit{std::move(*draft)};NativeAuthorTemplate t;t.dialog.cx=pictureDialogWidth;t.dialog.cy=pictureDialogHeight;
    const auto outcome=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,pictureProc,
                                               reinterpret_cast<LPARAM>(&edit));
    if(outcome!=IDOK){a.message=a.pictureWorkspace?"Drawing cancelled. Picture unchanged.":"Picture draft cancelled; specimen unchanged.";return;}
    try{
        if(!edit.draft.accept(a.session,true)){a.message="Stale or empty picture draft refused; trial unchanged.";return;}
        a.cardPlan.clear();a.pairedPictures.clear();if(a.filmPatches.enabled())a.filmPatches.toggle();
        a.editMask=false;a.editRegions=false;a.damageOverlay=true;a.chamberScroll=0;
        a.message=a.pictureWorkspace?"Drawing accepted. Save it to keep a file.":"Fresh fictional picture loaded. New thirds; default toy state.";
    }catch(const std::exception& e){a.message=e.what();}
}
// An original fictional palette motif, built entirely from the same bounded
// editable shape strokes. The caller supplies a NEW isolated local Session.
std::optional<FreshPictureDraft> lanternValleyDraft(const Session& sample){
    auto d=FreshPictureDraft::begin(sample);
    if(!d||d->source().width!=96||d->source().height!=58)return {};
    using Shape=examples::StencilShape;
    auto add=[&](Shape shape,int x,int y,int w,int h,unsigned colour){
        examples::PictureStroke stroke{x,y,w,h};
        stroke.shape=shape;stroke.paint=static_cast<Material>(colour);
        return d->add(stroke);
    };
    // Empty night sky, a crescent, stars, distant ridges, sheltered valley,
    // mirrored lantern towers and a bright water reflection.
    if(!add(Shape::Rectangle,0,0,96,58,0)||
       !add(Shape::Ellipse,64,5,22,22,2)||!add(Shape::Ellipse,71,3,18,19,0)||
       !add(Shape::Diamond,11,8,5,5,3)||!add(Shape::Diamond,30,4,3,3,4)||
       !add(Shape::Diamond,48,14,5,5,3)||!add(Shape::Diamond,89,9,3,3,4)||
       !add(Shape::Diamond,0,19,54,39,7)||!add(Shape::Diamond,42,20,54,38,7)||
       !add(Shape::Ellipse,0,31,63,27,6)||!add(Shape::Ellipse,39,32,57,26,6)||
       !add(Shape::Rectangle,0,49,96,9,5)||!add(Shape::Ellipse,7,43,55,15,5)||
       !add(Shape::Ellipse,33,43,56,15,5)||!add(Shape::Diamond,39,38,18,20,4)||
       !add(Shape::Rectangle,46,46,3,12,1)||
       !add(Shape::Rectangle,19,26,7,18,1)||!add(Shape::Diamond,15,22,15,9,3)||
       !add(Shape::Rectangle,21,29,3,5,2)||!add(Shape::Rectangle,21,36,3,4,2)||
       !add(Shape::Rectangle,72,28,7,17,1)||!add(Shape::Diamond,68,24,15,9,3)||
       !add(Shape::Rectangle,74,31,3,5,2)||!add(Shape::Rectangle,74,38,3,4,2)||
       !add(Shape::Rectangle,17,47,12,2,2)||!add(Shape::Rectangle,69,48,12,2,2))return {};
    return d;
}
bool editLanternValley(HWND wnd,Session& sample){
    auto draft=lanternValleyDraft(sample);
    if(!draft)return false;
    PictureDialog edit{std::move(*draft)};edit.beginnerSample=true;
    NativeAuthorTemplate t;t.dialog.cx=pictureDialogWidth;t.dialog.cy=pictureDialogHeight;
    const auto outcome=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,pictureProc,reinterpret_cast<LPARAM>(&edit));
    return outcome==IDOK&&edit.draft.accept(sample,true);
}
void beginnerSampleAction(HWND wnd,App& a){
    try{
        App sample;sample.pictureWorkspace=true;
        if(!editLanternValley(wnd,sample.session)){a.message="Sample closed. Your current picture is unchanged.";return;}
        // Existing explicit save chooser, but its only source is the local
        // sample Session. Never assign, reset, or save the owner's active one.
        fileAction(wnd,sample,true,L"Save Lantern Valley as a separate picture");
        a.message=sample.message=="Picture saved. Open this file later."?
            "Sample saved separately. Open it when you want; your current picture is unchanged.":
            "Sample closed. Your current picture is unchanged.";
    }catch(const std::exception& e){a.message=e.what();}
}
// A beginner guide only: no automatic edits, reset, or simulation steps.
struct BeginnerGuideDialog {
    bool canDraw=false;
    HWND draw=nullptr;
    int selection=IDCANCEL;
};
INT_PTR CALLBACK beginnerGuideProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* d=reinterpret_cast<BeginnerGuideDialog*>(GetWindowLongPtrW(wnd,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<BeginnerGuideDialog*>(lp);
        SetWindowLongPtrW(wnd,DWLP_USER,reinterpret_cast<LONG_PTR>(d));
        SetWindowTextA(wnd,"Start here - your first picture");
        pictureThemeControl(wnd,"STATIC","1. What am I looking at?",SS_LEFT,10,7,345,13,410);
        pictureThemeControl(wnd,"STATIC","The left picture is the starting point (or a saved earlier view). The right picture is the current result. Each tiny square is one colour; 0 means empty.",SS_LEFT,10,24,345,28,411);
        pictureThemeControl(wnd,"STATIC","2. Try a drawing, without changing the original",SS_LEFT,10,49,345,13,412);
        pictureThemeControl(wnd,"STATIC","Open the picture editor. X and Y choose where to start. W and H are the width and height of a shape; try 5 and 3. Choose a colour number, then Add stroke.",SS_LEFT,10,64,345,27,413);
        pictureThemeControl(wnd,"STATIC","3. Keep it only when you like it",SS_LEFT,10,94,345,13,414);
        pictureThemeControl(wnd,"STATIC","The preview changes first. Undo or Redo lets you try again. Accept fresh keeps the drawing; Cancel leaves the original alone. Save keeps a file you can Open later.",SS_LEFT,10,109,345,28,415);
        pictureThemeControl(wnd,"STATIC",d->canDraw?"Try sample opens an editable Lantern Valley example separately. Your own picture stays unchanged.":
            "This picture cannot be edited as fresh. Try sample is separate and never replaces your current picture.",SS_LEFT,10,141,345,25,416);
        d->draw=pictureThemeControl(wnd,"BUTTON","Edit picture...",BS_PUSHBUTTON|WS_TABSTOP,10,170,75,21,417);
        pictureThemeControl(wnd,"BUTTON","Try sample...",BS_PUSHBUTTON|WS_TABSTOP,89,170,78,21,420);
        pictureThemeControl(wnd,"BUTTON","Open saved...",BS_PUSHBUTTON|WS_TABSTOP,171,170,70,21,418);
        pictureThemeControl(wnd,"BUTTON","Save current...",BS_PUSHBUTTON|WS_TABSTOP,245,170,70,21,419);
        pictureThemeControl(wnd,"BUTTON","Close",BS_PUSHBUTTON|WS_TABSTOP,319,170,36,21,IDCANCEL);
        EnableWindow(d->draw,d->canDraw);return TRUE;
    }
    if(!d)return FALSE;
    if(auto themed=pictureThemeMessage(wnd,msg,wp,lp))return themed;
    if(msg!=WM_COMMAND)return FALSE;
    switch(LOWORD(wp)){
    case 417:if(d->canDraw){d->selection=417;EndDialog(wnd,417);}return TRUE;
    case 418:d->selection=418;EndDialog(wnd,418);return TRUE;
    case 419:d->selection=419;EndDialog(wnd,419);return TRUE;
    case 420:d->selection=420;EndDialog(wnd,420);return TRUE;
    case IDCANCEL:EndDialog(wnd,IDCANCEL);return TRUE;
    }
    return FALSE;
}
void beginnerGuideAction(HWND wnd,App& a){
    // Showing help does not advance or replace the picture.
    a.running=false;
    BeginnerGuideDialog guide{bool(FreshPictureDraft::begin(a.session))};
    NativeAuthorTemplate t;t.dialog.cy=198;
    const auto response=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,beginnerGuideProc,reinterpret_cast<LPARAM>(&guide));
    if(response!=guide.selection)return;
    if(response==417)pictureAction(wnd,a);
    else if(response==418||response==419)fileAction(wnd,a,response==419);
    else if(response==420)beginnerSampleAction(wnd,a);
}

// Scientific onboarding is informational. It never changes a model setting,
// suggests a physical recipe, or applies a sample/operation to a session.
INT_PTR CALLBACK scientificGuideProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){
        SetWindowTextA(wnd,"SIFTWORKS - scientific model guide");
        pictureThemeControl(wnd,"STATIC","MODEL SCOPE",SS_LEFT,10,7,345,13,510);
        pictureThemeControl(wnd,"STATIC","This is a qualitative two-dimensional material lattice, not a calibrated equipment or chemistry predictor. Colours identify material categories, not measured images.",SS_LEFT,10,24,345,32,511);
        pictureThemeControl(wnd,"STATIC","REFERENCE AND CURRENT CROSS-SECTIONS",SS_LEFT,10,61,345,13,512);
        pictureThemeControl(wnd,"STATIC","The left image shows the original or frozen checkpoint; current is committed state. Changes overlay and cumulative ledger always use the original, even when the left image is frozen.",SS_LEFT,10,77,345,32,513);
        pictureThemeControl(wnd,"STATIC","INTERPRETING DIAGNOSTICS",SS_LEFT,10,114,345,13,514);
        pictureThemeControl(wnd,"STATIC","Inputs are normalized model controls, not physical equipment setpoints. Distances and occupancy are in cells; ledger counts and stored damage indices are model quantities, not physical rates or calibrated measurements.",SS_LEFT,10,130,345,39,515);
        pictureThemeControl(wnd,"STATIC","SESSION AND MODEL LIMITS",SS_LEFT,10,174,345,13,516);
        pictureThemeControl(wnd,"STATIC","Save/Open retain the existing simulation session. F2 switches the presentation to cross-section inspection. Treat model output as qualitative until independently validated for a physical application.",SS_LEFT,10,190,345,32,517);
        pictureThemeControl(wnd,"BUTTON","Close",BS_DEFPUSHBUTTON|WS_TABSTOP,285,227,70,21,IDCANCEL);
        return TRUE;
    }
    if(auto themed=pictureThemeMessage(wnd,msg,wp,lp))return themed;
    if(msg==WM_CLOSE||(msg==WM_COMMAND&&(LOWORD(wp)==IDCANCEL||LOWORD(wp)==IDOK))){EndDialog(wnd,IDCANCEL);return TRUE;}
    return FALSE;
}
void scientificGuideAction(HWND wnd,App& a){
    a.running=false;
    NativeAuthorTemplate t;t.dialog.cy=255;
    DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,scientificGuideProc,0);
}

void galleryAction(HWND wnd,App& a){
    a.running=false;a.session.pauseSequence();
    if(a.session.sequence()||a.session.pendingSurface()){
        a.message="Clear the authored sequence or finish the pending surface cycle before replacing a specimen.";return;
    }
    AuthoringDialog draft;draft.gallery=true;
    if(!editAuthoring(wnd,draft)){a.message="Gallery authoring cancelled; specimen unchanged.";return;}
    const bool worked=a.session.lab().tick()!=0||a.session.afterEtch();
    if(worked&&MessageBoxA(wnd,"Replace the current worked trial with a fresh drawing? Save it first if needed.",
        "Replace virtual trial",MB_OKCANCEL|MB_ICONQUESTION)!=IDOK){a.message="Gallery replacement cancelled.";return;}
    try{
        if(!a.session.authorGallery(draft.drawing,worked)){a.message="Gallery refused; specimen unchanged.";return;}
        a.cardPlan.clear();a.pairedPictures.clear();a.editMask=false;a.editRegions=false;a.damageOverlay=true;
        a.message="Edited layer gallery loaded, with three measurement windows. Start a virtual sequence or step manually.";
    }catch(const std::exception& e){a.message=e.what();}
}
void sequenceAction(HWND wnd,App& a,int x,int y){
    a.running=false;a.session.pauseSequence();
    HMENU menu=CreatePopupMenu();
    if(!menu){a.message="Cannot open sequence menu.";return;}
    AppendMenuA(menu,MF_STRING,1,"Inspect both stages (paused snapshot)");
    if(a.session.sequence())AppendMenuA(menu,MF_STRING,2,"Clear sequence (keep specimen/history)");
    else AppendMenuA(menu,MF_STRING,3,"Edit and author two-stage sequence...");
    POINT pt{x,y};ClientToScreen(wnd,&pt);
    auto cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,wnd,nullptr);
    DestroyMenu(menu);if(!cmd)return;
    if(cmd==2){
        a.session.clearSequence();a.message="Sequence cleared; existing specimen/history retained.";return;
    }
    if(cmd==3){
        Mode prep=Mode::ReferenceEtch,coat=Mode::ReferenceDeposit;
        if(auto t=examples::experimentTemplate(a.session.lab().reference())){
            auto choice=a.cardPlan.resolve(*t);
            if(sequencePreparation(choice.preparation))prep=choice.preparation;
            if(sequenceCoating(choice.coating))coat=choice.coating;
        }
        AuthoringDialog draft;draft.plan={{prep,70,40,8},{coat,70,50,8}};
        if(!editAuthoring(wnd,draft)){a.message="Sequence authoring cancelled; no trial changes.";return;}
        if(!a.session.authorSequence(draft.plan)){a.message="Fresh compatible specimen required; existing state retained.";return;}
        a.editMask=false;a.editRegions=false;
    }
    const auto info=a.session.sequencePassport();
    MessageBoxA(wnd,info.c_str(),"Virtual sequence",MB_OK|MB_ICONINFORMATION);
    a.message=a.session.sequenceText();
}
struct EdgeDialog { std::string text; HWND report{}; };
INT_PTR CALLBACK edgeProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){
        auto* d=reinterpret_cast<EdgeDialog*>(lp);
        SetWindowTextA(wnd,"Virtual picture edge census - read only");
        authorControl(wnd,"STATIC","Original / committed live colour pairs. Scroll or select text to copy.",SS_LEFT,10,8,345,12,351);
        std::string crlf;for(char c:d->text){if(c=='\n')crlf+='\r';crlf+=c;}
        d->report=authorControl(wnd,"EDIT",crlf.c_str(),ES_MULTILINE|ES_READONLY|WS_VSCROLL|WS_HSCROLL|ES_AUTOVSCROLL|ES_AUTOHSCROLL|WS_TABSTOP,10,26,345,201,352);
        if(d->report)SendMessageW(d->report,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)),TRUE);
        const auto close=authorControl(wnd,"BUTTON","Close",BS_DEFPUSHBUTTON|WS_TABSTOP,289,234,66,19,IDOK);
        if(!d->report||!close){EndDialog(wnd,IDCANCEL);return TRUE;}
        SendMessageW(d->report,EM_SETSEL,0,0);
        return TRUE;
    }
    if(msg==WM_CLOSE||(msg==WM_COMMAND&&(LOWORD(wp)==IDOK||LOWORD(wp)==IDCANCEL))){
        EndDialog(wnd,IDOK);return TRUE;
    }
    return FALSE;
}
void pictureEdgesAction(HWND wnd,App& a){
    a.running=false;
    try{
        EdgeDialog data{pictureEdgeText(a.session)};NativeAuthorTemplate t;t.dialog.cy=263;
        DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,edgeProc,reinterpret_cast<LPARAM>(&data));
        a.message="Picture edge census inspected; committed geometry and measurement windows unchanged.";
    }catch(const std::exception& e){a.message=e.what();}
}
// Explicit virtual cell-column query: immutable during modal, no paint-time sweeps.
std::string columnReport(const Session& s,const std::string& input){
    int x=-1;
    const auto parsed=std::from_chars(input.data(),input.data()+input.size(),x);
    const auto& reference=s.lab().reference();
    if(input.empty()||parsed.ec!=std::errc{}||parsed.ptr!=input.data()+input.size()||x<0||x>=reference.width)
        return "Column refused. Enter an integer from 0 to "+std::to_string(reference.width-1)+".";
    const auto t=processes::observePictureColumnTrace(s,x,0,reference.height);
    if(!t)return "Column refused: incompatible committed pictures.";
    std::ostringstream out;
    out<<"Column "<<t->x<<" | rows ["<<t->begin<<","<<t->end<<")\n"
       <<"Unitless drawing cells; not physical thickness. Pending surface excluded.\n"
       <<"Committed entries: "<<t->committedEntries<<" | pending: "<<(t->pendingSurface?"yes":"no")<<"\n"
       <<"Changed reference -> live: "<<t->changedFromReference<<"\n";
    if(t->bookmarked)out<<"Reference -> frozen: "<<*t->changedAtBookmark
        <<" | frozen -> live: "<<*t->changedSinceBookmark<<"\n";
    auto stage=[&](const char* label,const processes::ColumnTraceStage& rows){
        out<<"\n"<<label<<" (top to bottom, end excluded)\n";
        for(const auto& i:rows.intervals)out<<"["<<i.begin<<","<<i.end<<")  "<<matName(i.colour)<<"\n";
    };
    stage("ORIGINAL",t->reference);
    if(t->bookmarked)stage("FROZEN AFTER ETCH",*t->bookmarked);
    stage("COMMITTED LIVE",t->current);
    return out.str();
}
struct ColumnDialog {
    const Session& session;
    int initial;
    HWND input{},report{};
};
void refreshColumn(ColumnDialog& d){
    const auto result=columnReport(d.session,authorText(d.input));
    std::string crlf;for(char c:result){if(c=='\n')crlf+='\r';crlf+=c;}
    SetWindowTextA(d.report,crlf.c_str());
    SendMessageW(d.report,EM_SETSEL,0,0);
    SendMessageW(d.report,EM_SCROLLCARET,0,0);
}
INT_PTR CALLBACK columnProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* d=reinterpret_cast<ColumnDialog*>(GetWindowLongPtrW(wnd,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<ColumnDialog*>(lp);SetWindowLongPtrW(wnd,DWLP_USER,reinterpret_cast<LONG_PTR>(d));
        SetWindowTextA(wnd,"Virtual picture column - read only");
        auto label="Column X, 0 to "+std::to_string(d->session.lab().reference().width-1)+":";
        authorControl(wnd,"STATIC",label.c_str(),SS_LEFT,10,9,120,12,361);
        d->input=authorControl(wnd,"EDIT",std::to_string(d->initial).c_str(),ES_AUTOHSCROLL|WS_TABSTOP,130,7,54,17,362);
        auto inspect=authorControl(wnd,"BUTTON","Inspect",BS_DEFPUSHBUTTON|WS_TABSTOP,190,7,63,17,363);
        d->report=authorControl(wnd,"EDIT","",ES_MULTILINE|ES_READONLY|WS_VSCROLL|WS_HSCROLL|ES_AUTOVSCROLL|ES_AUTOHSCROLL|WS_TABSTOP,10,30,345,197,364);
        auto close=authorControl(wnd,"BUTTON","Close",BS_PUSHBUTTON|WS_TABSTOP,289,234,66,19,IDOK);
        if(!d->input||!d->report||!inspect||!close){EndDialog(wnd,IDCANCEL);return TRUE;}
        SendMessageW(d->input,EM_SETLIMITTEXT,12,0);
        SendMessageW(d->report,EM_SETLIMITTEXT,200000,0);
        SendMessageW(d->report,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)),TRUE);
        refreshColumn(*d);
        return TRUE;
    }
    if(msg==WM_COMMAND&&d&&LOWORD(wp)==363){refreshColumn(*d);return TRUE;}
    if(msg==WM_CLOSE||(msg==WM_COMMAND&&(LOWORD(wp)==IDOK||LOWORD(wp)==IDCANCEL))){
        EndDialog(wnd,IDOK);return TRUE;
    }
    return FALSE;
}
void pictureColumnAction(HWND wnd,App& a){
    a.running=false;
    RECT r{};GetClientRect(wnd,&r);auto l=layout(a,width(r),height(r));
    const auto& ref=a.session.lab().reference();int x=ref.width/2;
    for(auto im:{l.originalImage,l.currentImage})if(contains(im,a.mouseX,a.mouseY))
        x=(a.mouseX-im.left)*ref.width/width(im);
    try{
        ColumnDialog d{a.session,x};NativeAuthorTemplate t;t.dialog.cy=263;
        DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,columnProc,reinterpret_cast<LPARAM>(&d));
        a.message="Column inspected; committed geometry and measurement windows unchanged.";
    }catch(const std::exception& e){a.message=e.what();}
}
struct MotifDialog {
    const Session& session;
    HWND input{},report{},origin{};
};
void refreshMotif(MotifDialog& d){
    std::istringstream in(authorText(d.input));
    const auto result=pictureMotifText(d.session,in);
    const std::string message=result?*result:std::string("Motif refused. ")+motifUsage;
    std::string crlf;for(char c:message){if(c=='\n')crlf+='\r';crlf+=c;}
    SetWindowTextA(d.report,crlf.c_str());
    SendMessageW(d.report,EM_SETSEL,0,0);SendMessageW(d.report,EM_SCROLLCARET,0,0);
}
void refreshMotifOrigin(MotifDialog& d){
    std::istringstream bounds(authorText(d.input));std::ostringstream query;
    int n=0,v=0;for(;n<8&&bounds>>v;++n)query<<v<<' ';
    // Reuse the validated search bounds, regardless of its displayed page.
    int page=0;std::string extra;bounds>>std::ws;
    const bool valid=n==8&&(bounds.eof()||((bounds>>page)&&page>=0&&!(bounds>>extra)));
    query<<authorText(d.origin);
    std::istringstream in(query.str());
    const auto result=valid?pictureMotifOriginText(d.session,in):std::nullopt;
    const std::string message=result?*result:std::string("Origin refused. ")+motifOriginUsage;
    std::string crlf;for(char c:message){if(c=='\n')crlf+='\r';crlf+=c;}
    SetWindowTextA(d.report,crlf.c_str());
    SendMessageW(d.report,EM_SETSEL,0,0);SendMessageW(d.report,EM_SCROLLCARET,0,0);
}
INT_PTR CALLBACK motifProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* d=reinterpret_cast<MotifDialog*>(GetWindowLongPtrW(wnd,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<MotifDialog*>(lp);SetWindowLongPtrW(wnd,DWLP_USER,reinterpret_cast<LONG_PTR>(d));
        SetWindowTextA(wnd,"Fictional palette motif search - read only");
        const auto& ref=d->session.lab().reference();
        auto label="Original tile L T R B; search L T R B; optional page (0-based).";
        authorControl(wnd,"STATIC",label,SS_LEFT,10,6,345,12,371);
        auto initial="0 0 1 1 0 0 "+std::to_string(ref.width)+" "+std::to_string(ref.height)+" 0";
        d->input=authorControl(wnd,"EDIT",initial.c_str(),ES_AUTOHSCROLL|WS_TABSTOP,10,21,265,17,372);
        auto search=authorControl(wnd,"BUTTON","Find",BS_DEFPUSHBUTTON|WS_TABSTOP,282,21,73,17,373);
        d->report=authorControl(wnd,"EDIT","Choose explicit bounds and click Find.",ES_MULTILINE|ES_READONLY|WS_VSCROLL|WS_HSCROLL|ES_AUTOVSCROLL|ES_AUTOHSCROLL|WS_TABSTOP,10,65,345,162,374);
        authorControl(wnd,"STATIC","Origin X Y offset:",SS_LEFT,10,48,100,12,375);
        d->origin=authorControl(wnd,"EDIT","0 0 0",ES_AUTOHSCROLL|WS_TABSTOP,111,44,164,17,376);
        auto trace=authorControl(wnd,"BUTTON","Trace",BS_PUSHBUTTON|WS_TABSTOP,282,44,73,17,377);
        auto close=authorControl(wnd,"BUTTON","Close",BS_PUSHBUTTON|WS_TABSTOP,289,234,66,19,IDOK);
        if(!d->input||!d->report||!d->origin||!trace||!search||!close){EndDialog(wnd,IDCANCEL);return TRUE;}
        SendMessageW(d->input,EM_SETLIMITTEXT,64,0);
        SendMessageW(d->report,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)),TRUE);
        return TRUE;
    }
    if(msg==WM_COMMAND&&d&&LOWORD(wp)==373){refreshMotif(*d);return TRUE;}
    if(msg==WM_COMMAND&&d&&LOWORD(wp)==377){refreshMotifOrigin(*d);return TRUE;}
    if(msg==WM_CLOSE||(msg==WM_COMMAND&&(LOWORD(wp)==IDOK||LOWORD(wp)==IDCANCEL))){EndDialog(wnd,IDOK);return TRUE;}
    return FALSE;
}
void pictureMotifAction(HWND wnd,App& a){
    a.running=false;
    try{MotifDialog d{a.session};NativeAuthorTemplate t;t.dialog.cy=263;
        DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,wnd,motifProc,reinterpret_cast<LPARAM>(&d));
        a.message="Motif inspected; committed picture and measurement windows unchanged.";
    }catch(const std::exception& e){a.message=e.what();}
}
void coatingObservationAction(HWND wnd,App& a){
    a.running=false;
    try{const auto info=coatingObservationText(a.session);
        MessageBoxA(wnd,info.c_str(),"Virtual coating observation - read only",MB_OK|MB_ICONINFORMATION);
        a.message="Coating observation inspected; no simulation or measurement changes.";
    }catch(const std::exception& e){a.message=e.what();}
}
void activityChronicleAction(HWND wnd,App& a){
    a.running=false;
    try{
        const auto c=processes::observeActivity(a.session);
        const auto pages=activityPageCount(c);
        auto page=pages;
        for(;;){
            auto info=activityChronicleText(c,page);
            if(pages==1){
                MessageBoxA(wnd,info.c_str(),"Virtual activity chronicle - read only",MB_OK|MB_ICONINFORMATION);
                break;
            }
            info+="\n\nYes: older page. No: newer page. Cancel: close.";
            if(page==1)info+="\nAlready at earliest page.";
            if(page==pages)info+="\nAlready at latest page.";
            const auto choice=MessageBoxA(wnd,info.c_str(),"Virtual activity chronicle - read only",MB_YESNOCANCEL|MB_ICONINFORMATION|MB_DEFBUTTON3);
            if(choice==IDYES&&page>1)--page;
            else if(choice==IDNO&&page<pages)++page;
            else if(choice!=IDYES&&choice!=IDNO)break;
        }
        a.message="Activity history inspected; committed trial and measurements unchanged.";
    }catch(const std::exception& e){a.message=e.what();}
}
// Two independent snapshots never replace the active Session. Stop the timer
// before opening modal dialogs, just as ordinary read-only views do.
std::optional<std::filesystem::path> pickEndpoint(HWND wnd,const wchar_t* title){
    wchar_t path[MAX_PATH]=L"";
    OPENFILENAMEW d{};d.lStructSize=sizeof(d);d.hwndOwner=wnd;d.lpstrTitle=title;
    d.lpstrFilter=L"Saved experiment (*.siftplasma)\0*.siftplasma\0All files\0*.*\0";
    d.lpstrFile=path;d.nMaxFile=MAX_PATH;d.lpstrDefExt=L"siftplasma";
    d.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&d))return std::nullopt;
    return std::filesystem::path(path);
}
void compareSavesAction(HWND wnd,App& a,int x,int y){
    a.running=false;
    try{
        auto leftPath=pickEndpoint(wnd,L"Select LEFT saved virtual experiment");
        if(!leftPath)return;
        auto rightPath=pickEndpoint(wnd,L"Select RIGHT saved virtual experiment");
        if(!rightPath)return;
        auto left=loadEndpoint(*leftPath),right=loadEndpoint(*rightPath);
        if(left.lab().reference()!=right.lab().reference())
            throw std::runtime_error("Comparison refused: saved references differ (including label, mask or severity)");
        const auto layouts=processes::referenceLayouts(left.lab().reference());
        HMENU menu=CreatePopupMenu();
        if(!menu)throw std::runtime_error("Cannot open comparison windows menu");
        for(unsigned i=0;i<layouts.size();++i)AppendMenuA(menu,MF_STRING,1+i,layouts[i].name);
        if(!left.regions().empty())AppendMenuA(menu,MF_STRING,10,"Use LEFT saved windows (both endpoints)");
        if(!right.regions().empty())AppendMenuA(menu,MF_STRING,11,"Use RIGHT saved windows (both endpoints)");
        if(!a.session.regions().empty()&&a.session.lab().reference()==left.lab().reference())
            AppendMenuA(menu,MF_STRING,12,"Use ACTIVE windows (both endpoints, no edits)");
        POINT pt{x,y};ClientToScreen(wnd,&pt);
        auto cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,wnd,nullptr);
        DestroyMenu(menu);if(!cmd)return;
        std::vector<processes::FeatureWindow> windows;
        if(cmd>=1&&cmd<=layouts.size())windows=layouts[cmd-1].windows;
        else if(cmd==10)windows=left.regions();else if(cmd==11)windows=right.regions();
        else if(cmd==12)windows=a.session.regions();else return;
        auto result=requireEndpointComparison(left,right,windows);
        for(std::size_t i=0;i<result.regions.size();++i){
            auto info=endpointRegionText(result,i);
            if(result.regions.size()==1)MessageBoxA(wnd,info.c_str(),"Saved endpoints - read only",MB_OK|MB_ICONINFORMATION);
            else{
                info+="\n\nOK: next region / finish. Cancel: close comparison.";
                if(MessageBoxA(wnd,info.c_str(),"Saved endpoints - read only",MB_OKCANCEL|MB_ICONINFORMATION)==IDCANCEL)break;
            }
        }
        a.message="Saved endpoints compared; active geometry, stock, history and windows unchanged.";
    }catch(const std::exception& e){a.message=e.what();MessageBoxA(wnd,e.what(),"Saved endpoint comparison refused",MB_OK|MB_ICONERROR);}
}
void exportReport(HWND wnd,App& a){
    a.running=false;a.editMask=false;a.editRegions=false;
    if(!a.session.afterEtch()){a.message="Freeze after etch before exporting a workflow report.";return;}
    wchar_t path[MAX_PATH]=L"";
    OPENFILENAMEW d{};d.lStructSize=sizeof(d);d.hwndOwner=wnd;d.lpstrFilter=L"Workflow report (*.csv)\0*.csv\0All files\0*.*\0";
    d.lpstrFile=path;d.nMaxFile=MAX_PATH;d.lpstrDefExt=L"csv";d.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_OVERWRITEPROMPT;
    if(!GetSaveFileNameW(&d))return;
    try{
        std::ofstream f(std::filesystem::path(path),std::ios::binary);
        writeWorkflowReport(a.session,f);f.close();if(!f)throw std::runtime_error("workflow report write failed");
        a.message="Workflow CSV exported (dimensionless grid cells, face incidences and stored severity).";
    }catch(const std::exception& e){a.message=e.what();MessageBoxA(wnd,e.what(),"Report failed",MB_OK|MB_ICONERROR);}
}
void updateBar(HWND wnd,App& a,int x){
    RECT client{};GetClientRect(wnd,&client);auto l=layout(a,width(client),height(client));
    const auto b=l.bars[a.dragging];a.knob(a.dragging,static_cast<unsigned>(std::clamp((x-static_cast<int>(b.left))*100/std::max(1,width(b)-1),0,100)));
}
LRESULT CALLBACK proc(HWND wnd,UINT msg,WPARAM w,LPARAM p){
    auto* a=reinterpret_cast<App*>(GetWindowLongPtrW(wnd,GWLP_USERDATA));
    if(msg==WM_NCCREATE){
        auto* cs=reinterpret_cast<CREATESTRUCTW*>(p);a=static_cast<App*>(cs->lpCreateParams);SetWindowLongPtrW(wnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(a));
    }
    if(!a)return DefWindowProcW(wnd,msg,w,p);
    switch(msg){
    case WM_CREATE:SetTimer(wnd,1,100,nullptr);return 0;
    case WM_GETMINMAXINFO:{auto* mm=reinterpret_cast<MINMAXINFO*>(p);mm->ptMinTrackSize={1160,775};return 0;}
    case WM_SIZE:{
        RECT r{};GetClientRect(wnd,&r);
        if(!a->pictureWorkspace&&width(r)>0&&height(r)>0)a->chamberScroll=layout(*a,width(r),height(r)).viewport.offset;
        InvalidateRect(wnd,nullptr,FALSE);return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(wnd,&ps);RECT r{};GetClientRect(wnd,&r);const int ww=width(r),hh=height(r);
        if(ww>0&&hh>0){HDC mem=CreateCompatibleDC(dc);HBITMAP bitmap=CreateCompatibleBitmap(dc,ww,hh);auto old=SelectObject(mem,bitmap);
          render(mem,*a,ww,hh);BitBlt(dc,0,0,ww,hh,mem,0,0,SRCCOPY);SelectObject(mem,old);DeleteObject(bitmap);DeleteDC(mem);}
        EndPaint(wnd,&ps);return 0;}
    case WM_TIMER:if(a->running&&!a->pictureWorkspace){a->advance();InvalidateRect(wnd,nullptr,FALSE);}return 0;
    case WM_ACTIVATE:if(LOWORD(w)==WA_INACTIVE){a->running=false;if(a->session.sequence())a->session.pauseSequence();InvalidateRect(wnd,nullptr,FALSE);}return 0;
    case WM_KEYDOWN:
        if(p&(1LL<<30))return 0;
        if(w==VK_F1)scientificGuideAction(wnd,*a);else if(w==VK_F2){if(a->dragging>=0){a->dragging=-1;ReleaseCapture();}a->apply(Action::WorkspaceView);}
        else if(a->pictureWorkspace){
            if(w=='C')a->apply(Action::PictureChanges);
            else if(w==VK_ESCAPE)a->message="Picture unchanged.";
            else return 0;
        }else if(w==VK_SPACE)a->apply(Action::Run);else if(w=='N')a->apply(Action::Step);else if(w=='R')a->apply(Action::Reset);
        else if(w=='P')a->apply(Action::FilmPatches);
        else if(w=='E')pictureEdgesAction(wnd,*a);
        else if(w=='C')a->apply(Action::PictureChanges);
        else if(w=='T')pictureColumnAction(wnd,*a);
        else if(w=='J')pictureMotifAction(wnd,*a);
        else if(w==VK_ESCAPE){a->running=false;if(a->session.sequence())a->session.pauseSequence();a->message="Paused.";}else return DefWindowProcW(wnd,msg,w,p);
        InvalidateRect(wnd,nullptr,FALSE);return 0;
    case WM_MOUSEWHEEL:{
        if(a->pictureWorkspace)return 0;
        POINT point{GET_X_LPARAM(p),GET_Y_LPARAM(p)};ScreenToClient(wnd,&point);
        RECT r{};GetClientRect(wnd,&r);auto l=layout(*a,width(r),height(r));
        if(contains(l.chamber,point.x,point.y)&&l.viewport.scrollable()){
            a->chamberScroll=l.viewport.move(-GET_WHEEL_DELTA_WPARAM(w)*64/WHEEL_DELTA);
            InvalidateRect(wnd,nullptr,FALSE);return 0;
        }
        return DefWindowProcW(wnd,msg,w,p);}
    case WM_LBUTTONDOWN:{
        const bool wasPicture=a->pictureWorkspace;
        int x=GET_X_LPARAM(p),y=GET_Y_LPARAM(p);RECT r{};GetClientRect(wnd,&r);auto l=layout(*a,width(r),height(r));
        if(l.viewport.scrollable()&&(contains(l.chamberUp,x,y)||contains(l.chamberDown,x,y))){
            a->chamberScroll=l.viewport.move(contains(l.chamberUp,x,y)?-80:80);
            InvalidateRect(wnd,nullptr,FALSE);return 0;
        }
        for(auto b:l.btn)if(contains(b.box,x,y)){if(b.action==Action::BeginnerGuide)scientificGuideAction(wnd,*a);else if(b.action==Action::WorkspaceView){if(a->dragging>=0){a->dragging=-1;ReleaseCapture();}a->apply(Action::WorkspaceView);}else if(b.action==Action::Sequence)sequenceAction(wnd,*a,x,y);else if(b.action==Action::Gallery)galleryAction(wnd,*a);else if(b.action==Action::FreshPicture)pictureAction(wnd,*a);else if(b.action==Action::ExperimentCard)experimentAction(wnd,*a,x,y);else if(b.action==Action::PictureEdges)pictureEdgesAction(wnd,*a);else if(b.action==Action::PictureColumn)pictureColumnAction(wnd,*a);else if(b.action==Action::PictureMotif)pictureMotifAction(wnd,*a);else if(b.action==Action::CoatingObservation)coatingObservationAction(wnd,*a);else if(b.action==Action::ActivityChronicle)activityChronicleAction(wnd,*a);else if(b.action==Action::CompareSaves)compareSavesAction(wnd,*a,x,y);else if(b.action==Action::PairedPictures)pairedPicturesAction(wnd,*a);else if(b.action==Action::Save||b.action==Action::Open)fileAction(wnd,*a,b.action==Action::Save);else if(b.action==Action::ExportReport)exportReport(wnd,*a);else if(layoutAction(b.action)){
            const auto layouts=processes::referenceLayouts(a->session.lab().reference());
            const auto* chosen=findLayout(layouts,layoutKind(b.action));
            if(!chosen)a->message="Layout unavailable for this reference; windows retained.";
            else{
                a->running=false;
                if(a->session.regions().empty()||sameWindows(a->session.regions(),chosen->windows)||
                   MessageBoxW(wnd,L"Replace current measurement windows? Geometry and history will not change.",L"Measurement layout",MB_OKCANCEL|MB_ICONQUESTION)==IDOK)a->apply(b.action);
                else a->message="Layout change cancelled; current windows retained.";
            }
        }else if(sampleAction(b.action)&&a->session.lab().tick()>0){a->running=false;if(MessageBoxW(wnd,L"Start a fresh specimen? Save the current experiment first if needed.",L"Replace trial",MB_OKCANCEL|MB_ICONQUESTION)==IDOK)a->apply(b.action);}else a->apply(b.action);break;}
        if(wasPicture||a->pictureWorkspace){InvalidateRect(wnd,nullptr,FALSE);return 0;}
        if(auto f=a->session.field()){
            auto m=fieldMap(l.chamberContent,*f);
            if(contains(l.chamberClip,x,y)&&contains(m,x,y)){
                auto spec=f->spec;const int span=int(spec.radius)*2+1;
                const int xx=(x-m.left)*span/width(m)-int(spec.radius),yy=(y-m.top)*span/height(m)-int(spec.radius);
                if(xx*xx+yy*yy<=int(spec.radius*spec.radius)){
                    a->running=false;
                    if(w&MK_CONTROL)spec.sinkWeight=0;
                    else if(w&MK_SHIFT){spec.sinkX=xx;spec.sinkY=yy;spec.sinkWeight=65;}
                    else {spec.sourceX=xx;spec.sourceY=yy;}
                    a->message=a->session.setField(spec)?"Toy field origin updated.":"Reset before authoring field.";
                }
            }
        }
        if(a->editRegions&&contains(l.originalImage,x,y)){int col=(x-l.originalImage.left)*a->session.lab().reference().width/width(l.originalImage);a->message=a->session.shiftRegionBoundary(col)?"Region split updated.":"Region split must leave neighbouring intervals nonempty.";}
        if(a->filmPatches.enabled()&&contains(l.currentImage,x,y)){
            a->filmPatches.selectPixel(a->session,l.currentImage.left,l.currentImage.top,width(l.currentImage),height(l.currentImage),x,y);
        }
        if(a->editMask&&contains(l.originalImage,x,y)){int col=(x-l.originalImage.left)*a->session.lab().reference().width/width(l.originalImage);if(a->session.editMaskColumn(col))a->message="Mask column toggled; new reference and live specimen agree.";}
        for(int i=0;i<3;i++)if((i!=1||biasEditable(a->session.mode()))&&(i!=2||spreadEditable(a->session.mode()))&&contains(l.bars[i],x,y)){a->dragging=i;SetCapture(wnd);updateBar(wnd,*a,x);break;}
        InvalidateRect(wnd,nullptr,FALSE);return 0;}
    case WM_MOUSEMOVE:a->mouseX=GET_X_LPARAM(p);a->mouseY=GET_Y_LPARAM(p);
        if(a->pictureWorkspace){
            TRACKMOUSEEVENT leave{sizeof(TRACKMOUSEEVENT),TME_LEAVE,wnd,0};TrackMouseEvent(&leave);
        }
        if(a->dragging>=0&&!a->pictureWorkspace)updateBar(wnd,*a,a->mouseX);InvalidateRect(wnd,nullptr,FALSE);return 0;
    case WM_MOUSELEAVE:
        if(a->pictureWorkspace){a->mouseX=-1;a->mouseY=-1;InvalidateRect(wnd,nullptr,FALSE);}return 0;
    case WM_LBUTTONUP:if(a->dragging>=0){a->dragging=-1;ReleaseCapture();}return 0;
    case WM_CAPTURECHANGED:a->dragging=-1;return 0;
    case WM_DESTROY:KillTimer(wnd,1);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(wnd,msg,w,p);
}
bool capture(const App& a,const char* path,int w=1200,int h=795){
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    HDC dc=CreateCompatibleDC(nullptr);void* bits=nullptr;auto bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!dc||!bmp||!bits){if(bmp)DeleteObject(bmp);if(dc)DeleteDC(dc);return false;}
    auto old=SelectObject(dc,bmp);render(dc,a,w,h);GdiFlush();
    BITMAPFILEHEADER head{};head.bfType=0x4d42;head.bfOffBits=sizeof(head)+sizeof(BITMAPINFOHEADER);head.bfSize=head.bfOffBits+w*h*4;
    std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(&head),sizeof(head));
    f.write(reinterpret_cast<const char*>(&bi.bmiHeader),sizeof(BITMAPINFOHEADER));f.write(reinterpret_cast<const char*>(bits),w*h*4);
    f.close();SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);return bool(f);
}
// Bounded native control/layout witness. The modeless test dialogs omit
// WS_VISIBLE and never receive human input. No foreground interaction.

int workflowAccessUiWitness(){
    unsigned checks=0;
    auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
    try {
        App a;
        auto saved=[&](){std::ostringstream s;a.session.save(s);return s.str();};
        const auto fresh=saved();a.apply(Action::Detail);
        check(a.detail==allWorkflowMaterials&&a.message.find("Freeze")!=std::string::npos&&saved()==fresh,"fresh refusal");
        check(a.session.authorGallery(examples::GalleryDrawing{{5,3,3,true},{7,4,4,false}}),"author gallery");
        for(int i=0;i<4;++i)a.apply(Action::Step);
        a.apply(Action::Checkpoint);check(bool(a.session.afterEtch()),"freeze");
        const int w=1144,h=736;
        auto l=layout(a,w,h);
        // Real content and text layout of the ordinary Next detail route, with
        // the same font/rendering as the Win32 application. No visible window.
        HDC dc=CreateCompatibleDC(nullptr);check(dc!=nullptr,"native DC");
        auto font=CreateFontA(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Segoe UI");
        auto old=SelectObject(dc,font);
        auto measure=[&](const std::string& line){SIZE size{};return GetTextExtentPoint32A(dc,line.data(),int(line.size()),&size)&&size.cx<=width(l.readouts)-24;};
        auto choose=[&](unsigned target){
            for(unsigned i=0;i<workflowDetailCount&&a.detail!=target;++i)a.apply(Action::Detail);
            check(a.detail==target&&measure(a.message),"normal detail cycle and readable caveat");
            for(const auto& row:a.readouts.workflow(a.session))check(measure(workflowLine(row,target)),"row fits compact client");
        };
        const auto prepared=saved();choose(workflowAccess);choose(workflowClosure);
        for(const auto& r:a.session.workflow())check(!r.voidAccess.closedByCoating&&!r.voidAccess.openFilled&&!r.voidAccess.enclosedFilled,"no-addition control");
        check(capture(a,"plasma-void-access-before.bmp",w,h)&&saved()==prepared,"negative render nonmutating");
        a.apply(Action::Film);for(int i=0;i<12;++i)a.apply(Action::Step);
        std::uint64_t closed=0,film=0;
        for(const auto& r:a.session.workflow()){closed+=r.voidAccess.closedByCoating;film+=r.newFilm;}
        check(closed>0&&film==a.session.lab().ledger().acceptedFilm&&a.session.lab().balanced(),"actual committed closure");
        const auto complete=saved();choose(workflowAccess);
        check(capture(a,"plasma-void-access-counts.bmp",w,h),"native access capture");
        choose(workflowClosure);check(capture(a,"plasma-void-access-closure.bmp",w,h),"native closure capture");
        check(saved()==complete,"inspection nonmutating");
        std::ostringstream before;writeWorkflowReport(a.session,before);
        bool legacy=true;std::istringstream in(complete);a.session=Session::load(in,legacy);
        std::ostringstream after;writeWorkflowReport(a.session,after);
        check(!legacy&&saved()==complete&&before.str()==after.str(),"exact saved report and reload");
        // Existing detail cycle returns to All materials without invalid index.
        a.apply(Action::Detail);check(a.detail==allWorkflowMaterials&&saved()==complete,"wrap detail");
        SelectObject(dc,old);DeleteObject(font);DeleteDC(dc);
        std::ofstream o("plasma-void-access-ui-witness.txt");o<<"PASS "<<checks<<" native checks; compact "<<w<<"x"<<h<<"; actual removed/film/still-Empty newly closed "
            <<a.session.lab().ledger().acceptedEtch<<"/"<<film<<"/"<<closed<<"\n";
        return o?0:1;
    }catch(const std::exception& e){std::ofstream o("plasma-void-access-ui-witness.txt");o<<"FAIL "<<checks<<" "<<e.what()<<"\n";return 1;}
}
int pictureChangesWitness(){
    App a;unsigned assertions=0,changed=0,removed=0,added=0,replaced=0;
    auto check=[&](bool ok,const char* msg){++assertions;if(!ok)throw std::runtime_error(msg);};
    auto saved=[&](){std::ostringstream s;a.session.save(s);return s.str();};
    auto verify=[&](const char* captureName){
        const auto before=saved();
        const auto& ref=a.session.lab().reference();const auto& now=a.session.lab().section();
        const auto* view=a.pictureChanges.view(a.session);check(view!=nullptr,"view");
        auto ws=a.session.regions();if(ws.empty())ws.push_back({0,ref.width});
        const auto updates=a.pictureChanges.builds();
        check(a.pictureChanges.view(a.session)==view&&a.pictureChanges.builds()==updates,"cache repaint");
        BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=now.width;bi.bmiHeader.biHeight=-now.height;bi.bmiHeader.biPlanes=1;
        bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
        HDC dc=CreateCompatibleDC(nullptr);void* bits=nullptr;
        auto bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
        check(dc&&bmp&&bits,"native DIB");
        auto old=SelectObject(dc,bmp);
        pixels(dc,box(0,0,now.width,now.height),now,false,nullptr,0,nullptr,&a.pictureChanges);
        GdiFlush();changed=removed=added=replaced=0;
        bool all=true;
        for(int y=0;y<now.height;++y)for(int x=0;x<now.width;++x){
            const bool in=std::any_of(ws.begin(),ws.end(),[&](auto w){return x>=w.begin&&x<w.end;});
            const auto b=ref.at(x,y),n=now.at(x,y);COLORREF expect=matColor(n);
            auto cls=PictureChangeClass::Unchanged;
            if(in&&b!=n){++changed;if(n==Material::Empty){++removed;expect=RGB(255,96,105);cls=PictureChangeClass::Removed;}
                else if(b==Material::Empty){++added;expect=RGB(77,218,230);cls=PictureChangeClass::Added;}
                else {++replaced;expect=RGB(250,201,84);cls=PictureChangeClass::Replaced;}}
            all&=GetPixel(dc,x,y)==expect&&a.pictureChanges.classification(std::size_t(y)*now.width+x)==cls;
            ++assertions;
        }
        SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
        check(all,"independent exact per-cell GDI colour and gap oracle");
        check(saved()==before,"display read only");
        check(capture(a,captureName),"full integrated capture");
        check(saved()==before,"full render read only");
    };
    try{
        a.session.sample(Sample::Coating);check(a.session.select(Mode::ALD),"surface mode");
        const int w=a.session.lab().reference().width;
        check(a.session.setRegions({{0,4},{6,w-2}}),"gapped windows");
        a.apply(Action::PictureChanges);
        const auto l=layout(a,1144,775);
        auto btn=std::find_if(l.btn.begin(),l.btn.end(),[](const auto& b){return b.action==Action::PictureChanges;});
        check(btn!=l.btn.end()&&btn->box.right<=1144,"changes button fits");
        for(const auto& b:l.btn)if(b.action!=Action::PictureChanges){RECT cross{};check(!IntersectRect(&cross,&b.box,&btn->box),"button not overlapping");}
        verify("plasma-changes-fresh.bmp");check(changed==0,"fresh no highlight");
        const auto initialBuild=a.pictureChanges.builds();
        for(int i=0;i<3;++i){a.apply(Action::Step);
            verify("plasma-changes-pending.bmp");check(changed==0&&a.session.pendingSurface(),"pending no highlight");
            check(a.pictureChanges.summary().find("pending excluded")!=std::string::npos,"pending label");
            check(a.pictureChanges.builds()==initialBuild,"no unnecessary pending rebuild");
        }
        a.apply(Action::Step);verify("plasma-changes-committed.bmp");
        check(added>0&&changed>0&&!a.session.pendingSurface(),"commit visible");
        const auto surfaceChanged=changed;
        const auto before=saved();bool legacy=true;std::istringstream in(before);a.session=Session::load(in,legacy);
        verify("plasma-changes-reopened.bmp");check(!legacy&&saved()==before&&changed==surfaceChanged,"exact reopening");
        check(a.pictureChanges.detail(a.session.lab().reference(),a.session.lab().section(),4,0).find("outside")!=std::string::npos,"gap hover");
        check(a.session.setRegions({{0,w}}),"whole window");verify("plasma-changes-whole.bmp");
        check(changed>=surfaceChanged,"window invalidates cache");
        a.apply(Action::FilmPatches);check(!a.pictureChanges.enabled()&&a.filmPatches.enabled(),"exclusive film");
        a.apply(Action::PictureChanges);check(!a.filmPatches.enabled()&&a.pictureChanges.enabled(),"exclusive changes");
        a.apply(Action::Reset);verify("plasma-changes-reset.bmp");check(changed==0&&a.session.regions().empty(),"reset fallback");
        a.apply(Action::InP);a.apply(Action::RefEtch);a.apply(Action::Step);
        verify("plasma-changes-removal.bmp");check(removed>0,"removal visible");const auto etchRemoved=removed;
        a.apply(Action::PictureChanges);check(!a.pictureChanges.enabled()&&!a.pictureChanges.view(a.session),"ordinary view restored");
        std::ofstream out("plasma-picture-changes-witness.txt");
        out<<"PASS "<<assertions<<" native GDI / canonical checks; "<<surfaceChanged
           <<" committed highlighted cells in gapped windows; "<<etchRemoved<<" removed in separate trial; "
           <<"pending, cache, exact save/reopen, reset, overlay coexistence and layout. Fictional endpoint colours only.\n";
        return out?0:2;
    }catch(const std::exception& e){std::ofstream out("plasma-picture-changes-witness.txt");out<<"FAIL "<<assertions<<" "<<e.what()<<"\n";return 1;}
}


int pictureComponentsUiWitness(){
    App a;unsigned assertions=0;
    auto check=[&](bool ok,const char* msg){++assertions;if(!ok)throw std::runtime_error(msg);};
    auto save=[&](){std::ostringstream s;a.session.save(s);return s.str();};
    try{
        a.session.sample(Sample::Coating);check(a.session.select(Mode::ALD),"fictional surface mode");
        a.apply(Action::PictureChanges);
        check(a.pictureChanges.view(a.session)!=nullptr&&a.pictureChanges.visibleGroups()==0,"fresh group census");
        const auto freshBuild=a.pictureChanges.builds();
        a.apply(Action::Step);check(a.session.pendingSurface()!=nullptr,"actual pending arm");
        check(a.pictureChanges.view(a.session)!=nullptr&&a.pictureChanges.visibleGroups()==0&&a.pictureChanges.builds()==freshBuild,"pending excluded without component rebuild");
        check(a.pictureChanges.summary().find("pending excluded")!=std::string::npos,"pending copy");
        for(int i=0;i<3;++i)a.apply(Action::Step);
        check(!a.session.pendingSurface()&&a.pictureChanges.view(a.session)!=nullptr,"committed arm");
        const auto& sec=a.session.lab().section();
        const auto& ref=a.session.lab().reference();
        const auto total=a.pictureChanges.visibleGroups();
        check(total>0,"native committed groups");
        processes::PictureChangeComponent selected{};int xl=-1,yl=-1,xr=-1,yr=-1;
        for(int y=0;y<sec.height;++y)for(int x=0;x<sec.width;++x)
            if(auto* g=a.pictureChanges.groupAt(x,y);g&&g->right-g->left>=3&&g->counts.total()>selected.counts.total())selected=*g;
        check(selected.id!=0,"span for separated windows");
        for(int y=0;y<sec.height;++y){
            if(auto* g=a.pictureChanges.groupAt(selected.left,y);g&&g->id==selected.id){xl=selected.left;yl=y;}
            if(auto* g=a.pictureChanges.groupAt(selected.right-1,y);g&&g->id==selected.id){xr=selected.right-1;yr=y;}
        }
        check(xl>=0&&xr>xl+1,"actual endpoints");
        check(a.session.setRegions({{xl,xl+1},{xr,xr+1}}),"select two separated columns");
        const auto clippedSave=save();
        const auto clippedBuild=a.pictureChanges.builds();
        check(a.pictureChanges.view(a.session)!=nullptr&&a.pictureChanges.builds()==clippedBuild+1,"window invalidates cache exactly once");
        const auto* first=a.pictureChanges.groupAt(xl,yl);const auto* last=a.pictureChanges.groupAt(xr,yr);
        check(first&&last&&*first==selected&&*last==selected,"snapshot identity and full counts across omitted columns");
        check(a.pictureChanges.groupAt(xl+1,yl)==nullptr,"gap refuses group hover");
        check(a.pictureChanges.detail(ref,sec,xl+1,yl).find("outside measurement windows")!=std::string::npos,"gap copy");
        std::vector<std::uint32_t> ids;
        std::uint64_t touched=0;
        for(int y=0;y<sec.height;++y)for(int x:{xl,xr})if(auto* group=a.pictureChanges.groupAt(x,y)){
            ++touched;
            if(std::find(ids.begin(),ids.end(),group->id)==ids.end())ids.push_back(group->id);
        }
        check(touched>ids.size()&&a.pictureChanges.visibleGroups()==ids.size(),"dedup visible groups, not cells or per-window sum");
        check(a.pictureChanges.summary().find("groups in windows "+std::to_string(ids.size()))!=std::string::npos,"aggregate readout");
        const auto detail=a.pictureChanges.detail(ref,sec,xl,yl);
        check(detail.find("snapshot group #"+std::to_string(selected.id))!=std::string::npos&&detail.find("whole: +"+std::to_string(selected.counts.additions))!=std::string::npos,"whole component hover copy");
        check(a.pictureChanges.groupAt(-1,yl)==nullptr&&a.pictureChanges.groupAt(sec.width,yl)==nullptr,"bounds refusal");
        check(capture(a,"plasma-components-summary.bmp"),"native summary render");
        const auto l=layout(a,1200,795);
        a.mouseX=l.currentImage.left+(2*xl+1)*width(l.currentImage)/(2*sec.width);
        a.mouseY=l.currentImage.top+(2*yl+1)*height(l.currentImage)/(2*sec.height);
        check((a.mouseX-l.currentImage.left)*sec.width/width(l.currentImage)==xl&&
              (a.mouseY-l.currentImage.top)*sec.height/height(l.currentImage)==yl,"native hover mapping");
        check(capture(a,"plasma-components-hover.bmp"),"native group hover render");
        check(save()==clippedSave&&a.pictureChanges.builds()==clippedBuild+1,"render/readout exact non-mutating cache");
        bool legacy=true;std::istringstream in(clippedSave);a.session=Session::load(in,legacy);
        check(!legacy&&a.pictureChanges.view(a.session)!=nullptr&&a.pictureChanges.groupAt(xl,yl)&&*a.pictureChanges.groupAt(xl,yl)==selected&&save()==clippedSave,"reopened snapshot recomputed exactly");
        a.apply(Action::PictureChanges);check(!a.pictureChanges.view(a.session)&&a.pictureChanges.groupAt(xl,yl)==nullptr,"overlay off");
        a.apply(Action::PictureChanges);a.apply(Action::Reset);
        check(a.pictureChanges.view(a.session)!=nullptr&&a.pictureChanges.visibleGroups()==0,"reset clears groups");
        std::ofstream out("plasma-picture-components-ui-witness.txt");
        out<<"PASS "<<assertions<<" native App/Win32 GDI checks, "<<total<<" whole-picture groups; "<<ids.size()
            <<" unique groups across separated columns with "<<touched<<" changed cells; inspected snapshot group #"
            <<selected.id<<" full additions/removals/replacements "<<selected.counts.additions<<'/'
            <<selected.counts.removals<<'/'<<selected.counts.replacements
            <<"; exact save/reopen and no mutation by observer. Fictional endpoint picture only.\n";
        return out?0:2;
    }catch(const std::exception& e){std::ofstream out("plasma-picture-components-ui-witness.txt");out<<"FAIL "<<assertions<<" "<<e.what()<<"\n";return 1;}
}

int pictureMotifWitness(){
    App a;unsigned checks=0;
    auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
    auto save=[&](){std::ostringstream o;a.session.save(o);return o.str();};
    try{
        a.session.sample(Sample::Coating);check(a.session.select(Mode::ALD),"mode");
        a.session.step();check(a.session.pendingSurface()!=nullptr,"actual pending");
        auto before=save();MotifDialog d{a.session};NativeAuthorTemplate t;t.dialog.cy=263;
        HWND w=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,nullptr,motifProc,reinterpret_cast<LPARAM>(&d));
        check(w!=nullptr,"native dialog");struct Guard{HWND w;~Guard(){DestroyWindow(w);}} guard{w};
        check(!IsWindowVisible(w)&&d.report&&d.input&&(GetWindowLongPtrW(d.report,GWL_STYLE)&ES_READONLY),"hidden readonly");
        auto displayed=[&](){std::string s(GetWindowTextLengthA(d.report)+1,'\0');s.resize(GetWindowTextA(d.report,s.data(),int(s.size())));s.erase(std::remove(s.begin(),s.end(),'\r'),s.end());return s;};
        auto query=[&](const char* v){SetWindowTextA(d.input,v);SendMessageW(w,WM_COMMAND,373,0);return displayed();};
        check(displayed()=="Choose explicit bounds and click Find.","no implicit search on open");
        RECT client{};GetClientRect(w,&client);
        for(int id:{371,372,373,374,375,376,377,IDOK}){auto c=GetDlgItem(w,id);RECT r{};check(c&&GetWindowRect(c,&r),"control exists");POINT p{r.left,r.top},q{r.right,r.bottom};ScreenToClient(w,&p);ScreenToClient(w,&q);check(p.x>=0&&p.y>=0&&q.x<=client.right&&q.y<=client.bottom,"control fits");}
        auto q="0 0 1 1 0 0 72 48 0";std::istringstream in(q);auto expected=pictureMotifText(a.session,in);
        auto pending=query(q);check(expected&&pending==*expected&&pending.find("pending excluded: yes")!=std::string::npos&&save()==before,"pending exact read-only");
        auto drill=[&](const char* v){SetWindowTextA(d.origin,v);SendMessageW(w,WM_COMMAND,377,0);return displayed();};
        std::istringstream originQuery("0 0 1 1 0 0 72 48 0 0 0");const auto originExpected=pictureMotifOriginText(a.session,originQuery);
        check(originExpected&&drill("0 0 0")==*originExpected&&save()==before,"native exact matching origin trace");
        check(drill("0 0 1").find("Origin refused.")==0&&save()==before,"invalid offset clears native trace");
        check(drill("999 0 0").find("Origin refused.")==0&&save()==before,"invalid origin clears native trace");
        auto page=query("0 0 1 1 0 0 72 48 1");check(page.find("page 1 of ")!=std::string::npos&&page!=pending,"ordinary next page");
        for(auto bad:{"-1 0 1 1 0 0 72 48","0 0 2 2 0 0 1 1","0 0 1 1 0 0 72 48 9999","0 0 1 1 0 0 72 48 x",""}){auto refused=query(bad);check(refused.find("Motif refused.")==0&&refused.find("Motif census:")==std::string::npos,"invalid clears previous report");}
        check(save()==before,"all queries unchanged");
        for(int i=0;i<3;++i)a.session.step();check(!a.session.pendingSurface(),"actual commit");before=save();
        auto committed=query(q);check(committed.find("pending excluded: no")!=std::string::npos&&committed!=pending&&save()==before,"native committed report unchanged session");
        const auto l=layout(a,1144,775);auto btn=std::find_if(l.btn.begin(),l.btn.end(),[](const Button& b){return b.action==Action::PictureMotif;});
        check(btn!=l.btn.end()&&btn->box.right<=1144,"launcher fits");
        for(const auto& b:l.btn)if(b.action!=Action::PictureMotif){RECT cross{};check(!IntersectRect(&cross,&b.box,&btn->box),"launcher no overlap");}
        std::ofstream out("plasma-motif-ui-witness.txt");out<<"PASS "<<checks<<" native hidden motif dialog checks; pending and actual commit, page and refusal.\n";return out?0:1;
    }catch(const std::exception& e){std::ofstream out("plasma-motif-ui-witness.txt");out<<"FAIL "<<checks<<" "<<e.what()<<"\n";return 1;}
}
int pictureColumnWitness(){
    App a;unsigned checks=0;
    auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
    auto save=[&](){std::ostringstream o;a.session.save(o);return o.str();};
    try{
        a.session.sample(Sample::Coating);check(a.session.select(Mode::ALD),"mode");
        a.session.step();check(a.session.pendingSurface()!=nullptr,"actual pending");
        auto before=save();
        ColumnDialog d{a.session,0};NativeAuthorTemplate t;t.dialog.cy=263;
        HWND w=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,nullptr,columnProc,reinterpret_cast<LPARAM>(&d));
        check(w!=nullptr,"native dialog");
        struct Guard{HWND w;~Guard(){DestroyWindow(w);}} guard{w};
        check(!IsWindowVisible(w)&&d.report&&d.input&&(GetWindowLongPtrW(d.report,GWL_STYLE)&ES_READONLY),"hidden readonly");
        auto displayed=[&](){std::string s(GetWindowTextLengthA(d.report)+1,'\0');s.resize(GetWindowTextA(d.report,s.data(),int(s.size())));
            s.erase(std::remove(s.begin(),s.end(),'\r'),s.end());return s;};
        RECT client{};GetClientRect(w,&client);
        for(int id:{361,362,363,364,IDOK}){
            auto c=GetDlgItem(w,id);RECT r{};check(c&&GetWindowRect(c,&r),"control exists");
            POINT p{r.left,r.top},q{r.right,r.bottom};ScreenToClient(w,&p);ScreenToClient(w,&q);
            check(p.x>=0&&p.y>=0&&q.x<=client.right&&q.y<=client.bottom,"control fits");
        }
        check(displayed()==columnReport(a.session,"0")&&displayed().find("pending: yes")!=std::string::npos,"pending excluded");
        for(auto invalid:{"-1","1x","9999",""}){
            SetWindowTextA(d.input,invalid);SendMessageW(w,WM_COMMAND,363,0);
            check(displayed().find("Column refused.")==0&&displayed().find("COMMITTED LIVE")==std::string::npos,"invalid clears stale report");
        }
        const auto last=std::to_string(a.session.lab().reference().width-1);
        SetWindowTextA(d.input,last.c_str());SendMessageW(w,WM_COMMAND,363,0);
        check(displayed()==columnReport(a.session,last)&&save()==before,"valid repeat and no mutation");
        for(int i=0;i<3;++i)a.session.step();
        check(!a.session.pendingSurface(),"actual commit");
        const auto& ref=a.session.lab().reference();int changedX=-1;
        for(int x=0;x<ref.width&&changedX<0;++x)if(auto s=processes::observePictureColumnTrace(a.session,x,0,ref.height);s&&s->changedFromReference)changedX=x;
        check(changedX>=0,"committed changed column");
        before=save();auto chosen=std::to_string(changedX);
        SetWindowTextA(d.input,chosen.c_str());SendMessageW(w,WM_COMMAND,363,0);
        check(displayed()==columnReport(a.session,chosen)&&displayed().find("pending: no")!=std::string::npos&&save()==before,"live committed reread");
        const auto l=layout(a,1144,775);auto btn=std::find_if(l.btn.begin(),l.btn.end(),[](const Button& b){return b.action==Action::PictureColumn;});
        check(btn!=l.btn.end()&&btn->box.right<=1144,"launcher fits");
        for(const auto& b:l.btn)if(b.action!=Action::PictureColumn){RECT cross{};check(!IntersectRect(&cross,&b.box,&btn->box),"launcher no overlap");}
        App b;b.apply(Action::Mesa);b.apply(Action::RefEtch);b.apply(Action::Step);b.apply(Action::Checkpoint);
        check(b.session.afterEtch()!=nullptr,"actual bookmark");
        auto trace=columnReport(b.session,"0");
        check(trace.find("FROZEN AFTER ETCH")!=std::string::npos&&trace.find("frozen -> live: 0")!=std::string::npos,"bookmark readout");
        std::ofstream out("plasma-column-ui-witness.txt");out<<"PASS "<<checks<<" native hidden column dialog checks; actual committed changed column "<<changedX<<"; no scan on repaint.\n";return out?0:1;
    }catch(const std::exception& e){std::ofstream out("plasma-column-ui-witness.txt");out<<"FAIL "<<checks<<" "<<e.what()<<"\n";return 1;}
}
int pictureEdgesWitness(){
    App a;a.session.sample(Sample::Coating);if(!a.session.select(Mode::ALD))return 101;
    a.session.step();
    if(!a.session.pendingSurface())return 102;
    std::ostringstream before;a.session.save(before);
    EdgeDialog data{pictureEdgeText(a.session)};NativeAuthorTemplate t;t.dialog.cy=263;
    HWND w=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,nullptr,edgeProc,reinterpret_cast<LPARAM>(&data));
    if(!w)return 103;
    auto finish=[&](int c){DestroyWindow(w);return c;};
    if(IsWindowVisible(w)||!data.report||!(GetWindowLongPtrW(data.report,GWL_STYLE)&ES_READONLY))return finish(104);
    RECT client{};GetClientRect(w,&client);
    for(int id:{351,352,IDOK}){
        auto c=GetDlgItem(w,id);RECT r{};if(!c||!GetWindowRect(c,&r))return finish(105);
        POINT x{r.left,r.top},y{r.right,r.bottom};ScreenToClient(w,&x);ScreenToClient(w,&y);
        if(x.x<0||x.y<0||y.x>client.right||y.y>client.bottom)return finish(106);
    }
    std::string text(GetWindowTextLengthA(data.report)+1,'\0');
    const auto n=GetWindowTextA(data.report,text.data(),int(text.size()));text.resize(n);
    text.erase(std::remove(text.begin(),text.end(),'\r'),text.end());
    std::ostringstream after;a.session.save(after);
    if(text!=data.text||text.find("Pending surface: excluded")==std::string::npos||before.str()!=after.str())return finish(107);
    const auto l=layout(a,1144,775);
    const auto btn=std::find_if(l.btn.begin(),l.btn.end(),[](const Button& b){return b.action==Action::PictureEdges;});
    if(btn==l.btn.end()||btn->box.right>1144)return finish(108);
    for(const auto& b:l.btn){
        if(b.action==Action::PictureEdges)continue;
        RECT intersection{};
        if(IntersectRect(&intersection,&b.box,&btn->box))return finish(109);
    }
    std::ofstream out("plasma-picture-edge-witness.txt");
    out<<"Hidden native read-only edge dialog: controls fit; full pending-excluded report exact; live save unchanged; launch button fits and does not overlap.\n";
    return finish(out?0:110);
}
int beginnerGuideUiWitness(){
    std::ofstream out("picture-guide-ui-witness.txt");
    unsigned checks=0;
    auto ck=[&](bool ok,const char* why){++checks;out<<(ok?"PASS ":"FAIL ")<<why<<'\n';return ok;};
    App a;const auto before=pictureSnapshot(a.session);
    for(const int w:{1144,1280,1920}){
        const auto l=layout(a,w,736);
        const auto g=std::find_if(l.btn.begin(),l.btn.end(),[](const Button& b){return b.action==Action::BeginnerGuide;});
        if(!ck(g!=l.btn.end()&&g->box.left>=0&&g->box.right<=w&&g->box.top>=0&&g->box.bottom<=68,"guide button inside title area"))return 1;
        for(const auto& b:l.btn)if(b.action!=Action::BeginnerGuide){RECT overlap{};
            if(!ck(!IntersectRect(&overlap,&g->box,&b.box),"guide does not overlap existing button"))return 2;
        }
        if(!ck(std::any_of(l.btn.begin(),l.btn.end(),[](const Button& b){return b.action==Action::FreshPicture;}),"ordinary direct editor retained"))return 3;
    }
    auto checkDialog=[&](bool canDraw,int choice)->bool{
        BeginnerGuideDialog d{canDraw};NativeAuthorTemplate t;t.dialog.cy=198;
        HWND w=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,nullptr,beginnerGuideProc,reinterpret_cast<LPARAM>(&d));
        if(!ck(w&&!IsWindowVisible(w),"actual guide dialog remains hidden"))return false;
        auto finish=[&](bool result){if(IsWindow(w))DestroyWindow(w);return result;};
        RECT client{};GetClientRect(w,&client);
        for(int id:{410,411,412,413,414,415,416,417,418,419,IDCANCEL}){
            HWND c=GetDlgItem(w,id);RECT r{};if(!c||!GetWindowRect(c,&r))return finish(false);
            POINT a{r.left,r.top},b{r.right,r.bottom};ScreenToClient(w,&a);ScreenToClient(w,&b);
            if(!ck(a.x>=0&&a.y>=0&&b.x<=client.right&&b.y<=client.bottom,"guide control inside dialog"))return finish(false);
            if(id>=410&&id<=416){
                auto dc=GetDC(c);auto font=reinterpret_cast<HFONT>(SendMessageW(c,WM_GETFONT,0,0));
                auto old=font?SelectObject(dc,font):nullptr;
                RECT textRect{0,0,width(r),0};
                std::string content(std::size_t(GetWindowTextLengthA(c))+1,'\0');
                const int copied=GetWindowTextA(c,content.data(),int(content.size()));
                if(copied<=0){if(old)SelectObject(dc,old);ReleaseDC(c,dc);return finish(false);}
                content.resize(std::size_t(copied));
                DrawTextA(dc,content.c_str(),-1,&textRect,DT_WORDBREAK|DT_CALCRECT|DT_NOPREFIX);
                const bool fits=height(textRect)<=height(r);
                if(old)SelectObject(dc,old);ReleaseDC(c,dc);
                if(!ck(fits,"guide explanation fits actual control font"))return finish(false);
            }
        }
        if(!ck(bool(IsWindowEnabled(d.draw))==canDraw,"fresh eligibility reflected in Edit picture"))return finish(false);
        if(!canDraw){
            SendMessageW(w,WM_COMMAND,417,0);
            if(!ck(d.selection==IDCANCEL,"blocked Edit click cannot request editor"))return finish(false);
        }
        SendMessageW(w,WM_COMMAND,choice,0);
        return finish(ck(d.selection==choice,"actual chosen button routes only intended action"));
    };
    if(!checkDialog(true,417)||!checkDialog(false,419)||!checkDialog(true,418)||!checkDialog(true,IDCANCEL))return 4;
    if(!ck(pictureSnapshot(a.session)==before,"guide never mutates picture or save"))return 5;
    out<<"PASS "<<checks<<" hidden native guide checks\n";return out?0:6;
}
int pictureCanvasUiWitness(){
    Session s;const auto before=pictureSnapshot(s);
    auto draft=FreshPictureDraft::begin(s);if(!draft)return 180;
    const auto source=draft->preview()->picture;
    CanvasFrameDialog data{source};NativeAuthorTemplate t;t.dialog.cy=169;
    HWND w=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,nullptr,canvasFrameProc,reinterpret_cast<LPARAM>(&data));
    if(!w)return 181;
    auto finish=[&](int code){if(IsWindow(w))DestroyWindow(w);return code;};
    if(IsWindowVisible(w))return finish(182);
    RECT client{};GetClientRect(w,&client);
    for(int id:{380,381,382,383,384,385,IDOK,IDCANCEL}){
        HWND c=GetDlgItem(w,id);RECT r{};if(!c||!GetWindowRect(c,&r))return finish(183);
        POINT a{r.left,r.top},b{r.right,r.bottom};ScreenToClient(w,&a);ScreenToClient(w,&b);
        if(a.x<0||a.y<0||b.x>client.right||b.y>client.bottom)return finish(184);
    }
    auto set=[&](int i,std::string v){SetWindowTextA(data.fields[i],v.c_str());};
    auto cmd=[&](int id){SendMessageW(w,WM_COMMAND,id,0);};
    if(IsWindowEnabled(data.apply)||IsWindowEnabled(data.consent))return finish(185);
    set(0,"-2");set(1,"-1");set(2,std::to_string(source.width+2));set(3,std::to_string(source.height+1));cmd(384);
    if(!data.reviewed||data.reviewed->occupiedDiscarded||!data.reviewed->emptyPadding||
        !IsWindowEnabled(data.apply)||IsWindowEnabled(data.consent)||pictureSnapshot(s)!=before)return finish(186);
    auto reviewed=*data.reviewed;
    if(!draft->stageCanvas(source,reviewed,reviewed.frame,false)||draft->preview()->picture.cells!=reviewed.picture.cells||
        draft->preview()->picture.width!=reviewed.frame.width||pictureSnapshot(s)!=before)return finish(187);
    if(!draft->undo()||draft->preview()->picture!=source||!draft->redo()||
        draft->preview()->picture.cells!=reviewed.picture.cells||!draft->undo())return finish(188);
    auto stale=reviewed.frame;stale.x=-1;
    if(draft->stageCanvas(source,reviewed,stale,true)||draft->canUndo()||!draft->canRedo())return finish(189);
    set(0,"0");set(1,"0");set(2,"1");set(3,"1");cmd(384);
    if(!data.reviewed||!data.reviewed->occupiedDiscarded||!IsWindowEnabled(data.consent)||IsWindowEnabled(data.apply)||
       GetWindowTextLengthA(data.status)<64)return finish(190);
    auto crop=*data.reviewed;
    if(draft->stageCanvas(source,crop,crop.frame,false)||draft->canUndo())return finish(191);
    cmd(IDOK);if(data.submitted)return finish(192);
    SendMessageW(data.consent,BM_SETCHECK,BST_CHECKED,0);cmd(385);
    if(!IsWindowEnabled(data.apply))return finish(193);
    set(2,"2");
    if(data.reviewed||IsWindowEnabled(data.apply)||IsWindowEnabled(data.consent)||
       SendMessageW(data.consent,BM_GETCHECK,0,0)!=BST_UNCHECKED)return finish(194);
    cmd(IDOK);if(data.submitted)return finish(195);
    set(2,"1");cmd(384);if(!data.reviewed||IsWindowEnabled(data.apply))return finish(196);
    const auto old=unsigned(source.at(0,0));
    if(!draft->add(examples::PictureStroke{0,0,1,1,examples::StencilShape::Rectangle,static_cast<Material>((old+1)%material_count)})||
       draft->stageCanvas(source,crop,crop.frame,true)||!draft->undo())return finish(197);
    SendMessageW(data.consent,BM_SETCHECK,BST_CHECKED,0);cmd(385);cmd(IDOK);
    if(!data.submitted||*data.submitted!=crop.frame||!data.allowCrop||
       !draft->stageCanvas(data.source,*data.reviewed,*data.submitted,data.allowCrop)||
       draft->preview()->picture.cells!=crop.picture.cells||pictureSnapshot(s)!=before)return finish(198);
    if(!draft->accept(s,true)||s.lab().reference().width!=1||s.lab().reference().height!=1||
       s.lab().reference().cells!=crop.picture.cells||s.lab().tick()!=0)return finish(199);
    const auto bytes=pictureSnapshot(s);std::istringstream in(bytes);bool legacy=false;
    if(pictureSnapshot(Session::load(in,legacy))!=bytes||legacy)return finish(200);
    Session worked;worked.step();const auto workedBytes=pictureSnapshot(worked);
    if(FreshPictureDraft::begin(worked)||pictureSnapshot(worked)!=workedBytes)return finish(201);
    Session pending;if(!pending.select(Mode::ALD))return finish(203);pending.step();
    if(!pending.pendingSurface()||FreshPictureDraft::begin(pending))return finish(204);
    Session sequence;if(!sequence.authorSequence({{Mode::ReferenceEtch,0,1,1},{Mode::ReferenceDeposit,0,1,1}})||
        FreshPictureDraft::begin(sequence))return finish(205);
    Session outer;auto outerDraft=FreshPictureDraft::begin(outer);if(!outerDraft)return finish(206);
    PictureDialog outerData{std::move(*outerDraft)};NativeAuthorTemplate outerTemplate;outerTemplate.dialog.cy=316;
    HWND outerW=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&outerTemplate.dialog,nullptr,pictureProc,
        reinterpret_cast<LPARAM>(&outerData));
    if(!outerW)return finish(207);
    RECT outerRect{},buttonRect{};GetClientRect(outerW,&outerRect);
    const auto outerButton=GetDlgItem(outerW,338);
    bool fits=outerButton&&GetWindowRect(outerButton,&buttonRect);
    if(fits){POINT a{buttonRect.left,buttonRect.top},b{buttonRect.right,buttonRect.bottom};ScreenToClient(outerW,&a);
        ScreenToClient(outerW,&b);fits=a.x>=0&&a.y>=0&&b.x<=outerRect.right&&b.y<=outerRect.bottom;}
    DestroyWindow(outerW);if(!fits)return finish(208);
    std::ofstream out("plasma-canvas-ui-witness.txt");
    out<<"Hidden Win32 fictional canvas: reviewed padding, occupied crop census, consent refusal and invalidation, source and frame binding, undo/redo, fresh acceptance and byte-exact reopen, worked/pending/sequence refusal and outer button fit passed.\\n";
    return finish(out?0:202);
}
int pictureBucketWitness(){
    Session s;const auto before=pictureSnapshot(s);
    auto draft=FreshPictureDraft::begin(s);if(!draft)return 61;
    PictureDialog data{std::move(*draft)};NativeAuthorTemplate t;t.dialog.cy=316;
    HWND w=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,nullptr,pictureProc,reinterpret_cast<LPARAM>(&data));
    if(!w)return 62;
    auto finish=[&](int code){DestroyWindow(w);return code;};
    if(IsWindowVisible(w))return finish(63);
    RECT client{};GetClientRect(w,&client);
    for(int id:{300,301,302,303,304,305,306,307,308,309,310,330,331,332,333,IDOK,IDCANCEL}){
        HWND c=GetDlgItem(w,id);RECT r{};if(!c||!GetWindowRect(c,&r))return finish(64);
        POINT a{r.left,r.top},b{r.right,r.bottom};ScreenToClient(w,&a);ScreenToClient(w,&b);
        if(a.x<0||a.y<0||b.x>client.right||b.y>client.bottom)return finish(65);
    }
    const auto orig=unsigned(data.draft.source().at(0,0));
    const auto col=std::to_string((orig+1)%material_count);
    SetWindowTextA(data.fields[5],col.c_str());
    SendMessageW(w,WM_COMMAND,333,0);
    if(data.draft.canUndo()||data.preview->changedCoordinates||pictureSnapshot(s)!=before||
        authorText(data.status).find("Boundary refused")!=0)return finish(66);
    SendMessageW(data.boundary,BM_SETCHECK,BST_CHECKED,0);
    SendMessageW(w,WM_COMMAND,333,0);
    if(!data.draft.canUndo()||data.preview->changedCoordinates!=1||
       SendMessageW(data.boundary,BM_GETCHECK,0,0)!=BST_UNCHECKED||pictureSnapshot(s)!=before)return finish(67);
    const auto painted=data.preview->picture;
    SendMessageW(w,WM_COMMAND,331,0);
    if(data.preview->changedCoordinates||!IsWindowEnabled(data.redo))return finish(68);
    SendMessageW(w,WM_COMMAND,333,0);
    if(data.draft.canUndo()||!data.draft.canRedo())return finish(69);
    SendMessageW(w,WM_COMMAND,332,0);
    if(data.preview->picture!=painted||pictureSnapshot(s)!=before)return finish(70);
    if(!data.draft.accept(s,true)||s.lab().reference().cells!=painted.cells)return finish(71);
    std::ofstream out("plasma-picture-bucket-witness.txt");out<<"Hidden Win32 native bucket controls, boundary refusal, per-edit override reset, mixed history undo/redo, unchanged source and canonical accept passed.\n";
    return finish(out?0:72);
}
int pictureClipboardWitness(){
    Session s;auto before=pictureSnapshot(s);
    auto draft=FreshPictureDraft::begin(s);if(!draft)return 81;
    PictureDialog data{std::move(*draft)};NativeAuthorTemplate t;t.dialog.cy=316;
    HWND w=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,nullptr,pictureProc,reinterpret_cast<LPARAM>(&data));
    if(!w)return 82;
    auto finish=[&](int code){DestroyWindow(w);return code;};
    if(IsWindowVisible(w))return finish(83);
    RECT client{};GetClientRect(w,&client);
    for(int id:{311,312,334,335,336,337}){
        HWND c=GetDlgItem(w,id);RECT r{};if(!c||!GetWindowRect(c,&r))return finish(84);
        POINT a{r.left,r.top},b{r.right,r.bottom};ScreenToClient(w,&a);ScreenToClient(w,&b);
        if(a.x<0||a.y<0||b.x>client.right||b.y>client.bottom)return finish(85);
    }
    SendMessageW(w,WM_COMMAND,334,0);
    auto full=pictureClipboardText(data.clipboard);
    if(!full||examples::decodePictureClipboard(*full)->cells!=data.draft.source().cells)return finish(86);
    SendMessageW(w,WM_COMMAND,335,0);
    auto crop=pictureClipboardText(data.clipboard);
    if(!crop||examples::decodePictureClipboard(*crop)->cells.size()!=1)return finish(87);
    SetWindowTextW(data.clipboard,L"SIFTWORKS-PICTURE 1\r\n2 1\r\nGF\r\n");
    SendMessageW(w,WM_COMMAND,336,0);
    if(!data.draft.canUndo()||data.preview->picture.at(0,0)!=Material::GaN||
        data.preview->picture.at(1,0)!=Material::Film||pictureSnapshot(s)!=before)return finish(88);
    auto stamped=data.preview->picture;
    SendMessageW(w,WM_COMMAND,331,0);
    SetWindowTextW(data.clipboard,L"SIFTWORKS-PICTURE 1\r\n1 1\r\n\xff27\r\n");
    SendMessageW(w,WM_COMMAND,337,0);
    if(data.draft.canUndo()||!data.draft.canRedo())return finish(89);
    SendMessageW(w,WM_COMMAND,332,0);
    if(data.preview->picture!=stamped)return finish(90);
    SetWindowTextW(data.clipboard,L"SIFTWORKS-PICTURE 1\r\n2 2\r\n.I\r\nFS\r\n");
    SendMessageW(w,WM_COMMAND,337,0);
    if(data.preview->picture.width!=2||data.preview->picture.height!=2||pictureSnapshot(s)!=before)return finish(91);
    auto replacement=data.preview->picture;
    SendMessageW(w,WM_COMMAND,331,0);
    if(data.preview->picture!=stamped)return finish(92);
    SendMessageW(w,WM_COMMAND,332,0);
    if(data.preview->picture!=replacement||!data.draft.accept(s,true)||
        s.lab().reference().cells!=replacement.cells||s.lab().tick()!=0||s.regions().size()!=1)return finish(93);
    std::ofstream out("plasma-picture-clipboard-witness.txt");
    out<<"Hidden Win32 palette text controls, strict Unicode refusal, crop, stamp, replacement, mixed history and fresh canonical acceptance passed.\n";
    return finish(out?0:94);
}
int authoringWitness(){
    auto controlsFit=[](HWND wnd,AuthoringDialog& data){
        RECT client{};GetClientRect(wnd,&client);
        auto fits=[&](HWND h){
            if(!h)return false;
            RECT r{};if(!GetWindowRect(h,&r))return false;
            POINT lt{r.left,r.top},rb{r.right,r.bottom};
            if(!ScreenToClient(wnd,&lt)||!ScreenToClient(wnd,&rb))return false;
            return lt.x>=0&&lt.y>=0&&rb.x<=client.right&&rb.y<=client.bottom&&
                rb.x>lt.x&&rb.y>lt.y;
        };
        for(unsigned row=0;row<2;++row){
            if(!fits(data.gallery?data.opens[row]:data.modes[row]))return false;
            for(auto h:data.values[row])if(!fits(h))return false;
        }
        return fits(GetDlgItem(wnd,IDOK))&&fits(GetDlgItem(wnd,IDCANCEL));
    };
    NativeAuthorTemplate t;AuthoringDialog d;d.gallery=true;
    auto wnd=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,nullptr,
        authorProc,reinterpret_cast<LPARAM>(&d));
    if(!wnd)return 51;
    const auto galleryOK=!IsWindowVisible(wnd)&&controlsFit(wnd,d)&&authorText(d.values[0][0])=="5"&&
        authorText(d.values[1][0])=="7"&&SendMessageW(d.opens[0],BM_GETCHECK,0,0)==BST_CHECKED;
    DestroyWindow(wnd);if(!galleryOK)return 52;
    d=AuthoringDialog{};d.plan={{Mode::ReferenceEtch,41,9,12},{Mode::ReferenceDeposit,63,17,13}};
    wnd=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,nullptr,
        authorProc,reinterpret_cast<LPARAM>(&d));
    if(!wnd)return 53;
    const auto sequenceOK=!IsWindowVisible(wnd)&&controlsFit(wnd,d)&&
        SendMessageW(d.modes[0],CB_GETCOUNT,0,0)==6&&SendMessageW(d.modes[1],CB_GETCOUNT,0,0)==3&&
        authorText(d.values[0][0])=="41"&&authorText(d.values[0][1])=="9"&&
        authorText(d.values[1][1])=="17"&&authorText(d.values[1][2])=="13";
    DestroyWindow(wnd);if(!sequenceOK)return 54;
    App a;
    examples::GalleryDrawing edited{{9,2,5,true},{3,5,2,false}};
    if(!a.session.authorGallery(edited)||!capture(a,"plasma-edited-gallery.bmp"))return 55;
    if(!a.session.authorSequence(d.plan))return 56;
    a.apply(Action::Run);for(unsigned i=0;i<30&&a.running;++i)a.advance();
    if(a.session.sequenceProgress().state!=SequenceState::Complete||
        !a.session.afterEtch()||!capture(a,"plasma-authored-sequence.bmp"))return 57;
    std::ofstream report("plasma-authoring-witness.txt");
    report<<"Hidden native controls fit; six preparation modes and three coating modes; actual edited reference and completed virtual sequence GDI rendered. No foreground or human GUI interaction.\n";
    return report?0:58;
}
int witness(){
    App ordinary,selective;std::ofstream report("plasma-native-witness.txt");if(!report)return 1;
    ordinary.apply(Action::SiCDamaged);selective.apply(Action::SiCDamaged);
    ordinary.apply(Action::PolishOrd);selective.apply(Action::PolishSel);
    ordinary.knob(0,100);selective.knob(0,100);selective.knob(1,75);
    if(!capture(selective,"plasma-damage-start.bmp"))return 2;
    ordinary.apply(Action::Endpoint);selective.apply(Action::Endpoint);
    const auto& a=ordinary.session.lab();const auto& b=selective.session.lab();auto da=a.diagnostics(),db=b.diagnostics();
    if(a.ledger().acceptedEtch!=300||b.ledger().acceptedEtch!=300||!a.balanced()||!b.balanced()||da.severitySum<=db.severitySum)return 3;
    if(!capture(ordinary,"plasma-ordinary.bmp")||!capture(selective,"plasma-selective.bmp"))return 4;
    report<<"Native Stage C GDI and shared actions (no foreground input).\n"
      <<"Equal actual removal 300 cells: ordinary emitted "<<a.ledger().emittedEtch<<" selective "<<b.ledger().emittedEtch
      <<"; severity "<<da.severitySum<<" -> "<<db.severitySum<<"; damaged "<<da.damagedCells<<" -> "<<db.damagedCells<<"\n";
    selective.apply(Action::DamageOverlay);if(!capture(selective,"plasma-selective-material-only.bmp"))return 5;
    std::ostringstream state;selective.session.save(state);std::istringstream in(state.str());bool legacy=true;
    auto restored=Session::load(in,legacy);std::ostringstream roundtrip;restored.save(roundtrip);
    if(legacy||roundtrip.str()!=state.str())return 6;
    auto before=b.section();selective.apply(Action::Film);selective.apply(Action::Step);
    if(!b.balanced()||b.ledger().acceptedFilm==0||b.section()==before)return 7;
    if(!capture(selective,"plasma-polish-film.bmp"))return 8;
    App zero;zero.apply(Action::SiCSealed);zero.apply(Action::PolishSel);zero.knob(0,0);zero.apply(Action::Endpoint);
    if(zero.session.lab().ledger().emittedEtch||zero.session.lab().section()!=zero.session.lab().reference())return 9;
    selective.apply(Action::Reset);if(b.section()!=b.reference())return 10;
    report<<"Exact v2 wrapper reopen, material-only damage toggle, same-specimen film after polish, source-zero control and reset passed.\n";
    App drill;drill.apply(Action::Trench);drill.apply(Action::DRIE);drill.knob(0,100);
    drill.apply(Action::Step);drill.apply(Action::Step);
    const auto &dl=drill.session.lab();
    if(dl.ledger().acceptedFilm==0||drill.session.deepCursor().phase!=processes::DeepEtchPhase::Clear||!capture(drill,"plasma-drie-coated.bmp"))return 11;
    for(unsigned i=0;i<4;i++)drill.apply(Action::Step);
    if(dl.ledger().removed[static_cast<unsigned>(Material::Film)]==0||drill.session.deepCursor().phase!=processes::DeepEtchPhase::Remove)return 12;
    for(unsigned i=0;i<30;i++)drill.apply(Action::Step);
    if(!dl.balanced()||dl.ledger().removed[static_cast<unsigned>(Material::Si)]==0||drill.session.deepCursor().completedCycles!=3||!capture(drill,"plasma-drie-cycles.bmp"))return 13;
    std::ostringstream deepSave;drill.session.save(deepSave);std::istringstream deepIn(deepSave.str());auto deepRestored=Session::load(deepIn,legacy);std::ostringstream deepAgain;deepRestored.save(deepAgain);
    if(legacy||deepAgain.str()!=deepSave.str())return 14;
    drill.apply(Action::Unprotected);if(drill.session.mode()!=Mode::CyclicDRIE)return 15;
    drill.apply(Action::Reset);drill.apply(Action::Unprotected);if(drill.session.mode()!=Mode::UnprotectedDRIE)return 16;
    report<<"Native shared-action Stage D: coating, clearing, silicon removal, 3 completed cycles, v3 roundtrip and reset/selection guard passed.\n";
    App plate,remote,ald;
    plate.apply(Action::Coating);remote.apply(Action::Coating);ald.apply(Action::Coating);
    plate.apply(Action::PECVD);remote.apply(Action::ICPCVD);ald.apply(Action::ALD);
    for(auto* app:{&plate,&remote,&ald})app->knob(0,100);
    for(int i=0;i<16;i++){plate.apply(Action::Step);remote.apply(Action::Step);}
    if(plate.session.lab().ledger().acceptedFilm!=928||remote.session.lab().ledger().acceptedFilm!=737||
       !capture(plate,"plasma-pecvd.bmp")||!capture(remote,"plasma-icpcvd.bmp"))return 17;
    auto original=ald.session.lab().section();
    ald.apply(Action::Step);
    if(ald.session.surfacePhase()!=processes::SurfacePhase::PurgeA||ald.session.lab().section()!=original||!capture(ald,"plasma-ald-dose-a.bmp"))return 18;
    ald.apply(Action::Step);ald.apply(Action::Step);
    if(ald.session.surfacePhase()!=processes::SurfacePhase::PurgeB||ald.session.lab().section()!=original)return 19;
    std::ostringstream aldSave;ald.session.save(aldSave);std::istringstream aldIn(aldSave.str());ald.session=Session::load(aldIn,legacy);
    ald.apply(Action::Step);
    if(legacy||ald.session.lab().ledger().acceptedFilm!=130||!ald.session.lab().balanced()||!capture(ald,"plasma-ald-cycle.bmp"))return 20;
    report<<"Native Stage E: PECVD/ICPCVD 928/737 film at equal 1920 input; ALD staged A and B, exact reload at purge B, 130 committed film.\n";
    App nano,fan,blank;
    nano.apply(Action::NanoSeeded);fan.apply(Action::NanoSeeded);blank.apply(Action::NanoUnseeded);
    for(auto* app:{&nano,&fan,&blank})app->knob(0,100);fan.knob(2,100);
    if(!capture(nano,"plasma-nano-start.bmp"))return 21;
    for(int i=0;i<6;i++){nano.apply(Action::Step);fan.apply(Action::Step);blank.apply(Action::Step);}
    auto* g=nano.session.nanoGrowth();auto* f=fan.session.nanoGrowth();
    if(!g||!f||g->ledger().deposited!=96||f->ledger().deposited!=96||
        blank.session.lab().ledger().acceptedFilm||g->metrics()[0].height!=24||f->metrics()[0].width!=3||
        !capture(nano,"plasma-nano-axial.bmp")||!capture(fan,"plasma-nano-fanned.bmp")||!capture(blank,"plasma-nano-unseeded.bmp"))return 22;
    std::ostringstream growthSave;nano.session.save(growthSave);std::istringstream growthIn(growthSave.str());
    nano.session=Session::load(growthIn,legacy);if(legacy)return 23;
    if(!nano.session.lab().balanced()||!nano.session.nanoGrowth()||nano.session.nanoGrowth()->ledger().deposited!=96)return 23;
    report<<"Native Stage F: seeded axial/fanned 96 actual Film each, no growth in unseeded control, exact saved active geometry.\n";
    App fieldPlate,fieldSpot;
    fieldPlate.apply(Action::FieldPlate);fieldSpot.apply(Action::FieldSpot);
    auto fs=fieldSpot.session.field()->spec;fs.sourceX=8;fs.sinkX=-6;fs.sinkWeight=65;
    if(!fieldSpot.session.setField(fs))return 24;
    for(int i=0;i<24;i++){fieldPlate.apply(Action::Step);fieldSpot.apply(Action::Step);}
    if(fieldPlate.session.lab().section()==fieldSpot.session.lab().section()||
      !fieldPlate.session.lab().balanced()||!fieldSpot.session.lab().balanced()||
      !capture(fieldPlate,"plasma-field-plate.bmp")||!capture(fieldSpot,"plasma-field-spot.bmp"))return 25;
    std::ostringstream fieldSave;fieldSpot.session.save(fieldSave);std::istringstream fieldIn(fieldSave.str());
    fieldSpot.session=Session::load(fieldIn,legacy);if(legacy||!fieldSpot.session.field())return 26;
    {
        auto& s=fieldSpot.session;
        if(!s.setRegions({{1,12},{18,34}}))return 61;
        const auto p=observeFieldProjection(s);
        auto assembled=p.unassigned;
        for(auto r:p.regions)for(unsigned d=0;d<3;++d)assembled[d]+=r[d];
        if(p.regions.size()!=2||assembled!=p.total||p.total!=s.field()->directions||!weightSum(p.unassigned))return 62;
        std::array<std::uint64_t,3> expected{};
        for(int x=1;x<12;++x)for(unsigned d=0;d<3;++d)expected[d]+=s.fieldColumns()[x][d];
        if(expected!=p.regions[0])return 63;
        std::ostringstream before; s.save(before);
        if(fieldProjectionText(s).find("Actual accepted cells")==std::string::npos)return 64;
        std::ostringstream after; s.save(after);if(before.str()!=after.str())return 65;
        fieldSpot.chamberScroll=100000;
        if(!capture(fieldSpot,"plasma-field-projection.bmp"))return 66;
        fieldSpot.chamberScroll=0;
        if(!s.setRegions({{0,32},{32,64},{64,96}}))return 67;
        App dark;dark.apply(Action::FieldSpot);auto settings=dark.session.field()->spec;settings.sourceWeight=0;
        if(!dark.session.setField(settings)||weightSum(observeFieldProjection(dark.session).total))return 68;
        report<<"Canonical projection: partial regions and unassigned direction totals exact; view no saved-state mutation; dark control zero; scrolled GDI rendered.\n";
    }
    report<<"Native Stage H: actual distinct sections after matched steps, GDI disk diagnostics, authored v7 restored.\n";
    fieldSpot.apply(Action::Checkpoint);if(!fieldSpot.session.afterEtch())return 27;
    fieldSpot.apply(Action::Regions);if(!fieldSpot.session.shiftRegionBoundary(26))return 28;
    fieldSpot.apply(Action::PECVD);for(int i=0;i<16;++i)fieldSpot.apply(Action::Step);
    if(!fieldSpot.session.lab().balanced()||!fieldSpot.session.lab().ledger().acceptedFilm||!capture(fieldSpot,"plasma-workflow-regional.bmp"))return 29;
    std::ostringstream workflowSave;fieldSpot.session.save(workflowSave);std::istringstream workflowIn(workflowSave.str());fieldSpot.session=Session::load(workflowIn,legacy);
    std::ostringstream workflowAgain;fieldSpot.session.save(workflowAgain);if(legacy||workflowAgain.str()!=workflowSave.str())return 30;
    report<<"Native staged workflow: after-etch frozen, 3 editable regions, actual coating and exact v8 reopen.\n";
    fieldSpot.detail=static_cast<unsigned>(Material::GaN);
    if(!capture(fieldSpot,"plasma-workflow-material.bmp"))return 31;
    App severity;severity.apply(Action::SiCDamaged);severity.apply(Action::PolishSel);severity.apply(Action::Endpoint);
    severity.apply(Action::Checkpoint);severity.apply(Action::PECVD);for(int i=0;i<8;++i)severity.apply(Action::Step);
    if(!severity.session.afterEtch()||!severity.session.lab().balanced()||!severity.session.lab().ledger().acceptedFilm)return 32;
    severity.detail=workflowDamage;
    if(!capture(severity,"plasma-workflow-severity.bmp"))return 33;
    std::ofstream csv("plasma-workflow-severity.csv",std::ios::binary);writeWorkflowReport(severity.session,csv);csv.close();if(!csv)return 34;
    report<<"Native shared material and severity regional views and report CSV rendered/exported.\n";
    App layouts;layouts.apply(Action::Mesa);layouts.apply(Action::LayoutBands);
    if(layouts.session.regions().size()!=3||layouts.session.regions()[0].end!=30||layouts.session.regions()[1].end!=55)return 35;
    layouts.apply(Action::Regions);if(!layouts.editRegions||!layouts.session.shiftRegionBoundary(31))return 36;
    layouts.apply(Action::Regions);layouts.apply(Action::Regions);
    if(layouts.session.regions()[0].end!=31||!capture(layouts,"plasma-layout-custom.bmp"))return 37;
    layouts.apply(Action::LayoutWhole);layouts.apply(Action::Regions);
    if(layouts.editRegions||layouts.session.regions().size()!=1)return 38;
    layouts.apply(Action::LayoutBands);layouts.apply(Action::Step);layouts.apply(Action::Checkpoint);
    layouts.apply(Action::PECVD);layouts.apply(Action::Step);
    std::ostringstream layoutSave;layouts.session.save(layoutSave);std::istringstream layoutInput(layoutSave.str());
    layouts.session=Session::load(layoutInput,legacy);std::ostringstream layoutAgain;layouts.session.save(layoutAgain);
    if(legacy||layoutAgain.str()!=layoutSave.str()||!capture(layouts,"plasma-layout-bands.bmp"))return 39;
    layouts.apply(Action::Sealed);layouts.apply(Action::LayoutThirds);layouts.apply(Action::LayoutBands);
    if(layouts.session.regions().size()!=3||layouts.session.regions()[0].end!=32||!capture(layouts,"plasma-layout-unavailable.bmp"))return 40;
    report<<"Native measurement layout selections, retained authored split, exact save/reopen and unavailable sealed layout passed.\n";
    return 0;
}

}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR command,int show){
    if(std::wstring(command).find(L"--workflow-access-ui-witness")!=std::wstring::npos)return workflowAccessUiWitness();
    if(std::wstring(command).find(L"--picture-components-ui-witness")!=std::wstring::npos)return pictureComponentsUiWitness();
    if(std::wstring(command).find(L"--picture-changes-witness")!=std::wstring::npos)return pictureChangesWitness();
    if(std::wstring(command).find(L"--picture-column-witness")!=std::wstring::npos)return pictureColumnWitness();
    if(std::wstring(command).find(L"--picture-motif-witness")!=std::wstring::npos)return pictureMotifWitness();
    if(std::wstring(command).find(L"--picture-edges-witness")!=std::wstring::npos)return pictureEdgesWitness();
    if(std::wstring(command).find(L"--picture-guide-ui-witness")!=std::wstring::npos)return beginnerGuideUiWitness();
    if(std::wstring(command).find(L"--picture-canvas-ui-witness")!=std::wstring::npos)return pictureCanvasUiWitness();
    if(std::wstring(command).find(L"--picture-clipboard-witness")!=std::wstring::npos)return pictureClipboardWitness();
    if(std::wstring(command).find(L"--picture-bucket-witness")!=std::wstring::npos)return pictureBucketWitness();
    if(std::wstring(command).find(L"--authoring-witness")!=std::wstring::npos)return authoringWitness();
    if(std::wstring(command).find(L"--witness")!=std::wstring::npos)return witness();
    SetProcessDPIAware();App a;a.dashboardPage=Action::DashboardProcesses;WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"SiftworksPlasmaLab";
    if(!RegisterClassW(&wc))return 1;
    HWND wnd=CreateWindowW(wc.lpszClassName,L"SIFTWORKS Semiconductor Simulation Lab",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,835,nullptr,nullptr,instance,&a);
    if(!wnd)return 2;ShowWindow(wnd,show);UpdateWindow(wnd);
    MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return static_cast<int>(msg.wParam);
}
