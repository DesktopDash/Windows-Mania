// Native asset catalogues preserve old low-16-bit GHZ prop indexes. New saves
// encode the source act in the unused high bits of the existing variant field.
typedef struct{int animation,frame;}EditorDecorationStyle;
typedef struct{int loaded,count,choices[256],choiceCount;uint16 frames;EditorDecorationStyle styles[256];}EditorDecorationCatalog;
static EditorDecorationCatalog editorDecorationCatalogs[32];static uint16 editorDecorationFrames;
static int editorPropVariants[ENTITY_COUNT];static void*editorPropFrames[ENTITY_COUNT];
static const char*editorDecorationPath(int act){
 static const char*paths[]={"GHZ","GHZ","CPZ","CPZ","SPZ1",NULL,"FBZ","FBZ",NULL,NULL,"SSZ","SSZ","SSZ","HCZ","HCZ","MSZ","MSZ","MSZ","MSZ",NULL,NULL,NULL,NULL,NULL,"MMZ","MMZ","TMZ1","TMZ1","Phantom",NULL,"AIZ","AIZ"};return act>=0&&act<32?paths[act]:NULL;
}
static int editorDecorationAdditive(int act){return act==26||act==27;}
static EditorDecorationCatalog*editorDecorationCatalog(int act){
 if(act<0||act>=32)act=0;EditorDecorationCatalog*c=&editorDecorationCatalogs[act];if(c->loaded)return c;c->loaded=1;const char*folder=editorDecorationPath(act);if(!folder||!Decoration)return c;char path[96];snprintf(path,sizeof(path),"%s/Decoration.bin",folder);c->frames=RSDK.LoadSpriteAnimation(path,SCOPE_STAGE);
 for(int n=0;n<64;n++){Animator a={0};RSDK.SetSpriteAnimation(c->frames,n,&a,true,0);if(!a.frames)break;for(int frame=0;frame<a.frameCount&&c->count<256;frame++){if(!frame||!a.speed)c->choices[c->choiceCount++]=c->count;c->styles[c->count++]=(EditorDecorationStyle){n,frame};}}return c;
}
static void editorLoadDecorationChoices(int act){EditorDecorationCatalog*c=editorDecorationCatalog(act);editorDecorations=c->count;editorDecorationChoiceCount=c->choiceCount;editorDecorationFrames=c->frames;memcpy(editorDecorationStyles,c->styles,sizeof(c->styles));memcpy(editorDecorationChoices,c->choices,sizeof(c->choices));editorDecorationPreview=(Animator){0};editorDecorationPreviewVariant=-1;}
static int editorIsDecoration(Entity*e){if(!e||!Decoration||e->classID!=Decoration->classID)return 0;int slot=RSDK.GetEntitySlot(e);return slot>=0&&slot<ENTITY_COUNT&&editorPropFrames[slot]==((EntityDecoration*)e)->animator.frames;}
