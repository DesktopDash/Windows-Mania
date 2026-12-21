// Native pre-Plus Metal Sonic phase-2 attacks, adapted to the desktop arena.
// Decompiled by Rubberduckycooly & RMGRich; original object by Christian Whitehead / Simon Thomley.
static void DesktopLegacy_MetalSonic_State_Hover_Phase2(void);
static void DesktopLegacy_MetalSonic_State_SetupElectricAttack_Phase2(void);
static void DesktopLegacy_MetalSonic_State_StartElectricAttack_Phase2(void);
static void DesktopLegacy_MetalSonic_State_ElectricAttack_Phase2(void);
static void DesktopLegacy_MetalSonic_State_SetupBallAttack_Phase2(void);
static void DesktopLegacy_MetalSonic_State_BallAttack_Phase2(void);
static void DesktopLegacy_MetalSonic_State_DashAttack_Phase2(void);
static void DesktopLegacy_MetalSonic_State_FinishAttack_Phase2(void);
static int metalElectricHeight(void){return fixed(CLAMP((metalChaseTarget()->position.y>>16)-96,32,bossFloor(metalChaseTarget()->position.x>>16)-100));}
static void metalElectricBob(EntityMetalSonic*m){
 int delta=metalElectricHeight()-m->position.y;
 // Reach distant desktop ledges at the existing three-pixel hover speed;
 // keep the original one-pixel bob once inside the attack's height band.
 if(abs(delta)>fixed(32)){int desired=CLAMP(delta/16,-0x30000,0x30000);m->velocity.y+=CLAMP(desired-m->velocity.y,-0x2000,0x2000);return;}
 m->velocity.y=CLAMP(m->velocity.y,-0x10000,0x10000);
 if(m->position.y<=metalElectricHeight()){if(m->velocity.y<0x10000)m->velocity.y+=0x1000;}
 else if(m->velocity.y>=-0x10000)m->velocity.y-=0x1000;
}
static void DesktopLegacy_MetalSonic_State_Hover_Phase2(void)
{
    RSDK_THIS(MetalSonic);
    EntityPlayer *player1 = metalChaseTarget();
    EntityPlatform *wall = RSDK_GET_ENTITY(SceneInfo->entitySlot + 2, Platform);

    int gap=Desktop_WrapDistance(player1->position.x+fixed(48)-self->position.x);
    int desired=player1->velocity.x+CLAMP(gap/24,-0x30000,0x30000);
    self->velocity.x+=CLAMP(desired-self->velocity.x,-0x3000,0x3000);
    self->velocity.y=CLAMP((fixed(metalChaseFloor()-36)-self->position.y)/16,-0x30000,0x30000);
    self->position.x += self->velocity.x;
    self->position.y += self->velocity.y;

    if (RSDK.ObjectTileCollision(self, Zone->collisionLayers, CMODE_FLOOR, 0, 0, 0x140000, true))
        self->velocity.y = 0;

    if (self->direction == FLIP_X) {
        self->direction = FLIP_NONE;
        RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_HOVERTURN, &self->metalSonicAnimator, true, 0);
    }

    desktopMetalConstrain(self);


    if (--self->attackTimer <= 0 && !player1->blinkTimer) {
        if (self->velocity.x < 0x60000)
            self->velocity.x = 0x60000;
        self->attackTimer = 150;

        self->attackType = RSDK.Rand(0, 6);
        while ((1 << self->attackType) & MetalSonic->finishedAttacks) self->attackType = RSDK.Rand(0, 6);

        MetalSonic->finishedAttacks |= 1 << self->attackType;
        if (MetalSonic->finishedAttacks == 0x3F)
            MetalSonic->finishedAttacks = 0;

        self->attackType >>= 1;
        switch (self->attackType) {
            case MS_ATTACK_DASH:
                RSDK.PlaySfx(MetalSonic->sfxMSFireball, false, 0xFF);

                RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_DASHATTACK, &self->metalSonicAnimator, false, 0);
                RSDK.SetSpriteAnimation(-1, 0, &self->boosterAnimator, false, 0);
                self->attackTimer = 60;
                self->state = DesktopLegacy_MetalSonic_State_DashAttack_Phase2;
                break;

            case MS_ATTACK_ELECTRIC:
                RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_ELECTRICATTACK, &self->metalSonicAnimator, true, 0);

                RSDK.PlaySfx(MetalSonic->sfxMSElecPulse, false, 0xFF);
                self->state = DesktopLegacy_MetalSonic_State_SetupElectricAttack_Phase2;
                break;

            case MS_ATTACK_BALL:
                self->attackTimer = 60;
                self->targetPos.x = (RSDK.Rand(-3, 7) << 14) + 0x78000;
                self->targetPos.y = -0x80000;

                RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_BALLATTACK, &self->metalSonicAnimator, true, 0);
                RSDK.PlaySfx(MetalSonic->sfxMSBall, false, 0xFF);
                self->state = DesktopLegacy_MetalSonic_State_SetupBallAttack_Phase2;
                break;
        }
    }

    desktopMetalCollisions(self);
}
static void DesktopLegacy_MetalSonic_State_SetupElectricAttack_Phase2(void)
{
    RSDK_THIS(MetalSonic);

    EntityPlatform *wall = RSDK_GET_ENTITY(SceneInfo->entitySlot + 2, Platform);

    int gap=Desktop_WrapDistance(self->position.x-metalChaseTarget()->position.x);
    int desired=metalChaseTarget()->velocity.x+CLAMP((fixed(MIN(224,worldW/3))-gap)/16,-0x20000,0x50000);
    self->velocity.x+=CLAMP(desired-self->velocity.x,-0xC00,0xC00);

    self->position.x += self->velocity.x;
    self->position.y += self->velocity.y;

    metalElectricBob(self);

    desktopMetalConstrain(self);


    int lead=MIN(160,worldW/4);
    if (++self->timer>=45&&Desktop_WrapDistance(self->position.x-metalChaseTarget()->position.x)>=fixed(lead)&&abs(self->position.y-metalElectricHeight())<=fixed(32)) {
        self->timer=0;
        self->direction = FLIP_X;
        self->state = DesktopLegacy_MetalSonic_State_StartElectricAttack_Phase2;
    }

    foreach_active(Player, player)
    {
        if (Player_CheckCollisionTouch(player, self, &MetalSonic->hitboxHover))
            Player_Hurt(player, self);
    }
}
static void DesktopLegacy_MetalSonic_State_StartElectricAttack_Phase2(void)
{
    RSDK_THIS(MetalSonic);

    EntityPlayer *player1 = metalChaseTarget();
    EntityPlatform *wall = RSDK_GET_ENTITY(SceneInfo->entitySlot + 2, Platform);

    self->velocity.x = player1->velocity.x-0x10000;
    self->position.x += self->velocity.x;
    self->position.y += self->velocity.y;

    metalElectricBob(self);

    desktopMetalConstrain(self);


    if (++self->timer>=30&&Desktop_WrapDistance(self->position.x-player1->position.x)<=fixed(MIN(136,worldW/4))) {
        self->timer=0;
        self->attackTimer = 120;

        self->state = DesktopLegacy_MetalSonic_State_ElectricAttack_Phase2;
    }

    foreach_active(Player, player)
    {
        if (Player_CheckCollisionTouch(player, self, &MetalSonic->hitboxHover))
            Player_Hurt(player, self);
    }
}
static void DesktopLegacy_MetalSonic_State_ElectricAttack_Phase2(void)
{
    RSDK_THIS(MetalSonic);
    EntityPlayer *player1 = metalChaseTarget();
    EntityPlatform *wall = RSDK_GET_ENTITY(SceneInfo->entitySlot + 2, Platform);

    int gap=Desktop_WrapDistance(self->position.x-player1->position.x);
    self->velocity.x=player1->velocity.x+CLAMP((fixed(MIN(136,worldW/4))-gap)/16,-0x20000,0x20000);
    self->position.x+=self->velocity.x;
    self->position.y += self->velocity.y;

    metalElectricBob(self);

    desktopMetalConstrain(self);


    switch (--self->attackTimer) {
        case 0:
            self->attackTimer = 120;
            self->velocity.y = 0x10000;

            RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_HOVER, &self->metalSonicAnimator, false, 0);
            self->state = DesktopLegacy_MetalSonic_State_FinishAttack_Phase2;
            break;

        case 30:
        case 60:
        case 90: {
            EntityMSOrb *orb = CREATE_ENTITY(MSOrb, NULL, self->position.x, self->position.y);
            orb->velocity.x = player1->velocity.x - 0x40000;
            orb->velocity.y = (RSDK.Rand(-1, 2) + 2) << 16;
            RSDK.PlaySfx(MetalSonic->sfxMSShoot, false, 0xFF);
            break;
        }

        default: break;
    }

    foreach_active(Player, player)
    {
        if (Player_CheckCollisionTouch(player, self, &MetalSonic->hitboxHover))
            Player_Hurt(player, self);
    }
}
static void DesktopLegacy_MetalSonic_State_SetupBallAttack_Phase2(void)
{
    RSDK_THIS(MetalSonic);

    int32 angle = RSDK.ATan2(self->targetPos.x, self->targetPos.y);
    EntityPlatform *wall = RSDK_GET_ENTITY(SceneInfo->entitySlot + 2, Platform);

    self->unusedVec1.x = self->position.x + (RSDK.Cos256(angle + 0xC0) << 12);
    self->unusedVec1.y = self->position.y + (RSDK.Sin256(angle - 0x40) << 12);
    self->unusedVec2.x = self->position.x + (RSDK.Cos256(angle + 0x40) << 12);
    self->unusedVec2.y = self->position.y + (RSDK.Sin256(angle + 0x40) << 12);
    self->unusedVec3.x = self->position.x + (RSDK.Cos256(angle + 0x00) << 14);
    self->unusedVec3.y = self->position.y + (RSDK.Sin256(angle + 0x00) << 14);

    self->position.x += self->velocity.x;
    self->position.y += self->velocity.y;

    desktopMetalConstrain(self);


    self->attackTimer--;
    if (self->attackTimer <= 0) {
        self->unusedVec1.x = -1;
        self->attackTimer = 8;
        self->targetPos.y=MAX(self->position.y,fixed(metalChaseFloor()-32));
        EntityPlayer*p=metalChaseTarget();int dx=Desktop_WrapDistance(p->position.x-self->position.x);
        // Eight native rebounds. Use loose takeoff aim around the runner; no
        // homing during flight, so changing direction or jumping can dodge it.
        self->velocity.x=p->velocity.x+CLAMP((dx+fixed(RSDK.Rand(-24,25)))/96,-0x20000,0x20000);self->velocity.y=-0x80000;
        RSDK.PlaySfx(Player->sfxPeelRelease, false, 0xFF);
        self->state = DesktopLegacy_MetalSonic_State_BallAttack_Phase2;
    }

    foreach_active(Player, player)
    {
        if (Player_CheckCollisionTouch(player, self, &MetalSonic->hitboxHover))
            Player_Hurt(player, self);
    }
}
static void DesktopLegacy_MetalSonic_State_BallAttack_Phase2(void)
{
    RSDK_THIS(MetalSonic);

    EntityPlatform *wall = RSDK_GET_ENTITY(SceneInfo->entitySlot + 2, Platform);

    self->position.x += self->velocity.x;
    self->position.y += self->velocity.y;
    self->velocity.y += 0x3800;

    int floor=MIN(self->targetPos.y,fixed(bossFloor(self->position.x>>16)-32));
    if (self->velocity.y>=0 && self->position.y>=floor) {
        self->position.y=floor;
        if (!--self->attackTimer) {
            self->attackTimer = 120;
            RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_HOVER, &self->metalSonicAnimator, false, 2);
            self->state = DesktopLegacy_MetalSonic_State_FinishAttack_Phase2;
        }
        else {
            EntityPlayer*p=metalChaseTarget();int dx=Desktop_WrapDistance(p->position.x-self->position.x);
            self->velocity.x=p->velocity.x+CLAMP((dx+fixed(RSDK.Rand(-24,25)))/96,-0x20000,0x20000);self->velocity.y=-0x80000;
            RSDK.PlaySfx(MetalSonic->sfxRockemSockem, false, 0xFF);
        }
    }

    desktopMetalConstrain(self);


    foreach_active(Player, player)
    {
        if (Player_CheckCollisionTouch(player, self, &MetalSonic->hitboxHover))
            Player_Hurt(player, self);
    }
}
static void DesktopLegacy_MetalSonic_State_DashAttack_Phase2(void)
{
    RSDK_THIS(MetalSonic);

    EntityPlayer *player1 = metalChaseTarget();
    EntityPlatform *wall = RSDK_GET_ENTITY(SceneInfo->entitySlot + 2, Platform);

    if (self->velocity.x < 0xD0000)
        self->velocity.x += 0x1000;

    self->position.x += self->velocity.x;
    self->position.y += self->velocity.y;

    desktopMetalConstrain(self);


    if (self->attackTimer) {
        self->attackTimer--;
    }
    else if (Desktop_WrapDistance(self->position.x-player1->position.x)>0x400000) {
        self->attackTimer = 120;
        RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_FLY, &self->metalSonicAnimator, false, 2);
        self->state = DesktopLegacy_MetalSonic_State_FinishAttack_Phase2;
    }

    foreach_active(Player, player)
    {
        if (Player_CheckCollisionTouch(player, self, &MetalSonic->hitboxHover))
            Player_Hurt(player, self);
    }
}
static void DesktopLegacy_MetalSonic_State_FinishAttack_Phase2(void)
{
    RSDK_THIS(MetalSonic);

    EntityPlayer *player1 = metalChaseTarget();

    int gap=Desktop_WrapDistance(player1->position.x+fixed(8)-self->position.x);
    int desired=player1->velocity.x+CLAMP(gap/16,-0x30000,0x20000);
    self->velocity.x+=CLAMP(desired-self->velocity.x,-0x3000,0x3000);

    self->position.x += self->velocity.x;
    self->position.y += self->velocity.y;

    if (self->position.y >= fixed(metalChaseFloor()-36)) {
        self->position.y = fixed(metalChaseFloor()-36);
        self->velocity.y = 0;
    }

    if (self->position.x < player1->position.x && self->direction == FLIP_X) {
        self->direction = FLIP_NONE;
        RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_HOVERTURN, &self->metalSonicAnimator, true, 0);
    }

    desktopMetalConstrain(self);

    EntityPlatform *wall = RSDK_GET_ENTITY(SceneInfo->entitySlot + 2, Platform);

    if (++self->timer>=120) {
        self->timer=0;
        self->attackTimer = 150;
        RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_BOOSTER_WEAK, &self->boosterAnimator, false, 0);
        RSDK.SetSpriteAnimation(MetalSonic->aniFrames, MS_ANI_HOVER, &self->metalSonicAnimator, false, 0);
        self->state = DesktopLegacy_MetalSonic_State_Hover_Phase2;
    }

    desktopMetalCollisions(self);
}



