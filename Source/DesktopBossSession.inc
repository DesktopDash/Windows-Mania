// Encounter lifecycle. Supported rush order follows the acts: GHZ1, SSZ2 silver, SSZ2 metal.
static void DesktopLegacy_MetalSonic_State_FinishAttack_Phase2(void);
static void DesktopLegacy_MetalSonic_State_BallAttack_Phase2(void);
static int bossBlock(int count){for(int s=RESERVE_ENTITY_COUNT;s<=ENTITY_COUNT-count;s++){int free=1;for(int n=0;n<count;n++)if(RSDK_GET_ENTITY_GEN(s+n)->classID){free=0;break;}if(free)return s;}return -1;}
static void bossTheme(int track){if(chaosCurrent)return;if(track==bossMusicTrack&&musicPlayingKind==3&&RSDK.ChannelActive(0)){bossMusicSilence=0;return;}if(musicPlayingKind==1&&RSDK.ChannelActive(0)){stageResumePos=RSDK.GetChannelPos(0);stageResumeTrack=selectedTrack;}bossMusicSilence=0;musicFadeTicks=0;musicPlayingKind=0;destroyEntitySlot(SLOT_MUSIC);bossMusicTrack=track;if(musicEnabled&&bossMusicEnabled){Music_ClearMusicStack();Music_SetMusicTrack(bossSong(track),TRACK_MINIBOSS,bossLoop(track));Music_PlayTrack(TRACK_MINIBOSS);}char line[128];snprintf(line,sizeof(line),"BOSS MUSIC file=%s loop=%u",bossSong(track),bossLoop(track));logLine(line);}
static int bossLoad(const char*name,const char*folder){int id=attachObject?attachObject(name,folder):-1;if(id>0&&id<256&&strcmp(name,"DDWrecker"))externalClass[id]=1;return id>0;}
#include "DesktopBossWindow.inc"
#include "DesktopBossAdditional.inc"
#include "DesktopBossExpansion.inc"
#include "DesktopEggReverie.inc"
#include "DesktopMeterDroid.inc"
#include "DesktopAmoebaDroid.inc"
#include "DesktopShiversaw.inc"
#include "DesktopGigaMetal.inc"
#include "DesktopBigSqueeze.inc"
#include "DesktopSpiderMobile.inc"
#include "DesktopEggPistons.inc"
#include "DesktopMeanBean.inc"
#include "DesktopDiveEggman.inc"
#include "DesktopUberCaterkiller.inc"
#include "DesktopDBTower.inc"
#include "DesktopHeavyKing.inc"
#include "DesktopCrimsonEye.inc"
#include "DesktopDrillerdroid.inc"
#include "DesktopMegaOctus.inc"
#include "DesktopLaundroMobile.inc"
#include "DesktopPhantomEgg.inc"
#include "DesktopNativeBoss.inc"
int Desktop_BackgroundPlayerTransported(void){return bossWindowKind&&bossWindowParty[0].present||boss.kind==21&&boss.phase&&!puyoRelease&&(puyoSelected==0||puyoCrew[0].present)||boss.kind==30&&phantomPocket>=0;}

static void spawnDDW(void){
    if(!bossLoad("DDWrecker","GHZ")){logLine("BOSS DDW assets unavailable");bossFinish();return;}
    int s=bossBlock(8);if(s<0){bossFinish();return;}
    Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
    RSDK.ResetEntitySlot(s,DDWrecker->classID,NULL);EntityDDWrecker*setup=RSDK_GET_ENTITY(s,DDWrecker);
    int x=wx((mainMonitor.left+mainMonitor.right)/2),l=0,r=worldW;
    // Native setup places the pivot 128px above its reference floor; lower it
    // 32px so the 64px sweep and 20px hitbox reach a grounded character.
    int y=bossFloor(x)+32;
    setup->position=(Vector2){fixed(x),fixed(y)};setup->timer=59;
    const int spin[]={-64,-32,-16,16,32,64},swing[]={32,48,64,80,96,128};for(int n=0;n<6;n++){DDWrecker->spinOffset[n]=spin[n];DDWrecker->swingOffset[n]=swing[n];}
    DDWrecker->camBoundL=fixed(l+64);DDWrecker->camBoundR=fixed(r-64);
    DDWrecker->bossBoundL=fixed(l+32);DDWrecker->bossBoundR=fixed(r-32);DDWrecker->bossBoundT=fixed(y-192);
    DDWrecker->attackVelocities[0]=(int)(0x1C000*CLAMP((r-l)/424.0,1.0,8.0));DDWrecker->attackVelocities[1]=DDWrecker->attackVelocities[0]>>2;DDWrecker->attackVelocities[2]=288*DDWrecker->attackVelocities[0]>>8;
    SceneInfo->entity=(Entity*)setup;SceneInfo->entitySlot=s;DDWrecker_State_InitChildren();
    EntityDDWrecker*core=RSDK_GET_ENTITY(s+3,DDWrecker);core->position.y=core->originPos.y;boss.ddwDirection=1;core->velocity.y=0;
    SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;boss.root=s+3;boss.base=s;bossSlot=s+3;
    bossTheme(1);logLine("BOSS DD Wrecker native linked encounter spawned at primary monitor center");
}
static void desktopMetalOpening(void);
static int metalOpeningAge,metalOpeningStep,metalOpeningTimer,metalOpeningAttack,metalOpeningSeen,metalOpeningDeck;
static Vector2 metalOpeningOffset;
static int metalWrapX(int x){int span=fixed(worldW);while(x<0)x+=span;while(x>=span)x-=span;return x;}
static EntityPlayer*metalChaseTarget(void){return Desktop_AttackTarget(RSDK_GET_ENTITY_GEN(boss.root));}
static int metalChaseFloor(void){return CLAMP(metalChaseTarget()->position.y>>16,40,worldH-36)+36;}
static void desktopMetalConstrain(EntityMetalSonic*m){
    m->position.x=metalWrapX(m->position.x);
    // Ball arcs own their landing plane. A monitor's different floor height
    // must not clamp an ascending arc and turn it into another landing.
    if(m->state!=DesktopLegacy_MetalSonic_State_BallAttack_Phase2)m->position.y=CLAMP(m->position.y,fixed(-64),fixed(bossFloor(m->position.x>>16)-24));
    if(boss.phase==1||boss.phase==3){
     EntityPlayer*p=metalChaseTarget();int lead=Desktop_WrapDistance(m->position.x-p->position.x);
     if(lead>fixed(192)){m->position.x=metalWrapX(p->position.x+fixed(192));m->velocity.x=MIN(m->velocity.x,p->velocity.x);}
     // Treat the moving wall as the boundary of an unwrapped lap. Neither the
     // front spikes nor the 222px backing blocks may be crossed by Metal.
     EntityPlatform*w=RSDK_GET_ENTITY(boss.root+2,Platform);int span=fixed(worldW),at=metalWrapX(m->position.x-w->position.x);
     int lo=fixed(64),hi=MAX(lo,span-fixed(254));if(at<lo||at>hi){m->position.x=metalWrapX(w->position.x+CLAMP(at,lo,hi));m->velocity.x=w->velocity.x;}
    }
}
static void desktopMetalDeath(void){
 RSDK_THIS(MetalSonic);self->position.x=metalWrapX(self->position.x+self->velocity.x);self->position.y+=self->velocity.y;
 self->velocity.y+=0x3800;self->rotation=(self->rotation+6)&511;self->drawFX|=FX_ROTATE;self->visible=true;
 if(!(self->timer%8)){CREATE_ENTITY(Explosion,INT_TO_VOID(EXPLOSION_BOSS),self->position.x+fixed(RSDK.Rand(-16,17)),self->position.y+fixed(RSDK.Rand(-20,21)));RSDK.PlaySfx(MetalSonic->sfxExplosion2,false,255);}
 if(++self->timer>=600||self->position.y>fixed(worldH+64)){destroyEntity(self);bossFinish();logLine("METAL57 rotating defeat left display before encounter completion");}
}
static void desktopMetalHit(EntityMetalSonic*m){
    if(boss.phase==3||m->invincibilityTimer||m->health<=0)return;
    boss.wallSlow=30;
    if(--m->health<=0){m->timer=0;m->state=desktopMetalDeath;m->velocity.x=0x30000;m->velocity.y=-0x30000;m->rotation=0;m->drawFX|=FX_ROTATE;RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_DEFEATED,&m->metalSonicAnimator,true,0);RSDK.SetSpriteAnimation(-1,0,&m->boosterAnimator,true,0);logLine("METAL defeated normally; no giant transformation");}
    else{m->invincibilityTimer=48;RSDK.PlaySfx(MetalSonic->sfxHit,false,255);}
}
static void desktopMetalCollisions(EntityMetalSonic*m){
    if(m->health<=0)return;
    if(boss.phase==3){if(metalOpeningStep>=2){foreach_active(Player,p){if(Player_CheckCollisionTouch(p,m,&MetalSonic->hitboxHover))Player_Hurt(p,m);}}return;}
    foreach_active(Player,p){if(!m->invincibilityTimer){Hitbox*box=m->metalSonicAnimator.animationID==MS_ANI_FLY?&MetalSonic->hitboxDash:&MetalSonic->hitboxHover;if(Player_CheckBadnikTouch(p,m,box)&&Player_CheckBossHit(p,m)){p->velocity.x=(p->velocity.x>>1)+m->velocity.x;p->velocity.y=(p->velocity.y>>1)+m->velocity.y;p->groundVel=p->velocity.x;desktopMetalHit(m);}}}
}
#include "DesktopMetalLegacy.inc"
static Animator metalWallAnimator;
// Retail SSZ2 Platform frame 1 contains the complete 237x32 spiked slab.
// Repeat its rows, without stretching its pixels, for taller desktop arenas.
static int metalWallCount,metalWallAge,metalWallReady;
static int metalWallY[64],metalWallV[64],metalWallLanded[64];
static void metalWallPrepare(void){
 int frames=RSDK.LoadSpriteAnimation("SSZ2/Platform.bin",SCOPE_STAGE);
 RSDK.SetSpriteAnimation(frames,0,&metalWallAnimator,true,1);
 metalWallCount=CLAMP((worldH+31)/32,1,64);metalWallAge=metalWallReady=0;
 for(int n=0;n<metalWallCount;n++){metalWallY[n]=-fixed(32+n*32);metalWallV[n]=metalWallLanded[n]=0;}
 EntityPlatform*w=RSDK_GET_ENTITY(boss.root+2,Platform);w->position=(Vector2){metalWrapX(player()->position.x-fixed(320)),fixed(worldH/2)};w->velocity.x=0;
}
static void metalWallDrop(void){
 ++metalWallAge;metalWallReady=1;int impact=0;
 for(int n=0;n<metalWallCount;n++){
  if(metalWallLanded[n])continue;metalWallReady=0;
  // Original eight thirty-tick drops, with extra rows grouped into the stack.
  if(metalWallAge<60+30*(n*8/metalWallCount))continue;
  metalWallY[n]+=metalWallV[n];metalWallV[n]+=0x3800;
  int target=fixed(worldH-16-n*32);
  if(metalWallY[n]>=target){metalWallY[n]=target;metalWallV[n]=0;metalWallLanded[n]=1;impact=1;}
 }
 if(impact)RSDK.PlaySfx(MetalSonic->sfxHit,false,255);
}
static int metalEntryFoot(EntityMetalSonic*m){const SpriteFrame*f=nativeSpriteFrame(&m->metalSonicAnimator);return f?f->pivotY+f->height:20;}
static void metalEntryStage(EntityMetalSonic*m,int stage){m->unused1=stage;m->timer=0;char line[120];snprintf(line,sizeof(line),"METAL56 entry stage=%d tick=%d animation=%d",stage,boss.entryTicks,m->metalSonicAnimator.animationID);logLine(line);}

static void startMetalChase(void){
    EntityMetalSonic*m=RSDK_GET_ENTITY(boss.root,MetalSonic);EntityPlatform*wall=RSDK_GET_ENTITY(boss.root+2,Platform);
    int entered=boss.phase==2;boss.phase=entered?3:1;MetalSonic->finishedAttacks=0;m->visible=true;m->active=ACTIVE_NORMAL;m->health=8;m->attackTimer=120;m->timer=0;m->velocity=(Vector2){0,0};
    if(!entered)m->position.y=fixed(bossFloor(m->position.x>>16)-36);m->direction=FLIP_NONE;m->state=entered?desktopMetalOpening:DesktopLegacy_MetalSonic_State_Hover_Phase2;
    metalOpeningAge=metalOpeningStep=metalOpeningSeen=metalOpeningDeck=0;metalOpeningTimer=150;
    RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_HOVER,&m->metalSonicAnimator,true,0);RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_BOOSTER_WEAK,&m->boosterAnimator,true,0);
    if(!entered){metalWallPrepare();for(int n=0;n<metalWallCount;n++){metalWallY[n]=fixed(worldH-16-n*32);metalWallLanded[n]=1;}metalWallReady=1;}
    wall->velocity.x=0;boss.wallDelay=60;boss.wallSpeed=fixed(6);
    bossTheme(2);logLine("METAL hologram broken; native pre-Plus chase attacks started; health=8");
}
// Native first-chase attack families, with player-relative positions replacing
// the original camera coordinates. Every attack commits its aim at release.
static void desktopMetalOpening(void){
 RSDK_THIS(MetalSonic);EntityPlayer*p=metalChaseTarget();++metalOpeningAge;
 if(metalOpeningStep==0){
  int side=(metalOpeningAge/120)&1?1:-1;int dx=Desktop_WrapDistance(p->position.x+fixed(side*104)-self->position.x);
  self->velocity.x=p->velocity.x+CLAMP(dx/24,-0x30000,0x30000);self->velocity.y=CLAMP((p->position.y-fixed(72)-self->position.y)/24,-0x30000,0x30000);
  self->position.x+=self->velocity.x;self->position.y+=self->velocity.y;
  if(metalOpeningAge>=2400){boss.phase=1;self->attackTimer=180;self->timer=0;self->state=DesktopLegacy_MetalSonic_State_Hover_Phase2;RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_HOVER,&self->metalSonicAnimator,true,0);logLine("METAL57 opening chase complete; damageable final chase; wall continues");}
  else if(--metalOpeningTimer<=0){
   if(metalOpeningDeck==7)metalOpeningDeck=0;do{metalOpeningAttack=RSDK.Rand(0,3);}while(metalOpeningDeck&(1<<metalOpeningAttack));metalOpeningDeck|=1<<metalOpeningAttack;metalOpeningSeen|=1<<metalOpeningAttack;metalOpeningStep=1;metalOpeningTimer=0;
   metalOpeningOffset=(Vector2){fixed(metalOpeningAttack==0?-144:104),metalOpeningAttack==0?0:-fixed(112)};
  }
 }else if(metalOpeningStep==1){
  int dx=Desktop_WrapDistance(p->position.x+metalOpeningOffset.x-self->position.x),dy=p->position.y+metalOpeningOffset.y-self->position.y;
  self->velocity.x=p->velocity.x+CLAMP(dx/16,-0x40000,0x40000);self->velocity.y=CLAMP(dy/16,-0x40000,0x40000);self->position.x+=self->velocity.x;self->position.y+=self->velocity.y;
  if(++metalOpeningTimer>=90||(metalOpeningTimer>=45&&abs(dx)<fixed(12)&&abs(dy)<fixed(12))){
   metalOpeningStep=2;metalOpeningTimer=60;int anim=metalOpeningAttack==0?MS_ANI_DASHATTACK:metalOpeningAttack==1?MS_ANI_ELECTRICATTACK:MS_ANI_BALLATTACK;
   RSDK.SetSpriteAnimation(MetalSonic->aniFrames,anim,&self->metalSonicAnimator,true,0);RSDK.SetSpriteAnimation(-1,0,&self->boosterAnimator,true,0);
   RSDK.PlaySfx(metalOpeningAttack==0?MetalSonic->sfxMSChargeFire:metalOpeningAttack==1?MetalSonic->sfxMSElecPulse:MetalSonic->sfxMSBall,false,255);
  }
 }else if(metalOpeningStep==2){
  self->position.x=metalWrapX(self->position.x+p->velocity.x);
  if(--metalOpeningTimer<=0){int dx=Desktop_WrapDistance(p->position.x-self->position.x),dy=p->position.y-self->position.y;
   if(metalOpeningAttack==0){self->velocity=(Vector2){dx<0?-0xC0000:0xC0000,0};RSDK.PlaySfx(MetalSonic->sfxMSFireball,false,255);}
   else if(metalOpeningAttack==1)self->velocity=(Vector2){dx<0?-0x40000:0x40000,0x88000};
   else{int angle=RSDK.ATan2(dx,dy);self->velocity=(Vector2){0xA00*RSDK.Cos256(angle),0xA00*RSDK.Sin256(angle)};RSDK.PlaySfx(Player->sfxPeelRelease,false,255);}
   metalOpeningStep=3;metalOpeningTimer=metalOpeningAttack==1?90:45;
  }
 }else{
  self->position.x+=self->velocity.x;self->position.y+=self->velocity.y;if(metalOpeningAttack==1)self->velocity.y-=0x3800;
  if(--metalOpeningTimer<=0){metalOpeningStep=0;metalOpeningTimer=150;RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_HOVER,&self->metalSonicAnimator,true,0);RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_BOOSTER_WEAK,&self->boosterAnimator,true,0);}
 }
 self->direction=self->velocity.x<0?FLIP_X:FLIP_NONE;desktopMetalConstrain(self);desktopMetalCollisions(self);
}
static void startMetalEntrance(void){
 EntityMetalSonic*m=RSDK_GET_ENTITY(boss.root,MetalSonic);boss.phase=2;boss.entryTicks=0;
 boss.homeX=wx((mainMonitor.left+mainMonitor.right)/2)+64;boss.homeY=bossFloor(boss.homeX);
 m->position=(Vector2){fixed(boss.homeX),fixed(boss.homeY+96)};m->visible=true;m->health=8;m->onGround=false;m->velocity=(Vector2){0,-0x80000};m->direction=FLIP_X;
 RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_ENTERPANEL,&m->metalSonicAnimator,true,6);m->metalSonicAnimator.speed=0;
 RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_BOOSTER_INTRO,&m->boosterAnimator,true,0);
 RSDK.PlaySfx(MetalSonic->sfxMSFireball,false,255);metalWallPrepare();metalEntryStage(m,0);bossTheme(2);
}
static void metalEntranceTick(EntityMetalSonic*m){
 ++boss.entryTicks;metalWallDrop();
 switch(m->unused1){
 case 0: // Native Appear: launch up from below, then rotate into the landing.
  m->velocity.y+=0x2000;m->position.y+=m->velocity.y;
  if(m->velocity.y>=0){RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_HOVERTURN,&m->metalSonicAnimator,true,3);RSDK.SetSpriteAnimation(-1,0,&m->boosterAnimator,true,0);m->velocity.x=0x18000;metalEntryStage(m,1);}break;
 case 1:
  m->velocity.y+=0x2000;m->position.x+=m->velocity.x;m->position.y+=m->velocity.y;
  if(m->position.y>=fixed(boss.homeY-metalEntryFoot(m))){RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_TAUNT,&m->metalSonicAnimator,true,0);m->position.y=fixed(boss.homeY-metalEntryFoot(m));m->metalSonicAnimator.speed=0;m->velocity=(Vector2){0,0};m->onGround=true;m->direction=FLIP_NONE;metalEntryStage(m,2);}break;
 case 2:if(++m->timer>=60){m->metalSonicAnimator.speed=1;metalEntryStage(m,3);}break;
 case 3:if(m->metalSonicAnimator.frameID==m->metalSonicAnimator.frameCount-1){RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_READY,&m->metalSonicAnimator,true,0);metalEntryStage(m,4);}break;
 case 4:if(++m->timer>=60){RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_BOOSTER_WEAK,&m->boosterAnimator,true,0);metalEntryStage(m,5);}break;
 case 5:if(++m->timer>=90&&metalWallReady){RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_BALLATTACK,&m->metalSonicAnimator,true,0);m->onGround=false;m->velocity=(Vector2){0x18000,-0x60000};RSDK.PlaySfx(MetalSonic->sfxJump2,false,255);metalEntryStage(m,6);}break;
 case 6:
  m->position.x=metalWrapX(m->position.x+m->velocity.x);m->position.y+=m->velocity.y;m->velocity.y+=0x3800;
  if(m->velocity.y>=0){metalEntryStage(m,7);startMetalChase();}break;
 }
}
static void spawnMetalIntro(void){
    if(!bossLoad("MetalSonic","SSZ2")||!bossLoad("MSHologram","SSZ2")||!bossLoad("MSOrb","SSZ2")){bossFinish();return;}
    int s=bossBlock(3);if(s<0){bossFinish();return;}
    int x=wx((mainMonitor.left+mainMonitor.right)/2),floor=bossFloor(x);RSDK.ResetEntitySlot(s,MetalSonic->classID,NULL);
    EntityMetalSonic*m=RSDK_GET_ENTITY(s,MetalSonic);m->position=(Vector2){fixed(x),fixed(wy((mainMonitor.top+mainMonitor.bottom)/2))};m->visible=false;m->active=ACTIVE_NORMAL;m->state=StateMachine_None;
    RSDK.ResetEntitySlot(s+1,MSHologram->classID,NULL);EntityMSHologram*h=RSDK_GET_ENTITY(s+1,MSHologram);h->position=(Vector2){fixed(x),fixed(floor-10)};h->active=ACTIVE_NORMAL;
    const SpriteFrame*f=nativeSpriteFrame?nativeSpriteFrame(&h->projectorAnimator):NULL;if(f)h->position.y=fixed(floor-f->pivotY-f->height);
    RSDK.ResetEntitySlot(s+2,MetalSonic->classID,NULL);EntityMetalSonic*proxy=RSDK_GET_ENTITY(s+2,MetalSonic);proxy->visible=false;proxy->active=ACTIVE_NEVER;
    boss.root=s;boss.base=s;bossSlot=s;boss.phase=0;logLine("METAL native animal hologram spawned at primary monitor center; break projector to begin chase");
}
#include "DesktopBossExtra.inc"
static void startBoss(int kind,int automatic){
    if(autoActive())autoSet(0);
    if(!automatic&&multipleBosses&&chaosEligible(kind)&&chaosEligible(boss.kind)&&!bossRush&&(!boss.finish||chaosCount)){chaosSpawn(kind);return;}
    if(rivalWaiting){rivalRespawnRequested=1;rivalDeathAge=60;rivalTick();}
    bossRestartKind=0;bossVictoryEnd();if(BSS_Message){for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++)if(RSDK_GET_ENTITY_GEN(s)->classID==BSS_Message->classID)destroyEntitySlot(s);}
    if(!automatic){bossRush=0;bossRushIndex=0;saveOption("BossRush",0);}bossMusicSilence=1;clearBossEncounter();boss.kind=kind;
    for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)if(opponents[n].active)opponents[n].monitorRolls=2;
    coopActive=0;memset(coopRoster,0,sizeof(coopRoster));memset(coopDead,0,sizeof(coopDead));memset(coopDeathAge,0,sizeof(coopDeathAge));coopCollect();
    if(bossRushStarting){bossRushStarting=0;bossGiftRing();}
    if(kind==1){bossTheme(1);spawnSilverWave();}
    else if(kind==18)spawnSqueezeBoss();
    else if(kind==19)spawnSpiderBoss();
    else if(kind==20)spawnPistonBoss();
    else if(kind==21)spawnPuyoBoss();
    else if(kind==22)spawnDiveBoss();
    else if(kind==23)spawnUberBoss();
    else if(kind==24)spawnDBTowerBoss();
    else if(kind==25)spawnHeavyKingBoss();
    else if(kind==26)spawnCrimsonBoss();
    else if(kind==27)spawnDrillerBoss();
    else if(kind==28)spawnMegaBoss();
    else if(kind==29)spawnLaundroBoss();
    else if(kind==30)spawnPhantomBoss();
    else if(kind==2)spawnDDW();else if(kind==3)spawnMetalIntro();else if(kind==4)spawnShinobi();else if(kind==5)spawnSonicBoss();else if(kind==10)spawnHotaruBoss();else if(kind==11)spawnWeatherBoss();else if(kind==12)spawnGunnerBoss();else if(kind==13)spawnERZBoss();else if(kind==14)spawnMeterBoss();else if(kind==15)spawnAmoebaBoss();else if(kind==16)spawnShiversawBoss();else if(kind==17)spawnGigaBoss();else if(kind>=6)spawnAdditionalBoss(kind);
}
static void spawnSilverBoss(void){startBoss(1,0);}
static void setBossRush(int enabled){bossRush=CLAMP(enabled,0,3);bossRushIndex=0;bossRushLength=0;int cater=RSDK.Rand(0,2)?23:24;for(int n=0;n<BOSS_COUNT;n++){int k=bossCatalogue[n].kind;if(bossRush!=2&&(k==23||k==24)&&k!=cater)continue;bossRushOrder[bossRushLength++]=k;}if(bossRush==3){for(int n=bossRushLength-1;n>0;n--){int j=RSDK.Rand(0,n+1),k=bossRushOrder[n];bossRushOrder[n]=bossRushOrder[j];bossRushOrder[j]=k;}bossRushLength=MIN(5,bossRushLength);}saveOption("BossRush",bossRush!=0);if(!testMode){char value[8];snprintf(value,sizeof(value),"%d",bossRush);WritePrivateProfileStringA("Desktop","BossRush",value,settingsFile);}if(bossRush){bossRushStarting=bossRush!=2;startBoss(bossRushOrder[0],1);if(bossRush==2){player()->rings=0;Player_GiveRings(player(),1,true);}}}
static void bossFinish(void){if(chaosCount&&!bossRush){if(!boss.finish)boss.finish=90;return;}if(chaosCurrent){if(!boss.finish)boss.finish=90;return;}if(!boss.kind||boss.finish)return;coopReviveBetween();boss.finish=bossRush&&bossRush!=2?180:90;bossMusicTrack=0;if(bossRush){bossMusicSilence=1;Music_ClearMusicStack();Music_FadeOut(0.04f);}else restoreDesktopMusic();if((boss.kind==2||boss.kind==3||boss.kind==5)&&player()->classID==Player->classID)Player_GiveScore(player(),1000);if(bossRush&&bossRush!=2)bossGiftRing();logLine(bossRush?"BOSS encounter complete; silent rush transition":"BOSS encounter complete; stage music restored");}
void Desktop_SilverDefeated(EntitySilverSonic*b){if(boss.kind!=1||boss.finish||RSDK.GetEntitySlot(b)!=bossSlot||b->classID!=SilverSonic->classID)return;boss.defeated++;bossSlot=-1;char line[100];snprintf(line,sizeof(line),"SILVER defeated %d/5",boss.defeated);logLine(line);if(boss.defeated>=5)bossFinish();else boss.wait=120;}
void Desktop_DDWDefeated(EntityDDWrecker*b){if(boss.kind!=2)return;int alive=0;for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){EntityDDWrecker*d=RSDK_GET_ENTITY(s,DDWrecker);if(d->classID==DDWrecker->classID&&(d->type==DDWRECKER_BALL1||d->type==DDWRECKER_BALL2)&&d->health>0&&chaosSame((Entity*)d))alive++;}if(!alive)bossFinish();}
int Desktop_DDWUpdate(EntityDDWrecker*d){
    if(!ready||boss.kind!=2)return 0;
    if(dragItemSlot>=0&&DDWrecker&&RSDK_GET_ENTITY_GEN(dragItemSlot)->classID==DDWrecker->classID)return 1;
    if(d->state==DDWrecker_State_Die){DDWrecker_Explode();if(++d->timer>=80)destroyEntity(d);return 1;}return 0;
}
static void metalWallEscape(EntityPlayer*p){
 if(boss.kind!=3||(boss.phase!=1&&boss.phase!=3)||boss.finish||!combatAlive(p)||!p->right||p->left||p->state==Player_State_Hurt)return;
 EntityPlatform*wall=RSDK_GET_ENTITY(boss.root+2,Platform);int gap=Desktop_WrapDistance(p->position.x-wall->position.x);if(gap<0||gap>fixed(180))return;
 // Native normal running tops out at the wall's speed. Give all characters
 // half a pixel per tick of clearance, without reducing faster moves.
 int escape=MAX(fixed(6),wall->velocity.x)+fixed(1)/2;
 if(p->onGround&&p->collisionMode==CMODE_FLOOR){p->groundVel=MAX(p->groundVel,escape);p->velocity.x=MAX(p->velocity.x,escape);}
 else if(!p->onGround)p->velocity.x=MAX(p->velocity.x,escape);
}
static int metalWallBarrier(EntityPlayer*p,int previousX){
 if(boss.kind!=3||(boss.phase!=1&&boss.phase!=3)||boss.finish||!combatAlive(p)||(p!=player()&&!p->sidekick&&!Desktop_IsControlled(p)))return 0;
 EntityPlatform*wall=RSDK_GET_ENTITY(boss.root+2,Platform);Hitbox*box=Player_GetHitbox(p);int clearance=fixed(12-(box?box->left:-10));int delta=Desktop_WrapDistance(p->position.x-wall->position.x),before=Desktop_WrapDistance(previousX-wall->position.x);
 if(abs(delta)>clearance&&!(before>=clearance&&delta<clearance&&delta>-fixed(128)))return 0;
 p->position.x=metalWrapX(wall->position.x+clearance);int speed=MAX(0,wall->velocity.x);if(p->velocity.x<speed)p->velocity.x=speed;if(p->onGround&&p->groundVel<speed)p->groundVel=speed;return 1;
}
static void metalWallContact(EntityPlayer*p,EntityPlatform*wall){if(p==player()&&testMode&&testNoBossDamage)return;if(bossRush==2)p->deathType=PLAYER_DEATH_DIE_USESFX;else combatHurt(p,(EntityPlayer*)wall);}
int Desktop_MetalUpdate(EntityMetalSonic*m){
    if(ready&&boss.kind==17)return gigaMetalUpdate(m);
    if(!ready||boss.kind!=3)return 0;
    if(RSDK.GetEntitySlot(m)!=boss.root||!boss.phase||Desktop_ItemHeld(m)||DebugMode->debugActive)return 1;
    if(m->invincibilityTimer)m->invincibilityTimer--;RSDK.ProcessAnimation(&m->metalSonicAnimator);RSDK.ProcessAnimation(&m->boosterAnimator);
    if(boss.phase==2){metalEntranceTick(m);return 1;}
    if(m->health<=0){desktopMetalDeath();return 1;}
    EntityPlatform*wall=RSDK_GET_ENTITY(boss.root+2,Platform);
    // Autonomous scroll hazard: the player must outrun it, even while standing still.
    if(boss.wallDelay>0){boss.wallDelay--;wall->velocity.x=0;}
    else{boss.wallSpeed=fixed(6);if(boss.wallSlow>0){boss.wallSlow--;boss.wallSpeed/=2;}wall->velocity.x=boss.wallSpeed;wall->position.x=metalWrapX(wall->position.x+wall->velocity.x);}
    wall->position.y=fixed(worldH/2);
    foreach_active(Player,p){if(metalWallBarrier(p,p->position.x))metalWallContact(p,wall);}
    if(boss.kind==3&&m->classID==MetalSonic->classID)StateMachine_Run(m->state);return 1;
}
int Desktop_MetalDraw(EntityMetalSonic*m){
 if(ready&&boss.kind==17){RSDK.DrawSprite(&m->boosterAnimator,NULL,false);RSDK.DrawSprite(&m->metalSonicAnimator,NULL,false);return 1;}
 if(!ready||boss.kind!=3)return 0;if(RSDK.GetEntitySlot(m)!=boss.root)return 1;
 if(!(m->invincibilityTimer&1)){
  Vector2 pos=m->position;RSDK.DrawSprite(&m->boosterAnimator,&pos,false);RSDK.DrawSprite(&m->metalSonicAnimator,&pos,false);
  if(pos.x<fixed(48)||pos.x>fixed(worldW-48)){pos.x+=pos.x<fixed(48)?fixed(worldW):-fixed(worldW);RSDK.DrawSprite(&m->boosterAnimator,&pos,false);RSDK.DrawSprite(&m->metalSonicAnimator,&pos,false);}
 }
 if((boss.phase==1||boss.phase==2||boss.phase==3)&&m->health>0){
  Entity*save=SceneInfo->entity;EntityMetalSonic*w=RSDK_GET_ENTITY(boss.root+2,MetalSonic);SceneInfo->entity=(Entity*)w;w->drawFX=FX_FLIP;w->direction=FLIP_NONE;
  for(int n=0;n<metalWallCount;n++){Vector2 pos={w->position.x,metalWallY[n]};if(pos.y<-fixed(32))continue;RSDK.DrawSprite(&metalWallAnimator,&pos,false);
   if(pos.x<fixed(222)||pos.x>fixed(worldW-15)){pos.x+=pos.x<fixed(222)?fixed(worldW):-fixed(worldW);RSDK.DrawSprite(&metalWallAnimator,&pos,false);}
  }SceneInfo->entity=save;
 }return 1;
}
static int chaosSingleMoveHeld(Entity*e,int x,int y){
    if(boss.kind==17&&gigaEntity(e)){gigaShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==30&&phantomEntity(e)){phantomShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==29&&laundroEntity(e)){laundroShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==28&&megaEntity(e)){megaShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==27&&drillerEntity(e)){drillerShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==26&&crimsonEntity(e)){crimsonShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==25&&kingEntity(e)){kingShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==24&&dbEntity(e)){dbShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==23&&uberEntity(e)){uberShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==22&&diveEntity(e)){diveShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==21&&puyoEntity(e)){puyoShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==20&&pistonEntity(e)){pistonShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==19&&spiderEntity(e)){spiderShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(boss.kind==18&&squeezeEntity(e)){squeezeShift(fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y);return 1;}
    if(additionalBossMove(e,x,y))return 1;
    if(!DDWrecker||e->classID!=DDWrecker->classID)return 0;
    int dx=fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,dy=fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y;
    for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){EntityDDWrecker*d=RSDK_GET_ENTITY(s,DDWrecker);if(d->classID==DDWrecker->classID&&chaosSame((Entity*)d)){d->position.x+=dx;d->position.y+=dy;d->originPos.x+=dx;d->originPos.y+=dy;}}
    DDWrecker->bossBoundL+=dx;DDWrecker->bossBoundR+=dx;DDWrecker->bossBoundT+=dy;DDWrecker->camBoundL+=dx;DDWrecker->camBoundR+=dx;return 1;
}
static void bossMiddleDelete(Entity*e){if(bossPlayerPickable(e)||bossEntity(e))removeBosses();}
static int bossDeleteAt(int x,int y){if(gunnerSceneUsers&&!gunnerSceneRunning&&gunnerFloor){int height,angle;if(gunnerFloor(x,y,0,&height,&angle)&&abs(y-height)<40){removeBosses();return 1;}}return 0;}
static void bossTick(void){
    chaosTick();
    chaosWatchPrimary();
    coopTick();
    if(boss.kind==7)riderTick();
    if(boss.kind==14)meterTick();
    if(boss.kind==15)amoebaTick();
    if(boss.kind==16)shiverTick();
    if(boss.kind==17&&gigaFlash>0)gigaFlash--;
    if(boss.kind==18)squeezeTick();
    if(boss.kind==19)spiderTick();
    if(boss.kind==20)pistonTick();
    if(boss.kind==30)phantomTick();
    if(boss.kind==29)laundroTick();
    if(boss.kind==28)megaTick();
    if(boss.kind==27)drillerTick();
    if(boss.kind==26)crimsonTick();
    if(boss.kind==25)kingTick();
    if(boss.kind==24)dbTick();
    if(boss.kind==23)uberTick();
    if(boss.kind==22)diveTick();
    if(boss.kind==21)puyoTick();
    if(boss.kind==5&&boss.phase==-1&&frames%60==0)spawnSonicBoss();
    if(boss.kind==13)erzTick();
    if(boss.kind==12)gunnerTick();
    if(boss.kind==2&&!boss.finish&&dragItemSlot<0){EntityDDWrecker*core=RSDK_GET_ENTITY(boss.root,DDWrecker);if(core->classID==DDWrecker->classID&&core->state!=DDWrecker_State_Die){int margin=192,center=core->originPos.x>>16,step=CLAMP(worldW/424,2,8);if(center>=worldW-margin)boss.ddwDirection=-1;else if(center<=margin)boss.ddwDirection=1;int dx=fixed(step*(boss.ddwDirection?boss.ddwDirection:1));for(int n=0;n<8;n++){EntityDDWrecker*d=RSDK_GET_ENTITY(boss.base+n,DDWrecker);if(d->classID==DDWrecker->classID){d->position.x+=dx;d->originPos.x+=dx;}}}}

    if(bossCelebration){bossVictoryAge++;if(bossVictoryAge>15&&!RSDK.ChannelActive(0)){bossVictoryEnd();restoreDesktopMusic();logLine("RUSH victory released after jingle ended");}}
    if(bossRestartKind){if(!respawnTimer&&!gameOver){int kind=bossRestartKind;bossRestartKind=0;startBoss(kind,1);}return;}
    if(!boss.kind){if(bossRush)setBossRush(bossRush);return;}
    if(boss.finish&&chaosCount)return;
    if(boss.finish){if(boss.finish==1&&bossExitPlaying())return;if(--boss.finish==0){int rush=bossRush,next=++bossRushIndex;clearBossEncounter();if(rush&&next<bossRushLength)startBoss(bossRushOrder[next],1);else{bossRush=0;saveOption("BossRush",0);if(rush){bossMusicSilence=0;bossPerfect();}}}return;}
    if(boss.kind==1&&boss.wait&&!DebugMode->debugActive){if(--boss.wait==0)spawnSilverWave();}
    if(boss.kind==3&&!boss.phase){EntityMSHologram*h=RSDK_GET_ENTITY(boss.root+1,MSHologram);if(h->classID==MSHologram->classID&&h->destroyed&&h->timer>=320)startMetalEntrance();}
}
#include "DesktopBossTests.inc"



