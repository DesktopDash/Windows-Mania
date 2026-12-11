// Knuckles' separate four-segment ground encounter, with its native assembly,
// wobble, bouncing and rolling detached segments, and full destruction sequence.
static int dbCenter,dbFloor,dbStarter,dbJump[DESKTOP_ACTOR_COUNT],dbBallFade[ENTITY_COUNT];
static int dbEntity(Entity*e){return chaosSame(e)&&boss.kind==24&&e&&e->classID&&((DBTower&&e->classID==DBTower->classID)||(Button&&e->classID==Button->classID&&RSDK.GetEntitySlot(e)==dbStarter));}
static void dbClear(void){for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++)if(uberFx[s]&&RSDK_GET_ENTITY_GEN(s)->classID==uberFx[s])destroyEntitySlot(s);memset(uberFx,0,sizeof(uberFx));if(DBTower)DBTower->defeated=false;}
static void dbShift(int dx,int dy){
 dbCenter+=dx>>16;dbFloor+=dy>>16;arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!dbEntity(e))continue;e->position.x+=dx;e->position.y+=dy;if(e->classID==DBTower->classID){EntityDBTower*h=(EntityDBTower*)e;h->originPos.x+=dx;h->originPos.y+=dy;for(int n=0;n<4;n++){h->bodyPositions[n].x+=dx;h->bodyPositions[n].y+=dy;}}}
}
static void dbActivate(void){
 if(boss.kind!=24||boss.phase)return;boss.phase=1;boss.entryTicks=0;destroyEntitySlot(dbStarter);EntityDBTower*h=RSDK_GET_ENTITY(boss.root,DBTower);h->active=ACTIVE_NORMAL;h->visible=true;h->connectedSegmentCount=1;h->segmentOffsetY=fixed(54);h->timer=0;h->state=DBTower_State_HandleBoss;RSDK.PlaySfx(DBTower->sfxAssemble,false,255);bossTheme(1);logLine("DBTOWER native ground Caterkiller assembly started");
}
static void dbTick(void){
 if(boss.kind!=24)return;if(boss.phase){boss.entryTicks=MIN(24,boss.entryTicks+1);return;}
 Hitbox box={-24,-8,24,8};EntityButton*b=RSDK_GET_ENTITY(dbStarter,Button);for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p))continue;if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)dbJump[s]=1;if(dbJump[s]&&Player_CheckCollisionPlatform(p,b,&box)){dbActivate();break;}}
}
static void spawnDBTowerBoss(void){
 if(!bossLoad("DBTower","MSZ")||!bossLoad("Button","MSZ")||!bossLoad("FXFade","MSZ")){removeBosses();return;}
 int base=bossBlock(2);if(base<0){removeBosses();return;}boss.base=boss.root=bossSlot=base;dbStarter=base+1;dbCenter=wx((mainMonitor.left+mainMonitor.right)/2);dbFloor=bossFloor(dbCenter);arenaLockLeft=dbCenter-212;arenaLockRight=dbCenter+212;arenaLockTop=MAX(wy(mainMonitor.top),dbFloor-288);arenaLockBottom=dbFloor;
 RSDK.ResetEntitySlot(base,DBTower->classID,NULL);EntityDBTower*h=RSDK_GET_ENTITY(base,DBTower);h->position=h->originPos=(Vector2){fixed(dbCenter+148),fixed(dbFloor-27)};h->bodyPositions[0]=h->position;for(int n=1;n<4;n++)h->bodyPositions[n]=(Vector2){h->position.x,fixed(worldH+256)};h->state=StateMachine_None;h->visible=false;h->active=ACTIVE_NEVER;h->isPermanent=true;DBTower->defeated=false;
 memset(dbBallFade,0,sizeof(dbBallFade));dbActivate();
}
int Desktop_DBTowerUpdate(EntityDBTower*h){
 if(!ready||boss.kind!=24)return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;bool32 clock=SceneInfo->timeEnabled;Desktop_BossPalette(1);
 if(h->state==DBTower_State_Finish){DBTower_Explode();h->position.y+=h->velocity.y;h->velocity.y+=0x3800;h->bodyPositions[0].y=h->position.y;if(h->position.y>fixed(worldH+64)){DBTower->defeated=true;destroyEntity(h);if(!boss.finish)bossFinish();}}
 else {StateMachine_Run(h->state);EntityDBTower*root=RSDK_GET_ENTITY(boss.root,DBTower);if(RSDK.GetEntitySlot(h)!=boss.root&&(boss.finish||root->state==DBTower_State_Destroyed||root->state==DBTower_State_Finish)){int s=RSDK.GetEntitySlot(h),age=++dbBallFade[s];h->inkEffect=INK_ALPHA;h->alpha=MAX(0,255-age*255/48);if(age>=48||(h->position.x>>16)<-64||(h->position.x>>16)>worldW+64)destroyEntity(h);}}
 Desktop_BossPalette(0);SceneInfo->timeEnabled=clock;return 1;
}
