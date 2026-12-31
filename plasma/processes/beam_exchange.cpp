// SPDX-License-Identifier: GPL-3.0-only
#include "beam_exchange.hpp"
#include <algorithm>
#include <numeric>
#include <stdexcept>
namespace sift::plasma::processes {
BeamExchange::BeamExchange(Section sample, BeamMode mode, std::uint64_t source,
                           std::vector<unsigned> targetColumns)
    :start_(std::move(sample)),current_(start_),mode_(mode),
      originalTarget_(std::move(targetColumns)),target_(originalTarget_),
      source_(source),remaining_(source){
    if(!start_.valid() || (mode_!=BeamMode::Removal && mode_!=BeamMode::TargetTransfer)
       || (mode_==BeamMode::Removal && !target_.empty())
       || (mode_==BeamMode::TargetTransfer && target_.size()!=static_cast<std::size_t>(start_.width)))
        throw std::invalid_argument("invalid beam scene");
}
void BeamExchange::advance(unsigned packets, BeamControls c){
    if(c.tilt < -2 || c.tilt > 2)throw std::invalid_argument("invalid lattice tilt");
    if(!c.sourceOn)return;
    const auto n=std::min<std::uint64_t>({packets,remaining_,4096});
    for(std::uint64_t i=0;i<n;++i){
        --remaining_;++ledger_.issued;
        const int x=static_cast<int>(cursor_++%current_.width);
        if(mode_==BeamMode::TargetTransfer){
            // A separate expendable donor mask, not removal from the sample.
            if(!c.targetOn){++ledger_.targetOff;continue;}
            if(!target_[x]){++ledger_.targetEmpty;continue;}
            --target_[x];++ledger_.targetReleased;
        }
        sampleRay(x,c);
    }
}
void BeamExchange::sampleRay(int launch,BeamControls c){
    if(!c.facesSample){++ledger_.wall;return;}
    int last=-1,previousX=launch;
    // A staircase traverses an extra horizontal cell on a column change;
    // it cannot skip a side-contact or place a diagonal-only hanging film.
    auto hit=[&](int x,int y){
        if(!current_.inside(x,y)){++ledger_.wall;return true;}
        const auto at=y*current_.width+x;
        const auto material=current_.cells[at];
        if(material==Material::Empty){last=at;return false;}
        if(material==Material::Mask){++ledger_.blocked;return true;}
        if(mode_==BeamMode::Removal){
            current_.cells[at]=Material::Empty;
            if(!current_.damage.empty())current_.damage[at]=0;
            ++ledger_.removed;return true;
        }
        if(last<0){++ledger_.blocked;return true;}
        current_.cells[last]=Material::Film;
        if(!current_.damage.empty())current_.damage[last]=0;
        ++ledger_.deposited;return true;
    };
    for(int y=0;y<current_.height;++y){
        const int x=launch+(y*c.tilt)/4;
        if(y&&x!=previousX&&hit(x,y-1))return;
        if(hit(x,y))return;
        previousX=x;
    }
    ++ledger_.escaped;
}
bool BeamExchange::balanced()const{
    if(!current_.valid()||source_-remaining_!=ledger_.issued)return false;
    const auto a=start_.count(),b=current_.count();
    for(unsigned i=1;i<material_count;++i){
        if(mode_==BeamMode::TargetTransfer){
            if(b[i]!=a[i]+(i==static_cast<unsigned>(Material::Film)?ledger_.deposited:0))return false;
        }else if(b[i]>a[i]|| (i==static_cast<unsigned>(Material::Mask)&&b[i]!=a[i]))return false;
    }
    if(mode_==BeamMode::Removal)
        return b[0]==a[0]+ledger_.removed
            && ledger_.issued==ledger_.removed+ledger_.blocked+ledger_.wall+ledger_.escaped;
    const auto sum=[](const auto& t){return std::accumulate(t.begin(),t.end(),std::uint64_t{0});};
    return a[0]==b[0]+ledger_.deposited
        && sum(originalTarget_)==sum(target_)+ledger_.targetReleased
        && ledger_.issued==ledger_.targetReleased+ledger_.targetOff+ledger_.targetEmpty
        && ledger_.targetReleased==ledger_.deposited+ledger_.blocked+ledger_.wall+ledger_.escaped;
}
}
