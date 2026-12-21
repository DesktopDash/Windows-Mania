// Runs with the existing paced decisions; no extra world/entity scan.
static void autoActivityWatch(EntityPlayer*p,AutoRoamer*a){
 if(a->manual||a->dead||a->held||p->state==Player_State_Static||a->goal==AUTO_REST||a->behavior||a->liftRole||a->pushWindow||frames<a->escapeUntil||Desktop_SPZScriptOwns(p)||a->knuxActive||p->state==Player_State_RayGlide){a->activityActive=0;return;}
 int distance=abs(Desktop_WrapDistance(fixed(a->x)-p->position.x)>>16)+abs(a->y-(p->position.y>>16));
 if(!a->activityActive||a->activityGoal!=a->goal||a->activityTarget!=a->target||a->activityWindow!=a->navWindow||(a->target<RESERVE_ENTITY_COUNT&&!a->navWindow&&(abs(a->activityX-a->x)>48||abs(a->activityY-a->y)>48))){a->activityActive=1;a->activityGoal=a->goal;a->activityTarget=a->target;a->activityWindow=a->navWindow;a->activityX=a->x;a->activityY=a->y;a->activityStarted=a->activityProgress=frames;a->activityBest=distance;return;}
 if(distance<a->activityBest-16){a->activityBest=distance;a->activityProgress=frames;}
 int budget=a->goal==AUTO_EDGE?worldH+900:720;if(frames-a->activityProgress<240&&frames-a->activityStarted<budget)return;
 int dir=a->x>(p->position.x>>16)?-1:1,x=(p->position.x>>16)+dir*160;a->avoid=a->target;a->avoidUntil=frames+1800;a->navAvoidX=a->x;a->navAvoidY=a->y;a->navAvoidUntil=frames+1800;
 a->recoveryJump=p->state==Player_State_KnuxWallClimb;autoCancelBehavior(a);a->runUntil=0;a->goal=AUTO_WANDER;a->target=-1;a->navWindow=NULL;a->navTerrain=0;a->x=wrapScreen?(x%worldW+worldW)%worldW:CLAMP(x,24,worldW-24);a->y=p->position.y>>16;a->until=frames+300;a->nextRest=frames+360;a->escapeUntil=frames+120;a->jumpCooldown=90;a->jumpHold=0;a->activityActive=0;a->activityFailures++;
}
