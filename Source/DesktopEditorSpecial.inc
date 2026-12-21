static void editorSpecialPlanes(EntityPlayer*p){
 if(!editorFeatures||Desktop_IsInactive(p)||nativeBossParentActive()||bossWindowOwn((Entity*)p))return;int features[384*8],count=editorFeatures(features,384);
 for(int n=0;n<count;n++){int*f=features+n*8;if(f[1]!=2)continue;EntityPlaneSwitch sw={0};sw.position=(Vector2){fixed(f[2]),fixed(f[3])};if(wrapScreen)sw.position.x=p->position.x+Desktop_WrapDistance(sw.position.x-p->position.x);sw.flags=f[4];sw.size=f[5];sw.angle=f[6];sw.negAngle=-sw.angle&255;sw.onPath=f[7];PlaneSwitch_CheckCollisions(&sw,p,sw.flags,sw.size,true,Zone->playerDrawGroup[0],Zone->playerDrawGroup[1]);}
}
static uint16 editorCorkOwner[ENTITY_COUNT];
static int editorCorkscrewMove(EntityPlayer*p){
 int slot=RSDK.GetEntitySlot(p);if(slot<0||slot>=ENTITY_COUNT)return 0;
 if(!editorFeatures||Desktop_IsInactive(p)||nativeBossParentActive()||bossWindowOwn((Entity*)p)||!p->onGround||abs(p->groundVel)<=0x40000){if(editorCorkOwner[slot])p->direction&=~FLIP_Y;editorCorkOwner[slot]=0;return 0;}
 int features[384*8],count=editorFeatures(features,384);
 for(int n=0;n<count;n++){int*f=features+n*8;if(f[1]!=1||f[4]<=0)continue;
  int center=fixed(f[2]),period=f[4],half=period/2;if(wrapScreen)center=p->position.x+Desktop_WrapDistance(center-p->position.x);
  int local=half+((p->position.x-center)>>16);int reach=abs(p->groundVel>>16)+1;if(local < -reach || local > period+reach)continue;
  int height=fixed(f[3])+f[5]*64*RSDK.Cos1024((local*1024)/period);
  if(abs(p->position.y-height)>=fixed(16)&&editorCorkOwner[slot]!=f[0])continue;
  int nx=p->position.x+p->groundVel,shift=center-fixed(f[2]);if(nx<fixed(f[6])+shift||nx>=fixed(f[7])+shift)continue;int next=half+((nx-center)>>16);if(next<0||next>=period)continue;
  p->position.x=nx;p->position.y=fixed(f[3])+f[5]*64*RSDK.Cos1024((next<<10)/period);p->velocity=(Vector2){p->groundVel,0};p->onGround=p->groundedStore=true;p->angle=0;p->collisionMode=CMODE_FLOOR;
  editorCorkOwner[slot]=f[0];if(p->animator.animationID!=ANI_JUMP){int frame=CLAMP(24*next/period,0,23);if(p->groundVel<0){p->direction|=FLIP_Y;frame=CorkscrewPath->frameTable[frame];}else p->direction&=~FLIP_Y;RSDK.SetSpriteAnimation(p->aniFrames,ANI_SPRING_CS,&p->animator,true,frame);}return 1;
 }
 if(editorCorkOwner[slot])p->direction&=~FLIP_Y;editorCorkOwner[slot]=0;return 0;
}
