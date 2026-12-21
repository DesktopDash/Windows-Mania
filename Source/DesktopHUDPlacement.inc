// HUD coordinates are physical desktop pixels, independent of gameplay scale.
typedef struct {char device[40];int corner,x,y,placed;} DesktopHUDPlacement;
static DesktopHUDPlacement hudPlacements[DESKTOP_PARTY_COUNT];
static HWND hudPartyWindows[DESKTOP_PARTY_COUNT];
static unsigned hudShownMask;
static int hudSeparate,hudDraggable,hudDragging=-1;static POINT hudDragOffset;
static int hudOwnWindow(HWND h){if(!h)return 0;for(int i=0;i<DESKTOP_PARTY_COUNT;i++)if(hudPartyWindows[i]==h)return 1;return 0;}
static int hudWindowCount(void){int n=0;for(int i=0;i<DESKTOP_PARTY_COUNT;i++)n+=hudPartyWindows[i]!=NULL;return n;}
static void hudSetVisible(int slot,int show){unsigned bit=1u<<slot;if(hudPartyWindows[slot]&&!!(hudShownMask&bit)!=!!show){ShowWindow(hudPartyWindows[slot],show?SW_SHOWNOACTIVATE:SW_HIDE);hudShownMask=show?hudShownMask|bit:hudShownMask&~bit;}}
static void hudShowAll(int show){for(int i=0;i<DESKTOP_PARTY_COUNT;i++)hudSetVisible(i,show&&i==0);}
static void hudPlacementSave(int slot){
 if(testMode)return;DesktopHUDPlacement*p=&hudPlacements[slot];char key[64],text[40];
 #define HUD_SAVE_INT(name,value) snprintf(key,sizeof(key),"HUD%d" name,slot+1);snprintf(text,sizeof(text),"%d",value);WritePrivateProfileStringA("Desktop",key,text,settingsFile)
 HUD_SAVE_INT("Corner",p->corner);HUD_SAVE_INT("X",p->x);HUD_SAVE_INT("Y",p->y);HUD_SAVE_INT("Placed",p->placed);saveOption("HUDDraggable",hudDraggable);
 snprintf(key,sizeof(key),"HUD%dMonitor",slot+1);WritePrivateProfileStringA("Desktop",key,p->device,settingsFile);
 #undef HUD_SAVE_INT
}
static void hudPlacementLoad(void){
 hudSeparate=GetPrivateProfileIntA("Desktop","HUDSeparate",0,settingsFile)!=0;
 int legacyDraggable=0;
 for(int i=0;i<DESKTOP_PARTY_COUNT;i++){DesktopHUDPlacement*p=&hudPlacements[i];char key[64];
 #define HUD_LOAD_INT(name,defaultValue) (snprintf(key,sizeof(key),"HUD%d" name,i+1),GetPrivateProfileIntA("Desktop",key,defaultValue,settingsFile))
 p->corner=CLAMP(HUD_LOAD_INT("Corner",0),0,4);legacyDraggable|=HUD_LOAD_INT("Draggable",0)!=0;p->x=HUD_LOAD_INT("X",0);p->y=HUD_LOAD_INT("Y",0);p->placed=HUD_LOAD_INT("Placed",0)!=0;
 snprintf(key,sizeof(key),"HUD%dMonitor",i+1);GetPrivateProfileStringA("Desktop",key,"",p->device,sizeof(p->device),settingsFile);
 #undef HUD_LOAD_INT
 }
 hudDraggable=GetPrivateProfileIntA("Desktop","HUDDraggable",legacyDraggable,settingsFile)!=0;
}
static RECT hudWorkArea(int slot){
 DesktopHUDPlacement*p=&hudPlacements[slot];DesktopDisplay*d=&desktopDisplays[desktopDisplayReference];
 for(int i=0;i<desktopDisplayCount;i++)if(!strcmp(p->device,desktopDisplays[i].device)){d=&desktopDisplays[i];break;}
 MONITORINFO info={sizeof(info)};if(d->handle&&GetMonitorInfo(d->handle,&info))return info.rcWork;return d->rect;
}
static POINT hudPlacementPoint(int slot,RECT work,int width,int height){
 DesktopHUDPlacement*p=&hudPlacements[slot];int right=MAX(work.left,work.right-width),bottom=MAX(work.top,work.bottom-height);
 POINT at={(p->corner&1)?work.left+12:right-12,(p->corner&2)?bottom-12:work.top+12};
 if(p->corner==4)at.x=work.left+(work.right-work.left-width)/2;
 if(hudDraggable&&p->placed){at.x=p->x;at.y=p->y;}
 at.x=CLAMP(at.x,work.left,right);at.y=CLAMP(at.y,work.top,bottom);return at;
}
static void hudPlacementPlayerMenu(HMENU root,int i){
 const char*corners[]={"Top right","Top left","Bottom right","Bottom left","Top middle"};
 HMENU entry=CreatePopupMenu(),monitors=CreatePopupMenu(),positions=CreatePopupMenu();DesktopHUDPlacement*p=&hudPlacements[i];char label[48];
 AppendMenuA(monitors,MF_STRING|(!p->device[0]?MF_CHECKED:0),27200+i*40,"Primary display");
 for(int n=0;n<desktopDisplayCount;n++)AppendMenuA(monitors,MF_STRING|(!strcmp(p->device,desktopDisplays[n].device)?MF_CHECKED:0),27201+i*40+n,desktopDisplays[n].label);
 for(int n=0;n<5;n++)AppendMenuA(positions,MF_STRING|(p->corner==n?MF_CHECKED:0),27110+i*10+n,corners[n]);
 AppendMenuA(entry,MF_POPUP,(UINT_PTR)monitors,"Monitor");AppendMenuA(entry,MF_POPUP,(UINT_PTR)positions,"Position");
 snprintf(label,sizeof(label),i?"Player %d":hudSeparate?"Player 1":"Combined HUD",i+1);AppendMenuA(root,MF_POPUP,(UINT_PTR)entry,label);
}
static void hudPlacementSyncPlayers(HMENU root){
 int wanted=3+(hudSeparate?DESKTOP_PARTY_COUNT:1);
 while(GetMenuItemCount(root)>wanted)DeleteMenu(root,GetMenuItemCount(root)-1,MF_BYPOSITION);
 for(int i=GetMenuItemCount(root)-3;i<(hudSeparate?DESKTOP_PARTY_COUNT:1);i++)hudPlacementPlayerMenu(root,i);
 MENUITEMINFOA label={0};label.cbSize=sizeof(label);label.fMask=MIIM_STRING;label.dwTypeData=hudSeparate?"Player 1":"Combined HUD";SetMenuItemInfoA(root,3,TRUE,&label);
}
static void hudPlacementMenu(HMENU visuals){
 HMENU root=CreatePopupMenu();AppendMenuA(root,MF_STRING|(hudSeparate?MF_CHECKED:0),27100,"Separate multiplayer HUDs");
 AppendMenuA(root,MF_STRING|(hudDraggable?MF_CHECKED:0),27101,"Draggable");AppendMenuA(root,MF_SEPARATOR,0,NULL);
 hudPlacementSyncPlayers(root);AppendMenuA(visuals,MF_POPUP,(UINT_PTR)root,"HUD placement");
}
static int hudPlacementCommand(int command){
 if(command==27100){hudSeparate=!hudSeparate;saveOption("HUDSeparate",hudSeparate);hudShowAll(0);presentationOrderDirty=1;return 1;}
 if(command==27101){hudDraggable=!hudDraggable;saveOption("HUDDraggable",hudDraggable);if(!hudDraggable&&hudOwnWindow(GetCapture()))ReleaseCapture();return 1;}
 if(command>=27110&&command<27110+DESKTOP_PARTY_COUNT*10){int slot=(command-27110)/10,choice=(command-27110)%10;if(choice>4)return 0;DesktopHUDPlacement*p=&hudPlacements[slot];p->corner=choice;p->placed=0;hudPlacementSave(slot);return 1;}
 if(command>=27200&&command<27200+DESKTOP_PARTY_COUNT*40){int slot=(command-27200)/40,choice=(command-27200)%40;if(choice>desktopDisplayCount)return 0;DesktopHUDPlacement*p=&hudPlacements[slot];snprintf(p->device,sizeof(p->device),"%s",choice?desktopDisplays[choice-1].device:"");p->placed=0;hudPlacementSave(slot);return 1;}return 0;
}
static int hudPlacementMouse(HWND h,UINT message){
 int slot=-1;for(int i=0;i<DESKTOP_PARTY_COUNT;i++)if(hudPartyWindows[i]==h)slot=i;
 if(slot<0)return 0;DesktopHUDPlacement*p=&hudPlacements[slot];
 if(message==WM_LBUTTONDOWN&&hudDraggable){RECT r;POINT at;GetWindowRect(h,&r);GetCursorPos(&at);hudDragOffset=(POINT){at.x-r.left,at.y-r.top};hudDragging=slot;SetCapture(h);return 1;}
 if(message==WM_MOUSEMOVE&&hudDragging==slot){POINT at;GetCursorPos(&at);p->x=at.x-hudDragOffset.x;p->y=at.y-hudDragOffset.y;p->placed=1;HMONITOR monitor=MonitorFromPoint(at,MONITOR_DEFAULTTONEAREST);MONITORINFOEXA info={0};info.cbSize=sizeof(info);if(GetMonitorInfoA(monitor,(MONITORINFO*)&info))snprintf(p->device,sizeof(p->device),"%s",info.szDevice);return 1;}
 if((message==WM_LBUTTONUP||message==WM_CAPTURECHANGED)&&hudDragging==slot){hudDragging=-1;if(GetCapture()==h)ReleaseCapture();hudPlacementSave(slot);return 1;}return 0;
}
