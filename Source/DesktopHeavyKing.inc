// Native Hidden Palace emerald platforms, claw, charging and three attack patterns.
static int kingCenter,kingFloor,kingStarter,kingCount,kingAge,kingJump[DESKTOP_ACTOR_COUNT];
void Desktop_KingChain(EntityKingClaw*c){if(!ready||boss.kind!=25)return;int top=wy(mainMonitor.top);Vector2 pos=c->chainPos[0];for(pos.y-=fixed(16);pos.y>=fixed(top);pos.y-=fixed(16))RSDK.DrawSprite(&c->chainAnimator,&pos,false);}
int Desktop_HeavyKingActive(void){return ready&&boss.kind==25;}
static int kingEntity(Entity*e){return chaosSame(e)&&Desktop_HeavyKingActive()&&e&&e->classID&&((HeavyKing&&e->classID==HeavyKing->classID)||(KingClaw&&e->classID==KingClaw->classID)||(HPZEmerald&&e->classID==HPZEmerald->classID)||(KingAttack&&e->classID==KingAttack->classID)||(Button&&e->classID==Button->classID&&RSDK.GetEntitySlot(e)==kingStarter));}
static void kingClear(void){if(bossArena)bossArena(0,NULL);if(HeavyKing)RSDK.StopSfx(HeavyKing->sfxTwinCharge);if(KingAttack)RSDK.StopSfx(KingAttack->sfxElecPulse);if(KingClaw)KingClaw->active=ACTIVE_NORMAL;}
static void kingShift(int dx,int dy){
 kingCenter+=dx>>16;kingFloor+=dy>>16;arenaLockLeft+=dx>>16;arenaLockRight+=dx>>16;arenaLockTop+=dy>>16;arenaLockBottom+=dy>>16;int d[]={dx>>16,dy>>16};if(bossArena)bossArena(2,d);
 HeavyKing->boundsL+=dx;HeavyKing->boundsM+=dx;HeavyKing->boundsR+=dx;HeavyKing->startY+=dy;HeavyKing->spinRaySpawnPos+=dy;
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!kingEntity(e))continue;e->position.x+=dx;e->position.y+=dy;
 if(e->classID==HeavyKing->classID){EntityHeavyKing*h=(EntityHeavyKing*)e;h->originPos.x+=dx;h->originPos.y+=dy;}
 if(e->classID==HPZEmerald->classID){EntityHPZEmerald*g=(EntityHPZEmerald*)e;g->startPos.x+=dx;g->startPos.y+=dy;}
 if(e->classID==KingClaw->classID)((EntityKingClaw*)e)->targetY+=dy;
 }
}
static void kingActivate(void){if(boss.kind!=25||boss.phase)return;boss.phase=1;kingAge=0;boss.entryTicks=0;destroyEntitySlot(kingStarter);int enable=1;bossArena(4,&enable);EntityHeavyKing*h=RSDK_GET_ENTITY(boss.root,HeavyKing);h->visible=true;h->active=ACTIVE_NORMAL;h->claw->active=ACTIVE_NORMAL;h->claw->visible=true;h->claw->state=KingClaw_State_EnterClaw;bossTheme(3);RSDK.PlaySfx(HeavyKing->sfxImpact6,false,255);}
static void kingTick(void){
 if(boss.kind!=25)return;if(boss.phase){kingAge++;boss.entryTicks=MIN(24,boss.entryTicks+1);return;}
 Hitbox box={-24,-8,24,8};EntityButton*b=RSDK_GET_ENTITY(kingStarter,Button);for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if((p!=player()&&!Desktop_IsControlled(p))||!combatAlive(p))continue;if(!p->onGround&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP)kingJump[s]=1;if(kingJump[s]&&Player_CheckCollisionPlatform(p,b,&box)){kingActivate();break;}}
}
static void spawnHeavyKingBoss(void){
 const char*names[]={"HeavyKing","KingClaw","HPZEmerald","KingAttack","FXSpinRay","FXExpandRing","Button"};for(int n=0;n<7;n++)if(!bossLoad(names[n],"LRZ3")){removeBosses();return;}
 HMODULE mod=GetModuleHandle(NULL);bossArena=(void*)GetProcAddress(mod,"Desktop_BossArena");bossArenaRender=(void*)GetProcAddress(mod,"Desktop_BossArenaRender");bossArenaComposite=(void*)GetProcAddress(mod,"Desktop_BossArenaComposite");int(*layout)(const char*,const char*,int*,int)=(void*)GetProcAddress(mod,"Desktop_BossLayout");int rows[2048*12],count=layout?layout("LRZ3","1",rows,2048):0;
 int base=bossBlock(12);if(base<0||!count||!bossArena){removeBosses();return;}boss.base=boss.root=bossSlot=base;kingStarter=base+11;kingCount=12;kingCenter=wx((mainMonitor.left+mainMonitor.right)/2);kingFloor=bossFloor(kingCenter)-16;arenaLockLeft=0;arenaLockRight=worldW;arenaLockTop=MAX(wy(mainMonitor.top),kingFloor-360);arenaLockBottom=kingFloor;
 int data[]={23,2880,2240,kingCenter,kingFloor,320,-384,16};if(!bossArena(1,data)){removeBosses();return;}int enable=0;bossArena(4,&enable);
 Entity*save=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;
 RSDK.ResetEntitySlot(base,HeavyKing->classID,NULL);EntityHeavyKing*h=RSDK_GET_ENTITY(base,HeavyKing);h->state=StateMachine_None;h->active=ACTIVE_NEVER;h->visible=false;h->isPermanent=true;
 RSDK.ResetEntitySlot(base+1,KingClaw->classID,NULL);EntityKingClaw*c=RSDK_GET_ENTITY(base+1,KingClaw);c->position=(Vector2){fixed(kingCenter),fixed(kingFloor-320)};SceneInfo->entity=(Entity*)c;SceneInfo->entitySlot=base+1;KingClaw_Create(NULL);c->isPermanent=true;c->active=ACTIVE_NEVER;c->visible=false;h->claw=c;
 int n=2;for(int i=0;i<count;i++){int*r=rows+i*12;if(r[0]!=39||n>=11)continue;RSDK.ResetEntitySlot(base+n,HPZEmerald->classID,NULL);EntityHPZEmerald*g=RSDK_GET_ENTITY(base+n,HPZEmerald);g->type=r[4];g->position=(Vector2){r[2]+fixed(kingCenter-2880),r[3]+fixed(kingFloor-2240)};SceneInfo->entity=(Entity*)g;SceneInfo->entitySlot=base+n;HPZEmerald_Create(NULL);g->active=ACTIVE_NORMAL;g->isPermanent=true;if(!g->type)h->masterEmerald=c->masterEmerald=g;n++;}
 if(!h->masterEmerald){SceneInfo->entity=save;SceneInfo->entitySlot=slot;removeBosses();return;}
 HeavyKing->boundsL=fixed(kingCenter-160);HeavyKing->boundsM=fixed(kingCenter);HeavyKing->boundsR=fixed(kingCenter+96);HeavyKing->spinRaySpawnPos=fixed(kingFloor);HeavyKing->startY=fixed(kingFloor-200);
 RSDK.ResetEntitySlot(kingStarter,Button->classID,NULL);EntityButton*b=RSDK_GET_ENTITY(kingStarter,Button);b->position=(Vector2){fixed(kingCenter-240),fixed(bossFloor(kingCenter)-24)};b->active=ACTIVE_NORMAL;b->isPermanent=true;memset(kingJump,0,sizeof(kingJump));kingAge=0;
 SceneInfo->entity=save;SceneInfo->entitySlot=slot;bossMusicSilence=0;restoreDesktopMusic();kingActivate();logLine("HEAVYKING native shrine and claw start automatically");
}
int Desktop_HeavyKingUpdate(EntityHeavyKing*h){
 if(!Desktop_HeavyKingActive())return 0;if(!boss.phase||additionalHeld()||DebugMode->debugActive)return 1;bool32 clock=SceneInfo->timeEnabled;Desktop_BossPalette(1);RSDK.ProcessAnimation(&h->bodyAnimator);RSDK.ProcessAnimation(&h->scepterAnimator);if(h->invincibilityTimer)h->invincibilityTimer--;
 if(boss.phase==1){HeavyKing_HandleClawMovement();if(kingAge==420){h->claw->timer=0;h->claw->state=KingClaw_State_Grab;}if(kingAge>=960){h->claw->state=KingClaw_State_Swinging;h->claw->timer=128;h->masterEmerald->onGround=false;h->masterEmerald->velocity.y=0;h->velocity=(Vector2){fixed(1),-fixed(2)};h->timer=0;h->onGround=false;h->state=HeavyKing_State_JumpToTargetEmerald;h->targetEmerald=RSDK_GET_ENTITY(boss.base+4,HPZEmerald);RSDK.SetSpriteAnimation(HeavyKing->aniFrames,3,&h->bodyAnimator,true,6);RSDK.SetSpriteAnimation(HeavyKing->aniFrames,12,&h->scepterAnimator,true,6);RSDK.PlaySfx(HeavyKing->sfxImpact5,false,255);boss.phase=2;}}
 else if(h->state==HeavyKing_State_Finish){HeavyKing_HandleClawMovement();if(h->position.y<fixed(wy(mainMonitor.top)-192)){destroyEntity(h->claw);destroyEntity(h);bossFinish();}}
 else StateMachine_Run(h->state);
 Desktop_BossPalette(0);SceneInfo->timeEnabled=clock;return 1;
}
