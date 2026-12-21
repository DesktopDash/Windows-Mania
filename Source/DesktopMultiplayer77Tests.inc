static int event77Seen;
static void event77Callback(void){event77Seen|=1<<GenericTrigger->playerID;}
static int multiplayer77Interactions(void){
 removeBosses();removeOpponent();setBuddy(ID_TAILS);buddyManual=1;resetPlayer();spawnOpponent(3,300,540);for(int oi=0;oi<DESKTOP_OPPONENT_CAPACITY;oi++)if(opponents[oi].active)opponents[oi].manual=1;buddyControllerEnabled=buddyManual=1;
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
 bossLoad("GenericTrigger","GHZ");StateMachine(previous)=GenericTrigger->callbacks[0];GenericTrigger->callbacks[0]=event77Callback;event77Seen=0;
 EntityGenericTrigger trigger={0};trigger.hitbox=(Hitbox){-24,-24,24,24};trigger.position=(Vector2){fixed(400),fixed(300)};
 int expected=0;
 for(int slot=0;slot<4;slot++){
  EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);if(p->classID!=Player->classID)continue;expected|=1<<slot;
  for(int n=0;n<4;n++)if(RSDK_GET_ENTITY(n,Player)->classID==Player->classID)RSDK_GET_ENTITY(n,Player)->position=(Vector2){fixed(800+n*80),fixed(300)};
  p->position=trigger.position;p->interaction=true;p->state=Player_State_Air;p->deathType=0;
  bossTestRefresh();SceneInfo->entity=(Entity*)&trigger;GenericTrigger_Update();
 }
 GenericTrigger->callbacks[0]=previous;SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;
 int events=event77Seen==expected;startBoss(4,0);int frozen=0,visibleBlocks=0;Entity*shinobi=RSDK_GET_ENTITY_GEN(boss.root);
 for(int slot=0;slot<4;slot++){
  EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);if(p->classID!=Player->classID)continue;
  p->position=(Vector2){fixed(240+slot*160),fixed(400)};p->state=Player_State_Air;p->onGround=false;p->velocity=(Vector2){0,0};p->shield=SHIELD_NONE;p->invincibleTimer=p->blinkTimer=0;
  SceneInfo->entity=shinobi;Ice_FreezePlayer(p);SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=slot;Desktop_BeforePlayer(p);
  EntityIce*ice=p->abilityPtrs[1];if(p->state==Ice_PlayerState_Frozen&&!p->visible)frozen++;
  if(ice&&ice->classID==Ice->classID&&ice->state==Ice_State_PlayerBlock){SceneInfo->entity=(Entity*)ice;Ice_Update();visibleBlocks+=ice->visible&&ice->blockAnimator.frameCount>0&&ice->contentsAnimator.frameCount>0;}
 }
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;
 char line[200];snprintf(line,sizeof(line),"MULTIPLAYER77 triggerMask=%d expectedMask=%d allHumanEvents=%d\nICE77 frozenPlayers=%d visibleNativeBlocks=%d",event77Seen,expected,events,frozen,visibleBlocks);logLine(line);return 1;
}
