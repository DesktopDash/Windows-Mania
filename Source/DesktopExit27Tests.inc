static int exit27Sounds,exit28Jumps,exit28Flight,exit28Drill;static int32(*exit27OriginalSound)(uint16,int32,int32);
static int32 exit27Sound(uint16 id,int32 loop,int32 priority){exit27Sounds++;exit28Jumps+=id==Player->sfxJump;exit28Flight+=id==Player->sfxFlying;exit28Drill+=id==Player->sfxMightyDrill;return exit27OriginalSound(id,loop,priority);}
static void exit28SaveFrame(const char*path){FILE*out=fopen(path,"wb");if(!out)return;fprintf(out,"P6\n%d %d\n255\n",worldW,worldH);for(int y=0;y<worldH;y++)for(int x=0;x<worldW;x++){uint32 c=compositePixel(y*ScreenInfo->pitch+x,ScreenInfo->frameBuffer[y*ScreenInfo->pitch+x]);unsigned char rgb[3]={c>>16,c>>8,c};fwrite(rgb,1,3,out);}fclose(out);}
static void monitor28Atlas(void){
 void(*scope)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestDrawScope");if(scope)scope(1);Entity*saved=SceneInfo->entity;clearItems();clearFrame();
 for(int n=0;n<ITEMBOX_COUNT;n++){EntityItemBox*m=createDesktopMonitor(n,50+(n%10)*70,70+(n/10)*100);m->contentsPos=(Vector2){m->position.x,m->position.y-fixed(3)};SceneInfo->entity=(Entity*)m;ItemBox_Draw();char label[16];snprintf(label,sizeof(label),"%d",n);editorCaption(label,20+(n%10)*70,90+(n/10)*100);}
 exit28SaveFrame("monitor28-atlas.ppm");SceneInfo->entity=saved;clearItems();if(scope)scope(0);
}
static void exit28Atlas(void){
 void(*scope)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestDrawScope");if(scope)scope(1);
 EntityPlayer p=*player();p.characterID=ID_KNUCKLES;p.direction=0;p.drawFX=FX_FLIP;p.inkEffect=INK_NONE;
 p.aniFrames=RSDK.LoadSpriteAnimation("Players/Knux.bin",SCOPE_STAGE);Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)&p;clearFrame();
 RSDK.SetSpriteAnimation(p.aniFrames,ANI_VICTORY,&p.animator,true,0);int count=p.animator.frameCount;
 for(int f=0;f<count;f++){p.position=(Vector2){fixed(50+(f%10)*70),fixed(70+(f/10)*100)};p.animator.frameID=f;RSDK.DrawSprite(&p.animator,NULL,false);char label[16];snprintf(label,sizeof(label),"%d",f);editorCaption(label,20+(f%10)*70,90+(f/10)*100);}
 FILE*out=fopen("knux-victory-atlas.ppm","wb");if(out){fprintf(out,"P6\n%d %d\n255\n",worldW,worldH);for(int y=0;y<worldH;y++)for(int x=0;x<worldW;x++){uint32 c=colors565[ScreenInfo->frameBuffer[y*ScreenInfo->pitch+x]];unsigned char rgb[3]={c>>16,c>>8,c};fwrite(rgb,1,3,out);}fclose(out);}SceneInfo->entity=saved;if(scope)scope(0);
}
static int exit29TailCalls,exit29BodyCalls,exit29TailOK,exit29Pending,exit29Fades;
static void exit29Draw(Animator*anim,Vector2*position,bool32 relative){DesktopExitActor*a=&lifeExitActors[0];Entity*e=SceneInfo->entity;if(anim==&a->sprite.tailAnimator){exit29TailCalls++;exit29TailOK&=(e->drawFX&FX_ROTATE)&&e->rotation==a->sprite.tailRotation&&e->direction==a->sprite.tailDirection&&!exit29BodyCalls;}if(anim==&a->sprite.animator)exit29BodyCalls++;}
static bool32 exit29Playing(uint16 id){return exit29Pending&&id==Player->sfxMightyDrill;}
static void exit29Fade(uint8 channel,float volume,float pan,float speed){exit29Fades++;}
static void exit29Checks(void){
 EntityPlayer original=*player();int oldBuddy=exitWithBuddy,oldSound=soundEnabled,oldEffects=effectsEnabled;exitWithBuddy=0;setBuddy(0);int tails=1;
 void(*draw)(Animator*,Vector2*,bool32)=RSDK.DrawSprite;
 for(int facing=0;facing<2;facing++){lifecycleMode=0;*player()=original;resetPlayer();Player_ChangeCharacter(player(),ID_TAILS);player()->direction=facing;player()->position=(Vector2){fixed(300),fixed(worldH-20)};lifecycleRequestExit();int first=lifeExitActors[0].sprite.tailAnimator.frameID,animated=0;
  for(int tick=0;tick<12;tick++){lifecycleTick();DesktopExitActor*a=&lifeExitActors[0];int expected=RSDK.ATan2(a->sprite.velocity.x,a->sprite.velocity.y)<<1;if(facing)expected=(expected-256)&511;tails&=a->sprite.tailRotation==expected;exit29TailCalls=exit29BodyCalls=0;exit29TailOK=1;RSDK.DrawSprite=exit29Draw;lifecycleExitActorsDraw();RSDK.DrawSprite=draw;tails&=exit29TailOK&&exit29TailCalls==1&&exit29BodyCalls==1;animated|=a->sprite.tailAnimator.frameID!=first;}
  tails&=animated;lifecycleMode=0;lifeExitFade=0;lifeExitActorCount=0;if(overlay)KillTimer(overlay,25003);
 }
 bool32(*playing)(uint16)=RSDK.IsSfxPlaying;void(*fade)(uint8,float,float,float)=RSDK.SetChannelAttributes;RSDK.IsSfxPlaying=exit29Playing;RSDK.SetChannelAttributes=exit29Fade;soundEnabled=effectsEnabled=1;
 lifeExitActorCount=1;lifeExitActors[0].character=ID_MIGHTY;lifeExitActors[0].phase=1;lifeExitActors[0].done=1;lifecycleMode=2;lifeExitFade=30;exit29Pending=1;exit29Fades=0;lifecycleTick();int waits=!sceneOpacity&&lifecycleMode==2&&lifecycleExitSoundPending()&&!exit29Fades;
 exit29Pending=0;int completes=!lifecycleExitSoundPending();exit29Pending=1;soundEnabled=0;int muted=!lifecycleExitSoundPending();RSDK.IsSfxPlaying=playing;RSDK.SetChannelAttributes=fade;soundEnabled=oldSound;effectsEnabled=oldEffects;lifecycleMode=lifeExitFade=lifeExitActorCount=0;sceneOpacity=255;*player()=original;resetPlayer();exitWithBuddy=oldBuddy;lifecycleBackgroundAlpha(255);
 char line[220];snprintf(line,sizeof(line),"EXIT29 passed=%d tailsNativeRotationBothDirections=%d tailAnimationAndDrawOrder=%d mightyAudioWait=%d noSoundFade=%d completesWhenSoundEnds=%d mutedNoWait=%d",tails&&waits&&completes&&muted,tails,tails,waits,!exit29Fades,completes,muted);logLine(line);
}
static void exit27Checks(void){
 if(!testMode)return;exit28Atlas();removeBosses();removeOpponent();setBuddy(0);clearItems();editorClearAll();resetPlayer();
 EntityPlayer originalMain=*player();int oldBuddyOption=exitWithBuddy,oldCharacter=player()->characterID,oldSound=exitAudioEnabled;exitWithBuddy=1;exitAudioEnabled=0;
 const int ids[]={ID_SONIC,ID_TAILS,ID_KNUCKLES,ID_MIGHTY,ID_RAY};int animations=1,offscreen=1,waited=0,cases=0,sounds=1,physics=1,pose=1,origin=1,rayAudio=1,trail=1;
 exit27OriginalSound=RSDK.PlaySfx;RSDK.PlaySfx=exit27Sound;
 void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");
 for(int c=0;c<10;c++){int kind=c%5;
  lifecycleMode=0;*player()=originalMain;resetPlayer();Player_ChangeCharacter(player(),ids[kind]);player()->position=(Vector2){fixed(300),fixed(worldH-20)};player()->direction=c<5?FLIP_NONE:FLIP_X;setBuddy(c<5?ID_MIGHTY:ID_SONIC);EntityPlayer*b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);b->position=(Vector2){fixed(400),fixed(120)};
  exit27Sounds=exit28Jumps=exit28Flight=exit28Drill=0;lifecycleRequestExit();DesktopExitActor*a=&lifeExitActors[0];animations&=lifeExitActorCount==2&&a->sprite.animator.frames&&(kind||a->nativeSonic);
  if(!kind){EntityUIDiorama*e=lifeExitSonic(0);origin&=e->position.x+fixed(72)==fixed(300)&&e->position.y+fixed(13)==fixed(worldH-20);}
  else if(kind!=2)physics&=a->sprite.velocity.x==0&&a->sprite.velocity.y==-(a->sprite.gravityStrength+a->sprite.jumpStrength);
  int special=kind==0,firstDone=-1,lastDone=-1,held=0,minY=a->sprite.position.y,startY=minY;
  for(int tick=0;tick<1800&&!lifeExitFade;tick++){
   EntityPlayer before=a->sprite;int previousPhase=a->phase;lifecycleTick();if(refresh)refresh();Player_StaticUpdate();
   EntityPlayer*p=&a->sprite;minY=MIN(minY,p->position.y);
   if(kind&&kind!=2&&!previousPhase&&before.velocity.y<0&&!a->done)physics&=p->velocity.y==before.velocity.y+before.gravityStrength&&p->position.x==before.position.x;
   if(a->phase){int expected=kind==1?ANI_FLY:kind==3?ANI_HAMMERDROP:kind==4?ANI_FLY_DOWN:ANI_VICTORY;special|=p->animator.animationID==expected;
    if(kind==2){if(!previousPhase)physics&=p->velocity.y==-0x30000&&abs(p->velocity.x)==0xE000&&exit28Jumps>=1;if(p->animator.frameID==6)held++;pose&=p->animator.frameID<=6;}
    if(kind==4&&!a->done)rayAudio&=Desktop_RaySfxLevel(0)>0;
    if(kind==3&&!previousPhase){EntityImageTrail*t=RSDK_GET_ENTITY(a->trailSlot,ImageTrail);trail&=p->state==Player_State_MightyHammerDrop&&t->classID==ImageTrail->classID&&t->player==&a->sprite;}
   }
   int finished=0;for(int n=0;n<lifeExitActorCount;n++)finished+=lifeExitActors[n].done;if(finished&&firstDone<0)firstDone=tick;if(finished==lifeExitActorCount)lastDone=tick;offscreen&=!lifeExitFade||finished==lifeExitActorCount;
  }
  if(kind==2)pose&=held>10;
  if(kind&&kind!=2)physics&=startY-minY>fixed(70);
  int expectedJumps=(kind!=0)+(c<5);sounds&=exit28Jumps==expectedJumps&&(kind!=1||exit28Flight==1)&&((kind!=3&&c>=5)||exit28Drill>=1);
  animations&=special;offscreen&=lifeExitFade&&lifeExitActors[0].done&&lifeExitActors[1].done;if(firstDone>=0&&lastDone>firstDone)waited=1;cases++;
  for(int n=0;n<lifeExitActorCount;n++)if(lifeExitActors[n].trailSlot>=RESERVE_ENTITY_COUNT)destroyEntitySlot(lifeExitActors[n].trailSlot);lifecycleMode=0;lifeExitFade=0;sceneOpacity=255;lifeExitActorCount=0;if(overlay)KillTimer(overlay,25003);*player()=originalMain;
 }
 resetPlayer();setBuddy(ID_TAILS);exitWithBuddy=0;lifecycleRequestExit();int disabled=lifeExitActorCount==1&&!lifecycleExitOwnsPlayer(RSDK_GET_ENTITY(SLOT_PLAYER2,Player));lifecycleMode=0;lifeExitFade=0;lifeExitActorCount=0;sceneOpacity=255;if(overlay)KillTimer(overlay,25003);
 RSDK.PlaySfx=exit27OriginalSound;setBuddy(0);*player()=originalMain;resetPlayer();Player_ChangeCharacter(player(),oldCharacter);exitWithBuddy=oldBuddyOption;exitAudioEnabled=oldSound;
 exit29Checks();char line[350];snprintf(line,sizeof(line),"EXIT28 passed=%d cases=%d nativeCharacterAnimations=%d allFullyOffscreen=%d waitedForLast=%d toggleOff=%d nativeJumpPhysics=%d sonicOrigin=%d frozenKnucklesPose=%d nativeSounds=%d rayAudio=%d mightyTrail=%d",animations&&offscreen&&waited&&disabled&&physics&&origin&&pose&&sounds&&rayAudio&&trail,cases,animations,offscreen,waited,disabled,physics,origin,pose,sounds,rayAudio,trail);logLine(line);
}
static void buddy27Checks(void){
 if(!testMode)return;removeBosses();removeOpponent();clearItems();editorClearAll();setBuddy(0);resetPlayer();
 int oldCharacter=player()->characterID;const int ids[]={ID_SONIC,ID_TAILS,ID_KNUCKLES,ID_MIGHTY,ID_RAY};int clean=1,effects=1,geometry=1;
 exit27OriginalSound=RSDK.PlaySfx;RSDK.PlaySfx=exit27Sound;
 for(int c=0;c<5;c++){
  player()->position=(Vector2){fixed(300),fixed(worldH+40)};setBuddy(ids[c]);EntityPlayer*b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);Hitbox*box=Player_GetHitbox(b);geometry&=box&&b->position.y+fixed(box->bottom)<=fixed(worldH);
  buddyDying=70;characterClimbs[1].active=1;b->underwater=200;b->drownTimer=1799;b->deathType=PLAYER_DEATH_DROWN;b->position.y=fixed(worldH+100);resetBuddy();
  clean&=!buddyDying&&!characterClimbs[1].active&&!b->underwater&&!b->drownTimer&&!b->deathType&&b->interaction&&b->tileCollisions==TILECOLLISION_DOWN;
  int before=RSDK.GetEntityCount(Explosion->classID,false);exit27Sounds=0;changeDesktopBuddy(ids[(c+1)%5]);b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);effects&=RSDK.GetEntityCount(Explosion->classID,false)>before&&exit27Sounds==1&&b->characterID==ids[(c+1)%5];
 }
 RSDK.PlaySfx=exit27OriginalSound;setBuddy(0);clearItems();resetPlayer();Player_ChangeCharacter(player(),oldCharacter);char line[200];snprintf(line,sizeof(line),"BUDDY27 passed=%d fiveCharacterSwitches=1 cleanDeathAndMovementState=%d safeFloor=%d matchingChangeEffectAndSound=%d",clean&&geometry&&effects,clean,geometry,effects);logLine(line);
}
static void menu27Checks(void){
 if(!testMode)return;editorClearAll();int files=1;for(int n=0;n<5;n++)files&=editorFileSlot(0,n);
 uint8*before=malloc(editorBytes);if(before)memcpy(before,editorData(),editorBytes);int deleted=editorClearSavedSlot(2),isolated=before&&!memcmp(before,editorData(),editorBytes);free(before);
 for(int n=0;n<5;n++){char path[MAX_PATH];editorLayoutSlotPath(path,sizeof(path),n);isolated&=(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES)==(n!=2);}
 HMENU menu=buildSettingsMenu(),characters=NULL,building=NULL;int oldBuddyRoot=0;
 for(int n=0;n<GetMenuItemCount(menu);n++){char label[80];GetMenuStringA(menu,n,label,sizeof(label),MF_BYPOSITION);if(!strcmp(label,"Character"))characters=GetSubMenu(menu,n);if(!strcmp(label,"Buddy"))oldBuddyRoot=1;if(!strcmp(label,"Level building"))building=GetSubMenu(menu,n);}
 int grouped=characters&&GetMenuItemCount(characters)==4&&!oldBuddyRoot;
 if(characters){char label[80];GetMenuStringA(characters,3,label,sizeof(label),MF_BYPOSITION);grouped&=!strcmp(label,"Buddy settings");HMENU settings=GetSubMenu(characters,3);grouped&=settings&&GetMenuState(settings,25540,MF_BYCOMMAND)!=(UINT)-1;}
 int clearUnderLoad=0;if(building)for(int n=1;n<GetMenuItemCount(building);n++){char label[80],previous[80];GetMenuStringA(building,n,label,sizeof(label),MF_BYPOSITION);GetMenuStringA(building,n-1,previous,sizeof(previous),MF_BYPOSITION);if(!strcmp(label,"Clear layout")){HMENU sub=GetSubMenu(building,n);clearUnderLoad=!strcmp(previous,"Load layout")&&sub&&GetMenuItemCount(sub)==5;}}
 DestroyMenu(menu);char line[180];snprintf(line,sizeof(line),"MENU27 passed=%d deleteOnlySelectedSave=%d preservesCurrentBuild=%d characterBuddySettings=%d clearBelowLoad=%d",files&&deleted&&isolated&&grouped&&clearUnderLoad,files&&deleted&&isolated,isolated,grouped,clearUnderLoad);logLine(line);
}

static void water27Reference(void){int(*reference)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorCPZWaterReference");char line[120];snprintf(line,sizeof(line),"CPZ WATER REFERENCE pixelsMatched=%d",reference?reference():0);logLine(line);}
void Desktop_BallMove(EntityCheckerBall*);
static void monitor28Checks(void){
 if(!testMode)return;clearItems();editorClearAll();builderWaterRelease();void(*scope)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestDrawScope");if(scope)scope(1);Entity*saved=SceneInfo->entity;int timer=Zone->timer;uint32 palettes[8][256];for(int b=0;b<8;b++)for(int c=0;c<256;c++)palettes[b][c]=RSDK.GetPaletteEntry(b,c);
 EntityItemBox*m=createDesktopMonitor(ITEMBOX_1UP_SONIC,200,200);m->contentsPos=(Vector2){fixed(200),fixed(197)};SceneInfo->entity=(Entity*)m;uint16 first[40*40],cycle[40*40];int gold=0,changed=0,repeat=1,isolated=1;
 Zone->timer=0;clearFrame();ItemBox_Draw();for(int y=0;y<40;y++)for(int x=0;x<40;x++){int n=(180+y)*ScreenInfo->pitch+180+x;first[y*40+x]=ScreenInfo->frameBuffer[n];uint32 c=colors565[first[y*40+x]];gold+=((c>>16)&255)>160&&((c>>8)&255)>100&&(c&255)<100;}
 Zone->timer=4;clearFrame();ItemBox_Draw();for(int y=0;y<40;y++)for(int x=0;x<40;x++){cycle[y*40+x]=ScreenInfo->frameBuffer[(180+y)*ScreenInfo->pitch+180+x];changed+=cycle[y*40+x]!=first[y*40+x];}
 for(int b=0;b<8;b++)for(int c=0;c<256;c++)RSDK.SetPaletteEntry(b,c,0xFF00FF);
 Zone->timer=16;clearFrame();ItemBox_Draw();for(int y=0;y<40;y++)for(int x=0;x<40;x++)repeat&=first[y*40+x]==ScreenInfo->frameBuffer[(180+y)*ScreenInfo->pitch+180+x];for(int b=0;b<8;b++)for(int c=0;c<256;c++)isolated&=RSDK.GetPaletteEntry(b,c)==0xF800F8;
 for(int b=0;b<8;b++)for(int c=0;c<256;c++)RSDK.SetPaletteEntry(b,c,palettes[b][c]);Zone->timer=timer;SceneInfo->entity=saved;clearItems();if(scope)scope(0);char line[220];snprintf(line,sizeof(line),"MONITOR28 passed=%d originalGoldBorderPixels=%d cyclingPixels=%d repeatsAfter16Ticks=%d ignoresPollutedStagePalette=%d restoresPalette=%d",gold>0&&changed>0&&repeat&&isolated,gold,changed,repeat,repeat,isolated);logLine(line);
}
static void water28Checks(void){
 if(!testMode)return;removeBosses();removeOpponent();setBuddy(0);clearItems();editorClearAll();builderWaterRelease();resetPlayer();builderWaterBind();
 void(*scope)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestDrawScope");void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");if(scope)scope(1);
 Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;int picking=1,moving=1,deleting=1,stable=1,physics=1,alpha=1,poolsNotItems=1;
 int color=builderChemicalWaterColor?builderChemicalWaterColor():0;int purple=((color>>16)&255)>80&&((color>>8)&255)<64&&(color&255)>160;
 for(int style=6;style<=7;style++){
  int owner=editorWaterCreate(200,200,128,128,style),data[5];builderWaterTick();if(refresh)refresh();
  for(int y=200;y<=327;y+=63)for(int x=200;x<=327;x+=63)picking&=editorWaterHit(x,y,data)==owner;
  EntityWater*w=RSDK_GET_ENTITY(builderWaterNative[0].slot,Water);poolsNotItems&=!draggableItem((Entity*)w);
  SceneInfo->entity=(Entity*)w;SceneInfo->entitySlot=RSDK.GetEntitySlot(w);uint32 expected=0;
  for(int tick=0;tick<120;tick++){clearFrame();builderWaterPoolDraw();uint32 sample=compositePixels[250*ScreenInfo->pitch+250];if(!tick)expected=sample;else stable&=sample==expected;alpha&=(sample>>24)==96;RSDK.ProcessAnimation(&builderWaterSurface);}
  if(style==7)exit28SaveFrame("water28-purple-surface.ppm");
  moving&=editorGrabWater(250,250,0);editorMoveWater(282,266,0);editorWaterDragging=0;builderWaterTick();moving&=editorWaterHit(282,266,data)==owner&&data[0]==232&&data[1]==216;
  EntityPlayer*p=player();p->position=(Vector2){fixed(282),fixed(266)};p->state=Player_State_Air;p->onGround=false;p->isGhost=false;p->shield=SHIELD_NONE;p->interaction=true;p->active=ACTIVE_NORMAL;int dry=p->gravityStrength;if(refresh)refresh();builderWaterTick();physics&=p->underwater>1;
  editorDeleteAt(282,266);builderWaterTick();deleting&=!editorWaterHit(282,266,data)&&!builderWaterNativeCount;physics&=!p->underwater&&p->gravityStrength==dry;editorClearAll();builderWaterRelease();resetPlayer();
 }
 SceneInfo->entity=saved;SceneInfo->entitySlot=slot;if(scope)scope(0);char line[240];snprintf(line,sizeof(line),"WATER28 passed=%d purpleHue=%06x ninePointPicking=%d move=%d delete=%d stable240Frames=%d transparent=%d physicsRestored=%d effectsNotDraggable=%d",purple&&picking&&moving&&deleting&&stable&&alpha&&physics&&poolsNotItems,color,picking,moving,deleting,stable,alpha,physics,poolsNotItems);logLine(line);
}
static void objectVisual27Checks(void){
 if(!testMode)return;monitor28Atlas();clearItems();editorClearAll();resetPlayer();builderWaterRelease();void(*scope)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestDrawScope");if(scope)scope(1);
 Entity*saved=SceneInfo->entity;int oldWrap=wrapScreen,oldObjects=wrapObjects,oldSurfaces=surfaceCount;wrapScreen=wrapObjects=1;surfaceCount=0;
 uint32 palette[8][256];for(int b=0;b<8;b++)for(int c=0;c<256;c++){palette[b][c]=RSDK.GetPaletteEntry(b,c);RSDK.SetPaletteEntry(b,c,0xFF00FF);}
 EntityItemBox*m=createDesktopMonitor(ITEMBOX_RING,200,200);SceneInfo->entity=(Entity*)m;clearFrame();ItemBox_Draw();int opaqueBlack=0,monitorPixels=0;for(int y=180;y<218;y++)for(int x=180;x<220;x++){int n=y*ScreenInfo->pitch+x;monitorPixels+=ScreenInfo->frameBuffer[n]!=0xF81F;opaqueBlack+=ScreenInfo->frameBuffer[n]==0&&(compositePixel(n,0)>>24)==255;}
 int screenHoles=0;for(int y=188;y<202;y++)for(int x=191;x<209;x++){int n=y*ScreenInfo->pitch+x;screenHoles+=(compositePixel(n,ScreenInfo->frameBuffer[n])>>24)!=255;}
 EntityCheckerBall*ball=CREATE_ENTITY(CheckerBall,NULL,fixed(400),fixed(200));SceneInfo->entity=(Entity*)ball;clearFrame();CheckerBall_Draw();int ballPixels=0;for(int y=172;y<228;y++)for(int x=372;x<428;x++)ballPixels+=ScreenInfo->frameBuffer[y*ScreenInfo->pitch+x]!=0xF81F;
 ball->position=(Vector2){fixed(worldW-2),fixed(200)};ball->velocity=(Vector2){fixed(8),0};Desktop_BallMove(ball);int wraps=ball->position.x>fixed(worldW)&&ball->velocity.x>0;desktopObjectFeatures();wraps&=ball->position.x<fixed(16)&&ball->velocity.x>0&&ball->roundedPos.x==ball->position.x;
 ball->position.x=fixed(2);ball->velocity.x=-fixed(8);Desktop_BallMove(ball);desktopObjectFeatures();wraps&=ball->position.x>fixed(worldW-16)&&ball->velocity.x<0;
 wrapObjects=0;ball->position.x=fixed(worldW-2);ball->velocity.x=fixed(8);Desktop_BallMove(ball);int bounded=ball->position.x<=fixed(worldW-22)&&!ball->velocity.x;
 for(int b=0;b<8;b++)for(int c=0;c<256;c++)RSDK.SetPaletteEntry(b,c,palette[b][c]);wrapScreen=oldWrap;wrapObjects=oldObjects;surfaceCount=oldSurfaces;SceneInfo->entity=saved;clearItems();resetPlayer();if(scope)scope(0);
 char line[220];snprintf(line,sizeof(line),"OBJECT VISUAL27 passed=%d nativeMonitorPixels=%d opaqueBlackScreenPixels=%d checkerBallPixels=%d wrapsBothDirections=%d wrapOffBounds=%d monitorScreenHoles=%d",monitorPixels>0&&opaqueBlack>0&&!screenHoles&&ballPixels>0&&wraps&&bounded,monitorPixels,opaqueBlack,ballPixels,wraps,bounded,screenHoles);logLine(line);
}
