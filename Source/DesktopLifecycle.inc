// Native title objects and Plus exit diorama, adapted only for desktop placement/fades.
static ObjectTitleSonic lifecycleSonicObject;static ObjectTitleLogo lifecycleLogoObject;
static int lifecycleOrder[32],lifecycleOrderCount;
static EntityTitleSonic lifecycleSonic;static EntityTitleLogo lifecycleLogos[16];static int lifecycleLogoCount;
static ObjectUIDiorama lifecycleExitObject;static EntityUIDiorama lifecycleExit;
static int startupAnimation,lifeTicks,introLeaving,introFade,lifeDrawing,lifeOffsetY,lifePromptReady,lifeStartOld,lifeMouseStart;
static int lifeExitFade;
static int lifecycleStartupAlpha(void){return MIN(255,lifeTicks*255/(startupAnimation==1?16:48));}
static void lifecycleBackgroundAlpha(int alpha){static void(*set)(int);if(!set)set=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceAlpha");if(set)set(alpha);}
static int lifeTestKeyboard,lifeTestController;static RECT lifePromptBounds,lifeEmblemBounds;static ULONGLONG lifeExitDeadline;
static void quitNow(void);static void lifecycleFinishIntro(void);
static void lifecycleContext(Entity*,void(*)(void));
static EntityGameOver*lifeGameOver;
static void lifecycleGameOverContext(void(*function)(void)){int x=ScreenInfo->center.x,y=ScreenInfo->center.y;ScreenInfo->center.x=wx((mainMonitor.left+mainMonitor.right)/2);ScreenInfo->center.y=wy((mainMonitor.top+mainMonitor.bottom)/2);lifecycleContext((Entity*)lifeGameOver,function);ScreenInfo->center.x=x;ScreenInfo->center.y=y;}
static void lifecycleContext(Entity*e,void(*function)(void)){Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=e;function();SceneInfo->entity=saved;SceneInfo->entitySlot=slot;}
static void lifecycleLogoCreate(EntityTitleLogo*e){ObjectTitleLogo*saved=TitleLogo;TitleLogo=&lifecycleLogoObject;lifecycleContext((Entity*)e,(void(*)(void))TitleLogo_Create);if(e->type==TITLELOGO_PRESSSTART)lifecycleContext((Entity*)e,TitleLogo_SetupPressStart);TitleLogo=saved;}
static void lifecycleSpriteBounds(RECT*out,Animator*a,Vector2 pos,int mirrored){
 const SpriteFrame*f=nativeSpriteFrame?nativeSpriteFrame(a):NULL;if(!f)return;
 RECT box={(pos.x>>16)+f->pivotX,(pos.y>>16)+f->pivotY,(pos.x>>16)+f->pivotX+f->width,(pos.y>>16)+f->pivotY+f->height};UnionRect(out,out,&box);
 if(mirrored){box.left=(pos.x>>16)-f->pivotX-f->width;box.right=(pos.x>>16)-f->pivotX;UnionRect(out,out,&box);}
}
#include "DesktopExitActors.inc"
static int lifecycleKeyboardStart(void){return testMode?lifeTestKeyboard:((GetAsyncKeyState(VK_RETURN)|GetAsyncKeyState(VK_SPACE))&0x8000)!=0;}
static int lifecycleBeginIntro(int mode){
 if(mode==2)return 0;
 int layout[64*4];int(*readLayout)(int*,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TitleLayout");int count=readLayout?readLayout(layout,64):0;
 memset(&lifecycleSonicObject,0,sizeof(lifecycleSonicObject));memset(&lifecycleLogoObject,0,sizeof(lifecycleLogoObject));
 lifecycleSonicObject.aniFrames=RSDK.LoadSpriteAnimation("Title/Sonic.bin",SCOPE_STAGE);lifecycleLogoObject.aniFrames=RSDK.LoadSpriteAnimation("Title/Logo.bin",SCOPE_STAGE);
 if(!count){logLine("INTRO unavailable: native Title Scene1 layout missing; using normal startup");return 0;}
 SetRectEmpty(&lifeEmblemBounds);memset(&lifecycleSonic,0,sizeof(lifecycleSonic));lifecycleLogoCount=lifecycleOrderCount=0;
 int offsetX=wx((mainMonitor.left+mainMonitor.right)/2)-256;lifeOffsetY=wy((mainMonitor.top+mainMonitor.bottom)/2)-120;
 ObjectTitleSonic*savedSonic=TitleSonic;TitleSonic=&lifecycleSonicObject;
 for(int n=0;n<count;n++){
  int*entry=layout+n*4;Vector2 pos={entry[2]+fixed(offsetX),entry[3]+fixed(lifeOffsetY)};
  if(entry[0]==1){lifecycleOrder[lifecycleOrderCount++]=-1;lifecycleSonic.position=pos;lifecycleContext((Entity*)&lifecycleSonic,(void(*)(void))TitleSonic_Create);}
  else if(entry[0]==2&&lifecycleLogoCount<16&&(entry[1]==TITLELOGO_EMBLEM||entry[1]==TITLELOGO_RIBBON||entry[1]==TITLELOGO_GAMETITLE||entry[1]==TITLELOGO_RINGBOTTOM||entry[1]==TITLELOGO_PRESSSTART)){
   lifecycleOrder[lifecycleOrderCount++]=lifecycleLogoCount;EntityTitleLogo*e=&lifecycleLogos[lifecycleLogoCount++];memset(e,0,sizeof(*e));e->type=entry[1];e->position=pos;lifecycleLogoCreate(e);
   if(e->type==TITLELOGO_RIBBON){e->showRibbonCenter=true;RSDK.SetSpriteAnimation(lifecycleLogoObject.aniFrames,2,&e->mainAnimator,true,0);}
   lifecycleSpriteBounds(&lifeEmblemBounds,&e->mainAnimator,pos,e->type==TITLELOGO_EMBLEM||e->type==TITLELOGO_RIBBON);
   if(e->type==TITLELOGO_PRESSSTART){const SpriteFrame*f=nativeSpriteFrame?nativeSpriteFrame(&e->mainAnimator):NULL;if(f){lifePromptBounds=(RECT){(pos.x>>16)+f->pivotX,(pos.y>>16)+f->pivotY,(pos.x>>16)+f->pivotX+f->width,(pos.y>>16)+f->pivotY+f->height};}}
  }
 }
 TitleSonic=savedSonic;
 if(!lifecycleSonic.animatorSonic.frames||lifecycleLogoCount<4){logLine("INTRO unavailable: native animation assets incomplete");return 0;}
 if(mode==1)lifecycleSonic.animatorSonic.frameID=lifecycleSonic.animatorSonic.frameCount-1;
 lifecycleMode=1;lifeTicks=introLeaving=introFade=lifePromptReady=lifeStartOld=lifeMouseStart=0;lifecycleBackgroundAlpha(0);
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);p->visible=false;}
 if(hudWindow)ShowWindow(hudWindow,SW_HIDE);
 originalStopChannel(0);if(soundEnabled&&introAudioEnabled){uint32 loop=0;const char*(*track)(uint32*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TitleMusic");const char*path=track?track(&loop):NULL;if(path&&*path){snprintf(lifecycleTitleTrack,sizeof(lifecycleTitleTrack),"%s",path);RSDK.PlayStream(path,0,0,loop,true);}}
 if(!testMode&&focusOnClick&&overlay){SetForegroundWindow(overlay);SetFocus(overlay);}
 char log[180];snprintf(log,sizeof(log),"INTRO begin mode=%d nativeObjects=%d prompt=%ld,%ld,%ld,%ld character=%d",mode,lifecycleLogoCount,lifePromptBounds.left,lifePromptBounds.top,lifePromptBounds.right,lifePromptBounds.bottom,player()->characterID);logLine(log);
 return 1;
}
static void lifecycleClick(int x,int y){POINT point={x,y};RECT hit=lifeEmblemBounds;lifecycleSpriteBounds(&hit,&lifecycleSonic.animatorSonic,lifecycleSonic.position,0);lifecycleSpriteBounds(&hit,&lifecycleSonic.animatorFinger,lifecycleSonic.position,0);if(lifecycleMode==1&&PtInRect(&hit,point))lifeMouseStart=1;}
static void lifecycleStart(void){
 if(lifecycleMode!=1||introLeaving||!lifePromptReady)return;introLeaving=1;introFade=0;
 uint16(*getAccept)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_LifecycleAcceptSfx");uint16 sound=getAccept?getAccept():RSDK.GetSfx("Global/MenuAccept.wav");RSDK.PlaySfx(sound,false,255);logLine("INTRO start accepted");
}
static int lifecycleControllerStart(void){
 int start=0;if(testMode)return 0;
 for(int n=0;n<64;n++)if(controllerConnected[n])start|=(controllerPads[n].buttons&0x10)!=0;
 return start;
}
static void lifecycleCreateGameOver(void){GameOver_Create(NULL);}
static void lifecycleBeginGameOver(void){
 if(lifecycleMode==3)return;
 setGameplayPaused(0);clearItems();dragging=terrainDragging=0;releaseGameCapture();DebugMode->debugActive=false;
 if(!GameOver&&attachObject)attachObject("GameOver","GHZ");
 if(!GameOver){logLine("GAME OVER native object unavailable; closing directly");quitNow();return;}
 GameOver->aniFrames=RSDK.LoadSpriteAnimation("Global/HUD.bin",SCOPE_STAGE);
 lifeGameOver=CREATE_ENTITY(GameOver,NULL,0,0);lifeGameOver->isPermanent=true;lifeGameOver->active=ACTIVE_NEVER;lifeGameOver->visible=false;
 lifecycleGameOverContext(lifecycleCreateGameOver);lifeGameOver->active=ACTIVE_NEVER;lifeGameOver->visible=false;
 for(int n=0;n<ENTITY_COUNT;n++){Entity*e=RSDK_GET_ENTITY_GEN(n);if(n!=SLOT_ZONE&&(!Music||e->classID!=Music->classID)){e->active=ACTIVE_NEVER;e->visible=false;e->interaction=false;}}
 lifecycleMode=3;lifeTicks=0;lifeExitDeadline=GetTickCount64()+15000;originalStopChannel(0);musicPlayingKind=0;bossMusicTrack=bossMusicSilence=0;
 if(hudWindow)ShowWindow(hudWindow,SW_HIDE);if(terrainWindow)ShowWindow(terrainWindow,SW_HIDE);if(overlay)SetTimer(overlay,25003,200,NULL);
 logLine("GAME OVER native letter animation started; exit bypasses Sonic farewell");
}
static BOOL CALLBACK lifecycleFadeWindow(HWND h,LPARAM alpha){
 DWORD process=0;GetWindowThreadProcessId(h,&process);char name[96]={0};GetClassNameA(h,name,sizeof(name));
 if(process==GetCurrentProcessId()&&!strncmp(name,"DesktopMania",12)&&!presentationWindow(h)&&h!=hudWindow&&h!=engineWindow){
  SetWindowLongPtr(h,GWL_EXSTYLE,GetWindowLongPtr(h,GWL_EXSTYLE)|WS_EX_LAYERED);SetLayeredWindowAttributes(h,0,(BYTE)alpha,LWA_ALPHA);
 }return TRUE;
}
static void lifecycleTick(void){
 if(!lifecycleMode&&lifeDropFade>0&&++lifeDropFade>48)lifeDropFade=0;
 if(lifecycleMode==1){
  if(backgroundEnabled&&backgroundLoadingStarted&&!backgroundPixelsActive&&GetTickCount64()-backgroundLoadingStarted<5000)return;
  lifeTicks++;lifecycleBackgroundAlpha(lifecycleStartupAlpha());lifePromptReady=startupAnimation==1||lifeTicks>=48+120; // TitleSetup WaitForSonic + SetupLogo, native ticks.
  ObjectTitleSonic*sonic=TitleSonic;TitleSonic=&lifecycleSonicObject;lifecycleContext((Entity*)&lifecycleSonic,TitleSonic_Update);TitleSonic=sonic;
  for(int n=0;n<lifecycleLogoCount;n++)lifecycleContext((Entity*)&lifecycleLogos[n],TitleLogo_Update);
  int focused=testMode?testControlFocus:presentationWindow(GetForegroundWindow());int start=(focused&&lifecycleKeyboardStart())||(testMode?lifeTestController:lifecycleControllerStart());
  if((start&&!lifeStartOld)||lifeMouseStart)lifecycleStart();lifeStartOld=start;lifeMouseStart=lifeTestKeyboard=lifeTestController=0;
  if(introLeaving&&++introFade>=128)lifecycleFinishIntro();
 }else if(lifecycleMode==3){
  lifeTicks++;if((lifeGameOver->state==GameOver_State_ExitLetters&&lifeGameOver->timer>=89)||GetTickCount64()>lifeExitDeadline){logLine("GAME OVER animation completed; closing directly");quitNow();return;}
  lifecycleGameOverContext(GameOver_Update);
 }else if(lifecycleMode==2){
  if(lifeExitFade){
   lifeExitFade++;sceneOpacity=MAX(0,255-(lifeExitFade-1)*255/30);
   static void(*backgroundAlpha)(int);if(!backgroundAlpha)backgroundAlpha=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceAlpha");if(backgroundAlpha)backgroundAlpha(sceneOpacity);
   EnumWindows(lifecycleFadeWindow,sceneOpacity);if(!lifecycleExitSoundPending())RSDK.SetChannelAttributes(0,sceneOpacity/255.0f,0,1);
   if(!sceneOpacity&&!lifecycleExitSoundPending()){logLine("EXIT scene fade completed");quitNow();}return;
  }
  lifeTicks++;int all=lifeExitActorCount>0;for(int n=0;n<lifeExitActorCount;n++){lifecycleExitActorTick(n);all&=lifeExitActors[n].done;}
  if(all){logLine(lifeExitActorCount==1&&lifeExitActors[0].nativeSonic?"EXIT Sonic fully off-screen; starting scene fade":"EXIT all departing characters fully off-screen; starting scene fade");lifeExitFade=1;}

 }
}
static void lifecycleFinishIntro(void){
 lifecycleBackgroundAlpha(255);lifecycleMode=0;lifeDropFade=1;resetPlayer();resetBuddy();memset(oldKeys,0,sizeof(oldKeys));memset(&ControllerInfo[CONT_P1],0,sizeof(ControllerInfo[CONT_P1]));elapsedTicks=0;
 if(hudWindow&&showStats)ShowWindow(hudWindow,SW_SHOWNOACTIVATE);
 setMusic(musicEnabled);if(backgroundMusicMatching())backgroundMatchMusic();logLine("INTRO completed; normal character drop-in");
}
static void lifecycleClip(uint8 screen,int32 left,int32 top,int32 right,int32 bottom);
static void(*lifeOriginalClip)(uint8,int32,int32,int32,int32);
static void lifecycleClip(uint8 screen,int32 left,int32 top,int32 right,int32 bottom){if(bottom==160)bottom=lifeOffsetY+160;lifeOriginalClip(screen,left,top,right,bottom);}
static void lifecycleDraw(void){
 if(!lifecycleMode)return;lifeDrawing=lifecycleMode;
 if(lifecycleMode==1){
  int alpha=introLeaving?MAX(0,255-introFade*255/128):lifecycleStartupAlpha();
  int(*begin)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TitlePaletteBegin");void(*end)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TitlePaletteEnd");int changed=begin&&end&&begin(lifeTicks);
  // Preserve the authored scene-slot draw order, including the ring's foreground lip.
  for(int order=0;order<lifecycleOrderCount;order++){
   int n=lifecycleOrder[order];
   if(n<0){ObjectTitleSonic*saved=TitleSonic;TitleSonic=&lifecycleSonicObject;lifecycleSonic.inkEffect=INK_ALPHA;lifecycleSonic.alpha=alpha;lifeOriginalClip=RSDK.SetClipBounds;RSDK.SetClipBounds=lifecycleClip;lifecycleContext((Entity*)&lifecycleSonic,TitleSonic_Draw);RSDK.SetClipBounds=lifeOriginalClip;TitleSonic=saved;}
   else{EntityTitleLogo*e=&lifecycleLogos[n];if(e->type==TITLELOGO_PRESSSTART&&!lifePromptReady)continue;e->inkEffect=INK_ALPHA;e->alpha=alpha;lifecycleContext((Entity*)e,TitleLogo_Draw);}
  }
  if(changed)end();
 }else if(lifecycleMode==3){
  lifecycleGameOverContext(GameOver_Draw);
 }else{
  lifecycleExitActorsDraw();
 }
 lifeDrawing=0;
}
static void lifecycleRequestExit(void){
 if(lifecycleMode==3){quitNow();return;}if(lifecycleMode==2)return;
 if(!ready||lifecycleMode==1||!Player||(!overlay&&!testMode)){quitNow();return;}
 setGameplayPaused(0);if(terrainDragging)editorDropTerrain();dragging=terrainDragging=0;dragItemSlot=-1;releaseGameCapture();DebugMode->debugActive=false;
 memset(&lifecycleExitObject,0,sizeof(lifecycleExitObject));memset(&lifecycleExit,0,sizeof(lifecycleExit));memset(lifeExitActors,0,sizeof(lifeExitActors));
 lifecycleExitObject.aniFrames=RSDK.LoadSpriteAnimation("UI/Diorama.bin",SCOPE_STAGE);lifecycleExitObject.sonicFrames=RSDK.LoadSpriteAnimation("Players/Sonic.bin",SCOPE_STAGE);
 lifeExitActorCount=1;lifecycleExitActorInit(0,player(),SLOT_PLAYER1);
 if(exitWithBuddy&&buddyCharacter&&RSDK_GET_ENTITY(SLOT_PLAYER2,Player)->classID==Player->classID){lifeExitActorCount=2;lifecycleExitActorInit(1,RSDK_GET_ENTITY(SLOT_PLAYER2,Player),SLOT_PLAYER2);}
 lifecycleMode=2;lifeTicks=lifeExitFade=0;sceneOpacity=255;lifeExitDeadline=GetTickCount64()+20000;if(overlay)SetTimer(overlay,25003,200,NULL);
 int sonic=0;for(int n=0;n<lifeExitActorCount;n++)sonic|=lifeExitActors[n].nativeSonic;
 if(sonic&&exitAudioEnabled&&soundEnabled&&effectsEnabled){uint16(*sound)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_LifecycleExitSfx");uint16 id=sound?sound():(uint16)-1;if(id!=(uint16)-1){RSDK.PlaySfx(id,false,255);logLine("EXIT native OuttaHere voice played");}}
 char line[160];snprintf(line,sizeof(line),"EXIT characters started main=%d participants=%d buddyEnabled=%d",player()->characterID,lifeExitActorCount,exitWithBuddy);logLine(line);
}
static int lifecycleTestCommand(const char*command){
 int n,a,b;
 if(!strncmp(command,"gameoverfixture",15)){infiniteLives=0;player()->lives=1;beginDeath();return 1;}
 if(!strncmp(command,"gameoverexitfixture",19)&&lifecycleMode==3){lifeGameOver->timer=419;lifeGameOver->state=GameOver_State_Wait;lifecycleGameOverContext(GameOver_Update);return 1;}
 if(!strncmp(command,"gameoverreport",14)&&lifecycleMode==3){char note[140];snprintf(note,sizeof(note),"GAME OVER ticks=%d timer=%d entering=%d waiting=%d leaving=%d",lifeTicks,lifeGameOver->timer,lifeGameOver->state==GameOver_State_EnterLetters,lifeGameOver->state==GameOver_State_Wait,lifeGameOver->state==GameOver_State_ExitLetters);logLine(note);return 1;}
 if(sscanf(command,"sequenceaudio %d %d",&a,&b)==2){introAudioEnabled=a!=0;exitAudioEnabled=b!=0;return 1;}
 if(!strncmp(command,"sequenceforeign",15)){Music_PlayTrack(TRACK_STAGE);return 1;}
 if(!strncmp(command,"sequenceprofile",15)){int old=testMode;testMode=0;saveOption("IntroAudio",introAudioEnabled);saveOption("ExitAudio",exitAudioEnabled);testMode=old;return 1;}
 if(!strncmp(command,"sequencereport",14)){char note[160];snprintf(note,sizeof(note),"SEQUENCE introAudio=%d exitAudio=%d fade=%d stream=%d track=%s",introAudioEnabled,exitAudioEnabled,lifeDropFade,RSDK.ChannelActive(0),lifecycleTitleTrack);logLine(note);return 1;}
 if(!strncmp(command,"introclickoutside",17)){lifecycleClick(-100,-100);return 1;}
 if(sscanf(command,"intro %d",&n)==1){startupAnimation=CLAMP(n,0,2);lifecycleBeginIntro(startupAnimation);return 1;}
 if(!strncmp(command,"introstart",10)){if(strstr(command,"space"))lifeTestKeyboard=2;else if(strstr(command,"keyboard"))lifeTestKeyboard=1;else if(strstr(command,"controller"))lifeTestController=1;else if(strstr(command,"emblem"))lifecycleClick((lifeEmblemBounds.left+lifeEmblemBounds.right)/2,(lifeEmblemBounds.top+lifeEmblemBounds.bottom)/2);else if(strstr(command,"sonic"))lifecycleClick(lifecycleSonic.position.x>>16,lifecycleSonic.position.y>>16);else if(strstr(command,"mouse"))lifecycleClick((lifePromptBounds.left+lifePromptBounds.right)/2,(lifePromptBounds.top+lifePromptBounds.bottom)/2);else lifecycleStart();return 1;}
 if(sscanf(command,"introsetting %d",&n)==1){startupAnimation=CLAMP(n,0,2);int was=testMode;testMode=0;saveInteger("StartupAnimation",startupAnimation);testMode=was;return 1;}
 if(!strncmp(command,"exitreport",10)){
  int active=0,visible=0;long long movement=0;for(int n=DESKTOP_ACTOR_COUNT;n<ENTITY_COUNT;n++){Entity*e=RSDK_GET_ENTITY_GEN(n);if(e->classID&&e->active!=ACTIVE_NEVER){active++;visible+=e->visible!=0;movement+=(long long)e->position.x+e->position.y;}}
  char line[200];snprintf(line,sizeof(line),"EXIT REPORT mode=%d ticks=%d alpha=%d fade=%d active=%d visible=%d positions=%lld terrain=%d",lifecycleMode,lifeTicks,sceneOpacity,lifeExitFade,active,visible,movement,terrainVisible);logLine(line);return 1;
 }
 if(!strncmp(command,"introreport",11)){char line[230];UIDiorama_StateInfo_Exit*info=(void*)lifecycleExit.values;snprintf(line,sizeof(line),"LIFECYCLE mode=%d setting=%d ticks=%d prompt=%d leaving=%d sonicFrame=%d fingerFrame=%d character=%d exitFrame=%d moving=%d",lifecycleMode,startupAnimation,lifeTicks,lifePromptReady,introLeaving,lifecycleSonic.animatorSonic.frameID,lifecycleSonic.animatorFinger.frameID,player()->characterID,info->sonicAnimator.frameID,info->processVelocity);logLine(line);return 1;}
 if(!strncmp(command,"exitrequest",11)){if(strstr(command,"close")&&overlay)SendMessageA(overlay,WM_CLOSE,0,0);else if(strstr(command,"hotkey")&&overlay)SendMessageA(overlay,WM_HOTKEY,2,0);else lifecycleRequestExit();return 1;}
 return 0;
}
