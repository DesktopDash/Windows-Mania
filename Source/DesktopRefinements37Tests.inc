static int edge37Active,edge37Age,edge37Mode,edge37Side,edge37Goal,edge37Captured,edge37Climbed,edge37Jump,edge37CaptureY,edge37Rise,edge37AfterDisable,edge37Released,edge37OldEdge,edge37OldWindow,edge37OldWrap;
static void edge37Start(int side,int wrap,int mode){
 if(autoActive())autoSet(0);clearItems();editorClearAll();removeBosses();resetPlayer();
 edge37OldEdge=knucklesEdgeClimb;edge37OldWindow=knucklesClimb;edge37OldWrap=wrapScreen;
 knucklesEdgeClimb=mode!=0;knucklesClimb=0;wrapScreen=wrap;editorWorld(worldW,wrapScreen);
 autoCount=3;autoCharacters[0]=ID_SONIC;autoCharacters[1]=ID_TAILS;autoCharacters[2]=ID_KNUCKLES;autoSet(1);
 for(int n=0;n<2;n++)autoActors[n].resumeUntil=frames+2000;
 EntityPlayer*p=RSDK_GET_ENTITY(2,Player);RSDK.SetSpriteAnimation(p->aniFrames,ANI_IDLE,&p->animator,true,0);Hitbox*h=Player_GetHitbox(p);
 p->position=(Vector2){fixed(side>0?worldW-140:140),fixed(worldH-h->bottom)};p->velocity=(Vector2){0,0};p->groundVel=0;p->state=Player_State_Ground;p->onGround=true;p->direction=side>0?FLIP_NONE:FLIP_X;
 AutoRoamer*a=&autoActors[2];a->nextEdge=frames;a->nextRun=a->nextHop=a->nextRest=a->nextSocial=a->nextAbility=frames+2000;a->nextDecision=frames;a->goal=AUTO_WANDER;a->x=worldW/2;a->y=worldH-20;a->until=frames+2000;
 edge37Mode=mode;edge37Side=side;edge37Active=1;edge37Age=edge37Goal=edge37Captured=edge37Climbed=edge37Jump=edge37Rise=edge37AfterDisable=edge37Released=0;logLine("EDGE37 started");
}
static void edge37Observe(void){
 if(!edge37Active)return;edge37Age++;EntityPlayer*p=RSDK_GET_ENTITY(2,Player);AutoRoamer*a=&autoActors[2];DesktopClimbContext c=characterClimbs[2];edge37Goal|=a->goal==AUTO_EDGE;
 if(c.active&&c.edge==edge37Side&&p->state==Player_State_KnuxWallClimb){if(!edge37Captured)edge37CaptureY=p->position.y>>16;edge37Captured=1;edge37Climbed++;edge37Rise=MAX(edge37Rise,edge37CaptureY-(p->position.y>>16));if(edge37Mode==2&&edge37Climbed==30)knucklesEdgeClimb=0;}
 if(edge37Captured&&!c.active&&p->state==Player_State_Air&&(edge37Side>0?p->velocity.x<0:p->velocity.x>0))edge37Jump=1;
 if(edge37Mode==2&&edge37Captured&&!knucklesEdgeClimb){edge37AfterDisable++;edge37Released|=!c.active&&p->state!=Player_State_KnuxWallClimb;}
 if(edge37Age%120==0){char line[160];snprintf(line,sizeof(line),"EDGE37 trace age=%d mode=%d goal=%d pos=%d,%d climb=%d edge=%d captured=%d rise=%d",edge37Age,edge37Mode,a->goal,p->position.x>>16,p->position.y>>16,c.active,c.edge,edge37Captured,edge37Rise);logLine(line);}
 if(edge37Age>=600){int ok=edge37Mode==0?!edge37Goal&&!edge37Captured:edge37Mode==2?edge37Captured&&edge37Released&&edge37AfterDisable>30:edge37Goal&&edge37Captured&&edge37Rise>=80&&edge37Jump;char line[200];snprintf(line,sizeof(line),"EDGE37 passed=%d slot=2 wrap=%d side=%d mode=%d planned=%d captured=%d nativeRise=%d jumpAway=%d disabledRelease=%d",ok,wrapScreen,edge37Side,edge37Mode,edge37Goal,edge37Captured,edge37Rise,edge37Jump,edge37Released);logLine(line);edge37Active=0;autoSet(0);knucklesEdgeClimb=edge37OldEdge;knucklesClimb=edge37OldWindow;wrapScreen=edge37OldWrap;editorWorld(worldW,wrapScreen);}
}
static void rock37Checks(void){
 int groups=0,ordered=1,staticCount=0;for(int n=0;n<DebugMode->itemCount;n++)if(nativePlatformDebugZone[n]==1&&nativePlatformDebugKind[n]%32==PLATFORM_PUSH){groups++;int count=nativePlatformSelectionCount(0,nativePlatformDebugKind[n]);for(int v=0;v<count;v++){int selected=nativePlatformSelection(0,nativePlatformDebugKind[n],v);NativePlatformVariant*p=&nativePlatformZones[0].variants[selected];if(v==0)ordered&=p->info[4]==PLATFORM_PUSH&&!p->frozen;staticCount+=p->info[4]==PLATFORM_FIXED;char label[160],line[220];nativePlatformLabel(n,v,label,sizeof(label));snprintf(line,sizeof(line),"ROCK37 variant=%d type=%d frame=%d caption=%s",v,p->info[4],p->frame,label);logLine(line);}}
 char line[120];snprintf(line,sizeof(line),"ROCK37 passed=%d groups=%d pushableFirst=%d staticVariants=%d",groups==1&&ordered&&staticCount>0,groups,ordered,staticCount);logLine(line);
}
static int ray37Active,ray37Age,ray37Up,ray37Down,ray37Cycles,ray37Speed,ray37Ticks,ray37Pictures;
static void ray37NaturalStart(void){
 if(autoActive())autoSet(0);clearItems();editorClearAll();removeBosses();resetPlayer();autoCount=1;autoCharacters[0]=ID_RAY;autoSet(1);
 EntityPlayer*p=player();Hitbox*h=Player_GetHitbox(p);p->position=(Vector2){fixed(200),fixed(worldH-h->bottom)};p->state=Player_State_Ground;p->onGround=true;p->velocity=(Vector2){0,0};p->groundVel=0;
 ray37Active=1;ray37Age=ray37Up=ray37Down=ray37Cycles=ray37Speed=ray37Ticks=ray37Pictures=0;logLine("RAY37 natural started");
}
static void ray37NaturalObserve(void){
 if(!ray37Active)return;ray37Age++;EntityPlayer*p=player();AutoRoamer*a=&autoActors[0];
 if(p->state==Player_State_RayGlide){ray37Ticks++;ray37Up|=p->velocity.y<-fixed(2);ray37Down|=p->velocity.y>fixed(3);ray37Cycles=MAX(ray37Cycles,a->rayCycles);ray37Speed=MAX(ray37Speed,abs(p->velocity.x));int picture=p->velocity.y>fixed(3)?1:p->velocity.y<-fixed(2)&&a->rayCycles>0?2:0;if(picture&&!(ray37Pictures&picture)){ray37Pictures|=picture;woodrowRecordIndex=picture-1;woodrowRecordRemaining=1;spzRecordMode=1;spzPictureDelay=0;}}
 if(ray37Age>=1800){char line[180];snprintf(line,sizeof(line),"RAY37 passed=%d naturalDecision=1 glideTicks=%d up=%d down=%d cycles=%d maxSpeed=%d",ray37Ticks>=180&&ray37Up&&ray37Down&&ray37Cycles>=2&&ray37Speed>fixed(6),ray37Ticks,ray37Up,ray37Down,ray37Cycles,ray37Speed);logLine(line);ray37Active=0;autoSet(0);}
}
static void climb37ContextChecks(void){
 if(autoActive())autoSet(0);clearItems();editorClearAll();removeBosses();resetPlayer();autoCount=5;for(int n=0;n<5;n++)autoCharacters[n]=ID_KNUCKLES;autoSet(1);
 int oldEdge=knucklesEdgeClimb,oldWindow=knucklesClimb,oldWrap=wrapScreen;knucklesEdgeClimb=1;knucklesClimb=0;surfaceCount=0;int passed=0;
 for(int wrap=0;wrap<2;wrap++)for(int slot=0;slot<5;slot++)for(int side=-1;side<=1;side+=2){wrapScreen=wrap;EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);p->stateInput=StateMachine_None;p->deathType=0;p->onGround=false;p->position=(Vector2){fixed(side>0?worldW-15:15),fixed(300)};p->velocity=(Vector2){fixed(side*6),0};p->state=side>0?Player_State_KnuxGlideRight:Player_State_KnuxGlideLeft;p->direction=side>0?FLIP_NONE:FLIP_X;p->nextAirState=p->nextGroundState=StateMachine_None;Hitbox outer={-10,-16,10,20},inner={-8,-14,8,16};Desktop_Move(p,&outer,&inner);int y=p->position.y;p->up=true;p->down=p->jumpPress=false;for(int tick=0;tick<40;tick++)auditUpdate((Entity*)p,Player_Update);DesktopClimbContext c=slot?characterClimbs[slot]:climbRead();int held=c.active&&c.edge==side&&p->state==Player_State_KnuxWallClimb&&p->position.y<y-fixed(30);p->up=false;p->jumpPress=true;auditUpdate((Entity*)p,Player_Update);p->jumpPress=false;auditUpdate((Entity*)p,Player_Update);c=slot?characterClimbs[slot]:climbRead();passed+=held&&!c.active&&p->state==Player_State_Air&&(side>0?p->velocity.x<0:p->velocity.x>0);}
 autoSet(0);knucklesEdgeClimb=oldEdge;knucklesClimb=oldWindow;wrapScreen=oldWrap;char line[100];snprintf(line,sizeof(line),"CLIMB37 passed=%d nativeSlotCases=%d/20 independentActorContexts=1",passed==20,passed);logLine(line);
}
static void climb37SwapChecks(void){
 if(autoActive())autoSet(0);clearItems();removeBosses();resetPlayer();autoCount=5;for(int n=0;n<5;n++)autoCharacters[n]=ID_KNUCKLES;autoSet(1);
 for(int n=0;n<5;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);p->state=Player_State_KnuxWallClimb;p->onGround=false;p->visible=true;p->position=(Vector2){fixed(worldW-12),fixed(300)};DesktopClimbContext c={1,1,NULL,1};if(n)characterClimbs[n]=c;else climbWrite(c);}
 Desktop_RandomMonitor(player());int changed=0,detached=0;for(int n=0;n<5;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);if(p->characterID==ID_KNUCKLES)continue;changed++;DesktopClimbContext c=n?characterClimbs[n]:climbRead();int clean=!c.active;p->stateInput=StateMachine_None;auditUpdate((Entity*)p,Player_Update);detached+=clean&&p->state==Player_State_Air;}
 autoSet(0);clearItems();char line[110];snprintf(line,sizeof(line),"SWAP37 passed=%d nativeCharacterChanges=%d detachedClimbContexts=%d",changed>=4&&changed==detached,changed,detached);logLine(line);
}
