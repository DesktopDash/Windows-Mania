// Retail Tornado controls, Magician's hat trick and the ten-segment aerial boss.
static int uberCenter,uberTop,uberPlane,uberMystic,uberAge,uberExit,uberFlash,uberJump[DESKTOP_ACTOR_COUNT];
static Vector2 uberViewPosition,uberViewSize,uberViewCenter;
static int uberCrew[DESKTOP_ACTOR_COUNT],uberCrewDraw[DESKTOP_ACTOR_COUNT];
static uint16 uberFx[ENTITY_COUNT];
int Desktop_UberActive(void){return ready&&boss.kind==23;}
Entity*Desktop_UberOwnFx(Entity*e){if(bossWindowKind==boss.kind&&bossWindowKind&&e)bossWindowFx[RSDK.GetEntitySlot(e)]=e->classID;if((Desktop_UberActive()||(ready&&(boss.kind==24||boss.kind==30)))&&e)uberFx[RSDK.GetEntitySlot(e)]=e->classID;return e;}
static int uberEntity(Entity*e){
 if(!Desktop_UberActive()||!e||!e->classID)return 0;
 return (UberCaterkiller&&e->classID==UberCaterkiller->classID)||(Tornado&&e->classID==Tornado->classID)||(Hatterkiller&&e->classID==Hatterkiller->classID)||(HeavyMystic&&e->classID==HeavyMystic->classID);
}
static void uberView(int begin){
 if(begin){uberViewPosition=ScreenInfo->position;uberViewSize=ScreenInfo->size;uberViewCenter=ScreenInfo->center;ScreenInfo->position=(Vector2){uberCenter-212,uberTop};ScreenInfo->size=(Vector2){424,240};ScreenInfo->center=(Vector2){212,120};}
 else{ScreenInfo->position=uberViewPosition;ScreenInfo->size=uberViewSize;ScreenInfo->center=uberViewCenter;}
}
int Desktop_UberClip(int scale){return Desktop_UberActive()?MIN(worldH,uberTop+((scale-256)>>1)+160):MIN(((scale-256)>>1)+160,ScreenInfo->size.y);}
EntityPlayer*Desktop_TornadoPilot(void){
 if(nativeBossMode())return nativeBossPlanePilot((EntityTornado*)SceneInfo->entity);
 if(Desktop_UberActive()){EntityPlayer*pick=coopLeader();if(combatAlive(pick))return pick;for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(uberCrew[s]&&combatAlive(p))return p;}}
 return player();
}
static void uberRelease(void){
 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!uberCrew[s]||p->classID!=Player->classID)continue;uberCrew[s]=0;p->drawGroup=uberCrewDraw[s];if(p->deathType||coopDead[s])continue;
  int x=CLAMP(uberCenter+(s*32)-48,wx(mainMonitor.left)+24,wx(mainMonitor.right)-24);Hitbox*b=Player_GetHitbox(p);p->position=(Vector2){fixed(x),fixed(bossFloor(x)-(b?b->bottom:20))};p->velocity=(Vector2){0,0};p->groundVel=0;p->angle=p->rotation=p->collisionMode=0;p->nextAirState=p->nextGroundState=StateMachine_None;p->onGround=true;p->state=Player_State_Ground;p->visible=p->interaction=true;p->jumpHold=p->jumpPress=false;RSDK.SetSpriteAnimation(p->aniFrames,ANI_IDLE,&p->animator,true,0);
 }
}
static void uberClear(void){nativeBossClose();uberRelease();for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++)if(uberFx[s]&&RSDK_GET_ENTITY_GEN(s)->classID==uberFx[s])destroyEntitySlot(s);memset(uberFx,0,sizeof(uberFx));uberFlash=uberExit=0;if(TornadoPath){TornadoPath->camera=NULL;TornadoPath->moveVel=(Vector2){0,0};TornadoPath->hitboxID=0;}if(HeavyMystic)HeavyMystic->curtainLinePos=0;if(UberCaterkiller)UberCaterkiller->defeated=false;}
static void uberShift(int dx,int dy){
 uberCenter+=dx>>16;uberTop+=dy>>16;arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!uberEntity(e))continue;e->position.x+=dx;e->position.y+=dy;
  if(e->classID==UberCaterkiller->classID){EntityUberCaterkiller*h=(EntityUberCaterkiller*)e;for(int n=0;n<10;n++){h->bodyPositions[n].x+=dx;h->bodyPositions[n].y+=dy;}if(h->targetBodyPos)h->targetBodyPos+=dx;}
  else if(e->classID==HeavyMystic->classID){EntityHeavyMystic*h=(EntityHeavyMystic*)e;h->targetPos.x+=dx;h->targetPos.y+=dy;}
  else if(e->classID==Hatterkiller->classID){EntityHatterkiller*h=(EntityHatterkiller*)e;for(int n=0;n<10;n++){h->bodyPositions[n].x+=dx;h->bodyPositions[n].y+=dy;}}
  else if(e->classID==Tornado->classID){EntityTornado*t=(EntityTornado*)e;t->movePos.x+=dx;t->movePos.y+=dy;t->storeY+=dy;}
 }
}
static void uberActivate(void){
 if(!Desktop_UberActive()||boss.phase)return;boss.phase=1;boss.entryTicks=uberAge=uberExit=uberFlash=0;
 // The retail approach has already activated a checkpoint. Its flag enables
 // the hat-created worm's transformation instead of ordinary badnik cleanup.
 HeavyMystic->curtainLinePos=1;
 EntityTornado*t=RSDK_GET_ENTITY(uberPlane,Tornado);t->state=Tornado_State_PlayerControlled;t->turnAngle=32;t->mode=TORNADO_MODE_IDLE;t->isStood=true;
 Hitbox*wing=RSDK.GetHitbox(&t->animatorTornado,0);for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!combatAlive(p)|| (s&&!p->sidekick&&!Desktop_IsControlled(p)))continue;uberCrew[s]=1;uberCrewDraw[s]=p->drawGroup;p->velocity=(Vector2){0,0};p->groundVel=0;p->onGround=true;p->state=Player_State_Ground;p->nextAirState=p->nextGroundState=StateMachine_None;p->angle=p->rotation=p->collisionMode=0;p->position=(Vector2){t->position.x+fixed(16+s*8),t->position.y+fixed((wing?wing->top:-16)-Player_GetHitbox(p)->bottom)};}
 EntityHeavyMystic*m=RSDK_GET_ENTITY(uberMystic,HeavyMystic);m->visible=true;m->active=ACTIVE_NORMAL;m->state=HeavyMystic_StateMischief_EnterMystic;m->position=(Vector2){fixed(arenaLockLeft+48),fixed(uberTop+192)};m->targetPos=(Vector2){m->position.x,fixed(uberTop+40)};m->velocity=(Vector2){fixed(2),0};m->timer=60;
 bossTheme(1);logLine("UBER Tornado boarded; native Magician entrance and hat transformation starting");
}
static void uberTick(void){
 if(nativeBossParentActive()){nativeBossTick();return;}if(!Desktop_UberActive())return;if(uberFlash>0)uberFlash--;
 if(!boss.phase){EntityTornado*t=RSDK_GET_ENTITY(uberPlane,Tornado);Hitbox*b=RSDK.GetHitbox(&t->animatorTornado,0);for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p))continue;if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)uberJump[s]=1;if(b&&uberJump[s]&&Player_CheckCollisionPlatform(p,t,b)){uberActivate();break;}}return;}
 uberAge++;boss.entryTicks=MIN(24,boss.entryTicks+1);
 EntityTornado*t=RSDK_GET_ENTITY(uberPlane,Tornado);
 if(uberAge<=60){int target=fixed(uberTop+156),dy=CLAMP(target-t->position.y,-fixed(4),fixed(4));t->position.y+=dy;for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(uberCrew[s]&&combatAlive(p)&&p->onGround)p->position.y+=dy;}}
 if(UberCaterkiller->defeated&&!uberExit){uberExit=1;uberFlash=24;uberRelease();t->state=Tornado_State_FlyAway_Right;logLine("UBER all segments destroyed; Tornado departure and desktop handoff");}
 if(uberExit){uberExit++;if(!boss.finish&&((t->position.y>>16)<-64||(t->position.x>>16)>worldW+128)){t->visible=false;bossFinish();}}
}
static int uberPlayerMove(EntityPlayer*p,Hitbox*outer,Hitbox*inner){
 if(!Desktop_UberActive()||!boss.phase||uberExit)return 0;int s=RSDK.GetEntitySlot(p);if(s<0||s>=DESKTOP_PARTY_COUNT||!uberCrew[s]||coopDead[s])return 0;
 EntityTornado*t=RSDK_GET_ENTITY(uberPlane,Tornado);Hitbox*wing=RSDK.GetHitbox(&t->animatorTornado,0);int bottom=outer?outer->bottom:20,left=outer?outer->left:-10,right=outer?outer->right:10;
 if(p->onGround){p->velocity.x=p->groundVel;p->velocity.y=0;}
 int oldFoot=p->position.y+fixed(bottom),x=p->position.x+p->velocity.x,y=p->position.y+p->velocity.y;
 p->onGround=false;p->collisionMode=p->angle=p->rotation=0;
 if(wing&&p->velocity.y>=0){int top=t->position.y+fixed(wing->top),lx=t->position.x+fixed(wing->left),rx=t->position.x+fixed(wing->right);if(x+fixed(right)>=lx&&x+fixed(left)<=rx&&oldFoot<=top+fixed(8)&&y+fixed(bottom)>=top-fixed(8)){y=top-fixed(bottom);p->onGround=true;p->velocity.y=0;p->groundVel=p->velocity.x;p->flailing=false;}}
 p->position.x=CLAMP(x,fixed(arenaLockLeft+12-left),fixed(arenaLockRight-12-right));p->position.y=y;if(y>fixed(uberTop+272))p->deathType=PLAYER_DEATH_DIE_USESFX;return 1;
}
static void spawnUberBoss(void){
 const char*names[]={"TornadoPath","Tornado","UberCaterkiller","HeavyMystic","Hatterkiller","FXSpinRay","FXFade"};for(int n=0;n<7;n++)if(!bossLoad(names[n],"MSZ")){removeBosses();return;}
 int base=bossBlock(2);if(base<0){removeBosses();return;}boss.base=base;uberPlane=boss.root=bossSlot=base;uberMystic=base+1;uberCenter=wx((mainMonitor.left+mainMonitor.right)/2);uberTop=MAX(wy(mainMonitor.top)+16,bossFloor(uberCenter)-320);arenaLockLeft=uberCenter-212;arenaLockRight=uberCenter+212;arenaLockTop=uberTop;arenaLockBottom=uberTop+240;
 TornadoPath->camera=NULL;TornadoPath->moveVel=(Vector2){0,0};TornadoPath->hitboxID=0;HeavyMystic->curtainLinePos=0;UberCaterkiller->defeated=false;memset(uberCrew,0,sizeof(uberCrew));memset(uberJump,0,sizeof(uberJump));memset(uberFx,0,sizeof(uberFx));
 RSDK.ResetEntitySlot(uberPlane,Tornado->classID,NULL);EntityTornado*t=RSDK_GET_ENTITY(uberPlane,Tornado);t->position=(Vector2){fixed(uberCenter-30),fixed(bossFloor(uberCenter)-28)};t->movePos=t->position;t->turnAngle=32;t->state=StateMachine_None;t->active=ACTIVE_NORMAL;t->isPermanent=true;
 RSDK.ResetEntitySlot(uberMystic,HeavyMystic->classID,INT_TO_VOID(MYSTIC_MISCHIEF));EntityHeavyMystic*m=RSDK_GET_ENTITY(uberMystic,HeavyMystic);m->active=ACTIVE_NEVER;m->visible=false;m->isPermanent=true;
 bossMusicSilence=0;restoreDesktopMusic();logLine("UBER native Mania flight scene; all participants transported with independent Tornados");HMODULE mod=GetModuleHandle(NULL);bossArena=(void*)GetProcAddress(mod,"Desktop_BossArena");int cy=wy((mainMonitor.top+mainMonitor.bottom)/2);bossWindowOpen(uberCenter-424,cy-240,uberCenter+424,cy+240);bossWindowTransport(uberCenter,bossFloor(uberCenter));boss.phase=1;if(nativeBossStart(23)){for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++){Entity*e=RSDK_GET_ENTITY_GEN(n);if(uberEntity(e)){e->active=ACTIVE_NEVER;e->visible=false;}}boss.entryTicks=0;bossTheme(1);}else removeBosses();
}
int Desktop_TornadoUpdate(EntityTornado*t){
 if(nativeBossMode()){EntityPlayer*p=Desktop_TornadoPilot();if(!p->interaction){t->visible=false;t->active=ACTIVE_NEVER;return 1;}return 0;}
 if(!Desktop_UberActive())return 0;if(additionalHeld()||DebugMode->debugActive)return 1;
 if(boss.phase&&(uberAge>60||uberExit)){uberView(1);t->prevPosY=t->position.y;StateMachine_Run(t->state);uberView(0);if(!uberExit)t->position.x=CLAMP(t->position.x,fixed(arenaLockLeft+32),fixed(arenaLockRight-32));}
 t->animatorTornado.frameID=t->turnAngle>>4;RSDK.ProcessAnimation(&t->animatorPropeller);RSDK.ProcessAnimation(&t->animatorPilot);RSDK.ProcessAnimation(&t->animatorFlame);return 1;
}
int Desktop_TornadoDraw(EntityTornado*t){
 if(!Desktop_UberActive())return 0;RSDK.DrawSprite(&t->animatorPilot,NULL,false);RSDK.DrawSprite(&t->animatorPropeller,NULL,false);RSDK.DrawSprite(&t->animatorTornado,NULL,false);if(t->showFlame){Vector2 pos=t->position;pos.y+=Tornado->flameOffsets[t->animatorTornado.frameID];RSDK.DrawSprite(&t->animatorFlame,&pos,false);}return 1;
}
int Desktop_UberMystic(EntityHeavyMystic*m){
 if(!Desktop_UberActive())return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;
 if(m->state==HeavyMystic_StateMischief_Disappear){RSDK.ProcessAnimation(&m->animator);HeavyMystic_HandleParticleFX();if(m->animator.frameID==m->animator.frameCount-1){HeavyMystic->curtainLinePos=1;RSDK.PlaySfx(HeavyMystic->sfxPoof,false,255);CREATE_ENTITY(Explosion,INT_TO_VOID(EXPLOSION_BOSS),m->position.x,m->position.y)->drawGroup=Zone->objectDrawGroup[1];destroyEntity(m);}return 1;}
 uberView(1);Desktop_BossPalette(1);StateMachine_Run(m->state);Desktop_BossPalette(0);uberView(0);return 1;
}
int Desktop_HatterUpdate(EntityHatterkiller*h){
 static int inside;if(!Desktop_UberActive()||inside)return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;inside=1;uberView(1);Hatterkiller_Update();uberView(0);inside=0;return 1;
}
int Desktop_UberUpdate(EntityUberCaterkiller*h){
 if(!Desktop_UberActive())return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;boss.root=bossSlot=RSDK.GetEntitySlot(h);boss.phase=2;bool32 clock=SceneInfo->timeEnabled;uberView(1);Desktop_BossPalette(1);
 if(h->state==UberCaterkiller_State_Finish){UberCaterkiller_Explode();h->position.y+=h->velocity.y;h->bodyPositions[0].y=h->position.y;h->velocity.y+=0x3800;if(h->position.y>fixed(uberTop+336)){UberCaterkiller->defeated=true;destroyEntity(h);}}
 else StateMachine_Run(h->state);
 Desktop_BossPalette(0);uberView(0);SceneInfo->timeEnabled=clock;return 1;
}
