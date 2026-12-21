// Paired social actions settle through native input before sharing a start time.
static void autoSocialStop(AutoRoamer*a){int slot=(int)(a-autoActors),other=a->partner;autoCancelBehavior(a);a->until=0;if(other>=0&&other<autoCount&&autoActors[other].partner==slot){autoCancelBehavior(&autoActors[other]);autoActors[other].until=0;}}
static void autoSocialPlanAir(EntityPlayer*p,AutoRoamer*a){
 a->airPlan=AUTO_AIR_NONE;a->airAge=0;if(frames<a->nextAbility)return;
 switch(p->characterID){case ID_SONIC:if(instaShield&&p->shield==SHIELD_NONE)a->airPlan=AUTO_AIR_INSTA;else if(dropDash&&!instaShield&&p->shield==SHIELD_NONE)a->airPlan=AUTO_AIR_DROP;break;case ID_TAILS:a->airPlan=AUTO_AIR_FLY;break;case ID_KNUCKLES:a->airPlan=AUTO_AIR_GLIDE;break;case ID_MIGHTY:a->airPlan=AUTO_AIR_STOMP;break;case ID_RAY:a->airPlan=AUTO_AIR_RAY;break;}
 if(a->airPlan)a->nextAbility=frames+600+autoRandom(a,601);
}
static int autoPlayContact(EntityPlayer*source,EntityPlayer*victim){
 int aux=Desktop_PlayerAuxSlot(source,0);EntityShield*shield=aux>=0?RSDK_GET_ENTITY(aux,Shield):NULL;int insta=shield&&shield->classID==Shield->classID&&shield->state==Shield_State_Insta;
 int ability=insta||source->state==Player_State_DropDash||source->state==Player_State_KnuxGlideLeft||source->state==Player_State_KnuxGlideRight||source->state==Player_State_MightyHammerDrop||source->state==Player_State_RayGlide||source->state==Player_State_TailsFlight;
 if(!ability&&autoActors[RSDK.GetEntitySlot(source)].airPlan&&!source->onGround)return 0;if(!ability&&!ballForm(source))return 0;int x=source->position.x;source->position.x=victim->position.x-Desktop_WrapDistance(victim->position.x-x);
 int touch=Player_CheckBadnikTouch(source,victim,Player_GetHitbox(victim));if(insta){Hitbox hit={-32,-32,32,32};touch|=Player_CheckCollisionTouch(victim,source,&hit);}
 int hit=touch&&autoPlayHurt(victim,source);source->position.x=x;if(hit)autoActors[RSDK.GetEntitySlot(source)].playfulHits++;return hit;
}
static void autoSocialTick(void){
 if(frames<autoNextPlayful||autoCount<2)return;autoNextPlayful=frames+120;
 int start=autoRandom(&autoActors[0],autoCount);
 for(int i=0;i<autoCount;i++){int slot=(start+i)%autoCount;EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);AutoRoamer*a=&autoActors[slot];if(a->manual||a->held||a->dead||a->pushWindow||a->liftRole||a->partner>=0||!p->onGround||p->state!=Player_State_Ground||p->blinkTimer||p->invincibleTimer||p->superState!=SUPERSTATE_NONE||autoThreat(p))continue;
  for(int n=0;n<autoCount;n++){EntityPlayer*q=RSDK_GET_ENTITY(n,Player);AutoRoamer*b=&autoActors[n];if(n==slot||b->held||b->dead||b->pushWindow||b->liftRole||b->partner>=0||!q->onGround||q->state!=Player_State_Ground||q->blinkTimer||q->invincibleTimer||q->superState!=SUPERSTATE_NONE||abs(q->position.x-p->position.x)>fixed(200)||!autoSocialGround(p,q)||autoThreat(q))continue;
   int event=AUTO_DO_SPAR;if(b->manual){int pick=autoRandom(a,8);event=pick<4?AUTO_DO_SOCIAL_DUCK:pick<6?AUTO_DO_SOCIAL_HOP:pick==6?AUTO_DO_IDLE:AUTO_DO_SPAR;}autoBeginBehavior(a,event,180);if(!b->manual){autoBeginBehavior(b,event,180);b->partner=slot;b->socialAttacker=slot;}a->partner=n;a->socialAttacker=slot;a->goal=AUTO_REST;a->until=frames+186;a->target=-1;if(!b->manual){b->goal=AUTO_REST;b->until=frames+186;b->target=-1;}a->nextAbility=MIN(a->nextAbility,frames);a->nextSocial=b->nextSocial=frames+900;autoNextPlayful=frames+900+autoRandom(a,601);return;
  }
 }
}
static int autoSocialInput(EntityPlayer*p,AutoRoamer*a){
 int slot=RSDK.GetEntitySlot(p),other=a->partner;if(other<0||other>=autoCount){autoSocialStop(a);return 0;}AutoRoamer*b=&autoActors[other];EntityPlayer*q=RSDK_GET_ENTITY(other,Player);
 if(!autoOwned(q)||(!b->manual&&(b->partner!=slot||b->behavior!=a->behavior))||b->held||b->dead||b->liftRole||q->deathType||q->state==Player_State_Hurt||abs(q->position.y-p->position.y)>fixed(160)||abs(Desktop_WrapDistance(q->position.x-p->position.x))>fixed(240)){autoSocialStop(a);return 0;}
 if(b->manual)a->socialAttacker=slot;
 int dx=Desktop_WrapDistance(q->position.x-p->position.x),age=frames-a->behaviorStart;
 if(!a->socialReady){
  if(!p->onGround||!q->onGround||(frames%12==slot%12&&!autoSocialGround(p,q))){autoSocialStop(a);return 0;}
  if(abs(dx)>fixed(72)){int speed=p->groundVel;p->left=dx<0;p->right=dx>0;if(abs(speed)>fixed(2)){p->left=speed>0;p->right=speed<0;}return 1;}
  if(abs(p->groundVel)>0x1800){p->left=p->groundVel>0;p->right=p->groundVel<0;return 1;}
  if((dx<0)!=(!!(p->direction&FLIP_X))){p->left=dx<0;p->right=dx>0;return 1;}
  if(!b->manual&&(abs(q->groundVel)>0x1800||((dx>0)!=(!!(q->direction&FLIP_X)))))return 1;
  int duration=a->behavior==AUTO_DO_IDLE?420:a->behavior==AUTO_DO_SOCIAL_DUCK?150:240;a->socialReady=1;a->behaviorStart=frames;a->behaviorUntil=frames+duration;a->until=frames+duration+6;if(!b->manual){b->socialReady=1;b->behaviorStart=frames;b->behaviorUntil=frames+duration;b->until=frames+duration+6;}age=0;if(a->behavior==AUTO_DO_SPAR&&a->socialAttacker<0){a->socialAttacker=MIN(slot,other);if(!b->manual)b->socialAttacker=a->socialAttacker;}
 }
 if(a->behavior==AUTO_DO_SOCIAL_DUCK){p->down=age%42<20;return 1;}
 if(a->behavior==AUTO_DO_IDLE)return 1;
 if(a->behavior==AUTO_DO_SOCIAL_HOP||a->behavior==AUTO_DO_SPAR){
  int spar=a->behavior==AUTO_DO_SPAR;
  if(spar&&a->socialAttacker!=slot){
   if(p->onGround&&b->socialHops>a->socialHops&&a->socialHops<2){p->jumpPress=true;a->socialHops++;a->socialHopAt=frames;}p->jumpHold=a->socialHops&&frames-a->socialHopAt<18;return 1;
  }
  if(spar&&p->onGround&&!a->socialHops&&abs(dx)>fixed(48)){p->left=dx<0;p->right=dx>0;if(abs(p->groundVel)>fixed(2)){p->left=p->groundVel>0;p->right=p->groundVel<0;}return 1;}
  if(p->onGround&&a->socialHops<2&&age>=24+a->socialHops*90){p->jumpPress=p->jumpHold=true;a->socialHops++;a->socialHopAt=frames;if(spar)autoSocialPlanAir(p,a);}
  p->jumpHold=a->socialHops&&frames-a->socialHopAt<18;
  if(spar){
   if(!p->onGround){p->left=dx<-fixed(8);p->right=dx>fixed(8);}a->x=q->position.x>>16;a->y=(q->position.y>>16)+(p->characterID==ID_TAILS?24:0);if(!p->onGround)autoAirInput(p,a);
   if(autoPlayContact(p,q)||(b->manual&&autoPlayContact(q,p))){autoSocialStop(a);return 1;}
  }
  return 1;
 }
 return 1;
}
