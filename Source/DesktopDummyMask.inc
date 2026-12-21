typedef struct{uint16 frame,packed;uint32 rgba;uint8 covered;}DummyMaskPixel;
static DummyMaskPixel*dummyMaskPixels;static size_t dummyMaskCapacity;static RECT dummyMaskBounds;
static int dummy14NativePending;static void dummy14NativeChecks(void);
static int dummyCharacterSprite(Entity*e){return e&&(e->classID==Player->classID||(ImageTrail&&e->classID==ImageTrail->classID)||(Shield&&e->classID==Shield->classID)||(InvincibleStars&&e->classID==InvincibleStars->classID));}
static int dummyMaskCapture(RECT bounds){
 RECT screen={MAX(0,ScreenInfo->clipBound_X1),MAX(0,ScreenInfo->clipBound_Y1),MIN(worldW,ScreenInfo->clipBound_X2),MIN(worldH,ScreenInfo->clipBound_Y2)};RECT box;if(!IntersectRect(&box,&bounds,&screen))return 0;
 int intersects=0;for(int n=0;n<dummyBehindCount;n++){RECT hit;if(IntersectRect(&hit,&box,&dummyBehindRects[n])){if(EqualRect(&hit,&box))return 2;intersects=1;}}
 if(!intersects)return 0;size_t area=(size_t)(box.right-box.left)*(box.bottom-box.top);if(area>dummyMaskCapacity){DummyMaskPixel*next=realloc(dummyMaskPixels,area*sizeof(*next));if(!next)return 0;dummyMaskPixels=next;dummyMaskCapacity=area;}
 memset(dummyMaskPixels,0,area*sizeof(*dummyMaskPixels));dummyMaskBounds=box;int width=box.right-box.left;
 for(int n=0;n<dummyBehindCount;n++){RECT hit;if(!IntersectRect(&hit,&box,&dummyBehindRects[n]))continue;
  for(int y=hit.top;y<hit.bottom;y++)for(int x=hit.left;x<hit.right;x++){DummyMaskPixel*p=&dummyMaskPixels[(y-box.top)*width+x-box.left];if(p->covered)continue;int index=y*ScreenInfo->pitch+x;p->covered=1;p->frame=ScreenInfo->frameBuffer[index];p->rgba=compositePixels?compositePixels[index]:0;p->packed=composite565?composite565[index]:0;}
 }return 1;
}
static int dummyMaskBegin(Animator*anim,Vector2*position,bool32 screenRelative){
 if(!dummyBehindCount||drawingHUD||!anim||!anim->frames||!dummyCharacterSprite(SceneInfo->entity))return 0;
 const SpriteFrame*f=nativeSpriteFrame?nativeSpriteFrame(anim):NULL;if(!f)return 0;Entity*e=SceneInfo->entity;Vector2 p=position?*position:e->position;int x=p.x>>16,y=p.y>>16;if(!screenRelative){x-=ScreenInfo->position.x;y-=ScreenInfo->position.y;}
 RECT box={x+f->pivotX,y+f->pivotY,x+f->pivotX+f->width,y+f->pivotY+f->height};if(e->direction&FLIP_X){box.left=x-f->pivotX-f->width;box.right=box.left+f->width;}if(e->direction&FLIP_Y){box.top=y-f->pivotY-f->height;box.bottom=box.top+f->height;}
 if(e->drawFX&(FX_ROTATE|FX_SCALE)){int radius=MAX(abs(f->pivotX)+f->width,abs(f->pivotY)+f->height)+8;if(e->drawFX&FX_SCALE)radius=(int)(radius*(double)MAX(abs(e->scale.x),abs(e->scale.y))/512)+8;if(e->drawFX&FX_ROTATE)radius*=2;box=(RECT){x-radius,y-radius,x+radius,y+radius};}
 return dummyMaskCapture(box);
}
static void dummyMaskRestore(void){
 RECT box=dummyMaskBounds;int width=box.right-box.left;for(int y=box.top;y<box.bottom;y++)for(int x=box.left;x<box.right;x++){DummyMaskPixel*p=&dummyMaskPixels[(y-box.top)*width+x-box.left];if(!p->covered)continue;int index=y*ScreenInfo->pitch+x;ScreenInfo->frameBuffer[index]=p->frame;if(compositePixels)compositePixels[index]=p->rgba;if(composite565)composite565[index]=p->packed;}
}
