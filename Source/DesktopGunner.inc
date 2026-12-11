static Animator gunnerStarterAnimator;
static EntityPlaneSwitch gunnerPlanes[256];static int gunnerPlaneCount;
static int gunnerIntroTicks,gunnerAirborne,gunnerOutroCovered;
// Every Gunner encounter shares the one visible scrolling route.
static int gunnerSceneRunning,gunnerScenePaths;
static int gunnerActorSeen[ENTITY_COUNT],gunnerActorBorn[ENTITY_COUNT];
static void gunnerActorAppear(int slot){if(slot>=0&&slot<ENTITY_COUNT){gunnerActorSeen[slot]=0;gunnerActorBorn[slot]=frames;}}

static int gunnerActive(void);
static int gunnerBackgroundTravel(void){return gunnerActive()?fixed(gunnerScroll):0;}
static int gunnerActive(void){return gunnerSceneUsers>0&&gunnerSceneRunning;}
static void gunnerClear(void){
 gunnerSceneUsers=gunnerSceneRunning=gunnerScenePaths=0;gunnerTickFrame=-1;if(gunnerTerrain)gunnerTerrain(0,NULL);Zone->autoScrollSpeed=0;if(HeavyGunner)HeavyGunner->active=ACTIVE_NEVER;
 foreach_active(Player,p){if(coopDead[p->playerID]||(Desktop_IsOpponent(p)&&!Desktop_IsControlled(p)))continue;Player_UpdatePhysicsState(p);p->collisionPlane=p->collisionMode=p->angle=p->rotation=0;p->camera=NULL;p->tileCollisions=TILECOLLISION_DOWN;if(boss.phase){p->onGround=false;p->state=Player_State_Air;p->nextGroundState=p->nextAirState=StateMachine_None;}}
 gunnerScroll=0;memset(gunnerActorSeen,0,sizeof(gunnerActorSeen));memset(gunnerActorBorn,0,sizeof(gunnerActorBorn));standingWindow=NULL;supportY=-1;
}
static void spawnGunnerBoss(void){
 HMODULE module=GetModuleHandle(NULL);gunnerTerrain=(void*)GetProcAddress(module,"Desktop_GunnerTerrain");gunnerFloor=(void*)GetProcAddress(module,"Desktop_GunnerFloor");gunnerMove=(void*)GetProcAddress(module,"Desktop_GunnerMove");gunnerRender=(void*)GetProcAddress(module,"Desktop_GunnerRender");
 if(!gunnerTerrain||!bossLoad("Soundboard","SPZ1")||!bossLoad("HeavyGunner","SPZ1")){logLine("GUNNER native arena unavailable");removeBosses();return;}
 int s=bossBlock(5);if(s<0){removeBosses();return;}boss.base=s;boss.root=bossSlot=s+4;
 // Put the trailing wall at the primary display's true left edge.
 int reuse=gunnerSceneUsers>0;
 if(!reuse){gunnerCenter=wx(mainMonitor.left)+12+212;gunnerFloorY=bossFloor(gunnerCenter)-64;gunnerSource=16148;gunnerPathChanges=0;gunnerTickFrame=-1;gunnerIntroTicks=gunnerAirborne=gunnerOutroCovered=0;memset(gunnerActorSeen,0,sizeof(gunnerActorSeen));memset(gunnerActorBorn,0,sizeof(gunnerActorBorn));
 gunnerSceneRunning=gunnerScenePaths=0;gunnerStarterX=gunnerCenter;gunnerStarterHalf=32;
 uint16 starterFrames=RSDK.LoadSpriteAnimation("SPZ1/Platform.bin",SCOPE_STAGE);RSDK.SetSpriteAnimation(starterFrames,0,&gunnerStarterAnimator,true,0);int bestWidth=0,bestFrame=0;
 for(int n=0;n<gunnerStarterAnimator.frameCount;n++){gunnerStarterAnimator.frameID=n;const SpriteFrame*f=nativeSpriteFrame(&gunnerStarterAnimator);if(f&&f->width>bestWidth&&f->width<=192&&f->height<=48){bestWidth=f->width;bestFrame=n;}}
 RSDK.SetSpriteAnimation(starterFrames,0,&gunnerStarterAnimator,true,bestFrame);const SpriteFrame*starter=nativeSpriteFrame(&gunnerStarterAnimator);if(starter)gunnerStarterHalf=starter->width/2;
 int data[12]={gunnerSource,1276,gunnerCenter,gunnerFloorY};data[8]=gunnerStarterX;data[9]=gunnerStarterHalf;if(!gunnerTerrain(1,data)){logLine("GUNNER native SPZ1 terrain unavailable");removeBosses();return;}gunnerOffsetY=data[5];
 gunnerPlaneCount=0;int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(module,"Desktop_BossLayout");int rows[2048*12],count=layout?layout("SPZ1","1",rows,2048):0;
 for(int n=0;n<count&&gunnerPlaneCount<256;n++){int*r=rows+n*12;if(r[0]!=9)continue;EntityPlaneSwitch*sw=&gunnerPlanes[gunnerPlaneCount++];memset(sw,0,sizeof(*sw));sw->position=(Vector2){r[2],r[3]};sw->flags=r[4];sw->size=r[5];sw->angle=r[6];sw->negAngle=-sw->angle&255;sw->onPath=r[7];}
 }
 gunnerPathChanges=gunnerScenePaths;gunnerOutroCovered=0;boss.gunnerMember=1;gunnerSceneUsers++;memset(gunnerActorSeen,0,sizeof(gunnerActorSeen));memset(gunnerActorBorn,0,sizeof(gunnerActorBorn));
 const SpriteFrame*starter=nativeSpriteFrame(&gunnerStarterAnimator);
 Entity*save=SceneInfo->entity;uint16 saveSlot=SceneInfo->entitySlot;
 for(int n=0;n<5;n++){
  int type=n==0?0:n==4?HEAVYGUNNER_HELI:HEAVYGUNNER_EGGROBO;RSDK.ResetEntitySlot(s+n,HeavyGunner->classID,INT_TO_VOID(type));
  EntityHeavyGunner*h=RSDK_GET_ENTITY(s+n,HeavyGunner);h->isPermanent=true;h->active=ACTIVE_NORMAL;h->position=(Vector2){fixed(gunnerCenter-32-n*32),fixed(gunnerFloorY-272)};
  if(n==0){h->visible=true;h->state=StateMachine_None;h->position=(Vector2){fixed(gunnerStarterX),fixed(gunnerFloorY-(starter?starter->pivotY:0))};}
  else if(n==4)h->position.x=fixed(gunnerCenter-288);
  else{h->parent=RSDK_GET_ENTITY(s+4,HeavyGunner);h->angle=(n-1)*80;RSDK.SetSpriteAnimation(HeavyGunner->aniFrames,n==1?22:n==2?23:19,&h->armAnimator,true,0);if(n==3){h->state=HeavyGunner_StateEggRobo_FlyIn;h->timer=0;}}
 }
 SceneInfo->entity=save;SceneInfo->entitySlot=saveSlot;HeavyGunner->stageWrapActive=true;HeavyGunner->active=ACTIVE_NORMAL;if(!reuse)Zone->autoScrollSpeed=0;if(gunnerSceneRunning)boss.phase=1;
 logLine("GUNNER ready platform; jump onto it to begin");
}
static void gunnerActivate(void){
 if(!gunnerSceneRunning){foreach_active(Player,p){if(!Desktop_IsControlled(p)||p==player())continue;p->position=(Vector2){fixed(gunnerCenter+48+32*p->playerID),fixed(gunnerFloorY-64)};p->velocity=(Vector2){fixed(7),0};p->groundVel=fixed(7);p->onGround=false;p->collisionPlane=p->angle=p->rotation=p->collisionMode=0;p->state=Player_State_Air;p->nextAirState=p->nextGroundState=StateMachine_None;p->interaction=true;}
 gunnerIntroTicks=0;int data[12]={1,0};gunnerTerrain(6,data);gunnerSceneRunning=1;}boss.phase=1;standingWindow=NULL;supportY=-1;bossTheme(3);logLine("GUNNER landed: treadmill, trailing wall and native encounter activated");}
static void gunnerReleaseMember(int*member){
 if(!*member)return;*member=0;if(gunnerSceneUsers>0)gunnerSceneUsers--;if(gunnerSceneUsers)return;
 gunnerSceneRunning=0;gunnerScroll=0;if(gunnerTerrain)gunnerTerrain(0,NULL);
 foreach_active(Player,p){if(coopDead[p->playerID]||(Desktop_IsOpponent(p)&&!Desktop_IsControlled(p)))continue;Player_UpdatePhysicsState(p);p->position.y=fixed(bossFloor(p->position.x>>16)-20);p->velocity=(Vector2){0,0};p->groundVel=0;p->collisionMode=p->angle=p->rotation=p->collisionPlane=0;p->onGround=true;p->state=Player_State_Ground;p->nextGroundState=p->nextAirState=StateMachine_None;p->visible=true;}
 standingWindow=NULL;supportY=-1;logLine("GUNNER white cover: terrain removed and desktop floor restored");
}
static void gunnerReturnToDesktop(void){if(gunnerOutroCovered)return;gunnerOutroCovered=1;gunnerReleaseMember(&boss.gunnerMember);}
static void gunnerTick(void){
 if(!boss.gunnerMember)return;if(gunnerTickFrame!=frames)gunnerScroll=0;
 if(!boss.phase&&gunnerSceneRunning)boss.phase=1;
 if(DebugMode->debugActive||additionalHeld()||respawnTimer||gameOver)return;
 if(boss.phase==0){for(int slot=0;slot<DESKTOP_PARTY_COUNT;slot++){EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);if(!combatAlive(p)||(slot&&!Desktop_IsControlled(p)))continue;int floor,angle;if(!p->onGround)gunnerAirborne|=1<<slot;int foot=p->outerbox?p->outerbox->bottom:20;if((gunnerAirborne&(1<<slot))&&p->onGround&&gunnerFloor(p->position.x>>16,(p->position.y>>16)+foot,p->collisionPlane,&floor,&angle)&&abs((p->position.y>>16)+foot-floor)<=4){gunnerActivate();break;}}return;}
 if(boss.phase==3){gunnerReturnToDesktop();return;}
 if(boss.finish)return;
 if(gunnerTickFrame!=frames){gunnerTickFrame=frames;
 gunnerScroll=7;gunnerIntroTicks=MIN(45,gunnerIntroTicks+1);
 EntityPlayer*leader=coopActive?coopLeader():player();int data[12]={gunnerScroll,leader->collisionPlane,(leader->position.x>>16)-gunnerCenter,HeavyGunner->stageWrapActive};data[8]=(leader->position.y>>16)+20;gunnerTerrain(2,data);gunnerSource=data[4];int dy=data[5]-gunnerOffsetY;gunnerOffsetY=data[5];
 for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++){Entity*e=RSDK_GET_ENTITY_GEN(n);if(e->classID==HeavyGunner->classID)e->position.y-=fixed(dy);}
 foreach_active(Player,p){if(!(Desktop_IsOpponent(p)&&!Desktop_IsControlled(p))&&p->state!=Player_State_Death)p->position.y-=fixed(dy);}
 if(Ring){foreach_active(Ring,r){r->position.x-=fixed(gunnerScroll);r->position.y-=fixed(dy);}}
 gunnerScenePaths=data[7];data[0]=1;data[1]=gunnerIntroTicks*255/45;gunnerTerrain(6,data);
 }
 if(gunnerScenePaths>gunnerPathChanges){gunnerPathChanges=gunnerScenePaths;HeavyGunner->stageWrapActive=true;
  EntityHeavyGunner*h=RSDK_GET_ENTITY(boss.root,HeavyGunner);gunnerActorAppear(boss.root);h->position=(Vector2){fixed(gunnerCenter-288),fixed(gunnerFloorY-272)};h->velocity=(Vector2){0,0};h->state=HeavyGunner_StateHeli_AwaitPlayer;RSDK.SetSpriteAnimation(HeavyGunner->aniFrames,1,&h->gunnerAnimator,true,0);
  for(int n=1;n<=3-h->nextRoboID;n++){EntityHeavyGunner*r=RSDK_GET_ENTITY(boss.base+n,HeavyGunner);if(r->classID==HeavyGunner->classID){r->position=(Vector2){fixed(gunnerCenter-32),fixed(gunnerFloorY-192)};gunnerActorAppear(boss.base+n);}}
  logLine("GUNNER continuous ramp route complete; next helicopter pass");
 }
}
static int gunnerPlayerBefore(EntityPlayer*p){
 if(!gunnerActive()||(Desktop_IsOpponent(p)&&!Desktop_IsControlled(p))||DebugMode->debugActive)return 0;if(additionalHeld())return 1;if(respawnTimer||gameOver)return 0;
 p->camera=NULL;p->collisionLayers=0;p->topSpeed=fixed(9);
 int data[12]={p->position.x>>16};gunnerTerrain(7,data);for(int n=0;n<gunnerPlaneCount;n++){EntityPlaneSwitch sw=gunnerPlanes[n];int delta=(sw.position.x>>16)-data[2];if(abs(delta)>128)continue;sw.position.x=p->position.x+fixed(delta);sw.position.y-=fixed(gunnerOffsetY);PlaneSwitch_CheckCollisions(&sw,p,sw.flags,sw.size,true,Zone->playerDrawGroup[0],Zone->playerDrawGroup[1]);}
 // Native manager allows five to nine pixels per tick against seven-pixel scrolling.
 if(p->state!=Player_State_Hurt){p->direction=FLIP_NONE;p->groundVel=CLAMP(p->groundVel,fixed(5),fixed(9));}return 0;
}
static int gunnerPlayerMove(EntityPlayer*p,Hitbox*outer,Hitbox*inner){
 if(!gunnerActive()||!gunnerMove||(Desktop_IsOpponent(p)&&!Desktop_IsControlled(p))||DebugMode->debugActive)return 0;
 if(p->onGround&&p->state!=Player_State_Hurt)p->groundVel=CLAMP(p->groundVel,fixed(5),fixed(9));
 p->position.x-=fixed(gunnerScroll);if(p->onGround){p->velocity.x=(p->groundVel*RSDK.Cos256(p->angle))>>8;p->velocity.y=(p->groundVel*RSDK.Sin256(p->angle))>>8;}
 gunnerMove(p,outer,inner);p->position.x=CLAMP(p->position.x,fixed(wx(mainMonitor.left)+12-(outer?outer->left:-10)),fixed(wx(mainMonitor.right)-12-(outer?outer->right:10)));return 1;
}
int Desktop_GunnerUpdate(EntityHeavyGunner*h){
 if(!ready||boss.kind!=12)return 0;if(boss.phase==0||RSDK.GetEntitySlot(h)==boss.base||additionalHeld()||DebugMode->debugActive)return 1;
 if(h->state==HeavyGunner_StateHeli_ExplodeAndFall&&h->timer>=200){RSDK.PlaySfx(HeavyGunner->sfxExplosion3,false,255);h->timer=768;h->state=HeavyGunner_StateHeli_FadeOutDestroy;h->stateDraw=HeavyGunner_Draw_FadeOut;h->drawGroup=Zone->hudDrawGroup;boss.phase=3;bossFinish();return 1;}
 int autoSpeed=Zone->autoScrollSpeed,left=Zone->playerBoundsL[0],center=ScreenInfo->center.x,death=Zone->deathBoundary[0];
 Zone->autoScrollSpeed=fixed(7);Zone->playerBoundsL[0]=fixed(gunnerCenter-212);ScreenInfo->center.x=212;
 StateMachine(state)=h->state;StateMachine_Run(h->state);
 if(h->classID==HeavyGunner->classID){
  if(state==HeavyGunner_StateHeli_FindFloor){h->position.x=CLAMP(h->position.x,fixed(gunnerCenter-168),fixed(gunnerCenter+176));h->velocity.x=MAX(h->velocity.x,-fixed(4));}
  if(state!=HeavyGunner_StateEggRobo_FlyIn&&state!=HeavyGunner_StateGun_Grabbed&&state!=HeavyGunner_StateHeli_AwaitPlayer&&state!=HeavyGunner_StateHeli_FadeOutDestroy)h->position.x-=fixed(7);
  if(h->state==HeavyGunner_StateHeli_EscapeMissile){h->position.y=MAX(h->position.y,-fixed(1024));h->velocity.y=MAX(h->velocity.y,-fixed(16));}
  double corridor=MAX(1.0,(worldW-(gunnerCenter-200))/424.0);
  if(state==HeavyGunner_StateMissile_BlastOff){h->position.x+=(int)(h->velocity.x*(corridor-1));if(h->state==HeavyGunner_StateMissile_FindFloor){if(h->position.x<=fixed(worldW+48)){h->state=HeavyGunner_StateMissile_BlastOff;h->timer=1;}else h->position.x=fixed(worldW+48);}}
  if(state==HeavyGunner_StateMissile_AttackPlayer){h->position.x+=(int)(h->velocity.x*(corridor-1));if(h->position.x<-fixed(80)){if(h->parent&&h->parent->classID==HeavyGunner->classID)h->parent->missileID=MAX(0,h->parent->missileID-1);destroyEntity(h);}}
 }
 Zone->autoScrollSpeed=autoSpeed;Zone->playerBoundsL[0]=left;ScreenInfo->center.x=center;Zone->deathBoundary[0]=death;return 1;
}
int Desktop_GunnerDraw(EntityHeavyGunner*h){
 if(!ready||boss.kind!=12)return 0;
 if(RSDK.GetEntitySlot(h)==boss.base){if(boss.phase==0||boss.phase==1&&gunnerIntroTicks<45){int ink=h->inkEffect,a=h->alpha;h->inkEffect=INK_ALPHA;h->alpha=boss.phase?255-gunnerIntroTicks*255/45:255;RSDK.DrawSprite(&gunnerStarterAnimator,NULL,false);h->inkEffect=ink;h->alpha=a;}return 1;}
 if(boss.phase==0)return 1;
 if(h->stateDraw==HeavyGunner_Draw_FadeOut){if(h->state==HeavyGunner_StateHeli_FadeOutDestroy)gunnerFlash(CLAMP(h->timer,0,255));return 1;}
 int fade=gunnerIntroTicks*255/45;
 if(h->type==HEAVYGUNNER_HELI||h->type==HEAVYGUNNER_EGGROBO){
  int slot=RSDK.GetEntitySlot(h),rx=h->type==HEAVYGUNNER_HELI?128:48,ry=h->type==HEAVYGUNNER_HELI?128:48;
  int visible=h->visible&&(h->position.x>>16)+rx>0&&(h->position.x>>16)-rx<worldW&&(h->position.y>>16)+ry>0&&(h->position.y>>16)-ry<worldH;
  if(visible){if(!gunnerActorSeen[slot]||frames-gunnerActorSeen[slot]>2)gunnerActorBorn[slot]=frames;gunnerActorSeen[slot]=frames;fade=MIN(fade,CLAMP((frames-gunnerActorBorn[slot]+1)*255/30,0,255));}
 }
 if(fade<255){int ink=h->inkEffect,alpha=h->alpha;h->inkEffect=INK_ALPHA;h->alpha=fade;StateMachine_Run(h->stateDraw);h->inkEffect=ink;h->alpha=alpha;return 1;}return 0;
}
