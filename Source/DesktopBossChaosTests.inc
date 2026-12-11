static int chaosChecks(void){
 int old=multipleBosses;removeBosses();resetPlayer();player()->blinkTimer=60000;multipleBosses=0;
 startBoss(1,0);startBoss(1,0);int off=!chaosCount;multipleBosses=1;int primary=bossSlot;
 for(int n=0;n<3;n++)startBoss(1,0);
 int repeated=chaosCount==3&&bossSlot==primary&&RSDK_GET_ENTITY_GEN(primary)->classID==SilverSonic->classID;
 EntitySilverSonic*extra=RSDK_GET_ENTITY(chaosBosses[0].slot,SilverSonic);Desktop_SilverDefeated(extra);
 int defeat=chaosBosses[0].state.defeated==1&&boss.defeated==0&&bossSlot==primary;
 startBoss(2,0);startBoss(9,0);int mixed=chaosCount==5&&boss.kind==1;
 int id=chaosHigh,root=chaosBosses[id-1].state.root;EntityDERobot*robot=RSDK_GET_ENTITY(root,DERobot);
 int linked=robot->classID==DERobot->classID&&robot->eggman&&robot->head&&chaosOwnerOf((Entity*)robot)==id;
 Vector2 at=robot->position;itemDragDX=itemDragDY=0;bossMoveHeld((Entity*)robot,(at.x>>16)+16,at.y>>16);
 int drag=robot->position.x==at.x+fixed(16)&&boss.kind==1;
 // Reusing an extra's freed slot for an ordinary object must release ownership.
 Entity*e=(Entity*)extra;int reused=RSDK.GetEntitySlot(e);destroyEntitySlot(reused);Entity*newEntity=(Entity*)CREATE_ENTITY(Ring,NULL,fixed(80),fixed(80));
 int reuse=chaosOwnerOf(newEntity)==0;
 removeBosses();int clear=chaosCount==0&&!boss.kind&&RSDK.CreateEntity!=chaosCreate;
 startBoss(1,0);startBoss(1,0);startBoss(18,0);int arena=!chaosCount&&boss.kind==18;startBoss(1,0);arena&=!chaosCount&&boss.kind==1;
 startBoss(1,0);setBossRush(1);int rush=!chaosCount&&bossRush==1;startBoss(1,0);int manual=!chaosCount&&bossRush==0;startBoss(1,0);bossPlayerDied();int death=!chaosCount&&!boss.kind;
 startBoss(1,0);startBoss(1,0);settingsCommand(25210,(POINT){0,0});int disable=!multipleBosses&&!chaosCount&&!boss.kind;removeBosses();multipleBosses=old;resetPlayer();
 char line[300];snprintf(line,sizeof(line),"MULTIBOSS CHECK off=%d repeated=%d defeatIsolation=%d mixed=%d linked=%d drag=%d reusedSlot=%d clear=%d arenaExclusive=%d rush=%d manualAfterRush=%d death=%d disable=%d",off,repeated,defeat,mixed,linked,drag,reuse,clear,arena,rush,manual,death,disable);logLine(line);return 1;
}
