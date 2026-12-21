// Native pendulum/bumper fight, with the original lift floor held stationary
// while its authored shaft, spikes and launch poles travel past the desktop.
static int spiderCenter,spiderFloor,spiderSourceFloor,spiderSourceStart,spiderSlots,spiderStarter,spiderJump[DESKTOP_ACTOR_COUNT];
static int spiderPieceSlot[32],spiderPieceY[32],spiderPieces,spiderExitAge;
static void(*spiderGetClip)(int*);static int spiderClipSaved[4],spiderClipActive;
static int spiderEntity(Entity*e){
 if(boss.kind!=19||!e||!e->classID)return 0;
 if(SpiderMobile&&e->classID==SpiderMobile->classID)return 1;
 int slot=RSDK.GetEntitySlot(e);return slot>=boss.base&&slot<boss.base+spiderSlots&&((Spikes&&e->classID==Spikes->classID)||(PropellerShaft&&e->classID==PropellerShaft->classID)||(Button&&e->classID==Button->classID));
}
static void spiderClear(void){
 if(bossArena)bossArena(0,NULL);if(SpiderMobile)RSDK.StopSfx(SpiderMobile->sfxElevator);
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID==Player->classID&&p->animator.animationID==ANI_SHAFT_SWING){p->state=Player_State_Air;p->onGround=false;p->drawGroup=Zone->playerDrawGroup[0];RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);}}
}
static void spiderPlacePieces(void){
 for(int n=0;n<spiderPieces;n++){Entity*e=RSDK_GET_ENTITY_GEN(spiderPieceSlot[n]);if(!spiderEntity(e))continue;e->position.y=fixed(spiderFloor+spiderPieceY[n]-spiderSourceFloor);}
 int offset=spiderSourceFloor-spiderSourceStart;if(bossArena)bossArena(6,&offset);
}
static void spiderShift(int dx,int dy){
 bossWindowShift(dx,dy);spiderCenter+=dx>>16;spiderFloor+=dy>>16;arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;
 int shift[2]={dx>>16,dy>>16};if(bossArena)bossArena(2,shift);
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!spiderEntity(e))continue;e->position.x+=dx;e->position.y+=dy;if(e->classID==SpiderMobile->classID){EntitySpiderMobile*h=(EntitySpiderMobile*)e;h->origin.x+=dx;h->origin.y+=dy;if(s==boss.root){Entity*save=SceneInfo->entity;SceneInfo->entity=e;SpiderMobile_UpdateLimbPositions();SceneInfo->entity=save;}}}
}
static void spiderActivate(void){
 if(boss.kind!=19||boss.phase)return;boss.phase=1;boss.entryTicks=0;spiderExitAge=0;destroyEntitySlot(spiderStarter);
 int enabled=1;bossArena(4,&enabled);EntitySpiderMobile*h=RSDK_GET_ENTITY(boss.root,SpiderMobile);
 h->active=ACTIVE_NORMAL;h->visible=false;h->state=SpiderMobile_StateBody_SetupArena;h->timer=0;
 for(int n=0;n<spiderPieces;n++){Entity*e=RSDK_GET_ENTITY_GEN(spiderPieceSlot[n]);e->active=ACTIVE_NORMAL;e->visible=e->classID==Spikes->classID;}
 bossWindowTransport(spiderCenter,spiderFloor);bossTheme(1);logLine("SPIDER lift boarded; native drop entrance and scrolling shaft started");
}
static void spiderTick(void){
 if(boss.kind!=19)return;
 if(boss.phase){bossWindowAge++;if(bossArena){int age=bossWindowAge;bossArena(17,&age);}
  boss.entryTicks=MIN(24,boss.entryTicks+1);
  if(boss.finish&&boss.finish<=24&&spiderFloor<bossFloor(spiderCenter)){
   int old=spiderFloor,dy=MIN(2,bossFloor(spiderCenter)-old);spiderShift(0,fixed(dy));
   for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);Hitbox*b=p->classID==Player->classID?Player_GetHitbox(p):NULL;if(b&&p->onGround&&abs((p->position.y>>16)+b->bottom-old)<=4)p->position.y+=fixed(dy);}
  }
  return;
 }
 EntityButton*panel=RSDK_GET_ENTITY(spiderStarter,Button);Hitbox box={-24,-8,24,8};
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p))continue;
  if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)spiderJump[s]=1;
  if(spiderJump[s]&&Player_CheckCollisionPlatform(p,panel,&box)){spiderActivate();break;}
 }
}
static void spawnSpiderBoss(void){
 const char*names[]={"SpiderMobile","PropellerShaft","Button"};for(int n=0;n<3;n++)if(!bossLoad(names[n],"FBZ")){removeBosses();return;}
 HMODULE mod=GetModuleHandle(NULL);bossArena=(void*)GetProcAddress(mod,"Desktop_BossArena");bossArenaRender=(void*)GetProcAddress(mod,"Desktop_BossArenaRender");bossArenaComposite=(void*)GetProcAddress(mod,"Desktop_BossArenaComposite");spiderGetClip=(void*)GetProcAddress(mod,"Desktop_GetClipBounds");
 int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(mod,"Desktop_BossLayout");int rows[2048*12],count=layout?layout("FBZ","2",rows,2048):0,*root=NULL;
 for(int n=0;n<count;n++)if(rows[n*12]==24)root=rows+n*12;
 if(!root||!bossArena){removeBosses();return;}
 int sourceX=root[5]>>16;spiderSourceFloor=spiderSourceStart=(root[6]>>16)-32;
 spiderCenter=wx((mainMonitor.left+mainMonitor.right)/2);spiderFloor=wy((mainMonitor.top+mainMonitor.bottom)/2)+88;
 int selected[32];spiderPieces=0;
 for(int n=0;n<count&&spiderPieces<32;n++){int*r=rows+n*12;if((r[0]==4||r[0]==25)&&abs((r[2]>>16)-sourceX)<212&&(r[3]>>16)>=5400&&(r[3]>>16)<spiderSourceFloor)selected[spiderPieces++]=n;}
 spiderSlots=spiderPieces+2;int base=bossBlock(spiderSlots);if(base<0){removeBosses();return;}boss.base=boss.root=bossSlot=base;spiderStarter=base+spiderSlots-1;boss.phase=0;
 int data[8]={7,sourceX,spiderSourceStart,spiderCenter,spiderFloor,212,-208,32};if(!bossArena(1,data)){removeBosses();return;}int enable=0;bossArena(4,&enable);bossWindowOpen(spiderCenter-212,spiderFloor-208,spiderCenter+212,spiderFloor+32);
 arenaLockLeft=spiderCenter-212;arenaLockRight=spiderCenter+212;arenaLockTop=MAX(wy(mainMonitor.top),spiderFloor-208);arenaLockBottom=spiderFloor;
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
 RSDK.ResetEntitySlot(base,SpiderMobile->classID,NULL);EntitySpiderMobile*h=RSDK_GET_ENTITY(base,SpiderMobile);h->origin=(Vector2){fixed(spiderCenter),fixed(spiderFloor-208)};h->position=h->origin;h->active=ACTIVE_NEVER;h->isPermanent=true;
 for(int n=0;n<spiderPieces;n++){
  int*r=rows+selected[n]*12,slot=base+1+n;spiderPieceSlot[n]=slot;spiderPieceY[n]=r[3]>>16;
  RSDK.ResetEntitySlot(slot,r[0]==4?Spikes->classID:PropellerShaft->classID,NULL);Entity*e=RSDK_GET_ENTITY_GEN(slot);e->position=(Vector2){r[2]+fixed(spiderCenter-sourceX),fixed(spiderFloor+spiderPieceY[n]-spiderSourceFloor)};SceneInfo->entity=e;SceneInfo->entitySlot=slot;
  if(r[0]==4){EntitySpikes*sp=(EntitySpikes*)e;sp->type=r[4];sp->count=r[5];Spikes_Create(INT_TO_VOID(r[4]));}
  else{EntityPropellerShaft*p=(EntityPropellerShaft*)e;p->size=r[4];PropellerShaft_Create(NULL);}
  e->active=ACTIVE_NEVER;e->visible=false;e->isPermanent=true;
 }
 RSDK.ResetEntitySlot(spiderStarter,Button->classID,NULL);EntityButton*b=RSDK_GET_ENTITY(spiderStarter,Button);b->position=(Vector2){fixed(spiderCenter),fixed(spiderFloor+8)};b->active=ACTIVE_NORMAL;b->isPermanent=true;
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;memset(spiderJump,0,sizeof(spiderJump));bossMusicSilence=0;restoreDesktopMusic();logLine("SPIDER native centered shaft and all characters prepared");spiderActivate();
}
int Desktop_SpiderPlatform(EntitySpiderMobile*h){
 if(!ready||boss.kind!=19)return 0;
 int end=h->state==SpiderMobile_StateBody_MovePlatformToEnd,oldSource=spiderSourceFloor;
 spiderSourceFloor+=(!end&&spiderSourceFloor+32<=5508)?1792:h->offsetY>>16;
 spiderPlacePieces();
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID!=Player->classID)continue;
  for(int n=0;n<spiderPieces;n++){EntityPropellerShaft*pole=RSDK_GET_ENTITY(spiderPieceSlot[n],PropellerShaft);if(pole->classID==PropellerShaft->classID&&(pole->activePlayers&(1<<s))){int dy=oldSource-spiderSourceFloor;if(abs(dy)<16)p->position.y+=fixed(dy)/2;else{pole->activePlayers&=~(1<<s);pole->playerTimers[s]=30;p->state=Player_State_Air;p->drawGroup=Zone->playerDrawGroup[0];}}}
 }
 return 1;
}
int Desktop_SpiderUpdate(EntitySpiderMobile*h){
 if(!ready||boss.kind!=19)return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;
 if(RSDK.GetEntitySlot(h)==boss.root){
  if(h->state==SpiderMobile_StateBody_SetupArena){if(++h->timer>=120){h->timer=0;h->visible=true;h->position=(Vector2){h->origin.x,fixed(arenaLockTop-128)};h->offsetY=-fixed(1);h->armMoveAmplitude=64;h->state=SpiderMobile_StateBody_InitialDrop;RSDK.PlaySfx(SpiderMobile->sfxRecovery,false,255);}return 1;}
  if(h->state==SpiderMobile_StateBody_MovePlatformToEnd){
   if(++h->timer>=30){h->offsetY-=fixed(1);h->timer=0;}
   for(int n=0;n<spiderPieces;n++){EntitySpikes*sp=RSDK_GET_ENTITY(spiderPieceSlot[n],Spikes);if(sp->classID==Spikes->classID&&sp->stateMove<SPIKES_MOVE_DISAPPEAR_FOREVER)sp->stateMove=SPIKES_MOVE_DISAPPEAR_FOREVER;}
   Desktop_SpiderPlatform(h);spiderExitAge++;
   if(spiderSourceFloor<=5224&&spiderExitAge>=180){RSDK.PlaySfx(SpiderMobile->sfxHullClose,false,255);h->state=SpiderMobile_StateBody_FinishedMovingPlatform;bossFinish();}return 1;
  }
  if(h->state==SpiderMobile_StateBody_FinishedMovingPlatform)return 1;
 }
 bool32 clock=SceneInfo->timeEnabled;bossWindowCreating++;Desktop_BossPalette(1);StateMachine_Run(h->state);Desktop_BossPalette(0);bossWindowCreating--;SceneInfo->timeEnabled=clock;h->groundedStore=h->onGround;return 1;
}
void Desktop_SpiderClip(Entity*e,int begin){
 if(begin){
  int owned=spiderEntity(e)||pistonEntity(e)||diveEntity(e);if(owned&&!bossWindowSetClip)bossWindowSetClip=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SetClipBounds");if(owned&&!spiderGetClip)spiderGetClip=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_GetClipBounds");
  spiderClipActive=owned&&boss.phase&&spiderGetClip;
  if(spiderClipActive){int extra=boss.kind==20?64:0;spiderGetClip(spiderClipSaved);bossWindowSetClip(MAX(spiderClipSaved[0],arenaLockLeft-extra),MAX(spiderClipSaved[1],arenaLockTop),MIN(spiderClipSaved[2],arenaLockRight+extra),MIN(spiderClipSaved[3],arenaLockBottom+32));}
 }else if(spiderClipActive){bossWindowSetClip(spiderClipSaved[0],spiderClipSaved[1],spiderClipSaved[2],spiderClipSaved[3]);spiderClipActive=0;}
}
