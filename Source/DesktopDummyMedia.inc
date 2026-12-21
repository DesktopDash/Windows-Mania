// All media APIs run on the owning dummy-tab UI thread, not the game loop.
static void*(*dummyMediaCreateAPI)(HWND);
static int(*dummyMediaChooseAPI)(void*),(*dummyMediaStatusAPI)(void*);
static void(*dummyMediaLayoutAPI)(void*,int,int,int,COLORREF,int),(*dummyMediaCommandAPI)(void*,int),(*dummyMediaDestroyAPI)(void*);
static INIT_ONCE dummyMediaBindOnce=INIT_ONCE_STATIC_INIT;
static BOOL CALLBACK dummyMediaBind(PINIT_ONCE once,PVOID param,PVOID*context){HMODULE module=GetModuleHandle(NULL);dummyMediaCreateAPI=(void*)GetProcAddress(module,"Desktop_DummyMediaCreate");dummyMediaChooseAPI=(void*)GetProcAddress(module,"Desktop_DummyMediaChoose");dummyMediaStatusAPI=(void*)GetProcAddress(module,"Desktop_DummyMediaStatus");dummyMediaLayoutAPI=(void*)GetProcAddress(module,"Desktop_DummyMediaLayout");dummyMediaCommandAPI=(void*)GetProcAddress(module,"Desktop_DummyMediaCommand");dummyMediaDestroyAPI=(void*)GetProcAddress(module,"Desktop_DummyMediaDestroy");return TRUE;}
static void dummyMediaSync(HWND h,DummyTabStyle*s){if(!s||!s->media||!dummyMediaLayoutAPI)return;RECT r;GetClientRect(h,&r);POINT top={0,dummyBar(s)};ClientToScreen(h,&top);RECT content={top.x,top.y,top.x+r.right,top.y+MAX(0,r.bottom-dummyBar(s))};int visible=IsWindowVisible(h)&&!IsIconic(h)&&MonitorFromRect(&content,MONITOR_DEFAULTTONULL)!=NULL;dummyMediaLayoutAPI(s->media,dummyBar(s),r.right,r.bottom,dummyBodyColor(s),visible);}
static int dummyMediaEnsure(HWND h,DummyTabStyle*s){InitOnceExecuteOnce(&dummyMediaBindOnce,dummyMediaBind,NULL,NULL);if(!s->media&&dummyMediaCreateAPI)s->media=dummyMediaCreateAPI(h);dummyMediaSync(h,s);return s->media!=NULL;}
static void dummyMediaAppend(HMENU root,DummyTabStyle*s){
 InitOnceExecuteOnce(&dummyMediaBindOnce,dummyMediaBind,NULL,NULL);int status=s->media&&dummyMediaStatusAPI?dummyMediaStatusAPI(s->media):0,kind=status&15;HMENU media=CreatePopupMenu(),video=CreatePopupMenu();AppendMenuA(media,MF_STRING,40,"Open file on PC...");AppendMenuA(media,MF_STRING,46,"YouTube link...");AppendMenuA(media,MF_SEPARATOR,0,NULL);AppendMenuA(media,MF_STRING|(kind>=2?0:MF_GRAYED),41,status&16?"Play":"Pause");AppendMenuA(video,MF_STRING,44,"Volume...");AppendMenuA(video,MF_STRING|(status&32?MF_CHECKED:0),42,"Mute");AppendMenuA(video,MF_STRING|(status&64?MF_CHECKED:0),45,"Loop");AppendMenuA(media,MF_POPUP|(kind>=3?0:MF_GRAYED),(UINT_PTR)video,"Video settings");AppendMenuA(media,MF_STRING|(kind?0:MF_GRAYED),43,"Remove media");AppendMenuA(root,MF_POPUP,(UINT_PTR)media,"Media");
}
static int dummyMediaCommand(HWND h,DummyTabStyle*s,int command){
 if(command<40||command>46)return 0;if(command==40){if(!dummyMediaEnsure(h,s)||!dummyMediaChooseAPI){MessageBoxA(h,"Media playback is unavailable in this build.","Windows Mania media",MB_OK|MB_ICONINFORMATION);return 1;}dummyMediaChooseAPI(s->media);dummyMediaSync(h,s);}
 else if(command==46){if(dummyMediaEnsure(h,s)){int(*youtube)(void*,const wchar_t*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_DummyMediaYouTube");if(youtube)youtube(s->media,NULL);dummyMediaSync(h,s);}}
 else if(s->media&&dummyMediaCommandAPI)dummyMediaCommandAPI(s->media,command==41?0:command==42?1:command==43?2:command==44?4:3);return 1;
}
static void dummyMediaDestroy(DummyTabStyle*s){if(s&&s->media&&dummyMediaDestroyAPI){dummyMediaDestroyAPI(s->media);s->media=NULL;}}
static void dummyMediaGlobalSound(int enabled){static void(*set)(int);if(!set)set=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_DummyMediaGlobalSound");if(set)set(enabled);}
