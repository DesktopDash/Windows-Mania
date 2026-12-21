// Exercise both actual rolling attacks on all four surfaces, not just room return.
static int shinobi87(void){
 Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;
 for(int count=2;count<=5;count+=3)for(int dir=0;dir<2;dir++){
  removeBosses();removeOpponent();setBuddy(0);resetPlayer();if(count==5)party79Fixture();else{setBuddy(ID_TAILS);buddyManual=1;}
  startBoss(30,0);EntityPhantomEgg*h=RSDK_GET_ENTITY(boss.root,PhantomEgg);h->visible=false;h->state=StateMachine_None;Desktop_PhantomPocket(1);
  EntityPhantomShinobi*g=RSDK_GET_ENTITY(phantomPocketRoot,PhantomShinobi);g->direction=dir;
  int modes[2]={0,0},fins=0,returned=phantomReturnCount,alive=1,minY=INT_MAX,maxY=INT_MIN;
  for(int t=0;t<6000&&phantomPocket>=0;t++){
   if(t==450)coopDeath(player());
   for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!phantomCrew[s]||coopDead[s])continue;p->stateInput=StateMachine_None;p->blinkTimer=p->invincibleTimer=60000;p->rings=999;p->left=p->right=p->up=p->down=p->jumpPress=p->jumpHold=false;SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=s;Player_Update();alive&=!p->deathType;}
   phantomTestStep();if(g->classID!=PhantomShinobi->classID)break;
   if(g->state==PhantomShinobi_State_Moving&&g->onGround&&g->attackCount<2){modes[g->attackCount]|=1<<g->collisionMode;int y=(g->position.y>>16)-phantomOffsetY;minY=MIN(minY,y);maxY=MAX(maxY,y);}
   if(g->state==PhantomShinobi_State_ExtendFins)fins|=1<<g->attackCount;
  }
  char msg[240];snprintf(msg,sizeof(msg),"SHINOBI87 players=%d startDirection=%d firstSurfaces=%d secondSurfaces=%d bothFinAttacks=%d returned=%d survivorsAlive=%d verticalSpan=%d",count,dir,modes[0],modes[1],fins==3,phantomReturnCount>returned,alive,maxY-minY);logLine(msg);
 }
 removeBosses();removeOpponent();setBuddy(0);resetPlayer();SceneInfo->entity=saved;SceneInfo->entitySlot=slot;return 1;
}
