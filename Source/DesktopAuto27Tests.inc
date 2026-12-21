// Native simulation, not synthetic button-only assertions.
static int auto27Age,auto27RestMask,auto27JumpMask,auto27MoveMask,auto27DeathMask,auto27Running,auto27LandMask,auto27LeaveMask;
static void auto27NaturalStart(void){
 if(autoActive())autoSet(0);removeBosses();editorClearAll();clearItems();resetPlayer();autoCount=5;autoSet(1);memset(autoObjects,0,sizeof(autoObjects));
 for(int s=0;s<5;s++){AutoRoamer*a=&autoActors[s];a->seed=12345+s*199;a->nextRest=frames+240+s*13;a->nextHop=frames+100+s*11;}
 auto27Age=auto27RestMask=auto27JumpMask=auto27MoveMask=auto27DeathMask=0;auto27Running=1;
}
static void auto27Observe(void){
 if(!auto27Running)return;auto27Age++;
 for(int s=0;s<autoCount;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);AutoRoamer*a=&autoActors[s];if(a->goal==AUTO_REST&&p->onGround&&abs(p->groundVel)<fixed(1))auto27RestMask|=1<<s;if(!p->onGround&&p->velocity.y<-fixed(2)&&p->animator.animationID==ANI_JUMP)auto27JumpMask|=1<<s;if(p->onGround&&abs(p->groundVel)>fixed(2))auto27MoveMask|=1<<s;if(a->dead)auto27DeathMask|=1<<s;}
 if(auto27Running==2){for(int s=0;s<autoCount;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->onGround&&abs(autoFoot(p)-(worldH-64))<=3&&(p->position.x>>16)>=260&&(p->position.x>>16)<500)auto27LandMask|=1<<s;if((auto27LandMask&(1<<s))&&p->onGround&&abs(autoFoot(p)-worldH)<=3)auto27LeaveMask|=1<<s;}}
 if(auto27Age>=900){char line[220];if(auto27Running==2)snprintf(line,sizeof(line),"AUTO27 TABS passed=%d landedMask=%d returnedToFloorMask=%d nativeJumpMask=%d deathMask=%d frames=%d",auto27LandMask==31&&auto27LeaveMask==31&&!auto27DeathMask,auto27LandMask,auto27LeaveMask,auto27JumpMask,auto27DeathMask,auto27Age);else snprintf(line,sizeof(line),"AUTO27 NATURAL passed=%d restMask=%d nativeJumpMask=%d runningMask=%d deathMask=%d frames=%d",auto27RestMask==31&&auto27JumpMask==31&&auto27MoveMask==31&&!auto27DeathMask,auto27RestMask,auto27JumpMask,auto27MoveMask,auto27DeathMask,auto27Age);logLine(line);if(auto27Running==2)testSurfaceEnabled=0;auto27Running=0;autoSet(0);}
}
static void auto27GrabChecks(void){
 if(autoActive())autoSet(0);removeBosses();clearItems();resetPlayer();int count=autoCount;autoCount=5;autoSet(1);int picked=1,held=1,released=1;Entity*context=SceneInfo->entity;
 for(int s=0;s<5;s++){
  EntityPlayer*p=RSDK_GET_ENTITY(s,Player);p->position=(Vector2){fixed(80+s*130),fixed(worldH-24)};p->visible=true;p->blinkTimer=0;p->inkEffect=INK_NONE;
 }
 for(int s=0;s<5;s++){
  EntityPlayer*p=RSDK_GET_ENTITY(s,Player);AutoRoamer*a=&autoActors[s];picked&=characterGrabTarget(p->position.x>>16,(p->position.y>>16)-5)==s;
  dragPlayerSlot=s;dragging=1;autoTick(1);SceneInfo->entity=(Entity*)p;autoStateInput();held&=a->held&&autoBefore(p)&&!p->left&&!p->right&&!p->jumpHold&&!p->jumpPress;
  dragging=0;throwCharacter(p,fixed(2),-fixed(3));autoTick(1);autoStateInput();released&=!a->held&&!a->manual&&a->resumeUntil>frames&&!p->left&&!p->right&&p->state==Player_State_Air&&p->velocity.y==-fixed(3);
 }
 SceneInfo->entity=context;autoSet(0);autoCount=count;char line[160];snprintf(line,sizeof(line),"AUTO27 GRAB passed=%d targetAllFive=%d heldInputSuspended=%d throwAndResume=%d",picked&&held&&released,picked,held,released);logLine(line);
}
static void auto27TabsStart(void){
 auto27NaturalStart();auto27Running=2;auto27LandMask=auto27LeaveMask=0;testSurfaceEnabled=1;testTaskbar=0;testSurface=(RECT){260,worldH-64,500,worldH};
 for(int s=0;s<5;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);p->position=(Vector2){fixed(s&1?600:140),fixed(worldH-20)};p->velocity=(Vector2){fixed(s&1?-6:6),0};p->groundVel=p->velocity.x;p->state=Player_State_Ground;p->onGround=true;AutoRoamer*a=&autoActors[s];a->until=0;a->nextDecision=0;a->nextRest=frames+1200;}
}
