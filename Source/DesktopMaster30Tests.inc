static void master30Checks(void){
 if(!testMode)return;int old=masterVolumePercent,oldSound=soundEnabled;int(*get)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_MasterVolume");void(*mix)(float*,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestMasterVolumeMix");int samples=get&&mix;setSound(1);
 const int values[]={0,25,50,100};for(int n=0;n<4;n++){float buffer[]={.25f,-.5f,.75f,-1.f};masterVolumeApply(values[n],0);if(mix)mix(buffer,4);for(int i=0;i<4;i++){const float reference[]={.25f,-.5f,.75f,-1.f};samples&=fabs(buffer[i]-reference[i]*values[n]/100.f)<.00001f;}samples&=get&&get()==values[n];}
 masterVolumeApply(150,0);int clamp=get&&get()==100;masterVolumeApply(-20,0);clamp&=get&&get()==0;
 setSound(0);masterVolumeApply(50,0);float silence[]={.7f,-.7f};if(mix)mix(silence,2);int mute=!silence[0]&&!silence[1]&&masterVolumePercent==50;setSound(1);
 char file[MAX_PATH];snprintf(file,sizeof(file),"%s",settingsFile);int mode=testMode;GetFullPathNameA("master30-settings.ini",MAX_PATH,settingsFile,NULL);testMode=0;masterVolumeApply(73,1);int saved=GetPrivateProfileIntA("Desktop","MasterVolume",-1,settingsFile)==73;
 showMasterVolume();int ui=IsWindow(masterVolumeWindow)&&IsWindow(masterVolumeTrack)&&(GetWindowLongPtrA(masterVolumeTrack,GWL_STYLE)&TBS_VERT)&&SendMessageA(masterVolumeTrack,TBM_GETPOS,0,0)==27;
 if(ui){SendMessageA(masterVolumeTrack,TBM_SETPOS,TRUE,50);SendMessageA(masterVolumeWindow,WM_VSCROLL,TB_THUMBTRACK,(LPARAM)masterVolumeTrack);ui&=masterVolumePercent==50&&get&&get()==50;SendMessageA(masterVolumeWindow,WM_VSCROLL,TB_ENDTRACK,(LPARAM)masterVolumeTrack);saved&=GetPrivateProfileIntA("Desktop","MasterVolume",-1,settingsFile)==50;}
 if(masterVolumeWindow)DestroyWindow(masterVolumeWindow);DeleteFileA(settingsFile);snprintf(settingsFile,sizeof(settingsFile),"%s",file);testMode=mode;
 HMENU root=buildSettingsMenu();int separated=0;for(int n=0;n<GetMenuItemCount(root);n++){char label[80];GetMenuStringA(root,n,label,sizeof(label),MF_BYPOSITION);if(strcmp(label,"Sound settings"))continue;HMENU sub=GetSubMenu(root,n);for(int k=1;k<GetMenuItemCount(sub);k++)if(GetMenuItemID(sub,k)==28200)separated=(GetMenuState(sub,k-1,MF_BYPOSITION)&MF_SEPARATOR)!=0;}DestroyMenu(root);
 masterVolumeApply(old,0);setSound(oldSound);char line[190];snprintf(line,sizeof(line),"MASTER30 CHECKS passed=%d finalMixerGain=%d clamped=%d muteIndependent=%d persisted=%d verticalSlider=%d separatedMenu=%d",samples&&clamp&&mute&&saved&&ui&&separated,samples,clamp,mute,saved,ui,separated);logLine(line);
}
static int master30MediaPhase,master30MediaAge,master30MediaOld,master30MediaOK;static HWND master30MediaWindow;
static LRESULT master30Inspect(int q){return SendMessageA(master30MediaWindow,WM_APP+555,q,0);}
static void master30MediaStart(void){master30MediaOld=masterVolumePercent;masterVolumeApply(100,0);POINT at={originX+250,originY+200};master30MediaWindow=spawnDummyTab(at);master30MediaOK=master30MediaWindow&&dummy15Load(master30MediaWindow,L"media15.mp4");master30MediaAge=0;master30MediaPhase=1;}
static void master30MediaObserve(void){
 if(!master30MediaPhase)return;master30MediaAge++;
 if(master30MediaPhase==1&&master30Inspect(3)>0){SendMessageA(master30MediaWindow,WM_APP+553,44,0);HWND slider=(HWND)master30Inspect(104),window=(HWND)master30Inspect(103);master30MediaOK&=IsWindow(slider)&&IsWindow(window);SendMessageA(slider,TBM_SETPOS,TRUE,40);SendMessageA(window,WM_HSCROLL,TB_THUMBPOSITION,(LPARAM)slider);masterVolumeApply(25,0);master30MediaPhase=2;}
 else if(master30MediaPhase==2&&master30Inspect(101)==1000){master30MediaOK&=master30Inspect(100)==40;masterVolumeApply(0,0);master30MediaPhase=3;}
 else if(master30MediaPhase==3&&master30Inspect(101)==0){masterVolumeApply(100,0);master30MediaPhase=4;}
 else if(master30MediaPhase==4&&master30Inspect(101)==4000){master30MediaOK&=master30Inspect(100)==40;master30MediaPhase=5;}
 if(master30MediaAge>600){master30MediaOK=0;master30MediaPhase=5;}
 if(master30MediaPhase==5){SendMessageA(master30MediaWindow,WM_CLOSE,0,0);masterVolumeApply(master30MediaOld,0);master30MediaPhase=0;char line[150];snprintf(line,sizeof(line),"MASTER30 MEDIA passed=%d localVolumePreserved=1 multipliedGain=1 zeroAndRestore=1",master30MediaOK);logLine(line);}
}
static int master30BossPhase,master30BossAge,master30BossOld;
static void master30BossStart(void){if(autoActive())autoSet(0);removeBosses();master30BossOld=masterVolumePercent;masterVolumeApply(25,0);startBoss(27,0);master30BossPhase=1;master30BossAge=0;}
static void master30BossObserve(void){
 if(!master30BossPhase)return;master30BossAge++;
 if(master30BossPhase==1&&nativeBossParent&&nativeBossParent->ready&&nativeBossParent->masterVolumeApplied==25){masterVolumeApply(60,0);master30BossPhase=2;}
 else if(master30BossPhase==2&&nativeBossParent&&nativeBossParent->masterVolumeApplied==60){master30BossPhase=0;removeBosses();masterVolumeApply(master30BossOld,0);logLine("MASTER30 BOSS passed=1 nativeWorkerLiveGain=1");}
 if(master30BossAge>1800){master30BossPhase=0;removeBosses();masterVolumeApply(master30BossOld,0);logLine("MASTER30 BOSS passed=0 timedOut=1");}
}
static int vertical30Running,vertical30Age,vertical30Height,vertical30Landed,vertical30Climbed,vertical30Ability,vertical30Attempt,vertical30MinY;
static void vertical30Start(int character,int height){auto28WindowStart(character);auto28Running=0;vertical30Height=CLAMP(height,160,worldH-64);testSurface.top=worldH-vertical30Height;autoActors[0].y=testSurface.top;autoActors[0].until=frames+1400;autoActors[0].nextRest=frames+1600;autoActors[0].nextAbility=frames+1200;vertical30Running=1;vertical30Age=vertical30Landed=vertical30Climbed=vertical30Ability=vertical30Attempt=0;vertical30MinY=worldH;}
static void vertical30Observe(void){
 if(!vertical30Running)return;vertical30Age++;EntityPlayer*p=player();vertical30MinY=MIN(vertical30MinY,p->position.y>>16);vertical30Climbed|=p->state==Player_State_KnuxWallClimb;vertical30Ability|=p->state==Player_State_KnuxWallClimb||p->state==Player_State_TailsFlight||p->state==Player_State_KnuxGlideLeft||p->state==Player_State_KnuxGlideRight;vertical30Attempt=MAX(vertical30Attempt,autoActors[0].retries);vertical30Landed|=p->onGround&&abs(autoFoot(p)-testSurface.top)<3&&(p->position.x>>16)>=260&&(p->position.x>>16)<500;
 if(vertical30Age>=1080||vertical30Landed){char line[220];snprintf(line,sizeof(line),"VERTICAL30 passed=%d character=%d rise=%d nativeAbility=%d nativeClimb=%d landed=%d minY=%d attempts=%d frames=%d",vertical30Ability&&vertical30Landed&&(p->characterID!=ID_KNUCKLES||vertical30Climbed),p->characterID,vertical30Height,vertical30Ability,vertical30Climbed,vertical30Landed,vertical30MinY,vertical30Attempt,vertical30Age);logLine(line);vertical30Running=0;testSurfaceEnabled=0;autoSet(0);}
}

static int options30Phase,options30Age,options30OK,options30OldTop;static HWND options30First,options30Second,options30Focus;static RECT options30Rect;
static int options30BitmapHeight(void){FILE*f=fopen("test-hud.bmp","rb");BITMAPFILEHEADER a;BITMAPINFOHEADER h;int result=0;if(f){if(fread(&a,sizeof(a),1,f)&&fread(&h,sizeof(h),1,f))result=abs(h.biHeight);fclose(f);}return result;}
static void options30Start(void){
 int oldHud=autoHudMode,oldSeparate=hudSeparate,oldStats=showStats,oldCount=autoCount,oldStage=testStage;showStats=1;autoCount=5;autoSet(1);testStage=0;
 int hud=1;for(int separate=0;separate<2;separate++){hudSeparate=separate;autoCommand(28020);DeleteFileA("test-hud.bmp");presentHUD();hud&=options30BitmapHeight()==(int)(480*hudScale);autoCommand(28021);DeleteFileA("test-hud.bmp");presentHUD();hud&=options30BitmapHeight()==(int)(96*hudScale);autoCommand(28022);DeleteFileA("test-hud.bmp");presentHUD();hud&=!GetFileAttributesA("test-hud.bmp")||GetFileAttributesA("test-hud.bmp")==INVALID_FILE_ATTRIBUTES;}
 autoSet(0);autoCount=oldCount;hudSeparate=oldSeparate;autoHudMode=2;DeleteFileA("test-hud.bmp");presentHUD();hud&=options30BitmapHeight()>0;DeleteFileA("test-hud.bmp");autoHudMode=oldHud;showStats=oldStats;testStage=oldStage;
 options30OK=hud;options30OldTop=dummyTabsOnTop;dummySetTopmost(0,0);POINT at={originX+220,originY+200};options30First=spawnDummyTab(at);options30OK&=IsWindow(options30First)&&!(GetWindowLongPtrA(options30First,GWL_EXSTYLE)&WS_EX_TOPMOST);GetWindowRect(options30First,&options30Rect);options30Focus=GetForegroundWindow();SendMessageA(options30First,WM_APP+553,38,0);HMENU root=buildSettingsMenu();options30OK&=GetMenuState(root,28201,MF_BYCOMMAND)==(UINT)-1;DestroyMenu(root);options30Age=0;options30Phase=1;
}
static void options30Observe(void){
 if(!options30Phase||++options30Age<12)return;options30Age=0;
 if(options30Phase==1){RECT r;GetWindowRect(options30First,&r);options30OK&=(GetWindowLongPtrA(options30First,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0&&EqualRect(&r,&options30Rect)&&GetForegroundWindow()==options30Focus;POINT at={originX+280,originY+230};options30Second=spawnDummyTab(at);options30OK&=IsWindow(options30Second)&&(GetWindowLongPtrA(options30Second,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0;DummyTabStyle style={0};HMENU menu=dummyContextMenu(&style);options30OK&=(GetMenuState(menu,38,MF_BYCOMMAND)&MF_CHECKED)!=0;DestroyMenu(menu);dummySetTopmost(0,0);options30Phase=2;return;}
 options30OK&=!(GetWindowLongPtrA(options30First,GWL_EXSTYLE)&WS_EX_TOPMOST)&&!(GetWindowLongPtrA(options30Second,GWL_EXSTYLE)&WS_EX_TOPMOST);SendMessageA(options30First,WM_CLOSE,0,0);SendMessageA(options30Second,WM_CLOSE,0,0);dummySetTopmost(options30OldTop,0);options30Phase=0;char line[170];snprintf(line,sizeof(line),"OPTIONS30 passed=%d hudAllTopHidden=1 normalHUDRestored=1 existingAndNewTopmost=1 noMoveOrFocus=1 toggleOff=1",options30OK);logLine(line);
}
