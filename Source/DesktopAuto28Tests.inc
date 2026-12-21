static int auto28ChargeKind,auto28ChargeSeen,auto28ChargeReleased,auto28SavedPeel;
static int auto28Running,auto28Age,auto28AbilityMask,auto28RayDown,auto28RayUp,auto28RayRise,auto28Deaths,auto28FlightRise,auto28Climb,auto28Land;
static void auto28AbilityStart(void){
 if(autoActive())autoSet(0);removeBosses();clearItems();editorClearAll();resetPlayer();autoCount=5;for(int s=0;s<5;s++)autoCharacters[s]=1<<s;autoSet(1);memset(autoObjects,0,sizeof(autoObjects));
 auto28Age=auto28AbilityMask=auto28RayDown=auto28RayUp=auto28RayRise=auto28Deaths=auto28FlightRise=auto28Climb=auto28Land=0;auto28Running=1;
 for(int s=0;s<5;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);AutoRoamer*a=&autoActors[s];p->position=(Vector2){fixed(80+s*140),fixed(worldH-20)};p->state=Player_State_Ground;p->onGround=true;p->groundVel=0;p->velocity=(Vector2){0,0};p->blinkTimer=0;a->goal=AUTO_PLATFORM;a->target=-1;a->x=(p->position.x>>16)+50;a->y=worldH-160;a->until=frames+600;a->nextDecision=frames+600;a->nextRest=frames+1200;a->nextAbility=0;a->behavior=0;a->airPlan=0;}
 logLine("AUTO28 ABILITIES started=1");
}
static void auto28Observe(void){
 if(!auto28Running)return;auto28Age++;
 if(auto28Running==3){EntityPlayer*p=player();auto28ChargeSeen|=auto28ChargeKind? p->state==Player_State_Peelout:p->state==Player_State_Spindash;auto28ChargeReleased|=auto28ChargeSeen&&p->onGround&&abs(p->groundVel)>fixed(5)&&p->state!=Player_State_Peelout&&p->state!=Player_State_Spindash;if(auto28Age>=180){char line[140];snprintf(line,sizeof(line),"AUTO28 CHARGE passed=%d peelout=%d nativeCharge=%d nativeRelease=%d",auto28ChargeSeen&&auto28ChargeReleased,auto28ChargeKind,auto28ChargeSeen,auto28ChargeReleased);logLine(line);auto28Running=0;autoSet(0);peelout=auto28SavedPeel;applyAbilities();}return;}

 for(int s=0;s<autoCount;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);auto28Deaths|=autoActors[s].dead!=0;
  if(auto28Running==2){auto28Climb|=p->state==Player_State_KnuxWallClimb;auto28Land|=p->onGround&&abs(autoFoot(p)-(worldH-160))<3&&(p->position.x>>16)>=260&&(p->position.x>>16)<500;}
  if(s==0&&p->state==Player_State_DropDash)auto28AbilityMask|=1;
  if(s==1&&p->state==Player_State_TailsFlight){auto28AbilityMask|=2;auto28FlightRise|=(p->position.y>>16)<worldH-130;}
  if(s==2&&(p->state==Player_State_KnuxGlideLeft||p->state==Player_State_KnuxGlideRight))auto28AbilityMask|=4;
  if(s==2&&p->state==Player_State_KnuxWallClimb)auto28Climb=1;
  if(s==3&&p->state==Player_State_MightyHammerDrop)auto28AbilityMask|=8;
  if(s==4&&p->state==Player_State_RayGlide){auto28AbilityMask|=16;auto28RayDown|=p->animator.animationID==ANI_FLY_DOWN;auto28RayUp|=p->animator.animationID==ANI_FLY_UP;auto28RayRise|=auto28RayDown&&p->velocity.y<-0x10000;}
 }
 if(auto28Age%60==0){char line[190];snprintf(line,sizeof(line),"AUTO28 TRACE age=%d mask=%d tailsRise=%d rayDown=%d rayUp=%d rayRise=%d",auto28Age,auto28AbilityMask,auto28FlightRise,auto28RayDown,auto28RayUp,auto28RayRise);logLine(line);}
 if(auto28Age>=600){char line[240];if(auto28Running==2){snprintf(line,sizeof(line),"AUTO28 WINDOW passed=%d character=%d landed=%d nativeClimb=%d deaths=%d frames=%d",auto28Land&&!auto28Deaths&&(player()->characterID!=ID_KNUCKLES||auto28Climb),player()->characterID,auto28Land,auto28Climb,auto28Deaths,auto28Age);testSurfaceEnabled=0;}else snprintf(line,sizeof(line),"AUTO28 ABILITIES passed=%d nativeAbilityMask=%d tailsRise=%d rayDive=%d raySwoop=%d rayGainsHeight=%d deaths=%d frames=%d",auto28AbilityMask==31&&auto28FlightRise&&auto28RayDown&&auto28RayUp&&auto28RayRise&&!auto28Deaths,auto28AbilityMask,auto28FlightRise,auto28RayDown,auto28RayUp,auto28RayRise,auto28Deaths,auto28Age);logLine(line);auto28Running=0;autoSet(0);}
}
static void auto28Checks(void){
 if(autoActive())autoSet(0);removeBosses();clearItems();resetPlayer();autoCount=2;autoSet(1);EntityPlayer*p=player(),*q=RSDK_GET_ENTITY(1,Player);AutoRoamer*a=&autoActors[0],*b=&autoActors[1];Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=0;p->position=(Vector2){fixed(150),fixed(worldH-20)};q->position=(Vector2){fixed(210),fixed(worldH-20)};p->onGround=q->onGround=true;p->state=q->state=Player_State_Ground;p->groundVel=q->groundVel=0;p->velocity=q->velocity=(Vector2){0,0};p->blinkTimer=q->blinkTimer=0;
 a->goal=AUTO_WANDER;a->x=400;a->y=worldH-20;a->behavior=0;p->groundVel=p->velocity.x=fixed(4);a->cruise=fixed(3);autoDrive(p,a);int coast=!p->left&&!p->right&&p->velocity.x==fixed(4);p->groundVel=p->velocity.x=0;
 autoBeginBehavior(a,AUTO_DO_LOOK,100);autoDrive(p,a);int look=p->up&&!p->jumpPress;autoBeginBehavior(a,AUTO_DO_DUCK,100);autoDrive(p,a);int duck=p->down&&!p->jumpPress;
 autoBeginBehavior(a,AUTO_DO_SOCIAL_DUCK,120);autoBeginBehavior(b,AUTO_DO_SOCIAL_DUCK,120);a->partner=1;b->partner=0;p->direction=FLIP_NONE;q->direction=FLIP_X;autoDrive(p,a);int together=p->down;SceneInfo->entity=(Entity*)q;autoDrive(q,b);together&=q->down;
 b->manual=1;SceneInfo->entity=(Entity*)p;autoDrive(p,a);int manual=!a->behavior;b->manual=0;
 autoBeginBehavior(a,AUTO_DO_LOOK,120);EntityMotobug*enemy=CREATE_ENTITY(Motobug,NULL,p->position.x+fixed(40),p->position.y);int e=RSDK.GetEntitySlot(enemy);autoObjects[e%512]=(AutoObject){e,Motobug->classID,AUTO_ENEMY};autoDrive(p,a);int interrupt=!a->behavior;clearItems();memset(autoObjects,0,sizeof(autoObjects));
 int rings=p->rings+q->rings,shields=p->shield+q->shield;int hurt=autoPlayHurt(q,p)&&q->state==Player_State_Hurt&&q->rings+p->rings==rings&&q->shield+p->shield==shields;
 autoCancelBehavior(a);a->manual=1;memset(&a->input,0,sizeof(a->input));a->input.keyLeft.down=1;autoStateInput();int priority=p->left&&!p->right&&!a->behavior;SceneInfo->entity=saved;SceneInfo->entitySlot=slot;autoSet(0);char line[220];snprintf(line,sizeof(line),"AUTO28 CHECKS passed=%d nativeCoast=%d look=%d crouch=%d pairedDuck=%d partnerTakeover=%d dangerInterrupt=%d noRingLossHurt=%d manualPriority=%d",coast&&look&&duck&&together&&manual&&interrupt&&hurt&&priority,coast,look,duck,together,manual,interrupt,hurt,priority);logLine(line);
}
static void auto28WindowStart(int character){
 if(autoActive())autoSet(0);removeBosses();editorClearAll();clearItems();resetPlayer();autoCount=1;autoCharacters[0]=character;autoSet(1);memset(autoObjects,0,sizeof(autoObjects));
 testSurfaceEnabled=1;testTaskbar=0;testSurface=(RECT){260,worldH-160,500,worldH};auto28Age=auto28Climb=auto28Land=auto28Deaths=auto28AbilityMask=0;auto28Running=2;
 EntityPlayer*p=player();p->position=(Vector2){fixed(140),fixed(worldH-20)};p->state=Player_State_Ground;p->onGround=true;p->velocity=(Vector2){0,0};p->groundVel=0;AutoRoamer*a=&autoActors[0];a->goal=AUTO_PLATFORM;a->target=-1;a->x=340;a->y=worldH-160;a->until=frames+900;a->nextDecision=frames+12;a->nextRest=frames+1200;a->nextAbility=0;
}

static void auto28Picture(void){auto28AbilityStart();woodrowRecordIndex=0;woodrowRecordRemaining=1;spzPictureDelay=42;spzRecordMode=1;debugPreviewCapture=0;logLine("SPZ1 RECORD started=1");}

static void auto28ChargeStart(int peel){
 if(autoActive())autoSet(0);removeBosses();editorClearAll();clearItems();resetPlayer();auto28SavedPeel=peelout;peelout=peel!=0;applyAbilities();autoCount=1;autoCharacters[0]=ID_SONIC;autoSet(1);
 EntityPlayer*p=player();p->position=(Vector2){fixed(150),fixed(worldH-20)};p->state=Player_State_Ground;p->onGround=true;p->direction=FLIP_NONE;p->velocity=(Vector2){0,0};p->groundVel=0;AutoRoamer*a=&autoActors[0];a->goal=AUTO_WANDER;a->x=400;a->y=worldH-20;a->nextDecision=frames+300;a->nextRest=frames+600;a->until=frames+600;autoBeginBehavior(a,peel?AUTO_DO_PEEL:AUTO_DO_SPIN,100);auto28Running=3;auto28Age=auto28ChargeSeen=auto28ChargeReleased=0;auto28ChargeKind=peel!=0;
}
