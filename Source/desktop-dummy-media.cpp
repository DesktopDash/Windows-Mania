#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <objbase.h>
#include <gdiplus.h>
#include <mfplay.h>
#include <evr.h>
#include <propvarutil.h>
#include <atomic>
#include <mutex>
#include <vector>
#include <algorithm>
#include <new>
#include <cwchar>
#include <wincodec.h>
#include <cstring>
#include "desktop-youtube.hpp"

namespace {
constexpr UINT MediaEvent=WM_APP+610,MediaSound=WM_APP+611;
constexpr UINT_PTR GifTimer=610;
struct Context;
std::mutex contextsMutex;
std::vector<Context*> contexts;
std::atomic<bool> globalSound{true};
std::atomic<int> globalMasterVolume{100};
INIT_ONCE startupOnce=INIT_ONCE_STATIC_INIT;
ULONG_PTR gdipToken;
BOOL CALLBACK startImages(PINIT_ONCE,PVOID,PVOID*){Gdiplus::GdiplusStartupInput input;return Gdiplus::GdiplusStartup(&gdipToken,&input,nullptr)==Gdiplus::Ok;}
class Events final:public IMFPMediaPlayerCallback {
 std::atomic<ULONG> references{1};std::atomic<HWND> window;UINT generation;
 public:
 Events(HWND h,UINT serial):window(h),generation(serial){}
 void detach(){window.store(nullptr);}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void**out)override{if(!out)return E_POINTER;*out=nullptr;if(IsEqualIID(iid,__uuidof(IUnknown))||IsEqualIID(iid,__uuidof(IMFPMediaPlayerCallback))){*out=static_cast<IMFPMediaPlayerCallback*>(this);AddRef();return S_OK;}return E_NOINTERFACE;}
 ULONG STDMETHODCALLTYPE AddRef()override{return ++references;}
 ULONG STDMETHODCALLTYPE Release()override{ULONG count=--references;if(!count)delete this;return count;}
 void STDMETHODCALLTYPE OnMediaPlayerEvent(MFP_EVENT_HEADER*event)override{HWND h=window.load();if(h)PostMessageW(h,MediaEvent,static_cast<WPARAM>((static_cast<ULONGLONG>(generation)<<32)|static_cast<UINT>(event->eEventType)),static_cast<LPARAM>(event->hrEvent));}
};
struct Context {
 HWND parent{},view{},videoView{},volumeWindow{},volumeTrack{},volumeLabel{};Gdiplus::Image*image{};IMFPMediaPlayer*video{};Events*events{};
 int kind{},frame{},frames{1};UINT generation{},loopLimit{1},loopsPlayed{};std::vector<UINT> delays;
 bool paused{},muted{true},visible{true},autoPaused{},ended{},comInitialized{},closing{},reportErrors{true};
 HDC canvas{};HBITMAP bitmap{},originalBitmap{};int canvasW{},canvasH{},playEvents{};
 COLORREF background{RGB(36,36,36)};
 int volumePercent{10},firstPlayGain{-1};bool videoLoop{true};std::shared_ptr<YouTube> youtube;
};
void notify(Context*c){if(!c->closing)PostMessageW(c->parent,WM_APP+558,0,0);}
void clear(Context*c){
 KillTimer(c->view,GifTimer);++c->generation;if(c->youtube){c->youtube->close();c->youtube.reset();}
 if(c->events)c->events->detach();
 if(c->video){auto*old=c->video;c->video=nullptr;old->Shutdown();old->Release();}
 if(c->events){c->events->Release();c->events=nullptr;}
 if(c->videoView){DestroyWindow(c->videoView);c->videoView=nullptr;}
 delete c->image;c->image=nullptr;c->kind=0;c->frame=0;c->frames=1;c->loopLimit=1;c->loopsPlayed=0;c->playEvents=0;c->firstPlayGain=-1;c->delays.clear();c->paused=c->autoPaused=c->ended=false;
 ShowWindow(c->view,SW_HIDE);InvalidateRect(c->parent,nullptr,FALSE);notify(c);
}
void youtubeSync(Context*c){if(c->youtube){c->youtube->gain=c->volumePercent*globalMasterVolume.load()/100;c->youtube->muted=c->muted||!globalSound.load();c->youtube->paused=c->paused;c->youtube->visible=c->visible;c->youtube->loop=c->videoLoop;c->youtube->sync();}}
HRESULT volume(Context*c){youtubeSync(c);if(!c->video)return S_OK;HRESULT gain=c->video->SetVolume((c->volumePercent/100.0f)*(globalMasterVolume.load()/100.0f));c->video->SetMute(c->muted||!globalSound.load()||FAILED(gain));return gain;}
void schedule(Context*c){KillTimer(c->view,GifTimer);if(c->kind==2&&c->visible&&!c->paused)SetTimer(c->view,GifTimer,c->delays.empty()?100:c->delays[c->frame],nullptr);}
void error(Context*c,HRESULT code){clear(c);wchar_t message[180];swprintf(message,180,L"Windows couldn't play this media file (0x%08lX). Its format or codec may not be supported.",static_cast<unsigned long>(code));if(c->reportErrors&&!c->closing)MessageBoxW(c->parent,message,L"Windows Mania media",MB_OK|MB_ICONINFORMATION);}
void play(Context*c){
 if(!c->video)return;HRESULT result=volume(c);if(FAILED(result)){error(c,result);return;}
 if(!c->visible){c->autoPaused=true;return;}if(c->ended){PROPVARIANT start{};start.vt=VT_I8;start.hVal.QuadPart=0;result=c->video->SetPosition(MFP_POSITIONTYPE_100NS,&start);if(FAILED(result)){error(c,result);return;}c->ended=false;}c->video->Play();
}
void setVolume(Context*c,int percent){c->volumePercent=std::max(0,std::min(100,percent));volume(c);if(c->volumeTrack)SendMessageW(c->volumeTrack,TBM_SETPOS,TRUE,c->volumePercent);if(c->volumeLabel){wchar_t label[24];swprintf(label,24,L"%d%%",c->volumePercent);SetWindowTextW(c->volumeLabel,label);}notify(c);}
LRESULT CALLBACK volumeProc(HWND h,UINT message,WPARAM w,LPARAM l){
 auto*c=reinterpret_cast<Context*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(message==WM_NCCREATE){c=static_cast<Context*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(c));return TRUE;}if(!c)return DefWindowProcW(h,message,w,l);
 if(message==WM_HSCROLL&&reinterpret_cast<HWND>(l)==c->volumeTrack){setVolume(c,static_cast<int>(SendMessageW(c->volumeTrack,TBM_GETPOS,0,0)));return 0;}
 if(message==WM_CLOSE){DestroyWindow(h);return 0;}if(message==WM_NCDESTROY){c->volumeWindow=c->volumeTrack=c->volumeLabel=nullptr;SetWindowLongPtrW(h,GWLP_USERDATA,0);}return DefWindowProcW(h,message,w,l);
}
void showVolume(Context*c){
 if(c->volumeWindow){ShowWindow(c->volumeWindow,SW_SHOWNOACTIVATE);return;}INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_BAR_CLASSES};InitCommonControlsEx(&controls);WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=volumeProc;cls.lpszClassName=L"WindowsManiaVideoVolume";cls.hCursor=LoadCursor(nullptr,IDC_ARROW);cls.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);RegisterClassW(&cls);
 RECT parent{};GetWindowRect(c->parent,&parent);UINT dpi=96;auto getDpi=reinterpret_cast<UINT(WINAPI*)(HWND)>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow"));if(getDpi)dpi=getDpi(c->parent);auto px=[dpi](int n){return MulDiv(n,dpi,96);};RECT size{0,0,px(300),px(100)};AdjustWindowRectEx(&size,WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_TOOLWINDOW);MONITORINFO monitor{sizeof(monitor)};GetMonitorInfo(MonitorFromWindow(c->parent,MONITOR_DEFAULTTONEAREST),&monitor);int width=size.right-size.left,height=size.bottom-size.top,x=std::max(monitor.rcWork.left,std::min(parent.left,monitor.rcWork.right-width)),y=std::max(monitor.rcWork.top,std::min(parent.top+px(40),monitor.rcWork.bottom-height));
 c->volumeWindow=CreateWindowExW(WS_EX_TOOLWINDOW,cls.lpszClassName,L"Video volume",WS_CAPTION|WS_SYSMENU,x,y,width,height,c->parent,nullptr,cls.hInstance,c);if(!c->volumeWindow)return;
 c->volumeLabel=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_VISIBLE|SS_CENTER,px(10),px(10),px(280),px(20),c->volumeWindow,nullptr,cls.hInstance,nullptr);
 c->volumeTrack=CreateWindowExW(0,TRACKBAR_CLASSW,L"Video volume",WS_CHILD|WS_VISIBLE|WS_TABSTOP|TBS_AUTOTICKS,px(15),px(35),px(270),px(45),c->volumeWindow,nullptr,cls.hInstance,nullptr);
 SendMessageW(c->volumeLabel,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);SendMessageW(c->volumeTrack,TBM_SETRANGE,TRUE,MAKELONG(0,100));SendMessageW(c->volumeTrack,TBM_SETTICFREQ,10,0);SendMessageW(c->volumeTrack,TBM_SETPAGESIZE,0,5);setVolume(c,c->volumePercent);ShowWindow(c->volumeWindow,SW_SHOWNOACTIVATE);
}
LRESULT CALLBACK videoProc(HWND h,UINT message,WPARAM w,LPARAM l){
 auto*c=reinterpret_cast<Context*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(message==WM_NCCREATE){c=static_cast<Context*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(c));return TRUE;}if(!c)return DefWindowProcW(h,message,w,l);
 if(message==WM_ERASEBKGND)return 1;if(message==WM_PAINT){PAINTSTRUCT ps{};BeginPaint(h,&ps);if(c->video)c->video->UpdateVideo();EndPaint(h,&ps);return 0;}if(message==WM_SIZE){if(c->video)c->video->UpdateVideo();return 0;}if(message==WM_CONTEXTMENU)return SendMessageW(c->parent,message,reinterpret_cast<WPARAM>(c->parent),l);return DefWindowProcW(h,message,w,l);
}
void paint(Context*c,HDC dc){
 RECT bounds{};GetClientRect(c->view,&bounds);if(bounds.right<=0||bounds.bottom<=0)return;
 if(!c->canvas)c->canvas=CreateCompatibleDC(dc);
 if(c->canvas&&(bounds.right!=c->canvasW||bounds.bottom!=c->canvasH)){HBITMAP next=CreateCompatibleBitmap(dc,bounds.right,bounds.bottom);if(next){HGDIOBJ old=SelectObject(c->canvas,next);if(!c->originalBitmap)c->originalBitmap=static_cast<HBITMAP>(old);if(c->bitmap)DeleteObject(c->bitmap);c->bitmap=next;c->canvasW=bounds.right;c->canvasH=bounds.bottom;}}
 HDC target=c->bitmap?c->canvas:dc;HBRUSH brush=CreateSolidBrush(c->background);FillRect(target,&bounds,brush);DeleteObject(brush);
 if(c->image&&bounds.right>0&&bounds.bottom>0){
  const UINT iw=c->image->GetWidth(),ih=c->image->GetHeight();if(!iw||!ih)return;
  double scale=std::min(static_cast<double>(bounds.right)/iw,static_cast<double>(bounds.bottom)/ih);int w=std::max(1,static_cast<int>(iw*scale)),h=std::max(1,static_cast<int>(ih*scale));
  Gdiplus::Graphics graphics(target);graphics.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);graphics.DrawImage(c->image,(bounds.right-w)/2,(bounds.bottom-h)/2,w,h);
 }
 if(c->bitmap)BitBlt(dc,0,0,bounds.right,bounds.bottom,c->canvas,0,0,SRCCOPY);
}
LRESULT CALLBACK viewProc(HWND h,UINT message,WPARAM w,LPARAM l){
 auto*c=reinterpret_cast<Context*>(GetWindowLongPtrW(h,GWLP_USERDATA));
 if(message==WM_NCCREATE){c=static_cast<Context*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(c));return TRUE;}
 if(!c)return DefWindowProcW(h,message,w,l);
 switch(message){
  case WM_ERASEBKGND:return 1;
  case WM_PAINT:{PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);paint(c,dc);EndPaint(h,&ps);return 0;}
  case WM_PRINTCLIENT:if(!c->video)paint(c,reinterpret_cast<HDC>(w));return 0;
  case WM_SIZE:youtubeSync(c);if(c->videoView){RECT r{};GetClientRect(h,&r);SetWindowPos(c->videoView,nullptr,0,0,r.right,r.bottom,SWP_NOZORDER|SWP_NOACTIVATE);}InvalidateRect(h,nullptr,FALSE);return 0;
  case WM_CONTEXTMENU:return SendMessageW(c->parent,message,reinterpret_cast<WPARAM>(c->parent),l);
  case WM_TIMER:if(w==GifTimer&&c->image&&c->frames>1&&c->visible&&!c->paused){if(c->frame+1==c->frames&&c->loopLimit&&++c->loopsPlayed>=c->loopLimit){c->paused=c->ended=true;KillTimer(h,GifTimer);return 0;}c->frame=(c->frame+1)%c->frames;c->image->SelectActiveFrame(&Gdiplus::FrameDimensionTime,c->frame);InvalidateRect(h,nullptr,FALSE);schedule(c);}return 0;
  case MediaSound:volume(c);return 0;
  case WM_APP+612:if(c->youtube){int code=(int)w;if(code==0&&!c->videoLoop){clear(c);return 0;}if(code==2&&c->visible)c->paused=true;if(code==1)c->paused=false;if(code==20&&c->youtube->error<0){bool report=c->reportErrors;clear(c);if(report)MessageBoxW(c->parent,L"YouTube playback requires the Microsoft Edge WebView2 Runtime. Check that it is installed and try again.",L"Windows Mania media",MB_OK|MB_ICONINFORMATION);}notify(c);}return 0;
  case MediaEvent:{UINT serial=static_cast<UINT>(static_cast<ULONGLONG>(w)>>32),event=static_cast<UINT>(w);if(serial!=c->generation||!c->video)return 0;HRESULT result=static_cast<HRESULT>(l);if(FAILED(result)){error(c,result);return 0;}
   if(event==MFP_EVENT_TYPE_MEDIAITEM_SET){if(!c->paused)play(c);}
   if(event==MFP_EVENT_TYPE_PLAYBACK_ENDED){c->ended=true;if(c->videoLoop&&!c->paused)play(c);else clear(c);}
   if(event==MFP_EVENT_TYPE_PLAY&&c->video){c->playEvents++;volume(c);if(c->firstPlayGain<0){float gain=0;c->video->GetVolume(&gain);c->firstPlayGain=static_cast<int>(gain*10000+.5f);}if(c->paused||!c->visible){c->video->Pause();if(!c->paused&&!c->visible)c->autoPaused=true;}}notify(c);return 0;}

 }
 return DefWindowProcW(h,message,w,l);
}
bool isImage(const wchar_t*path){
 unsigned char header[64]{};DWORD count=0;HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(file!=INVALID_HANDLE_VALUE){ReadFile(file,header,sizeof(header),&count,nullptr);CloseHandle(file);}
 if(count>=12){if(!memcmp(header,"\x89PNG",4)||!memcmp(header,"GIF8",4)||!memcmp(header,"BM",2)||(header[0]==0xff&&header[1]==0xd8)||!memcmp(header,"II*",3)||!memcmp(header,"MM\0*",4)||!memcmp(header+8,"WEBP",4))return true;
  if(!memcmp(header+4,"ftyp",4))for(DWORD n=8;n+4<=count;n+=4)if(!memcmp(header+n,"avif",4)||!memcmp(header+n,"avis",4)||!memcmp(header+n,"heic",4)||!memcmp(header+n,"heif",4)||!memcmp(header+n,"mif1",4))return true;}
 const wchar_t*extension=wcsrchr(path,L'.');return extension&&(!_wcsicmp(extension,L".png")||!_wcsicmp(extension,L".jpg")||!_wcsicmp(extension,L".jpeg")||!_wcsicmp(extension,L".bmp")||!_wcsicmp(extension,L".gif")||!_wcsicmp(extension,L".tif")||!_wcsicmp(extension,L".tiff")||!_wcsicmp(extension,L".avif")||!_wcsicmp(extension,L".heic")||!_wcsicmp(extension,L".webp"));
}
Gdiplus::Image*decodeWindowsImage(const wchar_t*path){
 IWICImagingFactory*factory=nullptr;IWICBitmapDecoder*decoder=nullptr;IWICBitmapFrameDecode*frame=nullptr;IWICFormatConverter*converter=nullptr;Gdiplus::Bitmap*image=nullptr;UINT width=0,height=0;
 HRESULT result=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory));
 if(SUCCEEDED(result))result=factory->CreateDecoderFromFilename(path,nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder);
 if(SUCCEEDED(result))result=decoder->GetFrame(0,&frame);if(SUCCEEDED(result))result=frame->GetSize(&width,&height);
 if(SUCCEEDED(result)&&(!width||!height||width>32768||height>32768||static_cast<ULONGLONG>(width)*height>134217728))result=E_OUTOFMEMORY;
 if(SUCCEEDED(result))result=factory->CreateFormatConverter(&converter);if(SUCCEEDED(result))result=converter->Initialize(frame,GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom);
 if(SUCCEEDED(result)){image=new Gdiplus::Bitmap(width,height,PixelFormat32bppPARGB);Gdiplus::BitmapData bits{};Gdiplus::Rect rect(0,0,width,height);if(!image||image->LockBits(&rect,Gdiplus::ImageLockModeWrite,PixelFormat32bppPARGB,&bits)!=Gdiplus::Ok)result=E_OUTOFMEMORY;else{result=converter->CopyPixels(nullptr,bits.Stride,static_cast<UINT>(bits.Stride)*height,static_cast<BYTE*>(bits.Scan0));image->UnlockBits(&bits);}}
 if(converter)converter->Release();if(frame)frame->Release();if(decoder)decoder->Release();if(factory)factory->Release();if(FAILED(result)){delete image;return nullptr;}return image;
}
int load(Context*c,const wchar_t*path,bool report){
 if(!c||!path||!*path)return 0;c->reportErrors=report;
 DWORD attributes=GetFileAttributesW(path);if(attributes==INVALID_FILE_ATTRIBUTES||(attributes&FILE_ATTRIBUTE_DIRECTORY)){if(report)MessageBoxW(c->parent,L"That file could not be opened.",L"Windows Mania media",MB_OK|MB_ICONINFORMATION);return 0;}
 if(isImage(path)){
  auto*image=Gdiplus::Image::FromFile(path,FALSE);if(!image||image->GetLastStatus()!=Gdiplus::Ok||!image->GetWidth()||!image->GetHeight()){delete image;image=decodeWindowsImage(path);}if(!image){if(report)MessageBoxW(c->parent,L"Windows couldn't decode this image. Its actual format may differ from its filename; AVIF, HEIF and WebP require a compatible installed Windows image codec.",L"Windows Mania media",MB_OK|MB_ICONINFORMATION);return 0;}
  clear(c);c->image=image;c->frames=std::max(1u,image->GetFrameCount(&Gdiplus::FrameDimensionTime));c->kind=c->frames>1?2:1;c->delays.assign(c->frames,100);
  UINT bytes=image->GetPropertyItemSize(PropertyTagFrameDelay);if(bytes){std::vector<unsigned char> storage(bytes);auto*item=reinterpret_cast<Gdiplus::PropertyItem*>(storage.data());if(image->GetPropertyItem(PropertyTagFrameDelay,bytes,item)==Gdiplus::Ok&&item->type==PropertyTagTypeLong&&item->value){auto*delays=static_cast<ULONG*>(item->value);for(int n=0;n<c->frames&&static_cast<UINT>(n)<item->length/sizeof(ULONG);n++)c->delays[n]=delays[n]?std::max(10u,static_cast<UINT>(delays[n])*10u):100;}}
  bytes=image->GetPropertyItemSize(PropertyTagLoopCount);if(bytes){std::vector<unsigned char> storage(bytes);auto*item=reinterpret_cast<Gdiplus::PropertyItem*>(storage.data());if(image->GetPropertyItem(PropertyTagLoopCount,bytes,item)==Gdiplus::Ok&&item->type==PropertyTagTypeShort&&item->length>=2&&item->value){UINT loops=*static_cast<USHORT*>(item->value);c->loopLimit=loops?loops+1:0;}}
  ShowWindow(c->view,SW_SHOWNOACTIVATE);InvalidateRect(c->view,nullptr,FALSE);schedule(c);return 1;
 }
 using CreatePlayer=HRESULT(WINAPI*)(LPCWSTR,BOOL,MFP_CREATION_OPTIONS,IMFPMediaPlayerCallback*,HWND,IMFPMediaPlayer**);
 static HMODULE module=LoadLibraryW(L"mfplay.dll");auto create=module?reinterpret_cast<CreatePlayer>(GetProcAddress(module,"MFPCreateMediaPlayer")):nullptr;
 if(!create||!c->comInitialized){if(report)MessageBoxW(c->parent,L"Windows media playback components are unavailable on this installation.",L"Windows Mania media",MB_OK|MB_ICONINFORMATION);return 0;}
 clear(c);c->events=new(std::nothrow)Events(c->view,c->generation);if(!c->events)return 0;c->kind=3;ShowWindow(c->view,SW_SHOWNOACTIVATE);
 RECT bounds{};GetClientRect(c->view,&bounds);c->videoView=CreateWindowExW(0,L"WindowsManiaDummyVideo",L"",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS,0,0,bounds.right,bounds.bottom,c->view,nullptr,GetModuleHandleW(nullptr),c);if(!c->videoView){clear(c);return 0;}
 HRESULT result=create(nullptr,FALSE,0,c->events,c->videoView,&c->video);if(SUCCEEDED(result)){volume(c);c->video->SetBorderColor(c->background);c->video->SetAspectRatioMode(MFVideoARMode_PreservePicture);IMFPMediaItem*item=nullptr;result=c->video->CreateMediaItemFromURL(path,TRUE,0,&item);if(SUCCEEDED(result))result=c->video->SetMediaItem(item);if(item)item->Release();}if(FAILED(result)){if(report)error(c,result);else clear(c);return 0;}return 1;
}
}

extern "C" __declspec(dllexport) void*Desktop_DummyMediaCreate(HWND parent){
 if(!InitOnceExecuteOnce(&startupOnce,startImages,nullptr,nullptr))return nullptr;
 auto*c=new(std::nothrow)Context;if(!c)return nullptr;c->parent=parent;HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);c->comInitialized=SUCCEEDED(com);
 WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=viewProc;cls.lpszClassName=L"WindowsManiaDummyMedia";cls.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&cls);WNDCLASSW videoClass=cls;videoClass.lpfnWndProc=videoProc;videoClass.lpszClassName=L"WindowsManiaDummyVideo";RegisterClassW(&videoClass);
 c->view=CreateWindowExW(0,cls.lpszClassName,L"",WS_CHILD|WS_CLIPSIBLINGS|WS_CLIPCHILDREN,0,32,100,100,parent,nullptr,cls.hInstance,c);
 if(!c->view){if(c->comInitialized)CoUninitialize();delete c;return nullptr;}
 {std::lock_guard<std::mutex> lock(contextsMutex);contexts.push_back(c);}return c;
}
extern "C" __declspec(dllexport) int Desktop_DummyMediaChoose(void*context){
 auto*c=static_cast<Context*>(context);if(!c)return 0;wchar_t path[32768]{};OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=c->parent;dialog.lpstrFile=path;dialog.nMaxFile=32768;dialog.lpstrTitle=L"Open media in dummy tab";dialog.lpstrFilter=L"Images, GIFs and videos\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.avif;*.heic;*.heif;*.webp;*.mp4;*.mov;*.m4v;*.wmv;*.avi\0All files\0*.*\0\0";dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 return GetOpenFileNameW(&dialog)?load(c,path,true):0;
}
extern "C" __declspec(dllexport) int Desktop_DummyMediaLoad(void*context,const wchar_t*path){return load(static_cast<Context*>(context),path,false);}
extern "C" __declspec(dllexport) int Desktop_DummyMediaStatus(void*context){auto*c=static_cast<Context*>(context);return c?c->kind|(c->paused?16:0)|(c->muted?32:0)|(c->videoLoop?64:0):0;}
extern "C" __declspec(dllexport) int Desktop_DummyMediaFrame(void*context){auto*c=static_cast<Context*>(context);return c?c->frame:-1;}
extern "C" __declspec(dllexport) INT_PTR Desktop_DummyMediaInspect(void*context,int query){
 if(query==7){std::lock_guard<std::mutex> lock(contextsMutex);return contexts.size();}auto*c=static_cast<Context*>(context);if(!c)return 0;if(query==0)return Desktop_DummyMediaStatus(c);if(query==1)return c->frame;if(query==2)return c->frames;if(query==3)return c->playEvents;if(query==4)return reinterpret_cast<INT_PTR>(c->view);if(query==5&&c->video){BOOL muted=FALSE;return SUCCEEDED(c->video->GetMute(&muted))&&muted;}if(query==6)return c->visible;if((query==8||query==9)&&c->video){PROPVARIANT value{};HRESULT result=query==8?c->video->GetPosition(MFP_POSITIONTYPE_100NS,&value):c->video->GetDuration(MFP_POSITIONTYPE_100NS,&value);return SUCCEEDED(result)&&(value.vt==VT_I8||value.vt==VT_UI8)?static_cast<INT_PTR>(value.hVal.QuadPart/10000):0;}if(query==110)return c->youtube?c->youtube->ready:0;if(query==111)return c->youtube?c->youtube->state:-9;if(query==112)return c->youtube?c->youtube->error:0;if(query==113)return c->youtube?c->youtube->playCount:0;if(query==114)return c->youtube?c->youtube->muted:0;if(query==100)return c->volumePercent;if(query==101&&c->video){float gain=0;return SUCCEEDED(c->video->GetVolume(&gain))?static_cast<INT_PTR>(gain*10000+.5f):-1;}if(query==102)return c->firstPlayGain;if(query==103)return reinterpret_cast<INT_PTR>(c->volumeWindow);if(query==104)return reinterpret_cast<INT_PTR>(c->volumeTrack);if(query==105)return reinterpret_cast<INT_PTR>(c->videoView);if(query>=10&&query<10+c->frames)return c->delays[query-10];return 0;
}
extern "C" __declspec(dllexport) void Desktop_DummyMediaLayout(void*context,int top,int width,int height,COLORREF background,int visible){
 auto*c=static_cast<Context*>(context);if(!c)return;bool changed=c->background!=background;c->background=background;RECT r{};GetWindowRect(c->view,&r);POINT point{r.left,r.top};ScreenToClient(c->parent,&point);int w=std::max(0,width-2),h=std::max(0,height-top-1);if(point.x!=1||point.y!=top||r.right-r.left!=w||r.bottom-r.top!=h)SetWindowPos(c->view,nullptr,1,top,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
 bool wasVisible=c->visible;c->visible=visible!=0;if(wasVisible!=c->visible)youtubeSync(c);if(wasVisible&&!c->visible&&c->video&&!c->paused){c->video->Pause();c->autoPaused=true;}if(!wasVisible&&c->visible&&c->video&&c->autoPaused){if(!c->paused)play(c);c->autoPaused=false;}if(wasVisible!=c->visible)schedule(c);if(changed){if(c->video)c->video->SetBorderColor(background);}if(changed)InvalidateRect(c->view,nullptr,FALSE);
}
extern "C" __declspec(dllexport) void Desktop_DummyMediaCommand(void*context,int command){
 auto*c=static_cast<Context*>(context);if(!c)return;if(command==2){clear(c);return;}if(command==1){c->muted=!c->muted;volume(c);notify(c);return;}if(command==3){c->videoLoop=!c->videoLoop;youtubeSync(c);notify(c);return;}if(command==4){showVolume(c);return;}if(command!=0||c->kind<2)return;
 c->paused=!c->paused;if(c->youtube)youtubeSync(c);if(c->video){if(c->paused)c->video->Pause();else play(c);}else if(c->image&&c->ended&&!c->paused){c->frame=0;c->loopsPlayed=0;c->ended=false;c->image->SelectActiveFrame(&Gdiplus::FrameDimensionTime,0);InvalidateRect(c->view,nullptr,FALSE);}schedule(c);notify(c);
}
extern "C" __declspec(dllexport) void Desktop_DummyMediaGlobalSound(int enabled){globalSound.store(enabled!=0);std::lock_guard<std::mutex> lock(contextsMutex);for(auto*c:contexts)PostMessageW(c->view,MediaSound,0,0);}
extern "C" __declspec(dllexport) void Desktop_DummyMediaDestroy(void*context){
 auto*c=static_cast<Context*>(context);if(!c)return;{std::lock_guard<std::mutex> lock(contextsMutex);contexts.erase(std::remove(contexts.begin(),contexts.end(),c),contexts.end());}c->closing=true;if(c->volumeWindow)DestroyWindow(c->volumeWindow);clear(c);if(IsWindow(c->view))DestroyWindow(c->view);if(c->canvas){SelectObject(c->canvas,c->originalBitmap);if(c->bitmap)DeleteObject(c->bitmap);DeleteDC(c->canvas);}if(c->comInitialized)CoUninitialize();delete c;
}

extern "C" __declspec(dllexport) int Desktop_DummyMediaVolume(void*context,int percent){auto*c=static_cast<Context*>(context);if(!c)return 10;if(percent>=0)setVolume(c,percent);return c->volumePercent;}



static int youtubeLoad(Context*c,const wchar_t*url,bool report){auto id=youtubeID(url);if(id.empty()){if(report)MessageBoxW(c->parent,L"Enter a YouTube video link (youtube.com or youtu.be).",L"YouTube link",MB_OK|MB_ICONINFORMATION);return 0;}clear(c);c->reportErrors=report;c->kind=4;RECT content{},outer{};GetClientRect(c->view,&content);GetWindowRect(c->parent,&outer);auto dpiForWindow=reinterpret_cast<UINT(WINAPI*)(HWND)>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow"));LONG minimum=MulDiv(200,dpiForWindow?dpiForWindow(c->parent):96,96);if(content.right<minimum||content.bottom<minimum)SetWindowPos(c->parent,nullptr,0,0,outer.right-outer.left+std::max(0L,minimum-content.right),outer.bottom-outer.top+std::max(0L,minimum-content.bottom),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);c->youtube=YouTube::create(c->view,id);if(!c->youtube){clear(c);if(report)MessageBoxW(c->parent,L"YouTube playback requires the Microsoft Edge WebView2 Runtime and WebView2Loader.dll.",L"Windows Mania media",MB_OK|MB_ICONINFORMATION);return 0;}youtubeSync(c);ShowWindow(c->view,SW_SHOWNOACTIVATE);notify(c);return 1;}
struct YouTubeDialog{Context*context;HWND edit;bool done;};
static LRESULT CALLBACK youtubeDialogProc(HWND h,UINT message,WPARAM w,LPARAM l){auto*d=reinterpret_cast<YouTubeDialog*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(message==WM_NCCREATE){d=static_cast<YouTubeDialog*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(d));return TRUE;}if(!d)return DefWindowProcW(h,message,w,l);if(message==WM_COMMAND&&LOWORD(w)==1){wchar_t url[4096]{};GetWindowTextW(d->edit,url,4096);if(youtubeLoad(d->context,url,true))DestroyWindow(h);return 0;}if(message==WM_COMMAND&&LOWORD(w)==2){DestroyWindow(h);return 0;}if(message==WM_CLOSE){DestroyWindow(h);return 0;}if(message==WM_DESTROY){d->done=true;return 0;}return DefWindowProcW(h,message,w,l);}
extern "C" __declspec(dllexport) int Desktop_DummyMediaYouTube(void*context,const wchar_t*url){auto*c=static_cast<Context*>(context);if(!c)return 0;if(url)return youtubeLoad(c,url,false);WNDCLASSW cls{};cls.lpfnWndProc=youtubeDialogProc;cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"WindowsManiaYouTubeLink";cls.hCursor=LoadCursor(nullptr,IDC_ARROW);cls.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);RegisterClassW(&cls);YouTubeDialog dialog{c};RECT owner{};GetWindowRect(c->parent,&owner);HWND h=CreateWindowExW(WS_EX_DLGMODALFRAME,cls.lpszClassName,L"YouTube link",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,owner.left,owner.top,500,140,c->parent,nullptr,cls.hInstance,&dialog);if(!h)return 0;dialog.edit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,12,14,460,25,h,nullptr,cls.hInstance,nullptr);SendMessageW(dialog.edit,EM_SETLIMITTEXT,4095,0);CreateWindowExW(0,L"BUTTON",L"Open",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,290,53,85,28,h,reinterpret_cast<HMENU>(1),cls.hInstance,nullptr);CreateWindowExW(0,L"BUTTON",L"Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP,385,53,85,28,h,reinterpret_cast<HMENU>(2),cls.hInstance,nullptr);EnableWindow(c->parent,FALSE);ShowWindow(h,SW_SHOW);SetFocus(dialog.edit);MSG msg{};while(!dialog.done&&GetMessageW(&msg,nullptr,0,0)>0){if(msg.message==WM_KEYDOWN&&msg.wParam==VK_RETURN){SendMessageW(h,WM_COMMAND,1,0);continue;}if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE){DestroyWindow(h);continue;}if(!IsDialogMessageW(h,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}EnableWindow(c->parent,TRUE);SetForegroundWindow(c->parent);return c->kind==4;}
extern "C" __declspec(dllexport) int Desktop_YouTubeURLValid(const wchar_t*url){return !youtubeID(url).empty();}

extern "C" __declspec(dllexport) void Desktop_DummyMediaMasterVolume(int percent){percent=std::max(0,std::min(100,percent));if(globalMasterVolume.exchange(percent)==percent)return;std::lock_guard<std::mutex> lock(contextsMutex);for(auto*c:contexts)PostMessageW(c->view,MediaSound,0,0);}
