static int lift31Running,lift31Age,lift31Carrier,lift31Rider,lift31Flight,lift31Grab,lift31Released,lift31MinY,lift31Floor,lift31Dead;
static void lift31Start(int carrier,int rider,int character){
 if(autoActive())autoSet(0);removeBosses();editorClearAll();clearItems();resetPlayer();autoCount=5;for(int s=0;s<5;s++)autoCharacters[s]=ID_SONIC;autoCharacters[carrier]=ID_TAILS;autoCharacters[rider]=character;autoSet(1);memset(autoObjects,0,sizeof(autoObjects));
 for(int s=0;s<5;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);p->position=(Vector2){fixed(s==carrier?200:s==rider?222:500+s*45),fixed(worldH-20)};p->state=Player_State_Ground;p->onGround=true;p->velocity=(Vector2){0,0};p->groundVel=0;p->direction=FLIP_NONE;RSDK.SetSpriteAnimation(p->aniFrames,ANI_IDLE,&p->animator,true,0);AutoRoamer*a=&autoActors[s];a->goal=AUTO_REST;a->until=a->nextDecision=a->nextRest=a->nextSocial=a->liftNext=frames+2000;}
 autoLiftBegin(carrier,rider);lift31Carrier=carrier;lift31Rider=rider;lift31Running=1;lift31Age=lift31Flight=lift31Grab=lift31Released=lift31Floor=lift31Dead=0;lift31MinY=worldH;
}
static void lift31Observe(void){
 if(!lift31Running)return;lift31Age++;EntityPlayer*p=RSDK_GET_ENTITY(lift31Carrier,Player),*q=RSDK_GET_ENTITY(lift31Rider,Player);lift31Flight|=p->state==Player_State_TailsFlight;lift31Grab|=q->state==Player_State_FlyCarried;lift31Released|=lift31Grab&&q->state!=Player_State_FlyCarried;lift31MinY=MIN(lift31MinY,q->position.y>>16);lift31Floor|=lift31Released&&q->onGround&&autoFoot(q)<=worldH+1;lift31Dead|=autoActors[lift31Carrier].dead||autoActors[lift31Rider].dead;
 if(lift31Age%30==0){char line[250];snprintf(line,sizeof(line),"LIFT31 TRACE age=%d carrier=%d,%d flight=%d rider=%d,%d grab=%d roles=%d/%d jumps=%d/%d riding=%d",lift31Age,p->position.x>>16,p->position.y>>16,p->state==Player_State_TailsFlight,q->position.x>>16,q->position.y>>16,q->state==Player_State_FlyCarried,autoActors[lift31Carrier].liftRole,autoActors[lift31Rider].liftRole,autoActors[lift31Carrier].liftJumped,autoActors[lift31Rider].liftJumped,autoActors[lift31Carrier].liftRiding);logLine(line);}
 if(lift31Age>=600||lift31Floor){char line[230];snprintf(line,sizeof(line),"LIFT31 passed=%d carrierSlot=%d riderSlot=%d character=%d nativeFlight=%d nativeGrab=%d nativeRelease=%d safeLanding=%d raised=%d death=%d frames=%d",lift31Flight&&lift31Grab&&lift31Released&&lift31Floor&&lift31MinY<worldH-90&&!lift31Dead,lift31Carrier,lift31Rider,q->characterID,lift31Flight,lift31Grab,lift31Released,lift31Floor,worldH-lift31MinY,lift31Dead,lift31Age);logLine(line);lift31Running=0;autoSet(0);}
}
static void lift31Checks(void){
 if(autoActive())autoSet(0);removeBosses();resetPlayer();autoCount=3;autoCharacters[0]=ID_SONIC;autoCharacters[1]=ID_TAILS;autoCharacters[2]=ID_KNUCKLES;autoSet(1);autoLiftBegin(1,2);EntityPlayer*p=RSDK_GET_ENTITY(1,Player),*q=RSDK_GET_ENTITY(2,Player);int paired=Desktop_FlightPassenger(p)==q&&Desktop_FlightCarrier(q)==p&&Desktop_FlightPassenger(player())==player();autoActors[2].manual=1;autoLiftTick();int manual=!autoActors[1].liftRole&&!autoActors[2].liftRole&&Desktop_FlightCarrier(q)==q;autoActors[2].manual=0;autoLiftBegin(1,2);autoActors[1].held=1;autoLiftTick();int held=!autoActors[1].liftRole&&!autoActors[2].liftRole;autoActors[1].held=0;autoLiftBegin(1,2);frames=MAX(frames,1);autoActors[2].liftUntil=frames;autoLiftTick();int timeout=!autoActors[1].liftRole&&!autoActors[2].liftRole&&autoActors[1].liftNext>frames;autoSet(0);int normal=Desktop_FlightPassenger(RSDK_GET_ENTITY(1,Player))==player()&&Desktop_FlightCarrier(player())==RSDK_GET_ENTITY(1,Player);
 char line[190];snprintf(line,sizeof(line),"LIFT31 CHECKS passed=%d independentPair=%d manualPriority=%d mousePriority=%d timeoutCooldown=%d ordinaryCarryPreserved=%d",paired&&manual&&held&&timeout&&normal,paired,manual,held,timeout,normal);logLine(line);
}
static void idle31Checks(void){
 if(autoActive())autoSet(0);removeBosses();resetPlayer();autoCount=3;autoSet(1);int oldDebug=DebugMode->debugActive,oldEditor=editorMode,oldPause=autoPaused;DebugMode->debugActive=editorMode=autoPaused=0;
 EntityPlayer*p=player();AutoRoamer*a=&autoActors[0];autoManualActivity(p,a,1);for(int i=0;i<599;i++)autoManualActivity(p,a,0);int before=a->manual&&a->manualIdle==599;autoManualActivity(p,a,0);int timeout=!a->manual&&a->manualIdle==0;
 autoManualActivity(p,a,1);a->manualIdle=590;DebugMode->debugActive=1;for(int i=0;i<700;i++)autoManualActivity(p,a,0);int debug=a->manual&&a->manualIdle==590;DebugMode->debugActive=0;editorMode=1;for(int i=0;i<700;i++)autoManualActivity(p,a,0);int editor=a->manual&&a->manualIdle==590;editorMode=0;autoPaused=1;autoManualActivity(p,a,0);int paused=a->manual&&a->manualIdle==590;autoPaused=0;
 autoManualActivity(p,a,1);int reset=a->manualIdle==0;for(int i=0;i<600;i++)autoManualActivity(p,a,1);int held=a->manual&&a->manualIdle==0;
 AutoRoamer*b=&autoActors[2];b->manual=1;b->manualIdle=599;autoManualActivity(RSDK_GET_ENTITY(2,Player),b,0);int separate=!b->manual&&a->manual;DebugMode->debugActive=oldDebug;editorMode=oldEditor;autoPaused=oldPause;autoSet(0);
 char line[210];snprintf(line,sizeof(line),"IDLE31 passed=%d before10s=%d resumeAt10s=%d suspendDebug=%d suspendBuilder=%d suspendPause=%d activityResets=%d heldInput=%d independentSlots=%d",before&&timeout&&debug&&editor&&paused&&reset&&held&&separate,before,timeout,debug,editor,paused,reset,held,separate);logLine(line);
}

static int menu31StartFrame;static Vector2 menu31StartPosition;
static void menu31Checks(void){
 if(autoActive())autoSet(0);removeBosses();clearItems();editorClearAll();resetPlayer();autoCount=2;autoCharacters[0]=ID_SONIC;autoCharacters[1]=ID_TAILS;autoSet(1);autoPauseUnfocused=0;
 for(int s=0;s<2;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);p->position=(Vector2){fixed(100+s*90),fixed(worldH-20)};p->state=Player_State_Ground;p->onGround=true;p->velocity=(Vector2){0,0};p->groundVel=0;AutoRoamer*a=&autoActors[s];a->goal=AUTO_WANDER;a->x=600;a->y=worldH-20;a->until=a->nextDecision=a->nextRest=a->liftNext=frames+1200;}
 menu31StartFrame=frames;menu31StartPosition=player()->position;autoActors[1].manual=1;autoActors[1].manualIdle=117;PostMessageA(overlay,WM_APP+577,0,0);
}
static void menu31Run(void){
 int beforeIdle=autoActors[1].manualIdle;
 testPersistentMenu=1;testMenuExit=3;testMenuStep=0;SetTimer(overlay,25001,75,NULL);menu();int moved=abs(player()->position.x-menu31StartPosition.x)>fixed(12),idle=autoActors[1].manual&&autoActors[1].manualIdle==beforeIdle;char line[190];snprintf(line,sizeof(line),"MENU31 passed=%d nativeMenuSimulation=%d autoContinues=%d inactivitySuspended=%d frames=%d",frames>menu31StartFrame&&moved&&idle,frames>menu31StartFrame,moved,idle,frames-menu31StartFrame);logLine(line);autoSet(0);
}
