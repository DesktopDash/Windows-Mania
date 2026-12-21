static void settings11Checks(void){
 DesktopHUDPlacement saved[DESKTOP_PARTY_COUNT];memcpy(saved,hudPlacements,sizeof(saved));int oldSeparate=hudSeparate,oldDrag=hudDraggable,geometry=1,commands=1,persist=1;
 RECT work={-1920,-200,0,880};POINT expected[]={{-372,-188},{-1908,-188},{-372,652},{-1908,652}};
 hudDraggable=0;
 for(int slot=0;slot<DESKTOP_PARTY_COUNT;slot++)for(int corner=0;corner<4;corner++){DesktopHUDPlacement*p=&hudPlacements[slot];memset(p,0,sizeof(*p));p->corner=corner;POINT at=hudPlacementPoint(slot,work,360,216);geometry&=at.x==expected[corner].x&&at.y==expected[corner].y;}
 for(int slot=0;slot<DESKTOP_PARTY_COUNT;slot++){hudDraggable=1;hudPlacements[slot].x=-900;hudPlacements[slot].y=100;hudPlacements[slot].placed=1;POINT at=hudPlacementPoint(slot,work,360,216);geometry&=at.x==-900&&at.y==100;hudPlacements[slot].x=9999;hudPlacements[slot].y=-9999;at=hudPlacementPoint(slot,work,360,216);geometry&=at.x==-360&&at.y==-200;commands&=hudPlacementCommand(27112+slot*10)&&hudDraggable&&hudPlacements[slot].corner==2;}
 commands&=!hudPlacementCommand(27119);hudSeparate=0;commands&=hudPlacementCommand(27100)&&hudSeparate;
 char oldFile[MAX_PATH];snprintf(oldFile,sizeof(oldFile),"%s",settingsFile);snprintf(settingsFile,sizeof(settingsFile),".\\settings11-persistence.ini");int oldTest=testMode;testMode=0;
 for(int slot=0;slot<DESKTOP_PARTY_COUNT;slot++){DesktopHUDPlacement*p=&hudPlacements[slot];p->corner=slot%4;hudDraggable=1;p->placed=1;p->x=-900+slot*30;p->y=100+slot*30;snprintf(p->device,sizeof(p->device),"TEST%d",slot);hudPlacementSave(slot);}saveOption("HUDSeparate",1);testMode=oldTest;memset(hudPlacements,0,sizeof(hudPlacements));hudSeparate=0;hudPlacementLoad();persist&=hudSeparate;
 for(int slot=0;slot<DESKTOP_PARTY_COUNT;slot++){DesktopHUDPlacement*p=&hudPlacements[slot];persist&=p->corner==slot%4&&hudDraggable&&p->placed&&p->x==-900+slot*30&&p->y==100+slot*30;}
 DeleteFileA(settingsFile);snprintf(settingsFile,sizeof(settingsFile),"%s",oldFile);memcpy(hudPlacements,saved,sizeof(saved));hudSeparate=oldSeparate;hudDraggable=oldDrag;
 char line[180];snprintf(line,sizeof(line),"SETTINGS11 HUD passed=%d negativeMonitorCorners=%d dragClamp=%d menuRouting=%d savedReload=%d slots=%d",geometry&&commands&&persist,geometry,geometry,commands,persist,DESKTOP_PARTY_COUNT);logLine(line);
}
static void bossKeep11Checks(void){
 int oldKeep=keepBossesAfterDeath,ok=1;removeBosses();removeOpponent();setBuddy(0);resetPlayer();int kinds[]={1,2,3,18,20,29,30};
 for(int n=0;n<7;n++){int kind=kinds[n];startBoss(kind,0);int root=boss.root,cls=root>=0?RSDK_GET_ENTITY_GEN(root)->classID:0;keepBossesAfterDeath=1;bossPlayerDied();int retained=boss.kind==kind&&boss.root==root&&bossRetainedDeath&&(!cls||RSDK_GET_ENTITY_GEN(root)->classID==cls);resetPlayer();bossKeptRespawn(player());int returned=!bossRetainedDeath&&boss.kind==kind&&player()->state==Player_State_Air&&player()->position.y<fixed(worldH)&&!player()->deathType;keepBossesAfterDeath=0;bossPlayerDied();int cleared=!boss.kind&&!bossRetainedDeath;ok&=retained&&returned&&cleared;char line[150];snprintf(line,sizeof(line),"SETTINGS11 BOSS case passed=%d kind=%d retained=%d respawn=%d defaultClears=%d",retained&&returned&&cleared,kind,retained,returned,cleared);logLine(line);}
 resetPlayer();setBuddy(ID_TAILS);buddyManual=1;startBoss(1,0);coopCollect();keepBossesAfterDeath=1;player()->deathType=PLAYER_DEATH_DIE_USESFX;coopDeath(player());int survivor=boss.kind==1&&coopActive;EntityPlayer*b=RSDK_GET_ENTITY(1,Player);b->deathType=PLAYER_DEATH_DIE_USESFX;coopDeath(b);coopTick();int allDown=boss.kind==1&&bossRetainedDeath&&respawnTimer>0;resetPlayer();bossKeptRespawn(player());int revived=!bossRetainedDeath&&!player()->deathType&&boss.kind==1;ok&=survivor&&allDown&&revived;
 char line[180];snprintf(line,sizeof(line),"SETTINGS11 BOSS passed=%d survivorUnchanged=%d fullPartyRetained=%d respawnReady=%d",ok,survivor,allDown,revived);logLine(line);removeBosses();setBuddy(0);buddyManual=0;respawnTimer=gameOver=0;keepBossesAfterDeath=oldKeep;resetPlayer();
}
static void windowMotion11Checks(void){
 int oldOption=draggedWindowsPushPlayers,oldSolid=windowCollision,ok=1;EntityPlayer*p=player(),saved=*p;HWND oldStanding=standingWindow;standingWindow=NULL;windowCollision=draggedWindowsPushPlayers=1;
 Surface s={0};s.h=(HWND)(INT_PTR)123;s.motion=1;s.oldL=100;s.oldR=200;s.oldT=100;s.oldB=250;s.l=150;s.rgt=250;s.t=100;s.b=250;
 p->position=(Vector2){fixed(225),fixed(180)};ok&=windowMotionPush(p,&s,-10,-20,10,20)&&p->position.x==fixed(260);
 p->position=(Vector2){fixed(225),fixed(180)};draggedWindowsPushPlayers=0;ok&=!windowMotionPush(p,&s,-10,-20,10,20)&&p->position.x==fixed(225);draggedWindowsPushPlayers=1;
 s.oldL=250;s.oldR=350;s.l=180;s.rgt=280;p->position=(Vector2){fixed(220),fixed(180)};ok&=windowMotionPush(p,&s,-10,-20,10,20)&&p->position.x==fixed(170);
 s.oldL=s.l=100;s.oldR=s.rgt=300;s.oldT=250;s.t=150;s.oldB=300;s.b=200;p->position=(Vector2){fixed(200),fixed(200)};ok&=windowMotionPush(p,&s,-10,-20,10,20)&&p->position.y==fixed(130);
 s.oldT=50;s.t=100;s.oldB=100;s.b=150;p->position=(Vector2){fixed(200),fixed(130)};ok&=windowMotionPush(p,&s,-10,-20,10,20)&&p->position.y==fixed(170);
 // A window first appearing around an actor is not mistaken for a drag.
 s.motion=0;p->position=(Vector2){fixed(200),fixed(130)};ok&=!windowMotionPush(p,&s,-10,-20,10,20);
 *p=saved;standingWindow=oldStanding;draggedWindowsPushPlayers=oldOption;windowCollision=oldSolid;char line[140];snprintf(line,sizeof(line),"SETTINGS11 WINDOW passed=%d sidesAndVertical=%d disabledUnchanged=%d newWindowIgnored=%d",ok,ok,ok,ok);logLine(line);
}
static int bossKeep11FlowKind,bossKeep11FlowRoot,bossKeep11FlowAge;
static int bossKeep11NativeKind,bossKeep11NativePhase,bossKeep11NativeAge,bossKeep11NativeReturns;
static NativeBossBridge*bossKeep11NativeBridge;
static void bossKeep11Native(int kind){removeBosses();removeOpponent();setBuddy(0);resetPlayer();keepBossesAfterDeath=1;startBoss(kind,0);bossKeep11NativeKind=kind;bossKeep11NativeBridge=nativeBossParent;bossKeep11NativeAge=bossKeep11NativePhase=bossKeep11NativeReturns=0;}
static void bossKeep11Flow(int kind){removeBosses();removeOpponent();setBuddy(0);resetPlayer();keepBossesAfterDeath=1;startBoss(CLAMP(kind,1,30),0);bossKeep11FlowKind=boss.kind;bossKeep11FlowRoot=boss.root;bossKeep11FlowAge=0;player()->rings=0;player()->deathType=PLAYER_DEATH_DIE_USESFX;beginDeath();}
static void bossKeep11Observe(void){
 if(bossKeep11NativeKind){bossKeep11NativeAge++;NativeBossBridge*b=nativeBossParent;int fail=!b||b!=bossKeep11NativeBridge||boss.kind!=bossKeep11NativeKind||bossKeep11NativeAge>900;
  if(!fail&&b->ready&&b->age>30){if(!bossKeep11NativePhase){b->command=10;bossKeep11NativePhase=1;}else if(bossKeep11NativePhase==1&&b->players[0].dead)bossKeep11NativePhase=2;else if(bossKeep11NativePhase==2&&!b->players[0].dead){bossKeep11NativeReturns++;bossKeep11NativePhase=0;}}
  if(fail||bossKeep11NativeReturns==2){char line[180];snprintf(line,sizeof(line),"SETTINGS11 NATIVEFLOW passed=%d kind=%d returns=%d sameWorker=%d age=%d",!fail&&bossKeep11NativeReturns==2,bossKeep11NativeKind,bossKeep11NativeReturns,b==bossKeep11NativeBridge,bossKeep11NativeAge);logLine(line);bossKeep11NativeKind=0;keepBossesAfterDeath=0;removeBosses();resetPlayer();}
 }
 if(!bossKeep11FlowKind)return;bossKeep11FlowAge++;if(bossKeep11FlowAge<30)return;
 if((!respawnTimer&&!bossRetainedDeath)||bossKeep11FlowAge>480){EntityPlayer*p=player();int pass=boss.kind==bossKeep11FlowKind&&boss.root==bossKeep11FlowRoot&&!respawnTimer&&!bossRetainedDeath&&!p->deathType&&p->interaction&&p->visible&&p->position.y<fixed(worldH+32);char line[160];snprintf(line,sizeof(line),"SETTINGS11 FLOW passed=%d kind=%d age=%d position=%d,%d respawn=%d",pass,bossKeep11FlowKind,bossKeep11FlowAge,p->position.x>>16,p->position.y>>16,respawnTimer);logLine(line);bossKeep11FlowKind=0;keepBossesAfterDeath=0;removeBosses();resetPlayer();}
}
static void hud11NativeChecks(void){
 if(!testNativePresentation)return;int oldShow=showStats,oldSeparate=hudSeparate;DesktopHUDPlacement saved[DESKTOP_PARTY_COUNT];memcpy(saved,hudPlacements,sizeof(saved));setBuddy(ID_TAILS);buddyManual=1;showStats=hudSeparate=1;
 memset(hudPlacements,0,sizeof(hudPlacements));hudPlacements[0].corner=1;hudPlacements[1].corner=2;int oldTest=testMode;testMode=0;presentHUD();testMode=oldTest;RECT first={0},second={0};GetWindowRect(hudPartyWindows[0],&first);GetWindowRect(hudPartyWindows[1],&second);POINT expected=hudPlacementPoint(1,hudWorkArea(1),hudPixelW,(int)(96*hudScale));int separated=IsWindowVisible(hudPartyWindows[0])&&IsWindowVisible(hudPartyWindows[1])&&second.left==expected.x+testDisplayOffsetX&&second.top==expected.y;
 hudSeparate=0;testMode=0;presentHUD();testMode=oldTest;int combined=IsWindowVisible(hudPartyWindows[0])&&!IsWindowVisible(hudPartyWindows[1]);hudShowAll(0);int hidden=!IsWindowVisible(hudPartyWindows[0])&&!IsWindowVisible(hudPartyWindows[1]);
 char line[160];snprintf(line,sizeof(line),"SETTINGS11 HUDWINDOWS passed=%d separate=%d combined=%d hideAll=%d first=%ld,%ld second=%ld,%ld",separated&&combined&&hidden,separated,combined,hidden,first.left,first.top,second.left,second.top);logLine(line);
 memcpy(hudPlacements,saved,sizeof(saved));hudSeparate=oldSeparate;showStats=oldShow;setBuddy(0);buddyManual=0;hudShowAll(oldShow);presentationOrderDirty=1;
}
