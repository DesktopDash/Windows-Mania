static void properties35Checks(void){
 if(autoActive())autoSet(0);removeBosses();clearItems();editorClearAll();resetPlayer();
 EntityPlayer*p=player(),original=*p;Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)p;
 DesktopDisplay displays[DESKTOP_DISPLAY_LIMIT];memcpy(displays,desktopDisplays,sizeof(displays));int displayCount=desktopDisplayCount;
 desktopDisplayCount=1;memset(desktopDisplays,0,sizeof(desktopDisplays));desktopDisplays[0].rect=(RECT){originX,originY,originX+physicalW,originY+physicalH};desktopDisplays[0].floor=1;
 surfaceCount=1;Surface*s=&surfaces[0];memset(s,0,sizeof(*s));s->h=(HWND)1234;s->l=260;s->rgt=500;s->t=worldH-200;s->b=worldH+100;
 int facing=0,safe=0,landed=0,ice=0,gradual=0,restored=0;int originalFrames=frames,oldPush=pushWindows;
 for(int ch=0;ch<5;ch++){
  *p=original;Player_ChangeCharacter(p,1<<ch);Player_UpdatePhysicsState(p);RSDK.SetSpriteAnimation(p->aniFrames,ANI_IDLE,&p->animator,true,0);p->stateInput=StateMachine_None;EntityPlayer base=*p;
  for(int face=2;face<4;face++){
   *p=base;memset(dummyPlayerPhysics,0,sizeof(dummyPlayerPhysics));s->physics=5;Hitbox*h=Player_GetHitbox(p);p->position=(Vector2){fixed(face==2?s->l-h->right:s->rgt-h->left),fixed(worldH-h->bottom)};p->state=Player_State_Ground;p->onGround=true;p->jumpPress=false;p->left=p->right=false;p->direction=face==2?FLIP_NONE:FLIP_X;
   dummyPhysicsContact(p,s,face,0);dummyStickyState();facing+=p->direction==(face==2?FLIP_X:FLIP_NONE);p->jumpPress=true;dummyStickyState();p->jumpPress=false;int ok=1,ground=0;
   for(int tick=0;tick<40;tick++){h=Player_GetHitbox(p);if(!p->onGround)p->velocity.y+=p->gravityStrength;playerMove(p,h,h);RSDK.ProcessAnimation(&p->animator);Hitbox*now=Player_GetHitbox(p);ok&=p->position.y+fixed(now->bottom)<=fixed(worldH+1)&&!p->deathType;ground|=p->onGround;}
   safe+=ok;landed+=ground;
  }
  for(int direction=-1;direction<=1;direction+=2){
   *p=base;memset(dummyPlayerPhysics,0,sizeof(dummyPlayerPhysics));s->physics=3;s->t=worldH-80;s->b=worldH+100;Hitbox*h=Player_GetHitbox(p);p->position=(Vector2){fixed(350),fixed(s->t-h->bottom)};p->state=Player_State_Ground;p->onGround=true;p->left=direction>0;p->right=direction<0;p->groundVel=direction*0x48000;p->velocity.x=p->groundVel;p->skidding=0;int oldDec=p->deceleration,oldSkid=p->skidSpeed,first=0,turned=0;
   for(int tick=0;tick<120;tick++){dummyPhysicsBefore(p);Player_HandleGroundMovement();Player_HandleGroundAnimation();dummyPhysicsRestore(p);if(tick==0)first=p->direction==(direction>0?FLIP_X:FLIP_NONE)&&p->groundVel*direction>0&&!p->skidding;if(tick==19)ice+=first&&p->groundVel*direction>0;if(p->groundVel*direction<0)turned=1;restored+=p->deceleration==oldDec&&p->skidSpeed==oldSkid;}
   gradual+=turned;
  }
  s->t=worldH-200;
 }
 // Holding toward an actual bouncy dummy must not move the window or retrigger
 // impact audio on every collision frame.
 *p=original;memset(dummyPlayerPhysics,0,sizeof(dummyPlayerPhysics));POINT at={originX+400,originY+300};HWND tab=spawnDummyTab(at);RECT before,after;GetWindowRect(tab,&before);s->h=tab;s->physics=2;s->l=400;s->rgt=600;s->t=worldH-180;s->b=worldH+100;Hitbox*h=Player_GetHitbox(p);p->position=(Vector2){fixed(s->l-h->right-2),fixed(worldH-h->bottom)};p->onGround=true;p->state=Player_State_Ground;p->groundVel=fixed(4);p->right=true;p->left=false;pushWindows=1;int blocked=!dummySurfaceMayPush(p,s);
 for(int tick=0;tick<60;tick++){frames++;dummyPhysicsBefore(p);if(p->onGround)Player_State_Ground();else{Player_State_Air();p->velocity.y+=p->gravityStrength;}h=Player_GetHitbox(p);playerMove(p,h,h);RSDK.ProcessAnimation(&p->animator);}
 GetWindowRect(tab,&after);int bounceBack=blocked&&EqualRect(&before,&after)&&dummyPlayerPhysics[0].soundCount>=1&&dummyPlayerPhysics[0].soundCount<=2;
 // Even repeated forced contacts within the same short impact are deduplicated.
 dummyPlayerPhysics[0].soundCount=0;dummyPlayerPhysics[0].soundAfter=0;for(int n=0;n<12;n++){dummyPlayerPhysics[0].cooldown=0;dummyPhysicsContact(p,s,2,fixed(4));}int audio=dummyPlayerPhysics[0].soundCount==1;
 // A fresh window isolates the visual sample from queued side-impact messages.
 SendMessageA(tab,WM_CLOSE,0,0);tab=spawnDummyTab(at);SendMessageA(tab,WM_APP+562,8,200);Sleep(130);HRGN region=CreateRectRgn(0,0,1,1);int mask=GetWindowRgn(tab,region)!=ERROR&&!PtInRegion(region,200,10);Sleep(400);mask&=GetWindowRgn(tab,region)==ERROR;DeleteObject(region);SendMessageA(tab,WM_CLOSE,0,0);
 frames=originalFrames;pushWindows=oldPush;memcpy(desktopDisplays,displays,sizeof(displays));desktopDisplayCount=displayCount;*p=original;SceneInfo->entity=saved;surfaceCount=0;standingWindow=NULL;supportY=-1;memset(dummyPlayerPhysics,0,sizeof(dummyPlayerPhysics));resetPlayer();
 char line[260];snprintf(line,sizeof(line),"PROPERTIES35 passed=%d facing=%d/10 safeFloorRelease=%d/10 landed=%d/10 iceCountersteer=%d/10 gradualReverse=%d/10 restored=%d/1200 bouncyNoPush=%d audioDebounce=%d strongerMask=%d",facing==10&&safe==10&&landed==10&&ice==10&&gradual==10&&restored==1200&&bounceBack&&audio&&mask,facing,safe,landed,ice,gradual,restored,bounceBack,audio,mask);logLine(line);
}
