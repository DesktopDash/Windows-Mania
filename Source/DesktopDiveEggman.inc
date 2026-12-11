// Hydrocity's native reverse Egg Vortex fight. Each controlled character gets
// a cockpit; native whirlpool, bomb and depth-charge states remain unchanged.
void Desktop_DivePoolDraw(void);
static int diveCenter,diveFloor,diveWaterY,diveSurface,diveStarter,diveAge,diveExit;
static int diveShips[DESKTOP_ACTOR_COUNT],diveJump[DESKTOP_ACTOR_COUNT],diveBombTarget[ENTITY_COUNT];
static struct{int riding,interaction,drawGroup,grounded;Vector2 entry;}diveCrew[DESKTOP_ACTOR_COUNT];
static int diveRiderAlive(int s){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);int n=opponentIndexFor(p);return diveCrew[s].riding&&p->classID==Player->classID&&!p->deathType&&!coopDead[s]&&(n<0||!opponents[n].dying)&&p->state!=Player_State_Death&&p->state!=Player_State_Drown;}
int Desktop_DiveActive(void){return ready&&boss.kind==22;}
static int diveEntity(Entity*e){
 if(boss.kind!=22||!e||!e->classID||!chaosSame(e))return 0;
 if((DiveEggman&&e->classID==DiveEggman->classID)||(ScrewMobile&&e->classID==ScrewMobile->classID)||(Whirlpool&&e->classID==Whirlpool->classID)||(Water&&e->classID==Water->classID))return 1;
 return RSDK.GetEntitySlot(e)==diveStarter&&Button&&e->classID==Button->classID;
}
static void diveRelease(void){
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!diveCrew[s].riding||p->classID!=Player->classID)continue;
  p->interaction=diveCrew[s].interaction;p->drawGroup=diveCrew[s].drawGroup;diveCrew[s].riding=0;
  if(p->deathType||coopDead[s])continue;
  Hitbox*b=Player_GetHitbox(p);int x=CLAMP(diveCenter+(s*32)-48,wx(mainMonitor.left)+24,wx(mainMonitor.right)-24);
  p->position=diveCrew[s].entry;p->state=diveCrew[s].grounded?Player_State_Ground:Player_State_Air;p->nextAirState=p->nextGroundState=StateMachine_None;p->velocity=(Vector2){0,0};p->groundVel=0;p->onGround=diveCrew[s].grounded;bossReturnFade[s]=24;p->inkEffect=INK_ALPHA;p->alpha=0;p->angle=p->rotation=p->collisionMode=0;p->visible=true;p->jumpHold=p->jumpPress=false;RSDK.SetSpriteAnimation(p->aniFrames,ANI_IDLE,&p->animator,true,0);
 }
}
static void diveDisembark(void){diveExit=1;if(Whirlpool){foreach_active(Whirlpool,w){w->activePlayers=0xFD;}RSDK.StopSfx(Whirlpool->sfxWhirlpool);}if(ScrewMobile)RSDK.StopSfx(ScrewMobile->sfxBigFan);for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!diveCrew[s].riding||p->classID!=Player->classID)continue;EntityScrewMobile*m=RSDK_GET_ENTITY(diveShips[s],ScrewMobile);p->interaction=diveCrew[s].interaction;p->drawGroup=diveCrew[s].drawGroup;diveCrew[s].riding=0;if(p->deathType||coopDead[s])continue;p->position=(Vector2){m->position.x,m->position.y-fixed(16)};p->velocity=(Vector2){m->velocity.x,0};p->groundVel=p->velocity.x;p->onGround=false;p->state=Player_State_Air;p->nextAirState=p->nextGroundState=StateMachine_None;p->angle=p->rotation=p->collisionMode=0;p->visible=true;p->inkEffect=INK_NONE;p->alpha=255;bossReturnFade[s]=0;p->jumpHold=p->jumpPress=false;RSDK.SetSpriteAnimation(p->aniFrames,ANI_FAN,&p->animator,true,0);m->state=StateMachine_None;}}
static void diveClear(void){diveRelease();if(bossArena)bossArena(0,NULL);if(ScrewMobile){RSDK.StopSfx(ScrewMobile->sfxBigFan);ScrewMobile->playingFanSfx=false;ScrewMobile->fanSfxTimer=0;}if(Whirlpool){RSDK.StopSfx(Whirlpool->sfxWhirlpool);Whirlpool->playingWhirlpoolSfx=false;Whirlpool->timer=0;}if(DiveEggman)DiveEggman->screwMobile=NULL;}
EntityPlayer*Desktop_ScrewPlayer(EntityScrewMobile*m){
 if(Desktop_DiveActive())for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(diveShips[s]==RSDK.GetEntitySlot(m))return RSDK_GET_ENTITY(s,Player);
 return RSDK_GET_ENTITY(SLOT_PLAYER1,Player);
}
static int divePlayerBefore(EntityPlayer*p){
 if(boss.kind!=22||!boss.phase||boss.finish)return 0;int s=RSDK.GetEntitySlot(p);if(s<0||s>=DESKTOP_PARTY_COUNT||!diveCrew[s].riding||p->deathType||coopDead[s])return 0;
 StateMachine_Run(p->stateInput);p->interaction=false;p->state=Player_State_Static;p->onGround=false;p->velocity=(Vector2){0,0};p->groundVel=0;p->outtaHereTimer=0;
 if(p->blinkTimer>0)p->blinkTimer--;p->visible=!(p->blinkTimer&4);if(p->invincibleTimer>0)p->invincibleTimer--;
 Desktop_BeginPlayerPalette(p);Player_HandleSuperForm();Desktop_EndPlayerPalette(p);
 EntityScrewMobile*m=RSDK_GET_ENTITY(diveShips[s],ScrewMobile);if(m->classID==ScrewMobile->classID){
  Vector2 to={m->position.x,m->position.y-fixed(16)};
  if(diveAge<24){p->position=diveAge<12?diveCrew[s].entry:to;p->inkEffect=INK_ALPHA;p->alpha=abs(12-diveAge)*255/12;}else{p->position=to;p->inkEffect=INK_NONE;p->alpha=255;}
  p->direction=m->direction^FLIP_X;p->drawGroup=Zone->playerDrawGroup[0];RSDK.SetSpriteAnimation(p->aniFrames,ANI_IDLE,&p->animator,false,0);RSDK.ProcessAnimation(&p->animator);
 }
 return 1;
}
static void diveShift(int dx,int dy){
 diveCenter+=dx>>16;diveFloor+=dy>>16;diveWaterY+=dy>>16;arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;int d[2]={dx>>16,dy>>16};if(bossArena)bossArena(2,d);
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!diveEntity(e))continue;e->position.x+=dx;e->position.y+=dy;
  if(e->classID==ScrewMobile->classID){EntityScrewMobile*m=(EntityScrewMobile*)e;m->startPos.x+=dx;m->startPos.y+=dy;}
  else if(e->classID==DiveEggman->classID)((EntityDiveEggman*)e)->startY+=dy;
  else if(e->classID==Whirlpool->classID){EntityWhirlpool*w=(EntityWhirlpool*)e;w->startPos.x+=dx;w->startPos.y+=dy;}
 }for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(diveCrew[s].riding){diveCrew[s].entry.x+=dx;diveCrew[s].entry.y+=dy;}
}
static void diveActivate(void){
 if(boss.kind!=22||boss.phase)return;boss.phase=1;boss.entryTicks=diveAge=diveExit=0;destroyEntitySlot(diveStarter);int enable=1;bossArena(4,&enable);
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!combatAlive(p))continue;
  if(s&& !Desktop_IsControlled(p)&&!p->sidekick)continue;
  diveCrew[s].riding=1;diveCrew[s].entry=p->position;diveCrew[s].interaction=p->interaction;diveCrew[s].drawGroup=p->drawGroup;diveCrew[s].grounded=p->onGround;
  EntityScrewMobile*m=RSDK_GET_ENTITY(diveShips[s],ScrewMobile);m->active=ACTIVE_NORMAL;m->visible=true;m->state=ScrewMobile_State_PlayerRiding;
 }
 EntityDiveEggman*h=RSDK_GET_ENTITY(boss.root,DiveEggman);h->active=ACTIVE_NORMAL;h->visible=true;RSDK_GET_ENTITY(diveSurface,Water)->active=ACTIVE_NORMAL;RSDK_GET_ENTITY(diveSurface,Water)->visible=true;
 RSDK.PlaySfx(ScrewMobile->sfxEggMobile,false,255);bossTheme(1);logLine("DIVE cockpit boarded; native whirlpool/depth-charge fight starting");
}
static void diveTick(void){
 if(boss.kind!=22)return;
 if(boss.phase){boss.entryTicks=MIN(24,boss.entryTicks+1);diveAge++;if(diveExit)diveExit++;if(!boss.finish&&RSDK_GET_ENTITY(boss.root,DiveEggman)->classID!=DiveEggman->classID){diveDisembark();bossFinish();}return;}
 Hitbox box={-24,-8,24,8};EntityButton*b=RSDK_GET_ENTITY(diveStarter,Button);
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p))continue;if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)diveJump[s]=1;if(diveJump[s]&&Player_CheckCollisionPlatform(p,b,&box)){diveActivate();break;}}
}
static void spawnDiveBoss(void){
 const char*names[]={"Water","Whirlpool","ScrewMobile","DiveEggman","Button"};for(int n=0;n<5;n++)if(!bossLoad(names[n],"HCZ")){removeBosses();return;}
 HMODULE mod=GetModuleHandle(NULL);bossArena=(void*)GetProcAddress(mod,"Desktop_BossArena");bossArenaRender=(void*)GetProcAddress(mod,"Desktop_BossArenaRender");bossArenaComposite=(void*)GetProcAddress(mod,"Desktop_BossArenaComposite");
 int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(mod,"Desktop_BossLayout");int rows[2048*12],count=layout?layout("HCZ","1",rows,2048):0,*ship=NULL,*egg=NULL;for(int n=0;n<count;n++){if(rows[n*12]==35)ship=rows+n*12;if(rows[n*12]==36)egg=rows+n*12;}
 int base=bossBlock(DESKTOP_PARTY_COUNT+3);if(!ship||!egg||!bossArena||base<0){removeBosses();return;}
 boss.base=base;boss.root=bossSlot=base+DESKTOP_PARTY_COUNT;diveSurface=base+DESKTOP_PARTY_COUNT+1;diveStarter=base+DESKTOP_PARTY_COUNT+2;diveCenter=wx((mainMonitor.left+mainMonitor.right)/2);diveFloor=bossFloor(diveCenter)-16;diveWaterY=diveFloor-144;
 arenaLockLeft=wx(mainMonitor.left)+8;arenaLockRight=wx(mainMonitor.right)-8;arenaLockTop=wy(mainMonitor.top)+8;arenaLockBottom=diveFloor;diveWaterY=arenaLockTop+(diveFloor-arenaLockTop)*3/5;
 if(bossArena)bossArena(0,NULL);

 Entity*save=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;memset(diveCrew,0,sizeof(diveCrew));memset(diveJump,0,sizeof(diveJump));for(int n=0;n<ENTITY_COUNT;n++)diveBombTarget[n]=-1;
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){diveShips[s]=base+s;RSDK.ResetEntitySlot(base+s,ScrewMobile->classID,NULL);EntityScrewMobile*m=RSDK_GET_ENTITY(base+s,ScrewMobile);m->position=(Vector2){fixed(diveCenter+(s?32*s:0)),fixed(diveWaterY-96)};m->startPos=m->position;m->state=ScrewMobile_State_PlayerRiding;m->active=ACTIVE_NEVER;m->visible=false;m->isPermanent=true;}
 RSDK.ResetEntitySlot(boss.root,DiveEggman->classID,INT_TO_VOID(DIVEEGGMAN_BOMB));EntityDiveEggman*h=RSDK_GET_ENTITY(boss.root,DiveEggman);h->position=(Vector2){fixed(diveCenter+4),fixed(diveWaterY+64)};h->startY=h->position.y;h->health=4;h->timer=180;h->state=DiveEggman_StateEggman_AwaitPlayer;h->active=ACTIVE_NEVER;h->visible=false;h->isPermanent=true;RSDK.SetSpriteAnimation(DiveEggman->diveFrames,0,&h->animator,true,0);DiveEggman->screwMobile=RSDK_GET_ENTITY(base,ScrewMobile);
 RSDK.ResetEntitySlot(diveSurface,Water->classID,INT_TO_VOID(WATER_SPLASH));EntityWater*w=RSDK_GET_ENTITY(diveSurface,Water);w->position=(Vector2){fixed(diveCenter),fixed(diveWaterY)};w->state=StateMachine_None;w->active=ACTIVE_NEVER;w->visible=false;w->drawGroup=Zone->playerDrawGroup[0]-2;w->isPermanent=true;RSDK.SetSpriteAnimation(Water->aniFrames,0,&w->animator,true,0);
 RSDK.ResetEntitySlot(diveStarter,Button->classID,NULL);EntityButton*b=RSDK_GET_ENTITY(diveStarter,Button);b->position=(Vector2){fixed(diveCenter),fixed(bossFloor(diveCenter)-24)};b->active=ACTIVE_NORMAL;b->isPermanent=true;
 SceneInfo->entity=save;SceneInfo->entitySlot=savedSlot;bossMusicSilence=0;restoreDesktopMusic();logLine("DIVE EGGMAN full primary-display aquatic battlefield prepared");diveActivate();
}
int Desktop_ScrewUpdate(EntityScrewMobile*m){
 if(!Desktop_DiveActive())return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;if(boss.finish){if(diveExit&&m->visible){m->position.x+=fixed(1);m->position.y-=0x8000;m->inkEffect=INK_ALPHA;m->alpha=MAX(0,255-diveExit*255/24);if(diveExit>=24)m->visible=false;}return 1;}
 int owner=-1;for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(RSDK.GetEntitySlot(m)==diveShips[s])owner=s;
 if(owner>=0&&!diveRiderAlive(owner)){m->visible=false;return 1;}if(owner>=0)m->visible=true;
 if(diveAge<24)return 1;int water=Water->waterLevel,top=Zone->cameraBoundsT[0];Water->waterLevel=fixed(diveWaterY);Zone->cameraBoundsT[0]=1;StateMachine_Run(m->state);Water->waterLevel=water;Zone->cameraBoundsT[0]=top;
 if(owner>=0){m->position.x=CLAMP(m->position.x,fixed(arenaLockLeft+32),fixed(arenaLockRight-32));EntityPlayer*p=RSDK_GET_ENTITY(owner,Player);p->position=(Vector2){m->position.x,m->position.y-fixed(16)};}
 return 1;
}
int Desktop_DiveUpdate(EntityDiveEggman*h){
 if(!Desktop_DiveActive())return 0;if(!boss.phase||boss.finish||diveAge<24||additionalHeld()||DebugMode->debugActive)return 1;
 int slot=RSDK.GetEntitySlot(h),owner=diveBombTarget[slot],best=INT_MAX;
 if(owner<0||owner>=DESKTOP_PARTY_COUNT||!diveRiderAlive(owner)){owner=0;for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!diveRiderAlive(s))continue;int d=abs(p->position.x-h->position.x);if(d<best){best=d;owner=s;}}diveBombTarget[slot]=owner;}
 DiveEggman->screwMobile=RSDK_GET_ENTITY(diveShips[owner],ScrewMobile);int water=Water->waterLevel;bool32 clock=SceneInfo->timeEnabled;Water->waterLevel=fixed(diveWaterY);
 Desktop_BossPalette(1);
 if(h->state==DiveEggman_StateEggman_Destroyed){RSDK.ProcessAnimation(&h->animator);if(h->invincibilityTimer)h->invincibilityTimer--;DiveEggman_Explode();if(--h->timer<=0){RSDK.SetSpriteAnimation(DiveEggman->aniFrames,0,&h->animator,true,0);h->velocity.y=-fixed(2);h->timer=0x2000;h->state=DiveEggman_StateEggman_Finish;}}
 else if(h->state==DiveEggman_StateEggman_Finish){RSDK.ProcessAnimation(&h->animator);h->position.x+=h->velocity.x;h->position.y+=h->velocity.y;h->velocity.y+=h->timer;if(h->timer==0x2000&&h->position.y>=fixed(diveWaterY)){h->velocity.y>>=2;h->timer=0x1000;CREATE_ENTITY(Water,INT_TO_VOID(WATER_SPLASH),h->position.x,fixed(diveWaterY));RSDK.PlaySfx(Water->sfxSplash,false,255);}if((h->position.y>>16)>diveFloor+32)destroyEntity(h);}
 else StateMachine_Run(h->state);
 Desktop_BossPalette(0);Water->waterLevel=water;SceneInfo->timeEnabled=clock;
 if(h->classID==DiveEggman->classID&&h->state==DiveEggman_StateEggman_Swimming){if(h->position.x<fixed(arenaLockLeft+32)){h->position.x=fixed(arenaLockLeft+32);h->direction=FLIP_X;h->velocity.x=abs(h->velocity.x);}if(h->position.x>fixed(arenaLockRight-32)){h->position.x=fixed(arenaLockRight-32);h->direction=FLIP_NONE;h->velocity.x=-abs(h->velocity.x);}diveBombTarget[slot]=-1;}
 return 1;
}
int Desktop_ScrewDraw(EntityScrewMobile*m){
 if(!Desktop_DiveActive())return 0;int water=Water->waterLevel;Water->waterLevel=fixed(diveWaterY);Desktop_SpiderClip((Entity*)m,1);Desktop_BossPalette(1);StateMachine_Run(m->stateDraw);Desktop_BossPalette(0);Desktop_SpiderClip((Entity*)m,0);Water->waterLevel=water;return 1;
}
int Desktop_DiveWater(EntityWater*w,int draw){
 if(!Desktop_DiveActive())return 0;if(RSDK.GetEntitySlot(w)!=diveSurface){if(draw)return 0;int water=Water->waterLevel;Water->waterLevel=fixed(diveWaterY);StateMachine_Run(w->state);Water->waterLevel=water;return 1;}
 if(draw){w->inkEffect=diveExit?INK_ALPHA:INK_NONE;w->alpha=diveExit?MAX(0,255-diveExit*255/24):255;Desktop_DivePoolDraw();for(int x=wx(mainMonitor.left)+32;x<wx(mainMonitor.right);x+=64){Vector2 pos={fixed(x),fixed(diveWaterY)};RSDK.DrawSprite(&w->animator,&pos,false);}}
 else RSDK.ProcessAnimation(&w->animator);return 1;
}
