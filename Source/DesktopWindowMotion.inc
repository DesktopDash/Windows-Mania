// Reuse the existing window snapshot. Hashing avoids matching every old window
// against every current window, and never queries windows per player.
static struct {HWND window;int left,top,right,bottom;} previousWindowMotion[512];
static unsigned windowMotionBucket(HWND window){return (unsigned)(((uintptr_t)window>>3)*2654435761u)&511;}
static void windowMotionRemember(void){
 memset(previousWindowMotion,0,sizeof(previousWindowMotion));
 for(int n=0;n<surfaceCount;n++){Surface*s=&surfaces[n];if(!s->h||s->taskbar)continue;unsigned key=windowMotionBucket(s->h);while(previousWindowMotion[key].window)key=(key+1)&511;previousWindowMotion[key].window=s->h;previousWindowMotion[key].left=s->l;previousWindowMotion[key].top=s->t;previousWindowMotion[key].right=s->rgt;previousWindowMotion[key].bottom=s->b;}
}
static void windowMotionRead(Surface*s){
 s->motion=0;if(!s->h||s->taskbar)return;unsigned key=windowMotionBucket(s->h);for(int n=0;n<512;n++,key=(key+1)&511){if(!previousWindowMotion[key].window)return;if(previousWindowMotion[key].window==s->h){s->oldL=previousWindowMotion[key].left;s->oldT=previousWindowMotion[key].top;s->oldR=previousWindowMotion[key].right;s->oldB=previousWindowMotion[key].bottom;s->motion=s->oldL!=s->l||s->oldT!=s->t||s->oldR!=s->rgt||s->oldB!=s->b;return;}}
}
static int windowMotionPush(EntityPlayer*p,Surface*s,int left,int top,int right,int bottom){
 if(!draggedWindowsPushPlayers||!windowCollision||!s->motion||s->taskbar||s->h==standingWindow)return 0;
 int x=p->position.x>>16,y=p->position.y>>16,changed=0;
 if(y+bottom>MIN(s->oldT,s->t)+2&&y+top<MAX(s->oldB,s->b)-2){
  if(surfaceFaceSolid(s,3)&&s->rgt>s->oldR&&s->oldR<=x+left&&s->rgt>x+left){p->position.x=fixed(s->rgt-left);changed=1;}
  else if(surfaceFaceSolid(s,2)&&s->l<s->oldL&&s->oldL>=x+right&&s->l<x+right){p->position.x=fixed(s->l-right);changed=1;}
 }
 x=p->position.x>>16;
 if(x+right>s->l+2&&x+left<s->rgt-2){
  if(surfaceFaceSolid(s,0)&&s->t<s->oldT&&s->oldT>=y+bottom&&s->t<y+bottom){p->position.y=fixed(s->t-bottom);p->velocity.y=MIN(0,p->velocity.y);changed=1;}
  else if(surfaceFaceSolid(s,1)&&s->b>s->oldB&&s->oldB<=y+top&&s->b>y+top){p->position.y=fixed(s->b-top);p->onGround=false;p->state=Player_State_Air;p->velocity.y=MAX(0,p->velocity.y);changed=1;}
 }return changed;
}
static void windowMotionPlayers(EntityPlayer*p,Hitbox*box){
 if(!draggedWindowsPushPlayers||!windowCollision||!box||boss.kind||dragging||p->deathType||!p->interaction||p->state==Player_State_Static||p->classID!=Player->classID)return;
 for(int n=0;n<surfaceCount;n++)windowMotionPush(p,&surfaces[n],box->left,box->top,box->right,box->bottom);
}
