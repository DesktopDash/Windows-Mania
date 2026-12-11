static int amoebaPoolSlot=-1,amoebaPoolCount,amoebaCenter;
static int amoebaJumpSeen[DESKTOP_ACTOR_COUNT],amoebaGround,amoebaEntryAge,amoebaLiftTarget;
static Vector2 amoebaEntry[DESKTOP_ACTOR_COUNT],amoebaEntryTarget[DESKTOP_ACTOR_COUNT];static int amoebaEntryCrew[DESKTOP_ACTOR_COUNT];
static void amoebaActivate(void);
static double amoebaTravelScale;
static int amoebaBossEntity(Entity*e){
 if(!e||boss.kind!=15||!chaosSame(e))return 0;
 if(AmoebaDroid&&e->classID==AmoebaDroid->classID)return 1;
 int slot=RSDK.GetEntitySlot(e);
 if(slot>=amoebaPoolSlot&&slot<amoebaPoolSlot+amoebaPoolCount&&ChemicalPool&&e->classID==ChemicalPool->classID)return 1;
 if(ChemBubble&&e->classID==ChemBubble->classID){EntityChemicalPool*p=((EntityChemBubble*)e)->parent;return p&&RSDK.GetEntitySlot(p)>=amoebaPoolSlot&&RSDK.GetEntitySlot(p)<amoebaPoolSlot+amoebaPoolCount;}
 return 0;
}
static void amoebaClear(void){for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(amoebaEntryCrew[s]&&RSDK_GET_ENTITY(s,Player)->classID==Player->classID){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);p->inkEffect=INK_NONE;p->alpha=255;p->interaction=true;if(p->state==Player_State_Static)p->state=Player_State_Air;}memset(amoebaEntryCrew,0,sizeof(amoebaEntryCrew));if(bossArena)bossArena(0,NULL);}
static void amoebaShift(int dx,int dy){
 dx=fixed(CLAMP(amoebaCenter+(dx>>16),272,MAX(272,worldW-272))-amoebaCenter);amoebaCenter+=dx>>16;
 int data[2]={dx>>16,dy>>16};if(bossArena)bossArena(2,data);
 arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;amoebaGround+=dy>>16;
 AmoebaDroid->boundsL+=dx;AmoebaDroid->boundsR+=dx;AmoebaDroid->boundsM+=dx;AmoebaDroid->boundsT+=dy;AmoebaDroid->boundsB+=dy;
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!amoebaBossEntity(e))continue;e->position.x+=dx;e->position.y+=dy;
  if(e->classID==AmoebaDroid->classID){EntityAmoebaDroid*h=(EntityAmoebaDroid*)e;h->offsetPos.x+=dx;h->offsetPos.y+=dy;}
  else if(e->classID==ChemicalPool->classID){EntityChemicalPool*p=(EntityChemicalPool*)e;p->offsetY+=dy;p->leftEdge=(p->position.x-p->updateRange.x)>>20;p->rightEdge=(p->position.x+p->updateRange.x)>>20;for(int n=0;n<66;n++)p->vertices[n].y+=dy;}
  else if(ChemBubble&&e->classID==ChemBubble->classID){EntityChemBubble*b=(EntityChemBubble*)e;b->startPos.x+=dx;b->startPos.y+=dy;}
 }
}
static void spawnAmoebaBoss(void){
 HMODULE module=GetModuleHandle(NULL);bossArena=(void*)GetProcAddress(module,"Desktop_BossArena");bossArenaRender=(void*)GetProcAddress(module,"Desktop_BossArenaRender");
 if(!bossArena||!bossLoad("AmoebaDroid","CPZ")||!bossLoad("ChemicalPool","CPZ")||!bossLoad("ChemBubble","CPZ")||!bossLoad("Water","CPZ")){logLine("AMOEBA native arena/assets unavailable");removeBosses();return;}
 int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(module,"Desktop_BossLayout");int rows[2048*12],count=layout?layout("CPZ","1",rows,2048):0;
 int*root=NULL,*pool=NULL;for(int n=0;n<count;n++)if(rows[n*12]==10)root=rows+n*12;
 if(root)for(int n=0;n<count;n++){int*r=rows+n*12;if(r[0]==11&&abs(r[2]-root[2])<fixed(512)&&(!pool||abs(r[3]-root[3])<abs(pool[3]-root[3])))pool=r;}
 if(!root||!pool){logLine("AMOEBA authored boss/pool not found");removeBosses();return;}
 int x=wx((mainMonitor.left+mainMonitor.right)/2),floor=bossFloor(x);
 int left=wx(mainMonitor.left),right=wx(mainMonitor.right);
 int data[8]={2,root[2]>>16,root[3]>>16,x,floor,(right-left)/2+16,-64,32};
 if(!bossArena(1,data)){removeBosses();return;}
 int(*nativeFloor)(int,int,int,int,int*,int*)=(void*)GetProcAddress(module,"Desktop_BossArenaFloor");int height,angle;
 // Keep a visible strip of the authored pool below the platform. The native
 // swimming plane is 56px below the floor, so hiding the entire strip also
 // hides the boss during its swimming attacks.
 if(nativeFloor&&nativeFloor(x,floor-128,floor+128,0,&height,&angle)){int shift[2]={0,floor-80-height};bossArena(2,shift);floor+=shift[1];}
 int repeat[4]={left,right,(root[2]>>16)-160,320};bossArena(3,repeat);
 arenaLockLeft=left;arenaLockRight=right;arenaLockTop=wy(mainMonitor.top);arenaLockBottom=amoebaGround=bossFloor(x)-80;
 // Widen the swimming route; bounce travel is adapted separately below.
 amoebaTravelScale=MIN(2.0,MAX(1.0,(right-left-256)/168.0));memset(amoebaJumpSeen,0,sizeof(amoebaJumpSeen));
 amoebaPoolCount=(right-left+511)/512;
 int slot=bossBlock(amoebaPoolCount+1);if(slot<0){removeBosses();return;}boss.base=slot;amoebaPoolSlot=slot;boss.root=bossSlot=slot+amoebaPoolCount;amoebaCenter=x;
 Entity*save=SceneInfo->entity;uint16 oldSlot=SceneInfo->entitySlot;
 for(int n=0;n<amoebaPoolCount;n++){
 RSDK.ResetEntitySlot(slot+n,ChemicalPool->classID,NULL);EntityChemicalPool*p=RSDK_GET_ENTITY(slot+n,ChemicalPool);
 int sectionLeft=left+n*512,width=MIN(512,right-sectionLeft);
 p->size=(Vector2){fixed((width+15)&~15),fixed(48)};p->type=CHEMICALPOOL_BLUE;
 p->position=(Vector2){fixed(sectionLeft)+p->size.x/2,pool[3]+fixed(floor)-(root[3])};
 // Preserve the authored surface height while clipping its depth to the
 // desktop arena; the deformation solver retains the native 16px segments.
 p->position.y-=pool[6]/2-fixed(24);
 SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=slot+n;ChemicalPool_Create(NULL);p->active=ACTIVE_NEVER;p->isPermanent=true;
 }
 RSDK.ResetEntitySlot(boss.root,AmoebaDroid->classID,INT_TO_VOID(AMOEBADROID_BOSS));EntityAmoebaDroid*h=RSDK_GET_ENTITY(boss.root,AmoebaDroid);
 h->active=ACTIVE_NEVER;h->visible=false;h->isPermanent=true;h->position=(Vector2){fixed(x),fixed(arenaLockTop-48)};h->state=StateMachine_None;boss.phase=0;
 AmoebaDroid->boundsL=fixed(left+64);AmoebaDroid->boundsR=fixed(right-64);AmoebaDroid->boundsM=fixed(x);AmoebaDroid->boundsT=fixed(MAX(arenaLockTop+48,amoebaGround-192));AmoebaDroid->boundsB=fixed(floor-8);
 SceneInfo->entity=save;SceneInfo->entitySlot=oldSlot;bossMusicSilence=0;restoreDesktopMusic();
 char line[200];snprintf(line,sizeof(line),"AMOEBA native boss=%d,%d pool=%d,%d size=%d,%d desktopFloor=%d",root[2]>>16,root[3]>>16,pool[2]>>16,pool[3]>>16,pool[5]>>16,pool[6]>>16,floor);logLine(line);amoebaActivate();
}
static void amoebaActivate(void){
 if(boss.kind!=15||boss.phase)return;
 EntityAmoebaDroid*h=RSDK_GET_ENTITY(boss.root,AmoebaDroid);h->active=ACTIVE_NEVER;h->visible=false;h->state=AmoebaDroid_State_DropIn;h->timer=0;
 for(int n=0;n<amoebaPoolCount;n++)RSDK_GET_ENTITY(amoebaPoolSlot+n,ChemicalPool)->active=ACTIVE_NEVER;
 amoebaEntryAge=0;memset(amoebaEntryCrew,0,sizeof(amoebaEntryCrew));for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!combatAlive(p))continue;amoebaEntryCrew[s]=1;amoebaEntry[s]=p->position;amoebaEntryTarget[s]=(Vector2){fixed(CLAMP(amoebaCenter+(s-2)*32,arenaLockLeft+32,arenaLockRight-32)),fixed(amoebaGround-(Player_GetHitbox(p)?Player_GetHitbox(p)->bottom:20))};}
 amoebaLiftTarget=amoebaGround;amoebaShift(0,fixed(MAX(0,bossFloor(amoebaCenter)-amoebaGround)));for(int s=0;s<DESKTOP_PARTY_COUNT;s++)if(amoebaEntryCrew[s])RSDK_GET_ENTITY(s,Player)->interaction=false;
 boss.phase=1;bossTheme(1);logLine("AMOEBA platform boarded; native entrance and arena lock started");
}
static void amoebaTick(void){
 if(boss.kind!=15)return;
 if(boss.finish){
  if(boss.finish<=24&&amoebaGround<bossFloor(amoebaCenter)){
   int oldGround=amoebaGround,dy=MIN(4,bossFloor(amoebaCenter)-amoebaGround);amoebaShift(0,fixed(dy));
   for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID!=Player->classID||!p->onGround)continue;Hitbox*b=Player_GetHitbox(p);if(b&&abs((p->position.y>>16)+b->bottom-oldGround)<=4)p->position.y+=fixed(dy);}
  }return;
 }
 if(boss.phase){if(amoebaEntryAge<40){amoebaEntryAge++;if(amoebaGround>amoebaLiftTarget)amoebaShift(0,-fixed(MIN(3,amoebaGround-amoebaLiftTarget)));if(amoebaEntryAge==40){EntityAmoebaDroid*h=RSDK_GET_ENTITY(boss.root,AmoebaDroid);h->active=ACTIVE_NORMAL;h->visible=true;for(int n=0;n<amoebaPoolCount;n++)RSDK_GET_ENTITY(amoebaPoolSlot+n,ChemicalPool)->active=ACTIVE_NORMAL;}}boss.entryTicks=MIN(24,boss.entryTicks+1);return;}
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p)||p->position.x<fixed(arenaLockLeft)||p->position.x>fixed(arenaLockRight))continue;
  if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)amoebaJumpSeen[s]=1;
  Hitbox*box=Player_GetHitbox(p);if(amoebaJumpSeen[s]&&p->onGround&&box&&abs((p->position.y>>16)+box->bottom-amoebaGround)<=4){amoebaActivate();break;}
 }
}
int Desktop_AmoebaDroidUpdate(EntityAmoebaDroid*h){
 if(!ready||boss.kind!=15)return 0;if(additionalHeld()||DebugMode->debugActive)return 1;
 if(h->type==AMOEBADROID_BOSS&&h->state==AmoebaDroid_State_Destroyed&&h->timer>=89){destroyEntity(h);bossFinish();return 1;}
 if(h->type!=AMOEBADROID_BOSS&&h->parent&&h->parent->classID!=AmoebaDroid->classID){destroyEntity(h);return 1;}
 int oldX=h->position.x;EntityPlayer*target=h->type==AMOEBADROID_BOSS&&h->state==AmoebaDroid_State_BounceAttack?Desktop_AttackTarget((Entity*)h):NULL;int targetX=target?target->position.x:oldX;StateMachine(previous)=h->state;StateMachine_Run(h->state);
 if(h->type==AMOEBADROID_BOSS&&(previous==AmoebaDroid_State_SwimLeft||previous==AmoebaDroid_State_SwimRight))h->position.x=CLAMP(h->position.x+(int)((h->position.x-oldX)*(amoebaTravelScale-1.0)),AmoebaDroid->boundsL,AmoebaDroid->boundsR);
 if(h->type==AMOEBADROID_BOSS&&previous==AmoebaDroid_State_BounceAttack){
  // Three pixels per tick covers the wider desktop arena without changing
  // gravity or the native three landings. Stop at the target instead of jittering.
  int travel=CLAMP(targetX-oldX,-fixed(3),fixed(3));
  h->position.x=CLAMP(oldX+travel,AmoebaDroid->boundsL,AmoebaDroid->boundsR);
 }
 return 1;
}
static int amoebaPlayerBefore(EntityPlayer*p){
 if(boss.kind!=15||!boss.phase||amoebaEntryAge>=40)return 0;int s=RSDK.GetEntitySlot(p);if(s<0||s>=DESKTOP_PARTY_COUNT||!amoebaEntryCrew[s]||p->deathType||coopDead[s])return 0;
 p->position=amoebaEntryAge<12?amoebaEntry[s]:(Vector2){amoebaEntryTarget[s].x,fixed(amoebaGround-(Player_GetHitbox(p)?Player_GetHitbox(p)->bottom:20))};p->velocity=(Vector2){0,0};p->groundVel=0;p->state=Player_State_Static;p->onGround=false;p->interaction=false;p->visible=true;p->inkEffect=INK_ALPHA;p->alpha=MIN(255,abs(12-amoebaEntryAge)*255/12);
 if(amoebaEntryAge==39){p->position=amoebaEntryTarget[s];p->interaction=true;p->inkEffect=INK_NONE;p->alpha=255;p->state=Player_State_Ground;p->onGround=true;p->blinkTimer=MAX(p->blinkTimer,120);amoebaEntryCrew[s]=0;}return 1;
}
