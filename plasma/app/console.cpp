// SPDX-License-Identifier: GPL-3.0-only
#include "app/workflow_report.hpp"
#include "app/field_projection_view.hpp"
#include "app/region_layout.hpp"
#include "app/experiment_card.hpp"
#include "app/coating_observation.hpp"
#include "app/activity_chronicle_view.hpp"
#include "app/endpoint_compare_view.hpp"
#include "app/paired_picture_inspection.hpp"
#include "app/fresh_picture_authoring.hpp"
#include "app/picture_edge_inspection.hpp"
#include "app/picture_change_inspection.hpp"
#include "app/picture_motif_view.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace sift::plasma;
using namespace sift::plasma::app;
namespace {
void section(const Section& s){
    const char key[]=".#MFSgAS";
    for(int y=0;y<s.height;y++){for(int x=0;x<s.width;x++)std::cout<<key[static_cast<unsigned>(s.at(x,y))];std::cout<<'\n';}
}
void wafer(const Session& s){
    auto f=s.field();if(!f){std::cout<<"Field off; uniform legacy launch.\n";return;}
    const int r=f->spec.radius,span=2*r+1;
    std::vector<std::string> rows(span,std::string(span,' '));
    std::uint64_t peak=0;for(auto site:f->sites)peak=std::max(peak,site.retained);
    for(const auto& site:f->sites)rows[site.y+r][site.x+r]=peak?":123456789"[site.retained*9/peak]:':';
    for(auto row:rows)std::cout<<row<<'\n';
    std::cout<<"Projected columns L/N/R:";
    for(auto col:s.fieldColumns())std::cout<<" "<<col[0]<<"/"<<col[1]<<"/"<<col[2];
    std::cout<<'\n';
}
Mode sequenceMode(const std::string& name){
    if(name=="etch")return Mode::ReferenceEtch;
    if(name=="icp")return Mode::CobraICP;
    if(name=="rie")return Mode::CapacitiveRIE;
    if(name=="pe")return Mode::CapacitivePE;
    if(name=="ordinary")return Mode::PolishOrdinary;
    if(name=="ppde")return Mode::PolishSelective;
    if(name=="deposit")return Mode::ReferenceDeposit;
    if(name=="pecvd")return Mode::PECVD;
    if(name=="icpcvd")return Mode::ICPCVD;
    throw std::runtime_error("unsupported virtual sequence mode");
}
void sequenceAction(Session& s,std::istream& in){
    std::string action,extra;in>>action;
    if(action=="define"){
        SequencePlan p;
        for(auto* stage:{&p.preparation,&p.coating}){
            std::string mode;
            if(!(in>>mode>>stage->source>>stage->goal>>stage->turnLimit))throw std::runtime_error("define PREP SOURCE GOAL MAX_TURNS COAT SOURCE GOAL MAX_TURNS");
            stage->mode=sequenceMode(mode);
        }
        if((in>>extra)||!s.authorSequence(p))throw std::runtime_error("fresh compatible specimen and valid virtual stage choices required");
    }else{
        if(in>>extra)throw std::runtime_error("sequence action takes no additional arguments");
        if(action=="resume"){if(!s.resumeSequence())throw std::runtime_error("sequence is absent, blocked or complete");}
        else if(action=="pause"){if(!s.pauseSequence())throw std::runtime_error("no sequence");}
        else if(action=="clear"){if(!s.clearSequence())throw std::runtime_error("pause first; clear retains current specimen/history");}
        else if(!action.empty()&&action!="status")throw std::runtime_error("sequence define|status|resume|pause|clear");
    }
    std::cout<<s.sequenceText()<<'\n';
}
void choose(Session& s,Mode m){if(!s.select(m))throw std::runtime_error("Clear the authored sequence, finish pending ALD cycle or reset incompatible trial");}
// Console counterpart to the native GUI's committed Changes overlay. The
// same canonical inspection owns classification, grouping and window clipping.
void pictureChanges(const Session& s,std::istream& in){
    int x=0,y=0;bool coordinate=false;std::string extra;
    in>>std::ws;
    if(!in.eof()){
        if(!(in>>x>>y)||(in>>extra)||!s.lab().section().inside(x,y))
            throw std::runtime_error("picture-changes [X Y]: coordinates must be inside the picture");
        coordinate=true;
    }
    PictureChangeInspection inspection;inspection.toggle();
    const auto* view=inspection.view(s);
    if(!view)throw std::logic_error("committed picture comparison unavailable");
    std::cout<<inspection.summary()<<'\n';
    std::cout<<"Committed picture entries: "<<view->committedEntries
        <<" | fictional endpoint colours only (not a physical process trajectory)\n";
    for(const auto& band:view->regions)
        std::cout<<"Picture window ["<<band.window.begin<<","<<band.window.end<<") | changed "<<band.changed
            <<" | rectangles "<<band.rectangles.size()<<'\n';
    if(coordinate)std::cout<<inspection.detail(s.lab().reference(),s.lab().section(),x,y)<<'\n';
}
void workflow(const Session& s){
    if(!s.afterEtch()){std::cout<<"No immutable after-etch checkpoint. Use checkpoint after etching.\n";return;}
    std::cout<<"After-etch checkpoint step "<<s.afterEtch()->tick()<<" | grid cells and orthogonal face incidences (not thickness)\n";
    for(const auto& r:s.workflow()){
        for(unsigned detail=0;detail<workflowDetailCount;++detail)std::cout<<workflowLine(r,detail)<<'\n';
    }
}
void status(const Session& s){if(s.sequence())std::cout<<s.sequenceText()<<'\n';const auto& l=s.lab();auto d=l.diagnostics();auto c=s.effectiveControls();auto x=l.ledger();auto p=s.profile();
 std::cout<<l.reference().specimen<<" | "<<shortName(s.mode())<<" | step "<<l.tick()
    <<" | source/bias/spread "<<c.source<<'/'<<c.bias<<'/'<<c.spread<<" | direct "<<p.directFraction
    <<" | remaining etch/film "<<l.etchRemaining()<<'/'<<l.filmRemaining()<<" | etched "<<x.acceptedEtch<<" | film added "<<x.acceptedFilm
    <<" | lost/blocked/rejected "<<x.escaped<<'/'<<x.blocked<<'/'<<x.rejected<<" | max top recess/growth "<<d.maxNetRecess<<'/'<<d.maxNetGrowth
    <<" | outer/substrate top range "<<d.surfaceRange<<"/"<<d.substrateRange<<" | remaining damaged "<<d.damagedCells<<" severity "<<d.severitySum<<" | balanced "<<l.balanced()<<"\n";
 if(auto f=s.field()){
    std::cout<<"Toy wafer "<<fieldName(f->spec.family)<<" radius "<<f->spec.radius<<" | source/sink/retained "<<f->source<<"/"<<f->sink<<"/"<<f->retained<<" | L/N/R "<<f->directions[0]<<"/"<<f->directions[1]<<"/"<<f->directions[2]<<" | centre/middle/edge relative means ";
    for(unsigned b=0;b<3;b++)std::cout<<processes::bandRelativeFlux(*f,b)<<" ";std::cout<<" (weight units, not packet stock)\n";
 }
 if(deepMode(s.mode())){const auto& p=s.deepCursor();std::cout<<"Next phase "<<phaseName(p.phase)<<" "<<p.phaseTick<<"/"<<s.deepPhaseLimit()<<" completed cycles "<<p.completedCycles<<" (numerical ticks)\n";}
 if(auto b=s.beamExchange()){
    auto d=b->ledger();auto c=s.beamControls();std::uint64_t donor=0;for(auto n:b->target())donor+=n;
    std::cout<<"Beam source / separate donor remaining "<<b->remaining()<<" / "<<donor
      <<" | tilt "<<c.tilt<<" faces "<<c.facesSample<<" target "<<c.targetOn
      <<" | issued / removed / deposited "<<d.issued<<" / "<<d.removed<<" / "<<d.deposited
      <<" | blocked / wall / escaped "<<d.blocked<<" / "<<d.wall<<" / "<<d.escaped
      <<" | target released / off / empty "<<d.targetReleased<<" / "<<d.targetOff<<" / "<<d.targetEmpty<<" | balanced "<<b->balanced()<<"\n";
 }
 if(auto g=s.nanoGrowth()){
    std::cout<<"NanoCVD "<<(s.nanoShape()==processes::NanoShape::Axial?"axial":"fanned")
      <<" | seeds "<<g->seeds().size()<<" | remaining precursor "<<g->remaining()<<" | emitted/deposited/unused "
      <<g->ledger().emitted<<'/'<<g->ledger().deposited<<'/'<<g->ledger().unused<<" | site cells/height/width:";
    for(auto m:g->metrics())std::cout<<" "<<m.occupied<<'/'<<m.height<<'/'<<m.width;
    std::cout<<" | Film is illustrative ZnO placeholder\n";
 }
 if(s.mode()==Mode::ALD){
    std::cout<<"Next phase "<<surfacePhaseName(s.surfacePhase())<<" | cycles "<<l.surfaceCycles()
        <<" | remaining A/B "<<s.surfaceRemainingA()<<'/'<<s.surfaceRemainingB();
    if(auto p=s.pendingSurface())std::cout<<" | activated/converted "<<p->activated()<<'/'<<p->converted();
    std::cout<<"\n";
 }
 if(auto m=s.trenchMetrics()){std::cout<<"Si removed "<<m->siRemoved<<", film retained "<<m->retainedFilm<<", side/floor film "<<m->sidewallFilm<<"/"<<m->floorFilm<<", mask loss "<<m->maskLost<<" | trench depth/max width/under mask/edge turns: ";
 for(auto f:m->feature)std::cout<<f.depth<<"/"<<f.maximumWidth<<"/"<<f.underMaskRemoved<<"/"<<f.edgeTurns<<"  ";std::cout<<"\n";}

}
}
int main(){
    Session s;CardPlan plan;std::optional<FreshPictureDraft> picture;std::optional<std::pair<Section,examples::PictureWrapPreview>> wrapReview;std::cout<<"SIFTWORKS PLASMA LAB | qualitative cell-equivalent model, not real tool settings\n"
    <<"commands: icp | rie | pe | etch | deposit | ordinary | ppde | drie | unprotected | smooth | pecvd | icpcvd | ald | coating | ibe | ibd | beam (fresh terrace) | nano | nano-seeded | nano-unseeded | inp | mesa | sealed | sic | sic-clean | sic-sealed | trench | trench-sealed (fresh trial) | mask COLUMN | endpoint"
    <<" | field off|dome|plate|cloud|spot [radius sx sy kx ky source sink spread] | wafer | field-projection | checkpoint | regions BEGIN END [BEGIN END ...] | layout list|whole|thirds|bands | experiment [list|plan PREP_INDEX COAT_INDEX|clear] | coating-observation | picture-edges | picture-changes [X Y] | motif-search TL TT TR TB SL ST SR SB [PAGE] | motif-origin TL TT TR TB SL ST SR SB X Y OFFSET | activity-chronicle [latest|PAGE] | compare-saves LEFT RIGHT BEGIN END [BEGIN END ...] | picture begin|add SHAPE X Y W H COLOUR MATCH single|mirror|bucket X Y W H SEED_X SEED_Y COLOUR [allow-boundary]|wrap-review X Y W H DX DY|wrap-stage X Y W H DX DY|undo|redo|preview|accept FRESH|cancel | pair-picture LEFT_START RIGHT_START SPAN forward|reflected | sequence define PREP SOURCE GOAL MAX_TURNS COAT SOURCE GOAL MAX_TURNS | sequence status|resume|pause|clear | workflow | report PATH | run N | step | source N | bias N | spread N | section | reference | save PATH | load PATH | reset | quit\n";
    status(s);std::string line;
    while(std::cout<<"> "&&std::getline(std::cin,line)){
        std::istringstream in(line);std::string cmd;in>>cmd;
        try{
            if(cmd=="quit")break;
            if(cmd=="run"){unsigned n;if(!(in>>n)||n>1000)throw std::runtime_error("enter 0..1000 steps");for(unsigned i=0;i<n;i++){if(s.sequence()&&s.sequenceProgress().state!=SequenceState::Ready)break;s.step();}}
            else if(cmd=="step")s.step();
            else if(cmd=="sequence")sequenceAction(s,in);
            else if(cmd=="wafer")wafer(s);
            else if(cmd=="field-projection"){std::string extra;if(in>>extra)throw std::runtime_error("field-projection takes no arguments");std::cout<<fieldProjectionText(s)<<'\n';}
            else if(cmd=="checkpoint"){if(!s.captureAfterEtch())throw std::runtime_error("checkpoint needs etch-only history and can be captured once; reset to replace");}
            else if(cmd=="regions"){
                std::vector<processes::FeatureWindow> windows;int b,e;
                while(in>>std::ws&&!in.eof()){if(!(in>>b>>e))throw std::runtime_error("expected region begin/end pairs");windows.push_back({b,e});}
                if(!s.setRegions(std::move(windows)))throw std::runtime_error("use 1..3 ordered nonoverlapping region intervals");
            }
            else if(cmd=="layout"){
                std::string key,extra;if(!(in>>key)||(in>>extra))throw std::runtime_error("layout list|whole|thirds|bands");
                const auto layouts=processes::referenceLayouts(s.lab().reference());
                if(key=="list"){
                    std::cout<<"Regions: "<<regionLayoutStatus(s,layouts)<<'\n';
                    for(const auto& p:layouts){
                        std::cout<<(p.kind==WorkflowLayout::Whole?"whole":p.kind==WorkflowLayout::EqualThirds?"thirds":"bands")<<": "<<p.name;
                        for(auto w:p.windows)std::cout<<" ["<<w.begin<<','<<w.end<<')';
                        std::cout<<'\n';
                    }
                }else{
                    WorkflowLayout kind;
                    if(key=="whole")kind=WorkflowLayout::Whole;
                    else if(key=="thirds")kind=WorkflowLayout::EqualThirds;
                    else if(key=="bands")kind=WorkflowLayout::TwoVisibleBands;
                    else throw std::runtime_error("layout list|whole|thirds|bands");
                    if(!applyRegionLayout(s,kind))throw std::runtime_error("layout unavailable for reference; existing windows retained");
                    std::cout<<"Measurement windows replaced explicitly; trial unchanged.\n";
                }
            }
            else if(cmd=="experiment"){
                std::string key,extra;in>>key;
                if(key.empty()||key=="list"){
                    if(in>>extra)throw std::runtime_error("experiment list|plan PREP_INDEX COAT_INDEX|clear");
                    if(auto t=examples::experimentTemplate(s.lab().reference())){
                        for(unsigned i=0;i<t->preparationChoices.size();++i)std::cout<<"Preparation "<<i<<": "<<shortName(t->preparationChoices[i])<<'\n';
                        for(unsigned i=0;i<t->coatingChoices.size();++i)std::cout<<"Coating "<<i<<": "<<shortName(t->coatingChoices[i])<<'\n';
                    }
                }else if(key=="plan"){
                    unsigned a,b;if(!(in>>a>>b)||(in>>extra)||!plan.set(s,a,b))throw std::runtime_error("Choose applicable zero-based card indexes; current plan retained");
                }else if(key=="clear"){
                    if(in>>extra)throw std::runtime_error("experiment clear takes no arguments");
                    plan.clear();
                }else throw std::runtime_error("experiment list|plan PREP_INDEX COAT_INDEX|clear");
                std::cout<<experimentCardText(s,plan)<<'\n';
            }
            else if(cmd=="coating-observation"){std::string extra;if(in>>extra)throw std::runtime_error("coating-observation takes no arguments");std::cout<<coatingObservationText(s)<<'\n';}
            else if(cmd=="picture-changes")pictureChanges(s,in);
            else if(cmd=="motif-origin"){auto report=pictureMotifOriginText(s,in);if(!report)throw std::runtime_error(motifOriginUsage);std::cout<<*report<<'\n';}
            else if(cmd=="motif-search"){auto report=pictureMotifText(s,in);if(!report)throw std::runtime_error(motifUsage);std::cout<<*report<<'\n';}
            else if(cmd=="picture-edges"){std::string extra;if(in>>extra)throw std::runtime_error("picture-edges takes no arguments");std::cout<<pictureEdgeText(s)<<'\n';}
            else if(cmd=="activity-chronicle"){
                std::string key,extra;in>>key;
                if(in>>extra)throw std::runtime_error("activity-chronicle [latest|PAGE]");
                const auto c=processes::observeActivity(s);
                const auto page=key.empty()||key=="latest"?activityPageCount(c):parseActivityPage(key);
                std::cout<<activityChronicleText(c,page)<<'\n';
            }
            else if(cmd=="compare-saves"){
                auto request=parseEndpointRequest(in);
                auto left=loadEndpoint(request.left),right=loadEndpoint(request.right);
                auto result=requireEndpointComparison(left,right,request.windows);
                for(std::size_t i=0;i<result.regions.size();++i)std::cout<<endpointRegionText(result,i)<<'\n';
            }
            else if(cmd=="picture"){
                std::string action,extra;in>>action;
                if(action=="wrap-review"||action=="wrap-stage"){
                    if(!picture||!picture->sourceStillCurrent(s)){wrapReview.reset();throw std::runtime_error("Begin an unchanged fresh picture draft first.");}
                    const bool review=action=="wrap-review";
                    if(review)wrapReview.reset();
                    auto current=picture->preview();
                    std::array<std::string,6> fields{};
                    for(auto& field:fields)if(!(in>>field)){wrapReview.reset();throw std::runtime_error("picture wrap-review|wrap-stage X Y W H DX DY");}
                    if(in>>extra){wrapReview.reset();throw std::runtime_error("Unexpected wrap argument.");}
                    auto op=current?pictureWrapRequest(fields,current->picture):std::nullopt;
                    if(!op){wrapReview.reset();throw std::runtime_error("Invalid wrap selection or signed shift.");}
                    if(review){
                        auto candidate=examples::previewFreshPictureWrap(current->picture,*op);
                        if(!candidate||!candidate->changed)throw std::runtime_error("Wrap is invalid or unchanged.");
                        section(candidate->picture);
                        std::cout<<"Wrap reviewed; "<<candidate->changed<<" changed; "<<candidate->selected
                                 <<" selected; wrapped offset "<<candidate->wrappedX<<","<<candidate->wrappedY
                                 <<". Repeat exact request with wrap-stage. Draft unchanged.\n";
                        wrapReview.emplace(current->picture,std::move(*candidate));
                    }else{
                        if(!wrapReview||!picture->stagePictureWrap(wrapReview->first,wrapReview->second,*op)){
                            wrapReview.reset();throw std::runtime_error("Wrap review stale, mismatched or full draft; review again.");
                        }
                        wrapReview.reset();std::cout<<"Wrap staged as one edit; committed picture unchanged.\n";
                    }
                }else if(action=="add"){wrapReview.reset();
                    if(!picture)throw std::runtime_error("Begin a fresh picture draft first.");
                    std::string shape,x,y,w,h,colour,match,mirror;
                    if(!(in>>shape>>x>>y>>w>>h>>colour>>match>>mirror)||(in>>extra))
                        throw std::runtime_error("picture add rect|ellipse|diamond X Y W H COLOUR(0..7) MATCH(any|0..7) single|mirror");
                    auto r=pictureStroke(shape,x,y,w,h,colour,match,mirror,picture->source());
                    if(!r||!picture->add(*r))throw std::runtime_error("Invalid picture stroke; draft retained.");
                }else if(action=="bucket"){wrapReview.reset();
                    if(!picture)throw std::runtime_error("Begin a fresh picture draft first.");
                    std::string x,y,w,h,sx,sy,c,flag;
                    if(!(in>>x>>y>>w>>h>>sx>>sy>>c))throw std::runtime_error("picture bucket X Y W H SEED_X SEED_Y COLOUR [allow-boundary]");
                    bool overrideBoundary=false;
                    if(in>>flag){if(flag!="allow-boundary"||(in>>extra))throw std::runtime_error("Invalid bucket override.");overrideBoundary=true;}
                    auto op=pictureBucket(x,y,w,h,sx,sy,c,overrideBoundary,picture->source());
                    if(!op)throw std::runtime_error("Invalid bucket coordinates.");
                    auto preview=picture->bucketPreview(*op);
                    if(preview.status==examples::BucketStatus::Boundary){
                        std::cout<<"Boundary refused; "<<preview.selected.size()<<" selected; draft unchanged. Explicit allow-boundary permits it.\n";
                    }else if(!picture->addBucket(*op))throw std::runtime_error("Invalid, same-colour or full draft; unchanged.");
                    else std::cout<<"Draft bucket: "<<preview.selected.size()<<" coordinates; committed picture unchanged.\n";
                }else if(action=="accept"){wrapReview.reset();
                    std::string confirm;if(!(in>>confirm)||(in>>extra)||confirm!="FRESH"||!picture||!picture->accept(s,true))
                        throw std::runtime_error("Fresh nonempty unchanged-source draft and explicit FRESH confirmation required.");
                    picture.reset();plan.clear();std::cout<<"Fresh fictional picture accepted; default toy state and new thirds.\n";
                }else{
                    if(in>>extra)throw std::runtime_error("Unexpected picture argument.");
                    if(action=="begin"){wrapReview.reset();
                        if(picture)throw std::runtime_error("Cancel existing draft before starting another.");
                        picture=FreshPictureDraft::begin(s);if(!picture)throw std::runtime_error("Fresh undamaged tick-zero picture required.");
                    }else if(action=="cancel"){wrapReview.reset();picture.reset();std::cout<<"Picture draft cancelled.\n";}
                    else if(action=="undo"){wrapReview.reset();if(!picture||!picture->undo())throw std::runtime_error("No picture stroke to undo.");}
                    else if(action=="redo"){wrapReview.reset();if(!picture||!picture->redo())throw std::runtime_error("No picture stroke to redo.");}
                    else if(action=="preview"){
                        if(!picture)throw std::runtime_error("No picture draft.");
                        auto preview=picture->preview();if(!preview)throw std::runtime_error("Invalid picture draft.");
                        section(preview->picture);
                        std::cout<<"Draft only; "<<preview->changedCoordinates<<" changed picture coordinates; "<<preview->strokes.size()<<" edits; "<<picture->redoCount()<<" redo available.\n";
                    }else throw std::runtime_error("picture begin|add|bucket|wrap-review|wrap-stage|undo|redo|preview|accept FRESH|cancel");
                }
            }
            else if(cmd=="pair-picture"){
                std::string left,right,span,orientation,extra;
                if(!(in>>left>>right>>span>>orientation)||(in>>extra)||(orientation!="forward"&&orientation!="reflected"))
                    throw std::runtime_error("pair-picture LEFT_START RIGHT_START SPAN forward|reflected");
                const auto plan=parsePairPlan(left,right,span,s.lab().reference().width,orientation=="reflected");
                PairedPictureInspection picture;
                if(!plan||!picture.configure(s,*plan))throw std::runtime_error("Picture pair refused: ordered disjoint equal intervals required");
                const auto* view=picture.view(s);
                std::cout<<PairedPictureInspection::summary(*view)<<'\n'
                    <<"Picture colour changes (neither/left/right/both): "<<view->changed[0]<<"/"<<view->changed[1]<<"/"<<view->changed[2]<<"/"<<view->changed[3]<<" | committed entries "<<view->committedEntries<<'\n'
                    <<"Fictional picture comparison only; no alignment, measurement-window or session edits.\n";
            }
            else if(cmd=="workflow")workflow(s);
            else if(cmd=="report"){
                std::string p;std::getline(in>>std::ws,p);if(p.empty())throw std::runtime_error("enter report path");
                if(!s.afterEtch())throw std::runtime_error("Freeze after etch before exporting a workflow report");
                std::ofstream f(std::filesystem::path(p),std::ios::binary);writeWorkflowReport(s,f);
                f.close();if(!f)throw std::runtime_error("workflow report write failed");
                std::cout<<"Exported dimensionless workflow cells and face counts.\n";
            }
            else if(cmd=="field"){
                std::string kind;in>>kind;
                if(kind=="off"){if(!s.setField(std::nullopt))throw std::runtime_error("reset before changing field");}
                else{
                    processes::FieldSpec f;
                    if(kind=="dome")f.family=processes::FieldFamily::BroadDome;
                    else if(kind=="plate")f.family=processes::FieldFamily::FlatPlate;
                    else if(kind=="cloud")f.family=processes::FieldFamily::DiffuseCloud;
                    else if(kind=="spot")f.family=processes::FieldFamily::DirectedSpot;
                    else throw std::runtime_error("unknown field family");
                    if(in>>std::ws&&!in.eof()){
                        if(!(in>>f.radius>>f.sourceX>>f.sourceY>>f.sinkX>>f.sinkY>>f.sourceWeight>>f.sinkWeight>>f.spread))
                            throw std::runtime_error("enter all eight fictional field parameters");
                        std::string extra;if(in>>extra)throw std::runtime_error("unexpected field parameter");
                    }
                    if(!s.setField(f))throw std::runtime_error("reset first; fields support reference, named etch and continuous film only");
                }
            }
            else if(cmd=="icp")choose(s,Mode::CobraICP);else if(cmd=="rie")choose(s,Mode::CapacitiveRIE);else if(cmd=="pe")choose(s,Mode::CapacitivePE);
            else if(cmd=="etch")choose(s,Mode::ReferenceEtch);else if(cmd=="deposit")choose(s,Mode::ReferenceDeposit);
            else if(cmd=="ordinary")choose(s,Mode::PolishOrdinary);else if(cmd=="ppde")choose(s,Mode::PolishSelective);
            else if(cmd=="drie")choose(s,Mode::CyclicDRIE);else if(cmd=="unprotected")choose(s,Mode::UnprotectedDRIE);else if(cmd=="smooth")choose(s,Mode::SmoothDRIE);
            else if(cmd=="pecvd")choose(s,Mode::PECVD);else if(cmd=="icpcvd")choose(s,Mode::ICPCVD);else if(cmd=="ald")choose(s,Mode::ALD);
            else if(cmd=="ibe")choose(s,Mode::BeamEtch);else if(cmd=="ibd")choose(s,Mode::BeamDeposit);
            else if(cmd=="beam"){if(s.lab().tick()||s.pendingSurface())throw std::runtime_error("save then reset before replacing specimen");s.sample(Sample::Beam);plan.clear();}
            else if(cmd=="nano")choose(s,Mode::NanoCVD);
            else if(cmd=="nano-seeded"||cmd=="nano-unseeded"){
                if(s.lab().tick()||s.pendingSurface())throw std::runtime_error("save then reset before replacing specimen");
                s.sample(cmd=="nano-seeded"?Sample::Nano:Sample::NanoUnseeded);plan.clear();
            }
            else if(cmd=="coating"){if(s.lab().tick()||s.pendingSurface())throw std::runtime_error("save then reset before replacing specimen");s.sample(Sample::Coating);plan.clear();}
            else if(cmd=="endpoint"){auto e=s.runPolishEndpoint();std::cout<<(e.reached?"Endpoint reached: ":"Endpoint not reached: ")<<e.accepted<<"/"<<e.target<<" emitted "<<e.emitted<<'\n';}
            else if(cmd=="inp"||cmd=="mesa"||cmd=="sealed"||cmd=="sic"||cmd=="sic-clean"||cmd=="sic-sealed"||cmd=="trench"||cmd=="trench-sealed"){if(s.lab().tick()!=0||s.pendingSurface())throw std::runtime_error("save then reset before replacing specimen");s.sample(cmd=="inp"?Sample::InP:cmd=="mesa"?Sample::Mesa:cmd=="sealed"?Sample::SealedMesa:cmd=="sic"?Sample::SiCDamaged:cmd=="sic-clean"?Sample::SiCClean:cmd=="sic-sealed"?Sample::SiCSealed:cmd=="trench"?Sample::Trench:Sample::SealedTrench);plan.clear();}
            else if(cmd=="mask"){int x;if(!(in>>x)||!s.editMaskColumn(x))throw std::runtime_error("mask edit requires fresh layered specimen and valid column");}
            else if(cmd=="source"||cmd=="bias"||cmd=="spread"){
                unsigned n;if(!(in>>n)||n>100||!s.knob(cmd=="source"?0:cmd=="bias"?1:2,n))throw std::runtime_error("invalid normalized control or unavailable independent bias");
            }else if(cmd=="section")section(s.lab().section());else if(cmd=="reference")section(s.lab().reference());
            else if(cmd=="save"||cmd=="load"){std::string p;std::getline(in>>std::ws,p);if(p.empty())throw std::runtime_error("enter path");
                if(cmd=="save"){std::ofstream f(p);s.save(f);}else{std::ifstream f(p);bool legacy=false;s=Session::load(f,legacy);plan.clear();if(legacy)std::cout<<"Legacy model opened in reference mode; tool identity not stored.\n";}}
            else if(cmd=="reset"){s.reset();plan.clear();}
            else if(!cmd.empty())std::cout<<"unknown command\n";
            status(s);
        }catch(const std::exception& e){std::cerr<<e.what()<<"\n";}
    }
}
