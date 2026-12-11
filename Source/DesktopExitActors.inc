typedef struct{EntityPlayer sprite;EntityUIDiorama sonic;int character,nativeSonic,phase,ticks,done,sourceSlot,trailSlot;}DesktopExitActor;
static DesktopExitActor lifeExitActors[2];static int lifeExitActorCount,exitWithBuddy=1;
static EntityUIDiorama*lifeExitSonic(int n){return n?&lifeExitActors[n].sonic:&lifecycleExit;}
static int lifecycleExitOwnsPlayer(EntityPlayer*p){for(int n=0;n<lifeExitActorCount;n++)if(p==RSDK_GET_ENTITY(lifeExitActors[n].sourceSlot,Player))return 1;return 0;}
static void lifecycleExitActorInit(int n,EntityPlayer*source,int sourceSlot){
 DesktopExitActor*a=&lifeExitActors[n];memset(a,0,sizeof(*a));a->trailSlot=-1;a->character=source->characterID;a->sourceSlot=sourceSlot;a->sprite=*source;
 EntityPlayer*p=&a->sprite;p->classID=Player->classID;
 p->sidekick=false;p->isGhost=false;p->superState=SUPERSTATE_NONE;p->superBlendAmount=p->superBlendState=0;p->isTransforming=false;p->inkEffect=INK_NONE;p->alpha=255;p->drawGroup=Zone->playerDrawGroup[1];p->drawFX=FX_FLIP;p->direction&=FLIP_X;p->rotation=p->angle=0;
 const char*path=a->character==ID_TAILS?"Players/Tails.bin":a->character==ID_KNUCKLES?"Players/Knux.bin":a->character==ID_MIGHTY?"Players/Mighty.bin":a->character==ID_RAY?"Players/Ray.bin":"Players/Sonic.bin";
 p->aniFrames=RSDK.LoadSpriteAnimation(path,SCOPE_STAGE);p->velocity=(Vector2){p->direction?-0x10000:0x10000,-0x68000};
 RSDK.SetSpriteAnimation(p->aniFrames,a->character==ID_KNUCKLES?ANI_VICTORY:ANI_JUMP,&p->animator,true,0);
 if(!p->animator.frames)RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);
 if(a->character==ID_TAILS)RSDK.SetSpriteAnimation(p->tailFrames,1,&p->tailAnimator,true,0);
 if(a->character==ID_SONIC){EntityUIDiorama*e=lifeExitSonic(n);memset(e,0,sizeof(*e));e->position=(Vector2){p->position.x-fixed(72),p->position.y-fixed(13)};e->needsSetup=true;e->drawGroup=4;ObjectUIDiorama*saved=UIDiorama;UIDiorama=&lifecycleExitObject;lifecycleContext((Entity*)e,UIDiorama_State_Exit);UIDiorama=saved;UIDiorama_StateInfo_Exit*info=(void*)e->values;a->nativeSonic=info->sonicAnimator.frames&&info->sonicAnimator.frameCount>=11;}
 if(!a->nativeSonic){
  p->drawFX=FX_ROTATE|FX_FLIP;
  // Native abilities require their real player slot (Mighty creates an ImageTrail).
  p->camera=NULL;p->underwater=p->drownTimer=p->deathType=0;p->speedShoesTimer=0;p->invertGravity=false;p->isChibi=false;
  p->velocity=(Vector2){0,0};p->groundVel=0;p->collisionMode=CMODE_FLOOR;p->onGround=true;p->tileCollisions=TILECOLLISION_NONE;
  p->stateInput=Player_Input_P1;p->nextAirState=p->nextGroundState=StateMachine_None;
  p->left=p->right=p->up=p->down=p->jumpPress=false;p->jumpHold=true;p->abilityValue=p->abilitySpeed=p->timer=0;
  Player_UpdatePhysicsState(p);*source=*p;Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)source;SceneInfo->entitySlot=sourceSlot;
  if(a->character==ID_KNUCKLES){source->state=Player_State_Victory;RSDK.SetSpriteAnimation(source->aniFrames,ANI_VICTORY,&source->animator,true,0);}
  else Player_Action_Jump(source);
  a->sprite=*source;SceneInfo->entity=saved;SceneInfo->entitySlot=slot;
 }
 source->active=a->nativeSonic?ACTIVE_NEVER:ACTIVE_NORMAL;source->visible=false;source->interaction=!a->nativeSonic;source->isGhost=true;
}

static void lifecycleExitActorTick(int n){
 DesktopExitActor*a=&lifeExitActors[n];if(a->done)return;a->ticks++;
 if(a->nativeSonic){EntityUIDiorama*e=lifeExitSonic(n);UIDiorama_StateInfo_Exit*info=(void*)e->values;
  if(info->isOffScreen&&e->position.y+fixed(13)+info->sonicPos.y<fixed(worldH+64)){info->isOffScreen=false;info->processVelocity=true;}
  ObjectUIDiorama*saved=UIDiorama;UIDiorama=&lifecycleExitObject;lifecycleContext((Entity*)e,UIDiorama_State_Exit);UIDiorama=saved;
  a->done=info->isOffScreen&&e->position.y+fixed(13)+info->sonicPos.y>=fixed(worldH+64);
 }else{
  EntityPlayer*p=RSDK_GET_ENTITY(a->sourceSlot,Player);*p=a->sprite;
  Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=a->sourceSlot;
  Desktop_BeginPlayerPalette(p);int grounded=p->onGround;
  if(a->character!=ID_KNUCKLES&&!a->phase&&p->velocity.y>=0){
   a->phase=1;p->jumpPress=true;
   if(a->character==ID_TAILS)Player_JumpAbility_Tails();
   else if(a->character==ID_MIGHTY){Player_JumpAbility_Mighty();EntityImageTrail*trail=RSDK_GET_ENTITY(Desktop_PlayerAuxSlot(p,1),ImageTrail);if(trail->classID==ImageTrail->classID){a->trailSlot=RSDK.GetEntitySlot(trail);trail->player=&a->sprite;}}
   else if(a->character==ID_RAY){p->left=p->direction==FLIP_X;p->right=!p->left;Player_JumpAbility_Ray();}
   p->jumpPress=false;
  }
  // Flight carry and terrain collisions are disabled only for departing actors.
  // The original states supply jump gravity, flight, dive and hammer-drop motion.
  int chibi=p->isChibi;if(a->character==ID_TAILS)p->isChibi=true;
  StateMachine_Run(p->state);p->isChibi=chibi;
  if(a->character==ID_KNUCKLES&&grounded&&!p->onGround){a->phase=1;RSDK.PlaySfx(Player->sfxJump,false,255);}
  p->position.x+=p->velocity.x;p->position.y+=p->velocity.y;
  if(a->character==ID_KNUCKLES&&a->phase&&p->animator.frameID>=6){p->animator.frameID=6;p->animator.speed=0;p->animator.timer=0;}
  else RSDK.ProcessAnimation(&p->animator);
  if(a->character==ID_TAILS&&!a->phase){p->tailRotation=RSDK.ATan2(p->velocity.x,p->velocity.y)<<1;if(p->direction==FLIP_X)p->tailRotation=(p->tailRotation-256)&0x1FF;p->tailDirection=p->direction;RSDK.ProcessAnimation(&p->tailAnimator);}
  Desktop_EndPlayerPalette(p);p->visible=true;a->sprite=*p;SceneInfo->entity=saved;SceneInfo->entitySlot=slot;
  RECT bounds={0};SetRectEmpty(&bounds);lifecycleSpriteBounds(&bounds,&p->animator,p->position,p->direction&FLIP_X);
  if(a->character==ID_TAILS&&!a->phase)lifecycleSpriteBounds(&bounds,&p->tailAnimator,p->position,p->direction&FLIP_X);
  a->done=a->phase&&(bounds.top>=worldH||bounds.bottom<=0||bounds.left>=worldW||bounds.right<=0);
  p->active=a->done?ACTIVE_NEVER:ACTIVE_NORMAL;p->visible=false;p->interaction=!a->done;p->isGhost=true;p->tileCollisions=TILECOLLISION_NONE;
 }

 if(a->done){char line[120];snprintf(line,sizeof(line),"EXIT actor left screen slot=%d character=%d ticks=%d",a->sourceSlot,a->character,a->ticks);logLine(line);}
}
static void lifecycleExitActorsDraw(void){
 for(int n=0;n<lifeExitActorCount;n++){DesktopExitActor*a=&lifeExitActors[n];if(a->done)continue;
  if(a->nativeSonic){EntityUIDiorama*e=lifeExitSonic(n);ObjectUIDiorama*saved=UIDiorama;UIDiorama=&lifecycleExitObject;int group=SceneInfo->currentDrawGroup;SceneInfo->currentDrawGroup=e->drawGroup+1;lifecycleContext((Entity*)e,UIDiorama_Draw_Exit);SceneInfo->currentDrawGroup=group;UIDiorama=saved;}
  else{Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)&a->sprite;
   if(a->character==ID_TAILS&&!a->phase){int rotation=a->sprite.rotation,direction=a->sprite.direction;a->sprite.rotation=a->sprite.tailRotation;a->sprite.direction=a->sprite.tailDirection;RSDK.DrawSprite(&a->sprite.tailAnimator,NULL,false);a->sprite.rotation=rotation;a->sprite.direction=direction;}
   RSDK.DrawSprite(&a->sprite.animator,NULL,false);SceneInfo->entity=saved;}

 }
}

static int lifecycleExitSoundPending(void){
 if(!soundEnabled||!effectsEnabled||!RSDK.IsSfxPlaying)return 0;
 for(int n=0;n<lifeExitActorCount;n++)if(lifeExitActors[n].character==ID_MIGHTY&&lifeExitActors[n].phase)
  return RSDK.IsSfxPlaying(Player->sfxMightyDrill)||RSDK.IsSfxPlaying(Player->sfxRelease);
 return 0;
}
