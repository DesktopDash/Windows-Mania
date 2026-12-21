void HeavyShinobi_Hit(void);
// Additional native encounter adapters and rush completion.
static int bossRushStarting;
static void bossGiftRing(void){
    int count=0;
    for(int slot=0;slot<DESKTOP_PARTY_COUNT;slot++){
        EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);
        if(!combatAlive(p)||coopDead[slot]||bossOpponentActor(p))continue;
        if(slot&& !p->sidekick && !Desktop_IsControlled(p))continue;
        Player_GiveRings(p,3,false);count++;
    }
    if(count)RSDK.PlaySfx(Ring->sfxRing,false,255);
    char line[100];snprintf(line,sizeof(line),"RUSH direct gift players=%d ringsEach=3",count);logLine(line);
}
static void bossPlayerDied(void){if(!boss.kind&&!bossRush)return;if(keepBossesAfterDeath){bossRetainedDeath=1;logLine("BOSS encounter retained after defeat");return;}bossRestartKind=0;bossRush=0;saveOption("BossRush",0);clearBossEncounter();logLine("BOSS player defeated; encounter removed without reset");}
static void spawnShinobi(void){
    if(!bossLoad("Ice","PSZ2")||!bossLoad("HeavyShinobi","PSZ2")){logLine("SHINOBI assets unavailable");removeBosses();return;}
    // Ice may already be attached by Shiversaw with the Act 1 sheet, which
    // lacks the frozen-player animations. Re-select this encounter's sheet.
    Ice->aniFrames=RSDK.LoadSpriteAnimation("PSZ2/Ice.bin",SCOPE_STAGE);
    HeavyShinobi->health=8;memset(HeavyShinobi->storedIDs,0,sizeof(HeavyShinobi->storedIDs));for(int n=0;n<4;n++)RSDK.SetSpriteAnimation(-1,0,&HeavyShinobi->fxTrailAnimator[n],true,0);HeavyShinobi->invincibilityTimer=0;HeavyShinobi->activeShurikens=0;
    EntityHeavyShinobi*h=CREATE_ENTITY(HeavyShinobi,INT_TO_VOID(SHINOBI_MAIN),fixed(wx((mainMonitor.left+mainMonitor.right)/2)),fixed(wy((mainMonitor.top+mainMonitor.bottom)/2)));
    h->active=ACTIVE_NORMAL;h->visible=true;boss.root=bossSlot=RSDK.GetEntitySlot(h);bossTheme(3);
    Entity*save=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)h;SceneInfo->entitySlot=boss.root;HeavyShinobi_StartJump();h->velocity.x=0;SceneInfo->entity=save;SceneInfo->entitySlot=slot;
    for(int n=0;n<16;n++)HeavyShinobi->storePos[n]=h->position;
    logLine("SHINOBI native jump/parry/glitch/slash/shuriken encounter spawned");
}
int Desktop_ShinobiUpdate(EntityHeavyShinobi*h){
    if(!ready||boss.kind!=4)return 0;
    if(Desktop_ItemHeld(h)||DebugMode->debugActive)return 1;
    int l=Zone->cameraBoundsL[0],r=Zone->cameraBoundsR[0],b=Zone->cameraBoundsB[0];
    Zone->cameraBoundsL[0]=wx(mainMonitor.left);Zone->cameraBoundsR[0]=wx(mainMonitor.right);Zone->cameraBoundsB[0]=bossFloor(h->position.x>>16);
    if(h->type==SHINOBI_MAIN){int count=0;for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){EntityHeavyShinobi*a=RSDK_GET_ENTITY(s,HeavyShinobi);if(a->classID==HeavyShinobi->classID&&a->type==SHINOBI_ASTERON&&(a->state==HeavyShinobi_StateAsteron_Thrown||a->state==HeavyShinobi_StateAsteron_Explode))count++;}HeavyShinobi->activeShurikens=count;}
    if(h->type==SHINOBI_MAIN&&h->state==HeavyShinobi_State_Finished){RSDK.ProcessAnimation(&h->mainAnimator);h->position.y+=h->velocity.y;h->velocity.y+=0x2800;if(h->position.y>fixed(worldH+96))destroyEntity(h);}
    else StateMachine_Run(h->state);
    if(h->classID==HeavyShinobi->classID&&h->type==SHINOBI_ASTERON&&h->state==HeavyShinobi_StateAsteron_Thrown){int left=wx(mainMonitor.left)+16,right=wx(mainMonitor.right)-16;if(h->position.x<fixed(left)||h->position.x>fixed(right)){h->position.x=CLAMP(h->position.x,fixed(left),fixed(right));RSDK.SetSpriteAnimation(HeavyShinobi->aniFrames,(h->mainAnimator.frameID>>1)+10,&h->fxAnimator,true,0);h->state=HeavyShinobi_StateAsteron_Explode;RSDK.PlaySfx(HeavyShinobi->sfxStick,false,255);}}
    Zone->cameraBoundsL[0]=l;Zone->cameraBoundsR[0]=r;Zone->cameraBoundsB[0]=b;return 1;
}
void Desktop_ShinobiDefeated(void){if(boss.kind==4)bossFinish();}
static int bossAllowsAutoSuper(void){return boss.kind!=5;}
static int bossOpponentIgnores(Entity*e){return boss.kind==5&&ItemBox&&e->classID==ItemBox->classID&&((EntityItemBox*)e)->type==ITEMBOX_SUPER;}
static void spawnSonicBoss(void){
    boss.superMonitorSlot=-1;
    boss.homeX=wx((mainMonitor.left+mainMonitor.right)/2);boss.homeY=bossFloor(boss.homeX)-20;
    int freeIndex=DESKTOP_REGULAR_OPPONENTS;
    if(chaosCurrent){freeIndex=-1;for(int n=0;n<DESKTOP_REGULAR_OPPONENTS;n++)if(!opponents[n].active&&(opponentSlots[n]!=SLOT_PLAYER2||!buddyCharacter)){freeIndex=n;break;}if(freeIndex<0){bossSlot=-1;return;}}
    spawningBossOpponent=!chaosCurrent;spawnOpponent(0,boss.homeX,boss.homeY);spawningBossOpponent=0;if(!opponents[freeIndex].active){bossSlot=-1;return;}boss.root=bossSlot=opponentSlots[freeIndex];boss.phase=0;opponents[freeIndex].monitorRolls=2;opponents[freeIndex].controllerEnabled=0;bossTheme(6);
    logLine("SONIC BOSS normal phase spawned at primary monitor center");
}
static int bossOpponentLethal(EntityPlayer*b){
    if(boss.kind!=5||boss.phase!=0||b!=RSDK_GET_ENTITY(boss.root,Player))return 0;
    boss.phase=1;boss.transitionTimer=0;b->deathType=0;b->state=Player_State_Ground;b->onGround=true;b->interaction=false;
    b->groundVel=b->velocity.x=0;b->velocity.y=0;b->rings=0;b->blinkTimer=0;b->invincibleTimer=120;b->nextAirState=b->nextGroundState=StateMachine_None;
    clearOpponentController();opponent.charge=opponent.dropActive=opponent.jump=0;
    RSDK.SetSpriteAnimation(b->aniFrames,ANI_RUN,&b->animator,true,0);logLine("SONIC BOSS lethal normal hit intercepted; returning home to transform");return 1;
}
static void spawnBossSuperMonitor(void){
    if(boss.superMonitorGiven&&!boss.superMonitorBroken&&boss.superMonitorSlot>=RESERVE_ENTITY_COUNT){
        EntityItemBox*old=RSDK_GET_ENTITY(boss.superMonitorSlot,ItemBox);
        if(old->classID==ItemBox->classID&&old->type==ITEMBOX_SUPER&&!old->isContents){if(dragItemSlot==boss.superMonitorSlot){dragItemSlot=-1;releaseGameCapture();}destroyEntity(old);}
    }
    boss.superMonitorGiven=1;EntityPlayer*p=player();int x=CLAMP((p->position.x>>16)+64,20,worldW-20),floor=bossFloor(x);
    if(p->onGround){int feet=(p->position.y>>16)+Player_GetHitbox(p)->bottom;for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(x>=w->l+16&&x<w->rgt-16&&abs(feet-w->t)<4)floor=w->t;}}
    EntityItemBox*m=CREATE_ENTITY(ItemBox,INT_TO_VOID(ITEMBOX_SUPER),fixed(x),fixed(floor-16));m->active=ACTIVE_NORMAL;boss.superMonitorSlot=RSDK.GetEntitySlot(m);boss.superMonitorBorn=frames;
    logLine("SONIC BOSS player S monitor spawned; uncollected replacement in 15 seconds");
}
static int bossOpponentTick(EntityPlayer*b){
    if(boss.kind!=5||b!=RSDK_GET_ENTITY(boss.root,Player))return 0;
    if(boss.phase==1){
        b->deathType=0;b->interaction=false;b->invincibleTimer=120;b->visible=true;
        int dx=Desktop_WrapDistance(fixed(boss.homeX)-b->position.x);
        if(!boss.transitionTimer&&abs(dx)>fixed(6)){b->direction=dx<0?FLIP_X:FLIP_NONE;b->position.x=metalWrapX(b->position.x+(dx<0?-fixed(6):fixed(6)));b->position.y=fixed(boss.homeY);RSDK.ProcessAnimation(&b->animator);return 1;}
        if(!boss.transitionTimer){b->position.x=fixed(boss.homeX);b->position.y=fixed(boss.homeY);b->velocity.y=-fixed(6);b->onGround=false;RSDK.SetSpriteAnimation(b->aniFrames,ANI_JUMP,&b->animator,true,0);}
        b->position.y+=b->velocity.y;b->velocity.y+=0x3800;RSDK.ProcessAnimation(&b->animator);
        if(++boss.transitionTimer>=12){Entity*save=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)b;SceneInfo->entitySlot=boss.root;
            opponent.kind=1;opponent.allowTransform=1;b->rings=300;b->interaction=true;Desktop_BeginPlayerPalette(b);Player_TryTransform(b,0x7F);Desktop_EndPlayerPalette(b);opponent.allowTransform=0;opponentControllerEnabled=0;opponentControllerPrime=1;opponent.flightCooldown=0;opponent.wasFlying=0;opponent.flightAimFrames=0;boss.phase=2;boss.superPhaseBorn=frames;
            SceneInfo->entity=save;SceneInfo->entitySlot=slot;bossTheme(7);logLine("SONIC BOSS super phase started with 300 rings (five minutes)");}
        return 1;
    }
    if(boss.phase==2&&b->superState==SUPERSTATE_SUPER){
        if(!boss.superMonitorGiven&&frames-boss.superPhaseBorn>=5400)spawnBossSuperMonitor();
        else if(boss.superMonitorGiven&&!boss.superMonitorBroken&&frames-boss.superMonitorBorn>=900)spawnBossSuperMonitor();
        EntityPlayer*p=player();
        if(boss.superMonitorBroken&&!boss.superMonitorReset&&p->superState==SUPERSTATE_SUPER&&!p->isTransforming){
            b->rings=300;b->superRingLossTimer=60;boss.superMonitorReset=1;
            logLine("SONIC BOSS player collected gift and transformed; opponent reset to 300 rings");
        }
    }
    if(boss.phase==2&&b->superState==SUPERSTATE_NONE&&!b->isTransforming){boss.phase=3;opponent.kind=0;opponent.flightCooldown=0;bossTheme(6);logLine("SONIC BOSS detransformed; final normal phase can be defeated");}
    return 0;
}
static void bossOpponentDefeated(void){if(boss.kind==5&&opponentSlots[opponentIndex]==boss.root)bossFinish();}
static void bossPerfect(void){opponentFinishEncounter();
    if(bossLoad("BSS_Message","SpecialBS")){
        EntityBSS_Message*m=CREATE_ENTITY(BSS_Message,INT_TO_VOID(BSS_MESSAGE_PERFECT),fixed(wx((mainMonitor.left+mainMonitor.right)/2)),fixed(wy((mainMonitor.top+mainMonitor.bottom)/2)));
        m->drawGroup=14;m->fadeEnabled=false;logLine("RUSH PERFECT native Blue Spheres message animation started");
    }
    bossCelebration=1;bossVictoryBegin();musicFadeTicks=musicFadeIn=0;
    Music_ClearMusicStack();destroyEntitySlot(SLOT_MUSIC);originalStopChannel(0);Music->activeTrack=TRACK_ACTCLEAR;Music->channelID=0;globals->suppressAutoMusic=true;musicPlayingKind=2;
    originalPlayStream("ActClear.ogg",0,0,0,true);RSDK.SetChannelAttributes(0,musicEnabled?1.0f:effectsEnabled?0.5f:0,0,1);
    logLine("RUSH complete; ActClear jingle and character victory animations started");
}
int Desktop_BSSMessageDraw(EntityBSS_Message*m){
    if(!ready)return 0;
    Vector2 pos={m->position.x-fixed(m->messageFinishTimer),m->position.y};RSDK.DrawSprite(&m->leftAnimator,&pos,false);
    pos.x=m->position.x+fixed(m->messageFinishTimer);RSDK.DrawSprite(&m->rightAnimator,&pos,false);return 1;
}

int Desktop_BossMonitorProtected(EntityPlayer*p,EntityItemBox*m){return boss.kind==5&&boss.superMonitorGiven&&RSDK.GetEntitySlot(m)==boss.superMonitorSlot&&Desktop_IsOpponent(p);}
void Desktop_BossMonitorBroken(EntityPlayer*p,EntityItemBox*m){
    if(boss.kind==5&&boss.phase==2&&boss.superMonitorGiven&&RSDK.GetEntitySlot(m)==boss.superMonitorSlot&&p==player())boss.superMonitorBroken=1;
}
int Desktop_BossSuperMonitor(EntityPlayer*p,EntityItemBox*m){
    if(boss.kind!=5||!boss.superMonitorGiven||RSDK.GetEntitySlot(m)!=boss.superMonitorSlot)return 0;
    if(p!=player()||!boss.superMonitorBroken)return 1;
    p->rings=200;p->superRingLossTimer=60;bossSuperOverride=1;Player_TryTransform(p,0x7F);bossSuperOverride=0;return 1;
}
