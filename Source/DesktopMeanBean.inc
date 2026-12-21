// Mania's native Puyo objects run the match; this adapter supplies a centered

// cabinet room, desktop activation and safe handoff to/from character control.

static int puyoCenter,puyoTop,puyoBottom,puyoStarter,puyoSlots,puyoGridBase,puyoEnemy,puyoAge,puyoLost,puyoRelease;

static int puyoSelected,puyoReturning,puyoUpHeld;static int puyoJump[DESKTOP_ACTOR_COUNT];static uint16 puyoPlatformFrames;

static struct{int present,active,visible,interaction,ink,alpha;int grounded;Vector2 position,velocity;}puyoCrew[DESKTOP_ACTOR_COUNT];

static int puyoEntity(Entity*e){

 if(boss.kind!=21||!e||!e->classID)return 0;

 if((CPZBoss&&e->classID==CPZBoss->classID)||(PuyoMatch&&e->classID==PuyoMatch->classID)||(PuyoBean&&e->classID==PuyoBean->classID)||(PuyoAttack&&e->classID==PuyoAttack->classID))return 1;

 int s=RSDK.GetEntitySlot(e);return s>=boss.base&&s<boss.base+puyoSlots&&((PlatformNode&&e->classID==PlatformNode->classID)||(CPZShutter&&e->classID==CPZShutter->classID)||(TippingPlatform&&e->classID==TippingPlatform->classID)||(Button&&e->classID==Button->classID));

}

int Desktop_PuyoBeanSlot(int index){return ready&&boss.kind==21?puyoGridBase+index:0x600+index;}

int Desktop_PuyoActive(void){return ready&&boss.kind==21;}

static void puyoRestore(void){if(puyoCrew[0].present)backgroundHaveX=0;

 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!puyoCrew[s].present||p->classID!=Player->classID)continue;

  p->active=ACTIVE_NORMAL;p->visible=true;p->interaction=puyoCrew[s].interaction;p->inkEffect=INK_NONE;p->alpha=255;

  p->position=puyoCrew[s].position;p->velocity=puyoCrew[s].velocity;p->groundVel=puyoCrew[s].velocity.x;p->onGround=puyoCrew[s].grounded;p->angle=p->rotation=p->collisionMode=0;p->state=p->onGround?Player_State_Ground:Player_State_Air;p->nextAirState=p->nextGroundState=StateMachine_None;p->jumpPress=p->jumpHold=false;p->drawGroup=Zone->playerDrawGroup[0];RSDK.SetSpriteAnimation(p->aniFrames,p->onGround?ANI_IDLE:ANI_JUMP,&p->animator,true,0);

 }

 memset(bossWindowCrew,0,sizeof(bossWindowCrew));memset(puyoCrew,0,sizeof(puyoCrew));

}

static void puyoClear(void){

 puyoRestore();if(bossArena)bossArena(0,NULL);

 if(PuyoBean){memset(PuyoBean->playfield,0,sizeof(PuyoBean->playfield));memset(PuyoBean->comboChainCount,0,sizeof(PuyoBean->comboChainCount));memset(PuyoBean->disableBeanLink,0,sizeof(PuyoBean->disableBeanLink));}

 if(PuyoAI)memset(PuyoAI->isAI,0,sizeof(PuyoAI->isAI));if(CPZBoss)memset(CPZBoss->managers,0,sizeof(CPZBoss->managers));

}

static int puyoPlayerBefore(EntityPlayer*p){

 if(boss.kind!=21||!boss.phase||boss.finish||puyoRelease)return 0;int s=RSDK.GetEntitySlot(p);if(s<0||s>=DESKTOP_PARTY_COUNT||s!=puyoSelected&&(!p->sidekick||Desktop_IsControlled(p)))return 0;

 if(!puyoCrew[s].present){puyoCrew[s].present=1;puyoCrew[s].active=p->active;puyoCrew[s].visible=p->visible;puyoCrew[s].interaction=p->interaction;puyoCrew[s].ink=bossReturnFade[s]?INK_NONE:p->inkEffect;puyoCrew[s].alpha=bossReturnFade[s]?255:p->alpha;bossReturnFade[s]=0;puyoCrew[s].position=p->position;puyoCrew[s].velocity=p->velocity;puyoCrew[s].grounded=p->onGround;}

 p->interaction=false;p->active=ACTIVE_NORMAL;p->velocity=(Vector2){0,0};p->groundVel=0;

 if(puyoReturning){bossWindowCrew[s]=0;p->position=puyoCrew[s].position;p->visible=true;p->inkEffect=INK_ALPHA;p->alpha=MIN(255,puyoReturning*255/24);}

 else if(puyoAge<24){bossWindowCrew[s]=0;p->position=puyoCrew[s].position;p->visible=puyoCrew[s].visible;p->inkEffect=INK_ALPHA;p->alpha=(24-puyoAge)*255/24;}

 else if(s!=puyoSelected){bossWindowCrew[s]=1;p->visible=false;}

 else{bossWindowCrew[s]=1;p->visible=false;}return 1;

}

int Desktop_PuyoInput(EntityPuyoBean*bean){if(!Desktop_PuyoActive()||bean->controllerID!=CONT_P1)return 0;EntityPlayer*p=RSDK_GET_ENTITY(puyoSelected,Player);RSDKControllerState*c=puyoSelected==0?&ControllerInfo[CONT_P1]:p->sidekick?&buddyInput:&opponents[MAX(0,opponentIndexFor(p))].input;bean->left=c->keyLeft.down&&!c->keyRight.down;bean->right=c->keyRight.down&&!c->keyLeft.down;bean->down=c->keyDown.down;bean->rotateLeft=c->keyB.press||c->keyY.press;bean->rotateRight=c->keyA.press||c->keyC.press||c->keyX.press||c->keyUp.press;bean->forceRotateLeft=bean->forceRotateRight=false;return 1;}

static void puyoShift(int dx,int dy){

 bossWindowShift(dx,dy);dx=(dx>>20)<<20;dy=(dy>>20)<<20;puyoCenter+=dx>>16;puyoTop+=dy>>16;puyoBottom+=dy>>16;arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;int delta[2]={dx>>16,dy>>16};if(bossArena)bossArena(2,delta);

 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!puyoEntity(e))continue;e->position.x+=dx;e->position.y+=dy;

  if(e->classID==CPZBoss->classID){EntityCPZBoss*h=(EntityCPZBoss*)e;h->startPos.x+=dx;h->startPos.y+=dy;h->explosionPos.x+=dx;h->explosionPos.y+=dy;}

  else if(e->classID==PuyoMatch->classID){EntityPuyoMatch*m=(EntityPuyoMatch*)e;m->beanDropPos.x+=dx;m->beanDropPos.y+=dy;}

  else if(e->classID==PuyoBean->classID){EntityPuyoBean*b=(EntityPuyoBean*)e;b->origin.x+=dx;b->origin.y+=dy;}

  else if(e->classID==PuyoAttack->classID){EntityPuyoAttack*a=(EntityPuyoAttack*)e;a->targetPos.x+=dx;a->targetPos.y+=dy;}

  else if(e->classID==TippingPlatform->classID){EntityTippingPlatform*t=(EntityTippingPlatform*)e;t->drawPos.x+=dx;t->drawPos.y+=dy;t->centerPos.x+=dx;t->centerPos.y+=dy;}

 }

}

static void puyoActivate(void){

 if(boss.kind!=21||boss.phase)return;boss.phase=1;boss.entryTicks=puyoAge=puyoLost=puyoRelease=puyoReturning=0;destroyEntitySlot(puyoStarter);int enable=1;bossArena(4,&enable);

 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID==Player->classID&&(s==puyoSelected||p->sidekick&&!Desktop_IsControlled(p))){bossWindowCrew[s]=1;puyoPlayerBefore(p);}}

 for(int n=0;n<puyoSlots;n++){Entity*e=RSDK_GET_ENTITY_GEN(boss.base+n);if(puyoEntity(e)){e->active=ACTIVE_NORMAL;e->visible=e->classID!=PlatformNode->classID;}}

 EntityCPZBoss*h=RSDK_GET_ENTITY(boss.root,CPZBoss);h->state=StateMachine_None;RSDK.SetSpriteAnimation(-1,0,&h->enterAnimator,true,0);h->direction=FLIP_X;RSDK.SetSpriteAnimation(CPZBoss->playerFrames,1,&h->characterAnimator,true,1);

 bossTheme(8);logLine("PUYO panel boarded; native cabinet entrance and Mean Bean match starting");

}

static void puyoTick(void){

 if(boss.kind!=21)return;

 if(boss.phase){

  if(!boss.finish){boss.entryTicks=MIN(24,boss.entryTicks+1);puyoAge++;if(puyoAge==24){EntityCPZBoss*h=RSDK_GET_ENTITY(boss.root,CPZBoss);h->state=CPZBoss_State_PlayPlayerEnterAnim;}if(puyoLost==1&&++boss.wait>=120){puyoRestore();puyoRelease=1;for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID==Player->classID&&s==puyoSelected)p->deathType=PLAYER_DEATH_DIE_USESFX;}logLine("PUYO shared board lost; character defeat handed back to encounter handling");}}

  return;

 }

 EntityButton*panel=RSDK_GET_ENTITY(puyoStarter,Button);Hitbox box={-24,-8,24,8};

 for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p))continue;if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)puyoJump[s]=1;if(puyoJump[s]&&Player_CheckCollisionPlatform(p,panel,&box)){puyoActivate();break;}}

}

static void spawnPuyoBoss(void){

 const char*names[]={"CPZBoss","PuyoBean","PuyoMatch","PuyoAttack","PuyoAI","PlatformNode","CPZShutter","TippingPlatform","Button","CollapsingPlatform"};for(int n=0;n<10;n++)if(!bossLoad(names[n],"CPZ")){removeBosses();return;}

 HMODULE mod=GetModuleHandle(NULL);bossArena=(void*)GetProcAddress(mod,"Desktop_BossArena");bossArenaRender=(void*)GetProcAddress(mod,"Desktop_BossArenaRender");bossArenaComposite=(void*)GetProcAddress(mod,"Desktop_BossArenaComposite");

 int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(mod,"Desktop_BossLayout");int rows[2048*12],count=layout?layout("CPZ","2",rows,2048):0,*root=NULL;

 for(int n=0;n<count;n++)if(rows[n*12]==28&&rows[n*12+4]==0)root=rows+n*12;

 if(!root||!bossArena){removeBosses();return;}

 puyoSlots=269;int base=bossBlock(puyoSlots);if(base<0||base+puyoSlots>TEMPENTITY_START){removeBosses();return;}boss.base=base;boss.root=bossSlot=base+9;puyoEnemy=base+11;puyoStarter=base+12;puyoGridBase=base+13;boss.phase=0;

 puyoCenter=wx((mainMonitor.left+mainMonitor.right)/2)&~15;int desired=wy((mainMonitor.top+mainMonitor.bottom)/2)-120,dy=(desired-2168)&~15,dx=puyoCenter-7168;puyoTop=2168+dy;puyoBottom=2408+dy;

 arenaLockLeft=puyoCenter-212;arenaLockRight=puyoCenter+212;arenaLockTop=puyoTop;arenaLockBottom=puyoBottom;

 int data[8]={3,7168,2408,puyoCenter,puyoBottom,212,-240,0};if(!bossArena(1,data)){removeBosses();return;}int enable=0;bossArena(4,&enable);bossWindowOpen(arenaLockLeft,puyoTop,arenaLockRight,puyoBottom);

 int choices[DESKTOP_ACTOR_COUNT],eligible=0;for(int n=0;n<DESKTOP_PARTY_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);if(combatAlive(p)&&(n==0||Desktop_IsControlled(p)))choices[eligible++]=n;}puyoSelected=eligible?choices[RSDK.Rand(0,eligible)]:0;EntityPlayer*selected=RSDK_GET_ENTITY(puyoSelected,Player);

 const char*frames=selected->characterID==ID_TAILS?"CPZ/MBMTails.bin":selected->characterID==ID_KNUCKLES?"CPZ/MBMKnux.bin":selected->characterID==ID_MIGHTY?"CPZ/MBMMighty.bin":selected->characterID==ID_RAY?"CPZ/MBMRay.bin":"CPZ/MBMSonic.bin";

 CPZBoss->playerFrames=RSDK.LoadSpriteAnimation(frames,SCOPE_STAGE);puyoPlatformFrames=RSDK.LoadSpriteAnimation("CPZ/Platform.bin",SCOPE_STAGE);memset(CPZBoss->managers,0,sizeof(CPZBoss->managers));memset(PuyoBean->playfield,0,sizeof(PuyoBean->playfield));memset(PuyoAI->isAI,0,sizeof(PuyoAI->isAI));

 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;

 for(int n=0;n<count;n++){int*r=rows+n*12;if(r[1]<620||r[1]>631||r[0]<28||r[0]>32)continue;int slot=base+r[1]-620,id=r[0]==28?CPZBoss->classID:r[0]==29?PuyoMatch->classID:r[0]==30?PlatformNode->classID:r[0]==31?CPZShutter->classID:TippingPlatform->classID;

  RSDK.ResetEntitySlot(slot,id,NULL);Entity*e=RSDK_GET_ENTITY_GEN(slot);e->position=(Vector2){r[2]+fixed(dx),r[3]+fixed(dy)};SceneInfo->entity=e;SceneInfo->entitySlot=slot;

  if(r[0]==28){EntityCPZBoss*h=(EntityCPZBoss*)e;h->type=r[4];CPZBoss_Create(NULL);h->state=StateMachine_None;if(!h->type){RSDK.SetSpriteAnimation(CPZBoss->playerFrames,0,&h->panelAnimator,true,0);RSDK.SetSpriteAnimation(CPZBoss->playerFrames,1,&h->enterAnimator,true,0);}}

  else if(r[0]==29){EntityPuyoMatch*m=(EntityPuyoMatch*)e;m->playerID=r[4];m->state=StateMachine_None;m->selectedLevel=0;}

  else if(r[0]==32){EntityTippingPlatform*t=(EntityTippingPlatform*)e;t->bossID=r[4];t->interval=r[6];t->intervalOffset=r[7];t->duration=r[8];t->drawPos=t->centerPos=t->position;t->state=Platform_State_Fixed;t->stateCollide=Platform_Collision_None;RSDK.SetSpriteAnimation(puyoPlatformFrames,1,&t->animator,true,0);t->animator.speed=0;}

  e->active=ACTIVE_NEVER;e->visible=false;e->isPermanent=true;

 }

 for(int n=0;n<2;n++){EntityPuyoMatch*m=RSDK_GET_ENTITY(base+4+n*2,PuyoMatch);m->beanDropPos=RSDK_GET_ENTITY(base+5+n*2,PlatformNode)->position;}

 RSDK.ResetEntitySlot(puyoStarter,Button->classID,NULL);EntityButton*b=RSDK_GET_ENTITY(puyoStarter,Button);b->position=(Vector2){fixed(puyoCenter),fixed(bossFloor(puyoCenter)-24)};b->active=ACTIVE_NORMAL;b->isPermanent=true;

 SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;memset(puyoCrew,0,sizeof(puyoCrew));memset(puyoJump,0,sizeof(puyoJump));bossMusicSilence=0;restoreDesktopMusic();logLine("PUYO native framed cabinet; human contestant chosen at random");puyoActivate();

}

int Desktop_CPZBossUpdate(EntityCPZBoss*h){

 if(!ready||boss.kind!=21)return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;

 if(h->state==CPZBoss_State_PlayerWin){

  RSDK.ProcessAnimation(&h->characterAnimator);CPZBoss_Explode_Player();

  if(++h->timer==60){h->timer=0;h->state=CPZBoss_State_EggmanFall;h->velocity=(Vector2){0,0};RSDK.SetSpriteAnimation(CPZBoss->aniFrames,6,&h->characterAnimator,true,0);RSDK.PlaySfx(PuyoBean->sfxFall,false,255);

   EntityTippingPlatform*t=RSDK_GET_ENTITY(boss.base+1,TippingPlatform);t->state=TippingPlatform_State_Tipping_Boss;t->timer=120;

   EntityCPZBoss*p=RSDK_GET_ENTITY(boss.root,CPZBoss);p->state=CPZBoss_State_PlayerExit;p->timer=0;RSDK.SetSpriteAnimation(CPZBoss->playerFrames,2,&p->characterAnimator,true,0);RSDK.SetSpriteAnimation(-1,0,&p->enterAnimator,true,0);

  }return 1;

 }

 if(h->state==CPZBoss_State_PlayerExit){

  ++h->timer;if(h->timer>=216)puyoReturning=MIN(24,h->timer-215);if(h->timer>=240&&!boss.finish){puyoRestore();puyoRelease=1;h->state=StateMachine_None;bossFinish();}return 1;

 }

 if(h->state==CPZBoss_State_HandleMatchFinish_PlayerLose){

  RSDK.ProcessAnimation(&h->characterAnimator);if(!puyoLost){puyoLost=1;boss.wait=0;PuyoBean_DestroyPuyoBeans();PuyoAI->isAI[0]=PuyoAI->isAI[1]=false;}

  if(boss.wait==60){EntityTippingPlatform*t=RSDK_GET_ENTITY(boss.base,TippingPlatform);t->state=TippingPlatform_State_Tipping_Boss;t->timer=120;RSDK.PlaySfx(PuyoBean->sfxFall,false,255);}return 1;

 }

 bool32 clock=SceneInfo->timeEnabled;StateMachine(previous)=h->state;Desktop_BossPalette(1);StateMachine_Run(h->state);Desktop_BossPalette(0);SceneInfo->timeEnabled=clock;

 if(previous!=h->state){if(h->state==CPZBoss_State_HandleMatchFinish_EggmanLose)h->explosionPos.y=fixed(puyoBottom);if(h->state==CPZBoss_State_PlayerWin||h->state==CPZBoss_State_HandleMatchFinish_PlayerLose)h->timer=0;if(h->state==CPZBoss_State_HandleMatch_Player){h->timer=0;boss.phase=2;}}

 return 1;

}



void Desktop_PuyoClip(Entity*e,int begin){

 static void(*getClip)(int*);static int old[4],active;

 if(begin){active=Desktop_PuyoActive()&&PuyoBean&&e->classID==PuyoBean->classID;if(active){if(!getClip)getClip=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_GetClipBounds");active=getClip!=NULL;if(active){getClip(old);bossWindowSetClip(MAX(old[0],arenaLockLeft),MAX(old[1],puyoTop+24),MIN(old[2],arenaLockRight),MIN(old[3],puyoBottom));}}}

 else if(active){bossWindowSetClip(old[0],old[1],old[2],old[3]);active=0;}

}



int Desktop_PuyoCharacterFade(EntityCPZBoss*h){return Desktop_PuyoActive()&&RSDK.GetEntitySlot(h)==boss.root&&puyoReturning?MAX(0,255-puyoReturning*255/24):255;}

