static void autoPushFinish(EntityPlayer*p,AutoRoamer*a){a->pushWindow=NULL;a->pushNext=frames+600;a->goal=AUTO_WANDER;a->target=-1;a->navWindow=NULL;a->navTerrain=0;a->x=CLAMP((p->position.x>>16)-a->pushDirection*140,24,worldW-24);a->y=p->position.y>>16;a->until=frames+180;a->nextDecision=frames+18;a->nextRest=frames+240;}
static void autoPushBegin(EntityPlayer*p,AutoRoamer*a,Surface*w,int dir){a->pushWindow=w->h;a->pushStarted=frames;a->pushUntil=frames+120;a->pushDirection=dir;a->pushEdge=dir>0?w->l:w->rgt;autoCancelBehavior(a);}
static int autoPushInput(EntityPlayer*p,AutoRoamer*a){
 if(!a->pushWindow)return 0;Surface*w=NULL;for(int n=0;n<surfaceCount;n++)if(surfaces[n].h==a->pushWindow){w=&surfaces[n];break;}
 int edge=w?(a->pushDirection>0?w->l:w->rgt):0,floor,x=(p->position.x>>16)+a->pushDirection*48;if(wrapScreen){x=(x%worldW+worldW)%worldW;}
 if(!w||!p->onGround||p->state==Player_State_Hurt||!dummySurfaceMayPush(p,w)||!autoMayPush(p,a->pushWindow)||frames>=a->pushUntil||frames-a->pushStarted>=60&&abs(edge-a->pushEdge)>=64||abs(edge-(p->position.x>>16))>80||autoThreat(p)||!autoSafeGround(x,autoFoot(p)-24,worldH+2,p->collisionPlane,&floor)){autoPushFinish(p,a);return 1;}
 p->left=a->pushDirection<0;p->right=a->pushDirection>0;return 1;
}
static int autoBounceExit(EntityPlayer*p,AutoRoamer*a){
 if(a->goal!=AUTO_BOUNCE||a->target<RESERVE_ENTITY_COUNT)return 0;Entity*e=RSDK_GET_ENTITY_GEN(a->target);AutoGroundSurface g;if(e->classID!=a->cls||!autoEntitySurface(e,&g))return 0;int px=p->position.x>>16,dir=px-g.l<g.r-px?-1:1,dest=0,floor=-1;
 for(int i=0;i<2;i++,dir=-dir){dest=dir<0?g.l-64:g.r+64;if(wrapScreen)dest=(dest%worldW+worldW)%worldW;if(dest>=20&&dest<=worldW-20&&autoGround(dest,autoFoot(p)-48,worldH+2,p->collisionPlane,&floor))break;}if(floor<0)return 0;
 a->avoid=a->target;a->avoidUntil=frames+1800;a->target=-1;a->goal=AUTO_WANDER;a->x=dest;a->y=p->position.y>>16;a->until=frames+480;a->navWindow=NULL;a->navTerrain=0;a->retries=0;return 1;
}

static void autoRunTry(EntityPlayer*p,AutoRoamer*a){
 if(frames<a->nextRun||!p->onGround||a->behavior||a->liftRole||a->manual||a->goal==AUTO_ENEMY||a->goal==AUTO_BOUNCE||a->goal==AUTO_PLATFORM||a->goal==AUTO_SUPPORT||autoThreat(p))return;
 a->nextRun=frames+600+autoRandom(a,901);int dir=p->direction&FLIP_X?-1:1,px=p->position.x>>16,foot=autoFoot(p),floor;
 for(int n=1;n<=4;n++){int x=px+dir*n*80;if(wrapScreen)x=(x%worldW+worldW)%worldW;if(x<16||x>=worldW-16||!autoSafeGround(x,foot-32,foot+32,p->collisionPlane,&floor))return;}
 for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(!surfaceFaceSolid(w,dir>0?2:3))continue;int edge=dir>0?w->l:w->rgt;if((edge-px)*dir>0&&abs(edge-px)<360&&w->t<foot-16&&w->b>(p->position.y>>16)-16)return;}
 a->goal=AUTO_WANDER;a->target=-1;a->runDirection=dir;a->runUntil=frames+270+autoRandom(a,91);a->until=a->runUntil+60;
}

static void autoSideBounce(EntityPlayer*p,Surface*s,int face){
 if(!autoOwned(p)||autoManual(p)||face<2)return;int id=RSDK.GetEntitySlot(p);AutoRoamer*a=&autoActors[id];int dir=face==2?-1:1,px=p->position.x>>16,dest=px+dir*160;
 if(a->partner>=0)autoSocialStop(a);if(a->liftRole)autoLiftCancel(id);autoCancelBehavior(a);
 a->pushWindow=NULL;a->pushNext=frames+600;a->runUntil=a->burstUntil=0;a->jumpHold=0;a->jumpCooldown=90;
 if(wrapScreen)dest=(dest%worldW+worldW)%worldW;else dest=CLAMP(dest,20,worldW-20);
 a->goal=AUTO_WANDER;a->target=-1;a->navWindow=NULL;a->navTerrain=0;a->x=dest;a->y=p->position.y>>16;
 a->until=frames+300;a->nextDecision=frames+120;a->nextRest=frames+360;a->escapeUntil=frames+120;a->reboundUntil=frames+90;a->escapeDirection=dir;
 a->navAvoidX=(s->l+s->rgt)/2;a->navAvoidY=s->t;a->navAvoidUntil=frames+1800;a->tabBounces=0;
}
