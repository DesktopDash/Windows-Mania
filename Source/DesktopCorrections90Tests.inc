static int32(*rush90Sfx)(uint16,int32,int32);static int rush90RingSounds;
static int32 rush90Sound(uint16 id,int32 loop,int32 priority){if(Ring&&id==Ring->sfxRing)rush90RingSounds++;return rush90Sfx(id,loop,priority);}
static int rush90(void){
 int oldCoop=controlledOpponentCoop,oldRespawn=controlledOpponentRespawn,oldMonitors=controlledOpponentMonitors;
 for(int mode=1;mode<=3;mode++){
  removeBosses();removeOpponent();setBuddy(0);resetPlayer();party79Fixture();controlledOpponentCoop=controlledOpponentRespawn=1;controlledOpponentMonitors=0;
  for(int s=0;s<DESKTOP_PARTY_COUNT;s++)RSDK_GET_ENTITY(s,Player)->rings=7;
  int ringsBefore=RSDK.GetEntityCount(Ring->classID,false);rush90Sfx=RSDK.PlaySfx;rush90RingSounds=0;RSDK.PlaySfx=rush90Sound;
  setBossRush(mode);int start=1;for(int s=0;s<DESKTOP_PARTY_COUNT;s++)start&=RSDK_GET_ENTITY(s,Player)->rings==(mode==2?(s?7:1):10);
  int noDrops=RSDK.GetEntityCount(Ring->classID,false)==ringsBefore,startSound=rush90RingSounds;
  // Use a desktop encounter for the actual defeat/revival grant, without native
  // worker visibility affecting the fixture. Preserve the real selected rush mode.
  startBoss(2,1);coopCollect();if(mode!=2)coopDeath(player());
  int expected[DESKTOP_PARTY_COUNT];for(int s=0;s<DESKTOP_PARTY_COUNT;s++)expected[s]=RSDK_GET_ENTITY(s,Player)->rings;
  rush90RingSounds=0;bossFinish();int recovery=1;for(int s=0;s<DESKTOP_PARTY_COUNT;s++)recovery&=RSDK_GET_ENTITY(s,Player)->rings==(mode==2?expected[s]:s?expected[s]+3:3);
  int sound=rush90RingSounds;bossFinish();int once=rush90RingSounds==sound;noDrops&=RSDK.GetEntityCount(Ring->classID,false)==ringsBefore;
  char line[230];snprintf(line,sizeof(line),"RUSH90 mode=%d fivePlayerStart=%d defeatRecovery=%d noWorldRings=%d startSoundCalls=%d defeatSoundCalls=%d duplicateFinishIgnored=%d",mode,start,recovery,noDrops,startSound,sound,once);logLine(line);RSDK.PlaySfx=rush90Sfx;
 }
 removeBosses();removeOpponent();setBuddy(0);resetPlayer();controlledOpponentCoop=oldCoop;controlledOpponentRespawn=oldRespawn;controlledOpponentMonitors=oldMonitors;return 1;
}
static int rushNative90(void){removeBosses();removeOpponent();setBuddy(0);resetPlayer();party79Fixture();for(int s=0;s<DESKTOP_PARTY_COUNT;s++)RSDK_GET_ENTITY(s,Player)->rings=7;bossRush=3;bossRushIndex=0;bossRushStarting=1;startBoss(27,1);int mask=0;for(int i=0;i<DESKTOP_PARTY_COUNT;i++)if(nativeBossParent&&nativeBossParent->players[i].rings==10)mask|=1<<i;char line[100];snprintf(line,sizeof(line),"RUSHNATIVE90 initialCaptureTenRingsMask=%d",mask);logLine(line);return 1;}
static int hotaru90(void){
 Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;
 for(int multiplayer=0;multiplayer<2;multiplayer++)for(int place=0;place<3;place++){
  removeBosses();removeOpponent();setBuddy(0);resetPlayer();if(multiplayer)party79Fixture();startBoss(10,0);coopCollect();
  EntityHotaruHiWatt*root=RSDK_GET_ENTITY(boss.root,HotaruHiWatt);root->visible=false;root->state=StateMachine_None;
  int alive=multiplayer?4:0;if(multiplayer)for(int s=0;s<4;s++)coopDeath(RSDK_GET_ENTITY(s,Player));
  EntityPlayer*p=RSDK_GET_ENTITY(alive,Player);int x=place==0?32:place==1?worldW/2:worldW-32;p->position=(Vector2){fixed(x),fixed(bossFloor(x)-20)};p->onGround=true;p->interaction=true;p->blinkTimer=p->invincibleTimer=60000;p->velocity=(Vector2){0,0};
  int targets=1;for(int n=0;n<100;n++){EntityPlayer*t=Desktop_AttackTarget(RSDK_GET_ENTITY_GEN(RESERVE_ENTITY_COUNT+n));targets&=t==p;}
  EntityHotaruHiWatt*c=CREATE_ENTITY(HotaruHiWatt,INT_TO_VOID(HHW_SINGLE_HOTARU),fixed(x),fixed(bossFloor(x)+200));c->parents[0]=root;c->bulbAlpha=256;c->state=HotaruHiWatt_StateHotaru_DimScreen;c->visible=true;c->active=ACTIVE_NORMAL;
  SceneInfo->entity=(Entity*)c;SceneInfo->entitySlot=RSDK.GetEntitySlot(c);Desktop_HotaruUpdate(c);int aimed=c->targetPos.x==p->position.x&&c->targetPos.y<p->position.y;
  // Deliberately disagreeing axis speeds reproduced the old arrival-check miss.
  c->position.x-=fixed(300);c->position.y-=fixed(233);c->velocity=(Vector2){fixed(17),fixed(23)};
  int singleCharge=0,pairDown=0,pairUp=0,aboveFloor=1,returned=0,t;
  for(t=0;t<3000;t++){
   Zone->timer++;
   for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++){EntityHotaruHiWatt*h=RSDK_GET_ENTITY(n,HotaruHiWatt);if(h->classID!=HotaruHiWatt->classID||h==root)continue;SceneInfo->entity=(Entity*)h;SceneInfo->entitySlot=n;Desktop_HotaruUpdate(h);if(h->classID!=HotaruHiWatt->classID)continue;
    if(h->type==HHW_SINGLE_HOTARU){singleCharge|=h->state==HotaruHiWatt_StateHotaru_Charging;aboveFloor&=h->position.y<=fixed(bossFloor(h->position.x>>16)-16);}
    if(h->type==HHW_PAIR_HOTARU){pairDown|=h->state==HotaruHiWatt_StateHotaruPair_AttackMovingDown;pairUp|=h->state==HotaruHiWatt_StateHotaruPair_AttackMovingUp;aboveFloor&=h->position.y<=fixed(bossFloor(h->position.x>>16)-16);}
   }
   if(root->nextState==HotaruHiWatt_StateBoss_LaserAttackDelay&&root->state==HotaruHiWatt_StateBoss_DimScreen){returned=1;break;}
  }
  char line[240];snprintf(line,sizeof(line),"HOTARU90 multiplayer=%d position=%d targetsLivingPlayer=%d singleAim=%d chargeReached=%d pairDown=%d pairUp=%d minionsAboveFloor=%d bossReturned=%d ticks=%d",multiplayer,place,targets,aimed,singleCharge,pairDown,pairUp,aboveFloor,returned,t);logLine(line);
 }
 removeBosses();removeOpponent();setBuddy(0);resetPlayer();startBoss(10,0);
 int x=worldW/2,y=worldH/2,n=y*ScreenInfo->pitch+x;ScreenInfo->frameBuffer[n]=0xF81F;compositePixels[n]=0;composite565[n]=0;
 Desktop_HotaruCircle(fixed(x+ScreenInfo->position.x),fixed(y+ScreenInfo->position.y),8,0xF0F0F0,128);uint32 color=compositePixels[n];int r=(color>>16)&255,g=(color>>8)&255,b=color&255;char line[160];snprintf(line,sizeof(line),"HOTARUCOLOR90 neutralWhite=%d premultipliedAlpha=%d rgb=%d,%d,%d",r==g&&g==b&&r>0,(color>>24)>=r,r,g,b);logLine(line);
 removeBosses();resetPlayer();SceneInfo->entity=saved;SceneInfo->entitySlot=slot;return 1;
}
