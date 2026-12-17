#include "api.h"
#include "panel.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <objidl.h>
#include <gdiplus.h>
#include <memory>
namespace pw {
namespace gd=Gdiplus;
static gd::Color rgb(int c,int a=255){
 return gd::Color(BYTE(a),BYTE(c>>16),BYTE(c>>8),BYTE(c));
}
static std::wstring wide(const std::string&s){
 int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);
 std::wstring w(n,0);if(n)MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),w.data(),n);
 return w;
}
struct Canvas{
 gd::Graphics& g;
 gd::Image* img;
 void text(float x,float y,float w,const std::string&s,float size,int c,int align,bool bold){
  auto u=wide(s);
  gd::SolidBrush b(rgb(c));
  gd::Font font(L"Segoe UI",size,bold?gd::FontStyleBold:gd::FontStyleRegular,gd::UnitPixel);
  gd::StringFormat f;
  f.SetAlignment(gd::StringAlignment(align));f.SetLineAlignment(gd::StringAlignmentCenter);
  f.SetFormatFlags(gd::StringFormatFlagsNoWrap);
  g.DrawString(u.c_str(),int(u.size()),&font,gd::RectF(x-2,y-size-2,w+4,size*2+4),&f,&b);
 }
 void rect(float x,float y,float w,float h,float r,int c,int border){
  float d=std::min({r*2,w,h});gd::GraphicsPath path;
  if(d<=0)path.AddRectangle(gd::RectF(x,y,w,h));
  else{
   path.AddArc(x,y,d,d,180,90);path.AddArc(x+w-d,y,d,d,270,90);
   path.AddArc(x+w-d,y+h-d,d,d,0,90);path.AddArc(x,y+h-d,d,d,90,90);path.CloseFigure();
  }
  if(c>=0){gd::SolidBrush b(rgb(c));g.FillPath(&b,&path);}
  if(border>=0){gd::Pen p(rgb(border));g.DrawPath(&p,&path);}
 }
 void line(float x,float y,float a,float b,int c,float w){
  gd::Pen p(rgb(c),w);p.SetLineCap(gd::LineCapRound,gd::LineCapRound,gd::DashCapRound);g.DrawLine(&p,x,y,a,b);
 }
 void arc(float x,float y,float r,float a,float angle,int c,float w){
  gd::Pen p(rgb(c),w);p.SetLineCap(gd::LineCapRound,gd::LineCapRound,gd::DashCapRound);g.DrawArc(&p,x-r,y-r,2*r,2*r,a,angle);
 }
 void circle(float x,float y,float r,int c,int border=-1){
  if(c>=0){gd::SolidBrush b(rgb(c));g.FillEllipse(&b,x-r,y-r,r*2,r*2);}
  if(border>=0){gd::Pen p(rgb(border));g.DrawEllipse(&p,x-r,y-r,r*2,r*2);}
 }
 void disk(float x,float y,float r,int a,int b){
  gd::LinearGradientBrush brush(gd::PointF(x,y-r-1),gd::PointF(x,y+r+1),rgb(a),rgb(b));
  g.FillEllipse(&brush,x-r,y-r,2*r,2*r);
 }
 void gradient(float x,float y,float w,float h,int a,int b){
  gd::LinearGradientBrush brush(gd::PointF(x,y-1),gd::PointF(x,y+h+1),rgb(a),rgb(b));g.FillRectangle(&brush,x,y,w,h);
 }
 void fade(float x,float y,float w,float h,int c,bool rev){
  gd::LinearGradientBrush brush(gd::PointF(x-1,y),gd::PointF(x+w+1,y),rgb(c,rev?0:255),rgb(c,rev?255:0));
  g.FillRectangle(&brush,x,y,w,h);
 }
 void art(int x,int y,int z){if(img)g.DrawImage(img,x,y,z,z);}
};
class View final:public IPlugView,public IPlugViewContentScaleSupport{
 Interface& api;Model&m;Panel panel;
 std::atomic<uint32> refs{1};
 IPlugFrame* frame=nullptr;
 HWND win=nullptr;WNDPROC old=nullptr;
 int width=W,height=H;float scale=1;
 ULONG_PTR token=0;IStream* stream=nullptr;
 std::unique_ptr<gd::Image> image;
 std::unique_ptr<gd::Bitmap> background;
 int start=0;float anchor=0,slider=-1;
 uint64_t stamp=0;
 void readArt(){
  static int tag;
  HMODULE mod=nullptr;
  GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&tag),&mod);
  HRSRC res=FindResourceW(mod,MAKEINTRESOURCEW(101),RT_RCDATA);
  if(!res)return;
  auto bytes=SizeofResource(mod,res);auto data=LockResource(LoadResource(mod,res));if(!data||!bytes)return;
  HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,bytes);if(!mem)return;
  auto dst=GlobalLock(mem);if(!dst){GlobalFree(mem);return;}
  memcpy(dst,data,bytes);GlobalUnlock(mem);
  if(FAILED(CreateStreamOnHGlobal(mem,TRUE,&stream))){GlobalFree(mem);return;}
  image.reset(gd::Image::FromStream(stream));
 }
 void refresh(){if(win)InvalidateRect(win,nullptr,FALSE);}
 void tick(){
  float v=std::min(1.f,m.peak.load()*2.5f/32768.f);
  panel.meter=std::max(v,panel.meter-.075f);
  uint64_t h=m.revision.load();
  for(int i=0;i<Count;i++)h=h*131+m.get(i);
  for(auto& k:m.keys)h=h*131+k.load();
  h=h*131+m.active.load();h=h*131+int(ceilf(panel.meter*14));
  if(stamp!=h){stamp=h;refresh();}
 }
 void paint(){
  PAINTSTRUCT ps{};HDC dc=BeginPaint(win,&ps);
  auto configure=[&](gd::Graphics& g){
   g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
   g.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
   g.SetInterpolationMode(gd::InterpolationModeHighQualityBicubic);
   g.ScaleTransform(width/float(W),height/float(H));
  };
  if(!background){
   background.reset(new gd::Bitmap(width,height,PixelFormat32bppPARGB));
   gd::Graphics g(background.get());configure(g);
   Canvas c{g,image.get()};panel.backdrop(c);
  }
  gd::Bitmap buffer(width,height,PixelFormat32bppPARGB);
  {
   gd::Graphics g(&buffer);g.DrawImage(background.get(),0,0,width,height);configure(g);
   Canvas c{g,image.get()};panel.paint(c);
  }
  {gd::Graphics target(dc);target.DrawImage(&buffer,0,0,width,height);}
  EndPaint(win,&ps);
 }
 void choose(int i){
  i=(i+m.size())%m.size();m.load(m.item(i),i);api.notify();refresh();
 }
 void menu(){
  auto top=CreatePopupMenu();if(!top)return;
  HMENU child=nullptr;std::string section;
  for(int i=0;i<m.size();i++){
   auto s=group(i);
   if(i==0||section!=s){
    section=s;child=CreatePopupMenu();
    AppendMenuW(top,MF_POPUP,reinterpret_cast<UINT_PTR>(child),wide(s).c_str());
   }
   auto label=wide(digits(i+1)+"   "+nameOf(m.item(i)));
   for(size_t p=0;(p=label.find(L'&',p))!=std::wstring::npos;p+=2)label.insert(p,1,L'&');
   AppendMenuW(child,MF_STRING|(m.index==i?MF_CHECKED:0),i+1,label.c_str());
  }
  POINT pt{int(75.f*width/W),int(159.f*height/H)};ClientToScreen(win,&pt);
  int id=TrackPopupMenu(top,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,win,nullptr);DestroyMenu(top);
  if(id>0&&id<=m.size())choose(id-1);
 }
 void file(bool save){
  wchar_t path[4096]={};
  if(save)wcscpy(path,L"Phasenwerk3.syx");
  OPENFILENAMEW f{};f.lStructSize=sizeof f;f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=4096;
  f.lpstrFilter=L"DX7 SysEx (*.syx)\0*.syx\0\0";f.lpstrDefExt=L"syx";
  f.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
  if(!(save?GetSaveFileNameW(&f):GetOpenFileNameW(&f)))return;
  uint8_t bytes[fm::bankBytes+1];bool ok=false;
  if(save){
   size_t n=0;if(!m.exportData(bytes,n))return;
   HANDLE h=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
   if(h!=INVALID_HANDLE_VALUE){DWORD written=0;ok=WriteFile(h,bytes,DWORD(n),&written,nullptr)&&written==n;CloseHandle(h);}
  }else{
   HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
   if(h!=INVALID_HANDLE_VALUE){
    DWORD n=0;ok=ReadFile(h,bytes,sizeof bytes,&n,nullptr)&&m.importData(bytes,n);CloseHandle(h);
    if(ok)api.notify();
   }
  }
  if(!ok)MessageBoxW(win,save?L"Datei konnte nicht geschrieben werden.":L"Bitte eine gültige DX7-SysEx-Datei mit 1 oder 32 Klängen wählen.",L"Phasenwerk³",MB_OK|MB_ICONWARNING);
  refresh();
 }
 void set(int id,int value){api.begin(id);api.change(id,value);api.end(id);refresh();}
 void up(){
  int id=panel.drag;panel.drag=-1;
  if(id>=Key)m.audition=-1;
  if(id>=0&&id<Count)api.end(id);
  if(win&&GetCapture()==win)ReleaseCapture();
  refresh();
 }
 void move(float x,float y){
  int id=panel.drag,h=panel.hit(x,y);
  if(panel.over!=h){panel.over=h;refresh();}
  if(id<0)return;
  if(id>=Key){int key=h>=Key?h-Key:-1;if(m.audition!=key){m.audition=key;refresh();}return;}
  if(id>=Count)return;
  float v=slider>=0?(x-slider)*maximum(id)/143.f:start+(anchor-y)*maximum(id)/((GetKeyState(VK_SHIFT)&0x8000)?900.f:150.f);
  int value=std::clamp(int(std::lround(v)),0,maximum(id));
  if(value!=m.get(id)){api.change(id,value);refresh();}
 }
 void down(float x,float y,bool reset){
  int id=panel.hit(x,y);if(id<0)return;
  if(id>=Key){panel.drag=id;SetCapture(win);m.audition=id-Key;}
  else if(id>=SelOp)panel.which=id-SelOp;
  else if(id>=Page)panel.page=id-Page;
  else if(id<Count){
   if(reset){
    static const Model defaults;
    set(id,id<OpBase?defaults.get(id):voiceGet(m.selected,id));return;
   }
   if(maximum(id)==1){set(id,1-m.get(id));return;}
   slider=-1;
   if(panel.page==0&&y>=416&&y<490)for(auto &h:panel.hits)if(h.id==id)slider=h.x+4;
   start=m.get(id);anchor=y;panel.drag=id;
   api.begin(id);SetCapture(win);move(x,y);
  }else switch(id){
   case Prev:choose(m.index-1);break;
   case Next:choose(m.index+1);break;
   case Browse:menu();break;
   case Import:case Export:file(id==Export);break;
   case Stop:m.audition=-1;set(Hold,0);++m.panic;break;
   case OctDn:case OctUp:panel.octave=std::clamp(panel.octave+(id==OctUp?1:-1),0,5);break;
  }
  refresh();
 }
 bool wheel(float d){
  if(!win||!d||panel.drag>=0)return false;
  POINT pt{};GetCursorPos(&pt);ScreenToClient(win,&pt);
  int i=panel.hit(pt.x*float(W)/width,pt.y*float(H)/height);if(i<0||i>=Count)return false;
  set(i,m.get(i)+(d>0?1:-1));return true;
 }
 LRESULT dispatch(UINT msg,WPARAM wp,LPARAM lp){
  float x=GET_X_LPARAM(lp)*float(W)/width,y=GET_Y_LPARAM(lp)*float(H)/height;
  switch(msg){
   case WM_PAINT:paint();return 0;
   case WM_ERASEBKGND:return 1;
   case WM_TIMER:tick();return 0;
   case WM_MOUSEMOVE:{
    TRACKMOUSEEVENT t{sizeof t,TME_LEAVE,win,0};TrackMouseEvent(&t);
    move(x,y);return 0;
   }
   case WM_MOUSELEAVE:panel.over=-1;refresh();return 0;
   case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:down(x,y,msg==WM_LBUTTONDBLCLK);return 0;
   case WM_MOUSEWHEEL:if(wheel(GET_WHEEL_DELTA_WPARAM(wp)))return 0;break;
   case WM_CANCELMODE:case WM_CAPTURECHANGED:case WM_LBUTTONUP:up();return 0;
   case WM_NCDESTROY:{
    HWND child=win;win=nullptr;up();SetWindowLongPtrW(child,GWLP_USERDATA,0);
    return CallWindowProcW(old,child,msg,wp,lp);
   }
  }
  return CallWindowProcW(old,win,msg,wp,lp);
 }
 static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
  auto *v=reinterpret_cast<View*>(GetWindowLongPtrW(h,GWLP_USERDATA));
  if(!v)return DefWindowProcW(h,msg,wp,lp);
  v->addRef();auto ret=v->dispatch(msg,wp,lp);v->release();return ret;
 }
public:
 explicit View(Interface&i):api(i),m(i.m),panel(m){api.retain();}
 ~View(){removed();setFrame(nullptr);api.drop();}
 uint32 PLUGIN_API addRef()override{return ++refs;}
 uint32 PLUGIN_API release()override{uint32 n=--refs;if(!n)delete this;return n;}
 tresult PLUGIN_API queryInterface(const TUID id,void**out)override{
  if(!out)return kInvalidArgument;*out=nullptr;
  if(same(id,IPlugView_iid)||same(id,FUnknown_iid))*out=static_cast<IPlugView*>(this);
  else if(same(id,IPlugViewContentScaleSupport_iid))*out=static_cast<IPlugViewContentScaleSupport*>(this);
  else return kNoInterface;
  addRef();return kResultOk;
 }
 tresult PLUGIN_API isPlatformTypeSupported(FIDString type)override{
  return type&&!strcmp(type,kPlatformTypeHWND)?kResultTrue:kResultFalse;
 }
 tresult PLUGIN_API attached(void* parent,FIDString type)override{
  if(win||!parent||isPlatformTypeSupported(type)!=kResultTrue)return kResultFalse;
  if(token)removed();
  gd::GdiplusStartupInput input;
  if(gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok)return kResultFalse;
  readArt();
  win=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_CLIPSIBLINGS|SS_NOTIFY,0,0,width,height,
                     (HWND)parent,nullptr,GetModuleHandleW(nullptr),nullptr);
  if(!win){removed();return kResultFalse;}
  SetWindowLongPtrW(win,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
  old=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(win,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(proc)));
  if(!old){removed();return kResultFalse;}
  SetTimer(win,1,55,nullptr);ShowWindow(win,SW_SHOWNA);refresh();return kResultOk;
 }
 tresult PLUGIN_API removed()override{
  if(win){
   KillTimer(win,1);HWND child=win;
   if(old)SetWindowLongPtrW(child,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(old));
   SetWindowLongPtrW(child,GWLP_USERDATA,0);
   up();win=nullptr;DestroyWindow(child);
  }
  background.reset();image.reset();if(stream){stream->Release();stream=nullptr;}
  if(token){gd::GdiplusShutdown(token);token=0;}return kResultOk;
 }
 tresult PLUGIN_API onWheel(float d)override{return wheel(d)?kResultTrue:kResultFalse;}
 tresult PLUGIN_API onKeyDown(char16,int16,int16)override{return kResultFalse;}
 tresult PLUGIN_API onKeyUp(char16,int16,int16)override{return kResultFalse;}
 tresult PLUGIN_API onFocus(TBool)override{return kResultOk;}
 tresult PLUGIN_API setFrame(IPlugFrame*f)override{if(f)f->addRef();if(frame)frame->release();frame=f;return kResultOk;}
 tresult PLUGIN_API getSize(ViewRect*r)override{if(!r)return kInvalidArgument;*r=ViewRect(0,0,width,height);return kResultOk;}
 tresult PLUGIN_API onSize(ViewRect*r)override{
  if(!r||r->getWidth()<=0||r->getHeight()<=0)return kInvalidArgument;
  if(width!=r->getWidth()||height!=r->getHeight())background.reset();
  width=r->getWidth();height=r->getHeight();
  if(win){MoveWindow(win,0,0,width,height,TRUE);refresh();}return kResultOk;
 }
 tresult PLUGIN_API canResize()override{return kResultTrue;}
 tresult PLUGIN_API checkSizeConstraint(ViewRect*r)override{
  if(!r)return kInvalidArgument;
  int w=std::clamp(int(r->getWidth()),780,W*4);
  r->right=r->left+w;r->bottom=r->top+(w*H+W/2)/W;return kResultOk;
 }
 tresult PLUGIN_API setContentScaleFactor(ScaleFactor f)override{
  if(!(f>=.5f&&f<=4.f))return kInvalidArgument;
  ViewRect r(0,0,int(width*f/scale+.5f),0);checkSizeConstraint(&r);
  if(frame&&win){if(frame->resizeView(this,&r)!=kResultTrue)return kResultFalse;}
  else onSize(&r);
  scale=f;return kResultOk;
 }
};
IPlugView* editor(Interface&i){return new(std::nothrow) View(i);}
}
