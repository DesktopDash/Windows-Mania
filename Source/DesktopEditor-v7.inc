static int editorMode,editorCategory,editorVariant,editorDecorations;
static struct{int animation,frame;}editorDecorationStyles[256];
static int (*editorCapture)(void),(*editorCount)(int),(*editorStamp)(int,int),(*editorFloor)(int,int,int,int,int*,int*);
static void (*editorPaint)(int,int,int),(*editorClear)(void),(*editorRender)(int*),(*editorPreview)(int,int,int),(*editorRefresh)(void);
static void*(*editorData)(void);
static void(*editorCaption)(const char*,int,int);
static uint8 editorUndo[16][65536];static int editorUndoSlots[16],editorUndoCount;
static const char*editorCategories[]={"Floor sections","Slopes","Scenery / trees / flowers","Bridges","Props / decorations"};
int Desktop_EditorActive(void){return editorMode && DebugMode->debugActive;}
static int editorVariants(void){return editorCategory<3?editorCount(editorCategory):editorCategory==3?4:editorDecorations;}
static void editorToggle(void){
    if(!editorCapture)return;
    if(editorMode && DebugMode->debugActive){editorMode=0;if(DebugMode->debugActive)toggleDebug();}
    else{if(!DebugMode->debugActive)toggleDebug();editorMode=1;}
}
static int editorProp(int category,int variant,int x,int y){
    Entity*save=SceneInfo->entity,*created=NULL;
    if(category==3 && Bridge){EntityBridge*b=CREATE_ENTITY(Bridge,NULL,fixed(x),fixed(y));b->length=4*(variant%4+1)-1;SceneInfo->entity=(Entity*)b;Bridge_Create(NULL);created=(Entity*)b;}
    else if(category==4 && Decoration){EntityDecoration*d=CREATE_ENTITY(Decoration,NULL,fixed(x),fixed(y));d->type=editorDecorationStyles[variant%editorDecorations].animation;SceneInfo->entity=(Entity*)d;Decoration_Create(NULL);RSDK.SetSpriteAnimation(Decoration->aniFrames,d->type,&d->animator,true,editorDecorationStyles[variant%editorDecorations].frame);d->animator.speed=0;created=(Entity*)d;}
    SceneInfo->entity=save;return created?RSDK.GetEntitySlot(created):-1;
}
static void editorPlace(int category,int variant,int x,int y){
    if(!editorData || category<0 || category>5)return;
    if(editorUndoCount==16){memmove(editorUndo,editorUndo+1,15*65536);memmove(editorUndoSlots,editorUndoSlots+1,15*sizeof(int));editorUndoCount--;}
    memcpy(editorUndo[editorUndoCount],editorData(),65536);editorUndoSlots[editorUndoCount++]=-1;
    if(category==5)editorPaint(-1,(x-64)/16,(y-64)/16);else if(category<3)editorPaint(editorStamp(category,variant),(x-64)/16,(y-64)/16);
    else editorUndoSlots[editorUndoCount-1]=editorProp(category,variant,x,y);
}
static void editorUndoLast(void){if(editorUndoCount){int n=--editorUndoCount;memcpy(editorData(),editorUndo[n],65536);editorRefresh();if(editorUndoSlots[n]>=0){Entity*e=RSDK_GET_ENTITY_GEN(editorUndoSlots[n]);if((Bridge&&e->classID==Bridge->classID)||(Decoration&&e->classID==Decoration->classID))destroyEntity(e);}}}
static void editorClearAll(void){if(!editorClear)return;editorClear();editorUndoCount=0;
    for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if((Bridge&&e->classID==Bridge->classID)||(Decoration&&e->classID==Decoration->classID))destroyEntity(e);}}
static int editorDecorationVariant(EntityDecoration*d){for(int n=0;n<editorDecorations;n++)if(editorDecorationStyles[n].animation==d->animator.animationID&&editorDecorationStyles[n].frame==d->animator.frameID)return n;return 0;}
typedef struct{int category,variant,x,y;}EditorPropRecord;
static void editorFile(int load){
    const char*file=testMode?"test-level.bin":"DesktopLevel.bin";
    EditorPropRecord props[ENTITY_COUNT];int count=0;
    if(!load){for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);
        if(Bridge&&e->classID==Bridge->classID)props[count++]=(EditorPropRecord){3,((EntityBridge*)e)->length/4-1,e->position.x>>16,e->position.y>>16};
        else if(Decoration&&e->classID==Decoration->classID)props[count++]=(EditorPropRecord){4,editorDecorationVariant((EntityDecoration*)e),e->position.x>>16,e->position.y>>16};}
        FILE*f=fopen("DesktopLevel.tmp","wb");if(!f)return;int ok=fwrite("DMGHZ001",1,8,f)==8&&fwrite(editorData(),1,65536,f)==65536&&fwrite(&count,4,1,f)==1&&fwrite(props,sizeof(props[0]),count,f)==count;
        if(fclose(f))ok=0;if(ok)MoveFileExA("DesktopLevel.tmp",file,MOVEFILE_REPLACE_EXISTING);}
    else{FILE*f=fopen(file,"rb");if(!f)return;char magic[8];uint8 data[65536];int ok=fread(magic,1,8,f)==8&&!memcmp(magic,"DMGHZ001",8)&&fread(data,1,65536,f)==65536&&fread(&count,4,1,f)==1&&count>=0&&count<=ENTITY_COUNT;
        if(ok)ok=fread(props,sizeof(props[0]),count,f)==count;fclose(f);if(!ok)return;
        editorClearAll();memcpy(editorData(),data,65536);editorRefresh();for(int n=0;n<count;n++)if((props[n].category==3&&props[n].variant>=0&&props[n].variant<4)||(props[n].category==4&&props[n].variant>=0&&props[n].variant<editorDecorations))editorProp(props[n].category,props[n].variant,props[n].x,props[n].y);}
}
void Desktop_EditorInput(void){
    RSDKControllerState*c=&ControllerInfo[CONT_P1];Entity*p=SceneInfo->entity;
    if(c->keyX.press){editorMode=0;toggleDebug();return;}
    if(c->keyA.press){editorCategory=(editorCategory+1)%5;editorVariant=0;}
    if(c->keyB.press){int count=editorVariants();if(count)editorVariant=(editorVariant+1)%count;}
    if(c->keyC.press||c->keyY.press)editorPlace(editorCategory,editorVariant,p->position.x>>16,p->position.y>>16);
}
void Desktop_EditorDraw(void){
    Entity*p=SceneInfo->entity;int x=p->position.x>>16,y=p->position.y>>16;
    int labelX=CLAMP(x-64,0,worldW-340),labelY=CLAMP(y-96,0,worldH-28);char label[160];snprintf(label,sizeof(label),"%s %d/%d\nA: category  S/D: section  Space: place",editorCategories[editorCategory],editorVariant+1,editorVariants());
    if(editorCaption){RSDK.DrawRect(labelX,labelY,340,24,0x202020,255,INK_NONE,true);editorCaption(label,labelX+4,labelY+3);spriteBounds.left=MIN(spriteBounds.left,labelX);spriteBounds.top=MIN(spriteBounds.top,labelY);spriteBounds.right=MAX(spriteBounds.right,labelX+340);spriteBounds.bottom=MAX(spriteBounds.bottom,labelY+24);}
    if(editorCategory<3){x=((x-64)/16)*16;y=((y-64)/16)*16;editorPreview(editorStamp(editorCategory,editorVariant),x,y);
        spriteBounds.left=MIN(spriteBounds.left,x);spriteBounds.top=MIN(spriteBounds.top,y);spriteBounds.right=MAX(spriteBounds.right,x+128);spriteBounds.bottom=MAX(spriteBounds.bottom,y+128);
        RSDK.DrawRect(x,y,128,1,0xFFFFFF,255,INK_NONE,true);RSDK.DrawRect(x,y+127,128,1,0xFFFFFF,255,INK_NONE,true);RSDK.DrawRect(x,y,1,128,0xFFFFFF,255,INK_NONE,true);RSDK.DrawRect(x+127,y,1,128,0xFFFFFF,255,INK_NONE,true);}
    else{Animator a={0};RSDK.SetSpriteAnimation(editorCategory==3?Bridge->aniFrames:Decoration->aniFrames,editorCategory==3?0:editorDecorationStyles[editorVariant].animation,&a,true,editorCategory==3?0:editorDecorationStyles[editorVariant].frame);RSDK.DrawSprite(&a,NULL,false);}
}
static void editorInit(void){
    HMODULE module=GetModuleHandle(NULL);
#define EDITOR_API(var,name,type) var=(type)GetProcAddress(module,"Desktop_Editor" name)
    EDITOR_API(editorCaption,"Caption",void(*)(const char*,int,int));
    EDITOR_API(editorCapture,"Capture",int(*)(void));EDITOR_API(editorCount,"Count",int(*)(int));EDITOR_API(editorStamp,"Stamp",int(*)(int,int));
    EDITOR_API(editorPaint,"Paint",void(*)(int,int,int));EDITOR_API(editorClear,"Clear",void(*)(void));EDITOR_API(editorData,"Data",void*(*)(void));
    EDITOR_API(editorRender,"Render",void(*)(int*));EDITOR_API(editorPreview,"Preview",void(*)(int,int,int));EDITOR_API(editorRefresh,"Refresh",void(*)(void));EDITOR_API(editorFloor,"Floor",int(*)(int,int,int,int,int*,int*));
#undef EDITOR_API
    if(!editorCapture || !editorCount || !editorStamp || !editorPaint || !editorClear || !editorData || !editorRender || !editorPreview || !editorRefresh || !editorFloor){editorCapture=NULL;return;}
    int total=editorCapture();char note[120];snprintf(note,sizeof(note),"EDITOR stamps=%d floor=%d slopes=%d scenery=%d",total,editorCount(0),editorCount(1),editorCount(2));logLine(note);
    editorDecorations=0;if(Decoration)for(int n=0;n<64;n++){Animator a={0};RSDK.SetSpriteAnimation(Decoration->aniFrames,n,&a,true,0);if(!a.frames)break;for(int f=0;f<a.frameCount && editorDecorations<256;f++){editorDecorationStyles[editorDecorations].animation=n;editorDecorationStyles[editorDecorations++].frame=f;}}
    snprintf(note,sizeof(note),"EDITOR decorations=%d",editorDecorations);logLine(note);
}
