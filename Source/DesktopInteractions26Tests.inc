static int placement26Animation,placement26Facing;
static void placement26Draw(Animator*a,Vector2*p,bool32 relative){placement26Animation=a->animationID;placement26Facing=SceneInfo->entity->direction;}
static int32(*death26OriginalSound)(uint16,int32,int32);
static int death26Active,death26Frames,death26Y,death26Down,death26SoundCount,death26HurtCount,death26Restored;
static int32 death26Sound(uint16 id,int32 loop,int32 priority){if(Water&&id==Water->sfxDrown)death26SoundCount++;if(Player&&id==Player->sfxHurt)death26HurtCount++;return death26OriginalSound(id,loop,priority);}
static void death26Fixture(void){
 removeBosses();removeOpponent();setBuddy(0);clearItems();editorClearAll();builderWaterRelease();resetPlayer();
 death26Frames=death26SoundCount=death26HurtCount=death26Restored=0;death26Down=1;
 editorWaterCreate(200,200,128,128,6);builderWaterTick();void(*refresh)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestRefreshEntities");if(refresh)refresh();
 EntityPlayer*p=player();p->position=(Vector2){fixed(250),fixed(250)};p->velocity=(Vector2){0,0};p->state=Player_State_Air;p->onGround=false;p->shield=SHIELD_NONE;p->underwater=0;p->deathType=0;builderWaterTick();p->drownTimer=1799;
 death26OriginalSound=RSDK.PlaySfx;RSDK.PlaySfx=death26Sound;death26Y=p->position.y;death26Active=1;
}
static void death26Observe(void){
 if(!death26Active)return;EntityPlayer*p=player();
 if(respawnTimer){death26Frames++;death26Down&=p->animator.animationID==ANI_DROWN&&p->velocity.y>=0&&p->position.y>=death26Y&&!p->velocity.x&&!p->interaction&&p->gravityStrength==0x1000;death26Y=p->position.y;}
 else if(death26Frames)death26Restored|=p->interaction&&!p->underwater&&p->gravityStrength!=0x1000&&p->animator.animationID!=ANI_DROWN;
}
static void death26Report(void){
 if(!death26Active){logLine("DROWN26 passed=0 missingFixture=1");return;}
 RSDK.PlaySfx=death26OriginalSound;death26Active=0;char line[220];snprintf(line,sizeof(line),"DROWN26 passed=%d nativeCountdownToRespawn=1 frames=%d noUpwardLaunch=%d drownSound=%d hurtSound=%d normalPhysicsRestored=%d",death26Frames>=100&&death26Down&&death26SoundCount==1&&!death26HurtCount&&death26Restored,death26Frames,death26Down,death26SoundCount,death26HurtCount,death26Restored);logLine(line);builderWaterRelease();editorClearAll();resetPlayer();
}
static void interactions26Checks(void){
 if(!testMode)return;
 removeBosses();removeOpponent();setBuddy(0);clearItems();editorClearAll();resetPlayer();
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;int oldID=DebugMode->itemID,oldType=DebugMode->itemType,oldActive=DebugMode->debugActive,oldEditor=editorMode;
 int monitors=1,rotation=1,cases=0;void(*draw)(Animator*,Vector2*,bool32)=RSDK.DrawSprite;
 EntityDebugMode cursor={0};cursor.classID=DebugMode->classID;cursor.drawFX=FX_FLIP;cursor.position=(Vector2){fixed(400),fixed(240)};DebugMode->debugActive=1;editorMode=0;
 for(int item=0;item<DebugMode->itemCount;item++){
  int cls=DebugMode->classIDs[item];if(cls!=ItemBox->classID&&cls!=Spring->classID&&cls!=Spikes->classID)continue;
  int count=cls==ItemBox->classID?ITEMBOX_COUNT:cls==Spring->classID?6:4;
  for(int face=0;face<2;face++)for(int v=0;v<count;v++)for(int turn=0;turn<(cls==ItemBox->classID?1:4);turn++){
   clearItems();cursor.direction=face;SceneInfo->entity=(Entity*)&cursor;SceneInfo->entitySlot=0;DebugMode->itemID=item;DebugMode->itemType=v;debugRotationItem=item;debugRotationVariant=v;debugRotationTurns=turn;
   RSDK.DrawSprite=placement26Draw;StateMachine_Run(DebugMode->draw[item]);RSDK.DrawSprite=draw;desktopSpawnAllowed();desktopDebugSpawn(item);
   Entity*e=NULL;for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++)if(RSDK_GET_ENTITY_GEN(slot)->classID==cls){e=RSDK_GET_ENTITY_GEN(slot);break;}
   int ok=e&&e->direction==placement26Facing;
   if(cls==ItemBox->classID)monitors&=ok&&e->direction==0&&((EntityItemBox*)e)->type==v;
   else if(cls==Spring->classID){EntitySpring*s=(void*)e;Vector2 base=v<2?(Vector2){0,-1}:v<4?(Vector2){face?-1:1,0}:(Vector2){face?-1:1,-1};base=quarterVector(base,turn);rotation&=ok&&s->animator.animationID==placement26Animation&&(!base.x?!s->velocity.x:base.x<0?s->velocity.x<0:s->velocity.x>0)&&(!base.y?!s->velocity.y:base.y<0?s->velocity.y<0:s->velocity.y>0);}
   else {EntitySpikes*s=(void*)e;const int sides[]={C_TOP,C_BOTTOM,C_RIGHT,C_LEFT};int type=debugSpikeOrientation(v,face);rotation&=ok&&placement26Animation==(type>>1)&&s->type==sides[type];}
   cases++;
  }
 }
 RSDK.DrawSprite=draw;SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;debugRotationItem=-1;debugRotationTurns=0;DebugMode->debugActive=oldActive;editorMode=oldEditor;clearItems();resetPlayer();
 int deathsOK=1;const int chars[]={ID_SONIC,ID_TAILS,ID_KNUCKLES,ID_MIGHTY,ID_RAY};
 EntityPlayer base=*player();for(int c=0;c<5;c++)for(int type=0;type<3;type++){EntityPlayer*p=player();*p=base;p->characterID=chars[c];p->deathType=type==2?PLAYER_DEATH_DROWN:type?PLAYER_DEATH_DIE_NOSFX:PLAYER_DEATH_DIE_USESFX;p->underwater=200;p->drownTimer=1800;desktopDeathPresentation(p);deathsOK&=p->animator.animationID==(type==2?ANI_DROWN:ANI_DIE)&&p->velocity.y==(type==2?0:-0x68000)&&!p->interaction&&!p->underwater&&!p->deathType;int y=p->position.y;desktopDeathMotion(p);deathsOK&=p->position.y-y==p->velocity.y&&(type!=2||p->velocity.y==0x1000);}
 NativeBossBridge*bridge=calloc(1,sizeof(NativeBossBridge));if(bridge){NativeBossBridge*previous=nativeBossChild;int age=nativeBossDeathAge[0];nativeBossChild=bridge;for(int type=0;type<2;type++){*player()=base;player()->deathType=type?PLAYER_DEATH_DROWN:PLAYER_DEATH_DIE_USESFX;nativeBossDeathAge[0]=0;nativeBossDeath(player(),0);deathsOK&=player()->animator.animationID==(type?ANI_DROWN:ANI_DIE)&&player()->velocity.y==(type?0:-0x68000)&&!Player_CheckValidState(player());}nativeBossChild=previous;nativeBossDeathAge[0]=age;free(bridge);}else deathsOK=0;
 *player()=base;resetPlayer();player()->deathType=PLAYER_DEATH_DROWN;beginDeath();deathsOK&=respawnTimer==120&&player()->animator.animationID==ANI_DROWN;resetPlayer();
 int savedActive=DebugMode->debugActive,savedSelection=testSelectionKey,savedSelectionFrames=testSelectionFrames;DebugMode->debugActive=1;testSelectionKey='A';testSelectionFrames=2;oldKeys['A']=1;InputState held={0};ULONGLONG now=GetTickCount64();selectionStart['A']=now-1100;selectionLast['A']=now-40;key(&held,'A',1);int scrolling=!held.press;selectionStart['A']=now-3100;selectionLast['A']=now-40;key(&held,'A',1);scrolling&=held.press;selectionStart['A']=selectionLast['A']=0;oldKeys['A']=0;testSelectionKey=savedSelection;testSelectionFrames=savedSelectionFrames;DebugMode->debugActive=savedActive;
 int oldAct=editorAct,oldWhole=editorWholeSection;editorSelectAct(0);editorWholeSection=0;editorCategory=6;editorPlace(6,0,220,300);
 uint8*a=malloc(editorBytes),*b=malloc(editorBytes);int redo=a&&b;
 if(a&&b){memcpy(a,editorData(),editorBytes);editorPlace(8,6,430,260);memcpy(b,editorData(),editorBytes);editorUndoLast();redo&=!memcmp(a,editorData(),editorBytes)&&editorRedoCount==1;editorRedoLast();redo&=!memcmp(b,editorData(),editorBytes)&&!editorRedoCount;editorUndoLast();editorPlace(6,0,550,300);redo&=!editorRedoCount;editorClearAll();editorPlace(3,0,220,300);int slot=editorUndoSlots[0];redo&=slot>=0;editorUndoLast();redo&=editorRedoProps[0].category==3;editorRedoLast();slot=editorUndoSlots[0];redo&=slot>=0&&RSDK_GET_ENTITY_GEN(slot)->classID==Bridge->classID;editorUndoLast();editorRedoLast();redo&=editorUndoCount==1;}
 free(a);free(b);editorClearAll();builderWaterRelease();builderWaterBind();
 int still=editorWaterCreate(180,200,128,128,6),waves=editorWaterCreate(308,200,128,128,7);builderWaterTick();
 int water=still&&waves&&builderWaterPoint(220,240)==4&&builderWaterPoint(350,240)==4&&builderWaterNativeCount==2&&builderChemicalWaterColor&&builderChemicalWaterColor()!=0;
 void(*scope)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestDrawScope");if(scope)scope(1);clearFrame();builderWaterPreview(244,264,6);int index=240*ScreenInfo->pitch+220;water&=(compositePixels[index]>>24)==96;if(scope)scope(0);
 editorUndoCount=editorRedoCount=0;editorClearAll();editorSelectAct(oldAct);editorWholeSection=oldWhole;builderWaterRelease();resetPlayer();DebugMode->itemID=oldID;DebugMode->itemType=oldType;
 HMENU menu=buildSettingsMenu(),building=NULL;for(int n=0;n<GetMenuItemCount(menu);n++){char label[80];GetMenuStringA(menu,n,label,sizeof(label),MF_BYPOSITION);if(!strcmp(label,"Level building"))building=GetSubMenu(menu,n);}
 int organized=building!=NULL;if(building){char first[80],second[80];GetMenuStringA(building,0,first,sizeof(first),MF_BYPOSITION);GetMenuStringA(building,1,second,sizeof(second),MF_BYPOSITION);organized&=!strcmp(first,"Normal level builder")&&!strcmp(second,"Simple level builder")&&(GetMenuState(building,2,MF_BYPOSITION)&MF_SEPARATOR);int undo=0,redoEntry=0;for(int n=3;n<GetMenuItemCount(building);n++){undo|=GetMenuItemID(building,n)==28;redoEntry|=GetMenuItemID(building,n)==25530;}organized&=undo&&redoEntry;}
 DestroyMenu(menu);char line[250];snprintf(line,sizeof(line),"INTERACTIONS26 passed=%d cases=%d uprightMonitors=%d rotatedPreviewAndPhysics=%d nativeDeaths=%d undoRedo=%d purpleWater=%d organizedMenus=%d fasterHeldScroll=%d",monitors&&rotation&&deathsOK&&redo&&water&&organized&&scrolling,cases,monitors,rotation,deathsOK,redo,water,organized,scrolling);logLine(line);
}
