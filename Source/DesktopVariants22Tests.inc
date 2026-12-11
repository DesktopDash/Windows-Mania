static void variants22Checks(void){
 clearItems();editorClearAll();removeBosses();setBuddy(0);resetPlayer();Entity*saved=SceneInfo->entity;EntityPlayer*p=player();int crossings=1,launches=1,bonus=1;
 for(int v=0;v<4;v++)for(int dir=-1;dir<=1;dir+=2){
  clearItems();resetPlayer();p->position=(Vector2){fixed(300-dir*20),fixed(220)};p->onGround=true;p->groundVel=dir*fixed(6);p->velocity.x=p->groundVel;p->interaction=true;
  EntitySignPost*s=desktopSignCreate(300,220);s->unused1=v;int waiting=s->state==desktopSignState;SceneInfo->entity=(Entity*)s;p->position.x=fixed(300+dir*20);desktopSignState();
  crossings&=waiting&&s->state==(v>=2?desktopSignLaunched:desktopSignSpin);
  if(v>=2){int y=s->position.y;launches&=s->velocity.y==-fixed(3)&&s->gravityStrength==fixed(6)/96;int steps=0;while(s->state==desktopSignLaunched&&steps++<100)desktopSignLaunched();launches&=s->state==desktopSignFalling&&s->position.y<y&&!bossCelebration;
   p->position=s->position;p->position.y+=fixed(8);p->velocity.y=-fixed(3);p->onGround=false;RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);int score=p->score;desktopSignFalling();bonus&=p->score==score+100&&s->velocity.y<0;
   if(v==3){int music=musicPlayingKind;p->onGround=true;p->state=Player_State_Ground;p->superState=SUPERSTATE_SUPER;int super=p->superState;s->position=(Vector2){fixed(300),fixed(worldH-25)};s->velocity=(Vector2){0,fixed(2)};desktopSignFalling();int landed=s->state==desktopSignSpin;steps=0;while(s->state==desktopSignSpin&&steps++<1000)desktopSignSpin();bonus&=landed&&s->state==desktopSignDone&&!bossCelebration&&p->state==Player_State_Ground&&p->interaction&&p->superState==super&&musicPlayingKind==music;}

  }
 }
 clearItems();resetPlayer();SceneInfo->entity=saved;int spring=-1;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Spring->classID)spring=n;
 uint8 oldExcluded[DEBUGMODE_OBJECT_COUNT],oldVariants[DEBUGMODE_OBJECT_COUNT][RANDOM_VARIANT_BYTES];memcpy(oldExcluded,randomExcluded,sizeof(oldExcluded));memcpy(oldVariants,randomVariantExcluded,sizeof(oldVariants));double oldSeconds=randomSpawnSeconds;int oldPending=randomPending[0];ULONGLONG deadline=randomItemDeadline;
 int selected=spring>=0,strict=1,none=0,persisted=0;
 if(spring>=0){memset(randomExcluded,1,sizeof(randomExcluded));randomExcluded[spring]=0;memset(randomVariantExcluded[spring],255,RANDOM_VARIANT_BYTES);randomVariantExcluded[spring][0]&=~(1<<5);for(int n=0;n<2000;n++)strict&=randomVariantPick(spring)==5;randomSpawnSeconds=0;randomPending[0]=80;int before=spawned;while(randomPending[0])randomItemSpawnsTick(0);strict&=spawned-before==80;
  memset(randomVariantExcluded[spring],255,RANDOM_VARIANT_BYTES);before=spawned;randomPending[0]=4;randomItemSpawnsTick(0);none=!randomPending[0]&&spawned==before;
  char path[MAX_PATH],oldPath[MAX_PATH],temp[MAX_PATH];strcpy(oldPath,settingsFile);if(GetTempPathA(MAX_PATH,temp)&&GetTempFileNameA(temp,"wm",0,path)){strcpy(settingsFile,path);memset(randomVariantExcluded[spring],0,RANDOM_VARIANT_BYTES);randomVariantExcluded[spring][0]=0x1f;saveSpawnProfileBatch(0,0,1,randomExcluded,DebugMode->itemCount);memset(randomVariantExcluded,0,sizeof(randomVariantExcluded));loadSpawnOptions();persisted=randomVariantExcluded[spring][0]==0x1f&&randomVariantPick(spring)==5;DeleteFileA(path);strcpy(settingsFile,oldPath);}
 }
 memcpy(randomExcluded,oldExcluded,sizeof(oldExcluded));memcpy(randomVariantExcluded,oldVariants,sizeof(oldVariants));randomSpawnSeconds=oldSeconds;randomPending[0]=oldPending;randomItemDeadline=deadline;clearItems();resetPlayer();char line[240];snprintf(line,sizeof(line),"VARIANTS22 passed=%d bothDirections=%d nativeLaunch=%d airBonusAndSpinOnly=%d registered=%d strictSubset80=%d emptyFilterBlocked=%d persisted=%d",crossings&&launches&&bonus&&selected&&strict&&none&&persisted,crossings,launches,bonus,selected,strict,none,persisted);logLine(line);
}
