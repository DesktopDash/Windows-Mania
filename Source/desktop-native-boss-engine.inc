#include "DesktopNativeBoss.h"
static NativeBossBridge*nativeBossRenderBridge;
extern "C" bool Desktop_NativeBossEnded(){return nativeBossRenderBridge&&(nativeBossRenderBridge->won||nativeBossRenderBridge->lost);}
extern "C" void Desktop_NativeBossPresent(){
 const char*id=getenv("DESKTOP_MANIA_NATIVE_BOSS");if(!id)return;
 static HANDLE parent;static bool parentOpened;if(!parentOpened){parentOpened=true;parent=OpenProcess(SYNCHRONIZE,FALSE,strtoul(id,nullptr,10));}
 if(parent&&WaitForSingleObject(parent,0)==WAIT_OBJECT_0){ExitProcess(0);return;}
 if(!nativeBossRenderBridge){char name[96];snprintf(name,sizeof(name),"Local\\DesktopManiaNativeBoss_%s",id);HANDLE map=OpenFileMappingA(FILE_MAP_ALL_ACCESS,FALSE,name);if(map)nativeBossRenderBridge=(NativeBossBridge*)MapViewOfFile(map,FILE_MAP_ALL_ACCESS,0,0,0);}
 auto*b=nativeBossRenderBridge;if(!b||!b->ready)return;int w=screens[0].size.x,h=screens[0].size.y;if(w<=0||h<=0||w*h>NATIVE_BOSS_CAPACITY)return;
 int back=1-b->front;for(int y=0;y<h;y++)memcpy(b->pixels[back]+y*w,screens[0].frameBuffer+y*screens[0].pitch,w*2);b->width=w;b->height=h;b->viewX=screens[0].position.x;b->viewY=screens[0].position.y;MemoryBarrier();b->front=back;InterlockedIncrement((LONG*)&b->sequence);
}

extern "C" __declspec(dllexport) void Desktop_NativeBossSize(int screen,int w,int h){SetScreenSize(screen,w,h);cameraCount=0;AddCamera(&screens[screen].position,TO_FIXED(w/2),TO_FIXED(h/2),false);}

extern "C" __declspec(dllexport) void Desktop_NativeBossCull(){static Vector2 center;center={screens[0].position.x+screens[0].center.x,screens[0].position.y+screens[0].center.y};cameraCount=0;AddCamera(&center,TO_FIXED(screens[0].center.x),TO_FIXED(screens[0].center.y),false);}
