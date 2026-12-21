// The retail five-piston chamber and both native attack phases. Only the
// camera lock, activation and stage exit are adapted for a desktop encounter.
static int pistonCenter,pistonFloor,pistonSlots,pistonStarter,pistonJump[DESKTOP_ACTOR_COUNT],pistonExitAge;
static int pistonCollapse[6][5],pistonCollapseCount;
static int pistonEntity(Entity*e){if(boss.kind!=20||!e||!e->classID)return 0;if(EggPistonsMKII&&e->classID==EggPistonsMKII->classID)return 1;return RSDK.GetEntitySlot(e)==pistonStarter&&Button&&e->classID==Button->classID;}
static void pistonClear(void){if(bossArena)bossArena(0,NULL);if(EggPistonsMKII){RSDK.StopSfx(EggPistonsMKII->sfxAlarm);EggPistonsMKII->alarmTimer=0;EggPistonsMKII->controller=NULL;EggPistonsMKII->pistonCount=0;}}
static void pistonShift(int dx,int dy){
 bossWindowShift(dx,dy);pistonCenter+=dx>>16;pistonFloor+=dy>>16;arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;
 int shift[2]={dx>>16,dy>>16};if(bossArena)bossArena(2,shift);
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!pistonEntity(e))continue;e->position.x+=dx;e->position.y+=dy;if(e->classID==EggPistonsMKII->classID){EntityEggPistonsMKII*h=(EntityEggPistonsMKII*)e;if(h->type==EGGPISTON_PISTON)h->pistonID+=dy;else if(h->type==EGGPISTON_PLASMABALL)h->pistonID+=dx;}}
}
static void pistonActivate(void){
 if(boss.kind!=20||boss.phase)return;boss.phase=1;boss.entryTicks=0;pistonExitAge=0;destroyEntitySlot(pistonStarter);int enabled=1;bossArena(4,&enabled);
 for(int n=0;n<pistonSlots;n++){Entity*e=RSDK_GET_ENTITY_GEN(boss.base+n);if(e->classID==EggPistonsMKII->classID){e->active=ACTIVE_NORMAL;e->visible=n!=0;}}
 EntityEggPistonsMKII*h=RSDK_GET_ENTITY(boss.root,EggPistonsMKII);h->timer=142;h->state=EggPistonsMKII_State_PistonReveal;
 for(int n=0;n<2;n++){EntityEggPistonsMKII*b=RSDK_GET_ENTITY(boss.base+14+n,EggPistonsMKII);b->velocity.y=-fixed(2);b->timer=64;b->state=EggPistonsMKII_StateBarrier_Solid;}
 bossTheme(1);logLine("PISTONS panel boarded; native reveal and barrier entrance started");
}
static void pistonTick(void){
 if(boss.kind!=20)return;
 if(boss.phase){bossWindowAge++;boss.entryTicks=MIN(24,boss.entryTicks+1);if(bossArena)bossArena(8,NULL);
  if(boss.finish&&boss.finish<=24&&pistonFloor<bossFloor(pistonCenter)){int old=pistonFloor,dy=MIN(2,bossFloor(pistonCenter)-old);pistonShift(0,fixed(dy));for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);Hitbox*b=p->classID==Player->classID?Player_GetHitbox(p):NULL;if(b&&p->onGround&&abs((p->position.y>>16)+b->bottom-old)<=4)p->position.y+=fixed(dy);}}
  return;
 }
 EntityButton*panel=RSDK_GET_ENTITY(pistonStarter,Button);Hitbox box={-24,-8,24,8};
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p))continue;if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)pistonJump[s]=1;if(pistonJump[s]&&Player_CheckCollisionPlatform(p,panel,&box)){pistonActivate();break;}}
}
static void spawnPistonBoss(void){
 if(!bossLoad("EggPistonsMKII","MMZ")||!bossLoad("CollapsingPlatform","MMZ")||!bossLoad("Button","MMZ")){removeBosses();return;}
 HMODULE mod=GetModuleHandle(NULL);bossArena=(void*)GetProcAddress(mod,"Desktop_BossArena");bossArenaRender=(void*)GetProcAddress(mod,"Desktop_BossArenaRender");bossArenaComposite=(void*)GetProcAddress(mod,"Desktop_BossArenaComposite");
 int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(mod,"Desktop_BossLayout");int rows[2048*12],count=layout?layout("MMZ","1",rows,2048):0,*root=NULL;
 for(int n=0;n<count;n++)if(rows[n*12]==26&&rows[n*12+4]==EGGPISTON_CONTROL)root=rows+n*12;
 if(!root||!bossArena){removeBosses();return;}
 int sourceX=root[2]>>16,sourceFloor=2304;pistonCenter=wx((mainMonitor.left+mainMonitor.right)/2);pistonFloor=bossFloor(pistonCenter)-32;
 pistonSlots=17;int base=bossBlock(pistonSlots);if(base<0){removeBosses();return;}boss.base=boss.root=bossSlot=base;pistonStarter=base+16;boss.phase=0;
 int data[8]={24,sourceX,sourceFloor,pistonCenter,pistonFloor,224,-192,32};if(!bossArena(1,data)){removeBosses();return;}int enable=0;bossArena(4,&enable);
 arenaLockLeft=pistonCenter-160;arenaLockRight=pistonCenter+160;arenaLockTop=MAX(wy(mainMonitor.top),pistonFloor-192);arenaLockBottom=pistonFloor;
 EggPistonsMKII->pistonCount=0;EggPistonsMKII->health=8;EggPistonsMKII->invincibilityTimer=0;EggPistonsMKII->isPhase2=false;EggPistonsMKII->pistonID=2;EggPistonsMKII->alarmAngle=EggPistonsMKII->alarmTimer=0;pistonCollapseCount=0;
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
 for(int n=0;n<count;n++){int*r=rows+n*12;
  if(r[0]==27&&r[1]>=root[1]+8&&r[1]<=root[1]+13&&pistonCollapseCount<6){int x=(r[2]>>16)&~7,y=(r[3]>>16)&~7,w=r[5]>>16,h=r[6]>>16;int*c=pistonCollapse[pistonCollapseCount++];c[0]=x-w/2;c[1]=y-h/2;c[2]=x+w/2;c[3]=y+h/2;c[4]=r[7]!=0;}
  if(r[0]!=26||r[1]<root[1]||r[1]>root[1]+15)continue;
  int slot=base+r[1]-root[1];RSDK.ResetEntitySlot(slot,EggPistonsMKII->classID,INT_TO_VOID(EGGPISTON_EMITTER));EntityEggPistonsMKII*h=RSDK_GET_ENTITY(slot,EggPistonsMKII);h->type=r[4];h->direction=r[7];h->position=(Vector2){r[2]+fixed(pistonCenter-sourceX),r[3]+fixed(pistonFloor-sourceFloor)};
  SceneInfo->entity=(Entity*)h;SceneInfo->entitySlot=slot;EggPistonsMKII_Create(NULL);h->active=ACTIVE_NEVER;h->visible=false;h->isPermanent=true;
 }
 RSDK.ResetEntitySlot(pistonStarter,Button->classID,NULL);EntityButton*b=RSDK_GET_ENTITY(pistonStarter,Button);b->position=(Vector2){fixed(pistonCenter),fixed(pistonFloor+8)};b->active=ACTIVE_NORMAL;b->isPermanent=true;
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;memset(pistonJump,0,sizeof(pistonJump));bossMusicSilence=0;restoreDesktopMusic();logLine("PISTONS authored chamber prepared with five pistons and six breakaway covers");int desired=wy((mainMonitor.top+mainMonitor.bottom)/2)+80;pistonShift(0,fixed(desired-pistonFloor));bossWindowOpen(pistonCenter-224,pistonFloor-192,pistonCenter+224,pistonFloor+32);bossWindowTransport(pistonCenter,pistonFloor);pistonActivate();
}
int Desktop_PistonUpdate(EntityEggPistonsMKII*h){
 if(!ready||boss.kind!=20)return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;
 if(h->type==EGGPISTON_CONTROL&&!EggPistonsMKII->health&&h->state==EggPistonsMKII_State_Finish){
  boss.phase=3;int idle=0;for(int n=0;n<5;n++)idle+=EggPistonsMKII->pistons[n]->state==EggPistonsMKII_StatePiston_Idle;
  if(idle==5){EggPistonsMKII->isPhase2=false;h->visible=false;}
  int alarm=0;for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){EntityEggPistonsMKII*e=RSDK_GET_ENTITY(s,EggPistonsMKII);alarm|=e->classID==EggPistonsMKII->classID&&e->type==EGGPISTON_ALARM;}
  if(++pistonExitAge>=180&&idle==5&&!alarm&&!boss.finish)bossFinish();return 1;
 }
 StateMachine(inputs[DESKTOP_ACTOR_COUNT]);for(int s=0;s<DESKTOP_PARTY_COUNT;s++)inputs[s]=RSDK_GET_ENTITY(s,Player)->stateInput;
 bool32 clock=SceneInfo->timeEnabled;StateMachine(previous)=h->state;Desktop_BossPalette(1);StateMachine_Run(h->state);Desktop_BossPalette(0);SceneInfo->timeEnabled=clock;
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(RSDK_GET_ENTITY(s,Player)->classID==Player->classID)RSDK_GET_ENTITY(s,Player)->stateInput=inputs[s];
 if(h->type==EGGPISTON_CONTROL&&previous==EggPistonsMKII_State_PistonReveal&&h->state==EggPistonsMKII_State_ClassicMode){boss.phase=2;for(int n=0;n<pistonCollapseCount;n++)bossArena(7,pistonCollapse[n]);RSDK.PlaySfx(CollapsingPlatform->sfxCrumble,false,255);}
 return 1;
}
int Desktop_PistonDraw(EntityEggPistonsMKII*h){
 if(!ready||boss.kind!=20||h->type!=EGGPISTON_ALARM)return 0;
 // Native FillScreen would tint the whole desktop. Confine the alarm to its
 // chamber, retaining the native sine timing and color.
 int alpha=EggPistonsMKII->alarmTimer;RSDK.DrawRect(fixed(pistonCenter-224),fixed(arenaLockTop),fixed(448),fixed(pistonFloor+32-arenaLockTop),0x880000,alpha,INK_ALPHA,false);return 1;
}
