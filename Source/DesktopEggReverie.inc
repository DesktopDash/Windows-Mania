// Native Egg Reverie combat, with desktop-wide flight and linked-machine movement.
#define ERZ_RING_TAG 0x45525A48
static EntityCutsceneSeq erzSequence;static int erzIntroStage,erzFlashFrames;static EntityFXRuby erzIntroFX;
static int erzTicks,erzHoverX,erzHoverY,erzOldSuperOverride,erzCompletedKing,erzCompletedEggman;
static Vector2 erzEntry;static Vector2 erzEntryPrevious[2];static int erzEntrySampled,erzEntryMaxStep[2];
static int erzTeam[DESKTOP_ACTOR_COUNT],erzTeamTransform[DESKTOP_ACTOR_COUNT],erzTeamFlightTicks,erzSpinSpeed[DESKTOP_ACTOR_COUNT];
static uint64_t erzSpinSeen[DESKTOP_ACTOR_COUNT];
static void erzTeamSpin(EntityPlayer*p){int s=CLAMP(p->playerID,0,3);RSDK.SetSpriteAnimation(p->aniFrames,ANI_FAN,&p->animator,false,0);if(!erzSpinSpeed[s])erzSpinSpeed[s]=p->animator.speed>0?p->animator.speed:128;p->animator.speed=erzSpinSpeed[s];p->animator.loopIndex=0;if(p->animator.frameID>=p->animator.frameCount-1){p->animator.frameID=0;p->animator.timer=0;}RSDK.ProcessAnimation(&p->animator);p->direction=player()->direction^FLIP_X;if(p->animator.frameID>=0&&p->animator.frameID<64)erzSpinSeen[s]|=1ULL<<p->animator.frameID;}

static void(*erzTeamAbility[DESKTOP_ACTOR_COUNT])(void);
static int erzParticipates(EntityPlayer*p){int s=RSDK.GetEntitySlot(p);return s>=0&&s<DESKTOP_PARTY_COUNT&&erzTeam[s]&&p->classID==Player->classID;}
static void erzNormalPalette(EntityPlayer*p){const uint32*colors=Player->superPalette_Sonic;int index=PLAYER_PALETTE_INDEX_SONIC;switch(p->characterID){case ID_TAILS:colors=Player->superPalette_Tails;index=PLAYER_PALETTE_INDEX_TAILS;break;case ID_KNUCKLES:colors=Player->superPalette_Knux;index=PLAYER_PALETTE_INDEX_KNUX;break;case ID_MIGHTY:colors=Player->superPalette_Mighty;index=PLAYER_PALETTE_INDEX_MIGHTY;break;case ID_RAY:colors=Player->superPalette_Ray;index=PLAYER_PALETTE_INDEX_RAY;break;}for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++)RSDK.SetPaletteEntry(0,index+c,colors[c]);int n=opponentIndexFor(p);if(n>=0){const uint32*own=opponentColors(p->characterID);for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++)opponents[n].colors[c]=own[c];}}
static void erzRestorePlayer(EntityPlayer*p){
 int s=RSDK.GetEntitySlot(p);int extra=Desktop_PlayerAuxSlot(p,0);if(extra>=RESERVE_ENTITY_COUNT&&extra<ENTITY_COUNT){Entity*fx=RSDK_GET_ENTITY_GEN(extra);if(fx->classID==Shield->classID||(SuperSparkle&&fx->classID==SuperSparkle->classID))destroyEntity(fx);}
 p->superState=SUPERSTATE_NONE;p->superBlendState=p->superBlendAmount=0;p->isTransforming=false;p->shield=SHIELD_NONE;Player_ChangeCharacter(p,p->characterID);p->stateAbility=s>=0&&s<DESKTOP_PARTY_COUNT?erzTeamAbility[s]:Player_JumpAbility_Sonic;p->velocity=(Vector2){0,0};p->groundVel=0;p->rotation=p->angle=p->collisionMode=p->collisionPlane=0;p->tileCollisions=TILECOLLISION_DOWN;p->nextGroundState=p->nextAirState=StateMachine_None;p->jumpAbilityState=0;p->controlLock=0;p->interaction=true;p->visible=true;p->active=ACTIVE_NORMAL;p->blinkTimer=0;p->inkEffect=INK_NONE;p->alpha=255;p->drawFX=FX_FLIP|FX_ROTATE;p->scale=(Vector2){512,512};p->state=Player_State_Static;
 RSDK.SetSpriteAnimation(p->aniFrames,ANI_IDLE,&p->animator,true,0);Hitbox*foot=Player_GetHitbox(p);p->outerbox=p->innerbox=NULL;p->position.y=fixed(bossFloor(p->position.x>>16)-(foot?foot->bottom:20));p->onGround=true;Player_UpdatePhysicsState(p);erzNormalPalette(p);
}
static void erzTeamTick(void){
 for(int s=1;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(erzTeam[s]&&(p->classID!=Player->classID||!Desktop_IsControlled(p))){erzTeam[s]=0;erzTeamTransform[s]=0;}if(!erzTeam[s]&&p->classID==Player->classID&&Desktop_IsControlled(p)&&!coopDead[s]){erzTeam[s]=1;erzTeamAbility[s]=p->stateAbility;erzTeamTransform[s]=0;if(p->superState!=SUPERSTATE_NONE||p->isTransforming)erzRestorePlayer(p);p->position=(Vector2){player()->position.x+fixed(s*48),player()->position.y};}}

 if(boss.phase<3){for(int s=1;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!erzParticipates(p)||coopDead[s])continue;p->position=(Vector2){player()->position.x+fixed((s%2?1:-1)*(64+32*(s/2))),player()->position.y};p->visible=true;p->interaction=false;p->onGround=false;p->velocity=(Vector2){0,0};p->state=Player_State_Static;erzTeamSpin(p);}}else if(boss.phase==3){
  erzTeamFlightTicks++;
  for(int s=1;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(!erzParticipates(p)||coopDead[s])continue;
   if(!erzTeamTransform[s]){erzTeamSpin(p);if(erzTeamFlightTicks<s*40)continue;Entity*save=SceneInfo->entity;uint16 oldSlot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=s;p->rings=50;p->superState=SUPERSTATE_NONE;p->isTransforming=false;p->visible=true;p->active=ACTIVE_NORMAL;p->interaction=true;p->state=Player_State_Air;int n=opponentIndexFor(p),old=n>=0?opponents[n].allowTransform:0;if(n>=0)opponents[n].allowTransform=1;int transformed=Player_TryTransform(p,0x7F);char note[100];snprintf(note,sizeof(note),"ERZ TEAM transform slot=%d started=%d tick=%d",s,transformed,erzTeamFlightTicks);logLine(note);if(n>=0)opponents[n].allowTransform=old;SceneInfo->entity=save;SceneInfo->entitySlot=oldSlot;erzTeamTransform[s]=1;}
   if(p->superState==SUPERSTATE_SUPER&&!p->isTransforming&&p->animator.animationID!=ANI_TRANSFORM&&erzTeamTransform[s]==1){p->state=ERZStart_State_PlayerSuperFly;p->stateAbility=ERZStart_Player_StartSuperFly;p->nextAirState=p->nextGroundState=StateMachine_None;p->onGround=false;p->velocity=(Vector2){0,0};RSDK.SetSpriteAnimation(p->aniFrames,p->characterID==ID_KNUCKLES?ANI_GLIDE:ANI_RUN,&p->animator,true,p->characterID==ID_KNUCKLES?6:0);erzTeamTransform[s]=2;char note[80];snprintf(note,sizeof(note),"ERZ TEAM flight slot=%d rings=%d",s,p->rings);logLine(note);}
  }
 }
}

int Desktop_ERZActive(void);
static void(*erzSavedAbility)(void);
static int erzMachineBorn[2],erzEndingTicks;
void Desktop_ERZAppear(Entity*e){if(!Desktop_ERZActive()||boss.phase!=3)return;int king=e->classID==PhantomKing->classID;erzMachineBorn[king?0:1]=frames;}
static int erzPhaseAlpha(Entity*e){if(!Desktop_ERZActive()||boss.phase<3||!e)return 255;int index=e->classID==PhantomKing->classID?0:e->classID==KleptoMobile->classID?1:-1;return index<0?255:CLAMP((frames-erzMachineBorn[index])*255/24,0,255);}
static int erzEndingAlpha(void){if(!Desktop_ERZActive()||boss.phase!=4)return 0;return erzEndingTicks<12?erzEndingTicks*255/12:erzEndingTicks<20?255:MAX(0,(48-erzEndingTicks)*255/28);}
static void erzEndingTick(void){
 EntityPlayer*p=player();erzEndingTicks++;
 if(erzEndingTicks==12){
  foreach_all(Ring,r){if(r->speed==ERZ_RING_TAG)destroyEntity(r);}
  foreach_all(PKingAttack,a){destroyEntity(a);}
  foreach_all(PhantomRuby,ruby){destroyEntity(ruby);}
  for(int n=0;n<16;n++){Entity*e=RSDK_GET_ENTITY_GEN(boss.base+n);if(e->classID)destroyEntity(e);}
  foreach_all(ImageTrail,t){if(t->player&&erzParticipates(t->player))destroyEntity(t);}
  for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*q=RSDK_GET_ENTITY(s,Player);if(erzParticipates(q))erzRestorePlayer(q);}standingWindow=NULL;supportY=-1;

  logLine("ERZ white cover: owned rings cleared and normal player restored");
 }
 if(erzEndingTicks>=48){boss.phase=5;for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*q=RSDK_GET_ENTITY(s,Player);if(erzParticipates(q)){erzRestorePlayer(q);q->state=Player_State_Ground;}}buddyPhaseAlpha=0;buddyPhaseTarget=255;if(!buddyManual)resetBuddy();bossFinish();logLine("ERZ white cover complete; desktop control restored");}
}

int Desktop_ERZActive(void){return ready&&boss.kind==13;}
int Desktop_ERZHoverX(void){return fixed(erzHoverX);}
int Desktop_ERZExitY(void){return fixed(worldH+128);}
int Desktop_ERZHeld(void){return Desktop_ERZActive()&&(additionalHeld()||DebugMode->debugActive||respawnTimer||gameOver);}
static int erzEntity(Entity*e){return chaosSame(e)&&boss.kind==13&&e&&((PhantomKing&&e->classID==PhantomKing->classID)||(KleptoMobile&&e->classID==KleptoMobile->classID)||(PKingAttack&&e->classID==PKingAttack->classID)||(PhantomRuby&&e->classID==PhantomRuby->classID)||(ChaosEmerald&&e->classID==ChaosEmerald->classID&&RSDK.GetEntitySlot(e)>=boss.base+8&&RSDK.GetEntitySlot(e)<boss.base+15));}
static void erzVector(Vector2*v,int dx,int dy){v->x+=dx;v->y+=dy;}
static void erzShiftMachine(int king,int dx,int dy){
 int first=boss.base+(king?1:4),last=boss.base+(king?4:8);
 for(int s=first;s<last;s++){
  Entity*e=RSDK_GET_ENTITY_GEN(s);if(!e->classID)continue;erzVector(&e->position,dx,dy);
  if(king){EntityPhantomKing*h=(void*)e;erzVector(&h->originPos,dx,dy);erzVector(&h->rubyPos,dx,dy);erzVector(&h->armBezierPos,dx,dy);for(int n=0;n<10;n++)erzVector(&h->armPositions[n],dx,dy);}
  else{EntityKleptoMobile*h=(void*)e;Vector2*v[]={&h->originPos,&h->rubyPos,&h->armBezierPos,&h->bashArmTargetPos,&h->bashArmStartPos};for(int n=0;n<5;n++)erzVector(v[n],dx,dy);for(int n=0;n<10;n++)erzVector(&h->armPositions[n],dx,dy);}
 }
 if(king){foreach_all(PKingAttack,a){if(a->type==PKINGATTACK_ORBIT){erzVector(&a->position,dx,dy);erzVector(&a->targetPos,dx,dy);}}PhantomKing->boundsL+=dx;PhantomKing->boundsR+=dx;PhantomKing->boundsM+=dx;}
 else{KleptoMobile->boundsL+=dx;KleptoMobile->boundsR+=dx;KleptoMobile->boundsM+=dx;}
}
static int erzMoveHeld(Entity*e,int x,int y){if(!erzEntity(e))return 0;int dx=fixed(CLAMP(x+itemDragDX,0,worldW-1))-e->position.x,dy=fixed(CLAMP(y+itemDragDY,0,worldH-1))-e->position.y;int king=PhantomKing&&e->classID==PhantomKing->classID; if(!king&&!(KleptoMobile&&e->classID==KleptoMobile->classID)){erzShiftMachine(1,dx,dy);erzShiftMachine(0,dx,dy);}else erzShiftMachine(king,dx,dy);return 1;}
void Desktop_ERZRingCreated(EntityRing*r){if(Desktop_ERZActive()){r->speed=ERZ_RING_TAG;r->isPermanent=true;}}
static void erzClear(void){
 multiplayerCoopArena=0;
 bossSuperOverride=erzOldSuperOverride;int restored=boss.phase>=5;if(!restored){buddyPhaseAlpha=0;buddyPhaseTarget=255;}
 if(Ring){foreach_all(Ring,r){if(r->speed==ERZ_RING_TAG)destroyEntity(r);}}
 for(int n=0;n<16;n++){Entity*e=RSDK_GET_ENTITY_GEN(boss.base+n);if(e->classID&&(erzEntity(e)||(RingField&&e->classID==RingField->classID)))destroyEntity(e);}
 foreach_all(Player,p){if(restored||erzParticipates(p)||Desktop_IsOpponent(p))continue;p->visible=true;p->active=ACTIVE_NORMAL;p->onGround=false;p->state=Player_State_Air;if(p==player())p->stateAbility=erzSavedAbility;p->rotation=p->angle=p->collisionMode=0;p->velocity=(Vector2){0,0};p->tileCollisions=TILECOLLISION_DOWN;Player_UpdatePhysicsState(p);}
 if(!restored){for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*q=RSDK_GET_ENTITY(s,Player);if(erzParticipates(q)){erzRestorePlayer(q);q->state=Player_State_Ground;}}if(!buddyManual)resetBuddy();}if(RingField)RingField->active=ACTIVE_NEVER;standingWindow=NULL;supportY=-1;
}
static void spawnERZBoss(void){
 multiplayerCoopArena=1;
 const char*names[]={"Debris","PhantomKing","KleptoMobile","PKingAttack","PhantomRuby","ChaosEmerald","RingField","ERZStart"};
 for(int n=0;n<8;n++)if(!bossLoad(names[n],"ERZ")){logLine("ERZ native assets unavailable");removeBosses();return;}
 int s=bossBlock(16);if(s<0){removeBosses();return;}boss.base=s;boss.root=bossSlot=s+2;erzTicks=erzCompletedKing=erzCompletedEggman=erzIntroStage=erzFlashFrames=0;memset(&erzIntroFX,0,sizeof(erzIntroFX));erzOldSuperOverride=bossSuperOverride;bossSuperOverride=1;erzEndingTicks=0;erzMachineBorn[0]=erzMachineBorn[1]=frames-24;
 erzHoverX=wx((mainMonitor.left+mainMonitor.right)/2)-100;erzHoverY=CLAMP(worldH/2,96,worldH-96);erzEntry=player()->position;erzSavedAbility=player()->stateAbility;erzTeamFlightTicks=0;erzEntrySampled=0;memset(erzEntryMaxStep,0,sizeof(erzEntryMaxStep));memset(erzSpinSpeed,0,sizeof(erzSpinSpeed));memset(erzSpinSeen,0,sizeof(erzSpinSeen));memset(erzTeamTransform,0,sizeof(erzTeamTransform));for(int q=0;q<DESKTOP_PARTY_COUNT;q++){EntityPlayer*t=RSDK_GET_ENTITY(q,Player);erzTeam[q]=q==0||Desktop_IsControlled(t);erzTeamAbility[q]=t->stateAbility;}
 Entity*save=SceneInfo->entity;uint16 oldSlot=SceneInfo->entitySlot;int oldB=Zone->cameraBoundsB[0];Zone->cameraBoundsB[0]=worldH;
 RSDK.ResetEntitySlot(s,PhantomRuby->classID,NULL);EntityPhantomRuby*r=RSDK_GET_ENTITY(s,PhantomRuby);r->position=r->startPos=(Vector2){fixed(erzHoverX),fixed(erzHoverY)};r->visible=false;r->state=StateMachine_None;
 RSDK.ResetEntitySlot(s+2,PhantomKing->classID,INT_TO_VOID(PHANTOMKING_KING));EntityPhantomKing*k=RSDK_GET_ENTITY(s+2,PhantomKing);k->position=k->originPos=(Vector2){fixed(erzHoverX+240),fixed(erzHoverY)};k->timer=29;SceneInfo->entity=(Entity*)k;SceneInfo->entitySlot=s+2;PhantomKing_State_SetupArms();k->state=StateMachine_None;k->drawRuby=true;PhantomKing_HandleFrames();PhantomKing->defeated=false;
 RSDK.ResetEntitySlot(s+6,KleptoMobile->classID,INT_TO_VOID(KLEPTOMOBILE_EGGMAN));EntityKleptoMobile*m=RSDK_GET_ENTITY(s+6,KleptoMobile);m->position=m->originPos=(Vector2){fixed(erzHoverX+240),-fixed(512)};SceneInfo->entity=(Entity*)m;SceneInfo->entitySlot=s+6;KleptoMobile_State_SetupArena();
 RSDK_GET_ENTITY(s+4,KleptoMobile)->state=KleptoMobile_StateHand_Cutscene;RSDK_GET_ENTITY(s+5,KleptoMobile)->state=KleptoMobile_StateArm_Cutscene;RSDK_GET_ENTITY(s+7,KleptoMobile)->state=KleptoMobile_StateArm_Cutscene;
 for(int n=1;n<8;n++){if(n==2||n==6)continue;Entity*e=RSDK_GET_ENTITY_GEN(s+n);if(n<4){EntityPhantomKing*a=(void*)e;a->armBezierPos=k->position;for(int j=0;j<10;j++)a->armPositions[j]=k->position;}else{EntityKleptoMobile*a=(void*)e;a->armBezierPos=m->position;for(int j=0;j<10;j++)a->armPositions[j]=m->position;}}
 ERZStart->fxRuby=&erzIntroFX;ERZStart->ruby=r;ERZStart->king=k;ERZStart->eggman=m;ERZStart->timer=ERZStart->superDashCooldown=0;memset(&erzSequence,0,sizeof(erzSequence));
 for(int n=0;n<7;n++){RSDK.ResetEntitySlot(s+8+n,ChaosEmerald->classID,NULL);EntityChaosEmerald*e=RSDK_GET_ENTITY(s+8+n,ChaosEmerald);e->type=n;RSDK.SetSpriteAnimation(ChaosEmerald->aniFrames,0,&e->animator,true,n);e->angle=n*0x2492;e->radius=0x2000;e->groundVel=512;e->originPos=e->position=player()->position;e->state=ChaosEmerald_State_Rotate;ERZStart->emeralds[n]=e;}
 RSDK.ResetEntitySlot(s+15,RingField->classID,NULL);EntityRingField*f=RSDK_GET_ENTITY(s+15,RingField);f->position=(Vector2){fixed(worldW/2),fixed(worldH/2)};f->hitbox=(Hitbox){-worldW/2,-worldH/2,worldW/2,worldH/2};f->frequency=20;f->fluctuation=4;f->active=ACTIVE_NEVER;RingField->active=ACTIVE_NEVER;
 for(int n=0;n<16;n++){Entity*e=RSDK_GET_ENTITY_GEN(s+n);e->isPermanent=true;if(n<15)e->active=ACTIVE_NORMAL;}
 SceneInfo->entity=save;SceneInfo->entitySlot=oldSlot;Zone->cameraBoundsB[0]=oldB;
 buddyPhaseTarget=buddyManual?255:0;foreach_all(Player,b){if(b->sidekick&&!Desktop_IsControlled(b)){b->visible=true;b->active=ACTIVE_NORMAL;b->interaction=false;}}player()->nextAirState=player()->nextGroundState=StateMachine_None;player()->velocity=(Vector2){0,0};player()->groundVel=0;player()->onGround=false;player()->state=Player_State_Static;player()->superState=SUPERSTATE_NONE;Player_ChangeCharacter(player(),player()->characterID);player()->visible=true;player()->active=ACTIVE_NORMAL;player()->drawGroup=Zone->playerDrawGroup[0];player()->inkEffect=INK_NONE;player()->alpha=255;player()->drawFX=FX_FLIP|FX_ROTATE;player()->scale=(Vector2){512,512};player()->interaction=true;RSDK.SetSpriteAnimation(player()->aniFrames,ANI_FAN,&player()->animator,true,0);player()->isTransforming=false;player()->timer=0;player()->blinkTimer=0;player()->rings=0;player()->deathType=PLAYER_DEATH_NONE;erzShiftMachine(1,0,fixed(worldH+128)-k->position.y);k->originPos.y=fixed(erzHoverY);k->velocity.y=-fixed(6);k->state=PhantomKing_State_EnterKing;bossTheme(7);logLine("ERZ native paired encounter; transformation begins");
}
static void erzStartFlight(void){EntityPlayer*p=player();ERZStart->ruby->visible=true;ERZStart->ruby->position=(Vector2){-fixed(128),0};ERZStart->ruby->state=StateMachine_None;boss.phase=3;erzFlashFrames=12;RSDK.PlaySfx(Player->sfxPeelRelease,false,255);p->state=ERZStart_State_PlayerSuperFly;p->stateAbility=ERZStart_Player_StartSuperFly;p->abilityValues[0]=60;p->nextAirState=p->nextGroundState=StateMachine_None;p->velocity=(Vector2){fixed(10),0};p->onGround=false;p->rotation=0;RSDK.SetSpriteAnimation(p->aniFrames,p->characterID==ID_KNUCKLES?ANI_GLIDE:ANI_RUN,&p->animator,true,p->characterID==ID_KNUCKLES?6:0);PhantomKing_SetupKing(ERZStart->king);ERZStart->king->canLaunchAttacks=true;RSDK_GET_ENTITY(boss.base+15,RingField)->running=true;logLine("ERZ native super flight active; jump button dashes");}
// Every participating human has a super-flight ring timer. Once it expires,
// enter the shared co-op death path before the flight clamp can catch the body.
static int erzPlayerOut(EntityPlayer*p){
 int s=RSDK.GetEntitySlot(p);
 if(!Desktop_ERZActive()||boss.phase!=3||!erzParticipates(p)||s<0||s>=DESKTOP_PARTY_COUNT||coopDead[s]||p->isTransforming||s&&erzTeamTransform[s]!=2)return 0;
 if(p->rings>0&&p->superState==SUPERSTATE_SUPER&&!p->deathType)return 0;
 p->rings=0;p->deathType=PLAYER_DEATH_DIE_USESFX;
 if(coopDeath(p))return 1;
 if(p==player())beginDeath();else opponentQueueRespawn(p);
 return 1;
}
static int erzPlayerBefore(EntityPlayer*p){
 if(!Desktop_ERZActive()||boss.phase>=5)return 0;
 if(erzPlayerOut(p))return 1;
 if(!erzParticipates(p)){if(p->sidekick){p->visible=buddyPhaseAlpha>0;p->interaction=false;if(!buddyPhaseAlpha)p->active=ACTIVE_NEVER;return 1;}return 0;}
 if(Desktop_ERZHeld()||boss.phase==4)return 1;
 p->camera=NULL;p->collisionLayers=0;p->tileCollisions=TILECOLLISION_NONE;
 if(p!=player()){
  p->stateInput=Desktop_IsOpponent(p)?Desktop_OpponentManualInput:Player_Input_P2_Player;p->active=ACTIVE_NORMAL;p->visible=true;
  if(boss.phase<3||!erzTeamTransform[p->playerID])return 1;
  p->stateAbility=ERZStart_Player_StartSuperFly;
 }
 if(boss.phase<3){p->visible=true;p->blinkTimer=0;p->inkEffect=INK_NONE;p->alpha=255;}
 if(boss.phase==3&&p->superState==SUPERSTATE_SUPER&&!p->isTransforming&&p->state!=Player_State_Transform&&p->state!=ERZStart_State_PlayerSuperFly&&p->state!=ERZStart_State_PlayerRebound){p->state=ERZStart_State_PlayerSuperFly;p->nextAirState=p->nextGroundState=StateMachine_None;RSDK.SetSpriteAnimation(p->aniFrames,p->characterID==ID_KNUCKLES?ANI_GLIDE:ANI_RUN,&p->animator,true,p->characterID==ID_KNUCKLES?6:0);}
 if(boss.phase<2){p->state=Player_State_Static;p->onGround=false;}return 0;
}
static int erzPlayerMove(EntityPlayer*p){if(!Desktop_ERZActive()||!erzParticipates(p)||boss.phase>=5)return 0;if(coopDead[RSDK.GetEntitySlot(p)])return 1;if(boss.phase==4)return 1;if(boss.phase<3||p->isTransforming){p->onGround=false;return 1;}p->position.x=metalWrapX(p->position.x+p->velocity.x);p->position.y=CLAMP(p->position.y+p->velocity.y,fixed(16),fixed(worldH-24));p->onGround=false;return 1;}
static void erzTick(void){
 if(Desktop_ERZHeld()||boss.finish)return;
 if(testMode&&boss.phase==0){Entity*cores[2]={(Entity*)ERZStart->king,(Entity*)ERZStart->eggman};for(int n=0;n<2;n++){Vector2 at=cores[n]->position,old=erzEntryPrevious[n];if(erzEntrySampled&&!erzFlashFrames&&at.x>=-fixed(96)&&at.x<=fixed(worldW+96)&&at.y>=-fixed(128)&&at.y<=fixed(worldH+96)&&old.x>=-fixed(96)&&old.x<=fixed(worldW+96)&&old.y>=-fixed(128)&&old.y<=fixed(worldH+96)){int step=MAX(abs(at.x-old.x),abs(at.y-old.y))>>16;erzEntryMaxStep[n]=MAX(erzEntryMaxStep[n],step);}erzEntryPrevious[n]=at;}erzEntrySampled=1;}
 erzTeamTick();if(boss.phase==3){for(int s=0;s<DESKTOP_PARTY_COUNT;s++){erzPlayerOut(RSDK_GET_ENTITY(s,Player));if(boss.kind!=13)return;}coopTick();if(boss.kind!=13)return;}if(boss.phase==4){erzEndingTick();return;}if(boss.phase>=5)return;if(erzFlashFrames>0)erzFlashFrames--;EntityPlayer*p=player();Entity*save=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;
 if(boss.phase==0){
  EntityPhantomKing*k=ERZStart->king;EntityKleptoMobile*m=ERZStart->eggman;
  if(erzIntroStage==0){int t=MIN(60,++erzTicks);p->position.x=erzEntry.x+(long long)(fixed(erzHoverX)-erzEntry.x)*t/60;p->position.y=erzEntry.y+(long long)(fixed(erzHoverY)-erzEntry.y)*t/60;for(int n=0;n<7;n++){ERZStart->emeralds[n]->originPos=p->position;ERZStart->emeralds[n]->visible=false;}if(t==60&&k->state!=PhantomKing_State_EnterKing){erzIntroStage=1;erzTicks=0;k->velocity=(Vector2){0,0};k->angle=0;k->originPos=k->position;k->state=PhantomKing_State_RubyHoldHover;erzShiftMachine(0,-fixed(384)-m->position.x,k->position.y+fixed(16)-m->position.y);m->originPos=m->position;logLine("ERZ cinematic: machines enter");}}
  else if(erzIntroStage==1){
   EntityCamera*camera=RSDK_GET_ENTITY(SLOT_CAMERA1,Camera);EntityCamera oldCamera=*camera;int w=ScreenInfo->size.x,c=ScreenInfo->center.x;ScreenInfo->size.x=424;ScreenInfo->center.x=212;camera->position=(Vector2){fixed(40),fixed(erzHoverY)};erzSequence.timer=erzTicks;
   if(erzTicks>0){int remaining=k->originPos.x-fixed(88)-m->position.x,speed=MAX(fixed(13),(k->originPos.x+fixed(296))/90);m->velocity.x=remaining>0?MIN(remaining,MIN(speed,MAX(fixed(2),remaining/6))):0;}

   int done=ERZStart_Cutscene_EnterEggman(&erzSequence);*camera=oldCamera;ScreenInfo->size.x=w;ScreenInfo->center.x=c;
   if(done){m->originPos.x=m->position.x;erzIntroStage=2;erzTicks=0;logLine("ERZ cinematic: native ruby struggle");}else erzTicks++;
  }else if(erzIntroStage==2){erzSequence.timer=erzTicks;if(ERZStart_Cutscene_EggmanKingWrestling(&erzSequence)){erzIntroStage=3;erzTicks=0;erzFlashFrames=48;logLine("ERZ cinematic: clash flash");}else erzTicks++;}
  else{if(erzTicks==0){erzSequence.timer=0;ERZStart_Cutscene_PostWrestleFadeIn(&erzSequence);erzShiftMachine(0,fixed(erzHoverX+240)-(m->position.x),-fixed(512)-m->position.y);m->originPos=m->position;for(int n=4;n<8;n++){EntityKleptoMobile*a=RSDK_GET_ENTITY(boss.base+n,KleptoMobile);if(n!=6){a->position=m->position;a->velocity=(Vector2){0,0};a->armBezierPos=m->position;for(int j=0;j<10;j++)a->armPositions[j]=m->position;}}k->state=PhantomKing_State_RubyHoldHover;for(int n=0;n<7;n++)ERZStart->emeralds[n]->visible=true;}if(++erzTicks>=48){boss.phase=1;erzTicks=0;ERZStart->timer=0;}}
 }
 else if(boss.phase==1){erzSequence.timer++;if(ERZStart_Cutscene_PreparePlayerTransform(&erzSequence)){boss.phase=2;erzTicks=0;}}
 else if(boss.phase==2){erzSequence.timer++;if(!erzTicks&&ERZStart_Cutscene_PlayerTransform(&erzSequence))erzTicks=1;if(erzTicks&&p->superState==SUPERSTATE_SUPER&&p->animator.animationID!=ANI_TRANSFORM)erzStartFlight();}
 else{
  if(ERZStart->superDashCooldown>0)ERZStart->superDashCooldown--;
  int owned=0;foreach_all(Ring,ownedRing){if(ownedRing->speed==ERZ_RING_TAG)owned++;}SceneInfo->entity=(Entity*)RSDK_GET_ENTITY(boss.base+15,RingField);SceneInfo->entitySlot=boss.base+15;if(owned<64)RingField_Update();
  foreach_all(Ring,r){if(r->speed!=ERZ_RING_TAG)continue;if(r->state==Ring_State_Normal){r->position.x+=r->velocity.x;r->position.y+=r->velocity.y;}if(r->position.x<-fixed(96)||r->position.x>fixed(worldW+96)||r->position.y<-fixed(96)||r->position.y>fixed(worldH+96))destroyEntity(r);}
  if(erzCompletedKing&&erzCompletedEggman){boss.phase=4;erzEndingTicks=0;RSDK_GET_ENTITY(boss.base+15,RingField)->running=false;p->velocity=(Vector2){0,0};p->state=Player_State_Static;p->interaction=false;logLine("ERZ final white cover begins after native destruction");}
 }
 SceneInfo->entity=save;SceneInfo->entitySlot=slot;
}
int Desktop_ERZUpdate(Entity*e){
 if(!Desktop_ERZActive())return 0;if(Desktop_ERZHeld())return 1;
 if(boss.phase<3){if(boss.phase<3){if(e->classID==PhantomKing->classID){EntityPhantomKing*k=(void*)e;StateMachine_Run(k->state);}else{EntityKleptoMobile*m=(void*)e;KleptoMobile_HandleAnimations();StateMachine_Run(m->state);}}return 1;}
 int isKing=e->classID==PhantomKing->classID;int core=isKing?((EntityPhantomKing*)e)->type==PHANTOMKING_KING:((EntityKleptoMobile*)e)->type==KLEPTOMOBILE_EGGMAN;
 if(!core)return 0;if(boss.phase>=4)return 1;
 Vector2 before=e->position;
 int oldB=Zone->cameraBoundsB[0],oldT=Zone->cameraBoundsT[0];Zone->cameraBoundsB[0]=worldH;Zone->cameraBoundsT[0]=0;
 EntityPlayer*p=player();int shift=0;if(e->position.y>=0&&e->position.y<fixed(worldH)&&!boss.finish){int delta=p->position.x-e->position.x;if(delta>fixed(worldW/2))shift=-fixed(worldW);else if(delta<-fixed(worldW/2))shift=fixed(worldW);p->position.x+=shift;}
 if(isKing){EntityPhantomKing*k=(void*)e;if(k->invincibilityTimer>0)k->invincibilityTimer--;StateMachine_Run(k->state);if(!k->classID)erzCompletedKing=1;}
 else{EntityKleptoMobile*m=(void*)e;KleptoMobile_HandleAnimations();StateMachine_Run(m->state);if(m->health<=0&&(m->state==KleptoMobile_State_Explode||m->state==StateMachine_None)&&m->position.y>=fixed(worldH+128)){if(!PhantomKing->defeated&&m->state!=StateMachine_None)KleptoMobile_SwitchToKing();for(int n=4;n<8;n++)destroyEntitySlot(boss.base+n);erzCompletedEggman=1;}}
 p->position.x-=shift;Zone->cameraBoundsB[0]=oldB;Zone->cameraBoundsT[0]=oldT;
 if(e->classID&&e->position.y>=-fixed(128)&&e->position.y<=fixed(worldH+64)){int dx=0;if(e->position.x<-fixed(96))dx=fixed(worldW+192);else if(e->position.x>fixed(worldW+96))dx=-fixed(worldW+192);if(dx)erzShiftMachine(isKing,dx,0);}
 if(e->classID&&(abs(e->position.x-before.x)>fixed(96)||abs(e->position.y-before.y)>fixed(96)))Desktop_ERZAppear(e);
 return 1;
}

// Preserve native edge entries and untargeted trajectories across the desktop arena.
int Desktop_ERZRingSpawn(Vector2*pos){return 0;}

static void erzFlashState(void){RSDK_THIS(PhantomRuby);if(--self->timer<=0)destroyEntity(self);}
static void erzRubyFlash(Vector2 pos){EntityPhantomRuby*r=CREATE_ENTITY(PhantomRuby,NULL,pos.x,pos.y);PhantomRuby_SetupFlash(r);r->state=erzFlashState;r->timer=38;r->drawFX=FX_FLIP|FX_SCALE;r->scale=(Vector2){1536,1536};r->flashAnimator.speed=128;r->active=ACTIVE_NORMAL;r->isPermanent=false;}
void Desktop_ERZTeleport(Vector2 from,Vector2 to){if(!Desktop_ERZActive())return;Desktop_ERZAppear((Entity*)ERZStart->eggman);erzRubyFlash(from);erzRubyFlash(to);}
