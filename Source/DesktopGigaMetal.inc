// Standalone Plus finale. The existing pre-Plus chase remains independent.
static int gigaRecover[DESKTOP_ACTOR_COUNT];static int gigaMetalSlot,gigaFlash,gigaSlow,gigaWallReady[DESKTOP_ACTOR_COUNT],gigaWallPrevious[DESKTOP_ACTOR_COUNT],gigaArenaWidth,gigaTransformStartY;static long long gigaWall,gigaVirtual[DESKTOP_ACTOR_COUNT];
static int gigaEntity(Entity*e){return chaosSame(e)&&boss.kind==17&&e&&e->classID&&((GigaMetal&&e->classID==GigaMetal->classID)||(PhantomRuby&&e->classID==PhantomRuby->classID)||(MSBomb&&e->classID==MSBomb->classID)||(MetalSonic&&e->classID==MetalSonic->classID));}
static void gigaClear(void){Zone->autoScrollSpeed=0;gigaFlash=gigaSlow=0;memset(gigaRecover,0,sizeof(gigaRecover));memset(gigaWallReady,0,sizeof(gigaWallReady));if(GigaMetal){GigaMetal->invincibleTimer=0;GigaMetal->explodeTimer=0;}}
static void gigaShift(int dx,int dy){gigaTransformStartY+=dy;
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(!gigaEntity(e))continue;e->position.x+=dx;e->position.y+=dy;
  if(e->classID==GigaMetal->classID&&((EntityGigaMetal*)e)->aniID==GIGAMETAL_BODY){EntityGigaMetal*h=(EntityGigaMetal*)e;h->targetPos.x+=dx;h->targetPos.y+=dy;}
  if(e->classID==PhantomRuby->classID){EntityPhantomRuby*r=(EntityPhantomRuby*)e;r->startPos.x+=dx;r->startPos.y+=dy;}
 }
}
static void gigaReveal(void){
 EntityGigaMetal*h=RSDK_GET_ENTITY(boss.root,GigaMetal);EntityMetalSonic*m=RSDK_GET_ENTITY(gigaMetalSlot,MetalSonic);
 m->active=ACTIVE_NEVER;m->visible=false;boss.phase=1;gigaFlash=64;
 h->visible=true;h->state=GigaMetal_StateBody_Transformed;h->timer=0;
 for(int s=boss.base;s<boss.base+7;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);e->active=ACTIVE_NORMAL;e->visible=true;}
 h->frontArm->state=h->backArm->state=GigaMetal_StateArm_Idle_Front;
 EntityPhantomRuby*r=h->ruby;r->position=r->startPos=(Vector2){h->position.x+fixed(32),h->position.y+fixed(16)};r->state=PhantomRuby_State_FinishedFlash;
 RSDK.PlaySfx(MetalSonic->sfxTransform2,false,255);
}
static void spawnGigaBoss(void){
 const char*names[]={"MetalSonic","GigaMetal","MSBomb","PhantomRuby","FXWaveRing"};for(int n=0;n<5;n++)if(!bossLoad(names[n],"SSZ2")){removeBosses();return;}
 int base=bossBlock(8);if(base<0){removeBosses();return;}boss.base=base;boss.root=bossSlot=base+1;boss.phase=0;gigaMetalSlot=base+7;gigaFlash=0;
 int types[]={GIGAMETAL_ARMBACK,GIGAMETAL_BODY,GIGAMETAL_HEAD,-1,GIGAMETAL_COVER,GIGAMETAL_ARMFRONT,GIGAMETAL_SHOULDER};
 int x=(player()->position.x>>16)-176,y=bossFloor(player()->position.x>>16)-48;gigaArenaWidth=MAX(240,(wx(mainMonitor.right)-wx(mainMonitor.left))*3/2);gigaWall=(long long)fixed(x+4);gigaSlow=0;memset(gigaWallReady,0,sizeof(gigaWallReady));
 for(int n=0;n<7;n++){int id=n==3?PhantomRuby->classID:GigaMetal->classID;RSDK.ResetEntitySlot(base+n,id,n==3?NULL:INT_TO_VOID(types[n]));Entity*e=RSDK_GET_ENTITY_GEN(base+n);e->position=(Vector2){fixed(x),fixed(y)};e->active=ACTIVE_NORMAL;e->visible=false;e->isPermanent=true;}
 RSDK.ResetEntitySlot(gigaMetalSlot,MetalSonic->classID,NULL);EntityMetalSonic*m=RSDK_GET_ENTITY(gigaMetalSlot,MetalSonic);gigaTransformStartY=fixed(bossFloor(player()->position.x>>16)+24);m->position=(Vector2){fixed(x+32),gigaTransformStartY};m->state=MetalSonic_State_Transform;m->active=ACTIVE_NORMAL;m->visible=true;m->isPermanent=true;m->timer=0;m->tileCollisions=TILECOLLISION_NONE;
 RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_IDLE,&m->metalSonicAnimator,true,0);
 EntityGigaMetal*h=RSDK_GET_ENTITY(boss.root,GigaMetal);h->state=StateMachine_None;h->metalSonic=m;h->health=8;
 EntityPhantomRuby*r=h->ruby;r->position=r->startPos=m->position;r->state=StateMachine_None;r->visible=true;
 GigaMetal->invincibleTimer=GigaMetal->explodeTimer=0;RSDK.PlaySfx(MetalSonic->sfxMSTransform,false,255);bossTheme(2);logLine("GIGA standalone transformation started");
}
static int gigaMetalUpdate(EntityMetalSonic*m){
 if(RSDK.GetEntitySlot(m)!=gigaMetalSlot||additionalHeld()||DebugMode->debugActive)return 1;
 if(!boss.phase){RSDK.ProcessAnimation(&m->metalSonicAnimator);if(m->timer>=239)gigaReveal();else{MetalSonic_State_Transform();EntityGigaMetal*h=RSDK_GET_ENTITY(boss.root,GigaMetal);m->position.y=gigaTransformStartY+(long long)(h->position.y+fixed(16)-gigaTransformStartY)*m->timer/239;EntityPhantomRuby*r=h->ruby;r->position=r->startPos=m->position;}}
 else if(boss.phase==2){m->position.x+=m->velocity.x;m->position.y+=m->velocity.y;m->velocity.y+=0x3800;m->visible^=true;if(m->position.y>fixed(worldH+128)){destroyEntity(m);bossFinish();}}
 return 1;
}
int Desktop_GigaUpdate(EntityGigaMetal*h){
 if(!ready||boss.kind!=17)return 0;if(additionalHeld()||DebugMode->debugActive)return 1;
 if(!boss.phase&&h->aniID!=GIGAMETAL_SHARD)return 1;
 int root=RSDK.GetEntitySlot(h)==boss.root,oldX=h->position.x;if(root&&h->state==GigaMetal_StateBody_Marching){int slowest=0;for(int i=0;i<DESKTOP_PARTY_COUNT;i++){EntityPlayer*p=RSDK_GET_ENTITY(i,Player);if(combatAlive(p)&&p->topSpeed>0&&(!slowest||p->topSpeed<slowest))slowest=p->topSpeed;}int speed=(slowest?slowest:fixed(6))*99/100;if(h->head&&(h->head->state==GigaMetal_StateHead_PrepareLaser||h->head->state==GigaMetal_StateHead_ChargeLaser))speed=speed*75/100;h->velocity.x=gigaSlow>0?speed*85/100:speed;if(gigaSlow>0)gigaSlow--;Zone->autoScrollSpeed=h->velocity.x;}int offsets[DESKTOP_ACTOR_COUNT]={0};for(int n=0;n<DESKTOP_PARTY_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);if(p->classID!=Player->classID)continue;int span=fixed(worldW);while(p->position.x-h->position.x>span/2){p->position.x-=span;offsets[n]-=span;}while(p->position.x-h->position.x<-span/2){p->position.x+=span;offsets[n]+=span;}}bool32 clock=SceneInfo->timeEnabled;Desktop_BossPalette(1);StateMachine_Run(h->state);for(int n=0;n<DESKTOP_PARTY_COUNT;n++)RSDK_GET_ENTITY(n,Player)->position.x-=offsets[n];Desktop_BossPalette(0);SceneInfo->timeEnabled=clock;if(root)gigaWall+=h->position.x-oldX;
 if(RSDK.GetEntitySlot(h)==boss.root&&h->state==GigaMetal_StateBody_Marching){
  if(h->position.x>=fixed(worldW))gigaShift(-fixed(worldW),0);
 }
 return 1;
}
int Desktop_GigaDefeat(EntityGigaMetal*h){
 if(!ready||boss.kind!=17)return 0;if(GigaMetal->explodeTimer<240)return 0;
 Vector2 pos=h->position;EntityMetalSonic*m=RSDK_GET_ENTITY(gigaMetalSlot,MetalSonic);m->position=(Vector2){pos.x-fixed(16),pos.y-fixed(32)};m->active=ACTIVE_NORMAL;m->visible=true;m->velocity=(Vector2){0,-fixed(4)};m->state=StateMachine_None;RSDK.SetSpriteAnimation(MetalSonic->aniFrames,MS_ANI_DEFEATED,&m->metalSonicAnimator,true,0);
 foreach_active(GigaMetal,part){if(chaosSame((Entity*)part))destroyEntity(part);}
 for(int n=0;n<64;n++)CREATE_ENTITY(GigaMetal,INT_TO_VOID(GIGAMETAL_SHARD),pos.x+RSDK.Rand(-fixed(96),fixed(64)),pos.y+RSDK.Rand(-fixed(96),fixed(96)));
 destroyEntity(RSDK_GET_ENTITY_GEN(boss.base+3));GigaMetal->explodeTimer=0;Zone->autoScrollSpeed=0;boss.phase=2;gigaFlash=16;RSDK.PlaySfx(MetalSonic->sfxExplosion3,false,255);return 1;
}

void Desktop_GigaHitSlow(void){if(ready&&boss.kind==17)gigaSlow=60;}
static void gigaConstrain(EntityPlayer*p,Hitbox*box){if(boss.kind!=17||boss.phase==2||boss.finish||!combatAlive(p))return;int s=RSDK.GetEntitySlot(p);if(s<0||s>=DESKTOP_PARTY_COUNT)return;EntityGigaMetal*body=RSDK_GET_ENTITY(boss.root,GigaMetal);if(gigaRecover[s]){p->velocity.x=p->groundVel=MAX(0,body->velocity.x)+(gigaRecover[s]>20?fixed(3):0);if(gigaRecover[s]>1)gigaRecover[s]--;if(p->onGround&&gigaRecover[s]<=20)gigaRecover[s]=0;}long long span=fixed(worldW),raw=p->position.x;if(!gigaWallReady[s]){long long lead=(raw-gigaWall)%span;if(lead<0)lead+=span;gigaVirtual[s]=gigaWall+lead;gigaWallReady[s]=1;}else{long long delta=raw-gigaWallPrevious[s];if(delta>span/2)delta-=span;if(delta<-span/2)delta+=span;gigaVirtual[s]+=delta;}long long l=gigaWall+fixed(box?-box->left:10),r=gigaWall+fixed(gigaArenaWidth)-fixed(box?box->right:10),clamp=gigaVirtual[s]<l?l:gigaVirtual[s]>r?r:gigaVirtual[s];if(clamp!=gigaVirtual[s]){if(clamp==l){EntityGigaMetal*h=RSDK_GET_ENTITY(boss.root,GigaMetal);p->velocity.x=p->groundVel=MAX(p->velocity.x,h->velocity.x+fixed(1));}else p->velocity.x=p->groundVel=0;}if(p->state==Player_State_Hurt&&gigaVirtual[s]<l+fixed(24)){EntityGigaMetal*h=RSDK_GET_ENTITY(boss.root,GigaMetal);p->velocity.x=MAX(p->velocity.x,h->velocity.x);}gigaVirtual[s]=clamp;long long x=clamp%span;if(x<0)x+=span;p->position.x=(int)x;gigaWallPrevious[s]=p->position.x;}

int Desktop_GigaHurt(EntityPlayer*p){if(ready&&boss.kind==17&&boss.phase!=2&&p->state==Player_State_Hurt){EntityGigaMetal*h=RSDK_GET_ENTITY(boss.root,GigaMetal);p->velocity.x=MAX(0,h->velocity.x)+fixed(3);p->groundVel=p->velocity.x;int s=RSDK.GetEntitySlot(p);if(s>=0&&s<DESKTOP_PARTY_COUNT){long long span=fixed(worldW),lead=((long long)p->position.x-gigaWall)%span;if(lead<0)lead+=span;lead=MIN(MAX(lead+fixed(96),fixed(128)),fixed(gigaArenaWidth-32));long long x=(gigaWall+lead)%span;if(x<0)x+=span;p->position.x=(int)x;gigaWallReady[s]=0;gigaRecover[s]=44;}return 1;}return 0;}
int Desktop_GigaBombSpeed(void){if(!ready||boss.kind!=17||boss.phase!=1)return 0;EntityGigaMetal*h=RSDK_GET_ENTITY(boss.root,GigaMetal);return MAX(0,h->velocity.x)+fixed(2);}

int Desktop_GigaHitRecoil(EntityPlayer*p){if(!ready||boss.kind!=17||boss.phase!=1)return 0;p->state=Player_State_Hurt;p->velocity.y=p->underwater?-fixed(2):-fixed(4);p->onGround=false;p->tileCollisions=TILECOLLISION_DOWN;p->applyJumpCap=false;p->nextAirState=p->nextGroundState=StateMachine_None;Desktop_GigaHurt(p);p->state=Player_State_Air;RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,false,0);return 1;}
