// SPDX-License-Identifier: GPL-3.0-only
// Standalone platform QA, not a user input or external-window automation tool.
// Compile the real app implementation into this isolated fixture. No production changes.
#include "../app/windows.cpp"
#include <iostream>
#include <set>
#include <functional>
namespace {
unsigned checks=0;
void require(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::string state(const App& a){std::ostringstream out;a.session.save(out);return out.str();}
void ownClick(HWND w,int x,int y){SendMessageW(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));SendMessageW(w,WM_LBUTTONUP,0,MAKELPARAM(x,y));}
void ownAction(HWND w,App& a,Action action){RECT r{};GetClientRect(w,&r);auto l=layout(a,width(r),height(r));auto b=std::find_if(l.btn.begin(),l.btn.end(),[&](auto x){return x.action==action;});require(b!=l.btn.end(),"action in actual layout");ownClick(w,(b->box.left+b->box.right)/2,(b->box.top+b->box.bottom)/2);}
struct ModalCase { unsigned phase=0;bool cancel=false,gallery=true,invalid=false,fit=false,tab=false,warning=false,replace=false,failed=false; HWND owner=nullptr; };
ModalCase* current=nullptr;
// Timer only examines dialog windows owned by this exact QA thread and fixture.
BOOL CALLBACK modalWindow(HWND d,LPARAM){
    if(!current||!IsWindowVisible(d)||GetWindow(d,GW_OWNER)!=current->owner)return TRUE;
    char title[96]{};GetWindowTextA(d,title,int(sizeof title));
    const std::string name=title;
    if(name=="Replace virtual trial"&&current->replace){current->replace=false;PostMessageW(d,WM_COMMAND,IDCANCEL,0);return TRUE;}
    if(name!=(current->gallery?"Author virtual layer gallery":"Author two-stage virtual sequence"))return TRUE;
    if(current->phase==1)return TRUE;
    auto& q=*current;RECT client{};GetClientRect(d,&client);
    q.fit=true;std::set<HWND> tab;
    for(int id:{110,111,120,121,122,123,124,125,IDOK,IDCANCEL}){
        HWND h=GetDlgItem(d,id);RECT r{};if(!h||!GetWindowRect(h,&r)){q.fit=false;continue;}
        POINT a{r.left,r.top},b{r.right,r.bottom};ScreenToClient(d,&a);ScreenToClient(d,&b);
        if(id==110||id==111){if(!q.gallery){ // dropdown list may extend below the parent when open; the closed item must fit.
            COMBOBOXINFO i{sizeof(COMBOBOXINFO)};if(!GetComboBoxInfo(h,&i)){q.fit=false;continue;}b.y=a.y+i.rcItem.bottom+4;}}
        q.fit&=a.x>=0&&a.y>=0&&b.x<=client.right&&b.y<=client.bottom&&b.x>a.x&&b.y>a.y;
    }
    HWND first=GetNextDlgTabItem(d,nullptr,FALSE),next=first;
    while(next&&tab.insert(next).second&&tab.size()<=11)next=GetNextDlgTabItem(d,next,FALSE);
    q.tab=tab.size()==10&&next==first; // real standard Windows dialog tab ordering
    if(q.cancel){SetWindowTextA(GetDlgItem(d,120),"9");PostMessageW(d,WM_COMMAND,IDCANCEL,0);q.phase=1;return TRUE;}
    const char* numbers[6]={q.gallery?"9":"41",q.gallery?"2":"9",q.gallery?"5":"12",q.gallery?"3":"63",q.gallery?"5":"17",q.gallery?"2":"13"};
    for(int i=0;i<6;++i)SetWindowTextA(GetDlgItem(d,120+i),numbers[i]);
    if(q.gallery){SendMessageW(GetDlgItem(d,110),BM_SETCHECK,BST_CHECKED,0);SendMessageW(GetDlgItem(d,111),BM_SETCHECK,BST_UNCHECKED,0);}
    else {SendMessageW(GetDlgItem(d,110),CB_SETCURSEL,0,0);SendMessageW(GetDlgItem(d,111),CB_SETCURSEL,0,0);}
    PostMessageW(d,WM_COMMAND,IDOK,0);q.phase=1;return TRUE;
}
VOID CALLBACK modalTick(HWND,UINT,UINT_PTR,DWORD){EnumThreadWindows(GetCurrentThreadId(),modalWindow,0);}
void modalArm(HWND owner,ModalCase& c,const std::function<void()>& task){
    c.owner=owner;current=&c;auto timer=SetTimer(nullptr,0,20,modalTick);require(timer!=0,"fixture modal timer");
    task();KillTimer(nullptr,timer);current=nullptr;
    require(c.phase==1&&c.fit&&c.tab,"native modal controls and ten-item tab order fit");
}
bool saveFrame(const App& a,const char* path,int w,int h){
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    HDC dc=CreateCompatibleDC(nullptr);void* bits=nullptr;auto bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);if(!dc||!bmp||!bits)return false;
    auto old=SelectObject(dc,bmp);render(dc,a,w,h);GdiFlush();BITMAPFILEHEADER head{};head.bfType=0x4d42;head.bfOffBits=sizeof(head)+sizeof(BITMAPINFOHEADER);head.bfSize=head.bfOffBits+w*h*4;
    std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(&head),sizeof(head));f.write(reinterpret_cast<const char*>(&bi.bmiHeader),sizeof(BITMAPINFOHEADER));f.write(reinterpret_cast<const char*>(bits),w*h*4);f.close();SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);return bool(f);
}
}
int main()try{
    // Requires an isolated non-interactive Windows desktop. Refuse an input desktop.
    HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);HDESK own=GetThreadDesktop(GetCurrentThreadId());
    auto deskName=[](HDESK d){wchar_t n[256]{};DWORD needed=0;if(d)GetUserObjectInformationW(d,UOI_NAME,n,sizeof(n),&needed);return std::wstring(n);};
    auto inputName=deskName(input),ownName=deskName(own);if(input)CloseDesktop(input);
    require(!ownName.empty()&&!inputName.empty()&&ownName!=inputName,"isolated non-input desktop required");
    SetProcessDPIAware();App a;WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"SiftworksQAOwnFixture";
    require(RegisterClassW(&wc)!=0,"register own fixture");
    HWND w=CreateWindowW(wc.lpszClassName,L"SIFTWORKS private QA",WS_OVERLAPPEDWINDOW,0,0,1160,775,nullptr,nullptr,wc.hInstance,&a);
    require(w!=nullptr,"minimum native window");RECT client{};GetClientRect(w,&client);MINMAXINFO mm{};SendMessageW(w,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&mm));
    require(mm.ptMinTrackSize.x==1160&&mm.ptMinTrackSize.y==775,"real minimum size handler");
    const int ww=width(client),hh=height(client);std::ofstream evidence("win32-modal-picture-qa.txt");
    evidence<<"DPI "<<GetDpiForWindow(w)<<" minimum-client "<<ww<<"x"<<hh<<"\n";
    const auto before=state(a);ModalCase cancel;cancel.cancel=true;
    modalArm(w,cancel,[&]{ownAction(w,a,Action::Gallery);});require(state(a)==before,"real modal cancel leaves canonical state");
    ModalCase accept;modalArm(w,accept,[&]{ownAction(w,a,Action::Gallery);});
    require(state(a)!=before&&a.session.lab().tick()==0&&a.session.regions().size()==3,"actual edited gallery applied via modal");
    a.apply(Action::Step);const auto worked=state(a);ModalCase rejectReplace;rejectReplace.replace=true;
    modalArm(w,rejectReplace,[&]{ownAction(w,a,Action::Gallery);});require(!rejectReplace.replace&&state(a)==worked,"worked specimen replacement confirmation cancellation retained");
    AuthoringDialog plan;plan.plan={{Mode::ReferenceEtch,70,40,8},{Mode::ReferenceDeposit,70,50,8}};ModalCase seq;seq.gallery=false;
    modalArm(w,seq,[&]{require(editAuthoring(w,plan),"actual sequence modal accepted");});
    require(plan.plan.preparation.source==41&&plan.plan.preparation.goal==9&&plan.plan.coating.source==63&&plan.plan.coating.goal==17,"independent modal parsed edits");
    AuthoringDialog retained=plan;ModalCase seqCancel;seqCancel.gallery=false;seqCancel.cancel=true;
    modalArm(w,seqCancel,[&]{require(!editAuthoring(w,retained),"actual sequence modal cancelled");});require(retained.plan.preparation.source==41,"cancel never alters parsed plan");
    a.apply(Action::Reset);a.apply(Action::Film);a.apply(Action::Step);const auto film=state(a);
    ownAction(w,a,Action::FilmPatches);auto* v=a.filmPatches.view(a.session);require(v&&!v->patches.empty(),"actual committed film picture visible");
    auto first=std::find_if(v->labels.begin(),v->labels.end(),[](auto i){return i!=0;});auto i=std::size_t(first-v->labels.begin());auto expected=*first;
    auto l=layout(a,ww,hh);auto pixel=[&](int col,int row){return POINT{l.currentImage.left+(2*col+1)*width(l.currentImage)/(2*v->width),l.currentImage.top+(2*row+1)*height(l.currentImage)/(2*v->height)};};
    auto hit=pixel(int(i%v->width),int(i/v->width));ownClick(w,hit.x,hit.y);require(a.filmPatches.selected(*v)&&a.filmPatches.selected(*v)->id==expected,"real minimum window pixel select maps to committed patch");
    require(state(a)==film,"actual overlay and hit are read-only");require(saveFrame(a,"minimum-picture-selected.bmp",ww,hh),"render selected picture");
    auto blank=std::find(v->labels.begin(),v->labels.end(),0);require(blank!=v->labels.end(),"blank coordinate exists");i=std::size_t(blank-v->labels.begin());auto miss=pixel(int(i%v->width),int(i/v->width));ownClick(w,miss.x,miss.y);require(!a.filmPatches.selected(*v)&&state(a)==film,"blank real pixel clears selection only");
    ownClick(w,hit.x,hit.y);std::istringstream in(film);bool legacy=false;a.session=Session::load(in,legacy);v=a.filmPatches.view(a.session);require(!legacy&&!a.filmPatches.selected(*v)&&state(a)==film,"same-tick canonical reload invalidates native selection");
    a.apply(Action::Reset);a.apply(Action::Coating);a.apply(Action::ALD);const auto chamber=state(a);l=layout(a,ww,hh);require(l.viewport.scrollable()&&l.chamberDown.bottom<=hh&&l.chamberUp.bottom<=hh,"advanced chamber scroll controls fit at real minimum");
    require(saveFrame(a,"minimum-chamber-top.bmp",ww,hh),"render chamber top");
    for(int n=0;n<20;++n)ownClick(w,l.chamberDown.left+2,l.chamberDown.top+2);
    l=layout(a,ww,hh);require(l.viewport.offset==l.viewport.maxOffset&&l.chamberContent.bottom==l.chamberClip.bottom,"real scroll reaches lower content without clipping");
    require(state(a)==chamber&&saveFrame(a,"minimum-chamber-bottom.bmp",ww,hh),"scroll read-only and rendered");
    evidence<<"PASS "<<checks<<" checks; gallery cancel/apply/worked refusal, sequence actual modal accept/cancel, real ten-control tab cycle, native minimum window film hit/reload, chamber bottom offset "<<l.viewport.offset<<". No manual foreground, alternate DPI or physical equipment.\n";
    DestroyWindow(w);return evidence?0:2;
}catch(const std::exception& e){std::ofstream out("win32-modal-picture-failure.txt");out<<checks<<": "<<e.what()<<"\n";return 1;}