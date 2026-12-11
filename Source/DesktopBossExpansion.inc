// Native stationary boss encounters. World bounds replace stage camera locks.
static void spawnHotaruBoss(void){
 if(!bossLoad("Soundboard","SSZ1")||!bossLoad("HotaruHiWatt","SSZ1")){logLine("HOTARU native assets unavailable");removeBosses();return;}
 int x=wx((mainMonitor.left+mainMonitor.right)/2),floor=bossFloor(x);
 HotaruHiWatt->boundsL=fixed(64);HotaruHiWatt->boundsR=fixed(worldW-64);HotaruHiWatt->boundsM=fixed(x);HotaruHiWatt->boundsT=fixed(MAX(0,floor-240));HotaruHiWatt->boundsB=fixed(floor-8);HotaruHiWatt->startY=fixed(floor-128);HotaruHiWatt->spawnedLaserStrike=false;
 EntityHotaruHiWatt*h=CREATE_ENTITY(HotaruHiWatt,INT_TO_VOID(HHW_BOSS),fixed(x),HotaruHiWatt->startY);h->isPermanent=true;
 char created[160];snprintf(created,sizeof(created),"HOTARU create class=%d expected=%d health=%d mode=%d editor=%d",h->classID,HotaruHiWatt->classID,h->health,globals->gameMode,SceneInfo->inEditor);logLine(created);h->originPos=h->position;h->active=ACTIVE_NORMAL;h->visible=false;h->playingBossTrack=true;h->state=HotaruHiWatt_StateBoss_DimScreen;h->nextState=HotaruHiWatt_StateBoss_Appear;boss.root=bossSlot=RSDK.GetEntitySlot(h);bossTheme(1);logLine("HOTARU native fireflies, pairs, orbs and sweeping laser encounter spawned");
}
void Desktop_BossPalette(int begin){static void(*scope)(int);if(!scope)scope=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BossPaletteScope");if(scope)scope(begin);}
int Desktop_HotaruUpdate(EntityHotaruHiWatt*h){
 if(!ready||boss.kind!=10)return 0;
 if(additionalHeld()||DebugMode->debugActive)return 1;
 if(h->type==HHW_BOSS&&h->health<=0){
  if(h->state==HotaruHiWatt_StateBoss_Destroyed&&h->timer>=89){h->timer=0;h->state=HotaruHiWatt_StateBoss_Finished;h->visible=false;bossFinish();return 1;}
  if(h->state==HotaruHiWatt_StateBoss_Finished){if(++h->timer>=60)destroyEntity(h);return 1;}
 }
 if(h->invincibilityTimer>0)h->invincibilityTimer--;
 // Follow the player while positioning/telegraphing; attacks retain their native
 // committed aim, so moving after the charge still provides a dodge window.
 EntityPlayer*target=Desktop_AttackTarget((Entity*)h);if(!combatAlive(target))return 1;int aimX=0,aimY=0;if(h->type==HHW_SINGLE_HOTARU||h->type==HHW_PAIR_HOTARU){aimX=CLAMP(target->position.x+CLAMP(target->velocity.x*8,-fixed(48),fixed(48)),fixed(16),fixed(worldW-16));
 aimY=CLAMP(target->position.y-fixed(80),fixed(24),fixed(MAX(24,bossFloor(target->position.x>>16)-64)));}
 int oldMiddle=HotaruHiWatt->boundsM;StateMachine(previousState)=h->state;
 int minion=h->type==HHW_SINGLE_HOTARU||h->type==HHW_PAIR_HOTARU;
 if(minion){int floor=fixed(bossFloor(h->position.x>>16)-16);h->position.y=MIN(h->position.y,floor);
  if(h->type==HHW_SINGLE_HOTARU&&h->state==HotaruHiWatt_StateHotaru_MoveToTarget)h->targetPos.y=MIN(h->targetPos.y,fixed(bossFloor(h->targetPos.x>>16)-32));
 }
 if(h->type==HHW_SINGLE_HOTARU&&h->state==HotaruHiWatt_StateHotaru_Charging&&h->timer<24)h->position.x+=CLAMP(aimX-h->position.x,-fixed(6),fixed(6));
 if(h->type==HHW_PAIR_HOTARU){
  if(h->state==HotaruHiWatt_StateHotaruPair_PrepareAttack){HotaruHiWatt->boundsM=aimX;h->originPos.x+=CLAMP(aimX-h->originPos.x,-fixed(4),fixed(4));if(h->timer<96&&h->originPos.y>aimY+fixed(96))h->originPos.y-=MIN(fixed(4),h->originPos.y-aimY-fixed(96));}
  else if(h->state==HotaruHiWatt_StateHotaruPair_Charging&&h->timer<24){int shift=CLAMP(aimX-h->originPos.x,-fixed(6),fixed(6));h->originPos.x+=shift;h->position.x+=shift;}
 }
 Desktop_BossPalette(1);StateMachine_Run(h->state);Desktop_BossPalette(0);HotaruHiWatt->boundsM=oldMiddle;
 if(h->classID==HotaruHiWatt->classID&&minion){
  int floor=fixed(bossFloor(h->position.x>>16)-16);
  if(h->position.y>floor){int shift=floor-h->position.y;h->position.y=floor;
   if(h->type==HHW_PAIR_HOTARU){
    if(h->state==HotaruHiWatt_StateHotaruPair_AttackMovingDown)h->state=HotaruHiWatt_StateHotaruPair_AttackMovingUp;
    else if(h->state==HotaruHiWatt_StateHotaruPair_DimScreen||h->state==HotaruHiWatt_StateHotaruPair_PrepareAttack||h->state==HotaruHiWatt_StateHotaruPair_Charging)h->originPos.y+=shift;
   }
  }
 }
 if(h->classID==HotaruHiWatt->classID&&h->type==HHW_SINGLE_HOTARU&&previousState==HotaruHiWatt_StateHotaru_DimScreen&&h->state==HotaruHiWatt_StateHotaru_MoveToTarget){h->targetPos=(Vector2){aimX,aimY};h->velocity.x=(aimX-h->position.x)/48;h->velocity.y=(aimY-h->position.y)/48;}

 if(h->classID==HotaruHiWatt->classID&&RSDK.GetEntitySlot(h)==boss.root&&h->health<=0){for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++){EntityHotaruHiWatt*c=RSDK_GET_ENTITY(n,HotaruHiWatt);if(c->classID==HotaruHiWatt->classID&&c!=h&&chaosSame((Entity*)c))destroyEntity(c);}}
 return 1;
}
static int weatherMonitorRects[16][4],weatherMonitorCount;
static BOOL CALLBACK weatherMonitor(HMONITOR monitor,HDC dc,LPRECT rect,LPARAM data){if(weatherMonitorCount<16){int*r=weatherMonitorRects[weatherMonitorCount++];r[0]=wx(rect->left);r[1]=wy(rect->top);r[2]=wx(rect->right);r[3]=wy(rect->bottom);}return TRUE;}
static void weatherCeiling(void){
 int nativeSlots[2],nativeCount=0;for(int n=boss.base;n<boss.base+6;n++){EntitySpikes*s=RSDK_GET_ENTITY(n,Spikes);if(s->classID==Spikes->classID){nativeSlots[nativeCount++]=n;s->active=ACTIVE_NEVER;s->visible=false;s->interaction=false;}}
 weatherMonitorCount=weatherCeilingCount=0;EnumDisplayMonitors(NULL,NULL,weatherMonitor,0);if(!weatherMonitorCount){weatherMonitorCount=1;weatherMonitorRects[0][0]=weatherMonitorRects[0][1]=0;weatherMonitorRects[0][2]=worldW;}
 Entity*save=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
 for(int m=0;m<weatherMonitorCount;m++){int*r=weatherMonitorRects[m];for(int left=r[0];left<r[2]&&weatherCeilingCount<64;){int width=MIN(4080,r[2]-left),count=(width+15)/16;EntitySpikes*sp;
   if(weatherCeilingCount<nativeCount)sp=RSDK_GET_ENTITY(nativeSlots[weatherCeilingCount],Spikes);else sp=CREATE_ENTITY(Spikes,INT_TO_VOID(SPIKES_DOWN),0,0);
   sp->count=count;sp->moving=false;sp->planeFilter=0;sp->position=(Vector2){fixed(left+count*8),fixed(r[1]+16)};SceneInfo->entity=(Entity*)sp;SceneInfo->entitySlot=RSDK.GetEntitySlot(sp);Spikes_Create(INT_TO_VOID(SPIKES_DOWN));sp->isPermanent=true;sp->active=ACTIVE_NORMAL;sp->visible=sp->interaction=true;weatherCeilingSlots[weatherCeilingCount++]=RSDK.GetEntitySlot(sp);left+=width;
 }}
 SceneInfo->entity=save;SceneInfo->entitySlot=savedSlot;char note[100];snprintf(note,sizeof(note),"WEATHER ceiling monitors=%d sections=%d spans full monitor tops",weatherMonitorCount,weatherCeilingCount);logLine(note);
}
static void spawnWeatherBoss(void){
 int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BossLayout");int rows[512*12],count=layout?layout("SPZ2","1",rows,512):0,*authored=NULL;
 for(int n=0;n<count;n++)if(rows[n*12]==1&&rows[n*12+4]==0)authored=rows+n*12;
 if(!authored||!bossLoad("WeatherMobile","SPZ2")||!bossLoad("WeatherTV","SPZ2")||!bossLoad("TVPole","SPZ2")){logLine("WEATHER native arena assets unavailable");removeBosses();return;}
 int sourceBoss[12];memcpy(sourceBoss,authored,sizeof(sourceBoss));authored=sourceBoss;
 for(int n=0;n<count;n++)for(int j=n+1;j<count;j++)if(rows[j*12+1]<rows[n*12+1])for(int k=0;k<12;k++){int v=rows[n*12+k];rows[n*12+k]=rows[j*12+k];rows[j*12+k]=v;}
 int s=bossBlock(6);if(s<0){removeBosses();return;}boss.base=s;
 int center=wx((mainMonitor.left+mainMonitor.right)/2),floor=bossFloor(center),dx=fixed(center)-authored[2],dy=fixed(floor)-authored[3],slot=s;
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;EntityWeatherMobile*root=NULL;EntityWeatherTV*tv=NULL;
 // Recreate exactly the six authored arena objects around the native boss.
 for(int n=0;n<count;n++){
  int*r=rows+n*12,kind=r[0],x=r[2]+dx,y=r[3]+dy;
  if(abs((r[2]-authored[2])>>16)>300||abs((r[3]-authored[3])>>16)>400)continue;
  if(kind<1||kind>4||slot>=s+6)continue;
  int classID=kind==1?WeatherMobile->classID:kind==2?WeatherTV->classID:kind==3?TVPole->classID:Spikes->classID;
  RSDK.ResetEntitySlot(slot,classID,NULL);Entity*e=RSDK_GET_ENTITY_GEN(slot);e->position=(Vector2){x,y};SceneInfo->entity=e;SceneInfo->entitySlot=slot;
  if(kind==1){WeatherMobile_Create(INT_TO_VOID(r[4]));root=(EntityWeatherMobile*)e;boss.root=bossSlot=slot;}
  if(kind==2){WeatherTV_Create(NULL);tv=(EntityWeatherTV*)e;}
  if(kind==3){((EntityTVPole*)e)->length=r[6];TVPole_Create(NULL);}
  if(kind==4){EntitySpikes*sp=(EntitySpikes*)e;sp->count=r[5];sp->type=r[4];sp->moving=r[8];sp->stagger=r[9];sp->timer=r[10];sp->planeFilter=r[11];Spikes_Create(INT_TO_VOID(r[4]));}
  e->active=ACTIVE_NORMAL;e->isPermanent=true;slot++;
 }
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;
 if(slot!=s+6||!root||!tv){logLine("WEATHER incomplete native set-piece layout");removeBosses();return;}
 weatherCeiling();
 WeatherMobile->boundsL=fixed(center-148);WeatherMobile->boundsR=fixed(center+148);WeatherMobile->boundsM=fixed(center);WeatherMobile->boundsT=fixed(floor-192);WeatherMobile->boundsB=fixed(floor-96);WeatherMobile->currentAttack=0;
 WeatherTV->attackList=0;WeatherTV->useHighLayer=false;
 root->position=(Vector2){fixed(center+128),fixed(floor-224)};root->state=WeatherMobile_State_EnterEggman;root->visible=true;root->weatherTV=tv;tv->eggman=root;tv->state=WeatherTV_State_TurnOn;tv->stateDraw=WeatherTV_Draw_TurningOn;
 bossTheme(5);logLine("WEATHER native TV, two grab bars, ceiling spikes and eight-hit weather encounter spawned");
}
int Desktop_WeatherDefeated(EntityWeatherMobile*h){if(!ready||boss.kind!=11)return 0;if(RSDK.GetEntitySlot(h)==boss.root)bossFinish();return 1;}
int Desktop_WeatherUpdate(EntityWeatherMobile*h){
 if(!ready||boss.kind!=11)return 0;if(additionalHeld()||DebugMode->debugActive)return 1;
 if(h->type==WEATHERMOBILE_EGGMAN&&h->state==WeatherMobile_State_Flee&&!RSDK.CheckOnScreen(h,NULL)){bossFinish();destroyEntity(h);return 1;}
 StateMachine_Run(h->state);return 1;
}

int Desktop_WeatherHeld(void){return ready&&boss.kind==11&&(additionalHeld()||DebugMode->debugActive);}

int Desktop_WeatherDraw(EntityWeatherMobile*h){
 if(!ready||boss.kind!=11||h->type!=WEATHERMOBILE_LIGHTS)return 0;
 int(*palette)(int,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_WeatherPaletteScope");if(!palette||!palette(1,frames))return 0;
 void(*rect)(int32,int32,int32,int32,uint32,int32,int32,bool32)=RSDK.DrawRect;RSDK.DrawRect=weatherDrawRect;weatherPaletteDrawing=1;
 StateMachine_Run(h->stateDraw);weatherPaletteDrawing=0;RSDK.DrawRect=rect;palette(0,frames);return 1;
}

#include "DesktopGunner.inc"
