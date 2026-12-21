// Shared Stage 2 intentions. Only native input fields drive the actual moves.
enum { AUTO_DO_NONE, AUTO_DO_LOOK, AUTO_DO_DUCK, AUTO_DO_IDLE,
       AUTO_DO_SOCIAL_DUCK, AUTO_DO_SOCIAL_HOP, AUTO_DO_SPAR,
       AUTO_DO_SPIN, AUTO_DO_PEEL };
enum { AUTO_AIR_NONE, AUTO_AIR_DROP, AUTO_AIR_FLY, AUTO_AIR_GLIDE,
       AUTO_AIR_STOMP, AUTO_AIR_RAY, AUTO_AIR_INSTA };
static int autoThreat(EntityPlayer*p){if(autoNearbyOpponent(p,128))return 1;
 for(int n=0;n<512;n++){AutoObject*c=&autoObjects[n];if(c->kind!=AUTO_ENEMY&&c->kind!=AUTO_HAZARD)continue;Entity*e=RSDK_GET_ENTITY_GEN(c->slot);if(e->classID==c->cls&&abs(Desktop_WrapDistance(e->position.x-p->position.x))<fixed(110)&&abs(e->position.y-p->position.y)<fixed(72))return 1;}return 0;
}
static void autoCancelBehavior(AutoRoamer*a){a->noticeUntil=a->knuxPlan=a->knuxActive=0;a->behavior=AUTO_DO_NONE;a->partner=-1;a->airPlan=AUTO_AIR_NONE;a->airAge=0;a->socialReady=a->socialHops=0;}
static void autoBeginBehavior(AutoRoamer*a,int kind,int duration){a->behavior=kind;a->behaviorStart=frames;a->behaviorUntil=frames+duration;a->partner=-1;a->socialReady=a->socialHops=0;a->socialAttacker=-1;}
#include "DesktopAutoKnuckles.inc"
#include "DesktopAutoNotice.inc"
#include "DesktopAutoEdge.inc"
#include "DesktopAutoMighty.inc"
#include "DesktopAutoRecovery.inc"
static int autoSocialGround(EntityPlayer*p,EntityPlayer*q){
 int x=p->position.x>>16,z=q->position.x>>16,foot=autoFoot(p),floor;if(p->collisionPlane!=q->collisionPlane||abs(z-x)>220||abs(autoFoot(q)-foot)>24)return 0;
 for(int n=0;n<3;n++){int at=x+(z-x)*n/2;if(!autoGround(at,foot-16,foot+24,p->collisionPlane,&floor))return 0;for(int i=0;i<surfaceCount;i++){Surface*w=&surfaces[i];if(at>=w->l&&at<w->rgt&&w->t<foot-24&&w->b>(p->position.y>>16)-16)return 0;}}
 return 1;
}
static void autoRestBehavior(EntityPlayer*p,AutoRoamer*a){
 unsigned pick=autoRandom(a,10);int kind=pick<2?AUTO_DO_LOOK:pick<4?AUTO_DO_DUCK:AUTO_DO_IDLE;
 autoBeginBehavior(a,kind,kind==AUTO_DO_IDLE?180+autoRandom(a,181):60+autoRandom(a,61));a->until=MAX(a->until,a->behaviorUntil);
 if(frames<a->nextSocial||autoCount<2||a->pushWindow||a->liftRole||autoThreat(p))return;
 a->nextSocial=frames+900+autoRandom(a,901);
 for(int s=0;s<autoCount;s++){AutoRoamer*b=&autoActors[s];EntityPlayer*q=RSDK_GET_ENTITY(s,Player);if(q==p||b->manual||b->dead||b->held||b->pushWindow||b->liftRole||b->partner>=0||!q->onGround||frames<b->nextSocial||q->state==Player_State_Hurt||abs(q->position.y-p->position.y)>fixed(24)||abs(Desktop_WrapDistance(q->position.x-p->position.x))>fixed(200)||!autoSocialGround(p,q)||autoThreat(q))continue;
  int type=autoRandom(a,8),event=type==0?AUTO_DO_SPAR:type<3?AUTO_DO_SOCIAL_HOP:type<6?AUTO_DO_SOCIAL_DUCK:AUTO_DO_IDLE;
  autoBeginBehavior(a,event,150);autoBeginBehavior(b,event,150);a->partner=s;b->partner=RSDK.GetEntitySlot(p);a->until=b->until=frames+156;a->goal=b->goal=AUTO_REST;a->target=b->target=-1;b->nextSocial=frames+900+autoRandom(b,901);break;
 }
}
static EntityPlayer*autoPlayHurtTarget;
int Desktop_PlayfulHurt(EntityPlayer*p){return p==autoPlayHurtTarget&&autoOwned(p);}
static int autoPlayHurt(EntityPlayer*p,EntityPlayer*source){
 if(!autoOwned(p)||!autoOwned(source)||p->superState!=SUPERSTATE_NONE)return 0;
 // Scope the native no-ring-loss hurt branch to this playful contact only.
 int side=p->sidekick;p->sidekick=true;Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=RSDK.GetEntitySlot(p);EntityPlayer*previousTarget=autoPlayHurtTarget;autoPlayHurtTarget=p;int hit=Player_Hurt(p,source);autoPlayHurtTarget=previousTarget;SceneInfo->entity=saved;SceneInfo->entitySlot=slot;p->sidekick=side;return hit;
}
static int autoAirInput(EntityPlayer*p,AutoRoamer*a){
 if(autoKnuxAirInput(p,a))return 1;
 if(p->state==Player_State_KnuxWallClimb){if(!a->climbUntil)a->climbUntil=frames+((a->goal==AUTO_PLATFORM||a->goal==AUTO_SUPPORT)?CLAMP((p->position.y>>16)-a->y+120,120,worldH+180):90+autoRandom(a,151));if(frames>=a->climbUntil){p->jumpPress=p->jumpHold=true;if((p->position.y>>16)<worldH-160&&a->goal!=AUTO_ENEMY)autoKnuxArm(a,p->direction&FLIP_X?1:-1);a->climbUntil=0;a->nextAbility=frames+240;}else p->up=true;return 1;}a->climbUntil=0;
 if(p->state==Player_State_TailsFlight){a->airAge++;int dx=Desktop_WrapDistance(fixed(a->x)-p->position.x)>>16,desired=a->y-((a->goal==AUTO_PLATFORM||a->goal==AUTO_SUPPORT)?36:0);p->left=dx<-18;p->right=dx>18;p->jumpHold=true;p->jumpPress=a->airAge<460&&p->timer<460&&desired<(p->position.y>>16)-12&&(p->position.y>>16)>40&&a->airAge%6==0;return 1;}
 if(p->state!=Player_State_RayGlide)a->rayActive=0;
 if(p->state==Player_State_RayGlide){
  if(!a->rayActive){a->rayActive=1;a->airAge=0;a->rayUntil=frames+600+autoRandom(a,601);a->rayExit=-1;a->rayFinishAt=0;a->rayCycles=0;a->rayLastUp=p->rotation;}
  a->airAge++;if(p->rotation&&!a->rayLastUp)a->rayCycles++;a->rayLastUp=p->rotation;
  int floor=worldH;autoGround(p->position.x>>16,autoFoot(p),worldH+2,p->collisionPlane,&floor);int clearance=floor-autoFoot(p),forward=!(p->direction&FLIP_X);
  if(a->rayExit<0&&(frames>=a->rayUntil||(a->rayCycles>=2&&p->abilityTimer<=64))){a->rayExit=autoRandom(a,3);a->rayFinishAt=frames+(a->rayExit==1?0:45);}
  p->jumpHold=a->rayExit<0||frames<a->rayFinishAt;
  int dive=p->rotation?((!p->abilitySpeed&&p->velocity.y>=-fixed(2))||(p->position.y>>16)<MAX(64,(-p->velocity.y>>16)*24)):!(p->abilityValue<=0x10&&(p->velocity.y>MIN(fixed(12),MAX(fixed(5),abs(p->velocity.x)+fixed(2)))||clearance<MAX(32,(MAX(0,p->velocity.y)>>16)*6+18)));
  if(a->rayExit==0)dive=0;else if(a->rayExit==2){dive=1;if(clearance<48)p->jumpHold=false;}
  p->right=dive?forward:!forward;p->left=!p->right;return 1;
 }
 if(p->state==Player_State_KnuxGlideLeft||p->state==Player_State_KnuxGlideRight){a->airAge++;p->jumpHold=a->airAge<150;p->left=a->x<(p->position.x>>16)-24;p->right=a->x>(p->position.x>>16)+24;return 1;}
 if(p->state==Player_State_DropDash){p->jumpHold=true;return 0;}
 if(p->onGround){a->airPlan=AUTO_AIR_NONE;a->airAge=0;return 0;}
 if(a->airPlan&&p->state==Player_State_Air&&p->animator.animationID==ANI_JUMP){
  a->airAge++;int age=a->airAge;
  if(a->airPlan==AUTO_AIR_RAY&&age<=25){p->jumpHold=age<22||age>24;p->jumpPress=age==25&&p->jumpAbilityState==1;p->left=(p->direction&FLIP_X)!=0;p->right=!p->left;return 1;}
  if(age>=22){p->jumpHold=age>24;p->jumpPress=age==25&&p->jumpAbilityState==1;
   if(a->airPlan==AUTO_AIR_STOMP){int floor;if(!autoGround(p->position.x>>16,autoFoot(p),worldH+2,p->collisionPlane,&floor)){a->airPlan=0;p->jumpPress=false;}}
   // Ray's native activation chooses dive versus swoop from facing/input.
   // Commit this single input frame before destination steering can reverse it.
   if(a->airPlan==AUTO_AIR_RAY&&age<=25){p->left=(p->direction&FLIP_X)!=0;p->right=!p->left;return 1;}
  }
 }
 return 0;
}
#include "DesktopAutoSocial.inc"
static int autoBehaviorInput(EntityPlayer*p,AutoRoamer*a){
 int age=frames-a->behaviorStart;
 if(a->behavior){
  if(frames>=a->behaviorUntil||p->state==Player_State_Hurt||autoThreat(p)){if(a->partner>=0)autoSocialStop(a);else autoCancelBehavior(a);a->until=0;return 0;}
  if(a->partner>=0)return autoSocialInput(p,a);
  if(a->behavior==AUTO_DO_SPIN||a->behavior==AUTO_DO_PEEL){
   if(!p->onGround){a->behavior=0;return 0;}
   if(abs(p->groundVel)>0x4000&&p->state!=Player_State_Spindash&&p->state!=Player_State_Peelout){p->left=p->groundVel>0;p->right=p->groundVel<0;a->behaviorStart=frames;return 1;}
   int peel=a->behavior==AUTO_DO_PEEL;p->up=peel&&age<40;p->down=!peel&&age<40;p->jumpPress=(peel?age==10:age==10||age==20||age==30);p->jumpHold=p->jumpPress;if(age>=40){a->behavior=0;a->burstUntil=frames+90;}return 1;
  }
  if(p->onGround&&abs(p->groundVel)>0x2666){p->left=p->groundVel>0;p->right=p->groundVel<0;return 1;}
  if(a->behavior==AUTO_DO_LOOK)p->up=true;
  else if(a->behavior==AUTO_DO_DUCK)p->down=true;
  else if(a->behavior==AUTO_DO_SOCIAL_DUCK)p->down=age%36<18;
  else if(a->behavior==AUTO_DO_SOCIAL_HOP){p->jumpPress=p->onGround&&(age==30||age==90);p->jumpHold=age%60>=30&&age%60<48;}
  return 1;
 }
 return autoAirInput(p,a);
}
static void autoPlanJump(EntityPlayer*p,AutoRoamer*a,int hazard){
 a->airAge=0;a->airPlan=AUTO_AIR_NONE;double jump=fabs(p->jumpStrength/65536.0),gravity=MAX(.08,fabs(p->gravityStrength/65536.0));int nativeHeight=(int)(jump*jump/(2*gravity));int route=(a->goal==AUTO_PLATFORM||a->goal==AUTO_SUPPORT)&&a->y<autoFoot(p)-nativeHeight&&(p->characterID==ID_TAILS||p->characterID==ID_KNUCKLES&&knucklesClimb);if(frames<a->nextAbility&&!route)return;
 int intent=a->goal==AUTO_ENEMY||a->goal==AUTO_MONITOR||(a->goal==AUTO_PLATFORM||a->goal==AUTO_SUPPORT)||a->y<autoFoot(p)-60;
 if(!intent&&p->characterID!=ID_RAY&&autoRandom(a,4))return;
 switch(p->characterID){
  case ID_SONIC:if(a->goal==AUTO_ENEMY&&instaShield&&p->shield==SHIELD_NONE)a->airPlan=AUTO_AIR_INSTA;else if(dropDash&&!instaShield&&p->shield==SHIELD_NONE&&!hazard)a->airPlan=AUTO_AIR_DROP;break;
  case ID_TAILS:if(a->goal!=AUTO_ENEMY)a->airPlan=AUTO_AIR_FLY;break;
  case ID_KNUCKLES:if(!hazard)a->airPlan=AUTO_AIR_GLIDE;break;
  case ID_MIGHTY:if(!hazard)a->airPlan=AUTO_AIR_STOMP;break;
  case ID_RAY:if(!hazard&&a->goal!=AUTO_ENEMY)a->airPlan=AUTO_AIR_RAY;break;
 }
 if(a->airPlan)a->nextAbility=frames+300+autoRandom(a,361);
}
static void autoPaceInput(EntityPlayer*p,AutoRoamer*a,int urgent){
 if(!p->onGround||p->collisionMode!=CMODE_FLOOR||p->state!=Player_State_Ground||urgent||frames<a->burstUntil||frames<a->runUntil)return;
 int speed=abs(p->groundVel),cruise=a->cruise?a->cruise:fixed(3);
 if(speed>=cruise)a->coasting=1;else if(speed<cruise-0x6666)a->coasting=0;
 if(a->coasting&&((p->groundVel>0&&p->right)||(p->groundVel<0&&p->left)))p->left=p->right=false;
}
