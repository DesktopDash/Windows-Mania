// Keep native death poses, launch speed, gravity and sounds while the desktop
// lifecycle owns respawning instead of Mania's scene transition.
static void desktopDeathPresentation(EntityPlayer*p){
    int drown=p->deathType==PLAYER_DEATH_DROWN||p->state==Player_State_Drown;
    int sound=p->deathType==PLAYER_DEATH_DIE_USESFX;
    int nativeDrown=p->state==Player_State_Drown;
    p->underwater=0;p->drownTimer=0;p->rings=0;p->shield=SHIELD_NONE;
    p->superState=SUPERSTATE_NONE;p->superBlendState=p->superBlendAmount=0;p->isTransforming=false;
    Player_ChangeCharacter(p,p->characterID);Player_UpdatePhysicsState(p);
    p->deathType=PLAYER_DEATH_NONE;p->state=drown?Player_State_Drown:Player_State_Death;p->nextAirState=p->nextGroundState=StateMachine_None;
    p->interaction=false;p->onGround=false;p->tileCollisions=TILECOLLISION_NONE;
    p->velocity.x=p->groundVel=0;p->velocity.y=drown?0:-0x68000;
    if(drown)p->gravityStrength=0x1000;else p->drawGroup=Zone->playerDrawGroup[1];
    p->speedShoesTimer=p->invincibleTimer=p->blinkTimer=0;p->visible=true;
    RSDK.SetSpriteAnimation(p->aniFrames,drown?ANI_DROWN:ANI_DIE,&p->animator,true,0);
    if(p==player())Music_JingleFadeOut(TRACK_DROWNING,false);
    if(drown&&!nativeDrown&&Water)RSDK.PlaySfx(Water->sfxDrown,false,255);
    else if(sound)RSDK.PlaySfx(Player->sfxHurt,false,255);
}
static void desktopDeathMotion(EntityPlayer*p){p->velocity.x=0;p->velocity.y+=p->gravityStrength;p->position.y+=p->velocity.y;RSDK.ProcessAnimation(&p->animator);}
