typedef struct{HWND window;int face,offset,age,cooldown,friction,deceleration,appliedFriction,appliedDeceleration,soundAfter,soundCount,rollFriction,rollDeceleration,appliedRollFriction,appliedRollDeceleration;}DummyPlayerPhysics;
static DummyPlayerPhysics dummyPlayerPhysics[DESKTOP_ACTOR_COUNT];
static int dummyPlayerIndex(EntityPlayer*p){int id=RSDK.GetEntitySlot(p);return id>=0&&id<DESKTOP_ACTOR_COUNT?id:-1;}
static Surface desktopPropertySurfaces[DESKTOP_DISPLAY_LIMIT];
static Surface*dummyDesktopSurface(int n){if(n<0||n>=desktopDisplayCount)return NULL;DesktopDisplay*d=&desktopDisplays[n];if(!d->floor||!d->property||!displayActive(d))return NULL;Surface*s=&desktopPropertySurfaces[n];memset(s,0,sizeof(*s));s->h=(HWND)(INT_PTR)(-1000-n);s->l=wx(d->rect.left);s->rgt=wx(d->rect.right);s->t=wy(d->rect.bottom);s->b=s->t+32;s->physics=d->property;return s;}
static Surface*dummyPhysicsSurface(HWND h){if((INT_PTR)h<=-1000&&(INT_PTR)h>-1000-DESKTOP_DISPLAY_LIMIT)return dummyDesktopSurface(-1000-(INT_PTR)h);for(int n=0;n<surfaceCount;n++)if(surfaces[n].h==h)return &surfaces[n];return NULL;}
static void dummyStickyState(void);
static void dummyPhysicsRestore(EntityPlayer*p){int id=dummyPlayerIndex(p);if(id<0)return;DummyPlayerPhysics*d=&dummyPlayerPhysics[id];if(d->appliedFriction){if(p->skidSpeed==d->appliedFriction)p->skidSpeed=d->friction;if(p->deceleration==d->appliedDeceleration)p->deceleration=d->deceleration;if(p->rollingFriction==d->appliedRollFriction)p->rollingFriction=d->rollFriction;if(p->rollingDeceleration==d->appliedRollDeceleration)p->rollingDeceleration=d->rollDeceleration;d->appliedFriction=0;if(p->onGround&&p->state==Player_State_Ground&&(p->left!=p->right)){p->direction=p->left?FLIP_X:FLIP_NONE;p->skidding=0;}}}
static void dummyPhysicsBefore(EntityPlayer*p){int id=dummyPlayerIndex(p);if(id<0)return;DummyPlayerPhysics*d=&dummyPlayerPhysics[id];dummyPhysicsRestore(p);if(d->cooldown)d->cooldown--;if(p->state!=dummyStickyState)d->window=NULL;if(!ready||p->deathType||lifecycleMode||!p->onGround)return;Hitbox*h=Player_GetHitbox(p);if(!h)return;int x=p->position.x>>16,foot=(p->position.y>>16)+h->bottom;for(int n=0;n<surfaceCount+desktopDisplayCount;n++){Surface*s=n<surfaceCount?&surfaces[n]:dummyDesktopSurface(n-surfaceCount);if(!s)continue;if(surfaceFaceSolid(s,0)&&dummyFaceProperty(s->physics,0)==3&&x>=s->l&&x<s->rgt&&abs(foot-s->t)<5){d->rollFriction=p->rollingFriction;d->rollDeceleration=p->rollingDeceleration;d->appliedRollFriction=MAX(1,p->rollingFriction/8);d->appliedRollDeceleration=MAX(1,p->rollingDeceleration/4);p->rollingFriction=d->appliedRollFriction;p->rollingDeceleration=d->appliedRollDeceleration;d->friction=p->skidSpeed;d->deceleration=p->deceleration;d->appliedFriction=MAX(1,p->skidSpeed/8);d->appliedDeceleration=MAX(1,p->deceleration/4);p->skidSpeed=d->appliedFriction;p->deceleration=d->appliedDeceleration;break;}}}

int Desktop_PlayerSlippery(EntityPlayer*p){int id=dummyPlayerIndex(p);return id>=0&&dummyPlayerPhysics[id].appliedFriction&&p->onGround;}
// Resolve only existing nearby floors. Disabled desktop floors remain pits.
static int dummyStickyFloor(EntityPlayer*p,Hitbox*h){
 int x=p->position.x>>16,foot=(p->position.y>>16)+h->bottom,floor=-1,at,angle;
 if(wrapScreen&&worldW>0)x=(x%worldW+worldW)%worldW;
 floor=displayDesktopFloorAt(x,foot-32,foot+32,NULL,NULL);
 if(editorFloor&&editorFloor(x,foot-32,foot+32,p->collisionPlane,&at,&angle)&&(floor<0||at<floor))floor=at;
 for(int n=0;n<surfaceCount;n++){Surface*s=&surfaces[n];if(surfaceFaceSolid(s,0)&&x>=s->l&&x<s->rgt&&s->t>=foot-32&&s->t<=foot+32&&(floor<0||s->t<floor))floor=s->t;}
 return floor;
}
static void dummyStickyState(void){
 EntityPlayer*p=(EntityPlayer*)SceneInfo->entity;int id=dummyPlayerIndex(p);
 if(id<0){p->state=Player_State_Air;return;}
 DummyPlayerPhysics*d=&dummyPlayerPhysics[id];Surface*s=dummyPhysicsSurface(d->window);
 if(!s||!surfaceFaceSolid(s,d->face)||dummyFaceProperty(s->physics,d->face)!=5||p->deathType||Desktop_PlayerInHand(p)){d->window=NULL;p->state=Player_State_Air;p->onGround=false;return;}
 Hitbox*h=Player_GetHitbox(p);if(!h)return;int angle[]={0,128,192,64};d->age++;
 if(d->face>=2)p->direction=d->face==2?FLIP_X:FLIP_NONE;
 if(p->jumpPress){
  int floor=d->face>=2?dummyStickyFloor(p,h):-1;
  p->angle=angle[d->face];p->groundVel=0;
  // Side attachments are wall jumps, so Mania must not apply its floor offset.
  if(d->face>=2)p->collisionMode=d->face==2?CMODE_LWALL:CMODE_RWALL;
  Player_Action_Jump(p);p->velocity.x=(long long)p->velocity.x*320/256;p->velocity.y=(long long)p->velocity.y*320/256;
  h=Player_GetHitbox(p);if(floor>=0&&h&&p->position.y+fixed(h->bottom)>fixed(floor))p->position.y=fixed(floor-h->bottom);
  p->collisionFlagV=p->collisionFlagH=0;d->window=NULL;d->cooldown=16;return;
 }
 if(d->face<2){p->position.x=fixed(CLAMP(s->l+d->offset,s->l-h->left,s->rgt-h->right));p->position.y=fixed(d->face?s->b-h->top:s->t-h->bottom);}
 else{p->position.y=fixed(CLAMP(s->t+d->offset,s->t-h->top,s->b-h->bottom));p->position.x=fixed(d->face==2?s->l-h->right:s->rgt-h->left);}
 p->velocity=(Vector2){0,0};p->groundVel=0;p->onGround=false;
}
static int dummyStickyJump(EntityPlayer*p){int id=dummyPlayerIndex(p);return id>=0&&p->state==dummyStickyState&&dummyPlayerPhysics[id].age>=60;}
static int dummyPhysicsContact(EntityPlayer*p,Surface*s,int face,int incoming){int id=dummyPlayerIndex(p),kind=s?dummyFaceProperty(s->physics,face):0;if(id<0||!kind||!surfaceFaceSolid(s,face)||p->deathType||lifecycleMode||Desktop_PlayerInHand(p))return 0;DummyPlayerPhysics*d=&dummyPlayerPhysics[id];if(d->cooldown)return 0;
 if(kind==3)return 0;
 if(kind==4){Entity source={0};source.position=(Vector2){fixed((s->l+s->rgt)/2),fixed((s->t+s->b)/2)};Player_Hurt(p,&source);return 1;}
 if(p->state==Player_State_FlyCarried){EntityPlayer*carrier=Desktop_FlightCarrier(p);if(carrier&&carrier!=p&&carrier->classID==Player->classID)carrier->flyCarryTimer=30;p->flyCarryTimer=30;}
 standingWindow=NULL;supportY=-1;climbing=climbEdge=0;p->onGround=false;p->angle=p->rotation=p->collisionMode=0;p->pushing=0;
 if(kind==5){d->window=s->h;d->face=face;d->offset=face<2?(p->position.x>>16)-s->l:(p->position.y>>16)-s->t;d->age=0;p->velocity=(Vector2){0,0};p->groundVel=0;p->nextAirState=p->nextGroundState=StateMachine_None;p->state=dummyStickyState;if(face>=2)p->direction=face==2?FLIP_X:FLIP_NONE;RSDK.SetSpriteAnimation(p->aniFrames,face<2?10:36,&p->animator,true,0);if(StickyPlatform)RSDK.PlaySfx(StickyPlatform->sfxLand,false,255);return 1;}
 if(kind==1||kind==2){
  int along=face<2?(p->position.x>>16)-s->l:(p->position.y>>16)-s->t;if((INT_PTR)s->h>-1000)PostMessageA(s->h,WM_APP+562,face|(kind==2?8:0),(LPARAM)(int)(along*(face<2?scaleX:scaleY)));
  if(face>=2)autoSideBounce(p,s,face);
  if(face<2&&autoOwned(p)&&!autoActors[id].manual){AutoRoamer*a=&autoActors[id];if(a->bounceWindow!=s->h){a->bounceWindow=s->h;a->tabBounces=0;}if(++a->tabBounces>=3){int dir=(p->position.x>>16)<(s->l+s->rgt)/2?-1:1,dest=dir<0?s->l-64:s->rgt+64,floor;if(wrapScreen)dest=(dest%worldW+worldW)%worldW;if(autoGround(dest,autoFoot(p)-48,worldH+2,p->collisionPlane,&floor)){a->goal=AUTO_WANDER;a->target=-1;a->navWindow=NULL;a->navTerrain=0;a->x=dest;a->y=p->position.y>>16;a->until=frames+480;a->navAvoidX=(s->l+s->rgt)/2;a->navAvoidY=s->t;a->navAvoidUntil=frames+1800;a->tabBounces=0;}}}
  int speed=kind==2?fixed(20):MIN(fixed(8),MAX(face<2?fixed(1):fixed(4),abs(incoming)+fixed(1)));p->state=Player_State_Air;p->nextAirState=p->nextGroundState=StateMachine_None;p->applyJumpCap=false;if(face<2)p->velocity.y=face?speed:-speed;else{p->velocity.x=face==2?-speed:speed;p->groundVel=p->velocity.x;}d->cooldown=8;p->collisionFlagV=p->collisionFlagH=0;if(frames>=d->soundAfter){d->soundAfter=frames+24;if(testMode)d->soundCount++;if(ChemicalPool)RSDK.PlaySfx(kind==2?ChemicalPool->sfxChemRed:ChemicalPool->sfxChemYellow,false,255);}return 1;}return 0;}
