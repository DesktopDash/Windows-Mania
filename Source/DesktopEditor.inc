static int(*editorHasWater)(int);
static int(*editorWaterCreate)(int,int,int,int,int),(*editorWaterHit)(int,int,int*),(*editorWaterEdit)(int,int,int,int,int,int),(*editorWaterErase)(int);
static int editorWaterDragging,editorWaterResize,editorWaterOwner,editorWaterGrabX,editorWaterGrabY,editorWaterOriginal[5],editorWaterSnap=1;
static void builderWaterPreview(int,int,int);
static int editorWholeSection,editorOlderBytes;
static int editorLimitDX,editorLimitDY;
static int editorSilhouettesVisible;
static int(*editorSilhouettePixel)(int,int),(*editorSilhouetteBounds)(int,int,int,int);
static int(*editorSection)(int,int*,int),(*editorFeatures)(int*,int),(*editorForegroundPixel)(int,int);
static uint32 (*editorRevision)(void);
static void (*editorWorld)(int,int);
static void (*editorScreenWalls)(int);
static void (*editorAlignLast)(int,int);static int editorLegacyBytes;
static void (*editorWindows)(int*,int,int,int);static int editorPreviewDX,editorPreviewDY;
static int (*editorDragInfo)(int*);static void (*editorDragSnap)(int,int,int);
static int terrainDragging;static int (*editorOwnerAt)(int,int),(*editorDragBegin)(int,int);static void (*editorDragMove)(int,int),(*editorDragEnd)(void);
static int editorMode,editorCategory=6,editorVariant,editorDecorations,editorAct,snapRamps=1;
static int (*editorActCount)(void),(*editorSelectAct)(int),(*editorAnchor)(int,int*),(*editorSize)(int,int*),(*editorDataSize)(void),(*editorEraseAt)(int,int),(*editorMove)(void*,void*,void*);
static const char*(*editorActName)(int),*(*editorActZone)(int),*(*editorStampName)(int);
static int (*editorLoops)(int*,int);static EntityPlaneSwitch originalLoopSwitches[128];static int originalLoopSwitchCount;
static int editorPreviousBytes;static int editorBytes=65536;static void editorDeleteAt(int,int);static void editorPlace(int,int,int,int);
// Keep legacy frame indexes for DMBLD002 saves; expose one choice per native
// animated sequence and retain individual static frames.
static struct{int animation,frame;}editorDecorationStyles[256];
static int editorDecorationChoices[256],editorDecorationChoiceCount;
static Animator editorDecorationPreview;static int editorDecorationPreviewVariant=-1;
static void (*editorAnimate)(int,int);
static uint32(*editorGeometryRevision)(void);
#include "DesktopEditorScenery.inc"
static void editorSceneryTick(void){
 if(editorAnimate)editorAnimate(frames,editorMode&&DebugMode->debugActive?editorAct:-1);
 if(editorMode&&DebugMode->debugActive&&editorCategory==4&&editorDecorationChoiceCount){
  int v=editorDecorationChoices[editorVariant%editorDecorationChoiceCount];
  if(editorDecorationPreviewVariant!=v){RSDK.SetSpriteAnimation(editorDecorationFrames,editorDecorationStyles[v].animation,&editorDecorationPreview,true,editorDecorationStyles[v].frame);editorDecorationPreviewVariant=v;}
  RSDK.ProcessAnimation(&editorDecorationPreview);
 }
}
static int (*editorCapture)(void),(*editorCount)(int),(*editorStamp)(int,int),(*editorFloor)(int,int,int,int,int*,int*);
static void (*editorPaint)(int,int,int),(*editorClear)(void),(*editorRender)(int*),(*editorPreview)(int,int,int),(*editorRefresh)(void);
static void*(*editorData)(void);
static void(*editorCaption)(const char*,int,int);
typedef struct{int category,variant,x,y;}EditorPropRecord;
static uint8 editorRedo[16][262144];static EditorPropRecord editorRedoProps[16];static int editorRedoCount;
static int editorDecorationVariant(EntityDecoration*);
static uint8 editorUndo[16][262144];static int editorUndoSlots[16],editorUndoCount;
static const char*editorCategories[]={"Floor sections","Slopes","Scenery / trees / flowers","Bridges","Props / decorations","Erase","Easy Green Hill pieces","All","Water / chemical slime"};
int Desktop_EditorActive(void){return editorMode && DebugMode->debugActive;}
static int editorVariants(void){return editorCategory==8?8:editorCategory==7?editorCount(4):editorCategory==6?editorCount(3):editorCategory<3?editorCount(editorCategory):editorCategory==3?4:editorCategory==4?editorDecorationChoiceCount:0;}
static void editorToggle(void){
    if(!editorCapture)return;
    if(editorMode && DebugMode->debugActive){player()->position.x=CLAMP(player()->position.x,0,fixed(worldW-1));player()->position.y=CLAMP(player()->position.y,0,fixed(worldH-1));editorMode=0;if(DebugMode->debugActive)toggleDebug();}
    else{if(!DebugMode->debugActive)toggleDebug();editorMode=1;}
}
static int editorProp(int category,int variant,int x,int y){
    if(!desktopSpawnAllowed())return -1;
    Entity*save=SceneInfo->entity,*created=NULL;
    if(category==3 && Bridge){EntityBridge*b=CREATE_ENTITY(Bridge,NULL,fixed(x),fixed(y));b->length=4*(variant%4+1)-1;SceneInfo->entity=(Entity*)b;Bridge_Create(NULL);created=(Entity*)b;}
    else if(category==4 && Decoration){int act=(variant>>16)&255,index=variant&65535;EditorDecorationCatalog*catalog=editorDecorationCatalog(act);if(index<catalog->count){uint16 old=Decoration->aniFrames;Decoration->aniFrames=catalog->frames;EntityDecoration*d=CREATE_ENTITY(Decoration,NULL,fixed(x),fixed(y));d->type=catalog->styles[index].animation;SceneInfo->entity=(Entity*)d;Decoration_Create(NULL);RSDK.SetSpriteAnimation(catalog->frames,d->type,&d->animator,true,catalog->styles[index].frame);Decoration->aniFrames=old;if(editorDecorationAdditive(act)){d->additive=true;d->inkEffect=INK_ADD;d->alpha=0xE0;}int slot=RSDK.GetEntitySlot(d);editorPropVariants[slot]=variant;editorPropFrames[slot]=d->animator.frames;created=(Entity*)d;}}
    else if(category==9&&ChemicalPool)created=(Entity*)desktopChemCreate(x,y,variant==2?CHEMICALPOOL_BLUE:variant?CHEMICALPOOL_GREEN:CHEMICALPOOL_CYAN);
    SceneInfo->entity=save;return created?RSDK.GetEntitySlot(created):-1;
}
static void editorChangeAct(int n){if(editorSelectAct(n)){editorAct=n;editorLoadDecorationChoices(n);editorVariant=0;if(editorCategory==8&&editorHasWater&&!editorHasWater(n))editorCategory=0;if((editorCategory==6&&n)||(editorCategory==4&&!editorDecorationChoiceCount))editorCategory=0;}else{char text[120];snprintf(text,sizeof(text),"No 2D tile sections could be loaded for %s %s.",editorActZone(n),editorActName(n));logLine(text);}}
static int editorPlacement(int id,int x,int y,int*px,int*py){editorLimitDX=editorLimitDY=editorPreviewDX=editorPreviewDY=0;int size[3]={128,128,0},anchor[4]={0};editorSize(id,size);editorAnchor(id,anchor);
    *px=((x-size[0]/2+8)/16)*16;*py=((y-size[1]/2+8)/16)*16;
    if(editorCategory==6){*py=((y-anchor[3]+8)/16)*16;int height,angle;if(!size[2]&&editorFloor(*px-1,y-32,y+32,0,&height,&angle))*py=((height-anchor[3]+8)/16)*16;else if(!size[2]&&abs(y-worldH)<32)*py=((worldH-anchor[3]+8)/16)*16;}
    if(size[2]){int height=y,angle;int ex=size[2]>0?x-size[0]:x+size[0];
        if(abs(size[2])==1){int floor=worldH;for(int n=0;n<surfaceCount;n++)if(surfaces[n].taskbar&&x>=surfaces[n].l&&x<surfaces[n].rgt)floor=MIN(floor,surfaces[n].t);if(abs(y-floor)<24)height=floor;else{int terrain;if(editorFloor(ex,y-16,y+16,0,&terrain,&angle))height=terrain;}}
        *px=((x-anchor[0]+8)/16)*16;*py=((height-anchor[3]+8)/16)*16;editorPreviewDX=x-anchor[0]-*px;editorPreviewDY=height-anchor[3]-*py;
        if(snapRamps){Surface*best=NULL;int distance=96*96;for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar)continue;int edge=size[2]>0?w->l:w->rgt,joinY=height-anchor[3]+anchor[1];int nearY=CLAMP(joinY,w->t,w->b);int d=(x-edge)*(x-edge)+(joinY-nearY)*(joinY-nearY);if(d<distance){best=w;distance=d;}}Surface screen={0};if(!wrapScreen&&!bossArenaLocked()){int edge=size[2]>0?worldW:0,d=(x-edge)*(x-edge);if(d<distance){screen.l=screen.rgt=edge;best=&screen;}}if(best){int edge=size[2]>0?best->l:best->rgt;*px=((edge-anchor[0]+8)/16)*16;editorPreviewDX=edge-anchor[0]-*px;}}
    }
    int left=*px+editorPreviewDX,top=*py+editorPreviewDY;
    int visibleX=CLAMP(left,16-size[0],worldW-16),visibleY=CLAMP(top,16-size[1],worldH-16);
    int dx=visibleX-left,dy=visibleY-top;editorLimitDX=(int)(dx>0?ceil(dx/16.0):floor(dx/16.0))*16;editorLimitDY=(int)(dy>0?ceil(dy/16.0):floor(dy/16.0))*16;*px+=editorLimitDX;*py+=editorLimitDY;return id;
}
static void editorKeepPreviewVisible(EntityPlayer*p){
 if(!editorMode||!DebugMode->debugActive||!(editorCategory<3||editorCategory==6||editorCategory==7))return;int px,py,id=editorStamp(editorCategory==7?4:editorCategory==6?3:editorCategory,editorVariant);if(id<0)return;editorPlacement(id,p->position.x>>16,p->position.y>>16,&px,&py);p->position.x+=fixed(editorLimitDX);p->position.y+=fixed(editorLimitDY);
}
static int editorGrabTerrain(int x,int y){if(!editorOwnerAt||!editorOwnerAt(x,y))return 0;if(editorUndoCount==16){memmove(editorUndo,editorUndo+1,15*262144);memmove(editorUndoSlots,editorUndoSlots+1,15*sizeof(int));editorUndoCount--;}editorRedoCount=0;memcpy(editorUndo[editorUndoCount],editorData(),editorBytes);editorUndoSlots[editorUndoCount++]=-1;terrainDragging=editorDragBegin(x,y)!=0;return terrainDragging;}
static void editorDropTerrain(void){int info[5];if(terrainDragging&&snapRamps&&editorDragInfo(info)&&info[4]){int side=info[4],anchor=side>0?info[2]-1:info[0]+1,joinY=abs(side)==2?info[3]:info[1];Surface*best=NULL;int distance=96*96;for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar)continue;int edge=side>0?w->l:w->rgt,nearY=CLAMP(joinY,w->t,w->b),d=(edge-anchor)*(edge-anchor)+(joinY-nearY)*(joinY-nearY);if(d<distance){best=w;distance=d;}}Surface screen={0};if(!wrapScreen&&!bossArenaLocked()){int edge=side>0?worldW:0,d=(edge-anchor)*(edge-anchor);if(d<distance){screen.l=screen.rgt=edge;best=&screen;}}if(best)editorDragSnap(side,side>0?best->l:best->rgt,abs(side)==2?info[1]:info[3]);}terrainDragging=0;editorDragEnd();}
static void editorDeleteAt(int x,int y){
    int best=itemAtPoint(x,y,1);
    if(best>=0){if(dragItemSlot==best){dragItemSlot=-1;releaseGameCapture();}Entity*e=RSDK_GET_ENTITY_GEN(best);if(Player&&e->classID==Player->classID&&Desktop_IsOpponent((EntityPlayer*)e)){bossMiddleDelete(e);removeOneOpponent((EntityPlayer*)e);return;}bossMiddleDelete(e);desktopLevelObjectDelete(e);destroyEntity(e);return;}
    if(bossDeleteAt(x,y))return;
    int region[5],owner=editorWaterHit?editorWaterHit(x,y,region):0;if(owner){if(editorUndoCount<16){editorRedoCount=0;memcpy(editorUndo[editorUndoCount],editorData(),editorBytes);editorUndoSlots[editorUndoCount++]=-1;}editorWaterErase(owner);return;}
    editorPlace(5,0,x,y);
}
static void editorPlace(int category,int variant,int x,int y){
    if(!editorData || category<0 || category>8||(category==4&&!editorDecorationChoiceCount))return;
    if(editorUndoCount==16){memmove(editorUndo,editorUndo+1,15*262144);memmove(editorUndoSlots,editorUndoSlots+1,15*sizeof(int));editorUndoCount--;}
    editorRedoCount=0;memcpy(editorUndo[editorUndoCount],editorData(),editorBytes);editorUndoSlots[editorUndoCount++]=-1;
    if(category==8&&variant>=3&&variant<=5)editorUndoSlots[editorUndoCount-1]=editorProp(9,variant-3,x,y);
    else if(category==8&&editorWaterCreate)editorWaterCreate(CLAMP(x-64,0,3968),CLAMP(y-64,0,896),128,128,variant>=6?variant:variant==2?5:variant?4:3);
    else if(category==5)editorEraseAt(x,y);else if(category<3||category==6||category==7){int id=editorStamp(category==7?4:category==6?3:category,variant);int px,py;int oldCategory=editorCategory;editorCategory=category;id=editorPlacement(id,x,y,&px,&py);editorCategory=oldCategory;
        if(category==7&&editorWholeSection&&editorSection){int pieces[2048],size=editorSection(id,pieces,1024),anchor=0;for(int n=0;n<size;n++)if(pieces[n*2]==id)anchor=pieces[n*2+1];for(int n=0;n<size;n++){int y=py/16+pieces[n*2+1]-anchor;if(y<64&&y+8>0)editorPaint(pieces[n*2],px/16,y);}}
        else editorPaint(id,px/16,py/16);if(editorAlignLast)editorAlignLast(editorPreviewDX,editorPreviewDY);}
    else editorUndoSlots[editorUndoCount-1]=editorProp(category,category==4?((editorAct<<16)|editorDecorationChoices[variant%editorDecorationChoiceCount]):variant,x,y);
}
static void editorUndoLast(void){
 if(!editorUndoCount)return;
 int n=--editorUndoCount,r=editorRedoCount++;memcpy(editorRedo[r],editorData(),editorBytes);editorRedoProps[r]=(EditorPropRecord){0};
 if(editorUndoSlots[n]>=0){Entity*e=RSDK_GET_ENTITY_GEN(editorUndoSlots[n]);EditorPropRecord*p=&editorRedoProps[r];p->x=e->position.x>>16;p->y=e->position.y>>16;
  if(Bridge&&e->classID==Bridge->classID){p->category=3;p->variant=((EntityBridge*)e)->length/4-1;}
  else if(Decoration&&e->classID==Decoration->classID){p->category=4;p->variant=editorDecorationVariant((EntityDecoration*)e);}
  else if(ChemicalPool&&e->classID==ChemicalPool->classID&&desktopChemicalOwned((EntityChemicalPool*)e)){p->category=9;p->variant=((EntityChemicalPool*)e)->type==CHEMICALPOOL_BLUE?2:((EntityChemicalPool*)e)->type==CHEMICALPOOL_GREEN;}
  if(p->category){desktopLevelObjectDelete(e);destroyEntity(e);}
 }
 cpzAdvancedRelease();memcpy(editorData(),editorUndo[n],editorBytes);editorRefresh();
}
static void editorRedoLast(void){
 if(!editorRedoCount||editorUndoCount>=16)return;
 int r=--editorRedoCount,n=editorUndoCount++;memcpy(editorUndo[n],editorData(),editorBytes);editorUndoSlots[n]=-1;
 cpzAdvancedRelease();memcpy(editorData(),editorRedo[r],editorBytes);editorRefresh();EditorPropRecord*p=&editorRedoProps[r];
 if(p->category)editorUndoSlots[n]=editorProp(p->category,p->variant,p->x,p->y);
}
static void editorClearAll(void){if(!editorClear)return;cpzAdvancedRelease();editorClear();editorUndoCount=editorRedoCount=0;
    for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if((Bridge&&e->classID==Bridge->classID)||(Decoration&&e->classID==Decoration->classID)||(ChemicalPool&&e->classID==ChemicalPool->classID&&desktopChemicalOwned((EntityChemicalPool*)e))){desktopLevelObjectDelete(e);destroyEntity(e);}}}
static int editorDecorationVariant(EntityDecoration*d){int slot=RSDK.GetEntitySlot(d);if(editorPropFrames[slot]==d->animator.frames)return editorPropVariants[slot];EditorDecorationCatalog*c=editorDecorationCatalog(0);for(int n=0;n<c->count;n++)if(c->styles[n].animation==d->animator.animationID&&(c->styles[n].frame==d->animator.frameID||d->animator.speed>0))return n;return 0;}

static int editorFilePath(int load,const char*file){
    EditorPropRecord props[ENTITY_COUNT];int count=0;
    if(!load){for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);
        if(Bridge&&e->classID==Bridge->classID)props[count++]=(EditorPropRecord){3,((EntityBridge*)e)->length/4-1,e->position.x>>16,e->position.y>>16};
        else if(ChemicalPool&&e->classID==ChemicalPool->classID&&desktopChemicalOwned((EntityChemicalPool*)e))props[count++]=(EditorPropRecord){9,((EntityChemicalPool*)e)->type==CHEMICALPOOL_BLUE?2:((EntityChemicalPool*)e)->type==CHEMICALPOOL_GREEN,e->position.x>>16,e->position.y>>16};
        else if(Decoration&&e->classID==Decoration->classID)props[count++]=(EditorPropRecord){4,editorDecorationVariant((EntityDecoration*)e),e->position.x>>16,e->position.y>>16};}
        char temporary[MAX_PATH];if(snprintf(temporary,sizeof(temporary),"%s.tmp",file)>=sizeof(temporary))return 0;FILE*f=fopen(temporary,"wb");if(!f)return 0;int(*offscreen)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorHasOffscreenTiles");int ok=fwrite(offscreen&&offscreen()?"DMBLD003":"DMBLD002",1,8,f)==8&&fwrite(&editorBytes,4,1,f)==1&&fwrite(editorData(),1,editorBytes,f)==editorBytes&&fwrite(&count,4,1,f)==1&&fwrite(props,sizeof(props[0]),count,f)==count;
        if(fclose(f))ok=0;if(ok)ok=MoveFileExA(temporary,file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;return ok;}
    else{FILE*f=fopen(file,"rb");if(!f)return 0;char magic[8];uint8 data[262144];memset(data,0,sizeof(data));int size=0,ok=fread(magic,1,8,f)==8;if(ok&&!memcmp(magic,"DMGHZ001",8))size=65536;else if(ok&&(!memcmp(magic,"DMBLD002",8)||!memcmp(magic,"DMBLD003",8)))ok=fread(&size,4,1,f)==1&&(size==editorBytes||size==editorLegacyBytes||size==editorPreviousBytes||size==editorOlderBytes);else ok=0;if(ok)ok=size>0&&size<=editorBytes&&fread(data,1,size,f)==size&&fread(&count,4,1,f)==1&&count>=0&&count<=ENTITY_COUNT;
        if(ok)ok=fread(props,sizeof(props[0]),count,f)==count;fclose(f);if(!ok)return 0;
        editorClearAll();memcpy(editorData(),data,editorBytes);editorRefresh();for(int n=0;n<count;n++)if((props[n].category==9&&props[n].variant>=0&&props[n].variant<3)||(props[n].category==3&&props[n].variant>=0&&props[n].variant<4)||(props[n].category==4&&props[n].variant>=0&&(props[n].variant>>16)<32&&(props[n].variant&65535)<editorDecorationCatalog(props[n].variant>>16)->count))editorProp(props[n].category,props[n].variant,props[n].x,props[n].y);}
    return 1;
}
static int editorLayoutSlotPath(char*out,size_t bytes,int slot){
    if(slot<0||slot>=5)return 0;
    DWORD size=GetModuleFileNameA(NULL,out,(DWORD)bytes);if(!size||size>=bytes)return 0;
    char*name=strrchr(out,'\\');if(!name)return 0;size_t left=bytes-(size_t)(name+1-out);
    char file[48];const char*base=testMode?"test-level":"DesktopLevel";
    if(slot)snprintf(file,sizeof(file),"%s-slot%d.bin",base,slot+1);else snprintf(file,sizeof(file),"%s.bin",base);
    if(strlen(file)+1>left)return 0;strcpy(name+1,file);return 1;
}
static int editorLayoutPath(char*out,size_t bytes){return editorLayoutSlotPath(out,bytes,0);}
static int editorFileSlot(int load,int slot){
    char file[MAX_PATH]={0};int valid=editorLayoutSlotPath(file,sizeof(file),slot);
    int ok=valid&&editorFilePath(load,file);
    char line[MAX_PATH+100];snprintf(line,sizeof(line),"LAYOUT %s success=%d slot=%d file=%s",load?"load":"save",ok,slot+1,file);logLine(line);
    if(!ok&&!testMode){char message[MAX_PATH+160];snprintf(message,sizeof(message),load?"Could not load Slot %d. Its saved layout must be beside Windows Mania.exe.\n\n%s":"Could not save Slot %d. Check that the game folder is writable.\n\n%s",slot+1,file);MessageBoxA(overlay,message,"Layout",MB_OK|MB_ICONERROR);}
    return ok;
}
static void editorFile(int load){editorFileSlot(load,0);}
static int editorClearSavedSlot(int slot){
 char file[MAX_PATH]={0};int ok=editorLayoutSlotPath(file,sizeof(file),slot)&&DeleteFileA(file);
 char line[MAX_PATH+100];snprintf(line,sizeof(line),"LAYOUT delete success=%d slot=%d file=%s",ok,slot+1,file);logLine(line);
 if(!ok&&!testMode)MessageBoxA(overlay,"Could not delete the selected saved layout. Check that the game folder is writable.","Layout",MB_OK|MB_ICONERROR);
 return ok;
}

void Desktop_EditorInput(void){
    RSDKControllerState*c=&ControllerInfo[CONT_P1];Entity*p=SceneInfo->entity;
    if(c->keyX.press){editorMode=0;toggleDebug();return;}
    if(c->keyA.press){
        int categories[]={6,0,1,2,3,4,7,8},n=0;for(;n<8;n++)if(categories[n]==editorCategory)break;
        do{n=(n+1)%8;editorCategory=categories[n];}while((editorAct!=0&&(editorCategory==6||editorCategory==3))||(editorCategory==4&&!editorDecorationChoiceCount)||(editorCategory==8&&editorHasWater&&!editorHasWater(editorAct))||(editorCategory==9&&!editorCount(5)));
        editorVariant=0;
    }
    if(c->keyB.press){int count=editorVariants();if(count)editorVariant=(editorVariant+1)%count;}
    if(c->keyC.press||c->keyY.press)editorPlace(editorCategory,editorVariant,p->position.x>>16,p->position.y>>16);
}
static char editorOverlayLabel[220];static int editorOverlayLabelX,editorOverlayLabelY;
static void editorDrawOverlayCaption(void){if(!editorCaption||!editorMode||!DebugMode->debugActive)return;int labelX=editorOverlayLabelX,labelY=editorOverlayLabelY;RSDK.DrawRect(labelX,labelY,480,34,0x202020,255,INK_NONE,true);editorCaption(editorOverlayLabel,labelX+4,labelY+3);spriteBounds.left=MIN(spriteBounds.left,labelX);spriteBounds.top=MIN(spriteBounds.top,labelY);spriteBounds.right=MAX(spriteBounds.right,labelX+480);spriteBounds.bottom=MAX(spriteBounds.bottom,labelY+34);markSpriteTiles(labelX,labelY,labelX+480,labelY+34);}
void Desktop_EditorDraw(void){
    Entity*p=SceneInfo->entity;int x=p->position.x>>16,y=p->position.y>>16;
    int labelX=CLAMP(x-64,0,worldW-480),labelY=CLAMP(y-108,0,worldH-38);char label[220];
    int id=(editorCategory<3||editorCategory==6||editorCategory==7)?editorStamp(editorCategory==7?4:editorCategory==6?3:editorCategory,editorVariant):-1;
    snprintf(label,sizeof(label),"%s - %s\n%s %d/%d\nL/P: act  A: category  S/D: piece  Space: place",editorActZone(editorAct),editorActName(editorAct),id>=0?editorStampName(id):editorCategory==8?(editorVariant>=6?(editorVariant==7?"Purple chemical water - animated surface":"Purple chemical water - still pool"):editorVariant>=3?(editorVariant==5?"Chemical liquid - harmful blue":editorVariant==4?"Chemical slime - high bounce":"Chemical slime - normal bounce"):editorVariant==2?"Water block - rippled surface":editorVariant?"Water block - animated surface":"Water block - still pool"):editorCategories[editorCategory],editorVariant+1,editorVariants());
    if(id>=0){int px,py,size[3]={128,128,0};id=editorPlacement(id,x,y,&px,&py);editorSize(id,size);px+=editorPreviewDX;py+=editorPreviewDY;
        int pieces[2048],count=0,anchor=0;if(editorCategory==7&&editorWholeSection&&editorSection){count=editorSection(id,pieces,1024);for(int n=0;n<count;n++)if(pieces[n*2]==id)anchor=pieces[n*2+1];}
        for(int n=0;n<(count?count:1);n++){int stamp=count?pieces[n*2]:id,ty=py+(count?(pieces[n*2+1]-anchor)*16:0);if(ty+size[1]<0||ty>=worldH)continue;editorPreview(stamp,px,ty);
            spriteBounds.left=MIN(spriteBounds.left,px);spriteBounds.top=MIN(spriteBounds.top,ty);spriteBounds.right=MAX(spriteBounds.right,px+size[0]);spriteBounds.bottom=MAX(spriteBounds.bottom,ty+size[1]);markSpriteTiles(px,ty,px+size[0],ty+size[1]);
            RSDK.DrawRect(px,ty,size[0],1,0xFFFFFF,255,INK_NONE,true);RSDK.DrawRect(px,ty+size[1]-1,size[0],1,0xFFFFFF,255,INK_NONE,true);RSDK.DrawRect(px,ty,1,size[1],0xFFFFFF,255,INK_NONE,true);RSDK.DrawRect(px+size[0]-1,ty,1,size[1],0xFFFFFF,255,INK_NONE,true);
        }
    }else if(editorCategory==8){if(editorVariant>=3&&editorVariant<=5)desktopChemEditorPreview(x,y,editorVariant-3);else builderWaterPreview(x,y,editorVariant);}
    else if(editorCategory==4){if(editorDecorationPreview.frames)RSDK.DrawSprite(&editorDecorationPreview,NULL,false);}
    else if(editorCategory==3){Animator a={0};RSDK.SetSpriteAnimation(editorCategory==3?Bridge->aniFrames:Decoration->aniFrames,editorCategory==3?0:editorDecorationStyles[editorVariant].animation,&a,true,editorCategory==3?0:editorDecorationStyles[editorVariant].frame);RSDK.DrawSprite(&a,NULL,false);}
    memcpy(editorOverlayLabel,label,sizeof(label));editorOverlayLabelX=labelX;editorOverlayLabelY=labelY;
}
static void editorInit(void){
    HMODULE module=GetModuleHandle(NULL);editorHasWater=(void*)GetProcAddress(module,"Desktop_EditorHasWater");editorWaterCreate=(void*)GetProcAddress(module,"Desktop_EditorWaterCreate");editorWaterHit=(void*)GetProcAddress(module,"Desktop_EditorWaterHit");editorWaterEdit=(void*)GetProcAddress(module,"Desktop_EditorWaterEdit");editorWaterErase=(void*)GetProcAddress(module,"Desktop_EditorWaterErase");editorAnimate=(void*)GetProcAddress(module,"Desktop_EditorAnimate");editorGeometryRevision=(void*)GetProcAddress(module,"Desktop_EditorGeometryRevision");editorRevision=(void*)GetProcAddress(module,"Desktop_EditorRevision");editorWorld=(void*)GetProcAddress(module,"Desktop_EditorWorld");editorScreenWalls=(void*)GetProcAddress(module,"Desktop_EditorScreenWalls");editorWindows=(void*)GetProcAddress(module,"Desktop_EditorWindows");editorAlignLast=(void*)GetProcAddress(module,"Desktop_EditorAlignLast");int(*legacySize)(void)=(void*)GetProcAddress(module,"Desktop_EditorLegacyDataSize");editorLegacyBytes=legacySize?legacySize():0;
#define EDITOR_API(var,name,type) var=(type)GetProcAddress(module,"Desktop_Editor" name)
    EDITOR_API(editorActCount,"ActCount",int(*)(void));EDITOR_API(editorSelectAct,"SelectAct",int(*)(int));EDITOR_API(editorActName,"ActName",const char*(*)(int));EDITOR_API(editorActZone,"ActZone",const char*(*)(int));
    EDITOR_API(editorLoops,"Loops",int(*)(int*,int));EDITOR_API(editorSection,"Section",int(*)(int,int*,int));EDITOR_API(editorFeatures,"Features",int(*)(int*,int));EDITOR_API(editorForegroundPixel,"ForegroundPixel",int(*)(int,int));EDITOR_API(editorSilhouettePixel,"SilhouettePixel",int(*)(int,int));EDITOR_API(editorSilhouetteBounds,"SilhouetteBounds",int(*)(int,int,int,int));int(*olderSize)(void)=(void*)GetProcAddress(module,"Desktop_EditorOlderDataSize");editorOlderBytes=olderSize?olderSize():0;
    EDITOR_API(editorDragInfo,"DragInfo",int(*)(int*));EDITOR_API(editorDragSnap,"DragSnap",void(*)(int,int,int));
    EDITOR_API(editorOwnerAt,"OwnerAt",int(*)(int,int));EDITOR_API(editorDragBegin,"DragBegin",int(*)(int,int));EDITOR_API(editorDragMove,"DragMove",void(*)(int,int));EDITOR_API(editorDragEnd,"DragEnd",void(*)(void));
    EDITOR_API(editorAnchor,"Anchor",int(*)(int,int*));
    EDITOR_API(editorSize,"Size",int(*)(int,int*));EDITOR_API(editorStampName,"StampName",const char*(*)(int));EDITOR_API(editorDataSize,"DataSize",int(*)(void));EDITOR_API(editorEraseAt,"EraseAt",int(*)(int,int));EDITOR_API(editorMove,"Move",int(*)(void*,void*,void*));
    EDITOR_API(editorCaption,"Caption",void(*)(const char*,int,int));
    EDITOR_API(editorCapture,"Capture",int(*)(void));EDITOR_API(editorCount,"Count",int(*)(int));EDITOR_API(editorStamp,"Stamp",int(*)(int,int));
    EDITOR_API(editorPaint,"Paint",void(*)(int,int,int));EDITOR_API(editorClear,"Clear",void(*)(void));EDITOR_API(editorData,"Data",void*(*)(void));
    EDITOR_API(editorRender,"Render",void(*)(int*));EDITOR_API(editorPreview,"Preview",void(*)(int,int,int));EDITOR_API(editorRefresh,"Refresh",void(*)(void));EDITOR_API(editorFloor,"Floor",int(*)(int,int,int,int,int*,int*));
#undef EDITOR_API
    if(!editorCapture || !editorCount || !editorStamp || !editorPaint || !editorClear || !editorData || !editorRender || !editorPreview || !editorRefresh || !editorFloor){editorCapture=NULL;return;}
    if(testMode){FILE*f=fopen("plane-switches.txt","w");if(f){for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++){Entity*e=RSDK_GET_ENTITY_GEN(n);if(PlaneSwitch&&e->classID==PlaneSwitch->classID){EntityPlaneSwitch*p=(EntityPlaneSwitch*)e;fprintf(f,"switch %d,%d flags=%d angle=%d size=%d\n",p->position.x>>16,p->position.y>>16,p->flags,p->angle,p->size);}if(ItemBox&&e->classID==ItemBox->classID)fprintf(f,"monitor %d,%d type=%d\n",e->position.x>>16,e->position.y>>16,((EntityItemBox*)e)->type);if(CorkscrewPath&&e->classID==CorkscrewPath->classID)fprintf(f,"corkscrew %d,%d\n",e->position.x>>16,e->position.y>>16);}fclose(f);}}
    originalLoopSwitchCount=0;for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++){EntityPlaneSwitch*p=RSDK_GET_ENTITY(n,PlaneSwitch);if(PlaneSwitch&&p->classID==PlaneSwitch->classID&&p->position.x>=fixed(332*16)&&p->position.x<fixed(356*16)&&p->position.y>=fixed(22*16)&&p->position.y<fixed(44*16)&&originalLoopSwitchCount<128)originalLoopSwitches[originalLoopSwitchCount++]=*p;}
    int total=editorCapture();editorBytes=editorDataSize();int(*previousSize)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorPreviousDataSize");editorPreviousBytes=previousSize?previousSize():0;if(editorBytes>262144){editorCapture=NULL;return;}char note[120];snprintf(note,sizeof(note),"EDITOR stamps=%d floor=%d slopes=%d scenery=%d",total,editorCount(0),editorCount(1),editorCount(2));logLine(note);
    editorLoadDecorationChoices(editorAct);
    snprintf(note,sizeof(note),"EDITOR decorations=%d",editorDecorations);logLine(note);
}

static void editorLoopPlanes(EntityPlayer*p){int positions[384];int count=editorLoops?editorLoops(positions,128):0;for(int n=0;n<count;n++){int ox=positions[n*3],oy=positions[n*3+1],flip=positions[n*3+2],dx=ox-332*16,dy=oy-22*16;for(int i=0;i<originalLoopSwitchCount;i++){EntityPlaneSwitch sw=originalLoopSwitches[i];sw.position.x+=fixed(dx);if(flip){sw.position.y=fixed(oy+352)-(sw.position.y-fixed(22*16));sw.angle=-sw.angle&255;sw.negAngle=-sw.angle&255;}else sw.position.y+=fixed(dy);if(wrapScreen){int shifted=p->position.x+Desktop_WrapDistance(sw.position.x-p->position.x);sw.position.x=shifted;}PlaneSwitch_CheckCollisions(&sw,p,sw.flags,sw.size,true,Zone->playerDrawGroup[0],Zone->playerDrawGroup[1]);}}}


#include "DesktopEditorSpecial.inc"

static int editorGrabWater(int x,int y,int shift){if(!editorWaterHit)return 0;int data[5],owner=editorWaterHit(x,y,data);if(!owner)return 0;if(editorUndoCount==16){memmove(editorUndo,editorUndo+1,15*262144);memmove(editorUndoSlots,editorUndoSlots+1,15*sizeof(int));editorUndoCount--;}editorRedoCount=0;memcpy(editorUndo[editorUndoCount],editorData(),editorBytes);editorUndoSlots[editorUndoCount++]=-1;editorWaterDragging=1;editorWaterOwner=owner;editorWaterGrabX=x;editorWaterGrabY=y;memcpy(editorWaterOriginal,data,sizeof(data));editorWaterResize=0;return 1;}
static void editorMoveWater(int x,int y,int precise){if(!editorWaterDragging||!editorWaterEdit)return;int*o=editorWaterOriginal;editorWaterEdit(editorWaterOwner,CLAMP(o[0]+x-editorWaterGrabX,0,4096-o[2]),CLAMP(o[1]+y-editorWaterGrabY,0,1024-o[3]),o[2],o[3],0);}
