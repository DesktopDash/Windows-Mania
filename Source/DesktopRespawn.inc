// Native terrain and visible window/prop tops are considered only at spawn time.
static void builderVisibleRespawn(EntityPlayer*p){
 if(!ready||boss.kind||nativeBossParentActive()||lifecycleMode||!p||p->classID!=Player->classID)return;
 static int(*find)(int*,int*,int,int,int,int,int,const int*,int,int);if(!find)find=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorFindSpawn");if(!find)return;
 Hitbox*b=Player_GetHitbox(p);if(!b)return;int x=p->position.x>>16,y=p->position.y>>16;int noFloor=displayDesktopFloorAt(x,y+b->bottom-2,worldH,NULL,NULL)<0;
 int rects[512][4],count=0;for(int n=0;n<desktopDisplayCount;n++){DesktopDisplay*d=&desktopDisplays[n];if(d->floor&&displayActive(d)){int bottom=wy(d->rect.bottom);rects[count][0]=MAX(0,wx(d->rect.left));rects[count][1]=bottom;rects[count][2]=MIN(worldW,wx(d->rect.right));rects[count++][3]=bottom+1;}}
 for(int n=0;n<surfaceCount&&count<512;n++){Surface*s=&surfaces[n];if(s->taskbar&&!displayTaskbarSolid(&s->r))continue;rects[count][0]=s->l;rects[count][1]=s->t;rects[count][2]=s->rgt;rects[count++][3]=s->b;}
 if(Platform){foreach_active(Platform,platform){Hitbox*box=RSDK.GetHitbox(&platform->animator,0);if(count<512&&box&&platform->collision==PLATFORM_C_PLATFORM){rects[count][0]=(platform->drawPos.x>>16)+box->left;rects[count][1]=(platform->drawPos.y>>16)+box->top;rects[count][2]=(platform->drawPos.x>>16)+box->right;rects[count][3]=rects[count][1]+1;count++;}}}
 if(Bridge){foreach_active(Bridge,bridge){if(count<512&&bridge->burnOffset==0xff){rects[count][0]=bridge->startPos>>16;rects[count][1]=(bridge->position.y>>16)-8;rects[count][2]=bridge->endPos>>16;rects[count][3]=rects[count][1]+1;count++;}}}
 int found=find(&x,&y,b->left,b->top,b->right,b->bottom,p->collisionPlane,&rects[0][0],count,noFloor);
 if(found||noFloor){if(found)p->position=(Vector2){fixed(x),fixed(y)};p->velocity=(Vector2){0,0};p->groundVel=0;p->onGround=false;p->angle=p->rotation=p->collisionMode=0;p->state=Player_State_Air;p->nextAirState=p->nextGroundState=StateMachine_None;p->outerbox=p->innerbox=NULL;p->visible=true;p->interaction=true;if(p==player()){standingWindow=NULL;supportY=-1;climbing=0;}if(found){logLine("DISPLAY respawn placed on nearby standable ground");if(p==player()&&buddyCharacter){resetBuddy();}}}
}
