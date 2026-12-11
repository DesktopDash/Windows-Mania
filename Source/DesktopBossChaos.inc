#undef bossOpponentTick
#undef bossOpponentLethal
#undef bossOpponentDefeated
#undef Desktop_MetalUpdate
#undef Desktop_MetalDraw
#undef Desktop_RiderUpdate
#undef Desktop_GigaUpdate
#undef Desktop_GigaDefeat
#undef Desktop_GunnerUpdate
#undef Desktop_GunnerDraw
#undef Desktop_MeterDroidUpdate
#undef Desktop_AmoebaDroidUpdate
#undef Desktop_ShiversawUpdate
#undef Desktop_ShiversawDraw
#undef Desktop_DBTowerUpdate
#undef Desktop_HeavyKingUpdate
#undef Desktop_DiveUpdate
#undef Desktop_ScrewUpdate
#undef Desktop_ScrewDraw
#undef Desktop_SilverSonicUpdate
#undef Desktop_SilverDefeated
#undef Desktop_DDWUpdate
#undef Desktop_DDWDefeated
#undef Desktop_ShinobiUpdate
#undef Desktop_ShinobiDefeated
#undef Desktop_MysticUpdate
#undef Desktop_GachaUpdate
#undef Desktop_DERUpdate
#undef Desktop_HotaruUpdate
#undef Desktop_WeatherUpdate
#undef Desktop_WeatherDraw
#undef Desktop_WeatherDefeated
#undef Desktop_WeatherHeld
#undef Desktop_AdditionalBossDefeated

typedef struct {DesktopBossState state;int used,slot,rootClass;unsigned char *data;size_t bytes;} ChaosBoss;
static ChaosBoss *chaosBosses;
static int chaosHigh;
static uint16 chaosOwner[ENTITY_COUNT],chaosClass[ENTITY_COUNT];
static Entity*(*chaosOriginalCreate)(uint16,void*,int32,int32);
#include "DesktopBossChaosState.inc"
static void chaosClaim(Entity*e){if(!e)return;int s=RSDK.GetEntitySlot(e);if(s<2||s>=ENTITY_COUNT)return;chaosOwner[s]=chaosCurrent;chaosClass[s]=e->classID;}
static int chaosOwnerOf(Entity*);
static Entity*chaosCreate(uint16 cls,void*data,int32 x,int32 y){int owner=chaosCurrent?chaosCurrent:chaosOwnerOf(SceneInfo->entity);Entity*e=chaosOriginalCreate(cls,data,x,y);if(e){int s=RSDK.GetEntitySlot(e);if(s>=2&&s<ENTITY_COUNT){chaosOwner[s]=owner;chaosClass[s]=e->classID;}}return e;}
static int chaosOwnerOf(Entity*e){if(!chaosCount||!e)return 0;int s=RSDK.GetEntitySlot(e);if(s<0||s>=ENTITY_COUNT||chaosClass[s]!=e->classID)return 0;int id=chaosOwner[s];return id&&chaosBosses&&chaosBosses[id-1].used?id:0;}
static int chaosSame(Entity*e){return !chaosCount||chaosOwnerOf(e)==chaosCurrent;}
typedef struct {DesktopBossState state;int slot,previous,changed;} ChaosScope;
static ChaosScope chaosEnter(Entity*e){ChaosScope c={0};if(chaosCurrent)return c;int id=chaosOwnerOf(e);if(!id)return c;c.state=boss;c.slot=bossSlot;c.previous=chaosCurrent;c.changed=1;chaosState(chaosBosses[id-1].state.kind,chaosScratch,0);chaosState(chaosBosses[id-1].state.kind,chaosBosses[id-1].data,1);chaosCurrent=id;boss=chaosBosses[id-1].state;bossSlot=chaosBosses[id-1].slot;return c;}
static void chaosLeave(ChaosScope*c){if(!c->changed)return;chaosState(boss.kind,chaosBosses[chaosCurrent-1].data,0);chaosState(boss.kind,chaosScratch,1);chaosBosses[chaosCurrent-1].state=boss;chaosBosses[chaosCurrent-1].slot=bossSlot;boss=c->state;bossSlot=c->slot;chaosCurrent=c->previous;}
static void chaosDrop(int id){if(!chaosBosses||!chaosBosses[id-1].used)return;if(chaosBosses[id-1].state.kind==12)gunnerReleaseMember(&chaosBosses[id-1].state.gunnerMember);if(chaosBosses[id-1].state.kind==4&&Ice){for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID==Player->classID&&p->state==Ice_PlayerState_Frozen){p->state=Player_State_Air;p->onGround=false;p->visible=true;p->outerbox=p->innerbox=NULL;p->abilityPtrs[0]=p->abilityPtrs[1]=NULL;}}}for(int s=2;s<ENTITY_COUNT;s++)if(chaosOwner[s]==id){if(RSDK_GET_ENTITY_GEN(s)->classID==chaosClass[s]){if(chaosBosses[id-1].state.kind==8&&Gachapandora&&chaosClass[s]==Gachapandora->classID){EntityGachapandora*a=RSDK_GET_ENTITY(s,Gachapandora);EntityPlayer*p=(EntityPlayer*)a->parent;if(a->type==GACHAPANDORA_AMY&&p&&p->classID==Player->classID){if(p->stateInput==Gachapandora_Player_StateInput_P1Grabbed)p->stateInput=Player_Input_P1;else if(p->stateInput==Gachapandora_Player_StateInput_P2PlayerGrabbed)p->stateInput=Player_Input_P2_Player;else if(p->stateInput==Gachapandora_Player_StateInput_P2AIGrabbed)p->stateInput=Player_Input_P2_AI;}}if(chaosBosses[id-1].state.kind==5&&RSDK_GET_ENTITY_GEN(s)->classID==Player->classID)removeOneOpponent(RSDK_GET_ENTITY(s,Player));if(dragItemSlot==s){dragItemSlot=-1;releaseGameCapture();}destroyEntitySlot(s);}chaosOwner[s]=chaosClass[s]=0;}free(chaosBosses[id-1].data);memset(&chaosBosses[id-1],0,sizeof(ChaosBoss));chaosCount--;if(!chaosCount){chaosBind(0);if(RSDK.CreateEntity==chaosCreate)RSDK.CreateEntity=chaosOriginalCreate;}}
static void chaosClear(void){if(chaosCurrent)return;if(chaosBosses){for(int id=1;id<=chaosHigh;id++)if(chaosBosses[id-1].used)chaosDrop(id);free(chaosBosses);chaosBosses=NULL;}if(RSDK.CreateEntity==chaosCreate)RSDK.CreateEntity=chaosOriginalCreate;chaosBind(0);free(chaosScratch);chaosScratch=NULL;chaosScratchBytes=0;chaosCount=chaosHigh=0;memset(chaosOwner,0,sizeof(chaosOwner));memset(chaosClass,0,sizeof(chaosClass));}
static void chaosSpawn(int kind){
 if(!chaosBind(1)||!chaosPrepare(kind)){logLine("MULTIBOSS context/asset setup unavailable");return;}
 if(!chaosBosses){chaosBosses=calloc(ENTITY_COUNT,sizeof(ChaosBoss));if(!chaosBosses)return;}
 int id=1;while(id<=ENTITY_COUNT&&chaosBosses[id-1].used)id++;if(id>ENTITY_COUNT||bossBlock(16)<0){logLine("MULTIBOSS no free encounter slots");return;}
 uint16 before[ENTITY_COUNT];for(int s=0;s<ENTITY_COUNT;s++)before[s]=RSDK_GET_ENTITY_GEN(s)->classID;
 size_t bytes=chaosState(kind,NULL,0);if(!chaosReserve(bytes))return;unsigned char*data=malloc(bytes);if(!data)return;chaosState(kind,chaosScratch,0);
 EntityPlayer savedPlayers[DESKTOP_PARTY_COUNT];for(int s=0;s<DESKTOP_PARTY_COUNT;s++)savedPlayers[s]=*RSDK_GET_ENTITY(s,Player);
 DesktopBossState saved=boss;int savedSlot=bossSlot,savedMusic=bossMusicTrack;
 memset(&boss,0,sizeof(boss));boss.kind=kind;boss.scale=saved.scale>0?saved.scale:CLAMP((worldW-48)/272.0,1.0,8.0);bossSlot=-1;
 chaosBosses[id-1].data=data;chaosBosses[id-1].bytes=bytes;chaosBosses[id-1].used=1;chaosHigh=MAX(chaosHigh,id);chaosCount++;chaosCurrent=id;if(RSDK.CreateEntity!=chaosCreate){chaosOriginalCreate=RSDK.CreateEntity;RSDK.CreateEntity=chaosCreate;}
 if(kind==1)spawnSilverWave();else if(kind==2)spawnDDW();else if(kind==3)spawnMetalIntro();else if(kind==4)spawnShinobi();else if(kind==5)spawnSonicBoss();else if(kind==10)spawnHotaruBoss();else if(kind==11)spawnWeatherBoss();else if(kind==12)spawnGunnerBoss();else if(kind==13)spawnERZBoss();else if(kind==14)spawnMeterBoss();else if(kind==15)spawnAmoebaBoss();else if(kind==16)spawnShiversawBoss();else if(kind==17)spawnGigaBoss();else if(kind==22)spawnDiveBoss();else if(kind==24)spawnDBTowerBoss();else if(kind==25)spawnHeavyKingBoss();else spawnAdditionalBoss(kind);
 if(kind==13&&bossSlot>=2){boss.phase=3;memset(erzTeam,0,sizeof(erzTeam));EntityPhantomKing*k=ERZStart->king;EntityKleptoMobile*m=ERZStart->eggman;k->position=k->originPos=(Vector2){fixed(worldW/2+120),fixed(worldH/2)};PhantomKing_SetupKing(k);k->canLaunchAttacks=true;m->position=m->originPos=(Vector2){fixed(worldW/2-120),fixed(worldH/2)};m->state=KleptoMobile_State_MoveAround;}
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(kind!=5||s!=bossSlot)*RSDK_GET_ENTITY(s,Player)=savedPlayers[s];
 chaosBosses[id-1].state=boss;chaosBosses[id-1].slot=bossSlot;chaosBosses[id-1].rootClass=bossSlot>=0?RSDK_GET_ENTITY_GEN(bossSlot)->classID:0;chaosState(kind,data,0);chaosState(kind,chaosScratch,1);
 // Linked children allocated with ResetEntitySlot also belong to this encounter.
 for(int s=2;s<ENTITY_COUNT;s++)if(!before[s]&&RSDK_GET_ENTITY_GEN(s)->classID)chaosClaim(RSDK_GET_ENTITY_GEN(s));
 if(kind==5&&bossSlot>=2)chaosClaim(RSDK_GET_ENTITY_GEN(bossSlot));
 chaosCurrent=0;boss=saved;bossSlot=savedSlot;bossMusicTrack=savedMusic;
 if(chaosBosses[id-1].slot<2||!chaosBosses[id-1].rootClass)chaosDrop(id);
 char line[100];snprintf(line,sizeof(line),"MULTIBOSS added kind=%d extras=%d primary=%d",kind,chaosCount,boss.kind);logLine(line);
}
static void chaosTick(void){
 if(!chaosCount)return;
 DesktopBossState saved=boss;int savedSlot=bossSlot;
 for(int id=1;id<=chaosHigh;id++){ChaosBoss*c=&chaosBosses[id-1];if(!c->used)continue;
  if(c->slot>=2&&RSDK_GET_ENTITY_GEN(c->slot)->classID!=c->rootClass&&!c->state.wait&&!c->state.finish&&!(frames%30)&&!chaosHasBody(id))c->state.finish=90;
  if(c->state.finish){if(c->state.kind==12&&c->state.phase==3)gunnerReleaseMember(&c->state.gunnerMember);int wait=0;if(c->state.finish==1){chaosState(c->state.kind,chaosScratch,0);chaosState(c->state.kind,c->data,1);boss=c->state;bossSlot=c->slot;chaosCurrent=id;wait=bossExitPlaying();chaosState(c->state.kind,chaosScratch,1);chaosCurrent=0;boss=saved;bossSlot=savedSlot;}if(!wait&&!--c->state.finish)chaosDrop(id);continue;}
  chaosState(c->state.kind,chaosScratch,0);chaosState(c->state.kind,c->data,1);boss=c->state;bossSlot=c->slot;chaosCurrent=id;
  if(boss.kind==1&&boss.wait&&!DebugMode->debugActive&&!--boss.wait){spawnSilverWave();}
  if(boss.kind==2&&dragItemSlot<0){EntityDDWrecker*core=RSDK_GET_ENTITY(boss.root,DDWrecker);if(core->classID==DDWrecker->classID&&core->state!=DDWrecker_State_Die){int center=core->originPos.x>>16;if(center>=worldW-192)boss.ddwDirection=-1;else if(center<=192)boss.ddwDirection=1;int dx=fixed(CLAMP(worldW/424,2,8)*(boss.ddwDirection?boss.ddwDirection:1));for(int n=0;n<8;n++){EntityDDWrecker*d=RSDK_GET_ENTITY(boss.base+n,DDWrecker);if(d->classID==DDWrecker->classID){d->position.x+=dx;d->originPos.x+=dx;}}}}
  chaosExtraTick();c->state=boss;c->slot=bossSlot;chaosState(boss.kind,c->data,0);chaosState(boss.kind,chaosScratch,1);
 }
 chaosCurrent=0;boss=saved;bossSlot=savedSlot;
}
#define CHAOS_UPDATE(name,single,type) int name(type*e){if(!chaosCount)return single(e);ChaosScope c=chaosEnter((Entity*)e);int r=single(e);chaosLeave(&c);return r;}
#define CHAOS_VOID(name,single,type) void name(type*e){if(!chaosCount){single(e);return;}ChaosScope c=chaosEnter((Entity*)e);single(e);chaosLeave(&c);}
CHAOS_UPDATE(Desktop_SilverSonicUpdate,chaosSingleSilverUpdate,EntitySilverSonic)
CHAOS_VOID(Desktop_SilverDefeated,chaosSingleSilverDefeated,EntitySilverSonic)
CHAOS_UPDATE(Desktop_DDWUpdate,chaosSingleDDWUpdate,EntityDDWrecker)
CHAOS_VOID(Desktop_DDWDefeated,chaosSingleDDWDefeated,EntityDDWrecker)
CHAOS_UPDATE(Desktop_ShinobiUpdate,chaosSingleShinobiUpdate,EntityHeavyShinobi)
CHAOS_UPDATE(Desktop_MysticUpdate,chaosSingleMysticUpdate,EntityHeavyMystic)
CHAOS_UPDATE(Desktop_GachaUpdate,chaosSingleGachaUpdate,EntityGachapandora)
CHAOS_UPDATE(Desktop_DERUpdate,chaosSingleDERUpdate,EntityDERobot)
CHAOS_UPDATE(Desktop_HotaruUpdate,chaosSingleHotaruUpdate,EntityHotaruHiWatt)
CHAOS_UPDATE(Desktop_WeatherUpdate,chaosSingleWeatherUpdate,EntityWeatherMobile)
CHAOS_UPDATE(Desktop_WeatherDraw,chaosSingleWeatherDraw,EntityWeatherMobile)
CHAOS_UPDATE(Desktop_WeatherDefeated,chaosSingleWeatherDefeated,EntityWeatherMobile)
void Desktop_ShinobiDefeated(void){ChaosScope c=chaosEnter(SceneInfo->entity);chaosSingleShinobiDefeated();chaosLeave(&c);}
void Desktop_AdditionalBossDefeated(int k){ChaosScope c=chaosEnter(SceneInfo->entity);chaosSingleAdditionalDefeated(k);chaosLeave(&c);}
int Desktop_WeatherHeld(void){ChaosScope c=chaosEnter(SceneInfo->entity);int r=chaosSingleWeatherHeld();chaosLeave(&c);return r;}
CHAOS_UPDATE(Desktop_MetalUpdate,chaosSingleMetalUpdate,EntityMetalSonic)
CHAOS_UPDATE(Desktop_MetalDraw,chaosSingleMetalDraw,EntityMetalSonic)
CHAOS_UPDATE(Desktop_RiderUpdate,chaosSingleRiderUpdate,EntityHeavyRider)
CHAOS_UPDATE(Desktop_GigaUpdate,chaosSingleGigaUpdate,EntityGigaMetal)
CHAOS_UPDATE(Desktop_GigaDefeat,chaosSingleGigaDefeat,EntityGigaMetal)
CHAOS_UPDATE(Desktop_GunnerUpdate,chaosSingleGunnerUpdate,EntityHeavyGunner)
CHAOS_UPDATE(Desktop_GunnerDraw,chaosSingleGunnerDraw,EntityHeavyGunner)
CHAOS_UPDATE(Desktop_MeterDroidUpdate,chaosSingleMeterUpdate,EntityMeterDroid)
CHAOS_UPDATE(Desktop_AmoebaDroidUpdate,chaosSingleAmoebaUpdate,EntityAmoebaDroid)
CHAOS_UPDATE(Desktop_ShiversawUpdate,chaosSingleShiverUpdate,EntityShiversaw)
CHAOS_UPDATE(Desktop_ShiversawDraw,chaosSingleShiverDraw,EntityShiversaw)
CHAOS_UPDATE(Desktop_DBTowerUpdate,chaosSingleDBUpdate,EntityDBTower)
CHAOS_UPDATE(Desktop_HeavyKingUpdate,chaosSingleKingUpdate,EntityHeavyKing)
CHAOS_UPDATE(Desktop_DiveUpdate,chaosSingleDiveUpdate,EntityDiveEggman)
CHAOS_UPDATE(Desktop_ScrewUpdate,chaosSingleScrewUpdate,EntityScrewMobile)
CHAOS_UPDATE(Desktop_ScrewDraw,chaosSingleScrewDraw,EntityScrewMobile)
#undef CHAOS_UPDATE
#undef CHAOS_VOID
static int chaos18Checks(void);static void chaos18Fixture(void),chaos18Report(void);
static int chaos16Checks(void);static void chaosDetail(void),chaosActivateTest(void);
static int chaosChecks(void);
static int chaosTestCommand(const char*cmd){int n=0,k=0;if(!strncmp(cmd,"chaos18checks",13))return chaos18Checks();if(!strncmp(cmd,"chaos18fixture",14)){chaos18Fixture();return 1;}if(!strncmp(cmd,"chaos18report",13)){chaos18Report();return 1;}if(!strncmp(cmd,"chaosactivate",13)){chaosActivateTest();return 1;}if(!strncmp(cmd,"chaos16checks",13))return chaos16Checks();if(!strncmp(cmd,"chaosdetail",11)){chaosDetail();return 1;}if(!strncmp(cmd,"chaoschecks",11))return chaosChecks();if(sscanf(cmd,"chaosspawn %d %d",&k,&n)==2){for(int i=0;i<CLAMP(n,0,1000);i++)startBoss(CLAMP(k,1,30),0);return 1;}if(!strncmp(cmd,"chaosreport",11)){int owned=0;for(int s=2;s<ENTITY_COUNT;s++)owned+=chaosOwnerOf(RSDK_GET_ENTITY_GEN(s))!=0;char line[140];snprintf(line,sizeof(line),"MULTIBOSS enabled=%d extras=%d owned=%d primary=%d tab=%d rush=%d",multipleBosses,chaosCount,owned,boss.kind,bossWindowKind,bossRush);logLine(line);return 1;}return 0;}

static int bossMoveHeld(Entity*e,int x,int y){ChaosScope c=chaosEnter(e);int r=chaosSingleMoveHeld(e,x,y);chaosLeave(&c);return r;}
#include "DesktopBossChaosTests.inc"

#include "DesktopBossChaosEvents.inc"

static int chaosActor(EntityPlayer*p){if(!p||!Player||p->classID!=Player->classID)return 0;int id=chaosOwnerOf((Entity*)p);return id&&chaosBosses[id-1].state.kind==5;}
static int bossOpponentTick(EntityPlayer*p){ChaosScope c=chaosEnter((Entity*)p);int r=chaosSingleOpponentTick(p);chaosLeave(&c);return r;}
static int bossOpponentLethal(EntityPlayer*p){ChaosScope c=chaosEnter((Entity*)p);int r=chaosSingleOpponentLethal(p);chaosLeave(&c);return r;}
static void bossOpponentDefeated(void){ChaosScope c=chaosEnter((Entity*)opponentPlayer());chaosSingleOpponentDefeated();chaosLeave(&c);}

#include "DesktopBossChaos16Tests.inc"

int Desktop_BossSameEncounter(Entity*e){return chaosSame(e);}

#include "DesktopBossChaos18Tests.inc"
