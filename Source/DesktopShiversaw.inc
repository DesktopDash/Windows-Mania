// The native saw/crate interaction is retained, including broken blades,
// targeting, extension/retraction, rebuilding and the complete falling exit.
static int shiverSlots,shiverJump[DESKTOP_ACTOR_COUNT],shiverCenter,shiverFloor;
static int shiverEntryX,shiverRestY;
static Animator shiverStarter;
static struct{int x,y,frame;}shiverCratePlan[256];static int shiverCrateCount;
static int shiverFormationClear(int left,int right){
 // Leave landing/run-up space around every character, the normal respawn and checkpoints.
 int respawn=wx(mainMonitor.left+48),center=wx((mainMonitor.left+mainMonitor.right)/2);
 if(left<respawn+80&&right>respawn-80||left<center+80&&right>center-80)return 0;
 for(int n=0;n<DESKTOP_PARTY_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);if(p->classID==Player->classID&&combatAlive(p)){int x=p->position.x>>16;if(left<x+80&&right>x-80)return 0;}}
 if(StarPost)for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++){Entity*e=RSDK_GET_ENTITY_GEN(n);if(e->classID!=StarPost->classID)continue;int used=0;for(int i=0;i<DESKTOP_PARTY_COUNT;i++)used|=checkpointOrder[n][i]!=0;int x=e->position.x>>16;if(used&&left<x+80&&right>x-80)return 0;}
 return 1;
}
static void shiverPlanCrates(void){
 // Low native-style stepped clusters: supported bases, shoulders on both ends,
 // and no rise higher than one 48px crate between neighbouring columns.
 static const int shapes[][6]={{3,1,2,1},{4,1,2,2,1},{2,1,1},{4,1,2,1,1},{4,1,1,2,1},{5,1,2,1,2,1}};
 shiverCrateCount=0;
 for(int m=0;m<riderArenaCount;m++){
  int left=riderArenaRects[m][0],right=riderArenaRects[m][1],x=left+128+RSDK.Rand(0,25);
  while(x+96<=right-64&&shiverCrateCount<240){
   int id=RSDK.Rand(0,6),columns=shapes[id][0],width=columns*48,mirror=RSDK.Rand(0,2);
   if(x+width>right-64){id=2;columns=2;width=96;}
   if(!shiverFormationClear(x,x+width)){x+=24;continue;}
   for(int col=0;col<columns;col++){
    int height=shapes[id][1+(mirror?columns-1-col:col)],cx=x+24+48*col;
    for(int row=0;row<height;row++){
     int i=shiverCrateCount++;shiverCratePlan[i].x=cx;shiverCratePlan[i].y=bossFloor(cx)-24-row*48;
     // Orange tops are reachable from either shoulder; retain blue supporting blocks.
     shiverCratePlan[i].frame=row==height-1?CRATE_FRAME_ORANGE:CRATE_FRAME_BLUE;
    }
   }
   x+=width+RSDK.Rand(80,129);
  }
 }
}

static int shiverEntity(Entity*e){int slot=e?RSDK.GetEntitySlot(e):-1;return boss.kind==16&&e&&e->classID&&slot>=boss.base&&slot<boss.base+shiverSlots&&((Shiversaw&&e->classID==Shiversaw->classID)||(Crate&&e->classID==Crate->classID)||(InvisibleBlock&&e->classID==InvisibleBlock->classID));}
static void shiverClear(void){if(bossArena)bossArena(0,NULL);if(Shiversaw){Shiversaw->active=ACTIVE_NEVER;RSDK.StopSfx(Shiversaw->sfxRocketJet);RSDK.StopSfx(Shiversaw->sfxTargeting);}}
static void shiverActivate(void){
 if(boss.kind!=16||boss.phase)return;boss.phase=1;
 
 EntityShiversaw*h=RSDK_GET_ENTITY(boss.root,Shiversaw);h->position=(Vector2){fixed(shiverEntryX),fixed(arenaLockTop-64)};h->startY=fixed(shiverRestY);h->origin=h->position;h->state=Shiversaw_State_EnterShiversaw;h->visible=true;
 Shiversaw->health=6;Shiversaw->invincibilityTimer=0;Shiversaw->timer=480;
 for(int n=1;n<shiverSlots;n++){Entity*e=RSDK_GET_ENTITY_GEN(boss.base+n);if(e->classID){e->active=ACTIVE_NORMAL;e->visible=e->classID!=InvisibleBlock->classID;}}
 bossTheme(1);logLine("SHIVERSAW native entrance and authored crate arena activated");
}
static void shiverTick(void){
 if(boss.kind!=16)return;
 if(boss.phase){
  boss.entryTicks=MIN(24,boss.entryTicks+1);int alpha=boss.finish?MIN(255,boss.finish*255/24):boss.entryTicks*255/24;
  for(int n=0;n<shiverSlots;n++){Entity*e=RSDK_GET_ENTITY_GEN(boss.base+n);if(shiverEntity(e)){e->inkEffect=alpha<255?INK_ALPHA:INK_NONE;e->alpha=alpha;}}
  return;
 }
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p))continue;
  int dx=abs((p->position.x>>16)-shiverCenter);if(dx>32)continue;
  if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)shiverJump[s]=1;
  EntityShiversaw*h=RSDK_GET_ENTITY(boss.root,Shiversaw);Hitbox starter={-24,-24,24,24};
  if(shiverJump[s]&&Player_CheckCollisionPlatform(p,h,&starter)){shiverActivate();break;}
 }
}
static void spawnShiversawBoss(void){
 if(!bossLoad("Shiversaw","PSZ1")||!bossLoad("Crate","PSZ1")||!bossLoad("InvisibleBlock","PSZ1")||!bossLoad("Ice","PSZ1")){removeBosses();return;}
 Ice->aniFrames=RSDK.LoadSpriteAnimation("PSZ1/Ice.bin",SCOPE_STAGE);
 HMODULE module=GetModuleHandle(NULL);bossArena=(void*)GetProcAddress(module,"Desktop_BossArena");bossArenaRender=(void*)GetProcAddress(module,"Desktop_BossArenaRender");
 bossArenaComposite=(void*)GetProcAddress(module,"Desktop_BossArenaComposite");
 int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(module,"Desktop_BossLayout");int rows[2048*12],selected[256],used=0,count=layout?layout("PSZ1","1",rows,2048):0,*root=NULL;
 for(int n=0;n<count;n++)if(rows[n*12]==15)root=rows+n*12;
 if(!root||!bossArena){logLine("SHIVERSAW authored arena unavailable");removeBosses();return;}
 int rootX=root[2]>>16,rootY=root[3]>>16,sourceL=0,sourceR=0,sourceFloor=0;
 for(int n=0;n<count;n++){int*r=rows+n*12;if(r[0]!=17||abs((r[3]>>16)-rootY)>160)continue;
  if(r[4]==3&&r[5]>=20){int px=r[2]>>16;if(px<rootX&&px>sourceL)sourceL=px+32;if(px>rootX&&(!sourceR||px<sourceR))sourceR=px-32;}
  if(r[4]>20&&r[5]==3&&(r[3]>>16)>rootY)sourceFloor=(r[3]>>16)-32;
 }
 if(!sourceL||!sourceR||!sourceFloor){logLine("SHIVERSAW native floor/walls missing");removeBosses();return;}
 int sourceX=(sourceL+sourceR)/2,half=(sourceR-sourceL)/2;
 riderArenaCount=0;EnumDisplayMonitors(NULL,NULL,riderMonitor,0);if(!riderArenaCount){riderArenaCount=1;riderArenaRects[0][0]=0;riderArenaRects[0][1]=worldW;}
 shiverPlanCrates();shiverSlots=1+shiverCrateCount;int base=bossBlock(shiverSlots);if(base<0){removeBosses();return;}boss.base=boss.root=bossSlot=base;boss.phase=0;shiverCenter=wx((mainMonitor.left+mainMonitor.right)/2);shiverFloor=bossFloor(shiverCenter);if(bossArena)bossArena(0,NULL);
 shiverEntryX=CLAMP(player()->position.x>>16,64,worldW-64);shiverRestY=shiverFloor+rootY-sourceFloor;arenaLockLeft=0;arenaLockRight=worldW;arenaLockTop=0;arenaLockBottom=shiverFloor;
 memset(shiverJump,0,sizeof(shiverJump));Entity*save=SceneInfo->entity;uint16 oldSlot=SceneInfo->entitySlot;
 RSDK.ResetEntitySlot(base,Shiversaw->classID,NULL);EntityShiversaw*h=RSDK_GET_ENTITY(base,Shiversaw);h->position=(Vector2){fixed(shiverCenter),fixed(shiverFloor-24)};h->active=ACTIVE_NORMAL;h->visible=true;h->state=StateMachine_None;h->isPermanent=true;
 RSDK.SetSpriteAnimation(Crate->aniFrames,0,&shiverStarter,true,CRATE_FRAME_BLUE_BG);
 for(int n=0;n<shiverCrateCount;n++){int slot=base+1+n;RSDK.ResetEntitySlot(slot,Crate->classID,NULL);EntityCrate*c=RSDK_GET_ENTITY(slot,Crate);c->position=(Vector2){fixed(shiverCratePlan[n].x),fixed(shiverCratePlan[n].y)};SceneInfo->entity=(Entity*)c;SceneInfo->entitySlot=slot;c->frameID=shiverCratePlan[n].frame;c->childCount=0;c->ignoreItemBox=false;Crate_Create(NULL);c->active=ACTIVE_NEVER;c->visible=false;c->isPermanent=true;}
 SceneInfo->entity=save;SceneInfo->entitySlot=oldSlot;Shiversaw->active=ACTIVE_ALWAYS;bossMusicSilence=0;restoreDesktopMusic();
 char line[180];snprintf(line,sizeof(line),"SHIVERSAW prepared authored room center=%d floor=%d crates/blocks=%d",sourceX,sourceFloor,shiverCrateCount);logLine(line);shiverActivate();
}
int Desktop_ShiversawUpdate(EntityShiversaw*h){
 if(!ready||boss.kind!=16)return 0;if(additionalHeld()||DebugMode->debugActive)return 1;if(!boss.phase)return 1;
 if(h->state==Shiversaw_State_Explode_NoTransition){RSDK.ProcessAnimation(&h->bellowsAnimator);h->position.y+=h->velocity.y;h->velocity.y+=0x2800;Shiversaw_Explode();if(h->position.y>fixed(worldH+128)){destroyEntity(h);bossFinish();}return 1;}
 StateMachine(inputs[DESKTOP_ACTOR_COUNT]);for(int s=0;s<DESKTOP_PARTY_COUNT;s++)inputs[s]=RSDK_GET_ENTITY(s,Player)->stateInput;
 bool32 timeEnabled=SceneInfo->timeEnabled;int moving=h->state==Shiversaw_State_MoveToPlayer,oldX=h->position.x,oldY=h->origin.y;StateMachine(callback)=Zone->stageFinishCallback;Zone->stageFinishCallback=StateMachine_None;StateMachine_Run(h->state);Zone->stageFinishCallback=callback;SceneInfo->timeEnabled=timeEnabled;if(moving){EntityPlayer*t=Desktop_AttackTarget((Entity*)h);if(abs(oldX-t->position.x)>fixed(112))h->position.x+=(h->position.x-oldX)/2;if(abs(oldY-t->position.y)>fixed(140))h->origin.y+=(h->origin.y-oldY)/2;h->position.x=CLAMP(h->position.x,fixed(32),fixed(worldW-32));}
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(RSDK_GET_ENTITY(s,Player)->classID==Player->classID)RSDK_GET_ENTITY(s,Player)->stateInput=inputs[s];
 return 1;
}
static void shiverShift(int dx,int dy){
 shiverCenter+=dx>>16;shiverEntryX+=dx>>16;shiverRestY+=dy>>16;shiverFloor+=dy>>16;
 arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;
 int data[2]={dx>>16,dy>>16};if(bossArena)bossArena(2,data);
 for(int n=0;n<shiverSlots;n++){Entity*e=RSDK_GET_ENTITY_GEN(boss.base+n);if(!shiverEntity(e))continue;e->position.x+=dx;e->position.y+=dy;if(e->classID==Shiversaw->classID){EntityShiversaw*h=(EntityShiversaw*)e;h->origin.x+=dx;h->origin.y+=dy;h->startY+=dy;for(int s=0;s<SHIVERSAW_SAW_COUNT;s++){h->sawPos[s].x+=dx;h->sawPos[s].y+=dy;}}else if(e->classID==Crate->classID){EntityCrate*c=(EntityCrate*)e;c->drawPos.x+=dx;c->drawPos.y+=dy;c->centerPos.x+=dx;c->centerPos.y+=dy;}}
}
int Desktop_ShiversawDraw(EntityShiversaw*h){
 if(!ready||boss.kind!=16)return 0;if(boss.phase)return 0;
 uint8 old=h->drawFX;h->drawFX=FX_NONE;RSDK.DrawSprite(&shiverStarter,NULL,false);h->drawFX=old;return 1;
}
