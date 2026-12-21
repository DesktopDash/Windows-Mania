// Retail compactor, magnetic trash and Orbinauts, entered from a small
// boardable rubbish platform rather than by replacing the desktop scene.
static int squeezeSlots,squeezeManager,squeezeStarter,squeezeCenter,squeezeFloor,squeezeJump[DESKTOP_ACTOR_COUNT];
static int squeezeEntity(Entity*e){
 if(boss.kind!=18||!e||!e->classID)return 0;int slot=RSDK.GetEntitySlot(e);
 return (slot>=boss.base&&slot<boss.base+squeezeSlots&&((BigSqueeze&&e->classID==BigSqueeze->classID)||(FBZSinkTrash&&e->classID==FBZSinkTrash->classID)||(Eggman&&e->classID==Eggman->classID)||(LightBarrier&&e->classID==LightBarrier->classID)||(Button&&e->classID==Button->classID)))||(FBZTrash&&e->classID==FBZTrash->classID);
}
static void squeezeClear(void){if(bossArena)bossArena(0,NULL);if(BigSqueeze){BigSqueeze->isCrushing=false;BigSqueeze->crushTimer=0;}if(Soundboard)RSDK.StopSfx(RSDK.GetSfx("Stage/Rumble.wav"));}
static void squeezeShift(int dx,int dy){
 bossWindowShift(dx,dy);squeezeCenter+=dx>>16;squeezeFloor+=dy>>16;arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;
 BigSqueeze->boundsB+=dy;BigSqueeze->crusherX[BIGSQUEEZE_CRUSHER_L]+=dx;BigSqueeze->crusherX[BIGSQUEEZE_CRUSHER_R]+=dx;int data[2]={dx>>16,dy>>16};if(bossArena)bossArena(2,data);
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!squeezeEntity(e))continue;e->position.x+=dx;e->position.y+=dy;if(e->classID==FBZTrash->classID){EntityFBZTrash*t=(EntityFBZTrash*)e;t->startPos.x+=dx;t->startPos.y+=dy;t->targetPos.x+=dx;t->targetPos.y+=dy;}}
}
static void squeezeActivate(void){
 if(boss.kind!=18||boss.phase)return;boss.phase=1;boss.entryTicks=0;int enable=1;bossArena(4,&enable);
 for(int n=0;n<squeezeSlots;n++){Entity*e=RSDK_GET_ENTITY_GEN(boss.base+n);if(e->classID){e->active=ACTIVE_NORMAL;e->visible=true;}}
 destroyEntitySlot(squeezeStarter);
 EntityBigSqueeze*m=RSDK_GET_ENTITY(squeezeManager,BigSqueeze);m->visible=false;m->setupTimer=1;m->state=BigSqueeze_StateManager_SetupEggman;
 EntityEggman*egg=m->eggman;egg->direction=FLIP_X;egg->animID=0;egg->state=Eggman_State_ProcessThenSet;RSDK.SetSpriteAnimation(Eggman->aniFrames,2,&egg->animator,true,0);
 bossWindowTransport(squeezeCenter,squeezeFloor);bossTheme(1);logLine("SQUEEZE boarded; native Eggman/button entrance started");
}
static void squeezeTick(void){
 if(boss.kind!=18)return;
 if(boss.phase){bossWindowAge++;
  boss.entryTicks=MIN(24,boss.entryTicks+1);int alpha=boss.finish?MIN(255,boss.finish*255/24):boss.entryTicks*255/24;
  if(boss.entryTicks<=24||boss.finish)for(int n=0;n<squeezeSlots;n++){Entity*e=RSDK_GET_ENTITY_GEN(boss.base+n);if(squeezeEntity(e)){e->inkEffect=alpha<255?INK_ALPHA:INK_NONE;e->alpha=alpha;}}
  if(boss.phase==2&&!boss.finish){arenaLockLeft=(BigSqueeze->crusherX[BIGSQUEEZE_CRUSHER_L]>>16)+24;arenaLockRight=(BigSqueeze->crusherX[BIGSQUEEZE_CRUSHER_R]>>16)-24;}
  if(boss.finish&&boss.finish<=24){int old=BigSqueeze->boundsB,dy=MIN(fixed(8),fixed(squeezeFloor)-old);if(dy>0){BigSqueeze->boundsB+=dy;for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID!=Player->classID||!p->onGround)continue;Hitbox*b=Player_GetHitbox(p);if(b&&abs(p->position.y+fixed(b->bottom)-old)<fixed(4))p->position.y+=dy;}}}
  return;
 }
 EntityFBZSinkTrash*starter=RSDK_GET_ENTITY(squeezeStarter,FBZSinkTrash);
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p))continue;
  if(abs((p->position.x>>16)-squeezeCenter)>64)continue;
  if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)squeezeJump[s]=1;
  if(squeezeJump[s]&&Player_CheckCollisionPlatform(p,starter,&starter->hitboxTrash)){squeezeActivate();break;}
 }
}
static void spawnSqueezeBoss(void){
 const char*names[]={"BigSqueeze","FBZTrash","FBZSinkTrash","Eggman","LightBarrier","Button"};for(int n=0;n<6;n++)if(!bossLoad(names[n],"FBZ")){removeBosses();return;}
 Eggman->aniFrames=RSDK.LoadSpriteAnimation("Eggman/EggmanFBZ.bin",SCOPE_STAGE);Button->hasEggman=true;Button->aniFrames=RSDK.LoadSpriteAnimation("FBZ/Button.bin",SCOPE_STAGE);
 HMODULE module=GetModuleHandle(NULL);bossArena=(void*)GetProcAddress(module,"Desktop_BossArena");bossArenaRender=(void*)GetProcAddress(module,"Desktop_BossArenaRender");bossArenaComposite=(void*)GetProcAddress(module,"Desktop_BossArenaComposite");
 int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(module,"Desktop_BossLayout");int rows[2048*12],count=layout?layout("FBZ","1",rows,2048):0,*root=NULL;
 for(int n=0;n<count;n++)if(rows[n*12]==18&&rows[n*12+4]==0)root=rows+n*12;
 if(!root||!bossArena){logLine("SQUEEZE authored room unavailable");removeBosses();return;}
 int sourceX=root[2]>>16,sourceFloor=1776,selected[256],used=0;
 for(int n=0;n<count&&used<255;n++){int*r=rows+n*12;if(r[0]>=18&&r[0]<=23&&abs((r[2]>>16)-sourceX)<320&&(r[3]>>16)>=sourceFloor-400&&(r[3]>>16)<=sourceFloor+96)selected[used++]=n;}
 squeezeSlots=used+1;int base=bossBlock(squeezeSlots);if(base<0){removeBosses();return;}boss.base=base;boss.phase=0;squeezeStarter=base+used;squeezeManager=-1;
 squeezeCenter=wx((mainMonitor.left+mainMonitor.right)/2);squeezeFloor=wy((mainMonitor.top+mainMonitor.bottom)/2)+144;
 int data[8]={6,sourceX,sourceFloor,squeezeCenter,squeezeFloor,320,-320,32};if(!bossArena(1,data)){removeBosses();return;}int enable=0;bossArena(4,&enable);int collisionMin=sourceFloor-128;bossArena(22,&collisionMin);bossWindowOpen(squeezeCenter-320,squeezeFloor-320,squeezeCenter+320,squeezeFloor+32);
 arenaLockLeft=squeezeCenter-256;arenaLockRight=squeezeCenter+256;arenaLockTop=MAX(wy(mainMonitor.top),squeezeFloor-320);arenaLockBottom=squeezeFloor;
 int eggSlot=-1;Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
 BigSqueeze->boundsB=fixed(squeezeFloor);BigSqueeze->isCrushing=false;BigSqueeze->crushTimer=0;
 for(int n=0;n<used;n++){int*r=rows+selected[n]*12,id=r[0]==18?BigSqueeze->classID:r[0]==19?FBZTrash->classID:r[0]==20?FBZSinkTrash->classID:r[0]==21?Eggman->classID:r[0]==22?LightBarrier->classID:Button->classID;
  RSDK.ResetEntitySlot(base+n,id,NULL);Entity*e=RSDK_GET_ENTITY_GEN(base+n);e->position=(Vector2){r[2]+fixed(squeezeCenter-sourceX),r[3]+fixed(squeezeFloor-sourceFloor)};SceneInfo->entity=e;SceneInfo->entitySlot=base+n;
  if(r[0]==18){EntityBigSqueeze*b=(EntityBigSqueeze*)e;b->type=r[4];BigSqueeze_Create(NULL);b->state=StateMachine_None;if(b->type==BIGSQUEEZE_MANAGER)squeezeManager=base+n;else if(b->type==BIGSQUEEZE_BOSS)boss.root=bossSlot=base+n;else BigSqueeze->crusherX[b->type]=b->position.x;}
  else if(r[0]==19){EntityFBZTrash*t=(EntityFBZTrash*)e;t->type=r[4];t->frameID=r[5];FBZTrash_Create(NULL);}
  else if(r[0]==20){EntityFBZSinkTrash*t=(EntityFBZSinkTrash*)e;t->type=r[4];t->size=(Vector2){r[5],r[6]};t->position.y=BigSqueeze->boundsB+t->size.y/2;FBZSinkTrash_Create(NULL);}
  else if(r[0]==21){eggSlot=base+n;Eggman_Create(NULL);}
  else if(r[0]==22){EntityLightBarrier*l=(EntityLightBarrier*)e;l->size=r[4];l->enabled=true;LightBarrier_Create(NULL);}
  else{EntityButton*b=(EntityButton*)e;b->type=r[4];b->walkOnto=r[5];b->tag=r[6];Button_Create(NULL);RSDK.SetSpriteAnimation(Button->aniFrames,0,&b->buttonAnimator,true,0);RSDK.SetSpriteAnimation(Button->aniFrames,0,&b->baseAnimator,true,1);}
  e->active=ACTIVE_NEVER;e->visible=false;e->isPermanent=true;
 }
 if(squeezeManager<0||eggSlot<0){SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;removeBosses();return;}
 RSDK_GET_ENTITY(squeezeManager,BigSqueeze)->eggman=RSDK_GET_ENTITY(eggSlot,Eggman);
 RSDK.ResetEntitySlot(squeezeStarter,FBZSinkTrash->classID,NULL);EntityFBZSinkTrash*t=RSDK_GET_ENTITY(squeezeStarter,FBZSinkTrash);t->position=(Vector2){fixed(squeezeCenter),fixed(squeezeFloor-16)};t->type=FBZSINKTRASH_SOLID;t->size=(Vector2){fixed(96),fixed(32)};SceneInfo->entity=(Entity*)t;SceneInfo->entitySlot=squeezeStarter;FBZSinkTrash_Create(NULL);t->active=ACTIVE_NORMAL;t->isPermanent=true;
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;memset(squeezeJump,0,sizeof(squeezeJump));bossMusicSilence=0;restoreDesktopMusic();logLine("SQUEEZE retail set pieces and framed arena prepared");squeezeActivate();
}
int Desktop_SqueezeUpdate(EntityBigSqueeze*h){
 if(!ready||boss.kind!=18)return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;
 if(h->type==BIGSQUEEZE_MANAGER&&h->state==BigSqueeze_StateManager_SetupArena){
  if(h->eggman->state==Eggman_State_ProcessAnimation){h->setupTimer=0;h->state=BigSqueeze_StateManager_SetupBoss;BigSqueeze->boundsB=fixed(squeezeFloor);h->eggman->state=Eggman_State_ProcessThenSet;h->eggman->animID=0;}
  return 1;
 }
 if(h->type==BIGSQUEEZE_BOSS&&h->state==BigSqueeze_StateBoss_Destroyed&&h->setupTimer>=79){destroyEntity(h);BigSqueeze->isCrushing=false;bossFinish();return 1;}
 bool32 clock=SceneInfo->timeEnabled;Desktop_BossPalette(1);StateMachine_Run(h->state);Desktop_BossPalette(0);SceneInfo->timeEnabled=clock;if(h->type==BIGSQUEEZE_MANAGER&&h->state==BigSqueeze_StateManager_HandleBoss)boss.phase=2;return 1;
}

void Desktop_SqueezeRods(EntityBigSqueeze*h){if(!ready||boss.kind!=18||!bossWindowKind)return;Vector2 p=h->position;int right=h->type==BIGSQUEEZE_CRUSHER_R;int edge=right?bossWindowRect.right:bossWindowRect.left;int end=(h->position.x>>16)+(right?216:-216);for(int n=0;n<8&&(right?end<edge:end>edge);n++){p.x+=fixed(right?160:-160);RSDK.DrawSprite(&h->animator,&p,false);end+=right?160:-160;}}
