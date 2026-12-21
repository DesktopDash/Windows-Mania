// Test-only checks exercise native collision functions and the actual debug spawners.
static void clearItems(void);static int itemAuditQuiet;
static int itemAuditRaw(void){removeBosses();clearItems();resetPlayer();itemAuditQuiet=1;const char*folders[]={"GHZ","CPZ","SPZ1","SPZ2","FBZ","PSZ1","PSZ2","SSZ1","SSZ2","HCZ","MSZ","OOZ","LRZ1","LRZ2","MMZ","TMZ1","AIZ"};int n=0;for(int z=0;z<17;z++){char path[80];snprintf(path,sizeof(path),"%s/Platform.bin",folders[z]);uint16 frames=RSDK.LoadSpriteAnimation(path,SCOPE_STAGE);Animator a={0};RSDK.SetSpriteAnimation(frames,0,&a,true,0);int count=a.frameCount;for(int f=0;f<count;f++){EntityPlatform*q=CREATE_ENTITY(Platform,NULL,fixed(60+(n%14)*(worldW-120)/14),fixed(40+(n/14)*70));q->frameID=f;RSDK.SetSpriteAnimation(frames,0,&q->animator,true,f);q->stateCollide=Platform_Collision_None;q->active=ACTIVE_NORMAL;const SpriteFrame*frame=nativeSpriteFrame(&q->animator);char line[160];snprintf(line,sizeof(line),"RAWFRAME n=%d folder=%s frame=%d size=%d,%d",n,folders[z],f,frame?frame->width:0,frame?frame->height:0);logLine(line);n++;}}return 1;}
static int itemAuditLayout(int count){
 removeBosses();removeOpponent();setBuddy(0);resetPlayer();itemAuditQuiet=1;
 int index=-1;for(int i=0;i<DebugMode->itemCount;i++)if(DebugMode->classIDs[i]==Platform->classID&&platformModeAt(i)==0){index=i;break;}
 int columns=count>platformStyleCount?40:10;
 for(int n=0;n<count;n++){int style=n%platformStyleCount;spawnVariant(index,style,48+(n%columns)*(worldW-96)/columns,48+(n/columns)*(count>platformStyleCount?22:90));if(count<=platformStyleCount){char line[180];PlatformStyle*s=&platformStyles[style];snprintf(line,sizeof(line),"PLATFORMSTYLE index=%d zone=%s frame=%u collision=%d",style,s->zone,s->frame,s->collision);logLine(line);}}
 player()->blinkTimer=60000;return 1;
}
static int itemAuditCollision(void){
 removeBosses();removeOpponent();setBuddy(0);resetPlayer();Entity*save=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;EntityPlayer*p=player();int tested=0,contacts=0,damage=0,failed=0;
 int index[3]={-1,-1,-1};for(int i=0;i<DebugMode->itemCount;i++)if(DebugMode->classIDs[i]==Platform->classID)index[platformModeAt(i)]=i;
 for(int style=0;style<platformStyleCount;style++)for(int mode=0;mode<3;mode++){
  resetPlayer();p->rings=3;p->stateInput=StateMachine_None;p->interaction=true;p->blinkTimer=p->invincibleTimer=0;p->shield=SHIELD_NONE;p->superState=SUPERSTATE_NONE;
  spawnVariant(index[mode],style,worldW/2,worldH/2);EntityPlatform*q=NULL;for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++)if(RSDK_GET_ENTITY_GEN(n)->classID==Platform->classID)q=RSDK_GET_ENTITY(n,Platform);if(!q){failed++;continue;}
  const int collision=q->collision;int hazardous=collision==PLATFORM_C_HURT||collision==PLATFORM_C_SOLID_HURT_TOP||collision==PLATFORM_C_SOLID_HURT_BOTTOM||collision==PLATFORM_C_SOLID_HURT_SIDES;
  RSDK.SetSpriteAnimation(p->aniFrames,ANI_IDLE,&p->animator,true,0);Hitbox*pb=Player_GetHitbox(p);p->position=q->drawPos;p->velocity=(Vector2){0,fixed(1)};p->onGround=false;p->state=Player_State_Air;p->position.y+=fixed(q->hitbox.top-pb->bottom+1);
  if(collision==PLATFORM_C_HURT)p->position=q->drawPos;
  else if(collision==PLATFORM_C_SOLID_HURT_BOTTOM){p->position.y=q->drawPos.y+fixed(q->hitbox.bottom-pb->top-1);p->velocity.y=-fixed(1);}
  else if(collision==PLATFORM_C_SOLID_HURT_SIDES){p->position.y=q->drawPos.y;p->position.x=q->drawPos.x+fixed(q->hitbox.left-pb->right+1);p->velocity=(Vector2){fixed(1),0};}
  bossTestRefresh();SceneInfo->entity=(Entity*)q;SceneInfo->entitySlot=RSDK.GetEntitySlot(q);StateMachine_Run(q->stateCollide);int hit=p->state==Player_State_Hurt||p->rings<3;
  int supported=p->onGround;int expected=hazardous?hit:collision==PLATFORM_C_NONE?1:supported;
  tested++;contacts+=!hazardous&&supported;damage+=hazardous&&hit;
  if(!expected){char line[220];snprintf(line,sizeof(line),"PLATFORMFAIL style=%d zone=%s frame=%u mode=%d collision=%d hit=%d supported=%d box=%d,%d,%d,%d",style,platformStyles[style].zone,platformStyles[style].frame,mode,collision,hit,supported,q->hitbox.left,q->hitbox.top,q->hitbox.right,q->hitbox.bottom);logLine(line);failed++;}
  destroyEntity(q);
 }
 resetPlayer();SceneInfo->entity=save;SceneInfo->entitySlot=slot;char line[220];snprintf(line,sizeof(line),"ITEMCOLLISION styles=%d movementModes=3 tested=%d supports=%d damagingSpikeContacts=%d failures=%d",platformStyleCount,tested,contacts,damage,failed);logLine(line);return 1;
}
static int itemAuditPick(void){int checked=0,grabbable=0,priority=0;for(int n=0;n<itemPickCount;n++){RECT*r=&itemPickRects[n].rect;int slot=itemPickRects[n].slot;Entity*e=RSDK_GET_ENTITY_GEN(slot);if(e->classID!=Platform->classID)continue;checked++;int x=(r->left+r->right)/2,y=(r->top+r->bottom)/2;grabbable+=grabItemAt(x,y);dragItemSlot=-1;if(!priority){EntityPlayer*p=player();Vector2 old=p->position;p->position=(Vector2){fixed(x),fixed(y)};p->visible=true;p->alpha=255;p->inkEffect=INK_NONE;p->deathType=0;priority=characterGrabTarget(x,y)==0;p->position=old;}}char line[200];snprintf(line,sizeof(line),"ITEMPICK visibleRegions=%d checked=%d grabbable=%d allRespond=%d characterOverItemPriority=%d",itemPickCount,checked,grabbable,checked>0&&checked==grabbable,priority);logLine(line);return 1;}
