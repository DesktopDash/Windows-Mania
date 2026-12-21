static void desktopSignFixture(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);
 EntityPlayer*p=player();p->position=(Vector2){fixed(260),fixed(250)};p->state=Player_State_Static;p->velocity=(Vector2){0,0};p->blinkTimer=0;
 desktopSignCreate(380,250);logLine("SIGNPOST FIXTURE ready=1 nativeArtwork=1");
}
static void desktopSignChecks(void){
 clearItems();resetPlayer();if(bossCelebration)bossVictoryEnd();int index=-1;
 for(int i=0;i<DebugMode->itemCount;i++)if(DebugMode->spawn[i]==desktopSignSpawn)index=i;
 int registered=index>=0&&randomVariantCount(index)==4;
 EntityPlayer*p=player();p->position=(Vector2){fixed(260),fixed(250)};p->interaction=true;
 EntitySignPost*s=desktopSignCreate(380,250);Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)s;
 // A spawn on the already-passed side, editing, or dragging must not complete a stage.
 s->position.x=fixed(200);desktopSignState();int movingSafe=s->state==desktopSignState;
 s->position.x=fixed(380);desktopSignState();p->position.x=fixed(390);p->position.y=fixed(450);desktopSignState();int heightSafe=s->state==desktopSignState;
 p->position.x=fixed(370);p->position.y=fixed(250);desktopSignState();p->position.x=fixed(390);desktopSignState();int crossed=s->state==desktopSignSpin;
 p->onGround=true;p->collisionMode=CMODE_FLOOR;p->superState=SUPERSTATE_SUPER;p->superBlendAmount=256;int steps=0;while(s->state==desktopSignSpin&&steps++<1000)desktopSignSpin();
 int finish=bossCelebration&&p->superState==SUPERSTATE_NONE&&p->state==Player_State_Victory&&s->state==desktopSignDone;
 int noStage=RSDK.GetEntityCount(ActClear->classID,false)==0;bossVictoryEnd();restoreDesktopMusic();int restored=p->interaction&&p->stateInput==Player_Input_P1;
 SceneInfo->entity=saved;char line[220];snprintf(line,sizeof(line),"SIGNPOST CHECK passed=%d registered=%d movingSafe=%d verticalRange=%d crossing=%d victoryAndDesuper=%d noStageTransition=%d restoredControl=%d nativeSpinFrames=%d",registered&&movingSafe&&heightSafe&&crossed&&finish&&noStage&&restored,registered,movingSafe,heightSafe,crossed,finish,noStage,restored,steps);logLine(line);clearItems();resetPlayer();
}
static void desktopCPZFixture(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);
 EntityPlayer*p=player();p->position=(Vector2){fixed(140),fixed(340)};p->state=Player_State_Static;p->velocity=(Vector2){0,0};p->blinkTimer=0;
 desktopChemCreate(320,400,CHEMICALPOOL_CYAN);desktopChemCreate(640,400,CHEMICALPOOL_GREEN);
 desktopDNACreate(400,240);desktopStickyCreate(760,240,7);logLine("CPZ FIXTURE ready=1 nativePools=2 nativeDNA=1 nativeSticky=1");
}
static void desktopCPZChecks(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);EntityPlayer original=*player();EntityPlayer*p=player();Entity*save=SceneInfo->entity;
 void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");
 int registered=0;for(int i=0;i<DebugMode->itemCount;i++)if(DebugMode->classIDs[i]==DNARiser->classID||DebugMode->classIDs[i]==StickyPlatform->classID)registered++;
 EntityChemicalPool*c=desktopChemCreate(320,400,CHEMICALPOOL_GREEN);if(refresh)refresh();p->position=(Vector2){fixed(320),fixed(366)};p->velocity.y=fixed(4);p->state=Player_State_Air;p->interaction=true;p->onGround=false;SceneInfo->entity=(Entity*)c;ChemicalPool_Update();int bounce=p->velocity.y==-0x140000;
 translateItem((Entity*)c,fixed(32),-fixed(16));p->position=(Vector2){fixed(352),fixed(350)};p->velocity.y=fixed(4);ChemicalPool_Update();int moved=p->velocity.y==-0x140000&&c->offsetY==fixed(352);desktopLevelObjectDelete((Entity*)c);destroyEntity(c);
 EntityDNARiser*d=desktopDNACreate(400,300);if(refresh)refresh();p->position=d->position;p->state=Player_State_Air;p->interaction=true;p->jumpPress=false;SceneInfo->entity=(Entity*)d;DNARiser_Update();int caught=(d->activePlayers&1)&&p->state==Player_State_Static;
 for(int t=0;t<70;t++){if(refresh)refresh();DNARiser_Update();}int rose=d->position.y<fixed(300)&&d->firstChild!=NULL;
 desktopLevelObjectDelete((Entity*)d);destroyEntity(d);int released=p->state==Player_State_Air&&p->tileCollisions==TILECOLLISION_DOWN;
 EntityStickyPlatform*s=desktopStickyCreate(600,300,3);if(refresh)refresh();p->position=s->position;p->state=Player_State_Air;p->interaction=true;p->jumpPress=false;SceneInfo->entity=(Entity*)s;StickyPlatform_Update();int stuck=(s->activePlayers&1)&&p->state==Player_State_Static;
 p->jumpPress=true;StickyPlatform_Update();int jumped=!(s->activePlayers&1)&&p->state!=Player_State_Static;
 p->jumpPress=false;s->playerTimer[0]=0;p->position=s->position;p->state=Player_State_Air;StickyPlatform_Update();desktopLevelObjectDelete((Entity*)s);destroyEntity(s);int removed=p->state==Player_State_Air;
 SceneInfo->entity=save;*p=original;char line[260];snprintf(line,sizeof(line),"CPZ CHECK passed=%d registered=%d nativeBounce=%d movedPool=%d bubbleCapture=%d helixRise=%d bubbleDeleteRelease=%d stickyCapture=%d stickyJump=%d stickyDeleteRelease=%d",registered==2&&bounce&&moved&&caught&&rose&&released&&stuck&&jumped&&removed,registered,bounce,moved,caught,rose,released,stuck,jumped,removed);logLine(line);clearItems();resetPlayer();
}

static void desktopSlimeEditorChecks(void){
 clearItems();editorClearAll();resetPlayer();int old=editorCategory;editorCategory=8;int menu=editorVariants()==6;editorPlace(8,3,320,400);int count=0;EntityChemicalPool*pool=NULL;
 for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){EntityChemicalPool*p=RSDK_GET_ENTITY(slot,ChemicalPool);if(p->classID==ChemicalPool->classID&&desktopChemicalOwned(p)){count++;pool=p;}}
 int placed=count==1&&pool&&pool->type==CHEMICALPOOL_CYAN;editorUndoLast();int undo=!pool->classID;
 editorPlace(8,4,320,400);editorFile(0);editorClearAll();editorFile(1);count=0;int saved=0;
 for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){EntityChemicalPool*p=RSDK_GET_ENTITY(slot,ChemicalPool);if(p->classID==ChemicalPool->classID&&desktopChemicalOwned(p)){count++;saved=p->type==CHEMICALPOOL_GREEN&&p->position.x==fixed(320)&&p->position.y==fixed(400);}}
 saved&=count==1;int inDebug=0;for(int i=0;i<DebugMode->itemCount;i++)inDebug|=DebugMode->classIDs[i]==ChemicalPool->classID;
 editorClearAll();int cleared=1;for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){EntityChemicalPool*p=RSDK_GET_ENTITY(slot,ChemicalPool);if(p->classID==ChemicalPool->classID&&desktopChemicalOwned(p))cleared=0;}
 editorCategory=old;char line[180];snprintf(line,sizeof(line),"SLIME EDITOR CHECK passed=%d waterCategory=%d place=%d undo=%d saveLoad=%d clear=%d absentFromDebug=%d",menu&&placed&&undo&&saved&&cleared&&!inDebug,menu,placed,undo,saved,cleared,!inDebug);logLine(line);
}
static void desktopDNARiseFixture(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);EntityDNARiser*d=desktopDNACreate(380,400);EntityPlayer*p=player();p->position=d->position;p->velocity=(Vector2){0,0};p->state=Player_State_Air;p->blinkTimer=0;p->jumpPress=p->jumpHold=false;logLine("DNA RISE FIXTURE started=1");
}
static void desktopScriptedPartyChecks(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);Entity*saved=SceneInfo->entity;EntityPlayer original[DESKTOP_ACTOR_COUNT],base=*player();
 const int chars[]={ID_SONIC,ID_TAILS,ID_KNUCKLES,ID_MIGHTY,ID_RAY,ID_SONIC};
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);original[n]=*p;*p=base;p->playerID=n;p->characterID=chars[n];p->sidekick=false;Player_ChangeCharacter(p,chars[n]);p->interaction=true;p->state=Player_State_Air;p->position=(Vector2){fixed(320),fixed(366)};p->velocity=(Vector2){0,fixed(4)};}
 void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");EntityChemicalPool*c=desktopChemCreate(320,400,CHEMICALPOOL_GREEN);if(refresh)refresh();SceneInfo->entity=(Entity*)c;ChemicalPool_Update();int bounce=1;
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)bounce&=RSDK_GET_ENTITY(n,Player)->velocity.y==-0x140000;
 desktopLevelObjectDelete((Entity*)c);destroyEntity(c);EntityDNARiser*d=desktopDNACreate(400,300);
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);p->position=d->position;p->state=Player_State_Air;p->jumpPress=false;}
 if(refresh)refresh();SceneInfo->entity=(Entity*)d;DNARiser_Update();int capture=d->activePlayers==63;desktopLevelObjectDelete((Entity*)d);destroyEntity(d);int release=1;
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);release&=p->state==Player_State_Air&&p->tileCollisions==TILECOLLISION_DOWN;p->position=(Vector2){fixed(370),fixed(250)};p->onGround=true;p->collisionMode=CMODE_FLOOR;p->superState=SUPERSTATE_SUPER;}
 EntitySignPost*s=desktopSignCreate(380,250);SceneInfo->entity=(Entity*)s;player()->position.x=fixed(390);desktopSignState();for(int t=0;t<250&&s->state==desktopSignSpin;t++)desktopSignSpin();int victory=bossCelebration;
 for(int n=0;n<DESKTOP_PARTY_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);victory&=p->superState==SUPERSTATE_NONE&&p->state==Player_State_Victory;}
 originalStopChannel(0);bossVictoryAge=16;bossTick();int released=!bossCelebration;for(int n=0;n<DESKTOP_PARTY_COUNT;n++)released&=RSDK_GET_ENTITY(n,Player)->interaction;
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)*RSDK_GET_ENTITY(n,Player)=original[n];SceneInfo->entity=saved;clearItems();resetPlayer();
 char line[190];snprintf(line,sizeof(line),"SCRIPTED PARTY CHECK passed=%d fiveCharacterKinds=1 sixActorBounce=%d sixActorBubbleCapture=%d sixActorDeleteRelease=%d fiveActorVictory=%d actualJingleReleasePath=%d",bounce&&capture&&release&&victory&&released,bounce,capture,release,victory,released);logLine(line);
}

static void desktopCPZSceneAudit(void){int(*audit)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorCPZSceneAudit");char line[100];snprintf(line,sizeof(line),"CPZ SCENE AUDIT files=%d",audit?audit():0);logLine(line);}
static void cpzNativeObjectStep(Entity*e){
 if(ZipLine&&e->classID==ZipLine->classID)ZipLine_Update();else if(e->classID==OneWayDoor->classID)OneWayDoor_Update();else if(e->classID==ChemicalBall->classID)ChemicalBall_Update();else if(e->classID==TubeSpring->classID)TubeSpring_Update();else if(e->classID==Springboard->classID)Springboard_Update();else if(e->classID==RotatingStair->classID)RotatingStair_Update();else if(e->classID==Staircase->classID)Staircase_Update();else if(e->classID==TippingPlatform->classID)TippingPlatform_Update();else if(TwistedTubes&&e->classID==TwistedTubes->classID)TwistedTubes_Update();else if(e->classID==Syringe->classID)Syringe_Update();else if(e->classID==CaterkillerJr->classID)CaterkillerJr_Update();else if(e->classID==DNARiser->classID)DNARiser_Update();else if(e->classID==StickyPlatform->classID)StickyPlatform_Update();else if(e->classID==Platform->classID)Platform_Update();
}
static void cpzPresetChecks(void){
 clearItems();editorClearAll();resetPlayer();player()->position=(Vector2){fixed(50),fixed(50)};player()->state=Player_State_Static;int total=0,ok=1;Entity*saved=SceneInfo->entity;int savedSlot=SceneInfo->entitySlot,savedTimer=Zone->timer;void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");
 for(int n=0;n<sizeof(cpzPresets)/sizeof(cpzPresets[0]);n++){
  DesktopCPZPreset*p=&cpzPresets[n];if(!p->count)continue;int valid=p->cls>0&&p->count>0;char line[160];
  for(int v=0;v<p->count&&valid;v++){
   int slot=cpzPresetCreate(p,v,400,300);if(slot<0){valid=0;break;}Entity*e=RSDK_GET_ENTITY_GEN(slot);valid&=e->classID==p->cls&&e->visible;
   if(!strcmp(p->name,"TwistedTubes"))valid&=((EntityTwistedTubes*)e)->height==cpzPresetValue(p,v,"height",0);
   if(!strcmp(p->name,"Springboard"))valid&=((EntitySpringboard*)e)->force==((cpzPresetValue(p,v,"force",0)+8)<<15);
   if(!strcmp(p->name,"Staircase"))valid&=((EntityStaircase*)e)->type==cpzPresetValue(p,v,"type",0);
   int x=e->position.x,y=e->position.y;translateItem(e,fixed(32),fixed(16));valid&=e->position.x==x+fixed(32)&&e->position.y==y+fixed(16);
   SceneInfo->entity=e;SceneInfo->entitySlot=slot;for(int t=0;t<240;t++){if(!(t&15)&&refresh)refresh();Zone->timer++;cpzNativeObjectStep(e);valid&=e->classID==p->cls;}
   desktopLevelObjectDelete(e);destroyEntity(e);total++;
  }
  snprintf(line,sizeof(line),"CPZ PRESET CHECK object=%s passed=%d sourceVariants=%d",p->name,valid,p->count);logLine(line);ok&=valid;
 }
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;Zone->timer=savedTimer;char line[120];snprintf(line,sizeof(line),"NATIVE PRESETS passed=%d objects=%d authoredConfigurations=%d",ok,(int)(sizeof(cpzPresets)/sizeof(cpzPresets[0])),total);logLine(line);clearItems();resetPlayer();
}
static void cpzPresetFixture(int page){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);player()->position=(Vector2){fixed(100),fixed(100)};player()->state=Player_State_Static;player()->blinkTimer=0;
 int begin=MAX(0,page)*5,end=MIN(begin+5,(int)(sizeof(cpzPresets)/sizeof(cpzPresets[0])));for(int n=begin;n<end;n++){int variant=0;if(!strcmp(cpzPresets[n].name,"StickyPlatform"))for(int v=0;v<cpzPresets[n].count;v++)if(cpzPresetValue(&cpzPresets[n],v,"type",0)==3&&cpzPresetValue(&cpzPresets[n],v,"amplitude",1)){variant=v;break;}cpzPresetCreate(&cpzPresets[n],variant,180+(n-begin)*180,300);}
 logLine("CPZ PRESET FIXTURE ready=1");
}
static void cpzReactionChecks(void){
 clearItems();editorClearAll();resetPlayer();player()->position=(Vector2){fixed(50),fixed(50)};player()->state=Player_State_Static;
 Entity*saved=SceneInfo->entity;EntityChemicalPool*p=desktopChemCreate(400,400,CHEMICALPOOL_CYAN);DesktopCPZPreset*syringe=NULL;for(int i=0;i<sizeof(cpzPresets)/sizeof(cpzPresets[0]);i++)if(!strcmp(cpzPresets[i].name,"Syringe"))syringe=&cpzPresets[i];int root=cpzPresetCreate(syringe,0,400,200);Entity*parent=RSDK_GET_ENTITY_GEN(root);int changed=0;
 for(int n=0;n<32;n++){
  EntityReagent*r=CREATE_ENTITY(Reagent,INT_TO_VOID(CHEMICALPOOL_GREEN),fixed(400),fixed(368));Desktop_CPZReagentChild(parent,r);SceneInfo->entity=(Entity*)r;Reagent_State_CheckPoolCollisions();desktopLevelObjectDelete((Entity*)r);destroyEntity(r);
  SceneInfo->entity=(Entity*)p;for(int tick=0;tick<5;tick++)ChemicalPool_Update();
 }changed=p->type==CHEMICALPOOL_GREEN&&p->state==ChemicalPool_State_Green&&desktopChemicalOwned(p);
 EntityChemicalPool unowned={0};unowned.classID=ChemicalPool->classID;unowned.state=ChemicalPool_State_Green;EntityReagent*r=CREATE_ENTITY(Reagent,INT_TO_VOID(CHEMICALPOOL_GREEN),fixed(400),fixed(368));Desktop_CPZReagentChild(parent,r);int isolated=!Desktop_CPZReagentPoolAllowed(r,&unowned);SceneInfo->entity=saved;
 char line[140];snprintf(line,sizeof(line),"CPZ REACTION CHECK passed=%d nativeColorAndBounceConversion=%d builderBossPoolsIsolated=%d",changed&&isolated,changed,isolated);logLine(line);clearItems();resetPlayer();
}
static int cpzDebugEntryClass(int cls){for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==cls)return 1;return 0;}
static void cpzAdvancedChecks(void){
 clearItems();editorClearAll();resetPlayer();player()->position=(Vector2){fixed(50),fixed(50)};player()->state=Player_State_Static;
 int(*audit)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorCPZNativeAudit"),(*fixture)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorCPZNativeFixture");int inventory=audit?audit():0,noCopies=1;
 for(int kind=0;kind<3;kind++){editorClearAll();if(fixture)fixture(kind);cpzAdvancedTick();for(int n=0;n<cpzAdvancedCount;n++)noCopies&=!cpzDebugEntryClass(cpzAdvanced[n].cls);}
 editorClearAll();int placed=fixture&&fixture(3);cpzAdvancedTick();int created=cpzAdvancedCount;editorFile(0);editorClearAll();int cleared=!cpzAdvancedCount;editorFile(1);cpzAdvancedTick();int restored=cpzAdvancedCount==created&&created>0;
 char line[170];snprintf(line,sizeof(line),"CPZ ADVANCED CHECK passed=%d terrainControllers=%d debugObjectsNotDuplicated=%d transportNodes=%d saveLoadAndClear=%d",inventory>=247&&noCopies&&placed&&cleared&&restored,inventory,noCopies,created,cleared&&restored);logLine(line);clearItems();editorClearAll();resetPlayer();
}
static void cpzAdvancedFixture(int kind){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);int(*fixture)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorCPZNativeFixture");int ready=fixture&&fixture(kind);cpzAdvancedTick();player()->position=(Vector2){fixed(160),fixed(300)};player()->state=Player_State_Static;player()->blinkTimer=0;char line[120];snprintf(line,sizeof(line),"CPZ ADVANCED FIXTURE ready=%d nativeInstances=%d",ready,cpzAdvancedCount);logLine(line);
}
static void cpzAdvancedLinkChecks(void){
 clearItems();editorClearAll();resetPlayer();player()->position=(Vector2){fixed(50),fixed(50)};player()->state=Player_State_Static;
 int(*fixture)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorCPZNativeFixture");int(*info)(const char*,int,int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorNativeObjectInfo");int ok=fixture&&info,linked=0;EntitySyringe*syringe=NULL;DesktopCPZPreset*sy=NULL,*tip=NULL;
 for(int n=0;n<sizeof(cpzPresets)/sizeof(cpzPresets[0]);n++){if(!strcmp(cpzPresets[n].name,"Syringe"))sy=&cpzPresets[n];if(!strcmp(cpzPresets[n].name,"TippingPlatform"))tip=&cpzPresets[n];}
 int origin[4]={0};if(sy&&tip&&info){for(int v=0;v<sy->count;v++)if(cpzPresetValue(sy,v,"tag",0)==3){info(sy->name,v,origin);int slot=cpzPresetCreate(sy,v,400,350);if(slot>=0)syringe=RSDK_GET_ENTITY(slot,Syringe);break;}
 for(int v=0;v<tip->count;v++)if(cpzPresetValue(tip,v,"bossID",0)==3){int at[4];info(tip->name,v,at);cpzPresetCreate(tip,v,400+((at[2]-origin[2])>>16),350+((at[3]-origin[3])>>16));}}
 cpzAdvancedTick();for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++){EntityTippingPlatform*t=RSDK_GET_ENTITY(slot,TippingPlatform);if(t->classID==TippingPlatform->classID&&cpzOwns((Entity*)t)&&t->bossID==3)linked+=t->syringe==syringe;}
 ok&=linked==7&&syringe!=NULL;Entity*saved=SceneInfo->entity;int savedSlot=SceneInfo->entitySlot,activated=0;
 if(syringe){EntityPlayer*p=player();p->state=Player_State_Air;p->interaction=true;p->outerbox=NULL;void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");if(refresh)refresh();SceneInfo->entity=(Entity*)syringe;for(int dy=70;dy>=40&&!syringe->activated;dy--){p->position=(Vector2){syringe->position.x,syringe->position.y-fixed(dy)};p->velocity.y=fixed(4);p->onGround=false;Syringe_Update();}activated=syringe->activated;}
 editorClearAll();fixture(3);cpzAdvancedTick();EntityTransportTube*start=NULL;int mapped=0;
 for(int n=0;n<cpzAdvancedCount;n++){CPZAdvancedObject*r=&cpzAdvanced[n];if(r->cls!=TransportTube->classID)continue;EntityTransportTube*t=RSDK_GET_ENTITY(r->slot,TransportTube);if(r->source==637)start=t;if(r->source>=637&&r->source<649){EntityTransportTube*next=Desktop_CPZTransportTarget(t,1);mapped+=next&&cpzSourceID[RSDK.GetEntitySlot(next)]==r->source+1;}}
 int safe=0;if(start){int slot=RSDK.GetEntitySlot(start);cpzSourceID[slot]=999999;safe=Desktop_CPZTransportTarget(start,1)==NULL;cpzSourceID[slot]=637;}
 int six=sizeof(TransportTube->nextSlot)/sizeof(TransportTube->nextSlot[0])==DESKTOP_ACTOR_COUNT;
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;char line[200];snprintf(line,sizeof(line),"CPZ ADVANCED LINKS passed=%d syringeLinkedPlatforms=%d nativeHandleActivation=%d mappedSequenceEdges=%d missingNodeSafe=%d sixActorArray=%d",ok&&activated&&mapped==12&&safe&&six,linked,activated,mapped,safe,six);logLine(line);clearItems();editorClearAll();resetPlayer();
}


static void debugCategoryChecks(void){
 int savedActive=DebugMode->debugActive,savedEditor=editorMode,savedCategory=debugCategory,savedHeader=debugCategoryHeader,savedSeen=debugHintSeen,savedStart=debugHintStart,savedLast=debugLastActive,savedFrames=frames,savedID=DebugMode->itemID,savedVariant=DebugMode->itemType,total=DebugMode->itemCount,categoryCount=sizeof(debugCategoryNames)/sizeof(debugCategoryNames[0]);
 editorMode=0;DebugMode->debugActive=1;debugLastActive=debugHintSeen=0;debugCategory=4;frames=1000;debugObserve();int first=debugCategory==0&&debugHintAlpha()==255;frames=1185;first&=debugHintAlpha()>0&&debugHintAlpha()<255;frames=1211;first&=debugHintAlpha()==0;
 DebugMode->debugActive=0;debugObserve();DebugMode->debugActive=1;debugObserve();int once=debugCategory==0&&debugHintAlpha()==255,filters=1,cater=0,hiddenTube=1,all=1;
 for(int i=0;i<total;i++){if(DebugMode->classIDs[i]==CaterkillerJr->classID)cater=debugCategoryAccept(i,0)&&debugCategoryAccept(i,2);if(TwistedTubes&&DebugMode->classIDs[i]==TwistedTubes->classID)hiddenTube=0;int any=0;for(int c=0;c<categoryCount;c++)any|=debugCategoryAccept(i,c);all&=any;}
 for(int c=0;c<categoryCount;c++){debugCategory=c;debugSelectStep(1);int firstItem=DebugMode->itemID,count=0;do{filters&=debugCategoryAccept(DebugMode->itemID,c);count++;debugSelectStep(1);}while(DebugMode->itemID!=firstItem&&count<=total);filters&=count==debugCategoryCount(c);}
 debugCycleCategory();int header=debugCategory==0&&debugHintAlpha()==255;frames+=180;header&=debugHintAlpha()==255;frames+=15;header&=debugHintAlpha()>0&&debugHintAlpha()<255;frames+=16;header&=debugHintAlpha()==0;
 debugCycleCategory();frames+=600;header&=debugCategory!=0&&debugHintAlpha()==255;for(int n=0;n<categoryCount-1;n++)debugCycleCategory();header&=debugCategory==0&&debugHintAlpha()==255;frames+=211;header&=debugHintAlpha()==0;
 debugCategory=0;int normal[DEBUGMODE_OBJECT_COUNT],normalCount=debugCategoryView(normal),fullNormal=normalCount==total,grouped=1;for(int n=0;n<normalCount;n++){fullNormal&=debugCategoryAccept(normal[n],0);if(n)grouped&=debugItemGroup(normal[n-1])<=debugItemGroup(normal[n]);}header&=fullNormal&&grouped;
 int master=DebugMode->itemCount==total;char line[200];snprintf(line,sizeof(line),"DEBUG CATEGORIES passed=%d normalIncludesCaterkiller=%d fullRandomCatalogue=%d filters=%d hintFade=%d everyOpeningHint=%d categoryPinAndNormalFade=%d tubeAbsent=%d",cater&&master&&filters&&first&&once&&header&&hiddenTube&&all,cater,master,filters,first,once,header,hiddenTube);logLine(line);
 DebugMode->debugActive=savedActive;editorMode=savedEditor;debugCategory=savedCategory;debugCategoryHeader=savedHeader;debugHintSeen=savedSeen;debugHintStart=savedStart;debugLastActive=savedLast;frames=savedFrames;DebugMode->itemID=savedID;DebugMode->itemType=savedVariant;
}


static void cpzSpringboardChecks(void){
 clearItems();editorClearAll();resetPlayer();EntityPlayer original=*player();DesktopCPZPreset*style=cpzPresetFor(Springboard->classID);int base=springboardBaseOffset(),floor=springboardFloorY(400,worldH-base),slot=cpzPresetCreate(style,0,400,worldH);EntitySpringboard*s=RSDK_GET_ENTITY(slot,Springboard);int placed=s->position.y==fixed(floor)&&base==-7&&(s->position.y>>16)+base==worldH;
 dragItemSlot=slot;dragItemClass=s->classID;itemDragDX=itemDragDY=0;moveHeldItem(420,worldH+100);int moved=s->position.y==fixed(springboardFloorY(420,worldH+100))&&(s->position.y>>16)+base==worldH;dragItemSlot=-1;
 EntityPlayer*p=player();p->position=(Vector2){s->position.x+fixed(16),s->position.y-fixed(30)};p->state=Player_State_Air;p->onGround=false;p->interaction=true;p->velocity=(Vector2){0,0};s->activePlayers=1;s->animator.frameID=2;s->animator.speed=0;Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)s;void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");if(refresh)refresh();Springboard_Update();int bounce=p->velocity.y<-fixed(4);SceneInfo->entity=saved;*p=original;char line[150];snprintf(line,sizeof(line),"CPZ SPRINGBOARD passed=%d visibleBaseFlush=%d draggedBaseFlush=%d nativeLaunch=%d",placed&&moved&&bounce,placed,moved,bounce);logLine(line);clearItems();resetPlayer();
}

static void cpzBlueChemicalChecks(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);EntityPlayer original=*player();Entity*saved=SceneInfo->entity;int savedSlot=SceneInfo->entitySlot,savedTimer=Zone->timer,savedDebug=DebugMode->debugActive,savedEditor=editorMode;DebugMode->debugActive=editorMode=0;
 EntityChemicalPool*p=desktopChemCreate(400,400,CHEMICALPOOL_BLUE);EntityPlayer*actor=player();actor->position=(Vector2){fixed(400),fixed(355)};actor->velocity=(Vector2){0,fixed(4)};actor->state=Player_State_Air;actor->interaction=true;actor->onGround=false;actor->rings=10;actor->shield=SHIELD_NONE;actor->invincibleTimer=actor->blinkTimer=0;actor->outerbox=NULL;
 void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");if(refresh)refresh();SceneInfo->entity=(Entity*)p;Zone->timer=0;ChemicalPool_Update();int harmful=actor->rings<10||actor->blinkTimer>0||actor->state==Player_State_Hurt;
 EntityChemBubble*bubble=NULL;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++){EntityChemBubble*b=RSDK_GET_ENTITY(n,ChemBubble);if(b->classID==ChemBubble->classID&&b->parent==p){bubble=b;break;}}int moved=0;if(bubble){int x=bubble->position.x,y=bubble->position.y;translateItem((Entity*)p,fixed(16),fixed(16));moved=bubble->position.x==x+fixed(16)&&bubble->position.y==y+fixed(16);}
 desktopLevelObjectDelete((Entity*)p);destroyEntity(p);int clean=!bubble||bubble->classID==0;
 actor->position=(Vector2){fixed(50),fixed(50)};actor->state=Player_State_Static;int converted=1;
 for(int target=CHEMICALPOOL_GREEN;target<=CHEMICALPOOL_CYAN;target++){
 p=desktopChemCreate(400,400,CHEMICALPOOL_BLUE);DesktopCPZPreset*style=cpzPresetFor(Syringe->classID);int root=cpzPresetCreate(style,0,400,200);Entity*parent=RSDK_GET_ENTITY_GEN(root);
 if(refresh)refresh();for(int n=0;n<36;n++){EntityReagent*r=CREATE_ENTITY(Reagent,INT_TO_VOID(target),fixed(400),fixed(376));Desktop_CPZReagentChild(parent,r);SceneInfo->entity=(Entity*)r;Reagent_State_CheckPoolCollisions();desktopLevelObjectDelete((Entity*)r);destroyEntity(r);SceneInfo->entity=(Entity*)p;for(int tick=0;tick<5;tick++)ChemicalPool_Update();}converted&=p->type==target&&desktopChemicalOwned(p);desktopLevelObjectDelete((Entity*)p);destroyEntity(p);desktopLevelObjectDelete(parent);destroyEntity(parent);
 }
 editorPlace(8,5,320,400);editorFile(0);editorClearAll();editorFile(1);int restored=0;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++){EntityChemicalPool*b=RSDK_GET_ENTITY(n,ChemicalPool);if(b->classID==ChemicalPool->classID&&desktopChemicalOwned(b)&&b->type==CHEMICALPOOL_BLUE)restored++;}
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;Zone->timer=savedTimer;DebugMode->debugActive=savedDebug;editorMode=savedEditor;*actor=original;char line[200];snprintf(line,sizeof(line),"CPZ BLUE LIQUID passed=%d nativeDamage=%d nativeBubbles=%d moveBubbles=%d deleteBubbles=%d bothSyringeConversions=%d saveLoad=%d",harmful&&bubble&&moved&&clean&&converted&&restored==1,harmful,bubble!=NULL,moved,clean,converted,restored==1);logLine(line);clearItems();editorClearAll();resetPlayer();
}
static void cpzFixesFixture(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);player()->position=(Vector2){fixed(80),fixed(400)};player()->state=Player_State_Static;player()->blinkTimer=0;
 const int types[]={CHEMICALPOOL_BLUE,CHEMICALPOOL_CYAN,CHEMICALPOOL_GREEN};for(int n=0;n<3;n++)desktopChemCreate(240+n*300,440,types[n]);DesktopCPZPreset*style=cpzPresetFor(Syringe->classID);
 for(int color=0;color<2;color++)for(int v=0;v<style->count;v++)if(cpzPresetValue(style,v,"type",0)==(color?CHEMICALPOOL_GREEN:CHEMICALPOOL_CYAN)){cpzPresetCreate(style,v,540+color*300,280);break;}
 logLine("CPZ COLOR FIXTURE ready=1 nativeRGB=1 translucentLiquid=1");
}
static void debugCategoryFixture(int category){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);editorMode=0;if(!DebugMode->debugActive)toggleDebug();debugObserve();debugCategory=CLAMP(category,0,4);debugCategoryHeader=1;debugHintSeen=1;debugHintStart=frames;debugSelectFirst();player()->position=(Vector2){fixed(440),fixed(300)};DebugMode->itemType=0;logLine("DEBUG CATEGORY FIXTURE ready=1");
}

static void cpzSyringeColorChecks(void){
 clearItems();editorClearAll();resetPlayer();DesktopCPZPreset*style=cpzPresetFor(Syringe->classID);int tested=0,ok=1;
 for(int target=CHEMICALPOOL_GREEN;target<=CHEMICALPOOL_CYAN;target++)for(int v=0;v<style->count;v++)if(cpzPresetValue(style,v,"type",0)==target){int slot=cpzPresetCreate(style,v,400,200);EntitySyringe*s=RSDK_GET_ENTITY(slot,Syringe);int x=(s->position.x>>16)-ScreenInfo->position.x,y=(s->position.y>>16)+32-ScreenInfo->position.y,n=y*ScreenInfo->pitch+x;if(x>=0&&x<ScreenInfo->size.x&&y>=0&&y<ScreenInfo->size.y){ScreenInfo->frameBuffer[n]=0xF81F;int handled=Desktop_CPZSyringeLiquid(s);uint32 expected=0xC0000000|((((s->color>>16)&255)*192/255)<<16)|((((s->color>>8)&255)*192/255)<<8)|((s->color&255)*192/255);ok&=handled&&compositePixels[n]==expected;tested++;}desktopLevelObjectDelete((Entity*)s);destroyEntity(s);break;}
 char line[140];snprintf(line,sizeof(line),"CPZ SYRINGE COLORS passed=%d nativeRGBAndAlpha192=%d colorsChecked=%d",ok&&tested==2,ok,tested);logLine(line);clearItems();resetPlayer();
}


static void debugPlacementKeyChecks(void){
 clearItems();editorClearAll();resetPlayer();Entity*saved=SceneInfo->entity;int savedSlot=SceneInfo->entitySlot,id=DebugMode->itemID,variant=DebugMode->itemType,active=DebugMode->debugActive,ed=editorMode,last=debugLastActive;RSDKControllerState controls=ControllerInfo[CONT_P1];EntityDebugMode preview={0};preview.classID=DebugMode->classID;preview.position=(Vector2){fixed(400),fixed(240)};
 for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Ring->classID){DebugMode->itemID=n;break;}DebugMode->itemType=0;DebugMode->debugActive=debugLastActive=1;editorMode=0;SceneInfo->entity=(Entity*)&preview;memset(&ControllerInfo[CONT_P1],0,sizeof(controls));ControllerInfo[CONT_P1].keyY.press=true;Desktop_DebugInput();int rings=0;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)rings+=RSDK_GET_ENTITY_GEN(n)->classID==Ring->classID;int z=rings==1&&DebugMode->itemType==0;
 memset(&ControllerInfo[CONT_P1],0,sizeof(controls));ControllerInfo[CONT_P1].keyC.press=true;Desktop_DebugInput();rings=0;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)rings+=RSDK_GET_ENTITY_GEN(n)->classID==Ring->classID;int space=rings==2&&DebugMode->itemType==0;
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;DebugMode->itemID=id;DebugMode->itemType=variant;DebugMode->debugActive=active;editorMode=ed;debugLastActive=last;ControllerInfo[CONT_P1]=controls;char line[130];snprintf(line,sizeof(line),"DEBUG PLACEMENT KEYS passed=%d Zplaces=%d SpacePlaces=%d variantUnchanged=%d",z&&space,z,space,DebugMode->itemType==variant);logLine(line);clearItems();resetPlayer();
}

static void debugLegacyControlChecks(void){
 clearItems();editorClearAll();resetPlayer();Entity*saved=SceneInfo->entity;int savedSlot=SceneInfo->entitySlot,oldID=DebugMode->itemID,oldVariant=DebugMode->itemType,oldActive=DebugMode->debugActive,oldEditor=editorMode,oldLast=debugLastActive,oldCategory=debugCategory,oldHeader=debugCategoryHeader;RSDKControllerState controls=ControllerInfo[CONT_P1];InputState oldCategoryKey=debugCategoryKey;EntityDebugMode preview={0};preview.classID=DebugMode->classID;preview.position=(Vector2){fixed(400),fixed(240)};SceneInfo->entity=(Entity*)&preview;DebugMode->debugActive=debugLastActive=1;editorMode=debugCategory=0;memset(&debugCategoryKey,0,sizeof(debugCategoryKey));int spring=-1;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Spring->classID)spring=n;DebugMode->itemID=spring;DebugMode->itemType=0;
 memset(&ControllerInfo[CONT_P1],0,sizeof(controls));ControllerInfo[CONT_P1].keyB.press=true;Desktop_DebugInput();int styles=DebugMode->itemID==spring&&DebugMode->itemType==1;
 ControllerInfo[CONT_P1].keyA.down=true;Desktop_DebugInput();int reverseStyle=DebugMode->itemID==spring&&DebugMode->itemType==0;
 memset(&ControllerInfo[CONT_P1],0,sizeof(controls));ControllerInfo[CONT_P1].keyA.press=ControllerInfo[CONT_P1].keyA.down=true;Desktop_DebugInput();int next=DebugMode->itemID!=spring&&debugCategory==0;
 memset(&ControllerInfo[CONT_P1],0,sizeof(controls));ControllerInfo[CONT_P1].keyA.down=ControllerInfo[CONT_P1].keyY.press=true;Desktop_DebugInput();int reverse=DebugMode->itemID==spring;debugSelectStep(1);debugSelectStep(-1);int previous=DebugMode->itemID==spring;
 memset(&ControllerInfo[CONT_P1],0,sizeof(controls));debugCategoryKey.press=true;Desktop_DebugInput();int category=debugCategory==1;int view[DEBUGMODE_OBJECT_COUNT],count=debugCategoryView(view);category&=count&&DebugMode->itemID==view[0];debugCategoryKey.press=false;
 debugCategory=2;count=debugCategoryView(view);int zones=1,cpz=0,seenCPZ=0,afterCPZ=0,cater=0;for(int n=0;n<count;n++){int zone=debugItemZone(view[n]);if(n)zones&=zone>=debugItemZone(view[n-1]);if(zone==1){if(afterCPZ)zones=0;seenCPZ=1;cpz++;cater|=DebugMode->classIDs[view[n]]==CaterkillerJr->classID;}else if(seenCPZ)afterCPZ=1;char detail[180];snprintf(detail,sizeof(detail),"DEBUG ENEMY ORDER %d zone=%d %s",n,zone,itemName(view[n]));logLine(detail);}zones&=cpz==3&&cater&&count>0&&debugItemZone(view[0])==0;
 char line[200];snprintf(line,sizeof(line),"DEBUG LEGACY CONTROLS passed=%d Anext=%d Dprevious=%d Svariant=%d ASpawnPrevious=%d ASpreviousVariant=%d TabCategory=%d zoneOrder=%d CPZenemiesTogether=%d",styles&&reverseStyle&&next&&reverse&&previous&&category&&zones,next,previous,styles,reverse,reverseStyle,category,zones,cpz==3);logLine(line);
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;DebugMode->itemID=oldID;DebugMode->itemType=oldVariant;DebugMode->debugActive=oldActive;editorMode=oldEditor;debugLastActive=oldLast;debugCategory=oldCategory;debugCategoryHeader=oldHeader;debugCategoryKey=oldCategoryKey;ControllerInfo[CONT_P1]=controls;clearItems();resetPlayer();
}

static int debugMenuContains(HMENU menu,int command){for(int n=0;n<GetMenuItemCount(menu);n++){if(GetMenuItemID(menu,n)==command)return 1;HMENU child=GetSubMenu(menu,n);if(child&&debugMenuContains(child,command))return 1;}return 0;}
static void retiredTubeChecks(void){
 clearItems();editorClearAll();resetPlayer();int absent=1;for(int n=0;n<DebugMode->itemCount;n++)absent&=strstr(itemName(n),"Twisted")==NULL;for(int n=0;n<sizeof(cpzPresets)/sizeof(cpzPresets[0]);n++)absent&=strcmp(cpzPresets[n].name,"TwistedTubes")!=0;
 HMENU menu=buildSettingsMenu();int hidden=!debugMenuContains(menu,1439);DestroyMenu(menu);int(*native)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorRetiredTubeChecks");int legacy=native&&native();char line[160];snprintf(line,sizeof(line),"TWISTED TUBE REMOVAL passed=%d absentFromDebugAndSpawns=%d noBuilderOption=%d legacyActorsIgnored=%d",absent&&hidden&&legacy,absent,hidden,legacy);logLine(line);clearItems();editorClearAll();resetPlayer();
}

static void chemicalBallChecks(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);player()->position=(Vector2){fixed(40),fixed(40)};player()->state=Player_State_Static;DesktopCPZPreset*style=cpzPresetFor(ChemicalBall->classID);Entity*saved=SceneInfo->entity;int savedSlot=SceneInfo->entitySlot,savedTimer=Zone->timer,groups=1,motion=1,hold=1,moving=1,deletion=1,samples=0;
 for(int v=0;v<style->count;v++){
  int slot=cpzPresetCreate(style,v,400,400);EntityChemicalBall*p=RSDK_GET_ENTITY(slot,ChemicalBall);DesktopChemicalBalls*g=cpzChemicalGroups[slot];groups&=g&&g->count==4;if(!g)continue;
  for(int tick=0;tick<512;tick++){
   Zone->timer=tick;SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=slot;ChemicalBall_Update();for(int n=0;n<g->count;n++){hold&=abs(g->positions[n].x-p->startPos.x)<fixed(200)&&abs(g->positions[n].y-p->startPos.y)<fixed(200);int phase=(tick+g->offset[n])%(p->interval*(p->type?1:2));if(p->type&&phase>=98)continue;EntityChemicalBall native=*p;native.intervalOffset=g->offset[n];native.drawPos=native.startPos;SceneInfo->entity=(Entity*)&native;StateMachine_Run(native.state);motion&=native.drawPos.x==g->positions[n].x&&native.drawPos.y==g->positions[n].y;samples++;}SceneInfo->entity=(Entity*)p;
  }
  Vector2 before[4];memcpy(before,g->positions,sizeof(before));translateItem((Entity*)p,fixed(48),-fixed(16));for(int n=0;n<g->count;n++)moving&=g->positions[n].x==before[n].x+fixed(48)&&g->positions[n].y==before[n].y-fixed(16);desktopLevelObjectDelete((Entity*)p);destroyEntity(p);deletion&=cpzChemicalGroups[slot]==NULL;
 }
 Animator animator={0};RSDK.SetSpriteAnimation(ChemicalBall->aniFrames,0,&animator,true,0);int(*pixels)(const void*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_ChemicalBallCyclePixels"),(*palette)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_ApplyChemicalBallPalette");int cyclePixels=pixels?pixels(&animator):0,animated=0,restore=1;
 if(beginSpritePalette&&endSpritePalette&&palette){uint32 old=RSDK.GetPaletteEntry(0,141);int scoped=beginSpritePalette(&animator);if(scoped){int loaded=palette(0);uint32 first=RSDK.GetPaletteEntry(0,141);for(int tick=8;tick<=64;tick+=8){palette(tick);animated|=loaded&&first!=RSDK.GetPaletteEntry(0,141);}endSpritePalette();restore=RSDK.GetPaletteEntry(0,141)==old;}}
 int damage=1;int probe=cpzPresetCreate(style,0,400,400);EntityChemicalBall*hazard=RSDK_GET_ENTITY(probe,ChemicalBall);DesktopChemicalBalls*g=cpzChemicalGroups[probe];EntityPlayer original=*player();if(g){Zone->timer=40;SceneInfo->entity=(Entity*)hazard;Desktop_ChemicalBallUpdate(hazard);void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");if(refresh)refresh();for(int n=0;n<g->count;n++){EntityPlayer*a=player();*a=original;a->position=g->positions[n];a->state=Player_State_Air;a->interaction=true;a->rings=10;a->shield=SHIELD_NONE;a->blinkTimer=a->invincibleTimer=0;hazard->drawPos=g->positions[n];ChemicalBall_CheckHit();damage&=a->rings<10||a->blinkTimer>0||a->state==Player_State_Hurt;}}else damage=0;*player()=original;desktopLevelObjectDelete((Entity*)hazard);destroyEntity(hazard);
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;Zone->timer=savedTimer;char line[280];snprintf(line,sizeof(line),"CHEMICAL BALL GROUPS passed=%d nativeGroupVariants=%d fourBalls=%d nativeMotionSamples=%d exactPaths=%d boundedPause=%d moveTogether=%d deleteTogether=%d cyclePixels=%d paletteAnimated=%d paletteRestored=%d allFourDamage=%d",groups&&motion&&hold&&moving&&deletion&&cyclePixels>0&&animated&&restore&&damage,style->count,groups,samples,motion,hold,moving,deletion,cyclePixels,animated,restore,damage);logLine(line);clearItems();resetPlayer();
}
static void chemicalBallFixture(int vertical){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);player()->position=(Vector2){fixed(80),fixed(360)};player()->state=Player_State_Static;player()->blinkTimer=0;DesktopCPZPreset*style=cpzPresetFor(ChemicalBall->classID);for(int v=0;v<style->count;v++)if(cpzPresetValue(style,v,"type",0)==vertical){cpzPresetCreate(style,v,380,340);break;}logLine("CHEMICAL BALL FIXTURE nativeFourBallStream=1");
}

static void chemicalBallPicture(int vertical,int phase){chemicalBallFixture(vertical);Entity*saved=SceneInfo->entity;Zone->timer=phase;for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++){EntityChemicalBall*p=RSDK_GET_ENTITY(slot,ChemicalBall);if(p->classID==ChemicalBall->classID&&cpzOwns((Entity*)p)){SceneInfo->entity=(Entity*)p;Desktop_ChemicalBallUpdate(p);dragItemSlot=slot;dragItemClass=p->classID;break;}}SceneInfo->entity=saved;}

static void springboardOriginAudit(void){Animator a={0};int(*bottom)(const void*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SpriteOpaqueBottom");for(int frame=0;frame<4;frame++){RSDK.SetSpriteAnimation(Springboard->aniFrames,0,&a,true,frame);const SpriteFrame*f=nativeSpriteFrame(&a);if(f){char line[140];snprintf(line,sizeof(line),"SPRINGBOARD ORIGIN frame=%d pivotY=%d height=%d visibleBottom=%d",frame,f->pivotY,f->height,bottom?bottom(&a):-999);logLine(line);}}}

static void springboardFloorFixture(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);int floor=worldH-60;surfaceCount=1;surfaces[0]=(Surface){0,{0},0,floor,worldW,worldH,1};DesktopCPZPreset*style=cpzPresetFor(Springboard->classID);cpzPresetCreate(style,0,300,floor);player()->position=(Vector2){fixed(230),fixed(floor-20)};player()->state=Player_State_Static;player()->blinkTimer=0;testSurfaceEnabled=1;testTaskbar=1;testSurface=(RECT){0,floor,worldW,worldH};logLine("SPRINGBOARD FLOOR FIXTURE visibleBaseFlush=1");
}

static int previewFacingCapture;
static void facingCaptureDraw(Animator*a,Vector2*p,bool32 relative){if(previewFacingCapture<0&&SceneInfo->entity)previewFacingCapture=SceneInfo->entity->direction;}
static void debugFacingChecks(void){
 clearItems();editorClearAll();resetPlayer();Entity*saved=SceneInfo->entity;int savedSlot=SceneInfo->entitySlot,id=DebugMode->itemID,type=DebugMode->itemType,oldFacing=player()->direction;void(*draw)(Animator*,Vector2*,bool32)=RSDK.DrawSprite;int springs=1,spikes=1,enemies=1,presets=1,cases=0;
 EntityDebugMode cursor={0};cursor.classID=DebugMode->classID;cursor.drawFX=FX_FLIP;cursor.position=(Vector2){fixed(500),fixed(300)};
 for(int item=0;item<DebugMode->itemCount;item++){
  int cls=DebugMode->classIDs[item];if(cls!=Spring->classID&&cls!=Spikes->classID&&!debugEnemyEntry(item))continue;int variants=cls==Spring->classID?6:cls==Spikes->classID?4:1;
  for(int face=0;face<2;face++)for(int v=0;v<variants;v++){
   clearItems();cursor.direction=face;SceneInfo->entity=(Entity*)&cursor;DebugMode->itemID=item;DebugMode->itemType=v;previewFacingCapture=-1;RSDK.DrawSprite=facingCaptureDraw;StateMachine_Run(DebugMode->draw[item]);RSDK.DrawSprite=draw;desktopSpawnAllowed();desktopDebugSpawn(item);Entity*created=NULL;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)if(RSDK_GET_ENTITY_GEN(n)->classID==cls){created=RSDK_GET_ENTITY_GEN(n);break;}int valid=created!=NULL;
   if(cls==Spring->classID&&created){EntitySpring*s=(void*)created;valid&=s->direction==springFacing(v,face)&&s->direction==previewFacingCapture;if(v>=4)valid&=(face?s->velocity.x<0:s->velocity.x>0)&&s->velocity.y<0;else if(v>=2)valid&=face?s->velocity.x<0:s->velocity.x>0;else valid&=s->velocity.y<0;int direction=s->direction;player()->direction=face^1;valid&=s->direction==direction;springs&=valid;}
   else if(cls==Spikes->classID&&created){EntitySpikes*s=(void*)created;int sides[]={C_TOP,C_BOTTOM,C_RIGHT,C_LEFT};valid&=s->type==sides[spikeVariant(v,face)]&&s->direction==previewFacingCapture;spikes&=valid;}
   else if(created){int expected=FlasherMKII&&cls==FlasherMKII->classID?0:face;valid&=created->direction==expected;enemies&=valid;}
   cases++;
  }
 }
 for(int n=0;n<sizeof(cpzPresets)/sizeof(cpzPresets[0]);n++){DesktopCPZPreset*p=&cpzPresets[n];if(!p->mirrorable&&strcmp(p->name,"StickyPlatform"))continue;for(int face=0;face<2;face++){clearItems();cursor.direction=face;SceneInfo->entity=(Entity*)&cursor;int v=0;if(!strcmp(p->name,"StickyPlatform"))for(int k=0;k<p->count;k++)if(cpzPresetValue(p,k,"type",0)==2){v=k;break;}int slot=cpzPresetCreate(p,v,500,300);Entity*e=slot>=0?RSDK_GET_ENTITY_GEN(slot):NULL;int valid=e!=NULL;if(e&&p->mirrorable)valid&=e->direction==(cpzPresetValue(p,v,"direction",0)^face);if(e&&!strcmp(p->name,"StickyPlatform"))valid&=((EntityStickyPlatform*)e)->type==(cpzPresetValue(p,v,"type",0)^(face&&cpzPresetValue(p,v,"type",0)>=2))&&e->position.x==fixed(500)&&e->position.y==fixed(300);presets&=valid;cases++;}}
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;DebugMode->itemID=id;DebugMode->itemType=type;player()->direction=oldFacing;char line[180];snprintf(line,sizeof(line),"DEBUG FACING passed=%d cases=%d springsPreviewPhysicsAndPersistence=%d spikesPreviewCollision=%d enemies=%d mirroredNativePresets=%d",springs&&spikes&&enemies&&presets,cases,springs,spikes,enemies,presets);logLine(line);clearItems();resetPlayer();
}
static uint64_t chemicalFrameHash(void){uint64_t h=1469598103934665603ULL;for(int y=0;y<ScreenInfo->size.y;y++)for(int x=0;x<ScreenInfo->size.x;x++)h=(h^ScreenInfo->frameBuffer[y*ScreenInfo->pitch+x])*1099511628211ULL;return h;}
static int chemicalBluePixels(int left,int top,int right,int bottom){int count=0;for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){uint16 p=ScreenInfo->frameBuffer[y*ScreenInfo->pitch+x];count+=p!=0xF81F&&p!=0x03E0;}return count;}
static void chemicalMaskDraw(EntityChemicalBall*p,DesktopChemicalBalls*g,int x,int y,int tile){clearFrame();if(tile)for(int yy=160;yy<176;yy++)for(int xx=176;xx<192;xx++)ScreenInfo->frameBuffer[yy*ScreenInfo->pitch+xx]=0x03E0;for(int n=0;n<g->count;n++)g->positions[n]=(Vector2){fixed(x),fixed(y)};SceneInfo->entity=(Entity*)p;ChemicalBall_Draw();}
static void chemicalMaskChecks(void){
 void(*scope)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorRenderTestScope");if(scope)scope(1);
 clearItems();editorClearAll();resetPlayer();Entity*saved=SceneInfo->entity;int savedSlot=SceneInfo->entitySlot,oldTerrain=terrainVisible,oldSurfaces=surfaceCount,oldWater=builderWaterNativeCount,oldTimer=Zone->timer,oldID=DebugMode->itemID,oldType=DebugMode->itemType,oldEditor=editorMode;Surface savedSurfaces[256];memcpy(savedSurfaces,surfaces,sizeof(surfaces));surfaceCount=0;builderWaterNativeCount=0;terrainVisible=1;editorMode=0;
 int(*fixture)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorChemicalMaskFixture"),(*native)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorChemicalMaskChecks");int geometry=native&&native();if(fixture)fixture();DesktopCPZPreset*style=cpzPresetFor(ChemicalBall->classID);int slot=cpzPresetCreate(style,0,400,300);EntityChemicalBall*p=RSDK_GET_ENTITY(slot,ChemicalBall);DesktopChemicalBalls*g=cpzChemicalGroups[slot];
 chemicalMaskDraw(p,g,184,160,1);int floor=chemicalBluePixels(176,150,192,160)>0&&chemicalBluePixels(176,160,192,176)==0;chemicalMaskDraw(p,g,184,176,1);int ceiling=chemicalBluePixels(176,160,192,176)==0&&chemicalBluePixels(176,176,192,186)>0;chemicalMaskDraw(p,g,184,168,1);int buried=chemicalBluePixels(176,160,192,176)==0&&cpzChemicalPointHidden((Entity*)p,184,168);
 editorClearAll();terrainVisible=0;surfaceCount=1;surfaces[0]=(Surface){0,{0},200,200,240,240,0};chemicalMaskDraw(p,g,216,200,0);int windowFloor=chemicalBluePixels(208,190,224,200)>0&&chemicalBluePixels(208,200,224,210)==0;surfaces[0].t=160;surfaces[0].b=200;chemicalMaskDraw(p,g,216,200,0);int windowCeiling=chemicalBluePixels(208,190,224,200)==0&&chemicalBluePixels(208,200,224,210)>0;surfaces[0].t=180;surfaces[0].b=240;chemicalMaskDraw(p,g,216,216,0);int hidden=chemicalBluePixels(208,208,224,224)==0&&cpzChemicalPointHidden((Entity*)p,216,216);surfaceCount=0;chemicalMaskDraw(p,g,216,216,0);int open=chemicalBluePixels(208,208,224,224)>0;
 EntityDebugMode cursor={0};cursor.classID=DebugMode->classID;cursor.position=(Vector2){fixed(400),fixed(300)};cursor.drawFX=FX_FLIP;SceneInfo->entity=(Entity*)&cursor;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==ChemicalBall->classID)DebugMode->itemID=n;DebugMode->itemType=0;Zone->timer=0;clearFrame();cpzPresetPreview();uint64_t first=chemicalFrameHash();int previewVisible=chemicalBluePixels(250,100,550,400)>0;Zone->timer=80;clearFrame();cpzPresetPreview();int still=previewVisible&&first==chemicalFrameHash();
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;terrainVisible=oldTerrain;surfaceCount=oldSurfaces;memcpy(surfaces,savedSurfaces,sizeof(surfaces));builderWaterNativeCount=oldWater;Zone->timer=oldTimer;DebugMode->itemID=oldID;DebugMode->itemType=oldType;editorMode=oldEditor;char line[260];snprintf(line,sizeof(line),"CHEMICAL OCCLUSION passed=%d geometryUnchanged=%d tileFloor=%d tileCeiling=%d buried=%d windowFloor=%d windowCeiling=%d hiddenClickThrough=%d visibleInOpen=%d stillPreviewPixels=%d",geometry&&floor&&ceiling&&buried&&windowFloor&&windowCeiling&&hidden&&open&&still,geometry,floor,ceiling,buried,windowFloor,windowCeiling,hidden,open,still);logLine(line);clearItems();editorClearAll();resetPlayer();if(scope)scope(0);
}

static void debugFacingPicture(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);stopRandomSpawns(-1);terrainVisible=1;editorChangeAct(0);editorPlace(6,0,400,420);editorPlace(6,0,600,420);
 Entity*saved=SceneInfo->entity;EntityDebugMode cursor={0};cursor.classID=DebugMode->classID;cursor.drawFX=FX_FLIP;int id=DebugMode->itemID,type=DebugMode->itemType;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Spring->classID)DebugMode->itemID=n;DebugMode->itemType=4;
 for(int face=0;face<2;face++){cursor.direction=face;cursor.position=(Vector2){fixed(face?400:600),fixed(300)};int floor,angle;if(editorFloor(cursor.position.x>>16,300,500,0,&floor,&angle))cursor.position.y=fixed(floor-16);SceneInfo->entity=(Entity*)&cursor;desktopDebugSpawn(DebugMode->itemID);}
 DebugMode->itemID=id;DebugMode->itemType=type;SceneInfo->entity=saved;player()->position=(Vector2){fixed(240),fixed(360)};player()->state=Player_State_Static;player()->blinkTimer=0;logLine("FACING PICTURE upLeftAndUpRight=1");
}

static void chemicalOriginChecks(void){
 clearItems();editorClearAll();resetPlayer();DesktopCPZPreset*style=cpzPresetFor(ChemicalBall->classID);int fixedOrigin=1,dragged=1,paths=1,cases=0;int oldSlot=dragItemSlot,oldDX=itemDragDX,oldDY=itemDragDY;uint16 oldClass=dragItemClass;
 for(int v=0;v<style->count;v++){
  fixedOrigin&=cpzChemicalPlacementY(400,200)==210&&cpzChemicalPlacementY(400,201)==211&&cpzChemicalPlacementY(400,worldH-1)==worldH+9;
  int slot=cpzPresetCreate(style,v,400,worldH-1);EntityChemicalBall*p=RSDK_GET_ENTITY(slot,ChemicalBall);fixedOrigin&=p->startPos.y==fixed(worldH+9);
  Vector2 before=cpzChemicalGroups[slot]->positions[0];int oldY=p->position.y;dragItemSlot=slot;dragItemClass=p->classID;itemDragDX=itemDragDY=0;moveHeldItem(400,worldH+200);int expected=worldH+10-(p->type?72:0);dragged&=p->position.y==fixed(expected)&&p->startPos.y==fixed(worldH+10);paths&=cpzChemicalGroups[slot]->positions[0].y-before.y==p->position.y-oldY;
  moveHeldItem(400,210);dragged&=p->position.y==fixed(210);desktopLevelObjectDelete((Entity*)p);destroyEntity(p);cases++;
 }
 dragItemSlot=oldSlot;dragItemClass=oldClass;itemDragDX=oldDX;itemDragDY=oldDY;char line[200];snprintf(line,sizeof(line),"CHEMICAL ORIGIN passed=%d variants=%d fixedOffsetNoSnapping=%d dragBelowFloor=%d wholePathTranslated=%d",fixedOrigin&&dragged&&paths,cases,fixedOrigin,dragged,paths);logLine(line);clearItems();resetPlayer();
}

static void nativeTerrainChecks(void){
 clearItems();editorClearAll();resetPlayer();player()->position=(Vector2){fixed(40),fixed(40)};player()->state=Player_State_Static;
 int(*fixture)(int,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorTerrainFixture");int(*isolation)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorRuntimeIsolationChecks");int isolated=isolation&&isolation();int walls=1,collapse=1,helpers=1,layouts=1,children=0,cases=0;Entity*saved=SceneInfo->entity;int oldSlot=SceneInfo->entitySlot;
 for(int act=0;act<=5;act++)for(int kind=0;kind<5;kind++){
  clearItems();editorClearAll();int source=fixture?fixture(act,kind):0;if(!source)continue;cpzAdvancedTick();Entity*root=NULL;for(int n=0;n<cpzAdvancedCount;n++)if(cpzAdvanced[n].source==source&&cpzAdvanced[n].act==act){root=RSDK_GET_ENTITY_GEN(cpzAdvanced[n].slot);break;}if(!root){walls=collapse=helpers=0;continue;}cases++;SceneInfo->entity=root;SceneInfo->entitySlot=RSDK.GetEntitySlot(root);
  if(kind==0||kind==1){uint8*before=malloc(editorBytes);memcpy(before,editorData(),editorBytes);DesktopTerrainContext context=*terrainContextFor(root);int(*readTile)(int,int,int,int,int,int,int,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorRuntimeSourceTile");int original[256],tx,ty,w,h,layer;
   if(kind==0){EntityBreakableWall*b=(void*)root;w=b->size.x;h=b->size.y;layer=b->priority;tx=(b->position.x>>20)-w/2;ty=(b->position.y>>20)-h/2;}else{EntityCollapsingPlatform*b=(void*)root;w=b->size.x>>20;h=b->size.y>>20;layer=b->targetLayer;tx=(b->position.x>>20)-w/2;ty=(b->position.y>>20)-h/2;}
   editorFile(0);int present=0;for(int y=0;y<h;y++)for(int x=0;x<w;x++){int n=x+y*w;original[n]=Desktop_TerrainGetTile(root,layer,tx+x,ty+y);present+=original[n]!=65535;}
   if(kind==0)BreakableWall_Break((void*)root,FLIP_NONE);else{EntityCollapsingPlatform*b=(void*)root;b->collapseDelay=1;CollapsingPlatform_Update();}
   for(int tick=0;tick<180;tick++)for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++){EntityBreakableWall*b=RSDK_GET_ENTITY(slot,BreakableWall);if(b->classID==BreakableWall->classID&&terrainContextFor(b)&&b!=(void*)root){SceneInfo->entity=(Entity*)b;BreakableWall_Update();}}
   int removed=0;for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(original[x+y*w]!=65535)removed+=readTile(context.owner,context.act,context.dx,context.dy,layer==Zone->fgLayer[1],tx+x,ty+y,0)==65535;
   int ok=present>0&&removed==present;layouts&=!memcmp(before,editorData(),editorBytes);free(before);editorFile(1);cpzAdvancedTick();Entity*restored=NULL;for(int k=0;k<cpzAdvancedCount;k++)if(cpzAdvanced[k].source==source&&cpzAdvanced[k].act==act&&cpzAdvancedLive(&cpzAdvanced[k])){restored=RSDK_GET_ENTITY_GEN(cpzAdvanced[k].slot);break;}layouts&=restored!=NULL;if(restored)for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++)layouts&=Desktop_TerrainGetTile(restored,layer,tx+xx,ty+yy)==original[xx+yy*w];if(kind==0)walls&=ok;else collapse&=ok;children+=present;
  }else{
   EntityPlayer*a=player();a->state=Player_State_Air;a->position=root->position;a->interaction=true;a->onGround=false;void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");if(refresh)refresh();SceneInfo->entity=root;
   if(kind==2){a->collisionMode=CMODE_ROOF;ForceUnstick_Update();helpers&=a->collisionMode==CMODE_FLOOR;}else if(kind==3){InvisibleBlock_Update();helpers&=((EntityInvisibleBlock*)root)->hitbox.right>0;}else{SpinBooster_Update();helpers&=a->state==Player_State_TubeRoll||a->state==Player_State_TubeAirRoll;}
  }
 }
 SceneInfo->entity=saved;SceneInfo->entitySlot=oldSlot;clearItems();editorClearAll();resetPlayer();char line[220];snprintf(line,sizeof(line),"NATIVE TERRAIN passed=%d authoredCases=%d breakableTiles=%d collapseTiles=%d movementHelpers=%d savedGeometryIntact=%d nativeTileCount=%d overlapIsolation=%d",walls&&collapse&&helpers&&layouts&&isolated,cases,walls,collapse,helpers,layouts,children,isolated);logLine(line);
}

static void nativeTerrainPicture(int act,int kind,int broken){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);stopRandomSpawns(-1);terrainVisible=1;int(*fixture)(int,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorTerrainFixture");int source=fixture?fixture(act,kind):0;cpzAdvancedTick();Entity*saved=SceneInfo->entity;for(int n=0;n<cpzAdvancedCount;n++){CPZAdvancedObject*r=&cpzAdvanced[n];if(r->act!=act||r->source!=source)continue;Entity*e=RSDK_GET_ENTITY_GEN(r->slot);player()->position=(Vector2){e->position.x-fixed(110),e->position.y-fixed(30)};player()->state=Player_State_Static;if(broken){SceneInfo->entity=e;if(kind==0){BreakableWall_Break((void*)e,FLIP_NONE);destroyEntity(e);}else if(kind==1){((EntityCollapsingPlatform*)e)->collapseDelay=1;CollapsingPlatform_Update();}}break;}SceneInfo->entity=saved;player()->blinkTimer=0;logLine("NATIVE TERRAIN PICTURE ready=1");
}

static void greenHillChecks(void){
 clearItems();editorClearAll();resetPlayer();int motion=1,release=1,preview=1,variants=0;DesktopCPZPreset*zip=cpzPresetFor(ZipLine->classID);Entity*saved=SceneInfo->entity;int oldSlot=SceneInfo->entitySlot;EntityPlayer original[DESKTOP_ACTOR_COUNT];for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)original[n]=*RSDK_GET_ENTITY(n,Player);
 for(int v=0;zip&&v<zip->count;v++){
  int slot=cpzPresetCreate(zip,v,300,200);EntityZipLine*z=RSDK_GET_ENTITY(slot,ZipLine);if(slot<0){motion=0;continue;}SceneInfo->entity=(Entity*)z;SceneInfo->entitySlot=slot;Vector2 start=z->handlePos;z->groundVel=fixed(2);z->state=ZipLine_State_Moving;for(int tick=0;tick<8;tick++)ZipLine_Update();motion&=z->handlePos.x!=start.x||z->handlePos.y!=start.y;variants++;
  for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){EntityPlayer*a=RSDK_GET_ENTITY(n,Player);*a=original[0];a->sidekick=n!=0;a->interaction=true;a->state=Player_State_Air;a->tileCollisions=TILECOLLISION_DOWN;ZipLine_GrabHandle(a,n,Player_GetHitbox(a));}for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)release&=RSDK_GET_ENTITY(n,Player)->state==Player_State_Static;
  translateItem((Entity*)z,fixed(20),fixed(10));for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)release&=RSDK_GET_ENTITY(n,Player)->state!=Player_State_Static&&RSDK_GET_ENTITY(n,Player)->tileCollisions!=TILECOLLISION_NONE;desktopLevelObjectDelete((Entity*)z);destroyEntity(z);
 }
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)*RSDK_GET_ENTITY(n,Player)=original[n];SceneInfo->entity=saved;SceneInfo->entitySlot=oldSlot;char line[180];snprintf(line,sizeof(line),"GREEN HILL ZIPLINE passed=%d nativeVariants=%d nativeMotion=%d sixActorMoveDeleteRelease=%d",variants>0&&motion&&release,variants,motion,release);logLine(line);clearItems();editorClearAll();resetPlayer();
}
static void greenHillPicture(int variant){clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);terrainVisible=1;editorChangeAct(0);editorPlace(6,0,300,440);DesktopCPZPreset*zip=cpzPresetFor(ZipLine->classID);if(zip)cpzPresetCreate(zip,variant%zip->count,300,230);player()->position=(Vector2){fixed(240),fixed(350)};player()->state=Player_State_Static;player()->blinkTimer=0;logLine("GREEN HILL PICTURE ready=1");}

static void greenHillLogChecks(void){
 clearItems();editorClearAll();resetPlayer();removeOpponent();setBuddy(0);Entity*saved=SceneInfo->entity;int oldSlot=SceneInfo->entitySlot;int(*fixture)(int,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorTerrainFixture");int logs=1,rolls=1,cases=0;EntityPlayer original=*player();
 for(int act=0;act<2;act++)for(int kind=5;kind<=6;kind++){
  clearItems();editorClearAll();int source=fixture?fixture(act,kind):0;if(!source){logs=rolls=0;continue;}cpzAdvancedTick();Entity*root=NULL;for(int n=0;n<cpzAdvancedCount;n++)if(cpzAdvanced[n].act==act&&cpzAdvanced[n].source==source){root=RSDK_GET_ENTITY_GEN(cpzAdvanced[n].slot);break;}if(!root){logs=rolls=0;continue;}EntityPlayer*a=player();*a=original;a->state=Player_State_Air;a->position=root->position;a->interaction=true;a->onGround=false;a->invincibleTimer=0;a->blinkTimer=0;SceneInfo->entity=root;SceneInfo->entitySlot=RSDK.GetEntitySlot(root);void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");if(refresh)refresh();
  if(kind==5){ForceSpin_Update();rolls&=a->state==Player_State_TubeRoll||a->state==Player_State_TubeAirRoll;}else{a->shield=SHIELD_FIRE;a->position.y-=fixed(8);SpikeLog_Update();logs&=((EntitySpikeLog*)root)->state==SpikeLog_State_Burn;int fire=0;for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++)fire+=RSDK_GET_ENTITY_GEN(slot)->classID==BurningLog->classID;logs&=fire>0;}
  cases++;
 }
 *player()=original;SceneInfo->entity=saved;SceneInfo->entitySlot=oldSlot;clearItems();editorClearAll();resetPlayer();char line[160];snprintf(line,sizeof(line),"GREEN HILL TERRAIN passed=%d cases=%d fireShieldBurnsNativeLogs=%d forceRollControls=%d",logs&&rolls,cases,logs,rolls);logLine(line);
}
