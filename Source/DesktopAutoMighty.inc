static void autoMightySpikeFinish(EntityPlayer*p,AutoRoamer*a,int dir){
 a->spikeNext=frames+1800+autoRandom(a,1801);a->avoid=a->target;a->avoidUntil=frames+1800;a->target=-1;a->goal=AUTO_WANDER;a->navWindow=NULL;a->navTerrain=0;
 int x=(p->position.x>>16)+dir*140;a->x=wrapScreen?(x%worldW+worldW)%worldW:CLAMP(x,24,worldW-24);a->y=p->position.y>>16;a->until=frames+300;a->nextDecision=frames+120;a->escapeUntil=frames+120;a->escapeDirection=dir;a->jumpCooldown=90;a->airPlan=AUTO_AIR_NONE;a->jumpHold=0;
}
static int autoMightySpikeTry(EntityPlayer*p,AutoRoamer*a){
 if(p->characterID!=ID_MIGHTY||!p->onGround||p->state!=Player_State_Ground||p->underwater||p->invertGravity||a->behavior||a->liftRole||a->pushWindow||frames<a->spikeNext||(a->goal!=AUTO_WANDER&&a->goal!=AUTO_REST))return 0;
 a->spikeNext=frames+180;int px=p->position.x>>16,foot=autoFoot(p);
 for(int n=0;n<512;n++){AutoObject*c=&autoObjects[n];if(c->kind!=AUTO_HAZARD||!Spikes||c->cls!=Spikes->classID)continue;EntitySpikes*s=RSDK_GET_ENTITY(c->slot,Spikes);if(s->classID!=c->cls||s->type!=C_TOP||s->stateMove!=SPIKES_MOVE_STATIC||s->count>6||s->planeFilter>0&&p->collisionPlane!=((s->planeFilter-1)&1)||abs((s->position.y>>16)+s->hitbox.bottom-foot)>24)continue;
  int dx=Desktop_WrapDistance(s->position.x-p->position.x)>>16,dir=dx<0?-1:1,floor;if(abs(dx)<40||abs(dx)>110||!autoGround(px,foot-8,foot+16,p->collisionPlane,&floor)||!autoGround((s->position.x>>16)+dir*(s->hitbox.right+64),foot-16,foot+32,p->collisionPlane,&floor))continue;
  autoCancelBehavior(a);a->goal=AUTO_SPIKE;a->target=c->slot;a->cls=c->cls;a->x=s->position.x>>16;a->y=s->position.y>>16;a->spikeNext=frames+1800+autoRandom(a,1801);a->spikeDirection=dir;a->spikeJumped=0;a->spikeUntil=a->until=frames+240;a->runUntil=0;return 1;
 }return 0;
}
static int autoMightySpikeInput(EntityPlayer*p,AutoRoamer*a){
 if(a->goal!=AUTO_SPIKE)return 0;Entity*e=a->target>=RESERVE_ENTITY_COUNT?RSDK_GET_ENTITY_GEN(a->target):NULL;
 if(!e||e->classID!=a->cls||p->characterID!=ID_MIGHTY||p->state==Player_State_Hurt||frames>=a->spikeUntil){autoMightySpikeFinish(p,a,-a->spikeDirection);return 0;}
 if(a->spikeJumped&&p->animator.animationID==ANI_UNSPIN&&p->velocity.y<0){autoMightySpikeFinish(p,a,p->velocity.x<0?-1:1);return 0;}
 int dx=Desktop_WrapDistance(e->position.x-p->position.x)>>16,v=p->velocity.x;
 if(p->onGround){if(a->spikeJumped){autoMightySpikeFinish(p,a,-a->spikeDirection);return 0;}p->left=dx<0;p->right=dx>0;if(abs(p->groundVel)>fixed(1)){p->left=p->groundVel>0;p->right=p->groundVel<0;}if(abs(dx)<=64&&abs(p->groundVel)<=fixed(1)){p->jumpPress=p->jumpHold=true;a->spikeJumped=frames+1;}return 1;}
 int stop=(int)(((int64_t)v*v/(2*MAX(0x800,p->airAcceleration)))>>16)+3;
 p->left=dx<-5;p->right=dx>5;if(abs(dx)<=stop&&(dx>0&&v>0||dx<0&&v<0)){p->left=v>0;p->right=v<0;}if(abs(v)>fixed(1)&&((v>0&&p->right)||(v<0&&p->left)))p->left=p->right=false;
 p->jumpHold=frames-a->spikeJumped<22;return 1;
}
