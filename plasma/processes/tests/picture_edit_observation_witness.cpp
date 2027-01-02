// SPDX-License-Identifier: GPL-3.0-only
#include "../../examples/picture_edit_observation.hpp"
#include <iostream>
#include <stdexcept>
#include <limits>
using namespace sift::plasma;
using namespace sift::plasma::examples;
namespace {
unsigned checks=0;
void check(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
void compareCanonical(const Section& source,std::span<const PictureStroke> strokes){
    const Section before=source;
    auto h=observePictureEdits(source,strokes);
    auto p=previewFreshPicture(source,strokes);
    check(h&&p&&h->picture==p->picture&&source==before,"same canonical draft, immutable source");
    check(h->netChanged==p->changedCoordinates,"same net change");
    std::vector<unsigned> footprints(source.cells.size()),matched(source.cells.size()),changes(source.cells.size()),last(source.cells.size());
    // Independent prefix comparison against the canonical drawing preview.
    Section prev=source;
    for(std::size_t k=0;k<strokes.size();++k){
        auto next=previewFreshPicture(source,strokes.first(k+1));
        check(bool(next),"valid prefix");
        const auto& r=strokes[k];
        check(h->strokes[k].footprint==next->strokes[k].footprint &&
              h->strokes[k].matched==next->strokes[k].matched &&
              h->strokes[k].changed==next->strokes[k].changed,"same per-stroke counts");
        for(std::size_t i=0;i<prev.cells.size();++i){
            const int x=int(i%source.width),y=int(i/source.width);
            const bool hit=stencilCell(r,x,y)||(r.mirror&&stencilCell(r,source.width-1-x,y));
            footprints[i]+=hit;
            matched[i]+=hit&&(!r.match||prev.cells[i]==*r.match);
            if(next->picture.cells[i]!=prev.cells[i]){++changes[i];last[i]=unsigned(k+1);}
        }
        prev=next->picture;
    }
    std::size_t untouched=0,noChange=0,restored=0,net=0,overwritten=0;
    for(std::size_t i=0;i<source.cells.size();++i){
        const auto& e=h->cells[i];
        check(e.footprints==footprints[i]&&e.matched==matched[i]&&e.changed==changes[i]&&e.lastChange==last[i],"coordinate counts match independent prefix oracle");
        check(e.original==source.cells[i]&&e.final==prev.cells[i],"same colour labels");
        if(!footprints[i])++untouched;
        else if(!changes[i])++noChange;
        else if(source.cells[i]==prev.cells[i])++restored;
        else ++net;
        overwritten+=changes[i]>=2;
    }
    check(h->neverCovered==untouched&&h->coveredNoChange==noChange&&h->restored==restored&&h->netChanged==net&&h->overwritten==overwritten,"aggregate categories exact");
    check(untouched+noChange+restored+net==source.cells.size(),"exact partition");
}
}
int main()try{
    using M=Material;
    using S=StencilShape;
    Section base{8,1,"Fictional colour strip",{M::Empty,M::Empty,M::Mask,M::Film,M::Empty,M::Empty,M::Film,M::Empty}};
    const std::array<PictureStroke,5> strokes{{
        {0,0,4,1,S::Rectangle,M::Film,M::Empty,false},
        {0,0,1,1,S::Rectangle,M::Empty,M::Film,false},
        {1,0,1,1,S::Rectangle,M::Mask,M::Film,false},
        {1,0,1,1,S::Rectangle,M::Mask,M::Mask,false},
        {5,0,1,1,S::Rectangle,M::Mask,M::Film,false}
    }};
    auto h=observePictureEdits(base,strokes);
    check(h&&h->neverCovered==3&&h->coveredNoChange==3&&h->restored==1&&h->netChanged==1&&h->overwritten==2,"hand-derived chart categories");
    check(h->cells[0].changed==2&&h->cells[0].lastChange==2&&h->cells[0].restored(),"explicit restored cell");
    check(h->cells[1].footprints==3&&h->cells[1].matched==3&&h->cells[1].changed==2&&h->cells[1].lastChange==3,"same-colour match not actual write");
    check(h->cells[5].footprints==1&&h->cells[5].matched==0&&h->cells[5].lastChange==0,"filtered cell not a change");
    compareCanonical(base,strokes);
    compareCanonical(base,{});
    Section card{7,5,"Fictional colour card",std::vector<M>(35,M::Empty)};
    const std::array<PictureStroke,4> mix{{
        {1,1,5,3,S::Ellipse,M::Film,std::nullopt,false},
        {0,0,3,3,S::Diamond,M::Mask,M::Empty,true},
        {2,2,3,1,S::Rectangle,M::Empty,M::Film,false},
        {3,2,1,1,S::Rectangle,M::Film,M::Empty,true}
    }};
    compareCanonical(card,mix);
    auto mirrored=observePictureEdits(card,mix);
    check(mirrored&&mirrored->cells[2*7+3].footprints==3&&mirrored->cells[2*7+3].changed==3,"self-overlapped mirror counts once");
    auto bad=strokes;bad.back().width=std::numeric_limits<int>::max();
    check(!observePictureEdits(base,bad),"reject invalid later stroke atomically");
    bad=strokes;bad.back().paint=M::Count;check(!observePictureEdits(base,bad),"reject invalid paint");
    auto severity=card;severity.damage.assign(card.cells.size(),0);
    check(!observePictureEdits(severity,mix),"reject even zero severity plane");
    std::vector<PictureStroke> tooMany(maxPictureStrokes+1,strokes[0]);
    check(!observePictureEdits(base,tooMany),"reject too many strokes");
    std::vector<PictureStroke> alternating;
    for(std::size_t n=0;n<maxPictureStrokes;++n)
        alternating.push_back({0,0,1,1,S::Rectangle,n%2?M::Empty:M::Film,std::nullopt,false});
    compareCanonical(base,alternating);
    auto cap=observePictureEdits(base,alternating);
    check(cap&&cap->cells[0].changed==maxPictureStrokes&&cap->cells[0].lastChange==maxPictureStrokes&&cap->cells[0].restored(),"counter bound exact");
    std::cout<<"Fictional picture edit observation: "<<checks<<" checks passed.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
