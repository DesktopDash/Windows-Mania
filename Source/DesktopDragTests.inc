// Test-only native update/drag regression checks. Never runs during normal play.
typedef struct{uint16 classID;void(*update)(void);size_t size;const char*name;}DragAudit;
static void editorAllChecks(void){
 int(*check)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorAllChecks");int ok=check&&check();
 int(*acts)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorAllActChecks");int(*sections)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorAllSectionChecks");int(*repeats)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorAllRepeatChecks");
 int oldAct=editorAct,oldCategory=editorCategory,oldVariant=editorVariant;RSDKControllerState saved=ControllerInfo[CONT_P1];
 for(int act=0;act<=2;act+=2){editorChangeAct(act);editorCategory=0;int seen=0;for(int n=0;n<7;n++){memset(&ControllerInfo[CONT_P1],0,sizeof(saved));ControllerInfo[CONT_P1].keyA.press=true;Desktop_EditorInput();seen|=editorCategory==7;}ok&=seen;editorCategory=7;ok&=editorVariants()>0;editorChangeAct(act?0:2);ok&=editorCategory==7&&editorVariant==0&&editorVariants()>0;}
 ControllerInfo[CONT_P1]=saved;editorChangeAct(oldAct);editorCategory=oldCategory;editorVariant=oldVariant;
 char line[190];snprintf(line,sizeof(line),"EDITOR ALL passed=%d acts=%d sections=%d repeated=%d categoryCycle=1 actSwitch=1 sourceTiles=1 placement=1",ok,acts?acts():0,sections?sections():0,repeats?repeats():0);logLine(line);
}
static void editorSpecialChecks(void){
 int(*native)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorSpecialChecks");int nativeOK=native&&native();
 clearItems();editorClearAll();resetPlayer();editorChangeAct(0);int index=-1;
 for(int n=0;n<editorCount(3);n++)if(!strcmp(editorStampName(editorStamp(3,n)),"Corkscrew track"))index=n;
 if(index<0){logLine("EDITOR SPECIAL passed=0 missingCorkscrew=1");return;}
 editorPlace(6,index,400,420);int data[384*8],count=editorFeatures?editorFeatures(data,384):0,corks=0,ok=nativeOK;
 for(int n=0;n<count;n++)corks+=data[n*8+1]==1;ok&=corks==2;
 EntityPlayer original[5];for(int slot=0;slot<5;slot++)original[slot]=*RSDK_GET_ENTITY(slot,Player);EntityPlayer base=*player();int steps=0,motion=1;
 for(int slot=0;slot<5;slot++)for(int direction=0;direction<2;direction++){
  EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);*p=base;p->classID=Player->classID;p->deathType=0;p->sidekick=false;p->state=Player_State_Ground;p->blinkTimer=0;p->onGround=p->groundedStore=true;p->groundVel=direction?-fixed(8):fixed(8);
  int*f=data+(direction?1:0)*8;int x=direction?f[7]-8:f[6]+8,local=f[4]/2+x-f[2];p->position=(Vector2){fixed(x),fixed(f[3])+f[5]*64*RSDK.Cos1024((local<<10)/f[4])};p->velocity=(Vector2){p->groundVel,0};RSDK.SetSpriteAnimation(p->aniFrames,ANI_WALK,&p->animator,true,0);
  for(int tick=0;tick<88;tick++){int previous=p->position.x;Desktop_Move(p,NULL,NULL);int nx=p->position.x>>16,which=nx<data[7]?0:1;int*g=data+which*8;int phase=g[4]/2+nx-g[2],height=fixed(g[3])+g[5]*64*RSDK.Cos1024((phase<<10)/g[4]);int match=p->position.x==previous+p->groundVel&&p->position.y==height&&p->onGround&&p->animator.animationID==ANI_SPRING_CS;if(!match&&motion){char detail[240];snprintf(detail,sizeof(detail),"EDITOR CORK FAIL slot=%d dir=%d tick=%d x=%d expectedX=%d y=%d expectedY=%d grounded=%d animation=%d speed=%d owner=%d",slot,direction,tick,p->position.x>>16,(previous+p->groundVel)>>16,p->position.y>>16,height>>16,p->onGround,p->animator.animationID,p->groundVel,editorCorkOwner[slot]);logLine(detail);}motion&=match;ok&=match;steps++;}
  p->onGround=false;RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);ok&=!editorCorkscrewMove(p)&&!(p->direction&FLIP_Y);
 }
 for(int slot=0;slot<5;slot++)*RSDK_GET_ENTITY(slot,Player)=original[slot];
 int foreground=0;for(int y=416;y<576;y++)for(int x=0;x<832;x++)foreground+=editorForegroundPixel(x,y)!=0;ok&=foreground>0;
 uint8*snapshot=malloc(editorBytes);if(snapshot){memcpy(snapshot,editorData(),editorBytes);editorFile(0);editorClearAll();editorFile(1);int equal=!memcmp(snapshot,editorData(),editorBytes);if(!equal)logLine("EDITOR SPECIAL FAIL saveLoad");ok&=equal;free(snapshot);}else ok=0;
 editorClearAll();int planeIndex=-1;for(int n=0;n<editorCount(4);n++)if(!strcmp(editorStampName(editorStamp(4,n)),"All - Section 44, row 5"))planeIndex=n;
 if(planeIndex>=0){editorPlace(7,planeIndex,300,300);int planeCount=editorFeatures(data,384),tested=0;for(int n=0;n<planeCount;n++){int*f=data+n*8;if(f[1]!=2||f[4]!=2||f[6])continue;EntityPlayer*p=player();p->onGround=true;p->velocity=(Vector2){0,0};p->position=(Vector2){fixed(f[2]-8),fixed(f[3])};p->collisionPlane=0;editorSpecialPlanes(p);ok&=p->collisionPlane==1;p->position.x=fixed(f[2]+8);editorSpecialPlanes(p);ok&=p->collisionPlane==0;tested++;}ok&=tested>0;}else ok=0;
 editorClearAll();int wholeBefore=editorWholeSection;editorWholeSection=0;editorPlace(7,0,300,120);uint32 one=editorRevision();editorClearAll();uint32 start=editorRevision();editorWholeSection=1;editorPlace(7,0,300,120);int batch=editorRevision()>start;editorUndoLast();int after=editorFeatures(data,384);if(!(batch&&after==0))logLine("EDITOR SPECIAL FAIL batchUndo");ok&=batch&&after==0;editorWholeSection=wholeBefore;
 clearItems();editorClearAll();resetPlayer();char line[190];snprintf(line,sizeof(line),"EDITOR SPECIAL passed=%d corks=%d playerDirections=10 steps=%d foregroundPixels=%d saveLoad=1 sectionBatchUndo=1 defaultOff=%d",ok,corks,steps,foreground,!wholeBefore);logLine(line);
}
static void editorSpecialFixture(int phase,int front){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);stopRandomSpawns(-1);editorChangeAct(0);int index=-1;for(int n=0;n<editorCount(3);n++)if(!strcmp(editorStampName(editorStamp(3,n)),"Corkscrew track"))index=n;if(index<0)return;editorPlace(6,index,400,420);
 int features[384*8];editorFeatures(features,384);int*f=features;EntityPlayer*p=player();int x=f[6]+CLAMP(phase,0,23)*f[4]/24+8,local=f[4]/2+x-f[2];p->position=(Vector2){fixed(x),fixed(f[3])+f[5]*64*RSDK.Cos1024(local*1024/f[4])};p->groundVel=fixed(8);p->velocity=(Vector2){fixed(8),0};p->onGround=p->groundedStore=true;p->state=Player_State_Static;p->drawGroup=Zone->playerDrawGroup[front?1:0];p->blinkTimer=0;spawnStressSilent=1;debugPreviewCapture=1;woodrowRecordIndex=0;woodrowRecordRemaining=1;
}
static void woodrowBombFixture(void){clearItems();spawnStressSilent=1;EntityWoodrow*b=CREATE_ENTITY(Woodrow,INT_TO_VOID(true),fixed(300),fixed(160));b->active=ACTIVE_NORMAL;dragItemSlot=RSDK.GetEntitySlot(b);dragItemClass=b->classID;}
static void woodrowReadyFixture(void){clearItems();spawnStressSilent=1;EntityWoodrow*b=CREATE_ENTITY(Woodrow,NULL,fixed(300),fixed(160));b->active=ACTIVE_NORMAL;dragItemSlot=RSDK.GetEntitySlot(b);dragItemClass=b->classID;}
static void debugPreviewFixture(const char*name,int variant,int x,int y){
 clearItems();removeBosses();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);stopRandomSpawns(-1);spawnStressSilent=1;editorMode=0;
 if(!DebugMode->debugActive)toggleDebug();debugObserve();debugCategory=4;int cls=RSDK.FindObject(name);
 for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==cls){DebugMode->itemID=n;DebugMode->itemType=variant;break;}
 if(cls==ItemBox->classID&&y<520){editorChangeAct(0);editorPlace(6,0,x,y+16);int floor,angle;if(editorFloor(x,y-32,y+48,0,&floor,&angle))y=floor-16;}
 player()->position=(Vector2){fixed(x),fixed(y)};debugPreviewCapture=1;woodrowRecordIndex=0;woodrowRecordRemaining=1;
}
static void woodrowRecordFixture(int variant){clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);spawnStressSilent=1;int index=-1;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Woodrow->classID)index=n;spawnVariant(index,variant%2,300,460);EntityPlayer*p=player();p->position=(Vector2){fixed(worldW-40),fixed(worldH-20)};p->blinkTimer=0;p->rings=10;woodrowRecordVariant=variant%2;woodrowRecordIndex=0;woodrowRecordRemaining=600;}
static void woodrowBombReport(void){for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++){EntityWoodrow*b=RSDK_GET_ENTITY(n,Woodrow);if(b->classID!=Woodrow->classID)continue;const SpriteFrame*f=nativeSpriteFrame(&b->animator);char line[240];snprintf(line,sizeof(line),"WOODROW BOMB slot=%d drawn=%d visible=%d group=%d animation=%d frame=%d/%d sprite=%dx%d sheet=%d",n,itemDrawOrder[n],b->visible,b->drawGroup,b->animator.animationID,b->animator.frameID,b->animator.frameCount,f?f->width:0,f?f->height:0,f?f->sheetID:-1);logLine(line);}}
static DragAudit dragAuditFor(int cls){
#define AUDIT(n) if(n&&cls==n->classID)return (DragAudit){cls,n##_Update,sizeof(Entity##n),#n};
 AUDIT(Ring) AUDIT(ItemBox) AUDIT(StarPost) AUDIT(CheckerBall) AUDIT(Motobug) AUDIT(BuzzBomber) AUDIT(Crabmeat) AUDIT(Newtron) AUDIT(Splats) AUDIT(Chopper) AUDIT(Batbrain) AUDIT(Spring) AUDIT(Spikes) AUDIT(Platform) AUDIT(SpecialRing) AUDIT(CircleBumper) AUDIT(WallBumper) AUDIT(SpeedBooster) AUDIT(HandLauncher) AUDIT(Grabber) AUDIT(Spiny) AUDIT(Canista) AUDIT(MicDrop) AUDIT(Blaster) AUDIT(Technosqueek) AUDIT(Woodrow) AUDIT(Dango) AUDIT(Kabasira) AUDIT(Blastoid) AUDIT(Vultron) AUDIT(Octus) AUDIT(Fireworm) AUDIT(MatryoshkaBom) AUDIT(FlasherMKII) AUDIT(ZipLine) AUDIT(Shutterbug) AUDIT(Tubinaut)
#undef AUDIT
 return (DragAudit){0};
}
static void auditUpdate(Entity*e,void(*update)(void)){
 Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=e;SceneInfo->entitySlot=RSDK.GetEntitySlot(e);update();SceneInfo->entity=saved;SceneInfo->entitySlot=slot;
}
static void woodrowVariantChecks(void){
 int ok=1,drops=0;const int offsets[]={-41,-13,39};
 for(int variant=0;variant<2;variant++)for(int flip=0;flip<2;flip++){
  clearItems();resetPlayer();EntityPlayer*p=player();p->position=(Vector2){fixed(300),fixed(580)};p->blinkTimer=60000;
  EntityWoodrow*w=CREATE_ENTITY(Woodrow,NULL,fixed(300),fixed(460));w->desktopTree=!variant;w->direction=flip?FLIP_X:FLIP_NONE;w->state=Woodrow_State_Idle;w->bombFallDelay=1;w->moveDelay=80;
  int count=0;
  for(int tick=0;tick<=240;tick++){
   w->rangeMask=2;auditUpdate((Entity*)w,Woodrow_Update);
   int found=0;
   for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++){
    EntityWoodrow*b=RSDK_GET_ENTITY(slot,Woodrow);if(b->classID!=Woodrow->classID||b->state!=Woodrow_State_Bomb)continue;
    int offset=offsets[count%3]*(flip?-1:1);
    ok&=tick==count*60&&b->position.x==fixed(300+offset)&&b->position.y==fixed(348)&&b->visible&&b->active==ACTIVE_NORMAL;
    b->classID=0;count++;drops++;found++;
   }
   ok&=found==(tick%60==0);
  }
  ok&=count==5;
 }
 clearItems();resetPlayer();char line[160];snprintf(line,sizeof(line),"WOODROW VARIANTS passed=%d variants=2 directions=2 drops=%d anchorsAndTiming=1",ok,drops);logLine(line);
}
static void woodrowFadeChecks(void){
 int ok=1,cases=0;
 for(int variant=0;variant<2;variant++)for(int flip=0;flip<2;flip++){
  clearItems();resetPlayer();EntityPlayer*p=player();p->blinkTimer=p->invincibleTimer=0;p->rings=10;p->state=Player_State_Air;p->onGround=false;
  p->position=(Vector2){fixed(300),fixed(460)};p->velocity=(Vector2){0,fixed(2)};RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);
  EntityWoodrow*w=CREATE_ENTITY(Woodrow,NULL,fixed(300),fixed(460));w->desktopTree=!variant;w->direction=flip?FLIP_X:FLIP_NONE;
  w->desktopBombDelay[1]=80;
  EntityWoodrow*b=CREATE_ENTITY(Woodrow,INT_TO_VOID(true),fixed(350),fixed(400));b->parent=w;
  auditUpdate((Entity*)w,Woodrow_CheckPlayerCollisions);
  {char line[180];snprintf(line,sizeof(line),"WOODROW FADE START variant=%d flip=%d root=%d bomb=%d alpha=%d rings=%d",variant,flip,w->state==Woodrow_State_DesktopFade,b->state==Woodrow_State_DesktopBombFade,w->alpha,p->rings);logLine(line);}
  ok&=w->classID==Woodrow->classID&&w->state==Woodrow_State_DesktopFade&&w->alpha==255;
  ok&=b->classID==Woodrow->classID&&b->state==Woodrow_State_DesktopBombFade&&!b->parent;
  ok&=!draggableItem((Entity*)w)&&!draggableItem((Entity*)b);
  p->position=b->position;p->rings=10;p->blinkTimer=p->invincibleTimer=0;
  for(int t=1;t<=90;t++){
   auditUpdate((Entity*)w,Woodrow_Update);auditUpdate((Entity*)b,Woodrow_Update);
   if(t<=60)ok&=w->alpha==255&&b->alpha==255;
   else if(t<90)ok&=w->alpha==(90-t)*255/30&&b->alpha==w->alpha;
   else ok&=!w->classID&&!b->classID;
   if(t<90)ok&=w->desktopBombDelay[1]==80&&p->rings==10;
  }
  cases++;
 }
 clearItems();resetPlayer();char line[160];snprintf(line,sizeof(line),"WOODROW FADE passed=%d cases=%d holdTicks=60 fadeTicks=30 harmless=1 noBombRegrowth=1 cleanup=1",ok,cases);logLine(line);
}
static void woodrowFadeFixture(int age){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);stopRandomSpawns(-1);spawnStressSilent=1;
 EntityWoodrow*w=CREATE_ENTITY(Woodrow,NULL,fixed(300),fixed(460));w->desktopTree=1;w->state=Woodrow_State_DesktopFade;w->active=ACTIVE_NORMAL;w->inkEffect=INK_ALPHA;w->alpha=255;
 for(int t=0;t<CLAMP(age,0,90);t++)auditUpdate((Entity*)w,Woodrow_Update);
 player()->position=(Vector2){fixed(worldW-40),fixed(worldH-20)};debugPreviewCapture=1;woodrowRecordIndex=0;woodrowRecordRemaining=1;
}
static void woodrowBombDamageChecks(void){
 woodrowVariantChecks();woodrowFadeChecks();
 clearItems();resetPlayer();EntityPlayer*p=player();p->blinkTimer=p->invincibleTimer=0;p->rings=10;p->state=Player_State_Air;p->position=(Vector2){fixed(300),fixed(160)};p->velocity=(Vector2){0,0};
 EntityWoodrow*b=CREATE_ENTITY(Woodrow,INT_TO_VOID(true),fixed(300),fixed(160));int visible=b->visible&&b->active==ACTIVE_NORMAL&&b->drawGroup==Zone->objectDrawGroup[1]&&b->animator.frames&&b->animator.frameCount==4;
 auditUpdate((Entity*)b,Woodrow_Update);int hurts=p->rings==0&&b->classID==0;clearItems();resetPlayer();char line[140];snprintf(line,sizeof(line),"WOODROW BOMB CHECKS passed=%d visibleSetup=%d damageAndExplosion=%d",visible&&hurts,visible,hurts);logLine(line);
}
static int auditDrag(Entity*e,int dx,int dy){
 itemPickCount=0;itemDrawOrder[RSDK.GetEntitySlot(e)]=0;int x=e->position.x>>16,y=e->position.y>>16;if(ZipLine&&e->classID==ZipLine->classID){x=((EntityZipLine*)e)->handlePos.x>>16;y=((EntityZipLine*)e)->handlePos.y>>16;}
 recordItemBounds(e,x-8,y-8,x+8,y+8);int ok=grabItemAt(x,y)&&(Desktop_ItemHeld(e)||spzChildHeld(e));
 moveHeldItem(x+dx,y+dy);return ok;
}
static void dragRegressionChecks(void){
 spawnStressSilent=1;clearItems();removeBosses();removeOpponent();setBuddy(0);resetPlayer();stopRandomSpawns(-1);
 EntityPlayer*p=player();p->position=(Vector2){fixed(worldW-40),fixed(40)};p->blinkTimer=60000;
 int cases=0,passed=0,types=0;Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
 for(int index=0;index<DebugMode->itemCount;index++){
  DragAudit a=dragAuditFor(DebugMode->classIDs[index]);if(!a.classID)continue;types++;
  for(int variant=0;variant<randomVariantCount(index);variant++){
   clearItems();spawnVariant(index,variant,180,140);Entity*e=NULL;
   for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)if(RSDK_GET_ENTITY_GEN(n)->classID==a.classID){e=RSDK_GET_ENTITY_GEN(n);break;}
   int ok=e!=NULL;if(e){
    // Newtron stays invisible until approached; exercise its native reveal first.
    if(a.classID==Newtron->classID){p->position=e->position;p->position.x+=fixed(48);for(int n=0;n<66;n++)auditUpdate(e,a.update);p->position=(Vector2){fixed(worldW-40),fixed(40)};}
    // Warm the real state machine before picking up an object already in motion.
    for(int n=0;n<4&&e->classID==a.classID;n++)auditUpdate(e,a.update);
    Vector2 pos=e->position,vel=e->velocity;int ground=e->groundVel;unsigned char before[0x800];ok&=a.size<=sizeof(before);
    memcpy(before,e,a.size);ok&=auditDrag(e,64,24);
    unsigned char held[0x800];memcpy(held,e,a.size);if(a.classID==Platform->classID&&((EntityPlatform*)e)->type==PLATFORM_LINEAR)((EntityPlatform*)held)->rotation--;auditUpdate(e,a.update);ok&=!memcmp(held,e,a.size);if(a.classID==Platform->classID&&((EntityPlatform*)e)->type==PLATFORM_LINEAR)e->rotation++;
    int loose=a.classID==ItemBox->classID||a.classID==CheckerBall->classID;
    if(!loose)ok&=e->velocity.x==vel.x&&e->velocity.y==vel.y&&e->groundVel==ground;
    moveHeldItem((pos.x>>16),(pos.y>>16));translateItem(e,pos.x-e->position.x,pos.y-e->position.y);dragItemSlot=-1;
    // All private script data must survive a round trip, including patrol bounds.
    if(!loose&&a.classID!=SpecialRing->classID&&a.classID!=HandLauncher->classID)ok&=!memcmp(before,e,a.size);
    if(a.classID==Woodrow->classID){EntityWoodrow*w=(EntityWoodrow*)e;ok&=w->distUp<w->distDown;}
    for(int n=0;n<8&&e->classID==a.classID;n++)auditUpdate(e,a.update);
   }
   cases++;passed+=ok;char line[150];snprintf(line,sizeof(line),"DRAG CASE name=%s variant=%d passed=%d",a.name,variant,ok);logLine(line);
  }
 }
 clearItems();SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;resetPlayer();char line[130];snprintf(line,sizeof(line),"DRAG AUDIT passed=%d cases=%d successful=%d menuEntries=%d",passed==cases,cases,passed,types);logLine(line);
}
static void enemyMotionChecks(void){
 clearItems();resetPlayer();player()->position=(Vector2){fixed(worldW-40),fixed(20)};player()->blinkTimer=60000;
 EntityGrabber*g=CREATE_ENTITY(Grabber,NULL,fixed(220),fixed(150));auditUpdate((Entity*)g,Grabber_Update);int start=g->position.x;int held=auditDrag((Entity*)g,80,32);dragItemSlot=-1;int moved=g->position.x;
 for(int n=0;n<40;n++)auditUpdate((Entity*)g,Grabber_Update);int grabber=held&&g->position.x!=moved&&g->velocity.x!=0&&abs(g->startPos.x-fixed(300))<fixed(1);
 clearItems();EntityCanista*c=CREATE_ENTITY(Canista,NULL,fixed(220),fixed(160));int minY=c->position.y,maxY=minY;
 for(int n=0;n<700;n++){auditUpdate((Entity*)c,Canista_Update);minY=MIN(minY,c->position.y);maxY=MAX(maxY,c->position.y);}
 int canista=maxY-minY>=fixed(64);int oldRange=maxY-minY;held=auditDrag((Entity*)c,80,24);dragItemSlot=-1;minY=maxY=c->position.y;
 for(int n=0;n<700;n++){auditUpdate((Entity*)c,Canista_Update);minY=MIN(minY,c->position.y);maxY=MAX(maxY,c->position.y);}
 canista&=held&&maxY-minY>=fixed(64);
 clearItems();int index=-1;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Woodrow->classID)index=n;spawnVariant(index,0,220,160);EntityWoodrow*w=NULL;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)if(RSDK_GET_ENTITY_GEN(n)->classID==Woodrow->classID){w=RSDK_GET_ENTITY(n,Woodrow);break;}
 int woodrow=w&&w->distUp==fixed(112)&&w->distDown==fixed(208);if(w){auditUpdate((Entity*)w,Woodrow_Update);held=auditDrag((Entity*)w,80,24);dragItemSlot=-1;woodrow&=held&&w->distUp==fixed(136)&&w->distDown==fixed(232);w->state=Woodrow_State_Idle;w->rangeMask=2;w->bombFallDelay=1;auditUpdate((Entity*)w,Woodrow_Update);int bombs=0;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++){EntityWoodrow*b=RSDK_GET_ENTITY(n,Woodrow);if(b->classID==Woodrow->classID&&b->state==Woodrow_State_Bomb&&b->animator.frames)bombs++;}woodrow&=bombs==1;}
 clearItems();resetPlayer();char line[180];snprintf(line,sizeof(line),"ENEMY MOTION passed=%d grabberPatrol=%d canistaPatrol=%d rangeBefore=%d rangeAfter=%d woodrowBomb=%d",grabber&&canista&&woodrow,grabber,canista,oldRange>>16,(maxY-minY)>>16,woodrow);logLine(line);
}
static void draggedSpringLaunchChecks(void){
 clearItems();resetPlayer();int passed=0;
 for(int type=0;type<6;type++){
  EntitySpring*s=CREATE_ENTITY(Spring,INT_TO_VOID(type),fixed(200),fixed(160));Vector2 launch=s->velocity;
  int ok=auditDrag((Entity*)s,80,24);dragItemSlot=-1;EntityPlayer*p=player();p->position=s->position;p->velocity=(Vector2){fixed(3),fixed(3)};p->groundVel=0;p->onGround=false;p->state=Player_State_Air;p->collisionMode=CMODE_FLOOR;p->tileCollisions=TILECOLLISION_DOWN;
  if(type<2)p->position.y-=fixed(26);else if(type<4){p->position.x+=fixed(15);p->velocity.x=-fixed(3);}
  auditUpdate((Entity*)s,Spring_Update);ok&=s->velocity.x==launch.x&&s->velocity.y==launch.y;
  if(type<2)ok&=p->velocity.y==launch.y;else if(type<4)ok&=p->velocity.x==launch.x||p->groundVel==launch.x;else ok&=p->velocity.x==launch.x&&p->velocity.y==launch.y;
  passed+=ok;char line[150];snprintf(line,sizeof(line),"DRAG SPRING type=%d passed=%d launch=%d,%d player=%d,%d",type,ok,launch.x,launch.y,p->velocity.x,p->velocity.y);logLine(line);clearItems();resetPlayer();
 }
 char line[100];snprintf(line,sizeof(line),"DRAG SPRINGS passed=%d variants=6 successful=%d",passed==6,passed);logLine(line);
}
static void taskbarItemChecks(void){
 clearItems();int oldFollow=itemsFollowTaskbar,oldSolid=windowCollision,oldCount=surfaceCount;Surface oldSurfaces[256];memcpy(oldSurfaces,surfaces,sizeof(surfaces));
 windowCollision=1;surfaceCount=1;memset(surfaces,0,sizeof(surfaces));surfaces[0].l=0;surfaces[0].rgt=worldW;surfaces[0].t=worldH-40;surfaces[0].b=worldH;surfaces[0].taskbar=1;desktopBarCount=0;memset(barMounts,0,sizeof(barMounts));
 EntitySpring*s=CREATE_ENTITY(Spring,NULL,fixed(120),fixed(worldH-8));int slot=RSDK.GetEntitySlot(s);itemDrawOrder[slot]=1;itemBounds[slot]=(RECT){104,worldH-16,136,worldH};itemsFollowTaskbar=0;desktopObjectFeatures();int off=s->position.y==fixed(worldH-8);
 itemsFollowTaskbar=1;desktopObjectFeatures();int on=s->position.y==fixed(worldH-48);surfaces[0].t=worldH-20;desktopObjectFeatures();int follows=s->position.y==fixed(worldH-28);itemsFollowTaskbar=0;surfaces[0].t=worldH-60;desktopObjectFeatures();off&=s->position.y==fixed(worldH-28);
 char original[MAX_PATH];strcpy(original,settingsFile);GetFullPathNameA("taskbar-option-check.ini",MAX_PATH,settingsFile,NULL);int oldTest=testMode;testMode=0;saveOption("ItemsFollowTaskbar",1);int persists=GetPrivateProfileIntA("Desktop","ItemsFollowTaskbar",0,settingsFile)==1;saveOption("ItemsFollowTaskbar",0);persists&=GetPrivateProfileIntA("Desktop","ItemsFollowTaskbar",1,settingsFile)==0;DeleteFileA(settingsFile);strcpy(settingsFile,original);testMode=oldTest;
 itemsFollowTaskbar=oldFollow;windowCollision=oldSolid;surfaceCount=oldCount;memcpy(surfaces,oldSurfaces,sizeof(surfaces));desktopBarCount=0;memset(barMounts,0,sizeof(barMounts));clearItems();char line[170];snprintf(line,sizeof(line),"TASKBAR ITEMS passed=%d disabledStaysPut=%d enabledFollows=%d movingFollows=%d persistence=%d",off&&on&&follows&&persists,off,on,follows,persists);logLine(line);
}
static void editorOverlapFileChecks(void){
 editorClearAll();editorPlace(6,0,200,200);uint8*first=malloc(editorBytes),*second=malloc(editorBytes);if(!first||!second){free(first);free(second);logLine("EDITOR OVERLAP FILE passed=0 allocation=0");return;}
 memcpy(first,editorData(),editorBytes);editorPlace(6,0,200,200);memcpy(second,editorData(),editorBytes);int stacked=memcmp(first,second,editorBytes)!=0;
 editorUndoLast();int undo=!memcmp(first,editorData(),editorBytes);editorPlace(6,0,200,200);memcpy(second,editorData(),editorBytes);editorFile(0);editorClearAll();editorFile(1);int saved=!memcmp(second,editorData(),editorBytes);
 FILE*f=fopen("test-level.bin","wb");int zero=0;if(f){fwrite("DMBLD002",1,8,f);fwrite(&editorPreviousBytes,4,1,f);fwrite(first,1,editorPreviousBytes,f);fwrite(&zero,4,1,f);fclose(f);}editorClearAll();editorFile(1);int legacy=editorPreviousBytes>0&&!memcmp(first,editorData(),editorPreviousBytes);
 if(editorOlderBytes>0){f=fopen("test-level.bin","wb");if(f){fwrite("DMBLD002",1,8,f);fwrite(&editorOlderBytes,4,1,f);fwrite(first,1,editorOlderBytes,f);fwrite(&zero,4,1,f);fclose(f);}editorClearAll();editorFile(1);legacy&=!memcmp(first,editorData(),editorOlderBytes);}
 editorClearAll();remove("test-level.bin");free(first);free(second);char line[180];snprintf(line,sizeof(line),"EDITOR OVERLAP FILE passed=%d stacked=%d undo=%d saveLoad=%d legacy11=%d bytes=%d previous=%d",stacked&&undo&&saved&&legacy,stacked,undo,saved,legacy,editorBytes,editorPreviousBytes);logLine(line);
}
