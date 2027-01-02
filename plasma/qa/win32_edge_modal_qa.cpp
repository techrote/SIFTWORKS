// SPDX-License-Identifier: GPL-3.0-only
// Actual own-window, non-input desktop integration of the fictional picture report.
#include "../app/windows.cpp"
#include "../processes/picture_change_rectangles.hpp"
#include <set>
#include <iostream>
namespace {
unsigned checks=0;
void q(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string saveState(const App& a){std::ostringstream out;a.session.save(out);return out.str();}
std::string textAt(HWND w){std::string t(GetWindowTextLengthA(w)+1,'\0');t.resize(GetWindowTextA(w,t.data(),int(t.size())));t.erase(std::remove(t.begin(),t.end(),'\r'),t.end());return t;}
struct Oracle {
 std::string report;
 std::size_t changed=0;
};
Oracle auditExpected(const Session& s){
 // Enumerate the preceding-neighbour coordinates independently of the report
 // implementation. Count changes directly from the canonical pair of grids.
 const auto& a=s.lab().reference();const auto& b=s.lab().section();
 auto ws=s.regions();const bool fallback=ws.empty();if(fallback)ws={{0,a.width}};
 std::ostringstream o;
 o<<"VIRTUAL PICTURE EDGE CENSUS - ordered grid colour pairs, not physical measurements"
  <<"\nACTUAL committed entries: "<<s.lab().history().size()
  <<" | Pending surface: "<<(s.pendingSurface()?"excluded":"none")
  <<"\nOriginal reference -> committed live picture; chosen controls are not history."
  <<"\n"<<(fallback?"No stored windows: viewing whole picture without changing them.":"Active measurement windows, unchanged.")
  <<"\nAn internal horizontal pair belongs to its left column; vertical to its upper cell."
  <<"\nRight-side seam edges remain counted; no outside-picture edges.";
 static constexpr const char* names[]={"Empty","InP","Mask","Film","SiC","GaN","AlGaN","Si"};
 auto overlay=processes::observePictureChanges(s,ws);q(overlay.has_value(),"committed rectangle observer accepts same windows");
 std::size_t changed=0;
 for(std::size_t n=0;n<ws.size();++n){
  auto w=ws[n];std::size_t direct=0;
  for(int y=0;y<a.height;++y)for(int x=w.begin;x<w.end;++x)direct+=a.at(x,y)!=b.at(x,y);
  const auto& band=overlay->regions[n];q(band.changed==direct,"rectangle observer equals independently counted changed cells");
  changed+=direct;
  o<<"\n\nWindow ["<<w.begin<<","<<w.end<<")";
  for(int d=0;d<2;++d){
   unsigned prior[8][8]{},after[8][8]{},bins[5]{},num=0,unequalBefore=0,unequalAfter=0;
   for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){
    const int px=x-(d==0),py=y-(d==1);
    if(px<0||py<0||px<w.begin||px>=w.end)continue;
    const auto i=unsigned(a.at(px,py)),j=unsigned(a.at(x,y)),k=unsigned(b.at(px,py)),l=unsigned(b.at(x,y));
    ++prior[i][j];++after[k][l];++num;unequalBefore+=i!=j;unequalAfter+=k!=l;
    const bool same=i==k&&j==l;
    const unsigned klass=same?0:(i==j?(k==l?4:1):(k==l?2:3));++bins[klass];
   }
   o<<"\n"<<(d==0?"Horizontal (left -> right)":"Vertical (upper -> lower)")
    <<" | pairs "<<num<<" | unlike-colour original / live "<<unequalBefore<<" / "<<unequalAfter
    <<"\n same ordered pair / new boundary / lost boundary / changed boundary / changed uniform: "
    <<bins[0]<<" / "<<bins[1]<<" / "<<bins[2]<<" / "<<bins[3]<<" / "<<bins[4]
    <<"\n Original -> Live counts for each observed ordered colour pair:";
   if(!num)o<<" none";
   for(unsigned i=0;i<8;++i)for(unsigned j=0;j<8;++j)if(prior[i][j]||after[i][j])
    o<<"\n  "<<names[i]<<" -> "<<names[j]<<": "<<prior[i][j]<<" -> "<<after[i][j];
  }
 }
 q(overlay->committedEntries==s.lab().history().size()&&overlay->pendingSurface==bool(s.pendingSurface()),"rectangle observer metadata exact");
 return {o.str(),changed};
}
struct Trial{HWND owner{};App* app{};std::string expected,before,displayed,error;bool visited=false,byClose=false;};
Trial* live=nullptr;
BOOL CALLBACK visit(HWND w,LPARAM){
 if(!live||live->visited||!IsWindowVisible(w)||GetWindow(w,GW_OWNER)!=live->owner||
    textAt(w)!="Virtual picture edge census - read only")return TRUE;
 auto& t=*live;t.visited=true;
 try{
  HWND edit=GetDlgItem(w,352),close=GetDlgItem(w,IDOK),label=GetDlgItem(w,351);
  q(edit&&close&&label,"actual report controls present");
  const LONG_PTR style=GetWindowLongPtrW(edit,GWL_STYLE);
  q((style&ES_READONLY)&&(style&ES_MULTILINE)&&(style&WS_VSCROLL)&&(style&WS_HSCROLL),"native readonly multiline scrolling edit");
  RECT client{};GetClientRect(w,&client);
  for(auto h:{edit,close,label}){RECT r{};q(GetWindowRect(h,&r)!=0,"actual control bounds");POINT a{r.left,r.top},b{r.right,r.bottom};ScreenToClient(w,&a);ScreenToClient(w,&b);q(a.x>=0&&a.y>=0&&b.x<=client.right&&b.y<=client.bottom,"actual control fits modal");}
  q(!IsWindowEnabled(t.owner),"owner disabled by real modal");
  HWND first=GetNextDlgTabItem(w,nullptr,FALSE),next=first;std::set<HWND> tab;
  while(next&&tab.insert(next).second&&tab.size()<4)next=GetNextDlgTabItem(w,next,FALSE);
  q(tab.size()==2&&tab.contains(edit)&&tab.contains(close)&&next==first,"native two-control tab cycle");
  t.displayed=textAt(edit);
  q(t.displayed==t.expected,"complete visible report independently reconstructed");
  SendMessageW(edit,EM_SETSEL,0,-1);DWORD begin=0,end=0;SendMessageW(edit,EM_GETSEL,reinterpret_cast<WPARAM>(&begin),reinterpret_cast<LPARAM>(&end));
  q(begin==0&&end==DWORD(GetWindowTextLengthA(edit)),"actual full report selectable");
  q(saveState(*t.app)==t.before,"open report and selection leave actual canonical state unchanged");
 }catch(const std::exception& e){t.error=e.what();}
 if(t.byClose)PostMessageW(w,WM_CLOSE,0,0);else PostMessageW(w,WM_COMMAND,IDOK,0);
 return TRUE;
}
VOID CALLBACK tick(HWND,UINT,UINT_PTR,DWORD){EnumThreadWindows(GetCurrentThreadId(),visit,0);}
Oracle inspect(HWND w,App& a,bool viaKey,bool frameClose){
 const auto oracle=auditExpected(a.session);
 Trial t;t.owner=w;t.app=&a;t.expected=oracle.report;t.before=saveState(a);t.byClose=frameClose;
 live=&t;auto timer=SetTimer(nullptr,0,20,tick);q(timer!=0,"own modal timer");
 if(viaKey)SendMessageW(w,WM_KEYDOWN,'E',0);
 else {RECT r{};GetClientRect(w,&r);auto l=layout(a,width(r),height(r));auto b=std::find_if(l.btn.begin(),l.btn.end(),[](auto x){return x.action==Action::PictureEdges;});
  q(b!=l.btn.end()&&b->box.right<=r.right&&b->box.bottom<=r.bottom,"actual Edges button fits");
  SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM((b->box.left+b->box.right)/2,(b->box.top+b->box.bottom)/2));
 }
 KillTimer(nullptr,timer);live=nullptr;
 if(!t.error.empty())throw std::runtime_error(t.error);
 q(t.visited&&IsWindowEnabled(w),"actual modal entered and owner restored");
 q(!a.running&&saveState(a)==t.before,"close pauses app without canonical mutation");
 return oracle;
}
void reopen(App& a){const auto before=saveState(a);std::istringstream in(before);bool legacy=true;a.session=Session::load(in,legacy);q(!legacy&&saveState(a)==before,"exact ordinary reopen");}
}
int main()try{
 HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS),own=GetThreadDesktop(GetCurrentThreadId());
 auto name=[](HDESK d){wchar_t s[256]{};DWORD n=0;if(d)GetUserObjectInformationW(d,UOI_NAME,s,sizeof s,&n);return std::wstring(s);};auto in=name(input),on=name(own);if(input)CloseDesktop(input);
 q(!in.empty()&&!on.empty()&&in!=on,"isolated non-input desktop required");
 SetProcessDPIAware();App a;WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SiftEdgeOwnQA";q(RegisterClassW(&wc)!=0,"register own app");
 HWND w=CreateWindowW(wc.lpszClassName,L"SIFTWORKS private edge QA",WS_OVERLAPPEDWINDOW,0,0,1160,775,nullptr,nullptr,wc.hInstance,&a);
 q(w!=nullptr,"own app window");a.session.sample(Sample::Coating);q(a.session.select(Mode::ALD),"select existing fictional surface transaction");
 const int wide=a.session.lab().reference().width;q(wide>12&&a.session.setRegions({{0,4},{6,wide-2}}),"store nonadjacent windows");
 auto start=inspect(w,a,false,false);q(start.changed==0,"fresh state no committed change");
 for(int i=0;i<3;++i){SendMessageW(w,WM_KEYDOWN,'N',0);q(a.session.pendingSurface()!=nullptr,"real Step stages provisional state");
  auto pending=inspect(w,a,(i%2)==0,(i%2)==0);q(pending.changed==0,"pending excluded from committed rectangles");
  if(i==1){reopen(a);auto again=inspect(w,a,true,false);q(again.report==pending.report,"pending modal exact after reopen");}
 }
 SendMessageW(w,WM_KEYDOWN,'N',0);
 q(!a.session.pendingSurface()&&a.session.lab().history().size()==1,"real fourth Step commits");
 auto committed=inspect(w,a,false,true);q(committed.changed>0&&committed.report!=start.report,"modal and rectangles show committed change");reopen(a);
 q(inspect(w,a,true,false).report==committed.report,"committed report exact after reopen");
 SendMessageW(w,WM_KEYDOWN,'R',0);q(a.session.regions().empty(),"real reset clears windows");
 auto reset=inspect(w,a,true,true);q(reset.changed==0&&reset.report.find("No stored windows")!=std::string::npos,"reset reports whole picture without changing windows");
 DestroyWindow(w);
 std::ofstream receipt("win32-edge-modal-qa.txt");receipt<<"PASS "<<checks<<" actual native modal / canonical checks; independent report for gapped windows; committed changed cells "<<committed.changed<<"; actual E and Edges button, selection, close, pending reopen, committed reopen, reset. Fictional colour pictures only.\n";
 return receipt?0:2;
}catch(const std::exception& e){std::ofstream receipt("win32-edge-modal-qa-failure.txt");receipt<<"FAIL "<<checks<<": "<<e.what()<<"\n";return 1;}
