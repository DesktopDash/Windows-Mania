typedef struct{HWND owner;DummyTabStyle*style;HMENU root,visible[16];int count,deferred,pressedCommand,pressedButton;HHOOK hook;}DummyPopupSession;
static _Thread_local DummyPopupSession*dummyPopupCurrent;
static void dummyPopupRefreshMenu(HMENU current,HMENU fresh){
 for(int n=0;n<GetMenuItemCount(current);n++){MENUITEMINFOA type={0};type.cbSize=sizeof(type);type.fMask=MIIM_FTYPE;if(!GetMenuItemInfoA(current,n,TRUE,&type)||(type.fType&MFT_SEPARATOR))continue;char oldText[200],newText[200];MENUITEMINFOA old={0},next={0};old.cbSize=next.cbSize=sizeof(old);old.fMask=next.fMask=MIIM_STATE|MIIM_STRING;old.dwTypeData=oldText;old.cch=sizeof(oldText);next.dwTypeData=newText;next.cch=sizeof(newText);
  if(GetMenuItemInfoA(current,n,TRUE,&old)&&GetMenuItemInfoA(fresh,n,TRUE,&next)){UINT state=(old.fState&~(MFS_CHECKED|MFS_DISABLED))|(next.fState&(MFS_CHECKED|MFS_DISABLED));if(state!=old.fState||strcmp(oldText,newText)){old.fState=state;old.dwTypeData=newText;SetMenuItemInfoA(current,n,TRUE,&old);}}
  HMENU sub=GetSubMenu(current,n),newSub=GetSubMenu(fresh,n);if(sub&&newSub)dummyPopupRefreshMenu(sub,newSub);
 }
}
static void dummyPopupRefresh(HWND h){DummyPopupSession*s=dummyPopupCurrent;if(!s||s->owner!=h)return;HMENU fresh=dummyContextMenu(s->style);dummyPopupRefreshMenu(s->root,fresh);DestroyMenu(fresh);}
static void dummyPopupTrack(HWND h,HMENU menu,int opening){DummyPopupSession*s=dummyPopupCurrent;if(!s||s->owner!=h)return;if(opening){for(int n=0;n<s->count;n++)if(s->visible[n]==menu)return;if(s->count<16)s->visible[s->count++]=menu;}else for(int n=0;n<s->count;n++)if(s->visible[n]==menu){memmove(s->visible+n,s->visible+n+1,(--s->count-n)*sizeof(HMENU));break;}}
static int dummyPopupHit(DummyPopupSession*s,POINT point,int*command){
 for(int n=s->count-1;n>=0;n--){HMENU menu=s->visible[n];int item=MenuItemFromPoint(NULL,menu,point);if(item<0)continue;UINT state=GetMenuState(menu,item,MF_BYPOSITION);*command=GetSubMenu(menu,item)||(state&(MF_SEPARATOR|MF_DISABLED|MF_GRAYED))?0:GetMenuItemID(menu,item);return 1;}return 0;
}
static LRESULT CALLBACK dummyPopupFilter(int code,WPARAM w,LPARAM l){
 DummyPopupSession*s=dummyPopupCurrent;if(code==MSGF_MENU&&s){MSG*message=(MSG*)l;int command=0;
  if(message->message==WM_LBUTTONDOWN||message->message==WM_RBUTTONDOWN||message->message==WM_MBUTTONDOWN){
   if(!dummyPopupHit(s,message->pt,&command)){EndMenu();return 1;}
   s->pressedCommand=command;s->pressedButton=(int)message->message;
   if(command)return 1; // Own the complete leaf click, not just its release.
  }
  if(message->message==WM_LBUTTONUP||message->message==WM_RBUTTONUP){
   if(dummyPopupHit(s,message->pt,&command)&&command){int pressed=s->pressedCommand,button=s->pressedButton;s->pressedCommand=s->pressedButton=0;
    int matching=message->message==WM_LBUTTONUP?button==WM_LBUTTONDOWN:button==WM_RBUTTONDOWN;
    if(!matching||pressed!=command)return 1;
    if(command==40||command==46){s->deferred=command;EndMenu();return 1;}
    dummyContextCommand(s->owner,s->style,command);dummyPopupRefresh(s->owner);return 1;
   }
   s->pressedCommand=s->pressedButton=0;
  }
 }return CallNextHookEx(s?s->hook:NULL,code,w,l);
}
static void dummyPopupOpen(HWND h,DummyTabStyle*style,POINT point){
 if(dummyPopupCurrent)return;int reopen=0;do{DummyPopupSession session={0};session.owner=h;session.style=style;session.root=dummyContextMenu(style);dummyPopupCurrent=&session;session.hook=SetWindowsHookExA(WH_MSGFILTER,dummyPopupFilter,NULL,GetCurrentThreadId());int selected=TrackPopupMenu(session.root,TPM_RETURNCMD|TPM_RIGHTBUTTON,point.x,point.y,0,h,NULL);if(session.hook)UnhookWindowsHookEx(session.hook);dummyPopupCurrent=NULL;DestroyMenu(session.root);PostMessageA(h,WM_NULL,0,0);int command=session.deferred?session.deferred:selected;reopen=command==40||command==46;if(command)dummyContextCommand(h,style,command);}while(reopen&&IsWindow(h));
}
static int dummyPopupTestAge,dummyPopupTestPhase,dummyPopupTestOK;
static int dummyPopupTestClick(HWND h,HMENU menu,int row,int orphan){RECT r;if(!GetMenuItemRect(h,menu,row,&r))return 0;MSG click={0};click.pt=(POINT){(r.left+r.right)/2,(r.top+r.bottom)/2};int ok=1;if(!orphan){click.message=WM_LBUTTONDOWN;ok&=CallMsgFilterA(&click,MSGF_MENU)!=0;}click.message=WM_LBUTTONUP;return ok&&CallMsgFilterA(&click,MSGF_MENU)!=0;}
static void CALLBACK dummyPopupTestTimer(HWND h,UINT message,UINT_PTR id,DWORD time){
 DummyPopupSession*s=dummyPopupCurrent;if(!s||++dummyPopupTestAge>80){dummyPopupTestOK=0;EndMenu();return;}
 char diagnostic[160];snprintf(diagnostic,sizeof(diagnostic),"MENU40 phase=%d ok=%d count=%d noPush=%d separate=%d",dummyPopupTestPhase,dummyPopupTestOK,s->count,s->style->noPush,s->style->separateFaces);logLine(diagnostic);int phase=dummyPopupTestPhase;HMENU sub=GetSubMenu(s->root,phase<3?0:1);
 if(phase==0){PostMessageA(h,WM_KEYDOWN,VK_DOWN,0);PostMessageA(h,WM_KEYDOWN,VK_RIGHT,0);dummyPopupTestPhase=1;return;}
 if(phase==1||phase==2){if(s->count<2)return;dummyPopupTestOK&=dummyPopupTestClick(h,sub,phase,0)&&s->style->collisionMode==phase&&(GetMenuState(sub,phase,MF_BYPOSITION)&MF_CHECKED);if(phase==2){dummyPopupTestOK&=dummyPopupTestClick(h,sub,0,0);dummyPopupTestOK&=dummyPopupTestClick(h,sub,4,0)&&s->style->separateCollision;dummyPopupTestOK&=dummyPopupTestClick(h,sub,6,0)&&(s->style->passFaces&2)&&!(GetMenuState(sub,25,MF_BYCOMMAND)&MF_CHECKED);dummyPopupTestOK&=dummyPopupTestClick(h,sub,6,0)&&!(s->style->passFaces&2)&&(GetMenuState(sub,25,MF_BYCOMMAND)&MF_CHECKED);dummyPopupTestOK&=dummyPopupTestClick(h,sub,4,0)&&!s->style->separateCollision;logLine(dummyPopupTestOK?"FACE46 MENU passed=1 togglesUpdateImmediately=1 bottomOffOn=1":"FACE46 MENU passed=0");}dummyPopupTestPhase++;return;}
 if(phase==3){PostMessageA(h,WM_KEYDOWN,VK_LEFT,0);PostMessageA(h,WM_KEYDOWN,VK_DOWN,0);PostMessageA(h,WM_KEYDOWN,VK_RIGHT,0);dummyPopupTestPhase++;return;}
 if(phase>=4&&phase<=7){int visible=0;for(int n=0;n<s->count;n++)visible|=s->visible[n]==sub;if(!visible)return;int row=phase<6?GetMenuItemCount(sub)-1:1;if(phase==4){dummyPopupTestOK&=dummyPopupTestClick(h,sub,row,1)&&!s->style->noPush;}dummyPopupTestOK&=dummyPopupTestClick(h,sub,row,0);int checked=!!(GetMenuState(sub,row,MF_BYPOSITION)&MF_CHECKED),expected=phase==5||phase==6;snprintf(diagnostic,sizeof(diagnostic),"MENU40 state phase=%d checked=%d expected=%d state=%u",phase,checked,expected,GetMenuState(sub,row,MF_BYPOSITION));logLine(diagnostic);dummyPopupTestOK&=checked==expected&&(phase<6?!s->style->noPush:s->style->separateFaces)==expected;dummyPopupTestPhase++;return;}
 if(phase==8){PostMessageA(h,WM_KEYDOWN,VK_LEFT,0);dummyPopupTestPhase++;return;}
 if(phase==9){int old=dummyTabsOnTop;for(int n=0;n<2;n++){dummyPopupTestOK&=dummyPopupTestClick(h,s->root,4,0)&&dummyTabsOnTop==(n?old:!old)&&!!(GetMenuState(s->root,4,MF_BYPOSITION)&MF_CHECKED)==!!dummyTabsOnTop;}dummyPopupTestPhase++;return;}
 MSG click={0};click.message=WM_LBUTTONDOWN;click.pt=(POINT){-32000,-32000};dummyPopupTestPhase++;dummyPopupTestOK&=CallMsgFilterA(&click,MSGF_MENU)!=0;
}
static int dummyPopupTest(HWND h,DummyTabStyle*style){
 HWND foreground=GetForegroundWindow();RECT r;GetWindowRect(h,&r);dummyPopupTestAge=dummyPopupTestPhase=0;dummyPopupTestOK=1;SetForegroundWindow(h);SetTimer(h,561,75,dummyPopupTestTimer);dummyPopupOpen(h,style,(POINT){r.left+12,r.top+12});KillTimer(h,561);int ok=dummyPopupTestOK&&dummyPopupTestPhase==11;dummyCollisionSet(h,style,0);if(foreground)SetForegroundWindow(foreground);return ok;
}
