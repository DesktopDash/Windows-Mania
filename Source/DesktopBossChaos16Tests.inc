static int chaos16Checks(void){
 int old=multipleBosses,oldFrames=frames;removeBosses();resetPlayer();multipleBosses=1;player()->invincibleTimer=60000;
 startBoss(8,0);startBoss(8,0);startBoss(8,0);int count=chaosCount==2;
 EntityGachapandora*main=RSDK_GET_ENTITY(bossSlot,Gachapandora);int mainLeft=Gachapandora->nextCapsuleL;
 EntityGachapandora*a=RSDK_GET_ENTITY(chaosBosses[0].slot,Gachapandora),*b=RSDK_GET_ENTITY(chaosBosses[1].slot,Gachapandora);
 ChaosScope c=chaosEnter((Entity*)a);int pointers=Gachapandora->eggman==a;Gachapandora->nextCapsuleL=1;chaosLeave(&c);
 int isolated=Gachapandora->eggman==main&&Gachapandora->nextCapsuleL==mainLeft;
 c=chaosEnter((Entity*)b);pointers&=Gachapandora->eggman==b;isolated&=Gachapandora->nextCapsuleL==3;chaosLeave(&c);
 c=chaosEnter((Entity*)a);isolated&=Gachapandora->nextCapsuleL==1;chaosLeave(&c);
 bossFinish();for(int n=0;n<240;n++){frames++;bossTick();}
 int retained=chaosCount==2&&a->classID==Gachapandora->classID&&b->classID==Gachapandora->classID&&a->health==9&&b->health==9;
 startBoss(8,0);int addAfterWin=chaosCount==3&&boss.finish>0;
 // An entity removed unexpectedly must not leave an encounter or track latched.
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(Gachapandora&&e->classID==Gachapandora->classID)destroyEntitySlot(s);}
 for(int n=0;n<360;n++){frames++;bossTick();}
 int released=!chaosCount&&!boss.kind&&bossMusicTrack==0;
 removeBosses();startBoss(3,0);startBoss(3,0);startBoss(3,0);int metals=chaosCount==2;
 int first=chaosBosses[0].slot,second=chaosBosses[1].slot;
 c=chaosEnter(RSDK_GET_ENTITY_GEN(first));startMetalChase();int firstWall=boss.root+2;Entity*wall=RSDK_GET_ENTITY_GEN(firstWall);Vector2 at=wall->position;chaosLeave(&c);
 c=chaosEnter(RSDK_GET_ENTITY_GEN(second));int separate=(!boss.phase)&&boss.root+2!=firstWall;startMetalChase();chaosLeave(&c);
 int walls=RSDK_GET_ENTITY_GEN(firstWall)->position.x==at.x&&RSDK_GET_ENTITY_GEN(firstWall)->position.y==at.y;
 removeBosses();startBoss(17,0);startBoss(17,0);c=chaosEnter(RSDK_GET_ENTITY_GEN(chaosBosses[0].slot));int transform=gigaMetalSlot;int distinct=transform!=chaosBosses[0].state.root&&RSDK_GET_ENTITY_GEN(transform)->classID==MetalSonic->classID;chaosLeave(&c);
 removeBosses();startBoss(5,0);startBoss(5,0);startBoss(5,0);int sonic=chaosCount==2&&chaosActor(RSDK_GET_ENTITY(chaosBosses[0].slot,Player))&&chaosBosses[0].slot!=chaosBosses[1].slot;removeBosses();
 int exclusive=1;for(int k=1;k<=BOSS_COUNT;k++){int tab=k==18||k==19||k==20||k==21||k==23||k==26||k==27||k==28||k==29||k==30;exclusive&=chaosEligible(k)!=tab;}
 frames=oldFrames;multipleBosses=old;resetPlayer();char line[300];snprintf(line,sizeof(line),"MULTIBOSS16 CHECK count=%d capsuleIsolation=%d rootPointers=%d livingCopiesRetained=%d missingBodiesReleaseMusic=%d metalCopies=%d metalStages=%d separateWalls=%d giantTransform=%d sonicCopies=%d allDesktopOnly=%d addAfterWin=%d",count,isolated,pointers,retained,released,metals,separate,walls,distinct,sonic,exclusive,addAfterWin);logLine(line);return 1;
}
static int chaosHealth(Entity*e,int kind){if(!e||!e->classID)return -1;switch(kind){case 8:return ((EntityGachapandora*)e)->health;case 3:return ((EntityMetalSonic*)e)->health;case 9:return ((EntityDERobot*)e)->health;case 10:return ((EntityHotaruHiWatt*)e)->health;case 17:return ((EntityGigaMetal*)e)->health;}return -1;}
static void chaosDetail(void){for(int id=0;id<=chaosHigh;id++){if(id&&!chaosBosses[id-1].used)continue;int slot=id?chaosBosses[id-1].slot:bossSlot;if(slot<2)continue;Entity*e=RSDK_GET_ENTITY_GEN(slot);ChaosScope c=chaosEnter(e);int rootOk=boss.kind!=8||Gachapandora->eggman==(EntityGachapandora*)e;char line[220];snprintf(line,sizeof(line),"MULTIBOSS DETAIL id=%d kind=%d root=%d class=%d phase=%d finish=%d health=%d contextRoot=%d",id,boss.kind,slot,e->classID,boss.phase,boss.finish,chaosHealth(e,boss.kind),rootOk);logLine(line);chaosLeave(&c);}}
static void chaosActivateTest(void){if(boss.kind==3)startMetalChase();if(boss.kind==17&&!boss.phase)gigaReveal();for(int id=1;id<=chaosHigh;id++){if(!chaosBosses[id-1].used)continue;ChaosScope c=chaosEnter(RSDK_GET_ENTITY_GEN(chaosBosses[id-1].slot));if(boss.kind==3)startMetalChase();if(boss.kind==17&&!boss.phase)gigaReveal();chaosLeave(&c);}}
