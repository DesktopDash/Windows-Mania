// Exercise retail board input and consecutive arena handoffs, including a
// previous return fade that has not yet had a player update.
static int multiplayer76Fixture(void){
 removeBosses();removeOpponent();setBuddy(ID_TAILS);buddyManual=1;resetPlayer();
 spawnOpponent(3,300,540);for(int oi=0;oi<DESKTOP_OPPONENT_CAPACITY;oi++)if(opponents[oi].active)opponents[oi].manual=1;buddyControllerEnabled=buddyManual=1;
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
 int routing=1,aiUntouched=1,slots=0,transitions=1;
 startBoss(21,0);
 for(int slot=0;slot<4;slot++){
  EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);if(p->classID!=Player->classID)continue;
  puyoSelected=slot;slots++;
  memset(&ControllerInfo[CONT_P1],0,sizeof(RSDKControllerState));memset(&buddyInput,0,sizeof(buddyInput));
  for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)memset(&opponents[n].input,0,sizeof(RSDKControllerState));
  int oi=opponentIndexFor(p);RSDKControllerState*c=oi>=0?&opponents[oi].input:slot==0?&ControllerInfo[CONT_P1]:&buddyInput;
  c->keyRight.down=true;c->keyC.press=true;
  EntityPuyoBean bean={0};bean.controllerID=CONT_P1;SceneInfo->entity=(Entity*)&bean;
  PuyoBean_Input_Player();routing&=bean.right&&!bean.left&&bean.rotateRight;
  c->keyRight.down=false;c->keyC.press=false;ControllerInfo[CONT_P1].keyLeft.down=slot!=0;
  PuyoBean_Input_Player();routing&=!bean.right&&!bean.rotateRight&&(slot==0||!bean.left);
  bean.controllerID=CONT_P2;aiUntouched&=!Desktop_PuyoInput(&bean);
 }
 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;removeBosses();
 for(int pass=0;pass<12;pass++){
  startBoss(18,0);bossWindowAge=24;
  for(int slot=0;slot<4;slot++)if(bossWindowParty[slot].present)bossWindowPlayerBefore(RSDK_GET_ENTITY(slot,Player));
  removeBosses(); // Leaves the normal desktop return fade at alpha zero.
  startBoss(19,0);bossWindowAge=24;
  for(int slot=0;slot<4;slot++)if(bossWindowParty[slot].present){EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);bossWindowPlayerBefore(p);transitions&=p->visible&&p->alpha==255&&p->inkEffect==INK_NONE&&!bossReturnFade[slot]&&p->interaction;}
  removeBosses();
 }
 char line[220];snprintf(line,sizeof(line),"MULTIPLAYER76 realPuyoInput=%d testedPlayers=%d enemyBoardUntouched=%d consecutiveArenaFades=%d transitions=12",routing,slots,aiUntouched,transitions);logLine(line);
 removeOpponent();setBuddy(0);resetPlayer();return 1;
}
