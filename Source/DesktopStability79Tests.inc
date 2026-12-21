static int party79Fixture(void){
 removeBosses();removeOpponent();setBuddy(ID_TAILS);buddyControllerEnabled=buddyManual=1;resetPlayer();Player_ChangeCharacter(player(),ID_SONIC);
 spawnOpponent(3,300,540);spawnOpponent(5,400,540);spawnOpponent(4,500,540);
 for(int n=0;n<DESKTOP_REGULAR_OPPONENTS;n++)if(opponents[n].active)opponents[n].manual=1;
 buddyManual=1;controlledOpponentCoop=1;
 for(int i=0;i<DESKTOP_PARTY_COUNT;i++){EntityPlayer*p=RSDK_GET_ENTITY(i,Player);p->rings=99;p->blinkTimer=60000;p->interaction=true;p->visible=true;}
 return 1;
}
static int party79Verify(void){
 int count=0,distinct=1,auxDistinct=1;for(int i=0;i<DESKTOP_PARTY_COUNT;i++){EntityPlayer*p=RSDK_GET_ENTITY(i,Player);count+=p->classID==Player->classID;for(int j=0;j<i;j++)distinct&=p->characterID!=RSDK_GET_ENTITY(j,Player)->characterID;p->shield=SHIELD_BLUE;Player_ApplyShield(p);for(int j=0;j<i;j++)auxDistinct&=Desktop_PlayerAuxSlot(p,0)!=Desktop_PlayerAuxSlot(RSDK_GET_ENTITY(j,Player),0);}
 startBoss(5,0);EntityPlayer*enemy=RSDK_GET_ENTITY(boss.root,Player);int full=0;for(int i=0;i<DESKTOP_ACTOR_COUNT;i++)full+=RSDK_GET_ENTITY_GEN(i)->classID==Player->classID;
 int independent=boss.root==5&&!Desktop_IsControlled(enemy)&&enemy->stateInput==Desktop_OpponentInput;
 int saved=opponentIndex;opponentIndex=DESKTOP_REGULAR_OPPONENTS;bossOpponentLethal(enemy);for(int i=0;i<14;i++)bossOpponentTick(enemy);int phase=boss.phase==2&&enemy->rings==300;opponentIndex=saved;
 removeBosses();int retained=0;for(int i=0;i<DESKTOP_PARTY_COUNT;i++)retained+=RSDK_GET_ENTITY_GEN(i)->classID==Player->classID;
 char line[280];snprintf(line,sizeof(line),"PARTY79 characters=%d distinctFive=%d separateEffects=%d bossAndParty=%d cpuBoss=%d superPhase=%d partyRetained=%d",count,distinct,auxDistinct,full==6,independent,phase,retained==5);logLine(line);return 1;
}
static int ray79Fixture(void){
 removeBosses();removeOpponent();setBuddy(ID_RAY);buddyManual=1;spawnOpponent(5,300,300);int saved=opponentIndex;Entity*context=SceneInfo->entity;uint16 contextSlot=SceneInfo->entitySlot;int heard=0;
 for(int i=1;i<=2;i++){EntityPlayer*p=RSDK_GET_ENTITY(i,Player);p->underwater=false;p->isGhost=false;p->state=Player_State_Air;p->stateInput=Player_Input_P2_Player;p->interaction=true;p->onGround=false;p->jumpPress=true;p->jumpAbilityState=1;p->right=true;p->direction=FLIP_NONE;SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=i;Desktop_BeginPlayerPalette(p);Player_JumpAbility_Ray();Desktop_EndPlayerPalette(p);heard+=p->state==Player_State_RayGlide&&Player_SfxCheck_RayDive()&&Desktop_RaySfxLevel(0)==256;}
 RSDK_GET_ENTITY(1,Player)->state=Player_State_Air;int independent=Player_SfxCheck_RayDive();RSDK_GET_ENTITY(2,Player)->state=Player_State_Air;int stops=!Player_SfxCheck_RayDive();opponentIndex=saved;SceneInfo->entity=context;SceneInfo->entitySlot=contextSlot;char line[200];snprintf(line,sizeof(line),"RAY79 buddyAndOpponentSounds=%d independent=%d stopsWhenGlideEnds=%d",heard==2,independent,stops);logLine(line);return 1;
}
static int stress79Fixture(void){
 int kinds[]={2,3,4,5,10,11,12,14,15,16,17,18,19,20,21,22,24,25,26,30};int completed=0;
 for(int round=0;round<3;round++)for(int i=0;i<20;i++){removeBosses();resetPlayer();player()->rings=99;player()->blinkTimer=60000;startBoss(kinds[i],0);stabilityCheck("stress boss loaded");removeBosses();stabilityCheck("stress boss cleared");completed++;}
 void(*stats)(int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_MemoryStats");int memory[20]={0};if(stats)stats(memory);char mem[240];snprintf(mem,sizeof(mem),"MEMORY79 stageBytes=%d stageLimit=%d stageEntries=%d collections=%d sfxBytes=%d",memory[0],memory[1],memory[2],memory[3],memory[8]);logLine(mem);
 char line[120];snprintf(line,sizeof(line),"STABILITY79 bossLoadClearCycles=%d heapChecks=%d",completed,stabilityGuards());logLine(line);return 1;
}
static int native79Report(void){if(!nativeBossParent)return 1;char line[240];snprintf(line,sizeof(line),"NATIVE79 kind=%d size=%d,%d party=%d",nativeBossParent->kind,nativeBossParent->width,nativeBossParent->height,DESKTOP_PARTY_COUNT);logLine(line);for(int i=0;i<DESKTOP_PARTY_COUNT;i++){NativeBossPlayer*p=&nativeBossParent->players[i];snprintf(line,sizeof(line),"NATIVE79 slot=%d present=%d plane=%d pilot=%d dead=%d deathAge=%d visible=%d animation=%d clinging=%d",i,p->present,p->plane,p->pilot,p->dead,p->deathAge,p->visible,p->animation,p->clinging);logLine(line);}return 1;}
