static int autoKnuxBypassEdge(EntityPlayer*p){return autoOwned(p)&&!autoManual(p)&&autoActors[RSDK.GetEntitySlot(p)].knuxActive;}
static void autoKnuxArm(AutoRoamer*a,int direction){a->knuxPlan=1;a->knuxActive=0;a->knuxDirection=direction;a->airAge=0;a->airPlan=AUTO_AIR_GLIDE;}
static void autoKnuxFinish(AutoRoamer*a){a->knuxPlan=a->knuxActive=0;a->knuxNext=frames+900+autoRandom(a,901);if(a->goal==AUTO_GLIDE){a->goal=AUTO_WANDER;a->target=-1;a->until=0;a->nextDecision=frames+30;}}
static int autoKnuxDepartureTry(EntityPlayer*p,AutoRoamer*a){
 if(p->characterID!=ID_KNUCKLES||!p->onGround||p->invertGravity||frames<a->knuxNext||a->behavior||a->liftRole||a->pushWindow||(a->goal!=AUTO_WANDER&&a->goal!=AUTO_REST)||autoFoot(p)>worldH-160)return 0;
 a->knuxNext=frames+180;if(autoThreat(p))return 0;int px=p->position.x>>16,foot=autoFoot(p),first=autoRandom(a,2)?1:-1;
 for(int n=0;n<2;n++){int dir=n?-first:first;for(int d=32;d<=256;d+=32){int x=px+dir*d,top;if(x<24||x>worldW-24)break;if(autoGround(x,foot-8,foot+32,p->collisionPlane,&top))continue;int land;if(!autoGround(x,foot+64,worldH+2,p->collisionPlane,&land))break;
   autoCancelBehavior(a);autoKnuxArm(a,dir);a->goal=AUTO_GLIDE;a->target=-1;a->navWindow=NULL;a->navTerrain=0;a->x=x;a->y=land;a->until=frames+2400;a->knuxApproachUntil=frames+360;a->nextRest=frames+2400;return 1;
 }}return 0;
}
static int autoKnuxDepartureInput(EntityPlayer*p,AutoRoamer*a){
 if(a->goal!=AUTO_GLIDE||!p->onGround)return 0;
 if(a->knuxActive||p->characterID!=ID_KNUCKLES||frames>=a->knuxApproachUntil){autoKnuxFinish(a);return 0;}
 p->left=a->knuxDirection<0;p->right=a->knuxDirection>0;int x=(p->position.x>>16)+a->knuxDirection*40,top;
 if(!autoGround(x,autoFoot(p)-8,autoFoot(p)+32,p->collisionPlane,&top)){p->jumpPress=p->jumpHold=true;a->airAge=0;}return 1;
}
static int autoKnuxAirInput(EntityPlayer*p,AutoRoamer*a){
 if(p->characterID!=ID_KNUCKLES){a->knuxPlan=a->knuxActive=0;return 0;}
 if(p->onGround){if(a->knuxActive)autoKnuxFinish(a);return 0;}
 if(p->state==Player_State_KnuxWallClimb||p->state==Player_State_KnuxLedgePullUp){a->knuxActive=0;return 0;}
 if(p->state==Player_State_KnuxGlideLeft||p->state==Player_State_KnuxGlideRight){
  if(!a->knuxActive){if(!a->knuxPlan&&(a->goal==AUTO_ENEMY||(p->position.y>>16)>worldH-140))return 0;a->knuxActive=1;a->knuxPlan=0;a->knuxDirection=p->direction&FLIP_X?-1:1;a->knuxStyle=autoRandom(a,5);a->knuxUntil=frames+(a->knuxStyle==4?90+autoRandom(a,121):2400);a->knuxTurns=0;a->knuxTurnAt=frames+120+autoRandom(a,121);}
  if(a->knuxStyle>=2&&a->knuxStyle<4&&frames>=a->knuxTurnAt&&a->knuxTurns<3){a->knuxDirection=-a->knuxDirection;a->knuxTurns++;a->knuxTurnAt=frames+150+autoRandom(a,181);}
  p->jumpHold=frames<a->knuxUntil;p->left=a->knuxDirection<0;p->right=a->knuxDirection>0;return 1;
 }
 if(a->knuxPlan&&p->state==Player_State_Air&&p->animator.animationID==ANI_JUMP){int age=++a->airAge;p->left=a->knuxDirection<0;p->right=a->knuxDirection>0;p->jumpHold=age<22||age>24;p->jumpPress=age==25&&p->jumpAbilityState==1;return 1;}
 if(p->state==Player_State_KnuxGlideDrop||p->state==Player_State_Hurt)autoKnuxFinish(a);
 return 0;
}
