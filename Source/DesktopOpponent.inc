int Desktop_IsControlled(EntityPlayer*);
int Desktop_PlayerPhases(EntityPlayer*p);
void Desktop_BeginPlayerPalette(EntityPlayer*p);
void Desktop_EndPlayerPalette(EntityPlayer*p);
int Desktop_OpponentRingTouch(EntityPlayer*b,EntityRing*r);
static int opponentBefore(EntityPlayer*b);
static int opponentLatchWall(EntityPlayer*p,Surface*w,int side);
int Desktop_OpponentLate(EntityPlayer*b);
int Desktop_OpponentCanTransform(EntityPlayer*p);
int Desktop_OpponentSuperMonitor(EntityPlayer*p);
static void Desktop_OpponentInput(void);
static void Desktop_OpponentManualInput(void);
static void Desktop_OpponentClimb(void);
static void opponentPreciseFlight(EntityPlayer*b);
// Independent native opponents share the four native player slots with the leader and buddy.

static int opponentSeekDistance(int dx){return Desktop_WrapDistance(dx);}
static EntityPlayer *opponentPlayer(void){return RSDK_GET_ENTITY(opponentSlots[opponentIndex],Player);}
static int opponentIndexFor(EntityPlayer*p){for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)if(opponents[n].active&&p==RSDK_GET_ENTITY(opponentSlots[n],Player)&&p->classID==Player->classID)return n;return -1;}
static int opponentTeammate(EntityPlayer*p){return controlledOpponentCoop&&(p==player()||(buddyCharacter&&p==RSDK_GET_ENTITY(SLOT_PLAYER2,Player))||(Desktop_IsControlled(p)&&!bossOpponentActor(p)));}
static int opponentFriendly(EntityPlayer*a,EntityPlayer*b){return opponentTeammate(a)&&opponentTeammate(b);}
static void opponentRecount(void){hostileCPU=0;for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)hostileCPU+=opponents[n].active;}

int Desktop_IsOpponent(EntityPlayer*p){return opponentIndexFor(p)>=0;}
int Desktop_IsInactive(EntityPlayer*p){int s=RSDK.GetEntitySlot(p),n=opponentIndexFor(p);return (s>=0&&s<DESKTOP_PARTY_COUNT&&coopActive&&coopDead[s])||(n>=0&&(opponents[n].dying||opponents[n].waitingRespawn))||(p->sidekick&&buddyDying);}
int Desktop_IsControlled(EntityPlayer*p){if(autoOwned(p))return autoManual(p);if(nativeBossMode())return nativeBossControlled(p);int n=opponentIndexFor(p);return n>=0?opponents[n].manual:buddyCharacter&&buddyManual&&p==RSDK_GET_ENTITY(SLOT_PLAYER2,Player);}
static int combatAlive(EntityPlayer*p){int n=opponentIndexFor(p),s=RSDK.GetEntitySlot(p);return !(s>=0&&s<DESKTOP_PARTY_COUNT&&coopDead[s])&&p->classID==Player->classID&&p->interaction&&!p->deathType&&p->state!=Player_State_Death&&p->state!=Player_State_Drown&&p->state!=Player_State_HoldRespawn&&(n<0||(!opponents[n].dying&&!opponents[n].waitingRespawn))&&!(p->sidekick&&buddyDying);}
static EntityPlayer*nearestRival(EntityPlayer*b){EntityPlayer*best=player();int distance=INT_MAX;for(int s=0;s<DESKTOP_ACTOR_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p==b||!combatAlive(p)||opponentFriendly(p,b))continue;int d=abs(Desktop_WrapDistance(p->position.x-b->position.x))+abs(p->position.y-b->position.y);if(d<distance){best=p;distance=d;}}return best;}
static int combatHurt(EntityPlayer*victim,EntityPlayer*source){Entity*save=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)victim;SceneInfo->entitySlot=RSDK.GetEntitySlot(victim);int hit=Player_Hurt(victim,source);SceneInfo->entity=save;SceneInfo->entitySlot=slot;return hit;}

static void Desktop_OpponentInput(void);
static int testOpponentChance=-1;
static const int opponentCharacters[]={ID_SONIC,ID_SONIC,ID_TAILS,ID_KNUCKLES,ID_MIGHTY,ID_RAY};
static const char*opponentNames[]={"Sonic opponent","Super Sonic opponent","Tails opponent","Knuckles opponent","Mighty opponent","Ray opponent"};
static int opponentPalette(int character){switch(character){case ID_TAILS:return PLAYER_PALETTE_INDEX_TAILS;case ID_KNUCKLES:return PLAYER_PALETTE_INDEX_KNUX;case ID_MIGHTY:return PLAYER_PALETTE_INDEX_MIGHTY;case ID_RAY:return PLAYER_PALETTE_INDEX_RAY;default:return PLAYER_PALETTE_INDEX_SONIC;}}
static const uint32*opponentColors(int character){switch(character){case ID_TAILS:return Player->superPalette_Tails;case ID_KNUCKLES:return Player->superPalette_Knux;case ID_MIGHTY:return Player->superPalette_Mighty;case ID_RAY:return Player->superPalette_Ray;default:return Player->superPalette_Sonic;}}
static uint16 opponentFrames(int character){switch(character){case ID_TAILS:return Player->tailsFrames=RSDK.LoadSpriteAnimation("Players/Tails.bin",SCOPE_STAGE);case ID_KNUCKLES:return Player->knuxFrames=RSDK.LoadSpriteAnimation("Players/Knux.bin",SCOPE_STAGE);case ID_MIGHTY:return Player->mightyFrames=RSDK.LoadSpriteAnimation("Players/Mighty.bin",SCOPE_STAGE);case ID_RAY:return Player->rayFrames=RSDK.LoadSpriteAnimation("Players/Ray.bin",SCOPE_STAGE);default:return Player->sonicFrames;}}
static void Desktop_OpponentClimb(void);
static int opponentLatchWall(EntityPlayer*,Surface*,int);


int Desktop_PlayerPhasesCurrent(EntityPlayer*p){return Desktop_IsOpponent(p)&&opponent.kind==1&&p->superState==SUPERSTATE_SUPER&&!opponent.dying;}
void Desktop_BeginPlayerPaletteCurrent(EntityPlayer*p){if(!Desktop_IsOpponent(p))return;for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++){
    opponent.savedColors[c]=RSDK.GetPaletteEntry(0,opponent.paletteIndex+c);
    RSDK.SetPaletteEntry(0,opponent.paletteIndex+c,opponent.colors[c]);}}
void Desktop_EndPlayerPaletteCurrent(EntityPlayer*p){if(!Desktop_IsOpponent(p))return;for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++){
    opponent.colors[c]=RSDK.GetPaletteEntry(0,opponent.paletteIndex+c);
    RSDK.SetPaletteEntry(0,opponent.paletteIndex+c,opponent.savedColors[c]);}}
static void opponentTookControl(void){
    EntityPlayer*b=opponentPlayer();b->controlLock=0;b->interaction=true;b->isGhost=false;
    b->nextGroundState=b->nextAirState=StateMachine_None;
    if(b->onGround){b->state=Player_State_Ground;b->groundVel=b->velocity.x=0;RSDK.SetSpriteAnimation(b->aniFrames,ANI_IDLE,&b->animator,true,0);}
    else if(b->state==Player_State_DropDash){b->state=Player_State_Air;b->jumpAbilityState=1;RSDK.SetSpriteAnimation(b->aniFrames,ANI_JUMP,&b->animator,true,0);}
    opponent.charge=opponent.jump=opponent.stuck=opponent.dropActive=opponent.flightJump=0;opponent.cooldown=30;}
static void clearOpponentController(void){opponentManual=0;opponent.controllerDevice=-1;opponent.jumpOld=0;memset(&opponent.input,0,sizeof(opponent.input));opponentControllerEnabled=0;}
static void setOpponentController(int enabled){if(enabled&&(!hostileCPU||opponent.dying))return;opponentControllerEnabled=enabled;opponentManual=controllerManual=buddyManual=0;opponent.stuck=opponent.charge=0;buddyDevice=-1;buddyJumpOld=0;if(enabled){buddyControllerEnabled=0;saveOption("BuddyController",0);}}
static void Desktop_OpponentManualInputCurrent(void){EntityPlayer*p=(EntityPlayer*)SceneInfo->entity;RSDKControllerState*c=&opponent.input;p->left=c->keyLeft.down&&!c->keyRight.down;p->right=c->keyRight.down&&!c->keyLeft.down;p->up=c->keyUp.down&&!c->keyDown.down;p->down=c->keyDown.down&&!c->keyUp.down;p->jumpPress=c->keyC.press;p->jumpHold=c->keyC.down;desktopControllerTransform(p,c);}
static void removeCurrentOpponent(void){
    if(opponent.instaSlot>=RESERVE_ENTITY_COUNT&&Shield){EntityShield*fx=RSDK_GET_ENTITY(opponent.instaSlot,Shield);if(fx->classID==Shield->classID&&fx->player==opponentPlayer())destroyEntity(fx);}
    clearOpponentController();if(dragging&&dragPlayerSlot==opponentSlots[opponentIndex]){dragging=0;releaseGameCapture();}
    if(hostileCPU){destroyEntitySlot(Desktop_PlayerAuxSlot(opponentPlayer(),0));destroyEntitySlot(Desktop_PlayerAuxSlot(opponentPlayer(),1));destroyEntitySlot(opponentSlots[opponentIndex]);}
    if(opponentSlots[opponentIndex]<4)globals->playerID&=~(0xFFU<<(opponentSlots[opponentIndex]*8));memset(&opponent,0,sizeof(opponent));opponentRecount();
}
static void removeOpponent(void){if(rivalWaiting)rivalRespawnRequested=1;int saved=opponentIndex;for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++){opponentIndex=n;if(opponent.active)removeCurrentOpponent();}opponentIndex=saved;}
static void removeOneOpponent(EntityPlayer*p){if(rivalWaiting)rivalRespawnRequested=1;int n=opponentIndexFor(p);if(n<0)return;int saved=opponentIndex;opponentIndex=n;removeCurrentOpponent();opponentIndex=saved;}
static void spawnOpponent(int kind,int x,int y){
    if(autoActive()&&spawningBossOpponent)autoSet(0);
    kind=CLAMP(kind,0,5);int savedOpponent=opponentIndex,chosen=-1;for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)if((spawningBossOpponent?n==DESKTOP_REGULAR_OPPONENTS:autoActive()?opponentSlots[n]>=autoCount:n<DESKTOP_REGULAR_OPPONENTS)&&!opponents[n].active&&(opponentSlots[n]!=SLOT_PLAYER2||!buddyCharacter)){chosen=n;break;}if(chosen<0){logLine("OPPONENT player slots full; existing opponents retained");return;}opponentIndex=chosen;if(opponentSlots[chosen]>=1&&opponentSlots[chosen]<=4)playerKeyboardJoinReady[opponentSlots[chosen]-1]=0;memset(&opponent,0,sizeof(opponent));opponent.active=1;opponent.controllerDevice=-1;int character=opponentCharacters[kind],palette=opponentPalette(character);const uint32*normalColors=opponentColors(character);uint32 colors[PLAYER_PRIMARY_COLOR_COUNT];for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++)colors[c]=RSDK.GetPaletteEntry(0,palette+c);
    Entity*spawnContext=SceneInfo->entity;uint16 spawnSlot=SceneInfo->entitySlot;SceneInfo->entitySlot=opponentSlots[opponentIndex];
    Player->playerCount=DESKTOP_ACTOR_COUNT;RSDK.ResetEntitySlot(opponentSlots[opponentIndex],Player->classID,NULL);
    EntityPlayer*b=opponentPlayer();SceneInfo->entity=(Entity*)b;b->playerID=opponentSlots[opponentIndex];b->sidekick=false;Player_ChangeCharacter(b,character);
    b->position=(Vector2){fixed(CLAMP(x,20,worldW-20)),fixed(y)};b->velocity=(Vector2){0,0};b->groundVel=0;
    b->state=Player_State_Air;b->stateInput=Desktop_OpponentInput;b->statePeelout=character==ID_SONIC?Player_Action_Peelout:StateMachine_None;
    b->left=b->right=b->up=b->down=b->jumpPress=b->jumpHold=false;b->controlLock=0;b->stateInputReplay=StateMachine_None;
    b->nextAirState=b->nextGroundState=StateMachine_None;b->camera=NULL;b->interaction=b->visible=true;
    b->active=ACTIVE_NORMAL;b->tileCollisions=TILECOLLISION_DOWN;b->deathType=0;b->forceRespawn=false;
    b->onGround=false;b->rings=2;b->shield=SHIELD_NONE;b->lives=1;b->ringExtraLife=100;b->score1UP=50000;
    b->isGhost=false;b->superState=SUPERSTATE_NONE;b->isTransforming=false;b->blinkTimer=60;b->angle=b->rotation=b->collisionMode=0;
    opponentRecount();if(b->playerID<4)globals->playerID=(globals->playerID&~(0xFFU<<(b->playerID*8)))|((uint32)character<<(b->playerID*8));opponent.paletteIndex=palette;opponentControllerEnabled=1;opponentControllerPrime=1;opponent.kind=kind;if(!bossOpponentMonitorsAllowed())opponent.monitorRolls=2;opponent.monitorDue[0]=RSDK.Rand(1,1800);opponent.monitorDue[1]=RSDK.Rand(1,1801);if(opponent.monitorDue[0]==opponent.monitorDue[1])opponent.monitorDue[1]=1800;if(opponent.monitorDue[0]>opponent.monitorDue[1]){int swap=opponent.monitorDue[0];opponent.monitorDue[0]=opponent.monitorDue[1];opponent.monitorDue[1]=swap;}opponent.target=-1;opponent.previousPosition=opponent.lastProgress=b->position;opponent.progressTarget=-1;opponent.spawnPending=1;opponent.cooldown=60;opponent.bestDistance=abs(Desktop_WrapDistance(player()->position.x-b->position.x))+abs(player()->position.y-b->position.y);
    for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++){opponent.colors[c]=normalColors[c];RSDK.SetPaletteEntry(0,palette+c,colors[c]);}
    RSDK.SetSpriteAnimation(b->aniFrames,ANI_IDLE,&b->animator,true,0);
    if(kind==1){b->rings=90;opponent.allowTransform=1;Desktop_BeginPlayerPalette(b);Player_TryTransform(b,0xFF);Desktop_EndPlayerPalette(b);opponent.allowTransform=0;}
    SceneInfo->entity=spawnContext;SceneInfo->entitySlot=spawnSlot;logLine(opponentNames[kind]);opponentIndex=savedOpponent;
}
static void setHostile(int enabled){if(enabled){EntityPlayer*p=player();spawnOpponent(0,(p->position.x>>16)-96,p->position.y>>16);}else removeOpponent();}
static void opponentRecover(EntityPlayer*b){
    EntityPlayer*p=nearestRival(opponentPlayer());int px=p->position.x>>16,py=p->position.y>>16,chosen=CLAMP(px-96,20,worldW-20);
    int offsets[]={-96,96,-64,64,-128,128};
    for(int n=0;n<6;n++){int x=px+offsets[n];if(wrapScreen){x%=worldW;if(x<0)x+=worldW;}else x=CLAMP(x,20,worldW-20);
        if(abs(Desktop_WrapDistance(fixed(x)-p->position.x))<fixed(48))continue;
        int blocked=0;for(int i=0;i<surfaceCount;i++){Surface*s=&surfaces[i];if(x+10>s->l&&x-10<s->rgt&&py+18>s->t&&py-18<s->b){blocked=1;break;}}
        if(!blocked){chosen=x;break;}}
    b->position=(Vector2){fixed(chosen),p->position.y};b->velocity=(Vector2){0,0};b->groundVel=0;b->onGround=false;
    b->state=Player_State_Air;b->nextAirState=b->nextGroundState=StateMachine_None;b->angle=b->rotation=b->collisionMode=0;
    b->blinkTimer=60;b->controlLock=0;b->tileCollisions=TILECOLLISION_DOWN;opponent.stuck=opponent.charge=opponent.jump=0;
    opponent.lastProgress=b->position;opponent.bestDistance=abs(Desktop_WrapDistance(p->position.x-b->position.x))+abs(p->position.y-b->position.y);opponent.cooldown=60;opponent.recoveries++;logLine("OPPONENT repositioned beside player; health preserved");
}
static int opponentRingReady(EntityRing*r){
    if(r->planeFilter&&opponentPlayer()->collisionPlane!=(((uint8)r->planeFilter-1)&1))return 0;
    if(!r->visible||r->state==Ring_State_Sparkle||r->state==Ring_State_LostFX||r->active==ACTIVE_DISABLED||r->active==ACTIVE_NEVER)return 0;
    if(r->state==Ring_State_Lost&&r->timer<=63)return 0;
    if(r->state==Ring_State_Big&&r->timer<72)return 0;
    return 1;
}
static Vector2 opponentPickupPosition(Entity*e){if(Ring&&e->classID==Ring->classID){EntityRing*r=(EntityRing*)e;if(r->drawPos.x)return r->drawPos;}return e->position;}
int Desktop_OpponentRingTouchCurrent(EntityPlayer*b,EntityRing*r){
    if(!Desktop_IsOpponent(b)||opponent.dying||!b->interaction)return 0;
    Vector2 end=b->position;int dx=Desktop_WrapDistance(end.x-opponent.previousPosition.x),dy=end.y-opponent.previousPosition.y;
    // Follow the native hitbox over this frame's movement, including fast rolls and dashes.
    if(abs(dx)>fixed(64)||abs(dy)>fixed(64))return 0;
    Vector2 ringPosition=r->position;
    int ringDX=Desktop_WrapDistance(r->position.x-end.x);
    if(abs(ringDX)>abs(dx)+fixed(32)||abs(r->position.y-end.y)>abs(dy)+fixed(32))return 0;
    r->position.x=end.x+ringDX;
    int steps=MAX(abs(dx),abs(dy))/fixed(4)+1,hit=0;
    for(int n=0;n<steps&&!hit;n++){b->position.x=end.x-dx+(long long)dx*n/steps;b->position.y=end.y-dy+(long long)dy*n/steps;hit=Player_CheckCollisionTouch(b,r,&Ring->hitbox);}
    b->position=end;r->position=ringPosition;return hit;
}
static int opponentMonitorReachable(EntityPlayer*b,EntityItemBox*m,int slot){
    if(Desktop_PlayerPhases(b))return 1;
    for(int n=0;n<8;n++)if(opponent.blockedMonitors[n]==slot&&frames<opponent.blockedUntil[n]&&abs(m->position.x-opponent.blockedPosition[n].x)<fixed(8)&&abs(m->position.y-opponent.blockedPosition[n].y)<fixed(8))return 0;
    if(windowCollision){int x=m->position.x>>16,y=m->position.y>>16;for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(!w->taskbar&&x>w->l+8&&x<w->rgt-8&&y>w->t+8&&y<w->b-8)return 0;}}
    return 1;
}
static void opponentFindPickup(EntityPlayer*b){
    long long best=193*193,bestSuper=0x7FFFFFFFFFFFFFFFLL;opponent.target=-1;opponent.targetType=0;
    for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){Entity*e=RSDK_GET_ENTITY_GEN(slot);int type=0;if(bossOpponentIgnores(e))continue;
        if(Ring&&e->classID==Ring->classID){EntityRing*r=(EntityRing*)e;if(opponentRingReady(r))type=1;}
        else if(ItemBox&&e->classID==ItemBox->classID){EntityItemBox*m=(EntityItemBox*)e;if(m->visible&&(m->state==ItemBox_State_Idle||m->state==ItemBox_State_Falling||m->state==ItemBox_State_Conveyor)&&m->type!=ITEMBOX_EGGMAN){type=m->type==ITEMBOX_SUPER?3:2;if(type==3&&!opponentMonitorReachable(b,m,slot))type=0;}}
        if(!type)continue;Vector2 position=opponentPickupPosition(e);int dx=Desktop_WrapDistance(position.x-b->position.x)>>16,dy=(position.y-b->position.y)>>16;long long score=(long long)dx*dx+(long long)dy*dy;
        if(type==3){if(score<bestSuper){bestSuper=score;opponent.target=slot;opponent.targetType=3;}}
        else if(bestSuper==0x7FFFFFFFFFFFFFFFLL&&abs(dy)<=128&&score<best){best=score;opponent.target=slot;opponent.targetType=type;}}
}
static void opponentPreciseFlightCurrent(EntityPlayer*b){
    if(!Desktop_IsOpponent(b)||opponentManual||b->state!=ERZStart_State_PlayerSuperFly||respawnTimer||gameOver)return;
    if(nearestRival(opponentPlayer())->superState==SUPERSTATE_SUPER){int dx=Desktop_WrapDistance(nearestRival(opponentPlayer())->position.x-b->position.x),dy=nearestRival(opponentPlayer())->position.y-b->position.y;int vx=CLAMP(dx/4,-fixed(22),fixed(22)),vy=CLAMP(dy/4,-fixed(22),fixed(22));b->velocity.x+=CLAMP(vx-b->velocity.x,-fixed(1),fixed(1));b->velocity.y+=CLAMP(vy-b->velocity.y,-fixed(1),fixed(1));return;}
    // Commit briefly to an aim point. Fast changes of direction can evade pursuit.
    if(opponent.targetType||opponent.flightAimFrames<=0){
        opponent.flightAim=opponent.flightTarget;
        if(!opponent.targetType){opponent.flightAim.x+=fixed(RSDK.Rand(-10,11));opponent.flightAim.y+=fixed(RSDK.Rand(-10,11));}
        opponent.flightAimFrames=b->abilityValues[0]>45?20:(!opponent.targetType&&nearestRival(opponentPlayer())->velocity.y<-fixed(2)&&abs(Desktop_WrapDistance(nearestRival(opponentPlayer())->position.x-b->position.x))<fixed(160)?20:12);
    }else opponent.flightAimFrames--;
    Hitbox*box=Player_GetHitbox(b);int goalY=MIN(opponent.flightAim.y,fixed(worldH-(box?box->bottom:20)-8));
    int dx=opponentSeekDistance(opponent.flightAim.x-b->position.x),dy=goalY-b->position.y;
    int cap=fixed(b->abilityValues[0]>45?22:8),acceleration=0x5000;
    int desiredX=CLAMP(dx/6,-cap,cap),desiredY=CLAMP(dy/6,-cap,cap);
    int targetVX=opponent.flightTargetVelocity.x;
    int liveDX=opponentSeekDistance(opponent.flightTarget.x-b->position.x);
    int runningAway=!opponent.targetType&&abs(targetVX)>fixed(1)&&((liveDX>0&&targetVX>0)||(liveDX<0&&targetVX<0))&&abs(dy)<fixed(96);
    if(runningAway){
        int close=abs(liveDX)<fixed(96)&&abs(dy)<fixed(64);
        if(close){if(opponent.closeGainFrames<90)opponent.closeGainFrames++;}else opponent.closeGainFrames=0;
        int gain=close&&opponent.closeGainFrames<90?0x6000:fixed(3);
        // Slow approach for 90 frames cannot close the last 48 pixels before dodge time expires.
        if(close&&opponent.closeGainFrames<90&&abs(liveDX)<fixed(48))gain=0;
        desiredX=CLAMP(targetVX+(liveDX>0?gain:-gain),-fixed(22),fixed(22));
    }else opponent.closeGainFrames=0;
    if(opponent.dodgeFrames>0){opponent.dodgeFrames--;desiredX=opponent.dodgeVX;desiredY=0;runningAway=1;}
    // A jump over the opponent should not trigger an immediate upward interception.
    if(!opponent.targetType&&abs(dx)<fixed(144)&&dy<0)desiredY=MAX(desiredY,-0x18000);
    b->velocity.x+=CLAMP(desiredX-b->velocity.x,-acceleration,acceleration);b->velocity.y+=CLAMP(desiredY-b->velocity.y,-acceleration,acceleration);
    // Brake at the committed aim point, without predicting the player's dodge.
    if(!runningAway&&abs(dx)<fixed(32)&&abs(b->velocity.x)>abs(dx))b->velocity.x=dx;
    if(abs(dy)<fixed(32)&&abs(b->velocity.y)>abs(dy))b->velocity.y=dy;
}
static int opponentPeelSafe(EntityPlayer*b,EntityPlayer*p){int dx=Desktop_WrapDistance(p->position.x-b->position.x);int closing=(dx>0&&p->velocity.x<0)||(dx<0&&p->velocity.x>0)?abs(p->velocity.x):0;return abs(dx)>fixed(192)+closing*36;}
static int opponentEvadeSuper(EntityPlayer*b){
 if(b->superState!=SUPERSTATE_NONE)return 0;EntityPlayer*threat=NULL;int best=fixed(384);
 for(int s=0;s<DESKTOP_ACTOR_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p==b||!combatAlive(p)||p->superState!=SUPERSTATE_SUPER)continue;int d=abs(Desktop_WrapDistance(p->position.x-b->position.x))+abs(p->position.y-b->position.y);if(d<best){best=d;threat=p;}}
 if(!threat)return 0;int dx=Desktop_WrapDistance(threat->position.x-b->position.x),dy=threat->position.y-b->position.y;int away=dx==0?(b->direction==FLIP_X?-1:1):dx>0?-1:1;
 opponent.charge=opponent.dropActive=opponent.peelReleased=0;opponent.target=-1;opponent.targetType=0;
 if(b->state==Player_State_Spindash||b->state==Player_State_Peelout){b->state=Player_State_Ground;b->controlLock=0;b->groundVel=0;RSDK.SetSpriteAnimation(b->aniFrames,ANI_RUN,&b->animator,true,0);}
 b->left=away<0;b->right=away>0;b->up=b->down=false;b->direction=away<0?FLIP_X:FLIP_NONE;
 if(opponent.cooldown>0)opponent.cooldown--;
 if(b->onGround&&b->collisionMode==CMODE_FLOOR&&abs(dx)<fixed(160)&&abs(dy)<fixed(80)&&!opponent.cooldown){b->jumpPress=true;opponent.jump=24;opponent.cooldown=60;}
 b->jumpHold=opponent.jump>0;if(opponent.jump>0)opponent.jump--;return 1;
}
static void Desktop_OpponentInputCurrent(void){
    EntityPlayer*b=(EntityPlayer*)SceneInfo->entity,*p=nearestRival(opponentPlayer());b->left=b->right=b->up=b->down=b->jumpPress=b->jumpHold=false;
    if(opponent.dying||respawnTimer||gameOver||DebugMode->debugActive){opponent.tailsHigh=0;return;}
    if(b->characterID==ID_TAILS)opponent.tailsHigh=p->position.y<b->position.y-fixed(64)?MIN(60,opponent.tailsHigh+1):0;
    if(b->state==Desktop_OpponentClimb||b->state==Player_State_KnuxWallClimb){b->up=p->position.y<b->position.y-fixed(12);b->down=p->position.y>b->position.y+fixed(48);return;}
    if(b->state==Player_State_Hurt||b->isTransforming||b->state==Player_State_Transform||b->state==Player_State_Static){opponent.charge=opponent.dropActive=opponent.flightJump=0;return;}
    if(opponent.clash)return;
    if(opponentEvadeSuper(b))return;
    if(opponent.cooldown)opponent.cooldown--;
    if(b->onGround&&b->collisionMode!=CMODE_FLOOR){
        // Steering is relative to Mania's surface tangent, not desktop X.
        // Commit to riding a wall upward instead of jumping at the leader.
        int sign=b->collisionMode==CMODE_LWALL?1:b->collisionMode==CMODE_RWALL?-1:(b->groundVel<0?-1:1);
        b->left=sign<0;b->right=sign>0;b->direction=sign<0?FLIP_X:FLIP_NONE;
        b->jumpHold=b->state==Player_State_DropDash;
        if(b->state==Player_State_Roll&&abs(b->groundVel)<fixed(4)){b->state=Player_State_Ground;RSDK.SetSpriteAnimation(b->aniFrames,ANI_RUN,&b->animator,true,0);}
        opponent.stuck=0;opponent.bestDistance=abs(Desktop_WrapDistance(p->position.x-b->position.x))+abs(p->position.y-b->position.y);return;
    }
    if(b->onGround&&b->angle&&ballForm(b)){
        b->left=b->groundVel<0;b->right=!b->left;b->direction=b->left?FLIP_X:FLIP_NONE;b->jumpHold=b->state==Player_State_DropDash;return;
    }
    if(frames%12==0)opponentFindPickup(b);
    Entity*t=(Entity*)p;if(opponent.target>=RESERVE_ENTITY_COUNT){Entity*e=RSDK_GET_ENTITY_GEN(opponent.target);
        if((opponent.targetType==1&&e->classID==Ring->classID&&opponentRingReady((EntityRing*)e))||((opponent.targetType==2||opponent.targetType==3)&&e->classID==ItemBox->classID&&(((EntityItemBox*)e)->state==ItemBox_State_Idle||((EntityItemBox*)e)->state==ItemBox_State_Falling||((EntityItemBox*)e)->state==ItemBox_State_Conveyor)))t=e;
        else{opponent.target=-1;opponent.targetType=0;}}
    Vector2 targetPosition=opponentPickupPosition(t);int dx=opponentSeekDistance(targetPosition.x-b->position.x),dy=targetPosition.y-b->position.y,distance=abs(dx);
    int playerDy=p->position.y-b->position.y,playerDx=opponentSeekDistance(p->position.x-b->position.x);
    int progressTarget=opponent.targetType==3?opponent.target:-1;
    if(progressTarget!=opponent.progressTarget){opponent.progressTarget=progressTarget;opponent.stuck=0;opponent.bestDistance=abs(dx)+abs(dy);}
    if(frames%30==0){int gap=progressTarget>=0?abs(dx)+abs(dy):abs(playerDx)+abs(playerDy);
        if(gap<opponent.bestDistance-fixed(24)){opponent.bestDistance=gap;opponent.stuck=0;}
        else if((progressTarget>=0&&(distance>fixed(32)||abs(dy)>fixed(48)))||abs(playerDy)>fixed(48)||b->pushing)opponent.stuck+=30;
        else{opponent.stuck=0;opponent.bestDistance=gap;}
        opponent.lastProgress=b->position;if(opponent.stuck>=450){
            if(progressTarget>=0){int n=opponent.blockedNext++%8;opponent.blockedMonitors[n]=progressTarget;opponent.blockedUntil[n]=frames+1800;opponent.blockedPosition[n]=targetPosition;opponent.target=-1;opponent.targetType=0;opponent.stuck=0;logLine("OPPONENT skipped inaccessible S monitor for 30 seconds");}
            else opponentRecover(b);return;
        }}
    // Release a native movement state that keeps travelling away from the target.
    // This also handles a newly created opponent inheriting a held movement pose.
    if(!opponentManual&&t==(Entity*)p&&distance>fixed(128)&&!opponent.charge&&((dx>0&&b->velocity.x<-fixed(1))||(dx<0&&b->velocity.x>fixed(1))))opponent.wrongWayFrames++;else opponent.wrongWayFrames=0;
    if(opponent.wrongWayFrames>=90){opponent.wrongWayFrames=0;b->controlLock=0;b->nextGroundState=b->nextAirState=StateMachine_None;b->groundVel=b->velocity.x=0;if(b->onGround){b->state=Player_State_Ground;RSDK.SetSpriteAnimation(b->aniFrames,ANI_RUN,&b->animator,true,0);}opponent.flightAimFrames=0;logLine("OPPONENT corrected movement away from player");}
    opponent.flightTarget=targetPosition;opponent.flightTargetVelocity=t==(Entity*)p?p->velocity:(Vector2){0,0};

    if(opponent.peelReleased){if(!b->onGround)opponent.peelReleased=0;else if(abs(playerDx)<fixed(160)&&abs(playerDy)<fixed(96)){opponent.peelReleased=0;b->up=b->down=false;b->jumpPress=b->jumpHold=true;Player_Action_Jump(b);opponent.jump=24;return;}}
    b->direction=dx<0?FLIP_X:FLIP_NONE;b->left=dx<-fixed(8);b->right=dx>fixed(8);b->up=dy<-fixed(8);b->down=false;
    if(opponent.charge&&opponent.dash<2){
        b->left=b->right=false;int charge=++opponent.charge;
        if(opponent.dash==0){b->down=charge<36;b->jumpPress=b->down&&charge%6==1;b->jumpHold=b->jumpPress;}
        else{b->up=charge<36;if(abs(playerDx)<fixed(96)){b->up=false;opponent.charge=0;opponent.peelReleased=1;opponent.cooldown=150;return;}}
        if(charge>=36){if(opponent.dash==1)opponent.peelReleased=1;opponent.charge=0;opponent.cooldown=150;}return;
    }
    if(b->characterID==ID_SONIC&&b->superState==SUPERSTATE_SUPER&&opponent.kind==1){
        int needsFlight=!opponent.flightCooldown&&(dy<-fixed(96)||distance>fixed(480));
        if(b->state==ERZStart_State_PlayerSuperFly){
            // The native flight state must not also steer toward the live target.
            // Desktop movement supplies the delayed pursuit; manual flight is separate.
            b->left=b->right=b->up=b->down=false;
            return;
        }
        if(needsFlight&&!opponent.dropActive){
            opponent.charge=0;b->up=false;
            if(b->onGround){b->jumpPress=b->jumpHold=true;Player_Action_Jump(b);opponent.flightJump=1;}
            else if(++opponent.flightJump>=8&&b->state==Player_State_Air&&b->jumpAbilityState==1){
                b->jumpPress=b->jumpHold=true;ERZStart_Player_StartSuperFly();
                if(b->state==ERZStart_State_PlayerSuperFly){
                    b->up=playerDy<-fixed(8);b->down=playerDy>fixed(8);
                    if(RSDK.Rand(0,100)<30&&b->rings>10){ERZStart_Player_HandleSuperDash(b);logLine("OPPONENT flight air dash");}
                    else logLine("OPPONENT started native super flight");opponent.flightJump=0;
                }
            }else b->jumpHold=true;
            return;
        }
    }
    if(b->characterID==ID_TAILS){
        if(b->state==Player_State_TailsFlight){if(playerDy>fixed(64)||(abs(playerDx)<fixed(64)&&b->position.y<p->position.y-fixed(24))){b->state=Player_State_Air;RSDK.SetSpriteAnimation(b->aniFrames,ANI_JUMP,&b->animator,true,0);}else{b->jumpHold=true;b->jumpPress=b->position.y>p->position.y-fixed(32)&&frames%12==0;return;}}
        if(t==(Entity*)p&&opponent.tailsHigh>=60){
            b->up=false;b->jumpHold=true;
            if(b->onGround){Player_Action_Jump(b);opponent.flightJump=0;}
            else if(b->state==Player_State_Air&&++opponent.flightJump>=12&&b->jumpAbilityState==1)b->jumpPress=true;
            return;
        }
    }
    if(b->state==Player_State_RayGlide||b->state==Player_State_KnuxGlideLeft||b->state==Player_State_KnuxGlideRight){b->jumpHold=true;return;}
    if(b->characterID!=ID_SONIC&&!b->onGround&&b->state==Player_State_Air){
        b->jumpHold=opponent.jump>0;
        if(++opponent.flightJump>=12&&b->jumpAbilityState==1){
            if((b->characterID==ID_KNUCKLES&&distance>fixed(64))||(b->characterID==ID_RAY&&distance>fixed(96)&&dy>-fixed(48)))b->jumpPress=b->jumpHold=true;
            else if(b->characterID==ID_MIGHTY&&dy>fixed(32)&&distance<fixed(96))b->jumpPress=true;
        }
    }
    b->up=false;
    if(opponent.dropActive){
        b->jumpHold=true;b->up=b->down=false;
        if(b->state==Player_State_DropDash){b->nextGroundState=b->nextAirState=StateMachine_None;return;}
        if(b->onGround){opponent.dropActive=opponent.charge=0;opponent.cooldown=150;logLine("OPPONENT drop dash landed");}
        else if(b->state!=Player_State_Air){opponent.dropActive=opponent.charge=0;}
    }
    if(opponent.charge){
        b->left=b->right=false;int charge=++opponent.charge;
        if(opponent.dash==0){b->down=charge<36;b->jumpPress=b->down&&charge%6==1;b->jumpHold=b->jumpPress;}
        else if(opponent.dash==1)b->up=charge<36;
        else{b->left=dx<0;b->right=dx>=0;b->jumpHold=true;
            if(!b->onGround&&charge>=22&&b->state==Player_State_Air){b->state=Player_State_DropDash;b->nextGroundState=b->nextAirState=StateMachine_None;opponent.dropActive=1;RSDK.SetSpriteAnimation(b->aniFrames,ANI_DROPDASH,&b->animator,true,0);RSDK.PlaySfx(Player->sfxDropdash,false,255);}}
        if(charge>=36&&opponent.dash!=2){opponent.charge=0;opponent.cooldown=150;}return;
    }
    if(t==(Entity*)p&&distance>fixed(256)&&b->onGround&&!opponent.cooldown&&b->collisionMode==CMODE_FLOOR){
        b->groundVel=b->velocity.x=0;opponent.dash=b->characterID==ID_SONIC?RSDK.Rand(0,3):(RSDK.Rand(0,2)?3:0);if(opponent.dash==1&&!opponentPeelSafe(b,p))opponent.dash=RSDK.Rand(0,2)?2:0;opponent.charge=1;
        if(opponent.dash==0){b->down=true;Player_Action_Spindash();}
        else if(opponent.dash==1){b->up=true;Player_Action_Peelout();}
        else{b->jumpPress=b->jumpHold=true;Player_Action_Jump(b);opponent.jump=30;opponent.flightJump=0;if(b->characterID==ID_SONIC)opponent.dropActive=1;else{opponent.charge=0;opponent.cooldown=90;}}
        char line[100];snprintf(line,sizeof(line),"OPPONENT chase attack=%d",opponent.dash);logLine(line);return;
    }
    if(t==(Entity*)p&&distance<fixed(140)&&b->onGround&&!opponent.cooldown&&!ballForm(b)){
        int defense=RSDK.Rand(0,3);opponent.cooldown=45;
        if(defense==0){b->jumpPress=b->jumpHold=true;Player_Action_Jump(b);opponent.jump=24;opponent.flightJump=0;}
        else if(defense==1){b->left=b->right=false;b->down=true;opponent.dash=0;opponent.charge=1;Player_Action_Spindash();}
        else if(abs(b->groundVel)>fixed(1)){b->down=true;b->state=Player_State_Roll;RSDK.SetSpriteAnimation(b->aniFrames,ANI_JUMP,&b->animator,true,0);}
        else{b->jumpPress=b->jumpHold=true;Player_Action_Jump(b);opponent.jump=24;opponent.flightJump=0;}
        logLine("OPPONENT defensive action");return;
    }
    if(b->onGround&&((t!=(Entity*)p&&abs(dx)<fixed(64)&&(dy<-fixed(12)||(opponent.targetType==2||opponent.targetType==3)))||(t==(Entity*)p&&distance<fixed(100))||(abs(playerDy)>fixed(48)&&distance<fixed(180)))){
        if(frames%48==0){b->jumpPress=true;opponent.jump=24;opponent.flightJump=0;}}
    if(opponent.jump>0){opponent.jump--;b->jumpHold=true;}if(b->state==Player_State_DropDash)b->jumpHold=true;
}
static void opponentMonitorChance(void){
    opponent.age++;
    if(opponent.manual&&!controlledOpponentMonitors)return;
    if(!bossOpponentMonitorsAllowed()){opponent.monitorRolls=2;return;}
    if(opponent.monitorRolls>=2||opponent.age<opponent.monitorDue[opponent.monitorRolls])return;
    opponent.monitorRolls++;
    int success=(testMode&&testOpponentChance>=0)?testOpponentChance:RSDK.Rand(0,100)<30;
    if(!success){logLine("OPPONENT S-monitor chance missed");return;}
    int x=-1,floorY=worldH;
    // Pick only exposed desktop floor, rather than dropping a monitor through a window.
    for(int n=0;n<128;n++){int candidate=RSDK.Rand(32,MAX(33,worldW-32)),blocked=0,candidateFloor=worldH;
        for(int i=0;i<surfaceCount;i++){Surface*w=&surfaces[i];if(w->taskbar&&candidate>=w->l&&candidate<=w->rgt)candidateFloor=MIN(candidateFloor,w->t);}
        for(int i=0;i<surfaceCount;i++){Surface*w=&surfaces[i];if(!w->taskbar&&candidate+16>w->l&&candidate-16<w->rgt&&w->t<candidateFloor&&w->b>candidateFloor-36){blocked=1;break;}}
        if(!blocked&&opponentFloorBlocked(candidate,candidateFloor))blocked=1;
        if(!blocked){x=candidate;floorY=candidateFloor;break;}}
    if(x<0){logLine("OPPONENT S-monitor chance won; no exposed floor available");return;}
    EntityItemBox*m=CREATE_ENTITY(ItemBox,INT_TO_VOID(ITEMBOX_SUPER),fixed(x),fixed(floorY-16));m->active=ACTIVE_NORMAL;
    opponent.monitors++;char line[140];snprintf(line,sizeof(line),"OPPONENT S-monitor spawned attempt=%d age=%d pos=%d,%d",opponent.monitorRolls,opponent.age,x,floorY-16);logLine(line);
}
static int opponentBeforeCurrent(EntityPlayer*b){
    if(opponentWaitingBefore(b))return 1;
    if(opponent.manual&&controlledOpponentRespawn&&!bossOpponentActor(b)&&(b->deathType||b->state==Player_State_Death||b->state==Player_State_Drown)){if(bossEncounterRunning())coopDeath(b);opponentQueueRespawn(b);return opponentWaitingBefore(b);}
    if(opponent.clash>0)opponent.clash--;
    if(opponent.spawnPending&&!DebugMode->debugActive){opponent.spawnPending=0;b->controlLock=0;b->angle=b->rotation=b->collisionMode=0;b->nextAirState=b->nextGroundState=StateMachine_None;b->direction=nearestRival(opponentPlayer())->position.x<b->position.x?FLIP_X:FLIP_NONE;opponent.cooldown=60;opponent.flightAimFrames=0;logLine("OPPONENT activated with direct pursuit and fresh movement state");}
    int full=nearestRival(opponentPlayer())->superState==SUPERSTATE_SUPER;if(full){opponent.dodgeFrames=opponent.closeGainFrames=opponent.flightCooldown=0;}else if(opponent.fullPower){int seconds[]={3,5,10,15};opponent.flightRemaining=seconds[RSDK.Rand(0,4)]*60;opponent.flightAimFrames=0;}opponent.fullPower=full;

    if(opponent.superHitCooldown>0)opponent.superHitCooldown--;
    if(b->deathType&&bossOpponentLethal(b))return 1;
    if(bossOpponentTick(b))return 1;
    int flying=b->state==ERZStart_State_PlayerSuperFly;
    int rising=nearestRival(opponentPlayer())->velocity.y<-fixed(2)&&!nearestRival(opponentPlayer())->onGround&&nearestRival(opponentPlayer())->state==Player_State_Air&&nearestRival(opponentPlayer())->animator.animationID==ANI_JUMP;
    if(!full&&flying&&!opponentManual&&rising&&!opponent.lastPlayerRising&&abs(Desktop_WrapDistance(nearestRival(opponentPlayer())->position.x-b->position.x))<fixed(180)){
        opponent.dodgeFrames=42;opponent.dodgeVX=CLAMP(b->velocity.x,-fixed(8),fixed(8));opponent.flightAimFrames=42;logLine("OPPONENT committed heading under jump for 42 frames");
    }
    opponent.lastPlayerRising=rising;
    if(!full&&!opponentManual&&flying){
        if(!opponent.wasFlying){int seconds[]={3,5,10,15};opponent.flightRemaining=seconds[RSDK.Rand(0,4)]*60;char line[90];snprintf(line,sizeof(line),"OPPONENT flight budget=%d",opponent.flightRemaining);logLine(line);}
        if(--opponent.flightRemaining<=0){b->state=Player_State_Air;b->onGround=false;b->jumpAbilityState=0;b->abilityValues[0]=0;b->nextAirState=StateMachine_None;b->nextGroundState=Player_State_Ground;b->velocity.y=MAX(b->velocity.y,fixed(1));b->velocity.x=CLAMP(b->velocity.x,-fixed(6),fixed(6));opponent.flightCooldown=180;opponent.flightJump=0;opponent.dodgeFrames=0;flying=0;logLine("OPPONENT flight ended; landing before another hunt");}
    }else if(opponent.flightCooldown>0&&b->onGround)opponent.flightCooldown--;
    opponent.wasFlying=flying;

    if(opponent.dying||b->deathType||b->state==Player_State_Death||b->state==Player_State_Drown||b->state==Player_State_HoldRespawn){
        if(!opponent.dying){bossOpponentDefeated();clearOpponentController();opponent.dying=1;desktopDeathPresentation(b);logLine("OPPONENT defeated; no automatic respawn");}
        b->deathType=0;b->state=b->animator.animationID==ANI_DROWN?Player_State_Drown:Player_State_Death;b->visible=true;desktopDeathMotion(b);
        if(++opponent.dying>120||b->position.y>fixed(worldH+96))removeCurrentOpponent();return 1;
    }
    opponent.flightContact=0;
    if(!DebugMode->debugActive)opponentMonitorChance();
    opponent.previousPosition=b->position;b->stateInputReplay=StateMachine_None;

    b->camera=NULL;b->collisionLayers=0;b->sidekick=false;b->stateInput=opponentManual?Desktop_OpponentManualInput:Desktop_OpponentInput;b->forceRespawn=false;
    switch(b->characterID){case ID_TAILS:b->stateAbility=Player_JumpAbility_Tails;break;case ID_KNUCKLES:b->stateAbility=Player_JumpAbility_Knux;break;case ID_MIGHTY:b->stateAbility=Player_JumpAbility_Mighty;break;case ID_RAY:b->stateAbility=Player_JumpAbility_Ray;break;default:b->stateAbility=Player_JumpAbility_Sonic;break;}
    if(b->characterID==ID_SONIC&&b->superState==SUPERSTATE_SUPER&&opponent.kind==1&&!opponent.dropActive)b->stateAbility=ERZStart_Player_StartSuperFly;
    if(b->superState!=SUPERSTATE_SUPER&&b->state==ERZStart_State_PlayerSuperFly){b->state=Player_State_Air;b->onGround=false;}
    if(wrapScreen){int span=fixed(worldW);while(b->position.x<0)b->position.x+=span;while(b->position.x>=span)b->position.x-=span;}
    if(dragging&&b==grabbedPlayer()){RSDK.SetSpriteAnimation(opponentFrames(b->characterID),ANI_DIE,&b->animator,false,0);return 1;}
    if(DebugMode->debugActive){b->visible=false;return 1;}b->visible=b->state!=Ice_PlayerState_Frozen;
    if(b->position.y>fixed(worldH+96)){b->deathType=PLAYER_DEATH_DIE_USESFX;return opponentBefore(b);}
    return 0;
}
static int opponentFlightTouch(EntityPlayer*a,EntityPlayer*b){
    if(b->superState!=SUPERSTATE_SUPER||b->characterID!=ID_SONIC||!(b->state==ERZStart_State_PlayerSuperFly||opponent.flightContact))return 0;
    Vector2 end=b->position;int dx=Desktop_WrapDistance(end.x-opponent.previousPosition.x),dy=end.y-opponent.previousPosition.y;
    if(abs(dx)>fixed(64)||abs(dy)>fixed(64))return 0;
    int steps=MAX(abs(dx),abs(dy))/fixed(4)+1,hit=0;
    for(int n=0;n<steps&&!hit;n++){b->position.x=end.x-dx+(long long)dx*n/steps;b->position.y=end.y-dy+(long long)dy*n/steps;hit=Player_CheckCollisionTouch(a,b,Player_GetHitbox(b));}
    b->position=end;return hit;
}
static int opponentSuperHurt(EntityPlayer*p,EntityPlayer*source){if(p->state==Player_State_Hurt||p->blinkTimer>0)return 0;int side=p->sidekick,super=p->superState,inv=p->invincibleTimer;p->sidekick=true;p->superState=SUPERSTATE_NONE;p->invincibleTimer=0;int hit=Player_Hurt(p,source);p->sidekick=side;p->superState=super;p->invincibleTimer=inv;if(hit){int loss=MIN(5,p->rings);Entity*savedEntity=SceneInfo->entity;SceneInfo->entity=(Entity*)p;Ring_LoseRings(p,loss,p->collisionPlane);SceneInfo->entity=savedEntity;p->rings=MAX(0,p->rings-loss);if(!p->rings)p->superRingLossTimer=1;}return hit;}
static int opponentInstaHurt(EntityPlayer*p,EntityPlayer*b){
    if(p->superState==SUPERSTATE_SUPER||p->state==Player_State_Hurt||p->blinkTimer||p->invincibleTimer>0)return 0;
    int rings=p->rings,side=p->sidekick,inv=p->invincibleTimer;p->sidekick=true;if(inv<0)p->invincibleTimer=0;
    int hurt=Player_Hurt(p,b);p->sidekick=side;p->invincibleTimer=inv;
    if(hurt){if(rings>0){Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)p;if(p->hyperRing)Ring_LoseHyperRings(p,rings,p->collisionPlane);else Ring_LoseRings(p,rings,p->collisionPlane);SceneInfo->entity=save;p->rings=0;p->hyperRing=false;p->ringExtraLife=100;RSDK.PlaySfx(Player->sfxLoseRings,false,255);}Player->gotHit[p->playerID]=true;}
    return hurt;
}
static void opponentInstaStart(EntityPlayer*b){
    opponent.instaTicks=12;EntityShield*effect=CREATE_ENTITY(Shield,b,b->position.x,b->position.y);opponent.instaSlot=RSDK.GetEntitySlot(effect);effect->type=SHIELD_NONE;effect->forceVisible=true;effect->inkEffect=INK_ADD;effect->alpha=256;effect->state=Shield_State_Insta;RSDK.SetSpriteAnimation(Shield->aniFrames,SHIELDANI_INSTA,&effect->shieldAnimator,true,0);RSDK.PlaySfx(Shield->sfxInstaShield,false,255);logLine("OPPONENT insta shield");
}
static void duelAgainst(EntityPlayer*a){
    if(!hostileCPU||opponent.dying||dragging||respawnTimer||gameOver||DebugMode->debugActive)return;
    EntityPlayer*b=opponentPlayer();if(a==b||Desktop_SPZScriptOwns(a)||Desktop_SPZScriptOwns(b)||!combatAlive(a)||!combatAlive(b)||opponentFriendly(a,b))return;
    int dx=Desktop_WrapDistance(b->position.x-a->position.x),oldX=b->position.x;b->position.x=a->position.x+dx;
    if(b->onGround){opponent.instaTried=0;opponent.instaTicks=0;}
    if(!opponentManual&&b->characterID==ID_SONIC&&b->superState==SUPERSTATE_NONE&&b->state==Player_State_Air&&ballForm(b)){
        int dy=a->position.y-b->position.y;int approaching=(int64_t)(a->position.x-b->position.x)*b->velocity.x+(int64_t)dy*b->velocity.y>0;
        if(!opponent.instaTried&&abs(dx)<fixed(96)&&abs(dy)<fixed(64)&&approaching){opponent.instaTried=1;if(RSDK.Rand(0,100)<30)opponentInstaStart(b);}
    }
    if(opponent.instaTicks>0){EntityShield*fx=RSDK_GET_ENTITY(opponent.instaSlot,Shield);if(fx->classID!=Shield->classID||fx->state!=Shield_State_Insta)opponent.instaTicks=0;}
    if(opponent.instaTicks>0){opponent.instaTicks--;Hitbox hit={-32,-32,32,32};if(Player_CheckCollisionTouch(a,b,&hit)){opponentInstaHurt(a,b);b->position.x=oldX;return;}}
    if(Player_CheckCollisionTouch(a,b,Player_GetHitbox(b))||opponentFlightTouch(a,b)){
        int ag=a->characterID==ID_KNUCKLES&&(a->state==Player_State_KnuxGlideLeft||a->state==Player_State_KnuxGlideRight||a->state==Player_State_KnuxGlideSlide),bg=b->characterID==ID_KNUCKLES&&(b->state==Player_State_KnuxGlideLeft||b->state==Player_State_KnuxGlideRight||b->state==Player_State_KnuxGlideSlide);
        if(ag!=bg){EntityPlayer*attacker=ag?a:b,*victim=ag?b:a;if(victim->superState==SUPERSTATE_SUPER){if(attacker->superState==SUPERSTATE_SUPER){if(!opponent.superHitCooldown&&opponentSuperHurt(victim,attacker))opponent.superHitCooldown=45;}else if(ballForm(victim)||victim->state==ERZStart_State_PlayerSuperFly)combatHurt(attacker,victim);}else combatHurt(victim,attacker);b->position.x=oldX;return;}
        if(a->superState==SUPERSTATE_SUPER&&b->superState==SUPERSTATE_SUPER){
            if(a->characterID==ID_SONIC&&b->characterID==ID_SONIC&&a->state==ERZStart_State_PlayerSuperFly&&b->state==ERZStart_State_PlayerSuperFly&&a->abilityValues[0]>0&&b->abilityValues[0]>0&&!opponent.superHitCooldown){
                int first=opponentSuperHurt(a,b),second=opponentSuperHurt(b,a),direction=dx<0?-1:1;
                if(first){a->velocity.x=-direction*fixed(4);a->velocity.y=-fixed(4);a->onGround=false;}if(second){b->velocity.x=direction*fixed(4);b->velocity.y=-fixed(4);b->onGround=false;}if(first||second){a->abilityValues[0]=b->abilityValues[0]=0;opponent.superHitCooldown=45;logLine("SUPER flight dash clash; both take five-ring damage and rebound");}b->position.x=oldX;return;
            }
            int aa=ballForm(a)||a->state==ERZStart_State_PlayerSuperFly,ba=ballForm(b)||b->state==ERZStart_State_PlayerSuperFly||opponent.flightContact;
            int bAttack=ba||(b->characterID==ID_RAY&&b->state==Player_State_RayGlide)||(b->characterID==ID_KNUCKLES&&(b->animator.animationID==ANI_GLIDE||b->animator.animationID==ANI_GLIDE_SLIDE))||(b->characterID==ID_MIGHTY&&b->state==Player_State_MightyHammerDrop);
            if(!(aa&&ba)){EntityPlayer*victim=bAttack&&!aa?a:aa&&!ba?b:NULL;if(victim&&!opponent.superHitCooldown&&opponentSuperHurt(victim,victim==a?b:a)){opponent.superHitCooldown=45;logLine("SUPER DUEL one defender hurt; five scattered rings");}b->position.x=oldX;return;}
            // Two attacking characters clash exactly as in a normal rival fight.

        }
        if(a->superState!=SUPERSTATE_SUPER&&b->superState==SUPERSTATE_SUPER&&opponent.kind==1&&(b->state==Player_State_Spindash||b->state==Player_State_Roll||b->state==Player_State_DropDash)&&!opponent.flightContact){combatHurt(a,b);b->position.x=oldX;return;}
        if(a->superState!=SUPERSTATE_SUPER&&(b->state==ERZStart_State_PlayerSuperFly||opponent.flightContact)){combatHurt(a,b);b->position.x=oldX;return;}
        if(opponent.clash){b->position.x=oldX;return;}
        int aBall=ballForm(a)||(a->superState==SUPERSTATE_SUPER&&a->state==ERZStart_State_PlayerSuperFly),bBall=ballForm(b)||b->state==ERZStart_State_PlayerSuperFly;
        if(aBall&&bBall){float nx=dx/(float)65536,ny=(b->position.y-a->position.y)/(float)65536,length=sqrtf(nx*nx+ny*ny);
            if(length<1){nx=1;ny=0;length=1;}nx/=length;ny/=length;
            int speed=MAX(fixed(4),(abs(a->velocity.x-b->velocity.x)+abs(a->velocity.y-b->velocity.y))/2);
            speed=MIN(speed,fixed(12));a->velocity.x=-(int)(nx*speed);b->velocity.x=(int)(nx*speed);
            a->velocity.y=-(int)(ny*speed);b->velocity.y=(int)(ny*speed);if(fabsf(ny*100)<25)a->velocity.y=b->velocity.y=-fixed(2);
            a->position.x-=fixed((int)(nx*3));oldX+=fixed((int)(nx*3));a->groundVel=a->velocity.x;b->groundVel=b->velocity.x;
            a->onGround=b->onGround=false;a->state=b->state=Player_State_Air;a->nextAirState=a->nextGroundState=b->nextAirState=b->nextGroundState=StateMachine_None;
            a->controlLock=b->controlLock=12;RSDK.SetSpriteAnimation(a->aniFrames,ANI_JUMP,&a->animator,true,0);RSDK.SetSpriteAnimation(b->aniFrames,ANI_JUMP,&b->animator,true,0);
            opponent.clash=12;opponent.charge=0;logLine("OPPONENT ball clash; both bounced without ring loss");
        }else{int bAttack=bBall||(b->characterID==ID_RAY&&b->state==Player_State_RayGlide)||(b->characterID==ID_KNUCKLES&&(b->animator.animationID==ANI_GLIDE||b->animator.animationID==ANI_GLIDE_SLIDE))||(b->characterID==ID_MIGHTY&&b->state==Player_State_MightyHammerDrop);int aAttack=aBall||Player_CheckAttackingNoInvTimer(a,b)||(a->characterID==ID_RAY&&a->state==Player_State_RayGlide);bAttack|=Player_CheckAttackingNoInvTimer(b,a);if(bAttack&&!aAttack&&a->superState==SUPERSTATE_NONE)combatHurt(a,b);if(aAttack&&!bAttack&&b->superState==SUPERSTATE_NONE)combatHurt(b,a);}
    }b->position.x=oldX;
}
static void duelContact(void){duelAgainst(player());}
static void opponentPreview(void){int kind=DebugMode->itemType%6,character=opponentCharacters[kind],palette=opponentPalette(character);DebugMode->itemTypeCount=6;uint32 saved[PLAYER_PRIMARY_COLOR_COUNT];const uint32*colors=opponentColors(character);for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++){saved[c]=RSDK.GetPaletteEntry(0,palette+c);RSDK.SetPaletteEntry(0,palette+c,colors[(kind==1?PLAYER_PRIMARY_COLOR_COUNT:0)+c]);}RSDK.SetSpriteAnimation(kind==1?Player->superFrames:opponentFrames(character),ANI_IDLE,&DebugMode->animator,true,0);RSDK.DrawSprite(&DebugMode->animator,NULL,false);for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++)RSDK.SetPaletteEntry(0,palette+c,saved[c]);}
static void opponentSpawn(void){Entity*e=SceneInfo->entity;spawnOpponent(DebugMode->itemType%6,e->position.x>>16,e->position.y>>16);}

// Incidental contact only: the buddy's native follow input remains unchanged.
static void buddyOpponentContactCurrent(EntityPlayer*a){
    if(!buddyCharacter||a!=RSDK_GET_ENTITY(SLOT_PLAYER2,Player)||!hostileCPU||opponent.dying||dragging||respawnTimer||gameOver||DebugMode->debugActive)return;
    EntityPlayer*b=opponentPlayer();if(opponentFriendly(a,b))return;if(a->classID!=Player->classID||b->classID!=Player->classID||!a->interaction||!b->interaction||!a->visible||a->state==Player_State_Hurt||a->state==Player_State_Death||a->state==Player_State_HoldRespawn)return;
    int attack=Player_CheckAttacking(a,b)||(a->characterID==ID_RAY&&a->state==Player_State_RayGlide);
    if(!attack)return;
    int oldX=b->position.x,dx=Desktop_WrapDistance(oldX-a->position.x);b->position.x=a->position.x+dx;
    if(Player_CheckCollisionTouch(a,b,Player_GetHitbox(b))){
        int defense=ballForm(b)||b->state==ERZStart_State_PlayerSuperFly;
        if(ballForm(a)&&defense&&!opponent.clash){
            int direction=dx<0?-1:1;a->velocity.x=-direction*fixed(4);b->velocity.x=direction*fixed(4);a->groundVel=a->velocity.x;b->groundVel=b->velocity.x;
            a->velocity.y=b->velocity.y=-fixed(2);a->onGround=b->onGround=false;a->state=b->state=Player_State_Air;
            a->nextAirState=a->nextGroundState=b->nextAirState=b->nextGroundState=StateMachine_None;a->controlLock=b->controlLock=12;
            RSDK.SetSpriteAnimation(a->aniFrames,ANI_JUMP,&a->animator,true,0);RSDK.SetSpriteAnimation(b->aniFrames,ANI_JUMP,&b->animator,true,0);opponent.clash=12;opponent.charge=0;
        }else if(!defense){
            if(b->superState==SUPERSTATE_NONE)combatHurt(b,a);
            else if(a->superState==SUPERSTATE_SUPER&&!opponent.superHitCooldown&&opponentSuperHurt(b,a))opponent.superHitCooldown=45;
        }
    }
    b->position.x=oldX;
}
static void buddyOpponentContact(EntityPlayer*a){int saved=opponentIndex;for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++){opponentIndex=n;if(opponent.active)buddyOpponentContactCurrent(a);}opponentIndex=saved;}
static void duelAllContact(void){if(multiplayerCoopArena)return;static int last=-1;if(last==frames)return;last=frames;int saved=opponentIndex;for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++){opponentIndex=n;if(!opponent.active)continue;duelAgainst(player());if(autoActive())for(int a=1;a<autoCount;a++)duelAgainst(RSDK_GET_ENTITY(a,Player));if(buddyCharacter&&buddyManual)duelAgainst(RSDK_GET_ENTITY(SLOT_PLAYER2,Player));for(int j=0;j<n;j++)if(opponents[j].active)duelAgainst(RSDK_GET_ENTITY(opponentSlots[j],Player));}opponentIndex=saved;}
int Desktop_OpponentLateCurrent(EntityPlayer*b){if(autoOwned(b))return b->deathType||b->state==Player_State_Death||b->state==Player_State_Drown;if(!Desktop_IsOpponent(b)){if(b==player()&&b->deathType){beginDeath();return 1;}if(b->sidekick&&buddyManual&&b->deathType)return 1;if(!buddyManual)buddyOpponentContact(b);return 0;}if(opponent.dying)return 1;if(b->deathType){opponentBefore(b);return 1;}return 0;}

static void opponentLethalFixture(int state){
    resetPlayer();EntityPlayer*a=player();spawnOpponent(1,(a->position.x>>16)+8,a->position.y>>16);EntityPlayer*b=opponentPlayer();
    b->superState=SUPERSTATE_SUPER;b->isTransforming=false;b->state=state==0?ERZStart_State_PlayerSuperFly:state==1?Player_State_Spindash:state==2?Player_State_Roll:Player_State_DropDash;
    a->rings=99;a->shield=SHIELD_BLUE;a->blinkTimer=120;a->superState=SUPERSTATE_SUPER;duelContact();
}

static int opponentLatchWallCurrent(EntityPlayer*p,Surface*w,int side){
    if(!Desktop_IsOpponent(p)||p->characterID!=ID_KNUCKLES||!knucklesClimb||w->taskbar)return 0;
    opponent.climbWindow=w->h;opponent.climbSide=side;p->position.x=fixed(side==1?w->l-12:w->rgt+12);
    p->velocity=(Vector2){0,0};p->onGround=false;p->state=Player_State_KnuxWallClimb;p->abilitySpeed=p->timer=0;p->direction=side==1?FLIP_NONE:FLIP_X;characterClimbs[RSDK.GetEntitySlot(p)]=(DesktopClimbContext){1,side,w->h};RSDK.PlaySfx(Player->sfxGrab,false,255);p->angle=p->rotation=p->collisionMode=0;
    RSDK.SetSpriteAnimation(p->aniFrames,ANI_CLIMB_IDLE,&p->animator,true,0);return 1;
}
static void Desktop_OpponentClimbCurrent(void){RSDK_THIS(Player);self->state=Player_State_KnuxWallClimb;Player_State_KnuxWallClimb();}

int Desktop_OpponentCanTransformCurrent(EntityPlayer*p){return !Desktop_IsOpponent(p)||(opponent.manual&&Desktop_SuperAllowed())||opponent.allowTransform||p->superState==SUPERSTATE_FADEIN||p->state==Player_State_Transform;}
int Desktop_OpponentSuperMonitorCurrent(EntityPlayer*p){opponent.allowTransform=1;int result=Player_TryTransform(p,0x7F);opponent.allowTransform=0;return result;}

int Desktop_PlayerPhases(EntityPlayer*p){int saved=opponentIndex,n=opponentIndexFor(p);if(n>=0)opponentIndex=n;int result=Desktop_PlayerPhasesCurrent(p);opponentIndex=saved;return result;}
static int desktopRayTimers[PLAYER_COUNT][2],desktopRaySaved[PLAYER_COUNT][2];
void Desktop_RaySfxDecay(void){for(int i=0;i<PLAYER_COUNT;i++){desktopRayTimers[i][0]=MAX(0,desktopRayTimers[i][0]-16);desktopRayTimers[i][1]=MAX(0,desktopRayTimers[i][1]-8);}}
int Desktop_RaySfxLevel(int swoop){if(!ready&&!nativeBossMode())return swoop?Player->raySwoopTimer:Player->rayDiveTimer;int level=0;for(int i=0;i<PLAYER_COUNT;i++){EntityPlayer*p=RSDK_GET_ENTITY(i,Player);if(p->classID==Player->classID&&p->characterID==ID_RAY&&p->state==Player_State_RayGlide&&(p->interaction||(lifecycleMode==2&&lifecycleExitOwnsPlayer(p))))level=MAX(level,desktopRayTimers[i][!!swoop]);}return level;}
void Desktop_BeginPlayerPalette(EntityPlayer*p){int ray=RSDK.GetEntitySlot(p);if(p->characterID==ID_RAY&&ray>=0&&ray<PLAYER_COUNT){desktopRaySaved[ray][0]=Player->rayDiveTimer;desktopRaySaved[ray][1]=Player->raySwoopTimer;Player->rayDiveTimer=desktopRayTimers[ray][0];Player->raySwoopTimer=desktopRayTimers[ray][1];}int saved=opponentIndex,n=opponentIndexFor(p);if(n>=0)opponentIndex=n;Desktop_BeginPlayerPaletteCurrent(p);opponentIndex=saved;}
void Desktop_EndPlayerPalette(EntityPlayer*p){int ray=RSDK.GetEntitySlot(p);if(p->characterID==ID_RAY&&ray>=0&&ray<PLAYER_COUNT){desktopRayTimers[ray][0]=Player->rayDiveTimer;desktopRayTimers[ray][1]=Player->raySwoopTimer;Player->rayDiveTimer=desktopRaySaved[ray][0];Player->raySwoopTimer=desktopRaySaved[ray][1];}int saved=opponentIndex,n=opponentIndexFor(p);if(n>=0)opponentIndex=n;Desktop_EndPlayerPaletteCurrent(p);opponentIndex=saved;}
int Desktop_OpponentRingTouch(EntityPlayer*b,EntityRing*r){int saved=opponentIndex,n=opponentIndexFor(b);if(n>=0)opponentIndex=n;int result=Desktop_OpponentRingTouchCurrent(b,r);opponentIndex=saved;return result;}
static int opponentBefore(EntityPlayer*b){int saved=opponentIndex,n=opponentIndexFor(b);if(n>=0)opponentIndex=n;int result=opponentBeforeCurrent(b);opponentIndex=saved;return result;}
static int opponentLatchWall(EntityPlayer*p,Surface*w,int side){int saved=opponentIndex,n=opponentIndexFor(p);if(n>=0)opponentIndex=n;int result=opponentLatchWallCurrent(p,w,side);opponentIndex=saved;return result;}
int Desktop_OpponentLate(EntityPlayer*b){int saved=opponentIndex,n=opponentIndexFor(b);if(n>=0)opponentIndex=n;int result=Desktop_OpponentLateCurrent(b);opponentIndex=saved;return result;}
int Desktop_OpponentCanTransform(EntityPlayer*p){int saved=opponentIndex,n=opponentIndexFor(p);if(n>=0)opponentIndex=n;int result=Desktop_OpponentCanTransformCurrent(p);opponentIndex=saved;return result;}
int Desktop_OpponentSuperMonitor(EntityPlayer*p){int saved=opponentIndex,n=opponentIndexFor(p);if(n>=0)opponentIndex=n;int result=Desktop_OpponentSuperMonitorCurrent(p);opponentIndex=saved;return result;}
static void Desktop_OpponentInput(void){int saved=opponentIndex,n=opponentIndexFor((EntityPlayer*)SceneInfo->entity);if(n>=0)opponentIndex=n;Desktop_OpponentInputCurrent();opponentIndex=saved;}
static void Desktop_OpponentManualInput(void){int saved=opponentIndex,n=opponentIndexFor((EntityPlayer*)SceneInfo->entity);if(n>=0)opponentIndex=n;Desktop_OpponentManualInputCurrent();opponentIndex=saved;}
static void Desktop_OpponentClimb(void){int saved=opponentIndex,n=opponentIndexFor((EntityPlayer*)SceneInfo->entity);if(n>=0)opponentIndex=n;Desktop_OpponentClimbCurrent();opponentIndex=saved;}
static void opponentPreciseFlight(EntityPlayer*b){int saved=opponentIndex,n=opponentIndexFor(b);if(n>=0)opponentIndex=n;opponentPreciseFlightCurrent(b);opponentIndex=saved;}

static void routeOpponentPads(void){
 static uint8 keyboardOwned[DESKTOP_PARTY_COUNT];int saved=opponentIndex,buddyWasManual=buddyManual;uint8 claimed[64]={0};playerOneReserve(claimed);
 for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)if(opponents[n].active){
  opponentIndex=n;int d=opponent.controllerDevice;
  if(bossOpponentActor(opponentPlayer())){if(opponentManual)clearOpponentController();opponent.controllerEnabled=0;}
  else if(d>=0&&(!controllerConnected[d]||opponent.dying||claimed[d])){clearOpponentController();opponent.controllerEnabled=!opponent.dying;}
  int slot=opponentSlots[n],keyboard=multiplayerKeyboardActive(slot);if(!bossOpponentActor(opponentPlayer())&&!opponent.dying&&keyboard&&multiplayerKeyboardPressed(slot)&&!opponentManual){opponentManual=1;opponent.controllerDevice=-1;opponent.jumpOld=0;opponentTookControl();}else if(!keyboard&&slot<DESKTOP_PARTY_COUNT&&keyboardOwned[slot]&&opponentManual&&opponent.controllerDevice<0){clearOpponentController();opponent.controllerEnabled=!opponent.dying;}if(slot<DESKTOP_PARTY_COUNT)keyboardOwned[slot]=keyboard;
  if(opponentManual&&opponent.controllerDevice>=0)claimed[opponent.controllerDevice]=1;
 }
 // Reserve the buddy's existing device before assigning any new actor.
 if((!buddyControllerEnabled&&buddyDevice>=0)||!buddyCharacter||(buddyDevice>=0&&(!controllerConnected[buddyDevice]||claimed[buddyDevice]))){buddyManual=controllerManual=0;buddyDevice=-1;buddyJumpOld=0;}
 if(buddyDevice>=0)claimed[buddyDevice]=1;
 playerOneRoute(claimed);
 if(buddyControllerEnabled&&buddyCharacter&&buddyDevice<0&&!menuOpen){
  for(int d=0;d<64;d++)if(controllerConnected[d]&&!claimed[d]&&controllerEdges[d]){
   buddyDevice=d;claimed[d]=1;buddyManual=controllerManual=1;buddyAwayTicks=buddyDying=0;
   EntityPlayer*b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);b->rings=0;b->interaction=true;b->stateInput=Player_Input_P2_Player;break;
  }
 }
 for(int d=0;d<64;d++)if(controllerConnected[d]&&controllerEdges[d]&&!claimed[d]&&!menuOpen){
  for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)if(opponents[n].active&&!opponents[n].dying&&(!opponents[n].manual||(multiplayerKeyboardActive(opponentSlots[n])&&opponents[n].controllerDevice<0))&&opponents[n].controllerEnabled&&!opponents[n].controllerPrime){opponentIndex=n;if(bossOpponentActor(opponentPlayer()))continue;opponentManual=1;opponent.controllerDevice=d;opponent.jumpOld=0;claimed[d]=1;opponentTookControl();char msg[100];snprintf(msg,sizeof(msg),"OPPONENT %d controller takeover device=%d",n+1,d);logLine(msg);break;}
 }
 for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)if(opponents[n].active){opponentIndex=n;opponentControllerPrime=0;if(opponentManual&&opponent.controllerDevice>=0)fillControllerInputProfile(&opponent.input,&controllerPads[opponent.controllerDevice],&opponent.jumpOld,opponentSlots[n]);else memset(&opponent.input,0,sizeof(opponent.input));if(!opponent.dying&&!bossOpponentActor(opponentPlayer()))multiplayerKeyboardMerge(opponentSlots[n],&opponent.input);}
 memset(&buddyInput,0,sizeof(buddyInput));if(buddyDevice>=0)fillControllerInputProfile(&buddyInput,&controllerPads[buddyDevice],&buddyJumpOld,1);if(!multiplayerKeyboardActive(1)&&buddyDevice<0)buddyManual=controllerManual=0;if(buddyCharacter&&multiplayerKeyboardActive(1)&&(buddyManual||multiplayerKeyboardPressed(1))){buddyManual=controllerManual=1;if(!buddyWasManual){EntityPlayer*b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);b->rings=0;b->interaction=true;}multiplayerKeyboardMerge(1,&buddyInput);}
 opponentIndex=saved;
}

