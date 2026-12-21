static int ice92Test(void){
 Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;int frozen=0,drawn=0,clean=1,variants=0;
 for(int order=0;order<3;order++){
  removeBosses();removeOpponent();setBuddy(0);resetPlayer();party79Fixture();
  startBoss(order==1?4:16,0);removeBosses();startBoss(order==1?16:4,0);
  if(order==1){removeBosses();startBoss(4,0);}
  Entity*source=RSDK_GET_ENTITY_GEN(boss.root);
  for(int s=0;s<DESKTOP_PARTY_COUNT;s++){
   EntityPlayer*p=RSDK_GET_ENTITY(s,Player);p->position=(Vector2){fixed(100+s*100),fixed(300)};p->state=Player_State_Air;p->onGround=false;p->velocity=(Vector2){0,0};p->shield=SHIELD_NONE;p->invincibleTimer=p->blinkTimer=0;p->interaction=true;p->deathType=0;
   SceneInfo->entity=source;Ice_FreezePlayer(p);EntityIce*i=p->abilityPtrs[1];frozen+=p->state==Ice_PlayerState_Frozen;
   if(i&&i->classID==Ice->classID){SceneInfo->entity=(Entity*)i;Ice_Update();int all=1;
    for(int a=0;a<4;a++){Animator anim={0};RSDK.SetSpriteAnimation(Ice->aniFrames,i->animationID+a,&anim,true,0);const SpriteFrame*f=nativeSpriteFrame(&anim);all&=anim.frameCount>0&&f&&f->width>0&&f->height>0;variants++;}
    drawn+=all&&i->visible&&i->blockAnimator.frameCount>0&&i->contentsAnimator.frameCount>0;
   }
  }
  removeBosses();for(int s=0;s<DESKTOP_PARTY_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);clean&=p->visible&&p->state!=Ice_PlayerState_Frozen;}
 }
 char line[220];snprintf(line,sizeof(line),"ICE92 frozen=%d visibleFrozenCharacters=%d expected=15 characterAnimationVariants=%d cleanup=%d",frozen,drawn,variants,clean);logLine(line);
 removeOpponent();setBuddy(0);resetPlayer();SceneInfo->entity=saved;SceneInfo->entitySlot=slot;return 1;
}
static int squeezeMask92Test(void){
 removeBosses();removeOpponent();setBuddy(0);resetPlayer();startBoss(18,0);bossWindowAge=24;boss.entryTicks=24;
 Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;
 int(*physics)(int,int,int,int,int*,int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BossArenaFloor");
 int(*visual)(int,int,int,int,int*,int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BossArenaVisualFloor");
 int count=0,masked=1,notLanding=1,below=0,above=0;
 for(int s=boss.base;s<boss.base+squeezeSlots;s++){
  EntityButton*b=RSDK_GET_ENTITY(s,Button);if(b->classID!=Button->classID)continue;int x=b->position.x>>16,y=b->position.y>>16,floor=0,a=0;
  int found=visual&&visual(x,y-16,y+24,0,&floor,&a);count++;notLanding&=physics&&!physics(x,y-16,y+24,0,&a,NULL);
  const SpriteFrame*bf=nativeSpriteFrame(&b->buttonAnimator);char diagnostic[190];snprintf(diagnostic,sizeof(diagnostic),"BUTTON92 position=%d,%d floor=%d frame=%dx%d pivot=%d,%d window=%ld,%ld,%ld,%ld",x,y,floor,bf?bf->width:0,bf?bf->height:0,bf?bf->pivotX:0,bf?bf->pivotY:0,bossWindowRect.left,bossWindowRect.top,bossWindowRect.right,bossWindowRect.bottom);logLine(diagnostic);
  int old[4],clip[4];bossWindowGetClip(old);SceneInfo->entity=(Entity*)b;SceneInfo->entitySlot=s;Desktop_BossWindowClip((Entity*)b,1);bossWindowGetClip(clip);masked&=found&&clip[3]==MIN(old[3],floor);Desktop_BossWindowClip((Entity*)b,0);
  int l=MAX(0,x-32),r=MIN(worldW,x+32),t=MAX(0,y-24),bottom=MIN(worldH,y+32);
  for(int yy=t;yy<bottom;yy++)for(int xx=l;xx<r;xx++){int n=yy*ScreenInfo->pitch+xx;ScreenInfo->frameBuffer[n]=0xF81F;compositePixels[n]=0;}
  int drawScope=1;bossArena(20,&drawScope);Vector2 previousView=ScreenInfo->position;ScreenInfo->position=(Vector2){0,0};Button_Draw();ScreenInfo->position=previousView;drawScope=0;bossArena(20,&drawScope);
  for(int yy=t;yy<bottom;yy++)for(int xx=l;xx<r;xx++)if(ScreenInfo->frameBuffer[yy*ScreenInfo->pitch+xx]!=0xF81F){if(yy>=floor)below++;else above++;}
 }
 char line[190];snprintf(line,sizeof(line),"SQUEEZEMASK92 buttons=%d visualFloorClipped=%d balconyNotLanding=%d buttonPixelsAbove=%d leakedPixelsBelow=%d",count,masked,notLanding,above,below);logLine(line);
 removeBosses();resetPlayer();SceneInfo->entity=saved;SceneInfo->entitySlot=slot;return 1;
}
static int puyoBuddy92Test(void){
 Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;int hidden=1,still=1,restore=1,fade=1;
 int characters[]={ID_SONIC,ID_TAILS,ID_KNUCKLES,ID_MIGHTY,ID_RAY};
 for(int n=0;n<5;n++){
  removeBosses();removeOpponent();setBuddy(characters[n]);buddyManual=buddyControllerEnabled=0;resetPlayer();EntityPlayer*p=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);Vector2 before=p->position;startBoss(21,0);puyoAge=30;bossWindowAge=30;
  for(int age=30;age<300;age+=30){puyoAge=age;puyoPlayerBefore(p);hidden&=!p->visible&&!p->interaction;still&=p->position.x==before.x&&p->position.y==before.y;}
  puyoReturning=12;puyoPlayerBefore(p);fade&=p->visible&&p->alpha==127;
  removeBosses();restore&=p->visible&&p->alpha==255&&p->position.x==before.x&&p->position.y==before.y;
 }
 int controlledStays=1,controlledChosen=1;
 for(int chosen=0;chosen<2;chosen++){
  removeBosses();removeOpponent();setBuddy(ID_TAILS);buddyManual=buddyControllerEnabled=1;resetPlayer();
  EntityPlayer*p=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);Vector2 before=p->position;startBoss(21,0);
  memset(puyoCrew,0,sizeof(puyoCrew));memset(bossWindowCrew,0,sizeof(bossWindowCrew));puyoSelected=chosen;puyoAge=30;
  int intercepted=puyoPlayerBefore(p);
  if(chosen)controlledChosen&=intercepted&&!p->visible;
  else controlledStays&=!intercepted&&p->visible&&p->position.x==before.x&&p->position.y==before.y;
 }
 removeBosses();char line[260];snprintf(line,sizeof(line),"PUYOBUDDY92 characters=5 cpuHiddenDuringMatch=%d noWallMovement=%d returnFade=%d exactReturn=%d controlledNotChosenStaysDesktop=%d controlledChosenHidden=%d",hidden,still,fade,restore,controlledStays,controlledChosen);logLine(line);
 setBuddy(0);resetPlayer();SceneInfo->entity=saved;SceneInfo->entitySlot=slot;return 1;
}
