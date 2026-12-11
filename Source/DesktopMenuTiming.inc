// The popup's modal loop still dispatches posted messages to the overlay.
// A waitable timer requests frames on the 60 Hz clock without busy waiting.
static HANDLE menuClockThread,menuClockStopEvent,menuClockTimer;
static HWND menuClockWindow;static volatile LONG menuClockPending;
static int menuTestDelay,menuTestFrames,menuTestPendingOK=1;
static void menuClockFrame(void){
 // Posted messages outrank mouse input and WM_TIMER in a native menu loop.
 // Keep the request outstanding through the entire frame, and yield when
 // Windows has input/timers waiting instead of starting another costly frame.
 if(menuOpen&&!(HIWORD(GetQueueStatus(QS_INPUT|QS_TIMER))&(QS_INPUT|QS_TIMER))){
  static int(*advance)(void);if(!advance)advance=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EngineModalFrame");
  if(testMode&&menuTestDelay){Sleep(menuTestDelay);menuTestPendingOK&=InterlockedCompareExchange(&menuClockPending,1,1)==1;menuTestFrames++;}
  if(advance)advance();
 }
 InterlockedExchange(&menuClockPending,0);
}
static DWORD WINAPI menuClockRun(void*unused){
 LARGE_INTEGER frequency,now;QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&now);double step=frequency.QuadPart/60.0,next=now.QuadPart+step;HANDLE handles[2]={menuClockStopEvent,menuClockTimer};
 for(;;){QueryPerformanceCounter(&now);if(now.QuadPart-next>step*3)next=now.QuadPart+step;double ticks=MAX(1.0,next-now.QuadPart);LARGE_INTEGER due;due.QuadPart=-(LONGLONG)ceil(ticks*10000000.0/frequency.QuadPart);if(!SetWaitableTimer(menuClockTimer,&due,0,NULL,NULL,FALSE))break;DWORD result=WaitForMultipleObjects(2,handles,FALSE,INFINITE);if(result!=WAIT_OBJECT_0+1)break;if(!InterlockedExchange(&menuClockPending,1)&&!PostMessageA(menuClockWindow,WM_APP+84,0,0))InterlockedExchange(&menuClockPending,0);next+=step;}
 return 0;
}
static void menuClockStop(void){
 if(menuClockThread){SetEvent(menuClockStopEvent);if(WaitForSingleObject(menuClockThread,1000)!=WAIT_OBJECT_0)return;CloseHandle(menuClockThread);menuClockThread=NULL;}
 if(menuClockTimer){CloseHandle(menuClockTimer);menuClockTimer=NULL;}if(menuClockStopEvent){CloseHandle(menuClockStopEvent);menuClockStopEvent=NULL;}MSG stale;while(PeekMessageA(&stale,overlay,WM_APP+84,WM_APP+84,PM_REMOVE)){}InterlockedExchange(&menuClockPending,0);
}
static int menuClockStart(void){
 if(testMode&&getenv("DESKTOP_MANIA_REFERENCE_MENU"))return 0;menuClockStop();if(menuClockThread)return 0;menuClockStopEvent=CreateEventA(NULL,TRUE,FALSE,NULL);menuClockTimer=CreateWaitableTimerExA(NULL,NULL,2,TIMER_ALL_ACCESS);if(!menuClockTimer)menuClockTimer=CreateWaitableTimerA(NULL,FALSE,NULL);if(!menuClockStopEvent||!menuClockTimer){menuClockStop();return 0;}menuClockWindow=overlay;menuClockThread=CreateThread(NULL,0,menuClockRun,NULL,0,NULL);if(!menuClockThread){menuClockStop();return 0;}return 1;
}
static void menuClockChecks(void){
 DWORD before=0,after=0;GetProcessHandleCount(GetCurrentProcess(),&before);int ok=1;for(int n=0;n<30;n++){ok&=menuClockStart();menuClockStop();ok&=!menuClockThread&&!menuClockStopEvent&&!menuClockTimer;}GetProcessHandleCount(GetCurrentProcess(),&after);char line[180];snprintf(line,sizeof(line),"MENU CLOCK CHECK passed=%d repeatedOpenClose=30 handlesBefore=%lu handlesAfter=%lu",ok&&after<=before+2,before,after);logLine(line);
}
