static void hudMenu12Checks(void){
 int savedSeparate=hudSeparate,savedDrag=hudDraggable,menus=1,positions=1,independent=1,migration=1;DesktopHUDPlacement saved[DESKTOP_PARTY_COUNT];memcpy(saved,hudPlacements,sizeof(saved));
 hudSeparate=hudDraggable=0;HMENU visual=CreatePopupMenu();hudPlacementMenu(visual);HMENU root=GetSubMenu(visual,0);
 menus&=GetMenuItemCount(root)==4&&GetMenuItemID(root,1)==27101&&GetSubMenu(root,4)==NULL;
 hudPlacementCommand(27100);HMENU freshVisual=CreatePopupMenu();hudPlacementMenu(freshVisual);settingsRefresh(root,GetSubMenu(freshVisual,0));DestroyMenu(freshVisual);
 menus&=GetMenuItemCount(root)==3+DESKTOP_PARTY_COUNT;
 for(int i=0;i<DESKTOP_PARTY_COUNT;i++){HMENU entry=GetSubMenu(root,3+i),position=GetSubMenu(entry,1);menus&=entry&&GetMenuItemCount(position)==5;for(int n=0;n<5;n++)menus&=GetMenuItemID(position,n)==27110+i*10+n;}
 hudPlacementCommand(27101);positions&=hudDraggable;
 RECT work={-1920,-200,0,880};for(int i=0;i<DESKTOP_PARTY_COUNT;i++){hudPlacementCommand(27114+i*10);POINT at=hudPlacementPoint(i,work,360,216);positions&=hudPlacements[i].corner==4&&at.x==-1140&&at.y==-188&&hudDraggable;hudPlacements[i].placed=1;hudPlacements[i].x=-1800+i*100;hudPlacements[i].y=-100+i*30;}
 for(int i=0;i<DESKTOP_PARTY_COUNT;i++){POINT at=hudPlacementPoint(i,work,360,216);independent&=at.x==-1800+i*100&&at.y==-100+i*30;}
 hudPlacementCommand(27101);positions&=!hudDraggable;for(int i=0;i<DESKTOP_PARTY_COUNT;i++){POINT at=hudPlacementPoint(i,work,360,216);positions&=at.x==-1140&&at.y==-188;}
 hudPlacementCommand(27100);freshVisual=CreatePopupMenu();hudPlacementMenu(freshVisual);settingsRefresh(root,GetSubMenu(freshVisual,0));DestroyMenu(freshVisual);menus&=GetMenuItemCount(root)==4;DestroyMenu(visual);
 char oldFile[MAX_PATH];snprintf(oldFile,sizeof(oldFile),"%s",settingsFile);snprintf(settingsFile,sizeof(settingsFile),".\\hud12-migration.ini");WritePrivateProfileStringA("Desktop","HUD3Draggable","1",settingsFile);WritePrivateProfileStringA("Desktop","HUD1Corner","4",settingsFile);WritePrivateProfileStringA("Desktop","HUD3X","-1300",settingsFile);WritePrivateProfileStringA("Desktop","HUD3Y","50",settingsFile);WritePrivateProfileStringA("Desktop","HUD3Placed","1",settingsFile);hudPlacementLoad();migration&=hudDraggable&&hudPlacements[0].corner==4&&hudPlacements[2].x==-1300&&hudPlacements[2].placed;
 WritePrivateProfileStringA("Desktop","HUDDraggable","0",settingsFile);hudPlacementLoad();migration&=!hudDraggable;DeleteFileA(settingsFile);snprintf(settingsFile,sizeof(settingsFile),"%s",oldFile);
 memcpy(hudPlacements,saved,sizeof(saved));hudSeparate=savedSeparate;hudDraggable=savedDrag;char line[180];snprintf(line,sizeof(line),"HUDMENU12 passed=%d conditionalPlayers=%d universalDrag=%d independentPositions=%d topMiddle=%d migration=%d",menus&&positions&&independent&&migration,menus,positions,independent,positions,migration);logLine(line);
}
static HMENU cascade12Child,cascade12Grandchild;
static int cascade12Phase,cascade12Age,cascade12Passed,cascade12Left;
static RECT cascade12Rects[3];
static void menu13Timer(void);
static int cascade12Shown(HMENU menu,RECT*out){for(int n=0;n<settingsVisibleCount;n++)if(settingsVisible[n]==menu)return GetMenuItemRect(overlay,menu,0,out)&&out->right>out->left;return 0;}
static void settingsCascade12Timer(void){menu13Timer();}
static int menu13RootRow,menu13LeafID,menu13Mode,menu13Before;
static int menu13Unmodified(HMENU menu){
 for(int n=0;n<GetMenuItemCount(menu);n++){MENUITEMINFOA item={0};item.cbSize=sizeof(item);item.fMask=MIIM_FTYPE;if(!GetMenuItemInfoA(menu,n,TRUE,&item)||(item.fType&MFT_RIGHTORDER))return 0;HMENU sub=GetSubMenu(menu,n);if(sub&&!menu13Unmodified(sub))return 0;}return 1;
}
static void menu13Timer(void){
 if(++cascade12Age>30){char line[120];snprintf(line,sizeof(line),"MENU13 timeout phase=%d row=%d visible=%d",cascade12Phase,menu13RootRow,settingsVisibleCount);logLine(line);EndMenu();return;}
 if(cascade12Phase==0){PostMessageA(overlay,WM_KEYDOWN,VK_DOWN,0);cascade12Phase=1;return;}
 if(cascade12Phase==1){PostMessageA(overlay,WM_KEYDOWN,VK_RIGHT,0);cascade12Phase=2;return;}
 if(cascade12Phase==2&&cascade12Shown(cascade12Child,&cascade12Rects[1])){GetMenuItemRect(overlay,settingsRoot,menu13RootRow,&cascade12Rects[0]);PostMessageA(overlay,WM_KEYDOWN,VK_RIGHT,0);cascade12Phase=3;return;}
 if(cascade12Phase==3&&cascade12Shown(cascade12Grandchild,&cascade12Rects[2])){
  int row=-1;for(int n=0;n<GetMenuItemCount(cascade12Grandchild);n++)if(GetMenuItemID(cascade12Grandchild,n)==menu13LeafID)row=n;RECT leaf={0};int command=0,hit=0,consumed=0;
  if(row>=0&&GetMenuItemRect(overlay,cascade12Grandchild,row,&leaf)){MSG mouse={0};mouse.message=WM_LBUTTONUP;mouse.pt=(POINT){(leaf.left+leaf.right)/2,(leaf.top+leaf.bottom)/2};hit=settingsHit(mouse.pt,&command)&&command==menu13LeafID;consumed=CallMsgFilterA(&mouse,MSGF_MENU);}
  int action=menu13Mode?editorWholeSection!=menu13Before:player()->characterID==ID_TAILS;int firstLeft=settingsCascadeDirection(cascade12Rects[1],cascade12Rects[0]);cascade12Passed=firstLeft==cascade12Left&&hit&&consumed&&action&&menuOpen&&menu13Unmodified(settingsRoot);
  char line[200];snprintf(line,sizeof(line),"MENU13 case passed=%d left=%d catalogue=%s mouseHit=%d dispatched=%d action=%d nativeFlags=%d",cascade12Passed,cascade12Left,menu13Mode?"builder":"characters",hit,consumed,action,menu13Unmodified(settingsRoot));logLine(line);EndMenu();
 }
}
static void menu13Checks(void){
 HWND foreground=GetForegroundWindow();int all=1,savedCharacter=player()->characterID,savedWhole=editorWholeSection;MONITORINFO info={sizeof(info)};GetMonitorInfo(MonitorFromWindow(overlay,MONITOR_DEFAULTTOPRIMARY),&info);
 for(int mode=0;mode<2;mode++)for(int side=0;side<2;side++){
  if(!mode)Player_ChangeCharacter(player(),ID_SONIC);menu13Mode=mode;menu13Before=editorWholeSection;HMENU root=buildSettingsMenu();menu13RootRow=-1;
  for(int n=0;n<GetMenuItemCount(root);n++){char label[100];GetMenuStringA(root,n,label,sizeof(label),MF_BYPOSITION);if(!strcmp(label,mode?"Level building":"Character"))menu13RootRow=n;}
  if(menu13RootRow<0){all=0;DestroyMenu(root);continue;}cascade12Child=GetSubMenu(root,menu13RootRow);RemoveMenu(root,menu13RootRow,MF_BYPOSITION);DestroyMenu(root);root=CreatePopupMenu();AppendMenuA(root,MF_POPUP,(UINT_PTR)cascade12Child,mode?"Level building":"Character");menu13RootRow=0;cascade12Grandchild=GetSubMenu(cascade12Child,0);menu13LeafID=25131;
  if(!mode)for(int n=0;n<GetMenuItemCount(cascade12Grandchild);n++){char label[80];GetMenuStringA(cascade12Grandchild,n,label,sizeof(label),MF_BYPOSITION);if(!strcmp(label,"Tails"))menu13LeafID=GetMenuItemID(cascade12Grandchild,n);}
  settingsRoot=root;settingsVisibleCount=0;menuOpen=1;settingsCascade12Active=13;cascade12Phase=cascade12Age=cascade12Passed=0;cascade12Left=side;memset(cascade12Rects,0,sizeof(cascade12Rects));settingsHook=SetWindowsHookExA(WH_MSGFILTER,settingsFilter,NULL,GetCurrentThreadId());SetTimer(overlay,25001,75,NULL);SetForegroundWindow(overlay);
  TrackPopupMenu(root,TPM_RETURNCMD|TPM_RIGHTBUTTON|(side?TPM_RIGHTALIGN:TPM_LEFTALIGN),side?info.rcWork.right-12:info.rcWork.left+12,info.rcWork.top+100,0,overlay,NULL);
  KillTimer(overlay,25001);if(settingsHook)UnhookWindowsHookEx(settingsHook);settingsHook=NULL;settingsRoot=NULL;settingsVisibleCount=0;menuOpen=settingsCascade12Active=0;all&=cascade12Passed;DestroyMenu(root);
 }
 editorWholeSection=savedWhole;Player_ChangeCharacter(player(),savedCharacter);if(foreground)SetForegroundWindow(foreground);presentationOrderDirty=1;char line[100];snprintf(line,sizeof(line),"MENU13 passed=%d catalogues=2 directions=2",all);logLine(line);
}
