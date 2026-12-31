// SPDX-License-Identifier: GPL-3.0-only
#include "app/virtual_authoring.hpp"
#include <iostream>
#include <sstream>

using namespace sift::plasma;
using namespace sift::plasma::app;
unsigned count=0;
void check(bool ok,const char* why){++count;if(!ok)throw std::runtime_error(why);}
std::string bytes(const Session& s){std::ostringstream out;s.save(out);return out.str();}
Session restored(const Session& s){
    bool legacy=true;std::istringstream in(bytes(s));auto loaded=Session::load(in,legacy);
    check(!legacy&&bytes(loaded)==bytes(s),"exact canonical reopen");
    return loaded;
}
int main(){try{
    for(auto invalid:{"","-1","+1"," 1","1 ","1x","1.5","4294967296","100000000000000000000000000000"})
        check(!authoringNumber(invalid,0,100),"invalid number rejected");
    check(authoringNumber("0",0,100)==0&&authoringNumber("100",0,100)==100,"valid whole bounds");
    check(!sequenceRow(Mode::ReferenceEtch,true,"70","1","1"),"invalid coating mode");
    check(!sequenceRow(Mode::ALD,true,"70","1","1"),"unsupported cycle");
    check(!sequenceRow(Mode::ReferenceEtch,false,"101","1","1"),"source rejected");
    check(!sequenceRow(Mode::ReferenceEtch,false,"70","0","1"),"goal rejected");
    check(!sequenceRow(Mode::ReferenceEtch,false,"70","1","1001"),"limit rejected");
    check(!galleryRow("10","3","3",true)&&!galleryRow("5","1","3",true)&&
        !galleryRow("5","3","6",true),"gallery bounds");
    auto left=galleryRow("9","2","5",true),right=galleryRow("3","5","2",false);
    check(left&&right,"edited drawing rows");
    examples::GalleryDrawing drawing{*left,*right};
    Session session;
    auto bad=drawing;bad.left.halfWidth=10;
    auto initial=bytes(session);
    check(!session.authorGallery(bad)&&bytes(session)==initial,"invalid drawing atomic");
    check(session.authorGallery(drawing),"author exact gallery");
    check(session.lab().reference()==examples::layerGallery(drawing),"actual edited reference");
    check(session.lab().reference()!=examples::layerGallery(),"not default geometry");
    check(session.lab().section()==session.lab().reference()&&session.lab().tick()==0&&
        session.mode()==Mode::ReferenceEtch&&session.regions().size()==3,"fresh state with measurement regions");
    auto saved=restored(session);
    check(saved.lab().reference()==session.lab().reference(),"geometry persisted");
    auto prep=sequenceRow(Mode::ReferenceEtch,false,"41","9","12");
    auto coat=sequenceRow(Mode::ReferenceDeposit,true,"63","17","13");
    check(prep&&coat,"custom independent row values");
    SequencePlan plan{*prep,*coat};
    check(saved.authorSequence(plan)&&saved.sequenceProgress().state==SequenceState::Paused,"author parsed plan");
    auto paused=bytes(saved);
    check(!saved.authorGallery(examples::GalleryDrawing{},true)&&bytes(saved)==paused,"program replacement locked");
    auto mid=restored(saved);
    check(mid.sequence()&&*mid.sequence()==plan,"custom rows exact after reopen");
    check(mid.resumeSequence(),"resume authored sequence");
    for(unsigned i=0;i<30&&mid.sequenceProgress().state==SequenceState::Ready;++i)mid.step();
    check(mid.sequenceProgress().state==SequenceState::Complete&&mid.afterEtch(),"actual custom endpoint reached");
    check(mid.lab().ledger().acceptedEtch>=9&&mid.lab().ledger().acceptedFilm>=17,"actual accepted counts");
    auto complete=restored(mid);
    check(complete.sequence()&&*complete.sequence()==plan,"final rows preserved");
    check(complete.clearSequence(),"clear complete program");
    auto worked=bytes(complete);
    check(!complete.authorGallery(drawing)&&bytes(complete)==worked,"worked specimen requires explicit replacement");
    check(complete.authorGallery(drawing,true)&&complete.lab().tick()==0&&!complete.afterEtch()&&
        complete.lab().section()==examples::layerGallery(drawing),"explicit replacement clean");
    std::cout<<"Virtual authoring: "<<count<<" checks passed.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
