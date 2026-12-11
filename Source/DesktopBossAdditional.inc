// Native act bosses, with desktop bounds and encounter completion replacing
// camera locks, stage terrain destruction and end-of-act cutscenes.
static int metalWrapX(int);
static int additionalBossEntity(Entity*e){if(!e)return 0;if(chaosOwnerOf(e))return 1;int fxSlot=RSDK.GetEntitySlot(e);if(boss.kind==7&&fxSlot>=0&&fxSlot<ENTITY_COUNT&&e->classID&&riderFx[fxSlot]==e->classID)return 1;if(erzEntity(e)||meterBossEntity(e)||amoebaBossEntity(e)||shiverEntity(e)||gigaEntity(e)||squeezeEntity(e)||spiderEntity(e)||pistonEntity(e)||puyoEntity(e)||diveEntity(e)||uberEntity(e)||dbEntity(e)||kingEntity(e)||crimsonEntity(e)||drillerEntity(e)||megaEntity(e)||laundroEntity(e)||phantomEntity(e))return 1;
 if(boss.kind==12&&HeavyGunner&&e->classID==HeavyGunner->classID)return 1;
 return (boss.kind==11&&((WeatherMobile&&e->classID==WeatherMobile->classID)||(WeatherTV&&e->classID==WeatherTV->classID)||(TVPole&&e->classID==TVPole->classID)||(Spikes&&e->classID==Spikes->classID&&(RSDK.GetEntitySlot(e)>=boss.base&&RSDK.GetEntitySlot(e)<boss.base+6||weatherCeilingOwn(e)))))||(boss.kind==10&&HotaruHiWatt&&e->classID==HotaruHiWatt->classID)||(HeavyMystic&&e->classID==HeavyMystic->classID)||(HeavyRider&&e->classID==HeavyRider->classID)||(Gachapandora&&e->classID==Gachapandora->classID)||(DERobot&&e->classID==DERobot->classID)||(boss.kind==7&&Flamethrower&&e->classID==Flamethrower->classID)||(boss.kind==9&&Eggman&&e->classID==Eggman->classID&&RSDK.GetEntitySlot(e)==boss.base+5);
}
static int riderOutro;
void Desktop_AdditionalBossDefeated(int kind){if(boss.kind==7&&kind==7){riderOutro=1;return;}if(boss.kind==kind&&RSDK.GetEntitySlot(SceneInfo->entity)==boss.root)bossFinish();}
static int additionalHeld(void){return dragItemSlot>=0&&chaosSame(RSDK_GET_ENTITY_GEN(dragItemSlot))&&additionalBossEntity(RSDK_GET_ENTITY_GEN(dragItemSlot));}
static int riderArenaRects[8][4],riderArenaCount;
static BOOL CALLBACK riderMonitor(HMONITOR monitor,HDC dc,LPRECT rect,LPARAM data){if(riderArenaCount<8){int*n=riderArenaRects[riderArenaCount++];n[0]=wx(rect->left);n[1]=wx(rect->right);n[2]=wy(rect->bottom);n[3]=0;}return TRUE;}
static void riderArenaStart(void){HMODULE m=GetModuleHandle(NULL);riderArenaCreate=(void*)GetProcAddress(m,"Desktop_RiderArenaCreate");riderArenaFloor=(void*)GetProcAddress(m,"Desktop_RiderArenaFloor");riderArenaRender=(void*)GetProcAddress(m,"Desktop_RiderArenaRender");riderArenaCount=0;EnumDisplayMonitors(NULL,NULL,riderMonitor,0);if(!riderArenaCount){riderArenaCount=1;riderArenaRects[0][0]=0;riderArenaRects[0][1]=worldW;riderArenaRects[0][2]=worldH;}int count=riderArenaCreate?riderArenaCreate(&riderArenaRects[0][0],riderArenaCount):0;char line[100];snprintf(line,sizeof(line),"RIDER ARENA monitors=%d ramps=%d",riderArenaCount,count);logLine(line);}
static void spawnAdditionalBoss(int kind){
 int x=kind==7?96:kind==9?128:wx((mainMonitor.left+mainMonitor.right)/2),floor=bossFloor(x);
 if(kind==6){
  if(!bossLoad("HeavyMystic","MSZ2")){removeBosses();return;}
  HeavyMystic->curtainLinePos=0;HeavyMystic->boundsL=0;HeavyMystic->boundsR=fixed(worldW);HeavyMystic->boundsB=fixed(floor);
  EntityHeavyMystic*box=CREATE_ENTITY(HeavyMystic,INT_TO_VOID(MYSTIC_BOX),fixed(x),fixed(floor-144));box->active=ACTIVE_NORMAL;box->state=HeavyMystic_StateBox_Idle;box->stateDraw=HeavyMystic_Draw_BoxOpened;box->timer=2;
  EntityHeavyMystic*h=CREATE_ENTITY(HeavyMystic,INT_TO_VOID(MYSTIC_BOSS),box->position.x,box->position.y);h->targetPos=h->position;h->active=ACTIVE_NORMAL;h->visible=true;h->rogueID=0;h->angle=0;h->state=HeavyMystic_StateBoss_EnterMystic;boss.root=bossSlot=RSDK.GetEntitySlot(h);bossTheme(3);logLine("MAGICIAN native magic box and Fang/Bean/Bark transformations spawned");
 }else if(kind==7){
  if(!bossLoad("HeavyRider","LRZ3")||!bossLoad("Flamethrower","LRZ3")){removeBosses();return;}int s=bossBlock(3);if(s<0){removeBosses();return;}boss.base=s;riderOutro=0;memset(riderFx,0,sizeof(riderFx));boss.entryTicks=0;riderOldFlameFrames=Flamethrower->aniFrames;riderOldMouth=Flamethrower->hitboxMouthH.left;riderFlameSaved=1;Flamethrower->aniFrames=RSDK.LoadSpriteAnimation("LRZ3/Flamethrower.bin",SCOPE_STAGE);Flamethrower->hitboxMouthH.left=0;riderArenaStart();int rampAngle=0;if(riderArenaFloor)riderArenaFloor(x,&floor,&rampAngle);
  RSDK.ResetEntitySlot(s,HeavyRider->classID,NULL);EntityHeavyRider*h=RSDK_GET_ENTITY(s,HeavyRider);h->position=(Vector2){fixed(x),fixed(floor-48)};h->active=ACTIVE_NORMAL;h->visible=true;h->state=HeavyRider_State_Moving;h->collisionLayers=0;h->onGround=true;h->groundVel=fixed(4);HeavyRider->startY=h->position.y;HeavyRider->health=8;HeavyRider->invincibilityTimer=0;memset(HeavyRider->playerTimers,0,sizeof(HeavyRider->playerTimers));
  for(int n=1;n<=2;n++){RSDK.ResetEntitySlot(s+n,Flamethrower->classID,NULL);EntityFlamethrower*f=RSDK_GET_ENTITY(s+n,Flamethrower);f->active=ACTIVE_NORMAL;f->interval=65535;f->duration=120;f->maxDist=122;f->spread=42;f->orientation=FLAMETHROWER_ORIENTATION_UP;f->position=(Vector2){fixed((riderArenaRects[0][0]+riderArenaRects[0][1])/2+(n==1?-48:48)),fixed(riderArenaRects[0][2])};f->origin=f->position;Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)f;SceneInfo->entitySlot=s+n;Flamethrower_SetupOrientation(FLAMETHROWER_ORIENTATION_UP);f->state=Flamethrower_State_AwaitInterval;f->timer=0;SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;}
  for(int screen=0;screen<riderArenaCount;screen++)for(int n=0;n<2;n++){int*rect=riderArenaRects[screen];EntityHeavyRider*t=CREATE_ENTITY(HeavyRider,INT_TO_VOID(n?HEAVYRIDER_FORCECHARGE_RIGHT:HEAVYRIDER_FORCECHARGE_LEFT),fixed(n?rect[1]-72:rect[0]+76),fixed(rect[2]));int triggerFloor=rect[2],triggerAngle=0;if(riderArenaFloor)riderArenaFloor(t->position.x>>16,&triggerFloor,&triggerAngle);t->position.y=fixed(triggerFloor);t->active=ACTIVE_NORMAL;t->visible=false;t->state=StateMachine_None;}
  boss.root=bossSlot=s;bossTheme(3);logLine("RIDER native motorcycle, spike ball, jumping and charge attacks spawned");
 }else if(kind==8){
  if(!bossLoad("Gachapandora","MMZ2")){removeBosses();return;}
  Gachapandora->lastCapsuleType=-1;memset(Gachapandora->capsuleCount,0,sizeof(Gachapandora->capsuleCount));Gachapandora->destroyedToys=Gachapandora->activeToys=0;
  EntityGachapandora*h=CREATE_ENTITY(Gachapandora,NULL,fixed(x),fixed(floor-92));h->health=9;h->active=ACTIVE_NORMAL;h->visible=true;h->originPos=h->position;h->startY=h->position.y;h->velocity.x=0x8000;h->state=Gachapandora_StateBoss_FloatAround;boss.root=bossSlot=RSDK.GetEntitySlot(h);bossTheme(5);logLine("GACHAPANDORA native handle, eight capsules and toy enemies spawned");
 }else if(kind==9){
  if(!bossLoad("DERobot","GHZ")||!bossLoad("Eggman","GHZ")){removeBosses();return;}int s=bossBlock(14);if(s<0){removeBosses();return;}boss.base=s;boss.root=bossSlot=s+7;
  const int ids[]={DEROBOT_LEG,DEROBOT_LEG,DEROBOT_LEG,DEROBOT_ARM,DEROBOT_ARM,-1,DEROBOT_HEAD,DEROBOT_BODY,DEROBOT_LEG,DEROBOT_LEG,DEROBOT_LEG,DEROBOT_ARM,DEROBOT_ARM,DEROBOT_ARM};
  // Frame assignments serialized in Mania GHZ Scene2, slots 682..695.
  const int frames[]={0,2,3,1,2,0,0,0,0,2,3,0,1,2};
  for(int n=0;n<14;n++){int id=ids[n];if(id<0)continue;RSDK.ResetEntitySlot(s+n,DERobot->classID,INT_TO_VOID(id));EntityDERobot*d=RSDK_GET_ENTITY(s+n,DERobot);d->frameID=frames[n];d->position=(Vector2){fixed(x),fixed(floor-99)};Entity*save=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)d;SceneInfo->entitySlot=s+n;DERobot_Create(INT_TO_VOID(id));SceneInfo->entity=save;SceneInfo->entitySlot=slot;d->active=ACTIVE_NORMAL;d->visible=true;d->drawGroup=Zone->objectDrawGroup[n<7?0:1];}
  EntityDERobot*h=RSDK_GET_ENTITY(s+7,DERobot);RSDK.ResetEntitySlot(s+5,Eggman->classID,h);h->eggman=RSDK_GET_ENTITY(s+5,Eggman);h->eggman->state=Eggman_State_ProcessAnimation;h->eggman->offset=(Vector2){-fixed(4),-fixed(32)};h->head->parent=(Entity*)h;h->shoulderFront->parent=(Entity*)h;h->head->rotation=0;h->state=DERobot_State_Walk;h->kneeAngleVel=8;h->angleVelStart=0x10000;h->angleMaxInc=-0x1000;h->movingSide=0;h->offset=player()->position;h->legs[0]->angleVel=h->legs[3]->angleVel=0x10000;
  Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)h;DERobot_HandleLegMovement(0);DERobot_HandleLegMovement(3);DERobot_HandleArmMovement(0);DERobot_HandleArmMovement(2);SceneInfo->entity=save;bossTheme(4);logLine("DEATH EGG ROBOT native articulated walker, arm and bomb attacks spawned; screen wrapping enabled");
 }
}
int Desktop_MysticUpdate(EntityHeavyMystic*h){if(!ready||boss.kind!=6)return 0;if(additionalHeld()||DebugMode->debugActive)return 1;
 if(h->invincibilityTimer>0)h->invincibilityTimer--;if(h->particleFXTimer){h->particleFXTimer--;HeavyMystic_HandleParticleFX();}
 if(h->type==MYSTIC_BOSS&&h->state==HeavyMystic_StateBoss_Finish){RSDK.ProcessAnimation(&h->animator);HeavyMystic_HandleParticleFX();h->position.y+=h->velocity.y;h->velocity.y-=0x3800;if(h->position.y<fixed(-128)){destroyEntity(h);}return 1;}
 StateMachine_Run(h->state);return 1;
}
static int riderScreen(int x){int screen=0;for(int n=0;n<riderArenaCount;n++)if(x>=riderArenaRects[n][0]&&x<riderArenaRects[n][1])screen=n;return screen;}
void Desktop_RiderMove(EntityHeavyRider*h){
    int floor=worldH,angle=0,oldFloor=worldH,oldAngle=0;
    int previousBottom=h->position.y+fixed(48),wasGround=h->onGround;
    int*rect=riderArenaRects[riderScreen(h->position.x>>16)];
    if(riderArenaFloor)riderArenaFloor(h->position.x>>16,&oldFloor,&oldAngle);
    h->velocity.x=h->groundVel;h->position.x+=h->velocity.x;
    if(riderArenaFloor)riderArenaFloor(h->position.x>>16,&floor,&angle);
    // A rider below the ramp stays on the desktop floor. Only crossing a
    // surface from above can land on it; a missed jump must not teleport up.
    int attached=wasGround&&abs(previousBottom-fixed(oldFloor))<=fixed(2);
    if(attached&&floor-oldFloor>20){
        h->onGround=false;h->velocity.y=-MAX(fixed(6),abs(h->groundVel)*3/4);
        RSDK.SetSpriteAnimation(HeavyRider->aniFrames,11,&h->mainAnimator,true,0);
        RSDK.SetSpriteAnimation(HeavyRider->aniFrames,11,&h->wheelieAnimator,true,0);
        HeavyRider->wheelExtendState=HEAVYRIDER_WHEEL_EXTENDING;HeavyRider->wheelLength=0;
        // Keep the native attack choice. Adapt a charged stunt's flight arc
        // to the larger desktop gap without triggering a stunt on every jump.
        if(h->state==HeavyRider_State_ChargeDash){
            int target=h->groundVel>0?rect[1]-232:rect[0]+232;
            int ticks=MAX(1,abs(fixed(target)-h->position.x)/MAX(1,abs(h->groundVel)));
            h->velocity.y=-MAX(abs(h->velocity.y),0x3800*ticks/2+fixed(1));
            h->timer=MAX(h->timer,ticks+8);
        }
    }
    else if(attached&&oldFloor-floor<=12){h->position.y=fixed(floor-48);h->velocity.y=0;h->onGround=true;return;}
    else h->onGround=false;
    h->position.y+=h->velocity.y;
    int bottom=h->position.y+fixed(48);
    if(previousBottom>fixed(floor+2))floor=rect[2];
    if(h->velocity.y>=0&&previousBottom<=fixed(floor+2)&&bottom>=fixed(floor)){
        h->position.y=fixed(floor-48);h->velocity.y=0;h->onGround=true;
        for(int n=1;n<=2;n++){EntityFlamethrower*f=RSDK_GET_ENTITY(boss.base+n,Flamethrower);f->interval=65535;}
    }
}

int Desktop_RiderUpdate(EntityHeavyRider*h){if(!ready||boss.kind!=7)return 0;if(additionalHeld()||DebugMode->debugActive)return 1;bossWindowCreating++;
 if(h->type==HEAVYRIDER_RIDER){int screen=0;for(int n=0;n<riderArenaCount;n++)if((h->position.x>>16)>=riderArenaRects[n][0]&&(h->position.x>>16)<riderArenaRects[n][1])screen=n;int*rect=riderArenaRects[screen];for(int n=1;n<=2;n++){EntityFlamethrower*f=RSDK_GET_ENTITY(boss.base+n,Flamethrower);if(f->state!=Flamethrower_State_EmittingFlames){f->position=(Vector2){fixed((rect[0]+rect[1])/2+(n==1?-48:48)),fixed(rect[2])};f->origin=f->position;}}

  if(h->state==HeavyRider_State_Finish){if(++h->timer<45)HeavyRider_Explode();RSDK.ProcessAnimation(&h->mainAnimator);RSDK.ProcessAnimation(&h->thrustAnimator);h->position.x+=h->velocity.x;h->position.y+=h->velocity.y;h->velocity.y+=0x3800;if(h->velocity.y>0)h->drawGroup=Zone->objectDrawGroup[1];if(h->position.y>fixed(worldH+128)||h->position.x<fixed(-160)||h->position.x>fixed(worldW+160)){destroyEntity(h);}bossWindowCreating--;return 1;}
 }
 int l=Zone->cameraBoundsL[0],r=Zone->cameraBoundsR[0];Zone->cameraBoundsL[0]=0;Zone->cameraBoundsR[0]=worldW;int steps=h->type==HEAVYRIDER_RIDER&&HeavyRider->health>0?(bossRush==2?1+(frames&1):1):1;while(steps--&&h->classID==HeavyRider->classID){
  int stunt=h->type==HEAVYRIDER_RIDER&&h->state==HeavyRider_State_ChargeDash;
  StateMachine_Run(h->state);
  if(stunt&&h->state==HeavyRider_State_Moving){
   HeavyRider_DecideNextAttack();
   HeavyRider->spawnFireballs=false;h->groundVel=h->direction?-fixed(4):fixed(4);
   RSDK.SetSpriteAnimation(-1,0,&h->fireballAnimator,true,0);
   RSDK.SetSpriteAnimation(-1,0,&h->thrustAnimator,true,0);
  }
 }Zone->cameraBoundsL[0]=l;Zone->cameraBoundsR[0]=r;bossWindowCreating--;return 1;
}
int Desktop_GachaUpdate(EntityGachapandora*h){if(!ready||boss.kind!=8)return 0;if(additionalHeld()||DebugMode->debugActive)return 1;
 if(RSDK.GetEntitySlot(h)==boss.root&&h->state==StateMachine_None){h->visible=false;return 1;}
 StateMachine_Run(h->state);return 1;
}
static void shiftAdditionalBoss(int dx,int dy){if(boss.kind==14)meterShiftAnchors(dx,dy);for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!additionalBossEntity(e)||!chaosSame(e))continue;if(boss.kind==9&&(s<boss.base||s>=boss.base+14))continue;if(boss.kind==7&&Flamethrower&&e->classID==Flamethrower->classID)continue;if(boss.kind==7&&HeavyRider&&e->classID==HeavyRider->classID&&(((EntityHeavyRider*)e)->type==HEAVYRIDER_FORCECHARGE_LEFT||((EntityHeavyRider*)e)->type==HEAVYRIDER_FORCECHARGE_RIGHT))continue;if(boss.kind==11&&Spikes&&e->classID==Spikes->classID)continue;e->position.x+=dx;e->position.y+=dy;
 if(boss.kind==14){
  if(MeterDroid&&e->classID==MeterDroid->classID){EntityMeterDroid*h=(EntityMeterDroid*)e;Vector2*v[]={&h->origin,&h->targetPos,&h->wrenchPos};for(int n=0;n<3;n++){v[n]->x+=dx;v[n]->y+=dy;}MeterDroid->boundsL+=dx;MeterDroid->boundsR+=dx;MeterDroid->boundsM+=dx;MeterDroid->boundsT+=dy;MeterDroid->boundsB+=dy;}
  if(GasPlatform&&e->classID==GasPlatform->classID){EntityGasPlatform*g=(EntityGasPlatform*)e;g->centerPos.x+=dx;g->centerPos.y+=dy;g->drawPos.x+=dx;g->drawPos.y+=dy;}
 }
 if(boss.kind==11){
  if(WeatherMobile&&e->classID==WeatherMobile->classID){EntityWeatherMobile*h=(EntityWeatherMobile*)e;h->origin.x+=dx;h->origin.y+=dy;}
  if(WeatherTV&&e->classID==WeatherTV->classID){EntityWeatherTV*t=(EntityWeatherTV*)e;Vector2*vectors[]={&t->logoPos,&t->weatherIconPos,&t->cluckoidPos,&t->micPos,&t->rainPos};for(int n=0;n<5;n++){vectors[n]->x+=dx;vectors[n]->y+=dy;}}
  if(TVPole&&e->classID==TVPole->classID){EntityTVPole*pole=(EntityTVPole*)e;for(int n=0;n<DESKTOP_PARTY_COUNT;n++)if(pole->activePlayers&(1<<n)){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);p->position.x+=dx;p->position.y+=dy;}}
 }
 if(boss.kind==10&&HotaruHiWatt&&e->classID==HotaruHiWatt->classID){EntityHotaruHiWatt*h=(EntityHotaruHiWatt*)e;h->originPos.x+=dx;h->originPos.y+=dy;h->targetPos.x+=dx;h->targetPos.y+=dy;h->laserImpactPos.x+=dx;h->laserImpactPos.y+=dy;}
 if(HeavyMystic&&e->classID==HeavyMystic->classID){EntityHeavyMystic*h=(EntityHeavyMystic*)e;h->targetPos.x+=dx;h->targetPos.y+=dy;}
 if(Gachapandora&&e->classID==Gachapandora->classID){EntityGachapandora*h=(EntityGachapandora*)e;h->originPos.x+=dx;h->originPos.y+=dy;h->startY+=dy;}
 }if(boss.kind==11){WeatherMobile->boundsL+=dx;WeatherMobile->boundsR+=dx;WeatherMobile->boundsM+=dx;WeatherMobile->boundsT+=dy;WeatherMobile->boundsB+=dy;}if(boss.kind==10){HotaruHiWatt->boundsL+=dx;HotaruHiWatt->boundsR+=dx;HotaruHiWatt->boundsM+=dx;HotaruHiWatt->boundsT+=dy;HotaruHiWatt->boundsB+=dy;HotaruHiWatt->startY+=dy;}if(boss.kind==7)HeavyRider->startY+=dy;}
int Desktop_DERUpdate(EntityDERobot*h){if(!ready||boss.kind!=9)return 0;if(additionalHeld()||DebugMode->debugActive)return 1;
 if(RSDK.GetEntitySlot(h)==boss.root&&h->health<=0&&h->state==DERobot_State_Finish){
  h->velocity.y+=0x2000;h->position.y+=h->velocity.y;if(++h->timer==96)RSDK.PlaySfx(DERobot->sfxDrop,false,255);
  if(!(Zone->timer&7))CREATE_ENTITY(Explosion,INT_TO_VOID(EXPLOSION_BOSSPUFF),h->position.x+fixed(RSDK.Rand(-48,48)),h->position.y+fixed(RSDK.Rand(-48,48)));
  if(h->timer>=180){destroyEntity(h->eggman);destroyEntity(h);}return 1;
 }
 EntityDERobot*root=RSDK_GET_ENTITY(boss.root,DERobot);int steps=root->classID==DERobot->classID&&root->health>0?(bossRush==2?2:1+(frames&1)):1;
 while(steps--&&h->classID==DERobot->classID)StateMachine_Run(h->state);
 if(RSDK.GetEntitySlot(h)==boss.root&&h->health>0){int wrapped=metalWrapX(h->position.x);if(wrapped!=h->position.x){shiftAdditionalBoss(wrapped-h->position.x,0);h->offset=player()->position;logLine("DEATH EGG ROBOT wrapped with all body parts");}}return 1;
}
static int additionalBossMove(Entity*e,int x,int y){if(erzMoveHeld(e,x,y))return 1;if(boss.kind<6||!additionalBossEntity(e))return 0;int nx=fixed(CLAMP(x+itemDragDX,0,worldW-1)),ny=fixed(CLAMP(y+itemDragDY,0,worldH-1));int dx=nx-e->position.x,dy=ny-e->position.y;if(boss.kind==15){amoebaShift(dx,dy);return 1;}if(boss.kind==16){shiverShift(dx,dy);return 1;}if(boss.kind==12){dx=fixed((nx>>16)-(e->position.x>>16));dy=fixed((ny>>16)-(e->position.y>>16));}shiftAdditionalBoss(dx,dy);if(boss.kind==12&&gunnerTerrain&&gunnerSceneUsers==1){int data[8]={dx>>16,dy>>16};gunnerCenter+=dx>>16;gunnerStarterX+=dx>>16;gunnerFloorY+=dy>>16;gunnerTerrain(3,data);gunnerOffsetY=data[5];}return 1;}

// A rush delay is a minimum: a living exit animation keeps its encounter alive.
static EntityGachapandora*gachaEscapeEntity(void){if(!Gachapandora)return NULL;for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){EntityGachapandora*e=RSDK_GET_ENTITY(s,Gachapandora);if(e->classID==Gachapandora->classID&&e->type==GACHAPANDORA_EGGMAN&&chaosSame((Entity*)e))return e;}return NULL;}
static int bossExitPlaying(void){
 if(boss.kind>=16&&boss.finish)return 0;
 if(boss.kind==8){EntityGachapandora*h=RSDK_GET_ENTITY(boss.root,Gachapandora);if(h->classID==Gachapandora->classID&&h->state!=StateMachine_None)return 1;
  EntityGachapandora*e=gachaEscapeEntity();return e&&(e->state==Gachapandora_StateEggman_Falling||e->state==Gachapandora_StateEggman_Escape||e->state==Gachapandora_StateEggman_RunAway);
 }
 if(boss.kind==5)return hostileCPU&&opponent.dying;
 if(boss.kind==1)return 0;
 Entity*e=RSDK_GET_ENTITY_GEN(boss.root);return e&&e->classID&&bossEntity(e);
}

static void riderTick(void){if(boss.kind!=7)return;boss.entryTicks=MIN(24,boss.entryTicks+1);if(!riderOutro||boss.finish)return;int exiting=0;for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){EntityHeavyRider*h=RSDK_GET_ENTITY(s,HeavyRider);if(h->classID==HeavyRider->classID&&(h->type==HEAVYRIDER_RIDER||h->type==HEAVYRIDER_JIMMY))exiting=1;}if(!exiting)bossFinish();}
