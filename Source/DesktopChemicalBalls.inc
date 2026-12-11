// A native scene authors each hazard as four co-located, phase-offset balls.
// Keep that stream as one draggable object without allocating helper entities.
typedef struct{int count,offset[4];Vector2 positions[4];}DesktopChemicalBalls;
static DesktopChemicalBalls*cpzChemicalGroups[ENTITY_COUNT];
static int cpzChemicalOffsets(int variant,int*out){
 static int(*group)(int,int*,int);if(!group)group=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorChemicalBallGroup");return group?group(variant,out,4):0;
}
// Fixed authored-origin offset. No surface lookup or placement snapping.
// Leave the native stream's resting endpoint just below the cursor/floor.
#define CHEMICAL_ORIGIN_DEPTH 10
static int cpzChemicalPlacementY(int x,int y){return y+CHEMICAL_ORIGIN_DEPTH;}
static int cpzChemicalDragY(EntityChemicalBall*p,int y){return CLAMP(y,0,worldH+CHEMICAL_ORIGIN_DEPTH-(p->type?72:0));}
static int cpzChemicalSampleAt(EntityChemicalBall*p,int offset,int tick,Vector2*out){
 int interval=p->interval?p->interval:128,timer=(tick+offset)%(interval*(p->type?1:2));Vector2 relative={0,0};
 if(!p->type){
  if((timer<interval)==(p->direction!=FLIP_NONE)){if(!p->direction)timer-=interval;int sample=timer>=96?0:97-timer;sample=CLAMP(sample,0,97);relative=(Vector2){ChemicalBall->arcOffsets[sample*2],ChemicalBall->arcOffsets[sample*2+1]};}
  else{if(p->direction==FLIP_X)timer-=interval;int sample=MIN(timer,97);sample=CLAMP(sample,0,97);relative=(Vector2){ChemicalBall->arcOffsets[sample*2],ChemicalBall->arcOffsets[sample*2+1]};}
 }else{
  // After the 98 native samples, hold the endpoint until the next cycle.
  // Adding the world origin again during this pause sent desktop balls away.
  int sample=MIN(timer,97);if(sample>=49){relative.x=p->direction?0x2E0000:-0x320000;relative.y=ChemicalBall->moveOffsets[97-sample];}
  else{relative.x=p->direction?-0x320000:0x2E0000;relative.y=ChemicalBall->moveOffsets[sample];}
 }
 *out=(Vector2){p->position.x+relative.x,p->position.y+relative.y};return timer;
}
static int cpzChemicalSample(EntityChemicalBall*p,int offset,Vector2*out){return cpzChemicalSampleAt(p,offset,Zone->timer,out);}
static void cpzChemicalRelease(int slot){if(slot>=0&&slot<ENTITY_COUNT&&cpzChemicalGroups[slot]){free(cpzChemicalGroups[slot]);cpzChemicalGroups[slot]=NULL;}}
static int cpzChemicalInit(EntityChemicalBall*p,int variant){
 int slot=RSDK.GetEntitySlot(p);cpzChemicalRelease(slot);DesktopChemicalBalls*g=calloc(1,sizeof(*g));if(!g)return 0;g->count=cpzChemicalOffsets(variant,g->offset);if(g->count<1){free(g);return 0;}cpzChemicalGroups[slot]=g;for(int n=0;n<g->count;n++)cpzChemicalSample(p,g->offset[n],&g->positions[n]);p->drawPos=g->positions[0];return 1;
}
int Desktop_ChemicalBallUpdate(void*value){
 EntityChemicalBall*p=value;if(!ready||!cpzOwns((Entity*)p))return 0;DesktopChemicalBalls*g=cpzChemicalGroups[RSDK.GetEntitySlot(p)];if(!g)return 0;
 for(int n=0;n<g->count;n++){int timer=cpzChemicalSample(p,g->offset[n],&g->positions[n]);p->drawPos=g->positions[n];if(p->type?(timer==27||timer==48):(!timer||timer==p->interval))RSDK.PlaySfx(ChemicalBall->sfxBloop,false,255);ChemicalBall_CheckHit();}p->drawPos=g->positions[0];return 1;
}
int Desktop_ChemicalBallDraw(void*value){
 EntityChemicalBall*p=value;if(!ready||!cpzOwns((Entity*)p))return 0;DesktopChemicalBalls*g=cpzChemicalGroups[RSDK.GetEntitySlot(p)];if(!g)return 0;for(int n=0;n<g->count;n++)RSDK.DrawSprite(&p->animator,&g->positions[n],false);return 1;
}
static void cpzChemicalTranslate(EntityChemicalBall*p,int dx,int dy){
 DesktopChemicalBalls*g=cpzChemicalGroups[RSDK.GetEntitySlot(p)];if(g)for(int n=0;n<g->count;n++){g->positions[n].x+=dx;g->positions[n].y+=dy;}
}
static void cpzChemicalPreview(DesktopCPZPreset*p,int variant,Entity*cursor){
 EntityChemicalBall ball={0};ball.classID=DebugMode->classID;ball.position=cursor->position;ball.position.y=fixed(cpzChemicalPlacementY(ball.position.x>>16,ball.position.y>>16));ball.type=cpzPresetValue(p,variant,"type",0);ball.direction=cursor->direction;ball.interval=cpzPresetValue(p,variant,"interval",0);if(!ball.interval)ball.interval=128;ball.position.x+=ball.direction?-0x320000:0x320000;if(ball.type)ball.position.y-=0x480000;ball.animator=DebugMode->animator;
 int offsets[4],count=cpzChemicalOffsets(variant,offsets);Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)&ball;for(int n=0;n<count;n++){Vector2 at;cpzChemicalSampleAt(&ball,offsets[n],(ball.type?24:48)-offsets[0],&at);RSDK.DrawSprite(&ball.animator,&at,false);}SceneInfo->entity=saved;
}

static uint8 cpzChemicalCover[16384];
static void cpzChemicalMask(int left,int top,int width,int height){
 static int(*tiles)(int,int,int,int,uint8*);if(!tiles)tiles=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorChemicalBallMask");memset(cpzChemicalCover,0,width*height);if(terrainVisible&&tiles)tiles(left+ScreenInfo->position.x,top+ScreenInfo->position.y,width,height,cpzChemicalCover);
 for(int n=0;n<surfaceCount;n++){Surface*s=&surfaces[n];int l=MAX(left,s->l-ScreenInfo->position.x),t=MAX(top,s->t-ScreenInfo->position.y),r=MIN(left+width,s->rgt-ScreenInfo->position.x),b=MIN(top+height,s->b-ScreenInfo->position.y);for(int y=t;y<b;y++)if(r>l)memset(cpzChemicalCover+(y-top)*width+l-left,1,r-l);}
}

static int cpzChemicalPointHidden(Entity*e,int x,int y){
 if(!e||!ChemicalBall||e->classID!=ChemicalBall->classID||!cpzOwns(e))return 0;for(int n=0;n<surfaceCount;n++)if(x>=surfaces[n].l&&x<surfaces[n].rgt&&y>=surfaces[n].t&&y<surfaces[n].b)return 1;
 static int(*tiles)(int,int,int,int,uint8*);if(!tiles)tiles=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorChemicalBallMask");uint8 mask=0;if(terrainVisible&&tiles)tiles(x,y,1,1,&mask);return mask!=0;
}
