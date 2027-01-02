// SPDX-License-Identifier: GPL-3.0-only
// Isolated own-app native modal QA for fictional colour-drawing only.
#include "../app/windows.cpp"
#include "../examples/picture_edit_observation.hpp"
#include <iostream>
#include <set>
namespace {
unsigned checks=0;
void q(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string bytes(const App& a){return pictureSnapshot(a.session);}
std::string txt(HWND h){char b[512]{};GetWindowTextA(h,b,sizeof b);return b;}
bool enabled(HWND d,int id){return IsWindowEnabled(GetDlgItem(d,id))!=0;}
void cmd(HWND d,int id){SendMessageW(d,WM_COMMAND,id,0);}
struct Trial {HWND owner{},dialog{};App* app{};std::string before,err;int phase=0;bool cancel=false;int x=0,y=0,orig=0,one=0,two=0;std::vector<Material> expected;};
Trial* live=nullptr;
void setStroke(HWND d,int x,int y,int colour,int width=1){
 const std::string s[]={"rect",std::to_string(x),std::to_string(y),std::to_string(width),"1",std::to_string(colour),"any","single"};
 for(int i=0;i<8;i++)SetWindowTextA(GetDlgItem(d,300+i),s[i].c_str());
 cmd(d,330);
}
void checkDraft(HWND d,Trial& t,int strokes,int redo,int current,int changes,int overwritten,int restored){
 auto* p=reinterpret_cast<PictureDialog*>(GetWindowLongPtrW(d,DWLP_USER));
 q(p&&p->preview.has_value(),"real modal has preview");
 q(int(p->draft.strokes().size())==strokes&&int(p->draft.redoCount())==redo,"real undo/redo sizes");
 q(enabled(d,331)==(strokes>0)&&enabled(d,332)==(redo>0),"real control enable state");
 q(int(p->preview->picture.at(t.x,t.y))==current,"actual draft pixel");
 q(int(p->preview->changedCoordinates)==changes,"actual preview net changes");
 auto obs=examples::observePictureEdits(p->draft.source(),p->draft.strokes());
 q(obs&&obs->picture==p->preview->picture&&int(obs->overwritten)==overwritten&&int(obs->restored)==restored,"independent observer agrees with actual modal prefix");
 q(bytes(*t.app)==t.before,"canonical session unchanged while draft open");
 q(txt(p->status)==std::to_string(strokes)+" strokes / "+std::to_string(changes)+" changed / "+std::to_string(redo)+" redo (draft only)","visible status exact");
}
BOOL CALLBACK inspect(HWND d,LPARAM){
 if(!live||!IsWindowVisible(d))return TRUE;
 Trial& t=*live;const auto name=txt(d);
 try{
  if(name=="Confirm fresh fictional drawing"&&GetWindow(d,GW_OWNER)==t.dialog){
    q(bytes(*t.app)==t.before,"live session unchanged until confirmation");
    if(t.phase==1){t.phase=2;PostMessageW(d,WM_COMMAND,IDCANCEL,0);}
    else if(t.phase==3){t.phase=4;PostMessageW(d,WM_COMMAND,IDOK,0);}
    return TRUE;
  }
  if(name!="Fresh fictional colour picture"||GetWindow(d,GW_OWNER)!=t.owner)return TRUE;
  if(t.phase==2){t.phase=3;checkDraft(d,t,2,0,t.two,1,1,0);PostMessageW(d,WM_COMMAND,IDOK,0);return TRUE;}
  if(t.phase!=0)return TRUE;
  t.dialog=d;
  RECT r{};GetClientRect(d,&r);std::set<HWND> ids;
  for(int id:{300,301,302,303,304,305,306,307,330,331,332,IDOK,IDCANCEL}){
    HWND h=GetDlgItem(d,id);RECT cr{};q(h&&GetWindowRect(h,&cr),"real modal control exists");
    POINT a{cr.left,cr.top},b{cr.right,cr.bottom};ScreenToClient(d,&a);ScreenToClient(d,&b);
    q(a.x>=0&&a.y>=0&&b.x<=r.right&&b.y<=r.bottom&&b.x>a.x&&b.y>a.y,"control fits actual modal client");ids.insert(h);
  }
  checkDraft(d,t,0,0,t.orig,0,0,0);
  setStroke(d,t.x,t.y,t.one);checkDraft(d,t,1,0,t.one,1,0,0);
  setStroke(d,t.x,t.y,t.two);checkDraft(d,t,2,0,t.two,1,1,0);
  cmd(d,331);checkDraft(d,t,1,1,t.one,1,0,0);
  setStroke(d,t.x,t.y,t.two,0);
  auto* p=reinterpret_cast<PictureDialog*>(GetWindowLongPtrW(d,DWLP_USER));
  q(txt(p->status)=="Invalid stroke; existing draft retained.","visible invalid-stroke refusal");
  q(p->draft.strokes().size()==1&&p->draft.redoCount()==1&&enabled(d,332),"invalid addition preserves redo");
  cmd(d,332);checkDraft(d,t,2,0,t.two,1,1,0);
  cmd(d,331);checkDraft(d,t,1,1,t.one,1,0,0);
  setStroke(d,t.x,t.y,t.orig);checkDraft(d,t,2,0,t.orig,0,1,1);
  cmd(d,IDOK);q(txt(p->status)=="No net edits to accept.","restored picture refuses empty net acceptance");
  cmd(d,331);checkDraft(d,t,1,1,t.one,1,0,0);
  setStroke(d,t.x,t.y,t.two);checkDraft(d,t,2,0,t.two,1,1,0);
  t.expected=p->preview->picture.cells;
  if(t.cancel){t.phase=5;PostMessageW(d,WM_COMMAND,IDCANCEL,0);}
  else {t.phase=1;PostMessageW(d,WM_COMMAND,IDOK,0);}
 }catch(const std::exception& e){t.err=e.what();t.phase=99;PostMessageW(d,WM_COMMAND,IDCANCEL,0);if(t.dialog&&t.dialog!=d)PostMessageW(t.dialog,WM_COMMAND,IDCANCEL,0);}
 return TRUE;
}
VOID CALLBACK tick(HWND,UINT,UINT_PTR,DWORD){EnumThreadWindows(GetCurrentThreadId(),inspect,0);}
Trial run(HWND w,App& a,bool cancel){
 Trial t;t.owner=w;t.app=&a;t.before=bytes(a);t.cancel=cancel;
 const auto& s=a.session.lab().reference();t.x=s.width/2;t.y=s.height/2;t.orig=int(s.at(t.x,t.y));t.one=(t.orig+1)%int(material_count);t.two=(t.orig+2)%int(material_count);
 RECT r{};GetClientRect(w,&r);auto l=layout(a,width(r),height(r));
 const auto b=std::find_if(l.btn.begin(),l.btn.end(),[](auto x){return x.action==Action::FreshPicture;});
 q(b!=l.btn.end()&&b->box.right<=r.right&&b->box.bottom<=r.bottom,"actual Fresh Picture control fits");
 live=&t;const auto timer=SetTimer(nullptr,0,25,tick);q(timer!=0,"timer");
 SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM((b->box.left+b->box.right)/2,(b->box.top+b->box.bottom)/2));
 KillTimer(nullptr,timer);live=nullptr;
 if(!t.err.empty())throw std::runtime_error(t.err);
 q(t.phase==(cancel?5:4),"complete actual modal workflow");return t;
}
}
int main() try{
 HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS),own=GetThreadDesktop(GetCurrentThreadId());
 auto name=[](HDESK d){wchar_t n[256]{};DWORD need=0;if(d)GetUserObjectInformationW(d,UOI_NAME,n,sizeof n,&need);return std::wstring(n);};
 const auto in=name(input),on=name(own);if(input)CloseDesktop(input);q(!in.empty()&&!on.empty()&&in!=on,"isolated non-input desktop required");
 SetProcessDPIAware();App a;WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SiftPictureUndoOwnQA";q(RegisterClassW(&wc)!=0,"register");
 HWND w=CreateWindowW(wc.lpszClassName,L"SIFTWORKS private drawing QA",WS_OVERLAPPEDWINDOW,0,0,1160,775,nullptr,nullptr,wc.hInstance,&a);
 q(w!=nullptr,"own app window");auto c=run(w,a,true);q(bytes(a)==c.before,"cancel exact original state");
 auto p=run(w,a,false);q(a.session.lab().reference().cells==p.expected,"confirmed actual reference matches shown draft");
 q(bytes(a)!=p.before&&a.session.lab().tick()==0,"accepted fresh toy state, not processed history");
 std::istringstream is(bytes(a));bool legacy=false;auto loaded=Session::load(is,legacy);q(!legacy,"ordinary canonical load");
 q(bytes(a)==pictureSnapshot(loaded),"save/reopen exact canonical bytes");
 const auto dpi=GetDpiForWindow(w);DestroyWindow(w);std::ofstream receipt("win32-fresh-picture-undo-qa.txt");receipt<<"Fresh picture actual modal native QA: "<<checks<<" passed; original="<<p.orig<<" overwritten="<<p.two<<"; DPI="<<dpi<<"; isolated non-input desktop\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL at "<<checks<<": "<<e.what()<<"\n";return 1;}

