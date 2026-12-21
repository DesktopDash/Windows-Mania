// Native attack states in a display-sized arena, with owned set pieces.
static int meterCount,meterSlots,meterLeft,meterRight,meterTop,meterFloor,meterLastValve;
static int meterGapCenter,meterNextGap,meterRoofFade;
static int(*meterScenery)(int,int*);static void(*meterSceneryRender)(int*,uint32*,uint16*,int);
static int meterBossEntity(Entity *e){
 if(!e||!e->classID||boss.kind!=14)return 0;
 int slot=RSDK.GetEntitySlot(e);return slot>=boss.base&&slot<boss.base+meterSlots;
}
static void meterClear(void){if(meterScenery)meterScenery(0,NULL);}
static void meterSetGap(int center){
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
 meterGapCenter=center;
 for(int n=0;n<2;n++){
  EntitySpikes*sp=RSDK_GET_ENTITY(boss.base+3+meterCount+n,Spikes);
  int span=n?meterRight-(center+96):center-96-meterLeft;
  sp->count=CLAMP(span/16,2,255);sp->type=SPIKES_DOWN;
  sp->position=(Vector2){fixed(n?meterRight-sp->count*8:meterLeft+sp->count*8),fixed(meterTop+16)};
  SceneInfo->entity=(Entity*)sp;SceneInfo->entitySlot=boss.base+3+meterCount+n;Spikes_Create(INT_TO_VOID(SPIKES_DOWN));sp->active=ACTIVE_NORMAL;sp->isPermanent=true;
 }
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;
}
int Desktop_MeterRoofTransition(EntitySpikes*sp){
 return ready&&boss.kind==14&&meterRoofFade>0&&meterBossEntity((Entity*)sp)&&RSDK.GetEntitySlot(sp)>=boss.base+3+meterCount;
}
static void meterTick(void){
 if(meterRoofFade&&!boss.finish){
  int age=37-meterRoofFade;
  if(age==18)meterSetGap(meterNextGap);
  int alpha=age<=18?(18-age)*255/18:MIN(255,(age-18)*255/18);
  for(int n=0;n<2;n++){EntitySpikes*sp=RSDK_GET_ENTITY(boss.base+3+meterCount+n,Spikes);sp->inkEffect=alpha<255?INK_ALPHA:INK_NONE;sp->alpha=alpha;}
  --meterRoofFade;
 }
 if(!boss.finish||boss.finish>24)return;for(int s=boss.base;s<boss.base+meterSlots;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(e->classID){e->inkEffect=INK_ALPHA;e->alpha=boss.finish*255/24;}}}
static void meterShiftAnchors(int dx,int dy){
 meterGapCenter+=dx>>16;meterNextGap+=dx>>16;meterLeft+=dx>>16;meterRight+=dx>>16;meterTop+=dy>>16;meterFloor+=dy>>16;
 arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;
 int shift[2]={dx>>16,dy>>16};if(meterScenery)meterScenery(2,shift);
}
static void spawnMeterBoss(void){
 if(!bossLoad("MeterDroid","OOZ1")||!bossLoad("Valve","OOZ1")||!bossLoad("GasPlatform","OOZ1")){
  logLine("METER native assets unavailable");removeBosses();return;
 }
 meterLeft=wx(mainMonitor.left);meterRight=wx(mainMonitor.right);meterTop=wy(mainMonitor.top);
 int x=(meterLeft+meterRight)/2;meterFloor=bossFloor(x);
 arenaLockLeft=meterLeft;arenaLockRight=meterRight;arenaLockTop=meterTop;arenaLockBottom=meterFloor;
 meterCount=CLAMP((meterRight-meterLeft+63)/64,4,30);meterSlots=meterCount+5;
 int s=bossBlock(meterSlots);if(s<0){removeBosses();return;}
 boss.base=boss.root=bossSlot=s;boss.phase=1;meterGapCenter=meterNextGap=x;meterRoofFade=0;meterLastValve=RSDK.Rand(0,2);
 MeterDroid->boundsL=fixed(meterLeft+48);MeterDroid->boundsR=fixed(meterRight-48);
 MeterDroid->boundsM=fixed(x);MeterDroid->boundsT=fixed(meterTop+48);MeterDroid->boundsB=fixed(meterFloor-8);
 HMODULE module=GetModuleHandle(NULL);meterScenery=(void*)GetProcAddress(module,"Desktop_MeterScenery");meterSceneryRender=(void*)GetProcAddress(module,"Desktop_MeterSceneryRender");
 int scenery[4]={meterLeft,meterRight,meterFloor,meterCount};if(meterScenery)meterScenery(1,scenery);
 Entity *saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
 int platformFrames=RSDK.LoadSpriteAnimation("OOZ/Platform.bin",SCOPE_STAGE);
 for(int n=0;n<meterSlots;n++){
  int id=n==0?MeterDroid->classID:n<3?Valve->classID:n<3+meterCount?GasPlatform->classID:Spikes->classID;
  RSDK.ResetEntitySlot(s+n,id,NULL);Entity *e=RSDK_GET_ENTITY_GEN(s+n);
  e->active=ACTIVE_NORMAL;e->visible=e->interaction=true;e->isPermanent=true;
  SceneInfo->entity=e;SceneInfo->entitySlot=s+n;
  if(n==0){EntityMeterDroid *h=(EntityMeterDroid*)e;
   h->position=(Vector2){fixed(x+128),fixed(meterFloor-112)};h->origin=h->position;
   h->state=MeterDroid_State_Idle;h->stateDraw=MeterDroid_Draw_Normal;
  }else if(n<3){EntityValve *v=(EntityValve*)e;
   v->position=(Vector2){fixed(n==1?meterLeft+80:meterRight-80),fixed(meterFloor-(n==1?100:132))};v->direction=n==1?FLIP_X:FLIP_NONE;
  }else if(n<3+meterCount){EntityGasPlatform *g=(EntityGasPlatform*)e;
   g->type=GASPLATFORM_BOSS;g->position=(Vector2){fixed(meterLeft+24+(n-3)*(meterRight-meterLeft-48)/(meterCount-1)),fixed(meterFloor-4)};
   g->drawPos=g->centerPos=g->position;g->state=Platform_State_Fixed;
   RSDK.SetSpriteAnimation(platformFrames,0,&g->animator,true,2);
   RSDK.SetSpriteAnimation(platformFrames,2,&g->gasAnimator,true,0);
   // These caps appear beneath existing players, rather than being loaded
   // before the player enters the retail arena. Never treat that as a crush.
   g->stateCollide=Platform_Collision_Solid_NoCrush;
  }else{EntitySpikes *sp=(EntitySpikes*)e;
   int span=(meterRight-meterLeft-192)/2;
   sp->count=CLAMP(span/16,1,255);sp->type=SPIKES_DOWN;
   sp->position=(Vector2){fixed(n==3+meterCount?meterLeft+sp->count*8:meterRight-sp->count*8),fixed(meterTop+16)};
   Spikes_Create(INT_TO_VOID(SPIKES_DOWN));sp->active=ACTIVE_NORMAL;sp->isPermanent=true;
  }
 }
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;
 bossTheme(1);logLine("METER display arena: grounded vents, retail pipe supports, alternating valves and roof spikes");
}
int Desktop_MeterDroidChooseValve(EntityMeterDroid *h){
 if(!ready||boss.kind!=14||RSDK.GetEntitySlot(h)!=boss.root)return 0;
 meterLastValve^=1;EntityValve *v=RSDK_GET_ENTITY(boss.base+1+meterLastValve,Valve);
 h->targetValve=v;h->direction=v->direction^FLIP_X;
 h->targetPos=(Vector2){v->position.x+(v->direction==FLIP_NONE?fixed(46):-fixed(46)),v->position.y-fixed(12)};
 h->moveVel.x=(h->targetPos.x-h->position.x)>>11;h->moveVel.y=(h->targetPos.y-h->position.y)>>11;
 h->velocity=(Vector2){0,0};return 1;
}
int Desktop_MeterDroidPopPlatforms(void){
 if(!ready||boss.kind!=14)return 0;
 // Choose a different vent-aligned opening, then give a full three-second
 // warning before the first cap launches. Geometry changes only at zero alpha.
 int candidates[32],count=0;
 for(int n=0;n<meterCount;n++){int x=RSDK_GET_ENTITY(boss.base+3+n,GasPlatform)->centerPos.x>>16;if(x>=meterLeft+144&&x<=meterRight-144&&abs(x-meterGapCenter)>=96)candidates[count++]=x;}
 meterNextGap=count?candidates[RSDK.Rand(0,count)]:meterGapCenter;
 meterRoofFade=36;
 for(int n=0;n<meterCount;n++){EntityGasPlatform *g=RSDK_GET_ENTITY(boss.base+3+n,GasPlatform);
  if(g->classID==GasPlatform->classID){g->type=GASPLATFORM_BOSS;g->timer=179+(meterLastValve?meterCount-1-n:n)*80/(meterCount-1);g->active=ACTIVE_NORMAL;g->state=GasPlatform_State_Shaking;}}
 return 1;
}
int Desktop_GasLaunchVelocity(EntityGasPlatform*g,int nativeVelocity){
 if(!ready||!meterBossEntity((Entity*)g))return nativeVelocity;
 // The cap needs enough room above it for a standing character. Solve the
 // discrete native gravity step without rounding the launch up a whole pixel.
 double gravity=0x3800/65536.0,travel=MAX(32,meterFloor-4-(meterTop+64));
 return -(int)((sqrt(gravity*gravity+8.0*gravity*travel)-gravity)*32768.0);
}
int Desktop_MeterDroidUpdate(EntityMeterDroid *h){
 if(!ready||boss.kind!=14)return 0;
 if(additionalHeld()||DebugMode->debugActive)return 1;
 if(h->invincibilityTimer>0)--h->invincibilityTimer;
 if(h->state==MeterDroid_State_Destroyed&&h->timer>=89){destroyEntity(h);bossFinish();return 1;}
 // Native fixed acceleration assumes the original short valve approaches.
 if(h->state==MeterDroid_State_MoveToValve){h->moveVel=(Vector2){0,0};h->velocity.x=CLAMP((h->targetPos.x-h->position.x)/16,-fixed(6),fixed(6));h->velocity.y=CLAMP((h->targetPos.y-h->position.y)/16,-fixed(4),fixed(4));}
 Desktop_BossPalette(1);StateMachine_Run(h->state);Desktop_BossPalette(0);
 return 1;
}
