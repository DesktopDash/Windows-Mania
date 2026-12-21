static uint16 projectileAge[ENTITY_COUNT];
static int enemyProjectile(Entity*e){
    if(HeavyMystic&&e->classID==HeavyMystic->classID){int t=((EntityHeavyMystic*)e)->type;return t==MYSTIC_CORK||t==MYSTIC_BOMB||t==MYSTIC_DEBRIS;}
    if(HeavyRider&&e->classID==HeavyRider->classID)return ((EntityHeavyRider*)e)->type==HEAVYRIDER_FIREBALL;
    if(Gachapandora&&e->classID==Gachapandora->classID)return ((EntityGachapandora*)e)->type==GACHAPANDORA_FIREBALL;
    if(DERobot&&e->classID==DERobot->classID)return ((EntityDERobot*)e)->aniID==DEROBOT_BOMB;
    if(HeavyShinobi&&e->classID==HeavyShinobi->classID){EntityHeavyShinobi*h=(EntityHeavyShinobi*)e;return h->type==SHINOBI_ASTERON||h->type==SHINOBI_ASTERONSPIKE;}
#define SHOT(name,expression) if(name&&e->classID==name->classID){Entity##name*s=(Entity##name*)e;return (expression);}
    SHOT(Newtron,s->state==Newtron_State_Projectile||s->type==NEWTRON_PROJECTILE)
    SHOT(BuzzBomber,s->state==BuzzBomber_State_ProjectileCharge||s->state==BuzzBomber_State_ProjectileShot)
    SHOT(Crabmeat,s->state==Crabmeat_State_Projectile)
    SHOT(Spiny,s->state==Spiny_State_Shot||s->state==Spiny_State_ShotDisappear)
    SHOT(Canista,s->state==Canista_StateProjectile_Shot||s->state==Canista_StateProjectile_Fall)
    SHOT(Blaster,s->state==Blaster_State_BeginShot||s->state==Blaster_State_Shot||s->state==Blaster_State_Shell)
    SHOT(Blastoid,s->state==Blastoid_State_Projectile)
    SHOT(Octus,s->state==Octus_State_Shot)
    SHOT(Woodrow,s->state==Woodrow_State_Bomb||s->state==Woodrow_State_BombSpawner)
    SHOT(Kabasira,s->state==Kabasira_State_LaunchedAttack)
    SHOT(MatryoshkaBom,s->state==MatryoshkaBom_State_Shrapnel)
    SHOT(MSBomb,s->state==MSBomb_State_Projectile)
    SHOT(MSOrb,s->state==MSOrb_State_Orb)
#undef SHOT
    return 0;
}
static int objectWraps(Entity*e){return wrapScreen&&wrapObjects&&!spzChildItem(e)&&e->classID<1024&&wrappedClasses[e->classID]&&!enemyProjectile(e);}
static const int launcherTurns[]={0,0,3,1,2,2,1,3};
static const int launcherFlips[]={0,1,0,0,1,0,1,1};
static const char*launcherDirections[]={"Right","Left","Up","Down","Right (upside down)","Left (upside down)","Up (mirrored)","Down (mirrored)"};
static Vector2 quarterVector(Vector2 v,int turns){switch(turns&3){case 1:return (Vector2){-v.y,v.x};case 2:return (Vector2){-v.x,-v.y};case 3:return (Vector2){v.y,-v.x};default:return v;}}
static Vector2 launcherLocal(Vector2 v,Vector2 pivot,int turns){v.x-=pivot.x;v.y-=pivot.y;return quarterVector(v,4-turns);}
static Vector2 launcherWorld(Vector2 v,Vector2 pivot,int turns){v=quarterVector(v,turns);v.x+=pivot.x;v.y+=pivot.y;return v;}
static int handGripY(EntityHandLauncher*h){return h->startPos.y+fixed(24);}
static Vector2 handGrip(EntityHandLauncher*h){Vector2 offset=quarterVector((Vector2){0,fixed(24)},h->rotation/128);offset.x+=h->startPos.x;offset.y+=h->startPos.y;return offset;}
static Vector2 snapHandGrip(int x,int y,int turns){
    int best=33;Vector2 v={fixed(x),fixed(y)};
    if(turns==0&&abs(y-worldH)<best){best=abs(y-worldH);v.y=fixed(worldH);}
    for(int n=0;n<surfaceCount;n++){Surface*s=&surfaces[n];int edge=turns==0?s->t:turns==2?s->b:turns==3?s->l:s->rgt;
        int d=abs((turns&1?x:y)-edge),within=(turns&1)?y>=s->t-16&&y<=s->b+16:x>=s->l-16&&x<=s->rgt+16;
        if(within&&d<best){best=d;if(turns&1)v.x=fixed(edge);else v.y=fixed(edge);}}
    if(turns==0&&editorFloor){int height,angle;if(editorFloor(x,y-32,y+32,0,&height,&angle)&&abs(y-height)<best)v.y=fixed(height);}
    return v;
}
int Desktop_PlayerInHand(EntityPlayer*p){if(!HandLauncher||p->playerID<0||p->playerID>=DESKTOP_ACTOR_COUNT)return 0;foreach_active(HandLauncher,h){if(h->state==HandLauncher_State_GrabbedPlayer&&(h->activePlayers&(1<<p->playerID)))return 1;}return 0;}
int Desktop_SpeedBoosterUpdate(EntitySpeedBooster*s){
    if(!ready||!s->rotation)return 0;
    RSDK.ProcessAnimation(&s->animator);int turn=s->rotation/128;
    Vector2 launch=quarterVector((Vector2){s->direction?-fixed(s->speed):fixed(s->speed),0},turn);
    for(int id=0;id<DESKTOP_ACTOR_COUNT;id++){if(s->playerTimer[id])s->playerTimer[id]--;EntityPlayer*p=RSDK_GET_ENTITY(id,Player);
        if(p->classID!=Player->classID||!p->interaction||Desktop_PlayerPhases(p)||p->state==Player_State_Hurt||s->playerTimer[id])continue;
        Vector2 relative=launcherLocal(p->position,s->position,turn);if(abs(relative.x)>fixed(24)||abs(relative.y)>fixed(28))continue;
        int dot=(launch.x*RSDK.Cos256(p->angle)+launch.y*RSDK.Sin256(p->angle))/256;
        if(p->onGround&&abs(dot)>fixed(s->speed*3/4)){p->groundVel=dot;p->state=p->state==Player_State_Roll?Player_State_Roll:Player_State_Ground;}
        else{p->velocity=launch;p->groundVel=launch.x;p->onGround=false;p->state=Player_State_Air;p->nextAirState=p->nextGroundState=StateMachine_None;RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);}
        s->playerTimer[id]=30;p->controlLock=16;p->pushing=false;p->direction=launch.x<0?FLIP_X:FLIP_NONE;RSDK.PlaySfx(SpeedBooster->sfxSpeedBooster,false,255);
    }return 1;
}
static int handReleaseOnSurface(EntityHandLauncher*h,EntityPlayer*p,int turns){
    Vector2 grip=handGrip(h);int gx=grip.x>>16,gy=grip.y>>16,attached=0;
    for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];
        int edge=turns==3?w->l:turns==1?w->rgt:w->b;
        if(turns&1){if(abs(gx-edge)<=2&&gy>=w->t&&gy<=w->b)attached=1;}
        else if(turns==2&&abs(gy-edge)<=2&&gx>=w->l&&gx<=w->rgt)attached=1;
    }
    if(!attached)return 0;
    Hitbox*box=Player_GetHitbox(p);Vector2 offset=quarterVector((Vector2){0,fixed(box?box->bottom:20)},turns);
    p->position=(Vector2){grip.x-offset.x,grip.y-offset.y};p->angle=turns*64;p->rotation=turns*128;
    p->collisionMode=turns==3?CMODE_LWALL:turns==1?CMODE_RWALL:CMODE_ROOF;
    p->groundVel=h->direction?-fixed(h->speed):fixed(h->speed);p->velocity=quarterVector((Vector2){p->groundVel,0},turns);
    p->onGround=true;p->tileCollisions=TILECOLLISION_DOWN;p->state=Player_State_Ground;p->nextGroundState=p->nextAirState=StateMachine_None;p->controlLock=16;
    logLine("HAND released onto attached window surface; wall angle and speed preserved");return 1;
}
int Desktop_HandLauncherUpdate(EntityHandLauncher*h){
    if(!ready||!h->rotation)return 0;int turns=(h->rotation/128)&3;Vector2 pivot=h->startPos;
    struct {Vector2 pos,velocity;int rotation,angle,mode;int live;} saved[DESKTOP_ACTOR_COUNT]={0};int held=h->activePlayers;
    for(int id=0;id<DESKTOP_ACTOR_COUNT;id++){EntityPlayer*p=RSDK_GET_ENTITY(id,Player);if(p->classID!=Player->classID)continue;
        saved[id].live=1;saved[id].pos=p->position;saved[id].velocity=p->velocity;saved[id].rotation=p->rotation;saved[id].angle=p->angle;saved[id].mode=p->collisionMode;
        p->position=launcherLocal(p->position,pivot,turns);p->velocity=quarterVector(p->velocity,4-turns);p->rotation=0;p->angle=0;p->collisionMode=0;}
    h->position=launcherLocal(h->position,pivot,turns);h->startPos=(Vector2){0,0};h->playerPos=launcherLocal(h->playerPos,pivot,turns);h->hiddenPos=launcherLocal(h->hiddenPos,pivot,turns);
    if(h->handAnimator.animationID==2&&h->handAnimator.frameID==h->handAnimator.frameCount-1)RSDK.SetSpriteAnimation(HandLauncher->aniFrames,3,&h->handAnimator,true,0);
    else if(h->handAnimator.animationID==4&&h->handAnimator.frameID==h->handAnimator.frameCount-1)RSDK.SetSpriteAnimation(HandLauncher->aniFrames,1,&h->handAnimator,true,0);
    StateMachine_Run(h->state);if(h->grabDelay>0)h->grabDelay--;RSDK.ProcessAnimation(&h->baseAnimator);RSDK.ProcessAnimation(&h->handAnimator);
    h->position=launcherWorld(h->position,pivot,turns);h->startPos=pivot;h->playerPos=launcherWorld(h->playerPos,pivot,turns);h->hiddenPos=launcherWorld(h->hiddenPos,pivot,turns);
    for(int id=0;id<DESKTOP_ACTOR_COUNT;id++){if(!saved[id].live)continue;EntityPlayer*p=RSDK_GET_ENTITY(id,Player);
        p->position=launcherWorld(p->position,pivot,turns);p->velocity=quarterVector(p->velocity,turns);
        p->rotation=saved[id].rotation;p->angle=saved[id].angle;p->collisionMode=saved[id].mode;
        if(h->activePlayers&(1<<id)){p->rotation=turns*128;p->angle=turns*64;p->collisionMode=turns==1?CMODE_RWALL:turns==3?CMODE_LWALL:turns==2?CMODE_ROOF:CMODE_FLOOR;}
        if((held&(1<<id))&&!(h->activePlayers&(1<<id))){Vector2 release=quarterVector((Vector2){h->direction?-fixed(h->speed):fixed(h->speed),0},turns);
            if(handReleaseOnSurface(h,p,turns)){}
            else if(turns==2){p->angle=128;p->rotation=256;p->collisionMode=CMODE_ROOF;p->groundVel=h->direction?-fixed(h->speed):fixed(h->speed);}
            else{p->velocity=release;p->groundVel=release.x;p->onGround=false;p->state=Player_State_Air;p->angle=p->rotation=p->collisionMode=0;p->nextAirState=p->nextGroundState=StateMachine_None;RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);}}
    }return 1;
}

static void handDragOffset(Entity*e,int x,int y){if(HandLauncher&&e->classID==HandLauncher->classID){Vector2 grip=handGrip((EntityHandLauncher*)e);itemDragDX=(grip.x>>16)-x;itemDragDY=(grip.y>>16)-y;}}
static int moveHandItem(Entity*e,int x,int y){if(!HandLauncher||e->classID!=HandLauncher->classID)return 0;EntityHandLauncher*h=(EntityHandLauncher*)e;Vector2 grip=handGrip(h),target=snapHandGrip(CLAMP(x+itemDragDX,0,worldW),CLAMP(y+itemDragDY,0,worldH),h->rotation/128);translateItem(e,target.x-grip.x,target.y-grip.y);return 1;}
