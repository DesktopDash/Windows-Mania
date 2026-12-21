// Optional Stage 2 paired intentions. Native Player flight/carry owns all motion.
static int autoLiftValid(int slot){return slot>=0&&slot<autoCount&&autoOwned(RSDK_GET_ENTITY(slot,Player))&&!autoActors[slot].dead&&!autoActors[slot].held&&frames>=autoActors[slot].resumeUntil&&!RSDK_GET_ENTITY(slot,Player)->deathType;}
static int autoLiftPair(EntityPlayer*p){int s=RSDK.GetEntitySlot(p);if(!autoOwned(p))return -1;AutoRoamer*a=&autoActors[s];int n=a->liftPartner;if(!a->liftRole||!autoLiftValid(s)||!autoLiftValid(n)||autoActors[n].liftPartner!=s||autoActors[n].liftRole==a->liftRole)return -1;return n;}
EntityPlayer*Desktop_FlightPassenger(EntityPlayer*p){if(!autoOwned(p))return RSDK_GET_ENTITY(SLOT_PLAYER1,Player);int n=autoLiftPair(p);return n>=0&&autoActors[RSDK.GetEntitySlot(p)].liftRole==1?RSDK_GET_ENTITY(n,Player):p;}
EntityPlayer*Desktop_FlightCarrier(EntityPlayer*p){if(!autoOwned(p))return RSDK_GET_ENTITY(SLOT_PLAYER2,Player);int n=autoLiftPair(p);return n>=0&&autoActors[RSDK.GetEntitySlot(p)].liftRole==2?RSDK_GET_ENTITY(n,Player):p;}
static void autoLiftCancel(int slot){
 AutoRoamer*a=&autoActors[slot];int other=a->liftPartner;
 int carrier=a->liftRole==1?slot:other,rider=a->liftRole==2?slot:other;AutoRoamer*c=carrier>=0&&carrier<autoCount?&autoActors[carrier]:NULL;EntityPlayer*q=rider>=0&&rider<autoCount?RSDK_GET_ENTITY(rider,Player):NULL;
 int delivered=c&&q&&c->liftHasGoal&&c->liftRiding&&(c->liftRelease||q->onGround&&abs(autoFoot(q)-c->liftGoalY)<4),goalX=c?c->liftGoalX:0,goalY=c?c->liftGoalY:0;HWND goalWindow=c?c->liftWindow:NULL;
 for(int i=0;i<2;i++){int s=i?other:slot;if(s<0||s>=autoCount)continue;AutoRoamer*b=&autoActors[s];if(i&&b->liftPartner!=slot)continue;RSDK_GET_ENTITY(s,Player)->flyCarryTimer=30;b->liftRole=0;b->liftPartner=-1;b->liftRiding=0;b->until=0;b->nextDecision=frames+18;b->nextAbility=MAX(b->nextAbility,frames+180);b->nextRest=MAX(b->nextRest,frames+240);b->liftNext=frames+1200+autoRandom(b,901);}
 if(delivered&&autoLiftValid(rider)){AutoRoamer*b=&autoActors[rider];b->goal=AUTO_PLATFORM;b->target=-1;b->navWindow=goalWindow;b->x=goalX;b->y=goalY;b->until=frames+240;b->nextDecision=frames+12;}
}
static int autoLiftGoal(EntityPlayer*p,EntityPlayer*q,AutoRoamer*a){
 int x=q->position.x>>16,foot=autoFoot(q),best=INT_MAX;a->liftHasGoal=0;a->liftWindow=NULL;a->liftRelease=0;a->liftApproachX=x;
 for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];int rise=foot-w->t;if(!surfaceFaceSolid(w,0)||w->taskbar||w->rgt-w->l<80||rise<48||rise>280||x>w->l-28&&x<w->rgt+28)continue;int at=CLAMP(x,w->l+32,w->rgt-32),distance=abs(at-x),floor;if(distance>220||!autoGround(x,foot-24,worldH+2,q->collisionPlane,&floor))continue;int score=distance+rise;if(score<best){best=score;a->liftGoalX=at;a->liftGoalY=w->t;a->liftWindow=w->h;a->liftHasGoal=1;}}
 // Terrain destinations use authored collision, rather than appearance or color.
 for(int dir=-1;dir<=1;dir+=2)for(int distance=64;distance<=192;distance+=64){int at=x+dir*distance,top,left,right,under;if(at<32||at>worldW-32||!autoGround(at,foot-280,foot-48,q->collisionPlane,&top)||!autoGround(at-24,top-2,top+2,q->collisionPlane,&left)||!autoGround(at+24,top-2,top+2,q->collisionPlane,&right)||autoGround(x,top-8,top+8,q->collisionPlane,&under))continue;int score=distance+foot-top;if(score<best){best=score;a->liftGoalX=at;a->liftGoalY=top;a->liftWindow=NULL;a->liftHasGoal=1;}}
 return a->liftHasGoal;
}
static void autoLiftRefreshGoal(EntityPlayer*p,EntityPlayer*q,AutoRoamer*a){
 if(!a->liftHasGoal)return;
 int valid=0;if(a->liftWindow){for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(surfaceFaceSolid(w,0)&&w->h==a->liftWindow&&w->rgt-w->l>=80){a->liftGoalX=CLAMP(a->liftGoalX,w->l+32,w->rgt-32);a->liftGoalY=w->t;valid=1;break;}}}else{int y;valid=autoGround(a->liftGoalX,a->liftGoalY-3,a->liftGoalY+3,q->collisionPlane,&y);}
 if(!valid){a->liftHasGoal=0;a->liftWindow=NULL;}
}
static void autoLiftBegin(int carrier,int rider){
 AutoRoamer*a=&autoActors[carrier],*b=&autoActors[rider];EntityPlayer*p=RSDK_GET_ENTITY(carrier,Player);
 autoCancelBehavior(a);autoCancelBehavior(b);a->liftPartner=rider;b->liftPartner=carrier;a->liftRole=1;b->liftRole=2;a->liftStarted=b->liftStarted=frames;a->liftUntil=b->liftUntil=frames+420;a->liftJumped=b->liftJumped=0;a->liftRiding=b->liftRiding=0;
 a->liftDirection=(p->direction&FLIP_X)?-1:1;a->x=p->position.x>>16;a->y=p->position.y>>16;a->goal=b->goal=AUTO_REST;a->until=b->until=frames+420;a->nextSocial=b->nextSocial=frames+1800;autoLiftGoal(p,RSDK_GET_ENTITY(rider,Player),a);if(a->liftHasGoal){a->liftUntil=b->liftUntil=frames+540;a->until=b->until=frames+540;}
}
static void autoLiftTick(void){
 for(int s=0;s<autoCount;s++)if(autoActors[s].liftRole){AutoRoamer*a=&autoActors[s];EntityPlayer*p=RSDK_GET_ENTITY(s,Player);int n=autoLiftPair(p);if(n<0||frames>=a->liftUntil||frames%12==0&&autoThreat(p)){autoLiftCancel(s);continue;}EntityPlayer*q=RSDK_GET_ENTITY(n,Player);if(abs(Desktop_WrapDistance(q->position.x-p->position.x))>fixed(200)||abs(q->position.y-p->position.y)>fixed(200)){autoLiftCancel(s);continue;}
  if(a->liftRole==2&&a->liftJumped&&p->onGround&&frames>a->liftJumped+30){autoLiftCancel(s);continue;}
  if(a->liftRole==1){if(a->liftHasGoal&&frames%12==0)autoLiftRefreshGoal(p,q,a);if(q->state==Player_State_FlyCarried){if(!a->liftRiding)a->liftRiding=autoActors[n].liftRiding=frames;}else if(a->liftRiding||a->liftJumped&&p->onGround&&frames>a->liftJumped+35)autoLiftCancel(s);}
 }
 // At most five actors; only offer checks once a second, after a long cooldown.
 if(frames%60)return;
 for(int s=0;s<autoCount;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);AutoRoamer*a=&autoActors[s];if(!autoLiftValid(s)||(a->manual&&p->state!=Player_State_TailsFlight)||a->liftRole||a->pushWindow||a->partner>=0||frames<a->liftNext||p->characterID!=ID_TAILS||p->isChibi||p->underwater||p->invertGravity||p->state!=Player_State_Ground&&p->state!=Player_State_TailsFlight||p->state==Player_State_TailsFlight&&p->timer>180)continue;
  a->liftNext=frames+180+autoRandom(a,301);if(autoRandom(a,3)||autoThreat(p))continue;
  for(int n=0;n<autoCount;n++){EntityPlayer*q=RSDK_GET_ENTITY(n,Player);AutoRoamer*b=&autoActors[n];if(n==s||!autoLiftValid(n)||b->liftRole||b->pushWindow||b->partner>=0||frames<b->liftNext||!q->onGround||q->state!=Player_State_Ground||q->isChibi||q->underwater||q->invertGravity||abs(Desktop_WrapDistance(q->position.x-p->position.x))>fixed(96)||abs(q->position.y-p->position.y)>fixed(p->onGround?24:100)||autoThreat(q))continue;autoLiftBegin(s,n);return;}
 }
}
static void autoLiftAim(EntityPlayer*p,int x,int tolerance){int dx=Desktop_WrapDistance(fixed(x)-p->position.x)>>16;p->left=dx<-tolerance;p->right=dx>tolerance;int slot=RSDK.GetEntitySlot(p),v=abs(p->velocity.x),brake=abs(dx)<=tolerance;
 if(!p->onGround&&autoActors[slot].liftRole==1&&autoActors[slot].liftHasGoal>=2){int stop=(int)(((int64_t)v*v/(2*MAX(0x800,p->airAcceleration)))>>16)+2;if((dx>0&&p->velocity.x>0||dx<0&&p->velocity.x<0)&&abs(dx)<=stop+tolerance)brake=1;}
 if(brake&&v>0x8000){p->left=p->velocity.x>0;p->right=p->velocity.x<0;}}

static int autoLiftInput(EntityPlayer*p,AutoRoamer*a){
 if(!a->liftRole)return 0;int n=autoLiftPair(p);if(n<0){autoLiftCancel(RSDK.GetEntitySlot(p));return 0;}EntityPlayer*q=RSDK_GET_ENTITY(n,Player);
 if(a->liftRole==1){
  if(p->state==Player_State_TailsFlight){
   int carried=q->state==Player_State_FlyCarried,aim=carried?CLAMP(a->x+a->liftDirection*100,48,worldW-48):(q->position.x>>16),desired=a->y-(carried?110:48),flap=!a->liftRiding||frames-a->liftRiding<135;
   if(carried&&a->liftHasGoal){Hitbox*h=Player_GetHitbox(q);int bottom=h?h->bottom:20;desired=a->liftGoalY-bottom-28-28;int cleared=autoFoot(q)<=a->liftGoalY-16;if(cleared)a->liftHasGoal=2;aim=a->liftHasGoal>=2?a->liftGoalX:a->liftApproachX;flap=1;
    if(cleared&&abs((q->position.x>>16)-a->liftGoalX)<18&&abs(p->velocity.x)<fixed(2))a->liftRelease=1;
    if(p->timer>=430){int floor;if(autoGround(q->position.x>>16,autoFoot(q),worldH+2,q->collisionPlane,&floor))a->liftRelease=1;}
   }
   autoLiftAim(p,aim,8);p->jumpHold=true;p->jumpPress=p->timer<440&&frames%6==0&&(p->position.y>>16)>MAX(32,desired)&&flap&&!a->liftRelease;return 1;
  }
  if(p->onGround){if(abs(p->groundVel)>0x8000){p->left=p->groundVel>0;p->right=p->groundVel<0;return 1;}if(!a->liftJumped){p->jumpPress=p->jumpHold=true;a->liftJumped=frames+1;}return 1;}
  if(p->state==Player_State_Air&&p->animator.animationID==ANI_JUMP){int age=frames-a->liftJumped+1;p->jumpHold=age<18||age>25;p->jumpPress=age>=25&&p->jumpAbilityState==1;return 1;}
  autoLiftCancel(RSDK.GetEntitySlot(p));return 0;
 }
 if(p->state==Player_State_FlyCarried){if(autoActors[n].liftRelease||a->liftRiding&&!autoActors[n].liftHasGoal&&frames-a->liftRiding>=150){p->down=p->jumpPress=p->jumpHold=true;}return 1;}
 autoLiftAim(p,q->position.x>>16,6);
 if(p->onGround){int rise=(p->position.y-q->position.y)>>16;if(!a->liftJumped&&q->state==Player_State_TailsFlight&&!q->flyCarryTimer&&rise>=24&&rise<=110&&abs(Desktop_WrapDistance(q->position.x-p->position.x))<fixed(14)){p->jumpPress=p->jumpHold=true;a->liftJumped=frames+1;}return 1;}
 p->jumpHold=a->liftJumped&&frames-a->liftJumped<20;
 if(a->liftJumped&&p->state!=Player_State_Air&&p->state!=Player_State_Roll){autoLiftCancel(RSDK.GetEntitySlot(p));return 0;}return 1;
}

static void autoManualActivity(EntityPlayer*p,AutoRoamer*a,int active){
 if(active){a->manual=1;a->manualIdle=0;return;}
 if(!a->manual||menuOpen||autoPaused||editorMode||DebugMode->debugActive||a->dead||a->held||dragging&&p==grabbedPlayer())return;
 if(++a->manualIdle>=600){a->manual=0;a->manualIdle=0;a->resumeUntil=frames+18;a->nextDecision=frames+18;a->until=0;autoCancelBehavior(a);}
}
