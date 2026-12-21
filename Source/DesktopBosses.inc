int Desktop_HotaruCircle(int,int,int,uint32,int);
static void gigaConstrain(EntityPlayer*,Hitbox*);
static void bossWindowClose(void);
// Native Silver Sonic attacks with an independent, non-wrapping desktop arena.
static int(*riderArenaCreate)(int*,int),(*riderArenaFloor)(int,int*,int*);static void(*riderArenaRender)(int*);
static int riderFlameSaved,riderOldMouth;static uint16 riderOldFlameFrames;
static int bossAssetsLoaded,bossSlot=-1;
static int(*bossArena)(int,int*);static void(*bossArenaRender)(int*);
static void(*bossArenaComposite)(int*,uint32*,uint16*,int);
static int amoebaBossEntity(Entity*);static void amoebaShift(int,int);static void amoebaClear(void);
static void meterClear(void);
static void meterShiftAnchors(int,int);
static int shiverEntity(Entity*);static void shiverClear(void);static void shiverShift(int,int);
static int gigaEntity(Entity*);static void gigaClear(void);static void gigaShift(int,int);
static int phantomEntity(Entity*);static void phantomClear(void);
static int laundroEntity(Entity*);static void laundroClear(void);
static int megaEntity(Entity*);static void megaClear(void);
static int drillerEntity(Entity*);static void drillerClear(void);
static int crimsonEntity(Entity*);static void crimsonClear(void);
static int kingEntity(Entity*);static void kingClear(void);
static int dbEntity(Entity*);static void dbClear(void);
static int uberEntity(Entity*);static void uberClear(void);
static int diveEntity(Entity*);static void diveClear(void);
static int puyoEntity(Entity*);static void puyoClear(void);
static int pistonEntity(Entity*);static void pistonClear(void);
static int spiderEntity(Entity*);static void spiderClear(void);
static int squeezeEntity(Entity*);static void squeezeClear(void);
static int weatherPaletteDrawing;
static void erzClear(void),erzTick(void),spawnERZBoss(void);static int erzEntity(Entity*),erzMoveHeld(Entity*,int,int),erzPlayerBefore(EntityPlayer*),erzPlayerMove(EntityPlayer*);
static int(*gunnerTerrain)(int,int*),(*gunnerFloor)(int,int,int,int*,int*),(*gunnerMove)(void*,void*,void*);
static void(*gunnerRender)(int*,uint32*);
static void gunnerFlash(int);
static int gunnerStarterX,gunnerStarterHalf,gunnerSceneUsers;
static int gunnerSource,gunnerCenter,gunnerFloorY,gunnerOffsetY,gunnerTickFrame=-1,gunnerScroll,gunnerPathChanges;
static void gunnerClear(void);static void gunnerTick(void);static int gunnerPlayerBefore(EntityPlayer*);static int gunnerPlayerMove(EntityPlayer*,Hitbox*,Hitbox*);
static void weatherDrawRect(int32,int32,int32,int32,uint32,int32,int32,bool32);
static int weatherCeilingSlots[64],weatherCeilingCount;
static int weatherCeilingOwn(Entity*e){int slot=RSDK.GetEntitySlot(e);for(int n=0;n<weatherCeilingCount;n++)if(weatherCeilingSlots[n]==slot)return 1;return 0;}
static int bossRush,bossRushIndex,bossRestartKind,bossCelebration;// Menu and rush use this shared catalogue, ordered by act. Add new bosses here.
static const struct {int kind,command;const char*label,*zone;} bossCatalogue[]={
 {2,92,"Act 1 - DD Wrecker","Green Hill"},{9,183,"Act 2 - Death Egg Robot","Green Hill"},
 {15,261,"Act 1 - Amoeba Droid","Chemical Plant"},{21,267,"Act 2 - Mean Bean Machine","Chemical Plant"},
 {12,186,"Act 1 - Heavy Gunner","Studiopolis"},{11,185,"Act 2 - Weather Globe","Studiopolis"},
 {18,264,"Act 1 - Big Squeeze","Flying Battery"},{19,265,"Act 2 - Spider Mobile","Flying Battery"},
 {16,262,"Act 1 - Shiversaw","Press Garden"},{4,96,"Act 2 - Heavy Shinobi","Press Garden"},
 {10,184,"Act 1 - Hotaru Hi-Watt","Stardust Speedway"},{1,90,"Act 2 - Silver Sonic (five defeats)","Stardust Speedway"},
 {3,93,"Act 2 - Metal Sonic","Stardust Speedway"},{17,263,"Act 2 - Giant Metal Sonic","Stardust Speedway"},{22,268,"Act 1 - Dive Eggman","Hydrocity"},{29,275,"Act 2 - Laundro-Mobile","Hydrocity"},{23,269,"Act 1 - Uber Caterkiller (Tornado)","Mirage Saloon"},{24,270,"Act 1 - Uber Caterkiller (ground)","Mirage Saloon"},{6,180,"Act 2 - Heavy Magician","Mirage Saloon"},
 {14,260,"Act 1 - Meter Droid","Oil Ocean"},{28,274,"Act 2 - Mega Octus","Oil Ocean"},
 {27,273,"Act 1 - Drillerdroid","Lava Reef"},{7,181,"Act 2 - Heavy Rider","Lava Reef"},{25,271,"Act 2 - Heavy King (Hidden Palace)","Lava Reef"},{20,266,"Act 1 - Egg Pistons mk.II","Metallic Madness"},{8,182,"Act 2 - Gachapandora","Metallic Madness"},
 {26,272,"Act 1 - Crimson Eye","Titanic Monarch"},{30,276,"Act 2 - Phantom Egg","Titanic Monarch"},
 {13,187,"Phantom King and Klepto Mobile","Egg Reverie"},
 {5,98,"Sonic opponent - two phases","Extra bosses"}};
#define BOSS_COUNT ((int)(sizeof(bossCatalogue)/sizeof(bossCatalogue[0])))
static int bossRushOrder[BOSS_COUNT],bossRushLength;

typedef struct{int kind,phase,defeated,wait,finish,root,base,dragSlot,wallDelay,wallSpeed,wallSlow,entryTicks,entryX,homeX,homeY,transitionTimer,superMonitorGiven,superMonitorSlot,superMonitorBorn,superMonitorBroken,superMonitorReset,superPhaseBorn,ddwDirection,gunnerMember;double scale;} DesktopBossState;
static DesktopBossState boss;
#include "DesktopBossChaos.h"
static int bossEncounterRunning(void){return boss.kind!=0;}
static int arenaLockLeft,arenaLockRight,arenaLockTop,arenaLockBottom;
static int bossArenaLocked(void){if(nativeBossParentActive())return 0;return boss.kind==14||((boss.kind==15||boss.kind==18||boss.kind==19||boss.kind==20||boss.kind==22||boss.kind==23||boss.kind==24||boss.kind==25||boss.kind==26||boss.kind==27||boss.kind==28||boss.kind==29||boss.kind==30)&&boss.phase>0);}
static void encounterConstrain(EntityPlayer*p,Hitbox*box){
 if(ready&&boss.kind==17){gigaConstrain(p,box);return;}if(!ready||!bossArenaLocked())return;
 int left=box?box->left:-10,right=box?box->right:10,top=box?box->top:-20;
 int x=CLAMP(p->position.x,fixed(arenaLockLeft-left),fixed(arenaLockRight-right));
 if(x!=p->position.x){p->position.x=x;p->velocity.x=p->groundVel=0;}
 int y=fixed(arenaLockTop-top);if(p->position.y<y){p->position.y=y;if(p->velocity.y<0)p->velocity.y=0;}
}
static void erzNormalPalette(EntityPlayer*);
static int bossVictoryActors[DESKTOP_ACTOR_COUNT],bossVictoryInvincible[DESKTOP_ACTOR_COUNT],bossVictoryAge,bossVictoryWaitGround,bossVictoryLanding[DESKTOP_ACTOR_COUNT];
static void bossVictoryEnd(void){
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!bossVictoryActors[s]||p->classID!=Player->classID)continue;
  p->interaction=p->visible=true;p->invincibleTimer=MAX(0,bossVictoryInvincible[s]-bossVictoryAge);p->left=p->right=p->up=p->down=p->jumpPress=p->jumpHold=false;p->velocity=(Vector2){0,0};p->groundVel=0;p->nextAirState=p->nextGroundState=StateMachine_None;p->state=p->onGround?Player_State_Ground:Player_State_Air;
  int n=opponentIndexFor(p);p->stateInput=n>=0?(opponents[n].manual?Desktop_OpponentManualInput:Desktop_OpponentInput):s==0?Player_Input_P1:buddyManual?Player_Input_P2_Player:Player_Input_P2_AI;
  RSDK.SetSpriteAnimation(p->aniFrames,p->onGround?ANI_IDLE:ANI_JUMP,&p->animator,true,0);
 }memset(bossVictoryActors,0,sizeof(bossVictoryActors));bossMusicSilence=0;bossCelebration=0;bossVictoryWaitGround=0;
}
static int bossVictoryBefore(EntityPlayer*p){
 int s=RSDK.GetEntitySlot(p);if(!bossCelebration||s<0||s>=DESKTOP_PARTY_COUNT||!bossVictoryActors[s]||p->classID!=Player->classID)return 0;
 if(bossVictoryLanding[s]&&!p->onGround){p->left=p->right=p->up=p->down=p->jumpPress=p->jumpHold=false;p->stateInput=StateMachine_None;p->interaction=false;p->invincibleTimer=2;p->blinkTimer=0;p->visible=true;p->state=Player_State_Air;Desktop_BeginPlayerPalette(p);Player_State_Air();Desktop_Move(p,RSDK.GetHitbox(&p->animator,0),RSDK.GetHitbox(&p->animator,1));Desktop_EndPlayerPalette(p);return 1;}
 if(bossVictoryLanding[s]){bossVictoryLanding[s]=0;RSDK.SetSpriteAnimation(p->aniFrames,ANI_VICTORY,&p->animator,true,0);}
 p->left=p->right=p->up=p->down=p->jumpPress=p->jumpHold=false;p->stateInput=StateMachine_None;p->interaction=false;p->invincibleTimer=2;p->blinkTimer=0;p->visible=true;p->deathType=0;p->state=Player_State_Victory;p->collisionFlagH=p->collisionFlagV=0;
 Desktop_BeginPlayerPalette(p);Player_State_Victory();Hitbox*outer=RSDK.GetHitbox(&p->animator,0),*inner=RSDK.GetHitbox(&p->animator,1);Desktop_Move(p,outer,inner);Desktop_EndPlayerPalette(p);return 1;
}
static void bossVictoryBeginMode(int waitGround){
 memset(bossVictoryLanding,0,sizeof(bossVictoryLanding));bossVictoryWaitGround=waitGround;bossMusicSilence=1;bossVictoryAge=0;memset(bossVictoryActors,0,sizeof(bossVictoryActors));
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!combatAlive(p))continue;
  // Finish super form before selecting the ordinary victory animation set.
  Desktop_BeginPlayerPalette(p);int wasSuper=p->superState!=SUPERSTATE_NONE||p->isTransforming;
  p->superState=SUPERSTATE_NONE;p->superBlendState=p->superBlendAmount=0;p->isTransforming=false;p->abilityValues[0]=0;
  Player_ChangeCharacter(p,p->characterID);erzNormalPalette(p);Player_UpdatePhysicsState(p);if(wasSuper)p->invincibleTimer=0;Desktop_EndPlayerPalette(p);
  int falling=waitGround&&(!p->onGround||p->collisionMode!=CMODE_FLOOR);bossVictoryLanding[s]=falling;bossVictoryActors[s]=1;bossVictoryInvincible[s]=p->invincibleTimer;p->velocity.x=0;if(!falling)p->velocity.y=0;p->groundVel=0;p->controlLock=0;p->stateInput=StateMachine_None;p->nextAirState=p->nextGroundState=StateMachine_None;p->interaction=false;p->blinkTimer=0;p->state=falling?Player_State_Air:Player_State_Victory;
  if(p->collisionMode!=CMODE_FLOOR){p->onGround=false;p->collisionMode=p->angle=p->rotation=0;}
  RSDK.SetSpriteAnimation(p->aniFrames,falling?ANI_JUMP:ANI_VICTORY,&p->animator,true,0);
 }
}
static void bossVictoryBegin(void){bossVictoryBeginMode(0);}

static int bossOpponentActor(EntityPlayer*p){return chaosActor(p)||(boss.kind==5&&boss.root>=0&&p==RSDK_GET_ENTITY(boss.root,Player));}
static int bossOpponentMonitorsAllowed(void){return !boss.kind&&!bossRush;}
static int bossPlayerPickable(Entity*e){return chaosActor((EntityPlayer*)e)||(boss.kind==5&&boss.root>=0&&e==RSDK_GET_ENTITY_GEN(boss.root));}
EntityPlayer *Desktop_AttackTarget(Entity*source){if(nativeBossMode())return nativeBossTarget(source,0);
 EntityPlayer*choices[DESKTOP_ACTOR_COUNT];int count=0;
 for(int slot=0;slot<DESKTOP_PARTY_COUNT;slot++){EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);if((Entity*)p==source||!combatAlive(p))continue;if(slot==0||autoOwned(p)||Desktop_IsOpponent(p)||Desktop_IsControlled(p))choices[count++]=p;}
 return count?choices[((frames/240)+(source?RSDK.GetEntitySlot(source):0))%count]:player();
}
static int metalWrapX(int);
static int bossFloor(int);static void erzNormalPalette(EntityPlayer*);static void removeBosses(void);
static void coopCollect(void){
 if(!boss.kind)return;coopRoster[0]=1;
 for(int s=1;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(Desktop_IsControlled(p)&&!(boss.kind==5&&s==boss.root)){coopRoster[s]=1;int oi=opponentIndexFor(p);if(oi>=0&&opponents[oi].waitingRespawn)coopDead[s]=1;}}
 int count=0;for(int s=0;s<DESKTOP_PARTY_COUNT;s++)count+=coopRoster[s];if(count>1)coopActive=1;
}
static EntityPlayer*coopLeader(void){for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(coopRoster[s]&&!coopDead[s]&&combatAlive(p))return p;}return player();}
static void coopRestore(EntityPlayer*p,EntityPlayer*anchor){
 int s=RSDK.GetEntitySlot(p);Vector2 at=anchor->position;int foot=Player_GetHitbox(anchor)->bottom;p->superState=SUPERSTATE_NONE;p->superBlendState=p->superBlendAmount=0;p->isTransforming=false;p->shield=SHIELD_NONE;Player_ChangeCharacter(p,p->characterID);erzNormalPalette(p);p->position=(Vector2){metalWrapX(at.x+fixed(s?32:-32)),at.y+fixed(foot-Player_GetHitbox(p)->bottom)};p->velocity=(Vector2){0,0};p->groundVel=0;p->rotation=p->angle=p->collisionMode=p->collisionPlane=0;p->tileCollisions=TILECOLLISION_DOWN;p->outerbox=p->innerbox=NULL;p->state=Player_State_Air;p->onGround=false;p->nextAirState=p->nextGroundState=StateMachine_None;p->stateInput=s==0?Player_Input_P1:Player_Input_P2_Player;p->deathType=0;p->interaction=p->visible=true;p->active=ACTIVE_NORMAL;p->rings=Desktop_IsOpponent(p)&&Desktop_IsControlled(p)&&controlledOpponentMonitors?2:0;p->ringExtraLife=100;p->blinkTimer=120;p->invincibleTimer=0;p->timer=p->controlLock=p->jumpAbilityState=0;p->applyJumpCap=false;p->speedShoesTimer=0;Player_UpdatePhysicsState(p);RSDK.SetSpriteAnimation(p->aniFrames,ANI_IDLE,&p->animator,true,0);if(s==0){respawnTimer=gameOver=0;standingWindow=NULL;supportY=-1;}if(s==1)buddyDying=0;
 logLine(s?"COOP buddy returned beside survivor":"COOP player one returned beside survivor");
}
static void coopReviveBetween(void){
 if(!coopActive)return;EntityPlayer*anchor=coopLeader();if(!combatAlive(anchor)||coopDead[anchor->playerID])return;
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(coopRoster[s]&&coopDead[s]&&(s==0||(s==1&&buddyCharacter)||((!bossRush||controlledOpponentCoop)&&controlledOpponentRespawn&&Desktop_IsControlled(RSDK_GET_ENTITY(s,Player))))){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);coopDead[s]=coopDeathAge[s]=0;int oi=opponentIndexFor(p);if(oi>=0)opponents[oi].waitingRespawn=opponents[oi].respawnAge=opponents[oi].dying=0;coopRestore(p,anchor);}
}
static int coopDeath(EntityPlayer*p){
 if(bossRetainedDeath)return 0;
 if(!boss.kind)return 0;coopCollect();int s=RSDK.GetEntitySlot(p);if(!coopActive||s<0||s>=DESKTOP_PARTY_COUNT||!coopRoster[s])return 0;if(coopDead[s])return 1;
 coopDead[s]=1;coopDeathAge[s]=0;if(s==0){deaths++;if(!infiniteLives&&p->lives>0)p->lives--;}
 if(Desktop_IsOpponent(p)&&Desktop_IsControlled(p)&&controlledOpponentRespawn)opponentQueueRespawn(p);
 if(s==0||p->sidekick){desktopDeathPresentation(p);if(s==0){dragging=climbing=0;releaseGameCapture();standingWindow=NULL;supportY=-1;}}
 logLine("COOP teammate down; encounter continues for survivors");return 1;
}
static int coopPlayerBefore(EntityPlayer*p){
 int s=RSDK.GetEntitySlot(p);if(s<0||s>=DESKTOP_PARTY_COUNT)return 0;
 if(boss.kind&&p->deathType&&coopDeath(p)&&Desktop_IsOpponent(p))return opponentBefore(p);
 if(!coopDead[s]||!coopActive)return 0;if(Desktop_IsOpponent(p))return opponentBefore(p);
 p->deathType=0;p->interaction=false;p->state=p->animator.animationID==ANI_DROWN?Player_State_Drown:Player_State_Death;
 if(++coopDeathAge[s]<90){desktopDeathMotion(p);p->visible=p->position.y<fixed(worldH+64);}else p->visible=false;
 return 1;
}
static void coopTick(void){
 if(bossRetainedDeath)return;
 if(!boss.kind)return;coopCollect();if(!coopActive||nativeBossParentActive())return;int alive=0;
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(coopRoster[s]&&!coopDead[s]){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID!=Player->classID){coopDead[s]=1;continue;}if(p->deathType)coopDeath(p);else alive++;}
 if(alive){if(boss.finish)coopReviveBetween();return;}int leaderDown=coopDead[0],buddyDown=coopDead[1];coopActive=0;memset(coopRoster,0,sizeof(coopRoster));memset(coopDead,0,sizeof(coopDead));if(!keepBossesAfterDeath)removeBosses();else bossRetainedDeath=1;logLine(keepBossesAfterDeath?"COOP all teammates down; encounter retained":"COOP all teammates down; encounter and rush ended");if(leaderDown){coopDeathPaid=1;player()->deathType=PLAYER_DEATH_DIE_USESFX;beginDeath();}if(buddyDown&&buddyCharacter){buddyDying=0;resetBuddy();RSDK_GET_ENTITY(SLOT_PLAYER2,Player)->rings=0;}
}
static void bossTick(void);static void startBoss(int,int);static void setBossRush(int);static void bossFinish(void);
static int additionalBossEntity(Entity*);static int additionalBossMove(Entity*,int,int);
static int meterBossEntity(Entity*);
static int bossEntity(Entity*e){if(additionalBossEntity(e))return 1;return e&&((SilverSonic&&e->classID==SilverSonic->classID)||(MSBomb&&e->classID==MSBomb->classID)||(DDWrecker&&e->classID==DDWrecker->classID)||(MetalSonic&&e->classID==MetalSonic->classID)||(MSHologram&&e->classID==MSHologram->classID)||(MSOrb&&e->classID==MSOrb->classID)||(HeavyShinobi&&e->classID==HeavyShinobi->classID));}
static void clearBossEncounter(void){
    bossRetainedDeath=0;
    chaosClear();
    if(boss.kind==30)phantomClear();
    if(boss.kind==29)laundroClear();
    if(boss.kind==28)megaClear();
    if(boss.kind==27)drillerClear();
    if(boss.kind==26)crimsonClear();
    if(boss.kind==25)kingClear();
    if(boss.kind==24)dbClear();
    if(boss.kind==23)uberClear();
    if(boss.kind==22)diveClear();
    if(boss.kind==21)puyoClear();
    if(boss.kind==20)pistonClear();
    if(boss.kind==19)spiderClear();
    if(boss.kind==18)squeezeClear();
    if(boss.kind==17)gigaClear();
    if(boss.kind==16)shiverClear();
    if(boss.kind==14)meterClear();
    if(boss.kind==15)amoebaClear();
    if(boss.kind==13)erzClear();
    if(boss.kind==12)gunnerClear();
    if(boss.kind==11&&TVPole){Entity*save=SceneInfo->entity;for(int n=boss.base;n<boss.base+6;n++){EntityTVPole*p=RSDK_GET_ENTITY(n,TVPole);if(p->classID==TVPole->classID){SceneInfo->entity=(Entity*)p;TVPole_State_ForceRelease();}}SceneInfo->entity=save;}
    if(riderArenaCreate)riderArenaCreate(NULL,0);
    if(riderFlameSaved&&Flamethrower){Flamethrower->aniFrames=riderOldFlameFrames;Flamethrower->hitboxMouthH.left=riderOldMouth;riderFlameSaved=0;}
    if(boss.kind==5&&boss.root>=0&&Desktop_IsOpponent(RSDK_GET_ENTITY(boss.root,Player)))removeOneOpponent(RSDK_GET_ENTITY(boss.root,Player));
    if(boss.kind==4&&Ice){for(int s=0;s<DESKTOP_ACTOR_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID==Player->classID&&p->state==Ice_PlayerState_Frozen){p->state=Player_State_Air;p->onGround=false;p->visible=true;p->outerbox=p->innerbox=NULL;p->abilityPtrs[0]=p->abilityPtrs[1]=NULL;}}for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){EntityIce*i=RSDK_GET_ENTITY(s,Ice);if(i->classID==Ice->classID&&i->state==Ice_State_PlayerBlock)destroyEntity(i);}}
    for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){Entity*e=RSDK_GET_ENTITY_GEN(slot);if(bossEntity(e)){if(dragItemSlot==slot){dragItemSlot=-1;releaseGameCapture();}destroyEntity(e);}}
    bossWindowClose();
    if(Animals){foreach_active(Animals,a){if(a->behaviour==ANIMAL_BEHAVE_FOLLOW)a->behaviour=ANIMAL_BEHAVE_FREE;}}
    if(Gachapandora)Gachapandora->eggman=NULL;
    coopActive=0;memset(coopRoster,0,sizeof(coopRoster));memset(coopDead,0,sizeof(coopDead));memset(coopDeathAge,0,sizeof(coopDeathAge));weatherCeilingCount=0;bossSlot=-1;memset(&boss,0,sizeof(boss));bossMusicTrack=0;if(ready)restoreDesktopMusic();
}
static void removeBosses(void){if(chaosCurrent){boss.finish=1;return;}if(bossCelebration)bossVictoryEnd();coopReviveBetween();coopActive=0;memset(coopRoster,0,sizeof(coopRoster));memset(coopDead,0,sizeof(coopDead));bossMusicSilence=0;bossRestartKind=0;bossRush=0;bossRushIndex=0;saveOption("BossRush",0);clearBossEncounter();opponentFinishEncounter();}
static void spawnSilverWave(void){
    if(!bossAssetsLoaded){
        if(!attachObject||attachObject("SilverSonic","SSZ2")<=0||attachObject("MSBomb","SSZ2")<=0||attachObject("MetalSonic","SSZ2")<=0||!SilverSonic||SilverSonic->aniFrames==(uint16)-1){logLine("BOSS Silver Sonic assets unavailable");return;}
        externalClass[SilverSonic->classID]=1;externalClass[MSBomb->classID]=1;bossAssetsLoaded=1;
    }
    if(bossBlockFreeSilver()==0){bossFinish();return;}
    int x=worldW/2,y=worldH/2;
    for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(!w->taskbar&&x>=w->l&&x<w->rgt&&y+24>w->t&&y-24<w->b)y=MAX(24,w->t-48);}
    EntitySilverSonic*b=CREATE_ENTITY(SilverSonic,NULL,fixed(x),fixed(y));
    b->active=ACTIVE_NORMAL;b->collisionLayers=0;b->tileCollisions=TILECOLLISION_NONE;
    bossSlot=RSDK.GetEntitySlot(b);spawned++;
    boss.scale=CLAMP((worldW-48)/272.0,1.0,8.0);
    char line[160];snprintf(line,sizeof(line),"BOSS Silver Sonic spawned slot=%d center=%d,%d arena=0..%d",bossSlot,x,y,worldW);logLine(line);
}
static int bossFloor(int x){
    int floor=worldH;
    if(!testMode){POINT p={originX+(int)(x*scaleX),originY+physicalH/2};MONITORINFO info={sizeof(info)};if(GetMonitorInfo(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),&info))floor=wy(info.rcMonitor.bottom);}
    for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar&&x>=w->l&&x<w->rgt)floor=MIN(floor,w->t);}return floor;
}
static int bossFlatWall(int x,int feet){
    int height,angle;return editorFloor&&editorFloor(x,MAX(0,feet-128),feet-16,0,&height,&angle)&&angle==0;
}
int chaosSingleSilverUpdate(EntitySilverSonic*b){
    if(!ready)return 0;
    if(Desktop_ItemHeld(b)){b->onGround=false;b->groundVel=0;return 1;}
    RSDK.ProcessAnimation(&b->animator);b->outerBox=RSDK.GetHitbox(&b->animator,0);b->innerBox=RSDK.GetHitbox(&b->animator,1);
    if(!b->outerBox||!b->innerBox)return 1;
    int previousX=b->position.x,previousY=b->position.y;
    int left=0,right=worldW,foot=b->outerBox->bottom,top=b->outerBox->top;
    for(int n=0;n<surfaceCount;n++){
        Surface*w=&surfaces[n];if(w->taskbar||(previousY>>16)+foot<=w->t||(previousY>>16)+top>=w->b)continue;
        if(w->rgt<=previousX>>16)left=MAX(left,w->rgt);
        else if(w->l>=previousX>>16)right=MIN(right,w->l);
        else if(previousX>>16<w->l+(w->rgt-w->l)/2)right=MIN(right,w->l);
        else left=MAX(left,w->rgt);
    }
    // Detect vertical faces of flat terrain without attaching to curved ramps.
    int travel=MAX(1,abs((b->onGround?b->groundVel:b->velocity.x)>>16)+1);
    if(editorFloor){
        if(b->velocity.x>0||b->groundVel>0){for(int dx=0;dx<=travel;dx++){int x=(previousX>>16)+24+dx;if(bossFlatWall(x,(previousY>>16)+foot)){right=MIN(right,x);break;}}}
        else if(b->velocity.x<0||b->groundVel<0){for(int dx=0;dx<=travel;dx++){int x=(previousX>>16)-24-dx;if(bossFlatWall(x,(previousY>>16)+foot)){left=MAX(left,x);break;}}}
    }
    int32 oldLeft=Zone->playerBoundsL[0],oldRight=Zone->playerBoundsR[0];
    Zone->playerBoundsL[0]=fixed(left);Zone->playerBoundsR[0]=fixed(right);
    if(b->onGround)b->velocity.x=b->groundVel;
    b->position.x+=(int)(b->velocity.x*(boss.scale>0?boss.scale:CLAMP((worldW-48)/272.0,1.0,8.0)));b->position.y+=(int)(b->velocity.y*CLAMP(bossFloor(b->position.x>>16)/240.0,1.0,3.0));b->onGround=false;
    if(b->velocity.y<0){for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar)continue;if((b->position.x>>16)+b->outerBox->right>w->l&&(b->position.x>>16)+b->outerBox->left<w->rgt&&(previousY>>16)+top>=w->b&&(b->position.y>>16)+top<w->b){b->position.y=fixed(w->b-top);b->velocity.y=0;break;}}}
    int floor=bossFloor(b->position.x>>16);
    if(b->velocity.y>=0){
        for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar)continue;if((b->position.x>>16)+b->outerBox->right>w->l&&(b->position.x>>16)+b->outerBox->left<w->rgt&&(previousY>>16)+foot<=w->t+2&&(b->position.y>>16)+foot>=w->t)floor=MIN(floor,w->t);}
        // Flat native terrain supports the boss; curves remain passable.
        int height,angle;if(editorFloor&&editorFloor(b->position.x>>16,(previousY>>16)+foot-2,(b->position.y>>16)+foot,0,&height,&angle)&&angle==0)floor=MIN(floor,height);
        if(b->position.y>=fixed(floor-foot)){b->position.y=fixed(floor-foot);b->velocity.y=0;b->onGround=true;}
    }
    if(!b->onGround&&b->state!=SilverSonic_State_RollJump&&b->state!=SilverSonic_State_RollRebound&&b->state!=SilverSonic_State_Boost_Air&&b->state!=SilverSonic_State_FinishedBoost)b->velocity.y+=0x3800;
    if(b->onGround)b->groundVel=b->velocity.x;
    // Sweep native attack collisions across scaled movement to avoid tunneling.
    Vector2 end=b->position;int steps=MAX(abs(end.x-previousX),abs(end.y-previousY))/fixed(8)+1;
    for(int n=1;n<steps&&b->classID==SilverSonic->classID;n++){
        b->position.x=previousX+(long long)(end.x-previousX)*n/steps;b->position.y=previousY+(long long)(end.y-previousY)*n/steps;
        if(b->state==SilverSonic_State_Roll||b->state==SilverSonic_State_RollJump||b->state==SilverSonic_State_RollRebound||b->state==SilverSonic_State_Spindash)SilverSonic_CheckPlayerCollisions_Ball();
        else if(b->state==SilverSonic_State_ArmAttack)SilverSonic_CheckPlayerCollisions_Arm();
        else if(b->state==SilverSonic_State_Boost_Air||b->state==SilverSonic_State_Boost_Ground||b->state==SilverSonic_State_FinishedBoost||b->state==SilverSonic_State_FinishedAttack)SilverSonic_CheckPlayerCollisions_Badnik();
    }
    b->position=end;if(b->classID!=SilverSonic->classID){Zone->playerBoundsL[0]=oldLeft;Zone->playerBoundsR[0]=oldRight;return 1;}
    StateMachine_Run(b->state);
    if(b->classID==SilverSonic->classID){
        if(b->onGround&&b->state==SilverSonic_State_FinishedAttack)b->groundVel=b->velocity.x=0;
        // The native attack sees the crossing first, then the desktop wall clamps it.
        b->position.x=CLAMP(b->position.x,fixed(left+24),fixed(MAX(left+24,right-24)));
    }
    Zone->playerBoundsL[0]=oldLeft;Zone->playerBoundsR[0]=oldRight;
    return 1;
}
static void bossReport(void){
    if(testMode){char line[180];snprintf(line,sizeof(line),"ENCOUNTER kind=%d phase=%d defeated=%d wait=%d finish=%d rush=%d index=%d music=%d scale=%.3f root=%d",boss.kind,boss.phase,boss.defeated,boss.wait,boss.finish,bossRush,bossRushIndex,bossMusicTrack,boss.scale,boss.root);logLine(line);}
    if(bossSlot<0||boss.kind!=1||!SilverSonic)return;EntitySilverSonic*b=RSDK_GET_ENTITY(bossSlot,SilverSonic);char line[220];
    int state=b->classID!=SilverSonic->classID?-1:b->state==SilverSonic_State_Appear?0:b->state==SilverSonic_State_ArmAttack?1:b->state==SilverSonic_State_BoostReady?2:b->state==SilverSonic_State_Boost_Air?3:b->state==SilverSonic_State_Boost_Ground?4:b->state==SilverSonic_State_Crouch?5:b->state==SilverSonic_State_Spindash?6:b->state==SilverSonic_State_Roll?7:b->state==SilverSonic_State_RollJump?8:b->state==SilverSonic_State_RollRebound?9:10;
    snprintf(line,sizeof(line),"BOSS class=%d silver=%d state=%d pos=%d,%d velocity=%d,%d ground=%d held=%d bounds=%d,%d",b->classID,b->classID==SilverSonic->classID,state,b->position.x>>16,b->position.y>>16,b->velocity.x,b->velocity.y,b->onGround,Desktop_ItemHeld(b),Zone->playerBoundsL[0],Zone->playerBoundsR[0]);logLine(line);
}
#include "DesktopBossChaosAliases.inc"
#include "DesktopBossSession.inc"
#include "DesktopBossChaos.inc"

static void bossKeptRespawn(EntityPlayer*p){
 if(!bossRetainedDeath)return;bossRetainedDeath=0;if(!boss.kind)return;
 int x=boss.homeX;if(x<24||x>worldW-24)x=wx((mainMonitor.left+mainMonitor.right)/2);
 if(bossWindowKind)x=(bossWindowRect.left+bossWindowRect.right)/2;
 p->position.x=fixed(CLAMP(x,24,worldW-24));p->position.y=fixed(bossFloor(p->position.x>>16)-48);p->onGround=false;p->state=Player_State_Air;p->blinkTimer=180;
}
