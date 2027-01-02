#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Portable source-coupled audit of the actual Win32 field hit/marker code.
Not Win32, GDI, DPI, a physical experiment, or UI automation. Requires C++20.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
source = (ROOT / "plasma/app/windows.cpp").read_text()

def block(start, text=source):
    """Extract the exact current function/branch, fail if layout changes."""
    i = text.index(start)
    opening = text.index("{", i)
    depth = 0
    for j in range(opening, len(text)):
        if text[j] == "{":
            depth += 1
        elif text[j] == "}":
            depth -= 1
            if depth == 0:
                return text[i:j+1]
    raise AssertionError("unterminated source fragment")

rect = block("RECT fieldMap(RECT card")
handler = block("case WM_LBUTTONDOWN:")
field = block("if(auto f=a->session.field())", handler)
chamber = block("void chamber(HDC")
marker = block("const auto mark=[&](int x,int y,COLORREF c)", chamber)

PRELUDE = r'''
#include "app/chamber_viewport.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>
using namespace sift::plasma;
using namespace sift::plasma::app;
struct RECT {int left,top,right,bottom;};
using COLORREF=unsigned;
constexpr unsigned MK_CONTROL=8, MK_SHIFT=4;
RECT box(int x,int y,int w,int h){return {x,y,x+w,y+h};}
int width(RECT r){return r.right-r.left;}
int height(RECT r){return r.bottom-r.top;}
bool contains(RECT r,int x,int y){return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;}
struct Layout{RECT chamberClip,chamberContent;};
struct App{Session session;bool running=false;std::string message;};
'''
HARNESS = r'''
unsigned checks=0, cases=0, compactMarkers=0, extraMarkerPixels=0, visibleExtra=0, visibleOutsideMap=0;
void need(bool good,const char* message){++checks;if(!good)throw std::runtime_error(message);}
std::string bytes(const Session& s){std::ostringstream o;s.save(o);return o.str();}
Layout visual(int available,int request, int radius){
  const int minimum=chamberContentHeight(Mode::ReferenceEtch,2*radius+1);
  auto view=chamberViewport(available,minimum,request);
  return {box(950,341,250,view.visibleHeight),box(950,341-view.offset,250,view.contentHeight)};
}
int main(int argc,char** argv){try{
    // This is an independent pixel-cell oracle: enumerate painted rectangles.
    // The audited rectangle/handler/marker code is extracted, not rewritten.
    for(int radius:{4,12,32})for(int available:{150,220,600}){
        auto s=processes::FieldSpec{};s.radius=radius;
        for(int offset:{0,31,100000}){
            App a;need(a.session.setField(s),"fresh field refused");
            auto l=visual(available,offset,radius);
            auto m=fieldMap(l.chamberContent,*a.session.field());
            int unit=width(m)/(2*radius+1);
            need(unit>=1,"zero-sized cell");
            // Source/sink authoring, entire cell under actual clipped display.
            for(auto coord:std::vector<std::pair<int,int>>{{-radius,0},{radius,0},{0,-radius},{0,radius},{1,1},{radius,radius}}){
                const auto [cx,cy]=coord;
                int x=m.left+(cx+radius)*unit+unit/2;
                int y=m.top +(cy+radius)*unit+unit/2;
                bool visible=contains(l.chamberClip,x,y)&&cx*cx+cy*cy<=radius*radius;
                const std::string before=bytes(a.session);
                auto old=a.session.field()->spec;
                click(&a,l,x,y,0);
                if(visible){
                    need(a.session.field()->spec.sourceX==cx&&a.session.field()->spec.sourceY==cy,"painted source / hit differs");
                    need(a.session.field()->spec.sinkX==old.sinkX&&a.session.field()->spec.sinkY==old.sinkY,"source click moved sink");
                    click(&a,l,x,y,MK_SHIFT);
                    need(a.session.field()->spec.sinkX==cx&&a.session.field()->spec.sinkY==cy&&a.session.field()->spec.sinkWeight>0,"painted sink / hit differs");
                    click(&a,l,x,y,MK_CONTROL);
                    need(!a.session.field()->spec.sinkWeight,"sink off ignored");
                    ++cases;
                }else need(bytes(a.session)==before,"clipped/outer disk click changed session");
            }
            for(auto p:std::vector<std::pair<int,int>>{{m.right,m.top},{m.left-1,m.top},{m.left,m.bottom},{m.left,m.top-1},{m.left,l.chamberClip.bottom}}){
                // Skip points on an actual visible pixel, as the footer test
                // can coincide with a map boundary in the compact case.
                const auto [x,y]=p;
                if(contains(m,x,y)&&contains(l.chamberClip,x,y))continue;
                auto before=bytes(a.session);click(&a,l,x,y,0);
                need(bytes(a.session)==before,"outside visible field click accepted");
            }
            // A visual marker ought to represent one discrete cell. Observe
            // the exact drawing rectangle at the outer boundary and centre.
            for(auto coord:std::vector<std::pair<int,int>>{{radius,0},{0,0}}){
                const auto [cx,cy]=coord;
                auto p=markRect(m,radius,cx,cy);
                auto expected=box(m.left+(cx+radius)*unit,m.top+(cy+radius)*unit,unit,unit);
                need(p.left==expected.left&&p.top==expected.top,"marker origin incorrect");
                if(width(p)!=unit||height(p)!=unit){
                    ++compactMarkers;
                    extraMarkerPixels+=width(p)*height(p)-unit*unit;
                    need(unit==1,"unexpected marker overdraw outside one-pixel mode");
                    for(int x=p.left;x<p.right;++x)for(int y=p.top;y<p.bottom;++y)
                        if(contains(l.chamberClip,x,y)&&!contains(expected,x,y)){
                            ++visibleExtra;if(!contains(m,x,y))++visibleOutsideMap;
                        }
                }
            }
            // Field origin editing is refused after actual committed history,
            // even though viewing/scrolling is still possible.
            a.session.step();
            need(a.session.lab().tick()>0,"actual nonzero history required");
            auto before=bytes(a.session);
            for(int y=std::max(m.top,l.chamberClip.top);y<std::min(m.bottom,l.chamberClip.bottom);++y){
                int x=(m.left+m.right)/2;
                click(&a,l,x,y,MK_SHIFT);
                need(bytes(a.session)==before,"worked field click changed trial");
            }
        }
    }
    std::cout<<checks<<" field input/marker assertions; "<<cases<<" visible fresh-cell edit arms\n";
    std::cout<<"Observed one-pixel marker overdraw in "<<compactMarkers<<" marker arms, "<<extraMarkerPixels<<" extra painted pixels (unclipped rectangles), "<<visibleExtra<<" visible extras, "<<visibleOutsideMap<<" visible outside the map.\n";
    if(argc>1&&compactMarkers)return 2;
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<" at check "<<checks<<"\n";return 1;}}
'''

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--strict-marker",action="store_true",help="fail if current markers paint beyond one logical cell")
    parser.add_argument("--candidate-exact-marker",action="store_true",help="test only a proposed one-cell drawing rectangle in the temporary extracted code; never changes production")
    args=parser.parse_args()
    selected_marker=marker
    if args.candidate_exact_marker:
        old="std::max(2,unit),std::max(2,unit)"
        if old not in selected_marker:
            raise AssertionError("candidate no longer matches the source")
        selected_marker=selected_marker.replace(old,"unit,unit")
    with tempfile.TemporaryDirectory(prefix="sift-chamber-qa-") as d:
        d=Path(d)
        code=PRELUDE+rect+"\nvoid click(App* a,Layout l,int x,int y,unsigned w){"+field+"}\n"
        code+=r'''
RECT markRect(RECT map,int r,int x,int y){
    const int span=2*r+1,size=width(map),unit=size/span,left=map.left,top=map.top;
    RECT recorded{};
    int dc=0;
    auto fill=[&](int,RECT p,COLORREF){recorded=p;};
'''
        code+=selected_marker+";\nmark(x,y,1);return recorded;}\n"+HARNESS
        cpp=d/"qa.cpp";cpp.write_text(code)
        exe=d/"qa"
        sources=[ROOT/"plasma/model/lab.cpp",*sorted((ROOT/"plasma/processes").glob("*.cpp")),*sorted((ROOT/"plasma/examples").glob("*.cpp"))]
        subprocess.run(["g++","-std=c++20","-O2","-I",str(ROOT/"plasma"),str(cpp),*map(str,sources),"-o",str(exe)],check=True)
        result=subprocess.run([str(exe),*(["strict"] if args.strict_marker else [])])
        return result.returncode
if __name__=="__main__":
    raise SystemExit(main())
