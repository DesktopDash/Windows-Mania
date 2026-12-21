#include "RSDK/Core/RetroEngine.hpp"
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace RSDK;
static HWND wallpaperWindow,wallpaperHost,wallpaperIcons;
static int wallpaperSurfaceAlpha=255;static RECT wallpaperDisplayBounds={};static bool wallpaperDisplayLimited;
static RECT wallpaperBounds(){if(wallpaperDisplayLimited)return wallpaperDisplayBounds;int x=GetSystemMetrics(SM_XVIRTUALSCREEN),y=GetSystemMetrics(SM_YVIRTUALSCREEN);return {x,y,x+GetSystemMetrics(SM_CXVIRTUALSCREEN),y+GetSystemMetrics(SM_CYVIRTUALSCREEN)};}
static HANDLE wallpaperParent;
static bool wallpaperReady,wallpaperPainted;
static int wallpaperFrames;
static std::vector<uint32> wallpaperPixels;static int wallpaperPixelWidth,wallpaperPixelHeight;static HANDLE wallpaperFrameMap;static LONG*wallpaperSharedFrame;
static const int wallpaperFrameCapacity=1280*1200;
static int wallpaperGroups[LAYER_COUNT];
static Vector2 wallpaperView;
static ScanlineInfo wallpaperScanlines[SCREEN_YSIZE];
static FILE* wallpaperLog;
static int wallpaperSceneryIDs[3];
static bool desktopPaused,desktopBackgroundOnly;
extern "C" __declspec(dllexport) void Desktop_SetBackgroundOnly(int parked){desktopBackgroundOnly=parked!=0;}
static HANDLE desktopPauseEvent,backgroundPauseEvent;
extern "C" bool Desktop_NativeBossEnded();
extern "C" __declspec(dllexport) void Desktop_SetPaused(int paused){
    desktopPaused=paused!=0;
    if(!desktopPauseEvent){char name[80];snprintf(name,sizeof(name),"Local\\DesktopManiaPause_%lu",GetCurrentProcessId());desktopPauseEvent=CreateEventA(nullptr,TRUE,FALSE,name);}
    if(desktopPauseEvent){if(desktopPaused)SetEvent(desktopPauseEvent);else ResetEvent(desktopPauseEvent);}
}
extern "C" bool Desktop_IsPaused(){
    const char*nativeParent=getenv("DESKTOP_MANIA_NATIVE_BOSS");
    if(nativeParent&&Desktop_NativeBossEnded())return true;
    if(!getenv("DESKTOP_MANIA_BACKGROUND")&&!nativeParent)return desktopPaused||desktopBackgroundOnly;
    if(!backgroundPauseEvent){const char*parent=nativeParent?nativeParent:getenv("DESKTOP_MANIA_BACKGROUND_PARENT");if(parent){char name[80];snprintf(name,sizeof(name),"Local\\DesktopManiaPause_%s",parent);backgroundPauseEvent=OpenEventA(SYNCHRONIZE,FALSE,name);}}
    return backgroundPauseEvent&&WaitForSingleObject(backgroundPauseEvent,0)==WAIT_OBJECT_0;
}
static int wallpaperMotionScale=65536,wallpaperReferenceFactor,wallpaperSceneFactor;
static int wallpaperLavaFactor(){
    FileInfo f;InitFileInfo(&f);if(!LoadFile(&f,"Data/Stages/LRZ2/Scene1.bin",FMODE_RB))return 0;
    if(ReadInt32(&f,false)!=RSDK_SIGNATURE_SCN){CloseFile(&f);return 0;}
    Seek_Cur(&f,16);int len=ReadInt8(&f);Seek_Cur(&f,len+1);int count=ReadInt8(&f),peak=0;
    for(int n=0;n<count;n++){
        ReadInt8(&f);char name[256];ReadString(&f,name);int type=ReadInt8(&f),group=ReadInt8(&f);int w=(uint16)ReadInt16(&f),h=(uint16)ReadInt16(&f);ReadInt16(&f);ReadInt16(&f);int bands=(uint16)ReadInt16(&f);std::vector<int>factors(bands);
        for(int b=0;b<bands;b++){factors[b]=abs((int16)ReadInt16(&f));Seek_Cur(&f,4);}
        uint8*lines=nullptr;int bytes=ReadCompressed(&f,&lines);
        if(!strstr(name,"FG")&&group<DRAWGROUP_COUNT&&w&&h){int row=576%(h*16);if(row<bytes&&lines[row]<bands)peak=factors[lines[row]];}
        RemoveStorageEntry((void**)&lines);uint8*tiles=nullptr;ReadCompressed(&f,&tiles);RemoveStorageEntry((void**)&tiles);
    }CloseFile(&f);return peak;
}
static int wallpaperVisibleFactor(int fg,int cameraY){
    std::vector<int> visible;bool tested[4096]={},detail[4096]={};
    // Use the motion of visible scenery, not an unusually fast thin parallax strip.
    for(int y=4;y<screens[0].size.y;y+=8)for(int x=4;x<screens[0].size.x;x+=8){
        for(int n=fg-1;n>=0;n--){TileLayer*l=&tileLayers[n];if(!l->layout||l->drawGroup[0]>=DRAWGROUP_COUNT||!l->ysize||!l->xsize)continue;
            int top=FROM_FIXED(l->scrollPos)+(cameraY*l->parallaxFactor>>8),height=l->ysize*16,width=l->xsize*16;int row=(top+y)%height;if(row<0)row+=height;
            int band=l->type==LAYER_BASIC?l->lineScroll[row]:l->lineScroll[row];if(band>=l->scrollInfoCount)continue;auto&i=l->scrollInfo[band];
            int col=(x+FROM_FIXED(i.scrollPos)+(screens[0].position.x*i.parallaxFactor>>8))%width;if(col<0)col+=width;
            uint16 tile=l->layout[(row/16<<l->widthShift)+col/16];if(tile==0xffff)continue;uint8 pixel=tilesetPixels[(tile&4095)*256+(row%16)*16+col%16];if(!pixel||fullPalette[0][pixel]==0xF81F)continue;
            int id=tile&4095;if(!tested[id]){tested[id]=true;const uint8*p=tilesetPixels+id*256;for(int t=1;t<256;t++)if(p[t]!=p[0]){detail[id]=true;break;}}
            // Featureless sky/clear fills must not determine scenery travel speed.
            if(detail[id])visible.push_back(abs((int)i.parallaxFactor));break;
        }
    }if(visible.empty())return 0;std::sort(visible.begin(),visible.end());return visible[visible.size()/2];
}
static int wallpaperScrollMode;static int64 wallpaperTravel;static int wallpaperStep;static int64 wallpaperRemainder;static HANDLE wallpaperTravelMap;static volatile LONG*wallpaperParentTravel;static int wallpaperTravelOrigin;
static void wallpaperOilScanlines(ScanlineInfo*lines){TileLayer*l=&tileLayers[1];ProcessParallax(l);for(int y=0;y<screens[0].size.y;y++){int source=y<352?0:y-352;int band=l->lineScroll[source];lines[y].position={l->scrollInfo[band].tilePos,TO_FIXED(source)};}}
static void wallpaperOilBack(ScanlineInfo*lines){TileLayer*l=&tileLayers[0];ProcessParallax(l);for(int y=0;y<screens[0].size.y;y++){int source=y<352?0:y-352;lines[y].position={l->scrollInfo[0].tilePos,TO_FIXED(source)};}}
static void wallpaperFrameScene(int fg,int cameraY){
    if(getenv("DESKTOP_MANIA_BACKGROUND_NATIVE_AUDIT")&&getenv("DESKTOP_MANIA_BACKGROUND_TEST")){SetScreenSize(0,424,240);return;}
    struct View{const char*folder;const char*scene;int top,height;};
    const View views[]={{"GHZ","1",0,272},{"GHZ","2",0,288},{"CPZ","1",0,304},{"CPZ","2",448,448},{"SPZ2","1",0,640},{"SSZ2","1",0,768},{"HCZ","1",0,608},{"MSZ","1",0,512},{"MSZ","1k",0,768},{"MSZ","2",0,512},{"MMZ","1",0,512},{"TMZ1","1",80,608},{"TMZ2","1",0,384},{"MMZ","2",0,512},{"LRZ2","1",384,384},{"OOZ1","1",0,576},{"OOZ2","2",0,608},{"PSZ1","1",0,512},{"PSZ2","2",0,608},{"SPZ1","1",128,640},{"SSZ1","1",384,384}};
    const auto&scene=sceneInfo.listData[sceneInfo.listPos];int height=240,top=0;bool wide=false;
    for(const auto&v:views)if(!strcmp(scene.folder,v.folder)&&!strcmp(scene.id,v.scene)){height=v.height;top=v.top;wide=true;break;}
    SetScreenSize(0,wide?((height*424/240+7)&~7):424,height);
    // Keep Press Garden's authored offsets between its three background layers.
    int nativeAnchor=FROM_FIXED(tileLayers[0].scrollPos)+(cameraY*tileLayers[0].parallaxFactor>>8);
    if(wide)for(int n=0;n<fg;n++){TileLayer*l=&tileLayers[n];if(!l->layout||l->drawGroup[0]>=DRAWGROUP_COUNT)continue;if(!strcmp(scene.folder,"PSZ1"))l->scrollPos+=TO_FIXED(top-nativeAnchor);else l->scrollPos=TO_FIXED(top)-(cameraY*l->parallaxFactor<<8);if(l->type==LAYER_VSCROLL)for(int k=0;k<l->scrollInfoCount;k++)l->scrollInfo[k].scrollPos=TO_FIXED(top)-(cameraY*l->scrollInfo[k].parallaxFactor<<8);}
    if(!strcmp(scene.folder,"OOZ2")){tileLayers[0].type=LAYER_HSCROLL;tileLayers[0].scanlineCallback=wallpaperOilBack;tileLayers[1].scanlineCallback=wallpaperOilScanlines;}
    // Basic-layer rendering mishandles partial tiles at both bottom corners.
    // H-scroll renders the same authored bands per scanline without those edge bugs.
    if(!strcmp(scene.folder,"PSZ1"))for(int n=0;n<fg;n++)if(tileLayers[n].type==LAYER_BASIC)tileLayers[n].type=LAYER_HSCROLL;
    if(wallpaperLog&&getenv("DESKTOP_MANIA_BACKGROUND_TEST"))for(int n=0;n<fg;n++){TileLayer*l=&tileLayers[n];for(int b=0;b<l->scrollInfoCount;b++)fprintf(wallpaperLog,"BAND layer=%d band=%d factor=%d autoSpeed=%d\n",n,b,l->scrollInfo[b].parallaxFactor,l->scrollInfo[b].scrollSpeed);}
    wallpaperReferenceFactor=wallpaperLavaFactor();wallpaperSceneFactor=wallpaperVisibleFactor(fg,cameraY);
    if(wallpaperReferenceFactor>0&&wallpaperSceneFactor>0)wallpaperMotionScale=(int)(((int64)wallpaperReferenceFactor*height*65536)/(wallpaperSceneFactor*384));
    if(!strcmp(scene.folder,"GHZ")&&!strcmp(scene.id,"1")){TileLayer*l=&tileLayers[0];bool cloud[256]={},water[256]={};for(int y=0;y<64;y++)cloud[l->lineScroll[y]]=true;for(int y=152;y<272;y++)water[l->lineScroll[y]]=true;for(int b=0;b<l->scrollInfoCount;b++)if(cloud[b]&&!water[b]){int nativeSpeed=l->scrollInfo[b].scrollSpeed;l->scrollInfo[b].scrollSpeed/=2;if(wallpaperLog&&getenv("DESKTOP_MANIA_BACKGROUND_TEST"))fprintf(wallpaperLog,"CLOUD band=%d native=%d adjusted=%d water=0\n",b,nativeSpeed,l->scrollInfo[b].scrollSpeed);}}
    const char*mode=getenv("DESKTOP_MANIA_BACKGROUND_SCROLL");wallpaperScrollMode=mode?atoi(mode):0;
    if(wallpaperScrollMode==4){const char*pid=getenv("DESKTOP_MANIA_BACKGROUND_PARENT");if(pid){char name[96];snprintf(name,sizeof(name),"Local\\DesktopManiaTravel_%s",pid);wallpaperTravelMap=OpenFileMappingA(FILE_MAP_READ,FALSE,name);if(wallpaperTravelMap)wallpaperParentTravel=(volatile LONG*)MapViewOfFile(wallpaperTravelMap,FILE_MAP_READ,0,0,4);if(wallpaperParentTravel)wallpaperTravelOrigin=*wallpaperParentTravel;}}
    if(wallpaperLog){fprintf(wallpaperLog,"FRAMING wide=%d viewport=%d,%d scrollMode=%d reference=%d factor=%d scale=%d\n",wide,screens[0].size.x,height,wallpaperScrollMode,wallpaperReferenceFactor,wallpaperSceneFactor,wallpaperMotionScale);fflush(wallpaperLog);}
}
static LONG CALLBACK wallpaperException(EXCEPTION_POINTERS*p){
    FILE*f=fopen("background-failure.log","a");if(f){HMODULE module=NULL;GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCSTR)p->ExceptionRecord->ExceptionAddress,&module);char path[MAX_PATH];GetModuleFileNameA(module,path,sizeof(path));const auto&scene=sceneInfo.listData[sceneInfo.listPos];fprintf(f,"EXCEPTION act=%s,%s frame=%d code=%lx module=%s offset=%llx\n",scene.folder,scene.id,wallpaperFrames,p->ExceptionRecord->ExceptionCode,path,(unsigned long long)((uintptr_t)p->ExceptionRecord->ExceptionAddress-(uintptr_t)module));fclose(f);}return EXCEPTION_CONTINUE_SEARCH;
}
static bool bgMode(){return getenv("DESKTOP_MANIA_BACKGROUND")!=nullptr;}
extern "C" bool Desktop_BackgroundOnly(){static bool enabled=bgMode();return enabled;}
// Wallpaper output already presents at 30 Hz. Keep stage logic/animation at
// 60 Hz, but don't rasterize the alternate frames that are never published.
extern "C" bool Desktop_BackgroundDrawNeeded(){
    static bool renderAll=getenv("DESKTOP_MANIA_BACKGROUND_RENDER_ALL")!=nullptr;
    return !Desktop_BackgroundOnly()||!wallpaperReady||renderAll||((wallpaperFrames+1)&1)==0;
}
extern "C" bool Desktop_BackgroundEntityAllowed(int id){return !Desktop_BackgroundOnly()||(id&&((id==wallpaperSceneryIDs[0])||(id==wallpaperSceneryIDs[1])||(id==wallpaperSceneryIDs[2])));}
static BOOL CALLBACK wallpaperPaintMonitor(HMONITOR,HDC,LPRECT,LPARAM);
struct WallpaperDpiScope{
    HANDLE previous=nullptr;HANDLE(WINAPI*set)(HANDLE)=nullptr;
    WallpaperDpiScope(){static HMODULE user=GetModuleHandleA("user32.dll");static auto get=(HANDLE(WINAPI*)())GetProcAddress(user,"GetThreadDpiAwarenessContext");static auto window=(HANDLE(WINAPI*)(HWND))GetProcAddress(user,"GetWindowDpiAwarenessContext");set=(HANDLE(WINAPI*)(HANDLE))GetProcAddress(user,"SetThreadDpiAwarenessContext");if(get&&set){previous=get();if(window&&wallpaperHost)set(window(wallpaperHost));}}
    ~WallpaperDpiScope(){if(previous&&set)set(previous);}
};
static LRESULT CALLBACK wallpaperProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(msg==WM_NCHITTEST)return HTTRANSPARENT;
    if(msg==WM_CLOSE){DestroyWindow(h);if(bgMode())RenderDevice::isRunning=false;return 0;}
    if(msg==WM_DESTROY){if(h==wallpaperWindow)wallpaperWindow=nullptr;return 0;}
    if(msg==WM_PAINT){WallpaperDpiScope dpi;PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);if(!wallpaperPixels.empty()){SetStretchBltMode(dc,COLORONCOLOR);EnumDisplayMonitors(nullptr,nullptr,wallpaperPaintMonitor,(LPARAM)dc);}EndPaint(h,&ps);return 0;}
    if(msg==WM_ERASEBKGND)return 1;
    return DefWindowProcA(h,msg,w,l);
}
static bool wallpaperCloaked(HWND);
static bool wallpaperUsableHost(HWND h){RECT r={};return h&&IsWindow(h)&&IsWindowVisible(h)&&!wallpaperCloaked(h)&&GetClientRect(h,&r)&&r.right-r.left>1&&r.bottom-r.top>1;}
static BOOL CALLBACK wallpaperFindHost(HWND h,LPARAM){
    HWND icons=FindWindowExA(h,nullptr,"SHELLDLL_DefView",nullptr);
    if(!icons||!wallpaperUsableHost(h)||!IsWindowVisible(icons))return TRUE;
    HWND worker=FindWindowExA(h,nullptr,"WorkerW",nullptr);
    if(worker&&IsWindowVisible(worker)){wallpaperHost=h;wallpaperIcons=icons;return FALSE;}
    worker=FindWindowExA(nullptr,h,"WorkerW",nullptr);
    if(wallpaperUsableHost(worker)){wallpaperHost=worker;wallpaperIcons=nullptr;return FALSE;}
    // A layered child below the icon view also supports shells with no spare WorkerW.
    wallpaperHost=h;wallpaperIcons=icons;return FALSE;
}
static bool wallpaperCreate(){
    if(bgMode()&&getenv("DESKTOP_MANIA_BACKGROUND_FRAMES"))return true;
    const char*hostTest=getenv("DESKTOP_MANIA_BACKGROUND_HOST_TEST");if(!bgMode()&&getenv("DESKTOP_MANIA_BACKGROUND_SHARED_HOST_TEST"))hostTest="legacy";
    if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")&&!hostTest&&!getenv("DESKTOP_MANIA_BACKGROUND_SHARED_HOST_TEST"))return true;
    if(hostTest){if(!IsWindow(wallpaperHost)){WNDCLASSA stub={};stub.hInstance=GetModuleHandle(nullptr);stub.lpfnWndProc=DefWindowProcA;stub.lpszClassName="DesktopManiaTestDesktop";RegisterClassA(&stub);wallpaperHost=CreateWindowExA(0,stub.lpszClassName,"owned test host",WS_POPUP,-30000,-30000,640,480,nullptr,nullptr,stub.hInstance,nullptr);ShowWindow(wallpaperHost,SW_SHOWNOACTIVATE);if(strcmp(hostTest,"legacy"))wallpaperIcons=CreateWindowExA(0,"STATIC","owned icon view",WS_CHILD,0,0,640,480,wallpaperHost,nullptr,stub.hInstance,nullptr);}}
    else if(const char*existing=getenv("DESKTOP_MANIA_BACKGROUND_HOST");existing&&IsWindow((HWND)(uintptr_t)strtoull(existing,nullptr,10))){wallpaperHost=(HWND)(uintptr_t)strtoull(existing,nullptr,10);const char*icons=getenv("DESKTOP_MANIA_BACKGROUND_ICONS");wallpaperIcons=icons?(HWND)(uintptr_t)strtoull(icons,nullptr,10):nullptr;if(wallpaperIcons&&!IsWindow(wallpaperIcons))wallpaperIcons=nullptr;if(wallpaperLog)fprintf(wallpaperLog,"HOST reuse=%p icons=%p\n",(void*)wallpaperHost,(void*)wallpaperIcons);}
    else{
    HWND progman=FindWindowA("Progman",nullptr);if(!progman){if(wallpaperLog){fprintf(wallpaperLog,"HOST no Progman error=%lu\n",GetLastError());fflush(wallpaperLog);}return false;}
    DWORD_PTR result=0;SendMessageTimeoutA(progman,0x052C,0,0,SMTO_ABORTIFHUNG,1000,&result);
    SendMessageTimeoutA(progman,0x052C,0xD,0,SMTO_ABORTIFHUNG,1000,&result);
    SendMessageTimeoutA(progman,0x052C,0xD,1,SMTO_ABORTIFHUNG,1000,&result);
    EnumWindows(wallpaperFindHost,0);if(!wallpaperHost){if(wallpaperLog){fprintf(wallpaperLog,"HOST no WorkerW progman=%p error=%lu\n",(void*)progman,GetLastError());fflush(wallpaperLog);}return false;}
    }
    // Match Explorer's coordinate space in this dedicated background process.
    HMODULE user32=GetModuleHandleA("user32.dll");
    auto getDpi=(HANDLE(WINAPI*)(HWND))GetProcAddress(user32,"GetWindowDpiAwarenessContext");
    auto setDpi=(HANDLE(WINAPI*)(HANDLE))GetProcAddress(user32,"SetThreadDpiAwarenessContext");
    if(getDpi&&setDpi)setDpi(getDpi(wallpaperHost));
    WNDCLASSA wc={};wc.hInstance=GetModuleHandle(nullptr);wc.lpfnWndProc=wallpaperProc;wc.lpszClassName="DesktopManiaStageBackground";RegisterClassA(&wc);
    RECT bounds=wallpaperBounds();int x=bounds.left,y=bounds.top,width=bounds.right-bounds.left,height=bounds.bottom-bounds.top;
    POINT p={x,y};ScreenToClient(wallpaperHost,&p);
    // Unmanifested Win32 apps can silently reject WS_EX_LAYERED at child creation.
    // Create a hidden top-level window, then attach it before making it visible.
    SetLastError(0);
    wallpaperWindow=CreateWindowExA(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT|((wallpaperIcons||wallpaperSurfaceAlpha<255)?WS_EX_LAYERED:0),wc.lpszClassName,"Desktop Mania stage background",WS_POPUP,x,y,width,height,nullptr,nullptr,wc.hInstance,nullptr);
    if(!wallpaperWindow){if(wallpaperLog){fprintf(wallpaperLog,"HOST create failed error=%lu\n",GetLastError());fflush(wallpaperLog);}return false;}
    SetWindowLongPtrA(wallpaperWindow,GWL_STYLE,WS_CHILD|WS_CLIPSIBLINGS|WS_CLIPCHILDREN);
    SetLastError(0);SetParent(wallpaperWindow,wallpaperHost);
    if(GetParent(wallpaperWindow)!=wallpaperHost){if(wallpaperLog){fprintf(wallpaperLog,"HOST attach failed error=%lu\n",GetLastError());fflush(wallpaperLog);}DestroyWindow(wallpaperWindow);wallpaperWindow=nullptr;return false;}
    if((wallpaperIcons||wallpaperSurfaceAlpha<255)&&!SetLayeredWindowAttributes(wallpaperWindow,0,(BYTE)wallpaperSurfaceAlpha,LWA_ALPHA)){if(wallpaperLog){fprintf(wallpaperLog,"HOST alpha failed error=%lu\n",GetLastError());fflush(wallpaperLog);}DestroyWindow(wallpaperWindow);wallpaperWindow=nullptr;return false;}
    if(!SetWindowPos(wallpaperWindow,wallpaperIcons?wallpaperIcons:HWND_TOP,p.x,p.y,width,height,SWP_NOACTIVATE|SWP_FRAMECHANGED)){if(wallpaperLog){fprintf(wallpaperLog,"HOST positioning failed error=%lu\n",GetLastError());fflush(wallpaperLog);}DestroyWindow(wallpaperWindow);wallpaperWindow=nullptr;return false;}
    if(wallpaperLog){fprintf(wallpaperLog,"HOST attached window=%p parent=%p layered=%d bounds=%d,%d,%d,%d\n",(void*)wallpaperWindow,(void*)GetParent(wallpaperWindow),wallpaperIcons!=nullptr,(int)p.x,(int)p.y,width,height);fflush(wallpaperLog);}
    return true;
}
extern "C" __declspec(dllexport) void Desktop_BackgroundPrepare(int fg0,int fg1,int x,int y){
    if(!bgMode()||wallpaperReady)return;
    const char*expectedFolder=getenv("DESKTOP_MANIA_BACKGROUND_FOLDER"),*expectedScene=getenv("DESKTOP_MANIA_BACKGROUND_SCENE");const auto&entry=sceneInfo.listData[sceneInfo.listPos];
    if((expectedFolder&&strcmp(expectedFolder,entry.folder))||(expectedScene&&strcmp(expectedScene,entry.id)))return;
    wallpaperLog=fopen("background-trace.log","w");
    SetUnhandledExceptionFilter(wallpaperException);
    if(const char*p=getenv("DESKTOP_MANIA_BACKGROUND_PARENT"))wallpaperParent=OpenProcess(SYNCHRONIZE,FALSE,strtoul(p,nullptr,10));
    scanlines=wallpaperScanlines;ClearCameras();wallpaperView={x,y};screens[0].position=wallpaperView;
    wallpaperSceneryIDs[0]=0;wallpaperSceneryIDs[1]=FindObject("Snowflakes");wallpaperSceneryIDs[2]=FindObject("ParallaxSprite");
    for(int channel=0;channel<CHANNEL_COUNT;channel++)StopChannel(channel);
    const char*allowed[]={"Zone","GHZSetup","CPZSetup","SPZ1Setup","SPZ2Setup","FBZSetup","PSZ1Setup","PSZ2Setup","SSZ1Setup","SSZ2Setup","HCZSetup","MSZSetup","OOZSetup","LRZ1Setup","LRZ2Setup","MMZSetup","TMZ1Setup","TMZ2Setup","MonarchBG","Snowflakes","ParallaxSprite"};
    for(int i=0;i<sceneInfo.classCount;i++){
        ObjectClass*cls=&objectClassList[stageObjectIDs[i]];bool keep=false;
        for(const char*name:allowed){RETRO_HASH_MD5(hash);GEN_HASH_MD5(name,hash);if(HASH_MATCH_MD5(hash,cls->hash)){keep=true;break;}}
        if(cls->staticVars&&*cls->staticVars)(*cls->staticVars)->active=keep?ACTIVE_ALWAYS:ACTIVE_NEVER;
    }
    for(int i=0;i<ENTITY_COUNT;i++)if(!Desktop_BackgroundEntityAllowed(objectEntityList[i].classID)){objectEntityList[i].active=ACTIVE_NEVER;objectEntityList[i].visible=false;objectEntityList[i].interaction=false;}
    for(int i=0;i<DRAWGROUP_COUNT;i++){drawGroups[i].hookCB=nullptr;engine.drawGroupVisible[i]=true;}
    int fg=std::min(fg0,fg1);if(fg<=0||fg>=LAYER_COUNT)fg=std::max(fg0,fg1);
    wallpaperFrameScene(fg,y);
    int visible=0;
    for(int i=0;i<LAYER_COUNT;i++){
        TileLayer*l=&tileLayers[i];if(i>=fg)for(int s=0;s<CAMERA_COUNT;s++)l->drawGroup[s]=255;
        wallpaperGroups[i]=l->drawGroup[0];if(l->layout&&wallpaperGroups[i]<DRAWGROUP_COUNT)visible++;
        if(wallpaperLog&&getenv("DESKTOP_MANIA_BACKGROUND_TEST")){fprintf(wallpaperLog,"LAYER %d type=%d group=%d size=%d,%d layout=%p scrollCount=%d factor=%d scroll=%d sourceY=%d\n",i,l->type,l->drawGroup[0],l->xsize,l->ysize,(void*)l->layout,l->scrollInfoCount,l->parallaxFactor,l->scrollPos>>16,((l->scrollPos>>16)+(y*l->parallaxFactor>>8))%(l->ysize?l->ysize*16:1));fflush(wallpaperLog);}

    }
    if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")&&!getenv("DESKTOP_MANIA_BACKGROUND_NO_CAPTURE"))for(int layer=0;layer<fg;layer++){
        TileLayer*l=&tileLayers[layer];if(!l->layout||!l->xsize||!l->ysize)continue;
        int w=std::min(768,l->xsize*16),h=std::min(1200,l->ysize*16);std::vector<uint32> map(w*h);
        for(int py=0;py<h;py++)for(int px=0;px<w;px++){
            uint16 tile=l->layout[((py/16)<<l->widthShift)+px/16];uint16 c=0;
            if(tile!=0xFFFF){int index=tilesetPixels[((tile&0xFFF)<<8)+(py%16)*16+px%16];if(index)c=fullPalette[0][index];}
            map[py*w+px]=0xFF000000|(((c>>11)*255/31)<<16)|((((c>>5)&63)*255/63)<<8)|((c&31)*255/31);
        }
        char name[80];snprintf(name,sizeof(name),"background-map-%d.bmp",layer);FILE*f=fopen(name,"wb");if(f){BITMAPFILEHEADER bh={};BITMAPINFOHEADER bi={};bi.biSize=sizeof(bi);bi.biWidth=w;bi.biHeight=-h;bi.biPlanes=1;bi.biBitCount=32;bh.bfType=0x4D42;bh.bfOffBits=sizeof(bh)+sizeof(bi);bh.bfSize=bh.bfOffBits+w*h*4;fwrite(&bh,sizeof(bh),1,f);fwrite(&bi,sizeof(bi),1,f);fwrite(map.data(),w*h*4,1,f);fclose(f);}
    }
    if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")&&!strcmp(sceneInfo.listData[sceneInfo.listPos].folder,"MMZ")){
        for(int layer=0;layer<LAYER_COUNT;layer++){
            TileLayer*l=&tileLayers[layer];if(!l->layout)continue;
            int animated=0,palette=0;
            for(int y=0;y<l->ysize;y++)for(int x=0;x<l->xsize;x++){
                uint16 tile=l->layout[x+(y<<l->widthShift)];if(tile==0xffff)continue;
                int id=tile&1023;if(id==282||(id>=330&&id<=338))animated++;
                for(int p=0;p<256;p++){int col=tilesetPixels[(tile&4095)*256+p];if(col>=140&&col<=142){palette++;break;}}
            }
            if(wallpaperLog)fprintf(wallpaperLog,"MMZ AUDIT layer=%d group=%d animatedTileUses=%d cyclingPaletteTileUses=%d\n",layer,l->drawGroup[0],animated,palette);
        }
    }
    wallpaperReady=wallpaperCreate();
    if(wallpaperLog){fprintf(wallpaperLog,"READY folder=%s scene=%s layers=%d foreground=%d view=%d,%d attached=%d host=%p icons=%p\n",sceneInfo.listData[sceneInfo.listPos].folder,sceneInfo.listData[sceneInfo.listPos].id,visible,fg,screens[0].position.x,screens[0].position.y,wallpaperReady,(void*)wallpaperHost,(void*)wallpaperIcons);fflush(wallpaperLog);}
    if(!wallpaperReady)RenderDevice::isRunning=false;
}
extern "C" __declspec(dllexport) void Desktop_BackgroundTick(){
    if(!wallpaperReady)return;
    if(wallpaperParent&&WaitForSingleObject(wallpaperParent,0)==WAIT_OBJECT_0){RenderDevice::isRunning=false;return;}
    screens[0].position=wallpaperView;
    int64 delta=0;
    if((wallpaperScrollMode>=1&&wallpaperScrollMode<=3)||wallpaperScrollMode==5||wallpaperScrollMode==6){int rates[]={0,100,70,50,0,25,10};delta=(6*65536*rates[wallpaperScrollMode])/100;}
    if(wallpaperScrollMode==4&&wallpaperParentTravel){LONG now=*wallpaperParentTravel;unsigned change=((unsigned)now-(unsigned)wallpaperTravelOrigin)&0x7fffffff;delta=change>=0x40000000?(int64)change-0x80000000LL:change;wallpaperTravelOrigin=now;}
    wallpaperTravel+=delta;int64 motion=delta*wallpaperMotionScale+wallpaperRemainder;wallpaperStep=(int)(motion/65536);wallpaperRemainder=motion%65536;
    // Advance authored layer phases instead of wrapping a fixed-point camera.
    for(int n=0;n<LAYER_COUNT;n++){TileLayer*l=&tileLayers[n];if(!l->layout||!l->xsize||wallpaperGroups[n]>=DRAWGROUP_COUNT)continue;int64 period=(int64)l->xsize*16*65536;
        if(l->type==LAYER_VSCROLL){int64 phase=(int64)l->scrollPos+(int64)wallpaperStep*l->parallaxFactor/256;l->scrollPos=(int)((phase%period+period)%period);}
        else for(int b=0;b<l->scrollInfoCount;b++){auto&i=l->scrollInfo[b];int64 phase=(int64)i.scrollPos+(int64)wallpaperStep*i.parallaxFactor/256;i.scrollPos=(int)((phase%period+period)%period);}
    }
    int mask=-1;if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")){FILE*f=fopen("background-view.txt","r");if(f){int x,y;if(fscanf(f,"%d %d %d",&x,&y,&mask)>=2)screens[0].position={x,y};fclose(f);}}
    for(int i=0;i<LAYER_COUNT;i++){
        TileLayer*l=&tileLayers[i];l->drawGroup[0]=mask>=0&&!(mask&(1<<i))?255:wallpaperGroups[i];
    }
    // Palette index zero is a transparency key, not the stage's clear colour.
    currentScreen=&screens[0];for(int i=0;i<screens[0].pitch*screens[0].size.y;i++)screens[0].frameBuffer[i]=0;
    sceneInfo.timeEnabled=false;
}
extern "C" __declspec(dllexport) void Desktop_BackgroundCleanTiles(){
    if(!bgMode())return;
    bool keys[256]={};bool any=false;
    for(int n=1;n<256;n++)if(fullPalette[0][n]==0xF81F){keys[n]=true;any=true;}
    if(any)for(int n=0;n<TILESET_SIZE*4;n++)if(keys[tilesetPixels[n]])tilesetPixels[n]=0;
}
static BOOL CALLBACK wallpaperPaintMonitor(HMONITOR,HDC,LPRECT rect,LPARAM data){
    RECT clipped,bounds=wallpaperBounds();if(!IntersectRect(&clipped,rect,&bounds))return TRUE;rect=&clipped;
    HDC dc=(HDC)data;int w=wallpaperPixelWidth,h=wallpaperPixelHeight,dw=rect->right-rect->left,dh=rect->bottom-rect->top;
    POINT p={rect->left,rect->top};ScreenToClient(wallpaperWindow,&p);
    BITMAPINFO bi={};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    StretchDIBits(dc,p.x,p.y,dw,dh,0,0,w,h,wallpaperPixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);return TRUE;
}
extern "C" void Desktop_BackgroundPresent(){
    if(!bgMode()||!wallpaperReady)return;
    wallpaperFrames++;if(wallpaperFrames&1)return;
    int w=screens[0].size.x,h=screens[0].size.y;wallpaperPixels.resize(w*h);
    // Every possible RGB565 value has a fixed opaque output color. Preserve
    // the exact original rounding without three integer divisions per pixel.
    static uint32 colors[65536];static bool colorsReady;
    if(!colorsReady){for(int c=0;c<65536;c++)colors[c]=0xFF000000|(((c>>11)*255/31)<<16)|((((c>>5)&63)*255/63)<<8)|((c&31)*255/31);colorsReady=true;}
    for(int y=0;y<h;y++){const uint16*src=screens[0].frameBuffer+y*screens[0].pitch;uint32*dst=wallpaperPixels.data()+y*w;for(int x=0;x<w;x++)dst[x]=colors[src[x]];}
    BITMAPINFO bi={};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    wallpaperPixelWidth=w;wallpaperPixelHeight=h;
    if(const char*name=getenv("DESKTOP_MANIA_BACKGROUND_FRAMES")){
        if(!wallpaperSharedFrame){wallpaperFrameMap=OpenFileMappingA(FILE_MAP_ALL_ACCESS,FALSE,name);if(wallpaperFrameMap)wallpaperSharedFrame=(LONG*)MapViewOfFile(wallpaperFrameMap,FILE_MAP_ALL_ACCESS,0,0,0);}
        if(!wallpaperSharedFrame||w*h>wallpaperFrameCapacity){RenderDevice::isRunning=false;return;}
        int back=1-wallpaperSharedFrame[0];uint32*dest=(uint32*)(wallpaperSharedFrame+6)+back*wallpaperFrameCapacity;
        memcpy(dest,wallpaperPixels.data(),w*h*4);wallpaperSharedFrame[2+back*2]=w;wallpaperSharedFrame[3+back*2]=h;MemoryBarrier();InterlockedExchange(wallpaperSharedFrame,back);InterlockedIncrement(wallpaperSharedFrame+1);
    }
    if(wallpaperWindow){if(!IsWindow(wallpaperHost)){RenderDevice::isRunning=false;return;}HDC dc=GetDC(wallpaperWindow);SetStretchBltMode(dc,COLORONCOLOR);EnumDisplayMonitors(nullptr,nullptr,wallpaperPaintMonitor,(LPARAM)dc);ReleaseDC(wallpaperWindow,dc);}
    if(!wallpaperPainted){wallpaperPainted=true;if(wallpaperWindow){ShowWindow(wallpaperWindow,SW_SHOWNOACTIVATE);HDC dc=GetDC(wallpaperWindow);SetStretchBltMode(dc,COLORONCOLOR);EnumDisplayMonitors(nullptr,nullptr,wallpaperPaintMonitor,(LPARAM)dc);ReleaseDC(wallpaperWindow,dc);}char name[96];snprintf(name,sizeof(name),"Local\\DesktopManiaBgHost_%lu",GetCurrentProcessId());HANDLE mapping=OpenFileMappingA(FILE_MAP_WRITE,FALSE,name);if(mapping){uintptr_t*info=(uintptr_t*)MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,3*sizeof(uintptr_t));if(info){info[0]=(uintptr_t)wallpaperHost;info[1]=(uintptr_t)wallpaperIcons;info[2]=(uintptr_t)wallpaperWindow;UnmapViewOfFile(info);}CloseHandle(mapping);}if(wallpaperLog){fprintf(wallpaperLog,"FIRSTPAINT folder=%s scene=%s requested=%s,%s\n",sceneInfo.listData[sceneInfo.listPos].folder,sceneInfo.listData[sceneInfo.listPos].id,getenv("DESKTOP_MANIA_BACKGROUND_FOLDER")?getenv("DESKTOP_MANIA_BACKGROUND_FOLDER"):"direct",getenv("DESKTOP_MANIA_BACKGROUND_SCENE")?getenv("DESKTOP_MANIA_BACKGROUND_SCENE"):"direct");fflush(wallpaperLog);}snprintf(name,sizeof(name),"Local\\DesktopManiaBgReady_%lu",GetCurrentProcessId());HANDLE event=CreateEventA(nullptr,TRUE,FALSE,name);if(event){SetEvent(event);CloseHandle(event);}}

    if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")&&!getenv("DESKTOP_MANIA_BACKGROUND_NO_CAPTURE")&&(wallpaperFrames==60||wallpaperFrames==62||wallpaperFrames==64||wallpaperFrames==66||wallpaperFrames==70||wallpaperFrames==72||wallpaperFrames==180||wallpaperFrames==182||wallpaperFrames%60==0)){
        char name[80];snprintf(name,sizeof(name),"background-%d.bmp",wallpaperFrames);FILE*f=fopen(name,"wb");if(f){BITMAPFILEHEADER bh={};bh.bfType=0x4D42;bh.bfOffBits=sizeof(bh)+sizeof(BITMAPINFOHEADER);bh.bfSize=bh.bfOffBits+w*h*4;fwrite(&bh,sizeof(bh),1,f);fwrite(&bi.bmiHeader,sizeof(bi.bmiHeader),1,f);fwrite(wallpaperPixels.data(),w*h*4,1,f);fclose(f);}
    }
    if(wallpaperFrames%300==0&&wallpaperLog){fprintf(wallpaperLog,"FRAME %d stationary=1 nativeAnimations=1 rate=1.0 scroll=%d travel=%lld\n",wallpaperFrames,wallpaperScrollMode,(long long)(wallpaperTravel>>16));fflush(wallpaperLog);}
}


extern "C" __declspec(dllexport) int Desktop_BackgroundCameraStep(){return wallpaperStep;}

static ULONGLONG wallpaperHealthAt,wallpaperHealthLogAt;static bool wallpaperSurfaceEnabled;
static void wallpaperHealthLog(const char*event){FILE*f=fopen("background-health.log","a");if(!f)return;RECT r={};if(wallpaperWindow)GetWindowRect(wallpaperWindow,&r);fprintf(f,"tick=%llu event=%s window=%p parent=%p visible=%d hostVisible=%d bounds=%ld,%ld,%ld,%ld gdi=%lu user=%lu handles=",(unsigned long long)GetTickCount64(),event,(void*)wallpaperWindow,(void*)wallpaperHost,wallpaperWindow&&IsWindowVisible(wallpaperWindow),wallpaperHost&&IsWindowVisible(wallpaperHost),r.left,r.top,r.right,r.bottom,GetGuiResources(GetCurrentProcess(),0),GetGuiResources(GetCurrentProcess(),1));DWORD count=0;GetProcessHandleCount(GetCurrentProcess(),&count);fprintf(f,"%lu\n",count);fclose(f);}
static bool wallpaperCloaked(HWND h){static HMODULE dwm=LoadLibraryA("dwmapi.dll");static auto query=dwm?(HRESULT(WINAPI*)(HWND,DWORD,PVOID,DWORD))GetProcAddress(dwm,"DwmGetWindowAttribute"):nullptr;DWORD cloaked=0;return query&&h&&query(h,14,&cloaked,sizeof(cloaked))>=0&&cloaked;}
static bool wallpaperMaintain(bool repaint=false){
 if(!wallpaperSurfaceEnabled||wallpaperPixels.empty())return false;
 WallpaperDpiScope dpi;ULONGLONG now=GetTickCount64();if(!repaint&&now<wallpaperHealthAt&&wallpaperWindow&&IsWindow(wallpaperWindow)&&IsWindowVisible(wallpaperWindow))return true;
 if(now>=wallpaperHealthAt||!wallpaperWindow||!IsWindow(wallpaperWindow)||!IsWindowVisible(wallpaperWindow)){
  wallpaperHealthAt=now+2000;HWND oldHost=wallpaperHost,oldIcons=wallpaperIcons;
  bool test=getenv("DESKTOP_MANIA_BACKGROUND_SHARED_HOST_TEST")!=nullptr;
  if(!test){wallpaperHost=wallpaperIcons=nullptr;EnumWindows(wallpaperFindHost,0);if(!wallpaperHost||!wallpaperUsableHost(wallpaperHost)){wallpaperHost=oldHost;wallpaperIcons=oldIcons;if(now>=wallpaperHealthLogAt){wallpaperHealthLogAt=now+60000;wallpaperHealthLog("no-visible-desktop-host");}return false;}}
  if(wallpaperWindow&&!IsWindow(wallpaperWindow))wallpaperWindow=nullptr;
  if(wallpaperWindow&&(GetParent(wallpaperWindow)!=wallpaperHost||!wallpaperUsableHost(wallpaperHost)||wallpaperCloaked(wallpaperWindow))){HWND old=wallpaperWindow;wallpaperWindow=nullptr;DestroyWindow(old);wallpaperHealthLog("reattach");}
  if(!wallpaperWindow&&!wallpaperCreate())return false;if(!wallpaperWindow)return false;
  WallpaperDpiScope hostDpi;
  RECT bounds=wallpaperBounds();int x=bounds.left,y=bounds.top,width=bounds.right-bounds.left,height=bounds.bottom-bounds.top;POINT pt={x,y};ScreenToClient(wallpaperHost,&pt);RECT rect={};GetWindowRect(wallpaperWindow,&rect);HWND previous=GetWindow(wallpaperWindow,GW_HWNDPREV);
  bool repair=oldHost!=wallpaperHost||oldIcons!=wallpaperIcons||!IsWindowVisible(wallpaperWindow)||rect.left!=x||rect.top!=y||rect.right-rect.left!=width||rect.bottom-rect.top!=height||(wallpaperIcons?previous!=wallpaperIcons:GetTopWindow(wallpaperHost)!=wallpaperWindow);
  if(repair){if(!SetWindowPos(wallpaperWindow,wallpaperIcons?wallpaperIcons:HWND_TOP,pt.x,pt.y,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW))return false;wallpaperHealthLog("visibility-or-placement-restored");}
  if(now>=wallpaperHealthLogAt){wallpaperHealthLogAt=now+60000;wallpaperHealthLog("heartbeat");}
 }
 if(!wallpaperWindow)return false;HDC dc=GetDC(wallpaperWindow);if(!dc)return false;SetStretchBltMode(dc,COLORONCOLOR);BOOL painted=EnumDisplayMonitors(nullptr,nullptr,wallpaperPaintMonitor,(LPARAM)dc);ReleaseDC(wallpaperWindow,dc);return painted!=FALSE;
}
extern "C" __declspec(dllexport) void Desktop_BackgroundSurfaceHide(){wallpaperSurfaceEnabled=false;if(wallpaperWindow)ShowWindow(wallpaperWindow,SW_HIDE);}
extern "C" __declspec(dllexport) int Desktop_BackgroundSurfaceMaintain(){return wallpaperMaintain();}
extern "C" __declspec(dllexport) int Desktop_BackgroundSurfaceFrame(int w,int h,const void*pixels){
 if(w<=0||h<=0||w*h>wallpaperFrameCapacity)return 0;
 wallpaperPixelWidth=w;wallpaperPixelHeight=h;wallpaperPixels.resize(w*h);memcpy(wallpaperPixels.data(),pixels,w*h*4);wallpaperSurfaceEnabled=true;return wallpaperMaintain(true);
}
extern "C" __declspec(dllexport) int Desktop_BackgroundSurfaceFaultTest(int mode){
 if(!getenv("DESKTOP_MANIA_BACKGROUND_TEST")||!getenv("DESKTOP_MANIA_BACKGROUND_SHARED_HOST_TEST")||!wallpaperWindow)return 0;
 if(mode==0)ShowWindow(wallpaperWindow,SW_HIDE);
 else if(mode==1)SetWindowPos(wallpaperWindow,HWND_BOTTOM,0,0,1,1,SWP_NOACTIVATE);
 else if(mode==2){HWND old=wallpaperHost;ShowWindow(old,SW_HIDE);wallpaperWindow=nullptr;wallpaperHost=wallpaperIcons=nullptr;wallpaperCreate();DestroyWindow(old);}
 else if(mode==3)SetParent(wallpaperWindow,nullptr);
 wallpaperHealthAt=0;return 1;
}
extern "C" __declspec(dllexport) int Desktop_BackgroundSurfaceStatus(){RECT r={};if(!wallpaperWindow||!IsWindow(wallpaperWindow)||!IsWindowVisible(wallpaperWindow)||!IsWindowVisible(wallpaperHost)||GetParent(wallpaperWindow)!=wallpaperHost||wallpaperCloaked(wallpaperWindow))return 0;GetWindowRect(wallpaperWindow,&r);RECT bounds=wallpaperBounds();return EqualRect(&r,&bounds);}

extern "C" __declspec(dllexport) uintptr_t Desktop_BackgroundSurfaceWindow(){return (uintptr_t)wallpaperWindow;}

extern "C" __declspec(dllexport) int Desktop_BackgroundSurfaceRecoverTest(){
    if(!getenv("DESKTOP_MANIA_BACKGROUND_TEST")||!getenv("DESKTOP_MANIA_BACKGROUND_SHARED_HOST_TEST")||!wallpaperWindow)return 0;
    HWND old=wallpaperWindow;DestroyWindow(wallpaperHost);wallpaperHost=wallpaperIcons=nullptr;
    return !IsWindow(old);
}

extern "C" __declspec(dllexport) void Desktop_BackgroundSoakStep(){if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")){for(int n=0;n<DRAWGROUP_COUNT;n++)drawGroups[n].entityCount=0;ProcessParallaxAutoScroll();}}

#include "desktop-native-boss-engine.inc"
#include "desktop-startup-engine.inc"

extern "C" __declspec(dllexport) void Desktop_BackgroundSurfaceAlpha(int alpha){
 alpha=std::max(0,std::min(255,alpha));if(alpha==wallpaperSurfaceAlpha)return;wallpaperSurfaceAlpha=alpha;if(!wallpaperWindow)return;
 if(alpha==255&&!wallpaperIcons){SetWindowLongPtr(wallpaperWindow,GWL_EXSTYLE,GetWindowLongPtr(wallpaperWindow,GWL_EXSTYLE)&~(LONG_PTR)WS_EX_LAYERED);return;}
 SetWindowLongPtr(wallpaperWindow,GWL_EXSTYLE,GetWindowLongPtr(wallpaperWindow,GWL_EXSTYLE)|WS_EX_LAYERED);
 SetLayeredWindowAttributes(wallpaperWindow,0,(BYTE)std::max(0,std::min(255,alpha)),LWA_ALPHA);
}

extern "C" __declspec(dllexport) int Desktop_BackgroundSurfaceOpacity(){return wallpaperSurfaceAlpha;}

extern "C" __declspec(dllexport) void Desktop_BackgroundSurfaceBounds(int x,int y,int w,int h){if(w<=0||h<=0)return;wallpaperDisplayBounds={x,y,x+w,y+h};wallpaperDisplayLimited=true;}
