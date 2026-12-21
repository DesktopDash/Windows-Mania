// Reorder only our visual surfaces; never activate or modify the focused app.
// Popup menus and game dialogs outrank every game visual, independently of
// the optional behind-focused-window preference. EnumWindows is top to bottom;
// anchoring below the lowest popup also leaves every submenu above the scene.
static BOOL CALLBACK presentationMenuWindow(HWND h,LPARAM data){
 DWORD process=0;GetWindowThreadProcessId(h,&process);if(process!=GetCurrentProcessId()||!IsWindowVisible(h))return TRUE;
 char name[96]={0};GetClassNameA(h,name,sizeof(name));
 HWND*anchors=(HWND*)data;
 if(!strcmp(name,"#32768"))anchors[0]=h;
 else if(!strcmp(name,"WindowsManiaDesktopFloors")||!strcmp(name,"WindowsManiaSpawnVariants")||!strcmp(name,"WindowsManiaGameScale")||!strcmp(name,"WindowsManiaRandomSpawn")||!strcmp(name,"DesktopManiaInformation")||!strcmp(name,"#32770")||!strcmp(name,"WindowsManiaVideoVolume")||!strcmp(name,"WindowsManiaYouTubeLink")||!strcmp(name,"WindowsManiaControlBindings"))anchors[1]=h;
 return TRUE;
}
static HWND presentationMenuAnchor(void){HWND anchors[2]={0};EnumWindows(presentationMenuWindow,(LPARAM)anchors);return anchors[0]?anchors[0]:anchors[1];}
static HWND presentationAnchor(void){
 HWND menuAnchor=presentationMenuAnchor();if(menuAnchor)return menuAnchor;
 if(!behindFocusedWindow||menuOpen)return NULL;
 HWND h=GetAncestor(GetForegroundWindow(),GA_ROOT);char name[128]={0};
 if(!h||presentationWindow(h)||hudOwnWindow(h)||h==engineWindow)return NULL;
 GetClassNameA(h,name,sizeof(name));
 if(!strcmp(name,"Progman")||!strcmp(name,"WorkerW")||!strcmp(name,"Shell_TrayWnd")||!strcmp(name,"Shell_SecondaryTrayWnd"))return NULL;
 return h;
}
static void applyPresentationOrder(HWND anchor){
 HWND windows[132+DESKTOP_PARTY_COUNT];int count=0;for(int i=0;i<DESKTOP_PARTY_COUNT;i++)if(hudPartyWindows[i])windows[count++]=hudPartyWindows[i];
 for(int i=1;i<spriteWindowCount;i++)if(spriteWindows[i])windows[count++]=spriteWindows[i];
 if(overlay)windows[count++]=overlay;if(terrainWindow)windows[count++]=terrainWindow;
 UINT flags=SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER;
 if(anchor&&!(GetWindowLongPtr(anchor,GWL_EXSTYLE)&WS_EX_TOPMOST)){if(overlay)SetWindowPos(overlay,HWND_NOTOPMOST,0,0,0,0,flags);for(int i=0;i<count;i++)SetWindowPos(windows[i],HWND_NOTOPMOST,0,0,0,0,flags);}
 HWND after=anchor?anchor:HWND_TOPMOST;
 for(int i=0;i<count;i++){SetWindowPos(windows[i],after,0,0,0,0,flags);after=windows[i];}
}
static void updatePresentationOrder(void){
 static HWND lastAnchor;static uintptr_t lastState;HWND anchor=presentationAnchor();
 if(menuOpen&&!anchor){presentationOrderDirty=1;return;}
 uintptr_t state=(uintptr_t)hudWindow^(uintptr_t)terrainWindow^(uintptr_t)overlay;
 for(int i=1;i<DESKTOP_PARTY_COUNT;i++)state=state*33+(uintptr_t)hudPartyWindows[i];
 for(int i=1;i<spriteWindowCount;i++)state=state*33+(uintptr_t)spriteWindows[i]+IsWindowVisible(spriteWindows[i]);
 if(menuOpen||presentationOrderDirty||anchor!=lastAnchor||state!=lastState){applyPresentationOrder(anchor);lastAnchor=anchor;lastState=state;presentationOrderDirty=0;}
}

static void presentationOrderChecks(void){
 HWND foreground=GetForegroundWindow();HWND anchor=CreateWindowExA(0,"STATIC","Windows Mania layering test",WS_POPUP,-32000,-32000,10,10,NULL,NULL,GetModuleHandle(NULL),NULL);
 applyPresentationOrder(anchor);int ok=anchor!=NULL,count=0;
 for(HWND h=GetWindow(anchor,GW_HWNDNEXT);h;h=GetWindow(h,GW_HWNDNEXT))if((presentationWindow(h)&&h!=focusWindow)||hudOwnWindow(h))count++;
 int expected=(overlay!=NULL)+(terrainWindow!=NULL)+hudWindowCount();for(int i=1;i<spriteWindowCount;i++)expected+=spriteWindows[i]!=NULL;
 ok&=count==expected;ok&=!(GetWindowLongPtr(overlay,GWL_EXSTYLE)&WS_EX_TOPMOST);ok&=GetForegroundWindow()==foreground;
 applyPresentationOrder(NULL);ok&=(GetWindowLongPtr(overlay,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0;DestroyWindow(anchor);presentationOrderDirty=1;
 char line[128];snprintf(line,sizeof(line),"LAYERING passed=%d behind=%d expected=%d foregroundPreserved=%d",ok,count,expected,GetForegroundWindow()==foreground);logLine(line);
}

static int presentationBelow(HWND anchor){
 int count=0;for(HWND h=GetWindow(anchor,GW_HWNDNEXT);h;h=GetWindow(h,GW_HWNDNEXT))if((presentationWindow(h)&&h!=focusWindow)||hudOwnWindow(h))count++;
 int expected=(overlay!=NULL)+(terrainWindow!=NULL)+hudWindowCount();for(int i=1;i<spriteWindowCount;i++)expected+=spriteWindows[i]!=NULL;
 return count==expected;
}
static void presentationMenuChecks(void){
 HWND foreground=GetForegroundWindow();int oldOption=behindFocusedWindow,oldMenu=menuOpen;int ok=1;
 HWND root=CreateWindowExA(WS_EX_TOPMOST|WS_EX_NOACTIVATE,"STATIC","Menu priority fixture",WS_POPUP,-32000,-32000,10,10,NULL,NULL,GetModuleHandle(NULL),NULL);
 HWND sub=CreateWindowExA(WS_EX_TOPMOST|WS_EX_NOACTIVATE,"STATIC","Submenu priority fixture",WS_POPUP,-32000,-32000,10,10,NULL,NULL,GetModuleHandle(NULL),NULL);
 for(int option=0;option<2;option++){
  behindFocusedWindow=option;menuOpen=1;applyPresentationOrder(root);ok&=presentationBelow(root)&&presentationBelow(sub);
  // A new or newly shown sprite surface must not cross either menu level.
  presentationOrderDirty=1;applyPresentationOrder(root);ok&=presentationBelow(root)&&presentationBelow(sub);
 }
 menuOpen=oldMenu;behindFocusedWindow=oldOption;DestroyWindow(sub);DestroyWindow(root);applyPresentationOrder(NULL);presentationOrderDirty=1;
 ok&=GetForegroundWindow()==foreground;char line[120];snprintf(line,sizeof(line),"MENU LAYERING passed=%d levels=2 focusOptions=2 foregroundPreserved=%d",ok,GetForegroundWindow()==foreground);logLine(line);
}
