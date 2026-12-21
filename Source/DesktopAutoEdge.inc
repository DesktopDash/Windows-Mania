// Occasional local screen-edge exploration. Native jump/glide/climb owns motion.
static void autoEdgeFinish(EntityPlayer*p,AutoRoamer*a){
 int side=a->edgeSide;a->edgeSide=0;a->nextEdge=frames+600+autoRandom(a,901);
 a->goal=AUTO_WANDER;a->target=-1;a->navWindow=NULL;a->navTerrain=0;
 a->x=side>0?MAX(24,worldW-200):MIN(worldW-24,200);a->y=p->position.y>>16;
 a->until=frames+240;a->nextDecision=frames+30;a->nextRest=frames+300;
 a->airPlan=AUTO_AIR_NONE;a->airAge=0;a->jumpHold=0;a->jumpCooldown=60;
}
static int autoEdgeTry(EntityPlayer*p,AutoRoamer*a){
 if((a->goal!=AUTO_WANDER&&a->goal!=AUTO_REST)||!knucklesEdgeClimb||p->characterID!=ID_KNUCKLES||!p->onGround||p->invertGravity||a->behavior||a->liftRole||a->pushWindow||frames<a->nextEdge)return 0;
 a->nextEdge=frames+180;int px=p->position.x>>16,foot=autoFoot(p),side=px<worldW/2?-1:1,distance=side<0?px:worldW-px;
 if(distance>360||autoThreat(p))return 0;
 for(int n=1;n<=4;n++){int x=px+(side<0?12-px:worldW-12-px)*n/4,y;if(!autoGround(x,foot-24,foot+32,p->collisionPlane,&y))return 0;}
 for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(!surfaceFaceSolid(w,side<0?3:2))continue;int edge=side<0?w->rgt:w->l;if((edge-px)*side>=0&&abs(edge-px)<distance&&w->t<foot-16&&w->b>(p->position.y>>16)-16)return 0;}
 autoCancelBehavior(a);a->runUntil=0;a->edgeSide=side;a->edgeUntil=frames+worldH+600;
 a->goal=AUTO_EDGE;a->target=-1;a->navWindow=NULL;a->navTerrain=0;
 a->x=side<0?12:worldW-12;a->y=autoRandom(a,2)?48+autoRandom(a,MAX(1,worldH/5)):MAX(48,(p->position.y>>16)-160-autoRandom(a,121));
 a->airAge=0;a->retries=0;a->until=a->edgeUntil;a->nextRest=frames+900;return 1;
}
static int autoEdgeInput(EntityPlayer*p,AutoRoamer*a){
 if(a->goal!=AUTO_EDGE)return 0;
 if(!knucklesEdgeClimb||p->characterID!=ID_KNUCKLES||frames>=a->edgeUntil||p->state==Player_State_Hurt||(frames%12==0&&autoThreat(p))){
  int attached=p->state==Player_State_KnuxWallClimb;autoEdgeFinish(p,a);p->jumpPress=p->jumpHold=attached;return attached;
 }
 if(p->state==Player_State_KnuxWallClimb){
  if((p->position.y>>16)<=a->y){int dir=-a->edgeSide;p->jumpPress=p->jumpHold=true;autoEdgeFinish(p,a);autoKnuxArm(a,dir);}else p->up=true;
  return 1;
 }
 p->left=a->edgeSide<0;p->right=a->edgeSide>0;
 if(p->onGround){a->airAge=0;if(abs((p->position.x>>16)-a->x)<104){if(a->retries>=2){autoEdgeFinish(p,a);return 0;}a->retries++;p->jumpPress=p->jumpHold=true;}return 1;}
 if(p->state==Player_State_Air&&p->animator.animationID==ANI_JUMP){int age=++a->airAge;p->jumpHold=age<22||age>24;p->jumpPress=age==25&&p->jumpAbilityState==1;}
 else p->jumpHold=true;
 return 1;
}
