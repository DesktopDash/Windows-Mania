static DragAudit rotation29AuditFor(int cls){DragAudit a=dragAuditFor(cls);if(a.classID)return a;
#define MORE(n) if(n&&cls==n->classID)return (DragAudit){cls,n##_Update,sizeof(Entity##n),#n};
 MORE(CaterkillerJr) MORE(Rhinobot)
#undef MORE
 return (DragAudit){0};}
static void rotation29Audit(void){
 if(autoActive())autoSet(0);removeBosses();setBuddy(0);clearItems();editorClearAll();resetPlayer();stopRandomSpawns(-1);spawnStressSilent=1;
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;EntityPlayer original=*player();int id=DebugMode->itemID,type=DebugMode->itemType,zoneSeed=Zone->randSeed,oldSurfaces=surfaceCount;surfaceCount=0;
 void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");
 int cases=0,mirrored=0,nativeOrbits=0,types=0;Vector2 pos[120],vel[120];int life[120];
 for(int index=0;index<DebugMode->itemCount;index++){
  if(!debugEnemyEntry(index))continue;DragAudit audit=rotation29AuditFor(DebugMode->classIDs[index]);if(!audit.classID){char line[150];snprintf(line,sizeof(line),"ROTATION29 UNMAPPED item=%d class=%d",index,DebugMode->classIDs[index]);logLine(line);continue;}types++;
  for(int v=0;v<randomVariantCount(index);v++){int match=1,maxX=0,maxY=0,aliveMismatch=0,nativeOrbit=Kabasira&&audit.classID==Kabasira->classID;
   for(int face=0;face<2;face++){
    clearItems();*player()=original;player()->position=(Vector2){fixed(worldW/2+(face?-230:230)),fixed(worldH-20)};player()->direction=face?FLIP_NONE:FLIP_X;player()->state=Player_State_Static;player()->blinkTimer=60000;RSDK.SetRandSeed(12345);Zone->randSeed=12345;
    EntityDebugMode cursor={0};cursor.classID=DebugMode->classID;cursor.drawFX=FX_FLIP;cursor.direction=face;cursor.position=(Vector2){fixed(worldW/2),fixed(worldH-80)};SceneInfo->entity=(Entity*)&cursor;SceneInfo->entitySlot=0;DebugMode->itemID=index;DebugMode->itemType=v;desktopSpawnAllowed();desktopDebugSpawn(index);
    Entity*e=NULL;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)if(RSDK_GET_ENTITY_GEN(n)->classID==audit.classID){e=RSDK_GET_ENTITY_GEN(n);break;}if(!e){match=0;continue;}if(refresh)refresh();
    for(int t=0;t<120;t++){if(e->classID==audit.classID)auditUpdate(e,audit.update);int exists=e->classID==audit.classID;if(!face){pos[t]=e->position;vel[t]=e->velocity;life[t]=exists;}else{if(exists!=life[t]){match=0;aliveMismatch++;}if(exists&&life[t]){int dx=abs(e->position.x+pos[t].x-fixed(worldW)),dy=abs(e->position.y-pos[t].y);maxX=MAX(maxX,dx);maxY=MAX(maxY,dy);if(dx>fixed(1)||dy>fixed(1))match=0;if(abs(e->position.x-pos[t].x)>fixed(1)||dy>fixed(1))nativeOrbit=0;}}}
   }
   char line[210];snprintf(line,sizeof(line),"ROTATION29 CASE name=%s variant=%d mirrored=%d maxX=%d maxY=%d lifeMismatch=%d nativeOrbit=%d",audit.name,v,match,maxX>>16,maxY>>16,aliveMismatch,nativeOrbit);logLine(line);cases++;mirrored+=match;nativeOrbits+=!match&&nativeOrbit;
  }
 }
 clearItems();*player()=original;SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;DebugMode->itemID=id;DebugMode->itemType=type;Zone->randSeed=zoneSeed;surfaceCount=oldSurfaces;char line[160];snprintf(line,sizeof(line),"ROTATION29 AUDIT passed=%d types=%d cases=%d mirrored=%d nativeOrbits=%d review=%d nativeFramesPerFacing=120",mirrored+nativeOrbits==cases,types,cases,mirrored,nativeOrbits,cases-mirrored-nativeOrbits);logLine(line);resetPlayer();
}
static int auto29Running,auto29Age,auto29Jumps,auto29Climbed,auto29Attempts,auto29Landed,auto29SpringSlot,auto29LeftSpring;
static void auto29Start(int mode){
 if(mode==2){auto28WindowStart(ID_KNUCKLES);auto28Running=0;autoActors[0].nextAbility=frames+1200;}
 else if(mode==3){auto26InteractionStart(AUTO_SPRING);auto26Flow=0;auto29SpringSlot=autoActors[0].target;autoActors[0].nextAbility=frames+1200;}
 else{if(autoActive())autoSet(0);removeBosses();clearItems();editorClearAll();resetPlayer();autoCount=1;autoCharacters[0]=ID_SONIC;autoSet(1);EntityPlayer*p=player();p->position=(Vector2){fixed(120),fixed(160)};p->state=Player_State_Air;p->onGround=false;AutoRoamer*a=&autoActors[0];a->goal=AUTO_WANDER;a->target=-1;a->x=worldW/2;a->y=160;a->nextDecision=frames+600;a->until=frames+600;a->nextHop=frames+1200;a->nextAbility=frames+1200;a->nextRest=frames+1200;}
 auto29Running=mode;auto29Age=auto29Jumps=auto29Climbed=auto29Attempts=auto29Landed=auto29LeftSpring=0;
}
static void auto29Observe(void){
 if(!auto29Running)return;auto29Age++;EntityPlayer*p=player();AutoRoamer*a=&autoActors[0];auto29Jumps+=!!p->jumpPress;
 if(p->state==Player_State_KnuxWallClimb&&!auto29Climbed){auto29Climbed=1;auto29Attempts=a->retries;}
 auto29Landed|=auto29Running==2?p->onGround&&abs(autoFoot(p)-(worldH-160))<3:p->onGround;
 if(auto29Running==3)auto29LeftSpring|=a->avoid==auto29SpringSlot&&abs((p->position.x>>16)-300)>60;
 if(auto29Age>=480){int mode=auto29Running,passed=mode==1?!auto29Jumps&&auto29Landed:mode==2?auto29Climbed&&auto29Landed&&auto29Attempts<=1:auto29LeftSpring;char line[220];snprintf(line,sizeof(line),"AUTO29 FLOW passed=%d mode=%d jumpInputs=%d climbed=%d attemptsBeforeClimb=%d landed=%d leftSpring=%d",passed,mode,auto29Jumps,auto29Climbed,auto29Attempts,auto29Landed,auto29LeftSpring);logLine(line);if(mode==2)testSurfaceEnabled=0;auto29Running=0;autoSet(0);}
}
static void auto29Checks(void){
 if(autoActive())autoSet(0);removeBosses();clearItems();resetPlayer();autoCount=1;autoSet(1);EntityPlayer*p=player();AutoRoamer*a=&autoActors[0];p->position=(Vector2){fixed(200),fixed(worldH-20)};p->state=Player_State_Ground;p->onGround=true;p->velocity=(Vector2){0,0};p->groundVel=0;
 a->goal=AUTO_PLATFORM;a->x=300;a->y=worldH-160;a->nextAbility=frames+1000;int character=p->characterID;p->characterID=ID_KNUCKLES;autoPlanJump(p,a,0);int route=a->airPlan==AUTO_AIR_GLIDE;p->characterID=character;
 Surface saved[256];memcpy(saved,surfaces,sizeof(saved));int count=surfaceCount;surfaceCount=1;surfaces[0]=(Surface){0};surfaces[0].l=260;surfaces[0].rgt=500;surfaces[0].t=worldH-64;surfaces[0].b=worldH;a->x=284;a->y=worldH-64;a->retries=3;a->jumpCooldown=0;a->until=frames+600;a->target=-1;autoDecision(p,a);int abandon=a->navAvoidUntil>frames&&a->goal!=AUTO_PLATFORM;a->navAvoidUntil=0;p->position.x=fixed(250);surfaces[0].t=worldH-48;a->goal=AUTO_PLATFORM;a->x=264;a->y=worldH-48;a->retries=3;a->jumpCooldown=0;a->until=frames+600;a->target=-1;autoDecision(p,a);abandon&=a->navAvoidUntil>frames&&a->goal!=AUTO_PLATFORM;a->navAvoidUntil=0;p->position.x=fixed(200);surfaces[0].h=(HWND)(uintptr_t)1;surfaces[0].l=260;surfaces[0].rgt=500;surfaces[0].t=worldH-64;a->goal=AUTO_PLATFORM;a->navWindow=surfaces[0].h;a->target=-1;a->x=284;a->y=worldH-64;a->retries=0;a->until=frames+600;surfaces[0].l+=64;surfaces[0].rgt+=64;surfaces[0].t+=16;autoDecision(p,a);int tracking=a->goal==AUTO_PLATFORM&&a->x==348&&a->y==worldH-48;surfaceCount=0;autoDecision(p,a);tracking&=a->goal!=AUTO_PLATFORM&&!a->navWindow;memcpy(surfaces,saved,sizeof(saved));surfaceCount=count;autoSet(0);char line[190];snprintf(line,sizeof(line),"AUTO29 CHECKS passed=%d navigationBypassesPlayCooldown=%d failedPlatformCooldown=%d movingOrClosedWindow=%d",route&&abandon&&tracking,route,abandon,tracking);logLine(line);
}
static void rotation29Launchers(void){
 if(autoActive())autoSet(0);removeBosses();setBuddy(0);clearItems();editorClearAll();resetPlayer();Entity*saved=SceneInfo->entity;uint16 oldSlot=SceneInfo->entitySlot;int id=DebugMode->itemID,type=DebugMode->itemType,oldSurfaces=surfaceCount;surfaceCount=0;
 void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");int passed=1,cases=0;const int axes[8][2]={{1,0},{-1,0},{0,-1},{0,1},{1,0},{-1,0},{0,-1},{0,1}};
 for(int kind=0;kind<2;kind++)for(int v=0;v<8;v++){
  clearItems();int cls=kind?HandLauncher->classID:SpeedBooster->classID,index=-1;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==cls){index=n;break;}
  int ok=index>=0;if(ok){spawnVariant(index,v,400,300);Entity*e=NULL;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)if(RSDK_GET_ENTITY_GEN(n)->classID==cls){e=RSDK_GET_ENTITY_GEN(n);break;}ok=e!=NULL;if(e){EntityPlayer*p=player();p->interaction=true;p->deathType=0;p->blinkTimer=p->invincibleTimer=0;p->state=Player_State_Ground;p->animator.animationID=ANI_IDLE;p->onGround=true;p->position=e->position;p->velocity=(Vector2){0,0};p->groundVel=0;p->angle=p->rotation=p->collisionMode=0;if(refresh)refresh();
    if(kind){EntityHandLauncher*h=(void*)e;auditUpdate(e,HandLauncher_Update);h->activePlayers=1;h->state=HandLauncher_ReleasePlayers;auditUpdate(e,HandLauncher_Update);ok&=!h->activePlayers;}
    else auditUpdate(e,SpeedBooster_Update);
    Vector2 velocity=p->onGround?(Vector2){p->groundVel*RSDK.Cos256(p->angle)/256,p->groundVel*RSDK.Sin256(p->angle)/256}:p->velocity;
    ok&=axes[v][0]?velocity.x*axes[v][0]>0&&velocity.y==0:velocity.y*axes[v][1]>0&&velocity.x==0;
   }}
  char line[120];snprintf(line,sizeof(line),"ROTATION29 LAUNCHER name=%s variant=%d passed=%d",kind?"HandLauncher":"SpeedBooster",v,ok);logLine(line);passed&=ok;cases++;
 }
 clearItems();SceneInfo->entity=saved;SceneInfo->entitySlot=oldSlot;DebugMode->itemID=id;DebugMode->itemType=type;surfaceCount=oldSurfaces;resetPlayer();char line[120];snprintf(line,sizeof(line),"ROTATION29 LAUNCHERS passed=%d cases=%d nativeActivationAndRelease=1",passed,cases);logLine(line);
}
