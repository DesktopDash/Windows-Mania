// UI-thread changes are published as cached rectangles. No window enumeration
// or HWND queries are added to the sprite drawing path.
static SRWLOCK dummyBehindLock=SRWLOCK_INIT;
static DummyTabStyle*dummyBehindHead;
static volatile LONG dummyBehindRevision;
static RECT*dummyBehindRects;static int dummyBehindCount,dummyBehindCapacity;
static int dummyCollisionMode(HWND h){return MAX(0,(int)(INT_PTR)GetPropA(h,"WindowsManiaDummyCollision")-1);}
static void dummyColorsSaveTo(DummyTabStyle*s,const char*path){char value[16];snprintf(value,sizeof(value),"%d",s->color);WritePrivateProfileStringA("Desktop","DummyAccentColor",value,path);snprintf(value,sizeof(value),"%d",s->bodyColor);WritePrivateProfileStringA("Desktop","DummyBodyColor",value,path);}
static void dummyBehindRemove(DummyTabStyle*s){
 AcquireSRWLockExclusive(&dummyBehindLock);DummyTabStyle**node=&dummyBehindHead;while(*node&&*node!=s)node=&(*node)->nextBehind;if(*node){*node=s->nextBehind;InterlockedIncrement(&dummyBehindRevision);}s->nextBehind=NULL;s->collisionMode=s->behindVisible=0;ReleaseSRWLockExclusive(&dummyBehindLock);
}
static void dummyBehindRefresh(HWND h,DummyTabStyle*s){
 if(s->collisionMode!=2)return;RECT rect={0};int visible=IsWindowVisible(h)&&!IsIconic(h)&&GetWindowRect(h,&rect);
 AcquireSRWLockExclusive(&dummyBehindLock);if(s->behindVisible!=visible||!EqualRect(&s->behindRect,&rect)){s->behindVisible=visible;s->behindRect=rect;InterlockedIncrement(&dummyBehindRevision);}ReleaseSRWLockExclusive(&dummyBehindLock);
}
static int dummyCollisionSet(HWND h,DummyTabStyle*s,int mode){
 if(!s||mode<0||mode>2)return 0;if(!SetPropA(h,"WindowsManiaDummyCollision",(HANDLE)(INT_PTR)(mode+1)))return 0;
 AcquireSRWLockExclusive(&dummyBehindLock);DummyTabStyle**node=&dummyBehindHead;while(*node&&*node!=s)node=&(*node)->nextBehind;if(*node){*node=s->nextBehind;s->nextBehind=NULL;}
 s->collisionMode=mode;s->behindVisible=0;if(mode==2){s->nextBehind=dummyBehindHead;dummyBehindHead=s;}
 InterlockedIncrement(&dummyBehindRevision);ReleaseSRWLockExclusive(&dummyBehindLock);dummyBehindRefresh(h,s);return 1;
}
static void dummyBehindSnapshot(void){
 static LONG seen=-1;static int geometry[6];int current[]={worldW,worldH,originX,originY,physicalW,physicalH};LONG revision=InterlockedCompareExchange(&dummyBehindRevision,0,0);
 if(revision==seen&&!memcmp(geometry,current,sizeof(current)))return;
 AcquireSRWLockShared(&dummyBehindLock);int count=0;for(DummyTabStyle*s=dummyBehindHead;s;s=s->nextBehind)count+=s->behindVisible;
 if(count>dummyBehindCapacity){int capacity=MAX(count,dummyBehindCapacity*2+8);RECT*next=realloc(dummyBehindRects,capacity*sizeof(RECT));if(!next){dummyBehindCount=0;ReleaseSRWLockShared(&dummyBehindLock);return;}dummyBehindRects=next;dummyBehindCapacity=capacity;}
 dummyBehindCount=0;for(DummyTabStyle*s=dummyBehindHead;s;s=s->nextBehind)if(s->behindVisible){RECT r={wx(s->behindRect.left),wy(s->behindRect.top),wx(s->behindRect.right),wy(s->behindRect.bottom)};if(r.right>0&&r.bottom>0&&r.left<worldW&&r.top<worldH)dummyBehindRects[dummyBehindCount++]=r;}
 seen=InterlockedCompareExchange(&dummyBehindRevision,0,0);memcpy(geometry,current,sizeof(current));ReleaseSRWLockShared(&dummyBehindLock);
}
static HMENU dummyContextMenu(DummyTabStyle*s){
 HMENU root=CreatePopupMenu(),collision=CreatePopupMenu(),color=CreatePopupMenu(),accent=CreatePopupMenu(),body=CreatePopupMenu();const char*modes[]={"Normal collision","Run through","Go behind"},*colors[]={"Yellow","Green","Blue","Pink","Purple","Gray"};
 for(int n=0;n<3;n++)AppendMenuA(collision,MF_STRING|(s->collisionMode==n?MF_CHECKED:0),20+n,modes[n]);
 AppendMenuA(collision,MF_SEPARATOR,0,NULL);AppendMenuA(collision,MF_STRING|(s->separateCollision?MF_CHECKED:0),23,"Separate faces");const char*faces[]={"Top","Bottom","Left","Right"};for(int n=0;n<4;n++)AppendMenuA(collision,MF_STRING|(s->separateCollision&&s->collisionMode==0?0:MF_GRAYED)|(s->passFaces&(1<<n)?0:MF_CHECKED),24+n,faces[n]);
 AppendMenuA(accent,MF_STRING|(s->color<0?MF_CHECKED:0),1,"Follow Windows theme");AppendMenuA(body,MF_STRING|(s->bodyColor<0?MF_CHECKED:0),30,"Follow Windows theme");for(int n=0;n<6;n++){AppendMenuA(accent,MF_STRING|(s->color==n?MF_CHECKED:0),2+n,colors[n]);AppendMenuA(body,MF_STRING|(s->bodyColor==n?MF_CHECKED:0),31+n,colors[n]);}
 AppendMenuA(color,MF_POPUP,(UINT_PTR)accent,"Accent color");AppendMenuA(color,MF_POPUP,(UINT_PTR)body,"Body color");AppendMenuA(color,MF_SEPARATOR,0,NULL);AppendMenuA(color,MF_STRING,37,"Save colors");
 AppendMenuA(root,MF_POPUP,(UINT_PTR)collision,"Collisions");dummyPropertiesAppend(root,s);AppendMenuA(root,MF_POPUP,(UINT_PTR)color,"Colors");dummyMediaAppend(root,s);AppendMenuA(root,MF_STRING|(dummyTabsOnTop?MF_CHECKED:0),38,"Stay on top");return root;
}
static void dummyContextCommand(HWND h,DummyTabStyle*s,int command){if(command==23||(command>=24&&command<=27)){if(command==23)s->separateCollision=!s->separateCollision;else s->passFaces^=1<<(command-24);dummyPropertiesPublish(h,s);return;}if(dummyPropertiesCommand(h,s,command))return;if(command==38){dummySetTopmost(!dummyTabsOnTop,1);return;}if(dummyMediaCommand(h,s,command))return;if(command==37){if(!testMode)dummyColorsSaveTo(s,settingsFile);return;}if(command>=20&&command<=22)dummyCollisionSet(h,s,command-20);else if(command>=1&&command<=7){s->color=command-2;InvalidateRect(h,NULL,FALSE);}else if(command>=30&&command<=36){s->bodyColor=command-31;InvalidateRect(h,NULL,FALSE);dummyMediaSync(h,s);}}
