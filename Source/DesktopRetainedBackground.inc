static void retained19Timer(void);
static BOOL CALLBACK backgroundCloseGameUI(HWND h,LPARAM unused){DWORD pid=0;GetWindowThreadProcessId(h,&pid);if(pid!=GetCurrentProcessId()||h==overlay||h==engineWindow)return TRUE;char name[96]={0};GetClassNameA(h,name,sizeof(name));if(!strcmp(name,"DesktopManiaDummyTab")||!strcmp(name,"WindowsManiaVideoVolume")||!strcmp(name,"WindowsManiaYouTubeLink")||!strcmp(name,"WindowsManiaControlBindings"))PostMessageA(h,WM_CLOSE,0,0);return TRUE;}
static int backgroundTryRetain(void){
 if(backgroundOnly||backgroundExitForced||!keepBackgroundAfterExit||!backgroundEnabled||!backgroundProcess||WaitForSingleObject(backgroundProcess,0)!=WAIT_TIMEOUT||!overlay)return 0;
 void(*park)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SetBackgroundOnly");if(!park)return 0;
 setGameplayPaused(0);stopRandomSpawns(-1);removeBosses();removeOpponent();dragging=terrainDragging=editorWaterDragging=0;releaseGameCapture();
 for(int n=0;n<16;n++)originalStopChannel(n);hudShowAll(0);if(terrainWindow)ShowWindow(terrainWindow,SW_HIDE);EnumWindows(backgroundCloseGameUI,0);
 backgroundOnly=1;lifecycleMode=4;KillTimer(overlay,25003);UnregisterHotKey(overlay,1);SetWindowLongPtrA(overlay,GWL_EXSTYLE,GetWindowLongPtrA(overlay,GWL_EXSTYLE)|WS_EX_TRANSPARENT);SetLayeredWindowAttributes(overlay,0,0,LWA_ALPHA);SetPropA(overlay,"WindowsManiaBackgroundOnly",(HANDLE)1);lifecycleBackgroundAlpha(255);
 backgroundRetainedEvent=CreateEventA(NULL,TRUE,FALSE,"Local\\WindowsManiaRetainedBackground");if(backgroundRetainedEvent)ResetEvent(backgroundRetainedEvent);
 snprintf(tray.szTip,sizeof(tray.szTip),"Windows Mania background - right-click to close");Shell_NotifyIconA(NIM_MODIFY,&tray);SetTimer(overlay,25005,16,NULL);park(1);logLine("BACKGROUND19 retained; gameplay stopped; tray and Ctrl+Alt+F12 close it");return 1;
}
static void backgroundOnlyTick(void){if(!backgroundOnly)return;if(backgroundRetainedEvent&&WaitForSingleObject(backgroundRetainedEvent,0)==WAIT_OBJECT_0){backgroundExitForced=1;quitNow();return;}backgroundRotate();retained19Timer();}
static void backgroundOnlyMenu(void){HMENU m=CreatePopupMenu();AppendMenuA(m,MF_STRING|MF_GRAYED,0,"Windows Mania background");AppendMenuA(m,MF_SEPARATOR,0,NULL);AppendMenuA(m,MF_STRING,27600,"Close background\tCtrl+Alt+F12");POINT point;GetCursorPos(&point);SetForegroundWindow(overlay);int selected=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,point.x,point.y,0,overlay,NULL);DestroyMenu(m);PostMessageA(overlay,WM_NULL,0,0);if(selected==27600){backgroundExitForced=1;quitNow();}}
