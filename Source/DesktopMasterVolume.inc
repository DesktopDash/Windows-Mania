// A final mixer gain, independent of channel levels, music fades and mute flags.
static int masterVolumePercent=100;
static HWND masterVolumeWindow,masterVolumeTrack,masterVolumeLabel;
static void masterVolumeApply(int percent,int persist){
 masterVolumePercent=CLAMP(percent,0,100);
 static void(*engine)(int),(*media)(int);
 if(!engine)engine=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SetMasterVolume");
 if(!media)media=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_DummyMediaMasterVolume");
 if(engine)engine(masterVolumePercent);if(media)media(masterVolumePercent);
 if(masterVolumeLabel){char value[20];snprintf(value,sizeof(value),"%d%%",masterVolumePercent);SetWindowTextA(masterVolumeLabel,value);}
 if(persist)saveInteger("MasterVolume",masterVolumePercent);
}
static int masterVolumeFocused(void){HWND focus=GetForegroundWindow();return masterVolumeWindow&&(focus==masterVolumeWindow||IsChild(masterVolumeWindow,focus));}
static LRESULT CALLBACK masterVolumeProc(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_VSCROLL&&(HWND)l==masterVolumeTrack){int event=LOWORD(w);masterVolumeApply(100-(int)SendMessageA(masterVolumeTrack,TBM_GETPOS,0,0),event!=TB_THUMBTRACK);return 0;}
 if(msg==WM_COMMAND&&LOWORD(w)==IDOK){DestroyWindow(h);return 0;}
 if(msg==WM_ACTIVATE&&LOWORD(w)==WA_INACTIVE){DestroyWindow(h);return 0;}
 if(msg==WM_CLOSE){DestroyWindow(h);return 0;}
 if(msg==WM_DESTROY){masterVolumeApply(masterVolumePercent,1);masterVolumeWindow=masterVolumeTrack=masterVolumeLabel=NULL;return 0;}
 return DefWindowProcA(h,msg,w,l);
}
static void showMasterVolume(void){
 if(IsWindow(masterVolumeWindow)){SetForegroundWindow(masterVolumeWindow);return;}
 INITCOMMONCONTROLSEX controls={sizeof(controls),ICC_BAR_CLASSES};InitCommonControlsEx(&controls);
 WNDCLASSA cls={0};cls.hInstance=GetModuleHandle(NULL);cls.lpfnWndProc=masterVolumeProc;cls.lpszClassName="WindowsManiaMasterVolume";cls.hCursor=LoadCursor(NULL,IDC_ARROW);cls.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);RegisterClassA(&cls);
 POINT cursor;GetCursorPos(&cursor);MONITORINFO monitor={sizeof(monitor)};GetMonitorInfoA(MonitorFromPoint(cursor,MONITOR_DEFAULTTONEAREST),&monitor);
 UINT(WINAPI*dpiForWindow)(HWND)=(void*)GetProcAddress(GetModuleHandleA("user32.dll"),"GetDpiForWindow");int dpi=dpiForWindow?dpiForWindow(overlay):96;if(!dpi)dpi=96;
#define MV_PX(n) MulDiv(n,dpi,96)
 int width=MV_PX(210),height=MV_PX(325),x=CLAMP(cursor.x-width/2,monitor.rcWork.left,MAX(monitor.rcWork.left,monitor.rcWork.right-width)),y=CLAMP(cursor.y-height/2,monitor.rcWork.top,MAX(monitor.rcWork.top,monitor.rcWork.bottom-height));
 masterVolumeWindow=CreateWindowExA(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,cls.lpszClassName,"Master volume",WS_CAPTION|WS_SYSMENU,x,y,width,height,overlay,NULL,cls.hInstance,NULL);if(!masterVolumeWindow)return;
 masterVolumeLabel=CreateWindowExA(0,"STATIC","",WS_CHILD|WS_VISIBLE|SS_CENTER,MV_PX(10),MV_PX(10),MV_PX(170),MV_PX(22),masterVolumeWindow,NULL,cls.hInstance,NULL);
 masterVolumeTrack=CreateWindowExA(0,TRACKBAR_CLASSA,"Master volume",WS_CHILD|WS_VISIBLE|WS_TABSTOP|TBS_VERT|TBS_AUTOTICKS,MV_PX(62),MV_PX(38),MV_PX(70),MV_PX(184),masterVolumeWindow,(HMENU)(INT_PTR)100,cls.hInstance,NULL);
 SendMessageA(masterVolumeTrack,TBM_SETRANGE,TRUE,MAKELONG(0,100));SendMessageA(masterVolumeTrack,TBM_SETTICFREQ,10,0);SendMessageA(masterVolumeTrack,TBM_SETPAGESIZE,0,5);SendMessageA(masterVolumeTrack,TBM_SETPOS,TRUE,100-masterVolumePercent);
 HWND button=CreateWindowExA(0,"BUTTON","Done",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,MV_PX(56),MV_PX(238),MV_PX(90),MV_PX(27),masterVolumeWindow,(HMENU)(INT_PTR)IDOK,cls.hInstance,NULL);
 HFONT font=(HFONT)GetStockObject(DEFAULT_GUI_FONT);SendMessageA(masterVolumeLabel,WM_SETFONT,(WPARAM)font,TRUE);SendMessageA(button,WM_SETFONT,(WPARAM)font,TRUE);masterVolumeApply(masterVolumePercent,0);ShowWindow(masterVolumeWindow,SW_SHOW);SetForegroundWindow(masterVolumeWindow);SetFocus(masterVolumeTrack);
#undef MV_PX
}
