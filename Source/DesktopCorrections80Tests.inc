static int corrections80Fixture(void){
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;int oldCoop=controlledOpponentCoop,oldRespawn=controlledOpponentRespawn,oldPeel=peelout;
 removeBosses();removeOpponent();setBuddy(ID_SONIC);buddyManual=1;resetPlayer();spawnOpponent(1,500,300);int oi=opponentIndexFor(RSDK_GET_ENTITY(2,Player));opponents[oi].manual=1;controlledOpponentCoop=controlledOpponentRespawn=1;
 int abilities=1;for(int on=0;on<2;on++){peelout=on;for(int i=0;i<3;i++){EntityPlayer*p=RSDK_GET_ENTITY(i,Player);Player_ChangeCharacter(p,ID_SONIC);p->interaction=true;p->deathType=0;p->state=Player_State_Ground;Desktop_BeforePlayer(p);abilities&=p->statePeelout==(on?Player_Action_Peelout:StateMachine_None);}}
 startBoss(18,0);bossRush=1;coopCollect();EntityPlayer*b=RSDK_GET_ENTITY(2,Player);b->deathType=PLAYER_DEATH_DIE_USESFX;coopDeath(b);int waits=coopDead[2];bossFinish();int revived=!coopDead[2]&&!opponents[oi].waitingRespawn&&b->rings==(controlledOpponentMonitors?5:3)&&b->interaction;removeBosses();
 startBoss(30,0);int returns=1,grabs=1,fade=1,smoke=1;EntityPhantomEgg*h=RSDK_GET_ENTITY(boss.root,PhantomEgg);h->state=StateMachine_None;h->visible=false;
 for(int cycle=0;cycle<8;cycle++){
  for(int i=0;i<3;i++){EntityPlayer*p=RSDK_GET_ENTITY(i,Player);p->interaction=true;p->deathType=0;p->state=Player_State_Air;p->blinkTimer=60000;}
  Desktop_PhantomPocket(cycle%4);for(int t=0;t<25;t++){bossWindowAge=t;for(int i=0;i<3;i++)bossWindowPlayerBefore(RSDK_GET_ENTITY(i,Player));}
  for(int i=0;i<3;i++)PhantomHand->grabbedPlayers[i]=true;
  Desktop_PhantomReturn();for(int t=0;t<24;t++){phantomTick();if(t==11)fade&=player()->alpha==127;}
  for(int i=0;i<3;i++){EntityPlayer*p=RSDK_GET_ENTITY(i,Player);returns&=p->interaction&&!PhantomHand->grabbedPlayers[i]&&p->state==Player_State_Air;}
  SceneInfo->entity=(Entity*)h;SceneInfo->entitySlot=boss.root;EntityPhantomHand*hand=CREATE_ENTITY(PhantomHand,h,player()->position.x,player()->position.y);hand->parent=(Entity*)h;hand->state=PhantomHand_State_TryGrabPlayers;hand->active=ACTIVE_NORMAL;SceneInfo->entity=(Entity*)hand;SceneInfo->entitySlot=RSDK.GetEntitySlot(hand);PhantomHand_Update();grabs&=hand->state==PhantomHand_State_GrabbedPlayer;destroyEntity(hand);
 }
 Desktop_PhantomPocket(0);EntityPhantomGunner*g=RSDK_GET_ENTITY(phantomPocketRoot,PhantomGunner);SceneInfo->entity=(Entity*)g;SceneInfo->entitySlot=phantomPocketRoot;g->position=(Vector2){fixed(bossWindowRect.right+100),fixed(bossWindowRect.top)};bossWindowCreating++;PhantomGunner_SpawnDust();bossWindowCreating--;int count=0;for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(e->classID==Dust->classID&&bossWindowFx[s]==Dust->classID)count++;}smoke=count>=4;removeBosses();
 char line[240];snprintf(line,sizeof(line),"CORRECTIONS80 abilityToggle=%d waitsDuringRushBoss=%d coopRevivesBetween=%d repeatReturns=%d repeatGrabs=%d fadeEveryTick=%d offscreenSmokeOwned=%d",abilities,waits,revived,returns,grabs,fade,smoke);logLine(line);
 removeOpponent();setBuddy(0);controlledOpponentCoop=oldCoop;controlledOpponentRespawn=oldRespawn;peelout=oldPeel;resetPlayer();SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;return 1;
}
