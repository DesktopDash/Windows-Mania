// Categories select from the master Debug catalogue. Random spawning keeps
// that entire catalogue and its independent type selections.
static const char*debugCategoryNames[]={"Normal","Items","Enemies","Level objects","Chemical Plant","Green Hill","Studiopolis"};
static int debugCategory,debugCategoryHeader,debugHintSeen,debugHintStart,debugLastActive;
static InputState debugCategoryKey;
static int debugEnemyEntry(int index){int cls=DebugMode->classIDs[index];
#define BADNIK(name) if(name&&cls==name->classID)return 1;
 BADNIK(Motobug) BADNIK(BuzzBomber) BADNIK(Crabmeat) BADNIK(Newtron) BADNIK(Splats) BADNIK(Chopper) BADNIK(Batbrain) BADNIK(Rhinobot)
 BADNIK(Grabber) BADNIK(Spiny) BADNIK(Canista) BADNIK(MicDrop) BADNIK(Blaster) BADNIK(Technosqueek) BADNIK(Woodrow) BADNIK(Dango) BADNIK(Kabasira) BADNIK(Blastoid) BADNIK(Vultron) BADNIK(Octus) BADNIK(Fireworm) BADNIK(MatryoshkaBom) BADNIK(FlasherMKII) BADNIK(CaterkillerJr) BADNIK(Shutterbug) BADNIK(Tubinaut)
#undef BADNIK
 return 0;
}
static int debugCollectibleEntry(int index){int cls=DebugMode->classIDs[index];return Ring&&cls==Ring->classID||ItemBox&&cls==ItemBox->classID||StarPost&&cls==StarPost->classID||SpecialRing&&cls==SpecialRing->classID||SignPost&&cls==SignPost->classID;}
static int debugItemZone(int);
static int spz2DebugEntry(int);
static int debugCategoryAccept(int index,int category){
 if(index<0||index>=DebugMode->itemCount)return 0;int cls=DebugMode->classIDs[index],cpz=cpzDebugEntry(index);
 switch(category){case 0:return 1;case 1:return debugCollectibleEntry(index);case 2:return debugEnemyEntry(index);case 3:return cls!=Player->classID&&!debugEnemyEntry(index)&&!debugCollectibleEntry(index);case 4:return debugItemZone(index)==1||cpz||Grabber&&cls==Grabber->classID||Spiny&&cls==Spiny->classID||SpeedBooster&&cls==SpeedBooster->classID;case 5:return debugItemZone(index)==0||ghzDebugEntry(index)||debugEnemyEntry(index)&&debugItemZone(index)==0;case 6:return debugItemZone(index)==2||spz2DebugEntry(index);default:return 0;}
}
static int debugCategoryCount(int category){int count=0;for(int n=0;n<DebugMode->itemCount;n++)count+=debugCategoryAccept(n,category);return count;}
// Order a view of the catalogue; stable master IDs keep random selections intact.
static int debugItemZone(int index){
 const char*name=itemName(index);const char*zones[]={"Green Hill","Chemical Plant","Studiopolis","Flying Battery","Press Garden","Stardust Speedway","Hydrocity","Mirage Saloon","Oil Ocean","Lava Reef","Metallic Madness","Titanic Monarch","Angel Island"};
 for(int n=0;n<13;n++)if(!strncmp(name,zones[n],strlen(zones[n])))return n;return debugEnemyEntry(index)?0:-1;
}
static const char*debugSortName(int index){const char*name=itemName(index),*split=strstr(name," - ");return split?split+3:name;}
static int debugSortedMaster[DEBUGMODE_OBJECT_COUNT],debugSortedCount=-1;
static int debugItemGroup(int index){return debugEnemyEntry(index)?1:debugCategoryAccept(index,3)?2:0;}
static int debugItemBefore(int left,int right){int lg=debugItemGroup(left),rg=debugItemGroup(right);if(lg!=rg)return lg<rg;int l=debugItemZone(left),r=debugItemZone(right);if(l!=r)return l<r;if(l<0)return left<right;int lp=Platform&&DebugMode->classIDs[left]==Platform->classID,rp=Platform&&DebugMode->classIDs[right]==Platform->classID;if(lp!=rp)return lp<rp;if(lp&&rp){int art=platformArtworkOrder(left)-platformArtworkOrder(right);if(art)return art<0;}int order=lstrcmpiA(debugSortName(left),debugSortName(right));return order?order<0:left<right;}
static void debugBuildOrder(void){if(debugSortedCount==DebugMode->itemCount)return;debugSortedCount=DebugMode->itemCount;for(int n=0;n<debugSortedCount;n++){int at=n;while(at>0&&debugItemBefore(n,debugSortedMaster[at-1])){debugSortedMaster[at]=debugSortedMaster[at-1];at--;}debugSortedMaster[at]=n;}}
static int debugMasterIndex(int position){debugBuildOrder();return debugSortedMaster[position];}
static int debugCategoryView(int*out){debugBuildOrder();int count=0;for(int n=0;n<debugSortedCount;n++)if(debugCategoryAccept(debugSortedMaster[n],debugCategory))out[count++]=debugSortedMaster[n];return count;}
static void debugSelectFirst(void){int view[DEBUGMODE_OBJECT_COUNT];if(debugCategoryView(view)){DebugMode->itemID=view[0];DebugMode->itemType=0;}}
static void debugSelectStep(int direction){debugRotationItem=-1;debugRotationTurns=0;int view[DEBUGMODE_OBJECT_COUNT],count=debugCategoryView(view);if(!count)return;int at=-1;for(int n=0;n<count;n++)if(view[n]==DebugMode->itemID){at=n;break;}DebugMode->itemID=view[at<0?(direction<0?count-1:0):(at+direction+count)%count];DebugMode->itemType=0;}
static void debugVariantStep(int direction){debugRotationItem=-1;debugRotationTurns=0;int count=MAX(1,randomVariantCount(DebugMode->itemID));DebugMode->itemType=(DebugMode->itemType+direction+count)%count;}
static void debugObserve(void){
 int active=DebugMode->debugActive&&!editorMode;if(active&&!debugLastActive){debugRotationItem=-1;debugRotationTurns=0;debugCategory=0;debugCategoryHeader=0;debugHintSeen=1;debugHintStart=frames;if(!debugCategoryAccept(DebugMode->itemID,0))debugSelectFirst();}debugLastActive=active;
}
static void debugCycleCategory(void){for(int n=0;n<sizeof(debugCategoryNames)/sizeof(debugCategoryNames[0]);n++){debugCategory=(debugCategory+1)%(sizeof(debugCategoryNames)/sizeof(debugCategoryNames[0]));if(debugCategoryCount(debugCategory))break;}debugCategoryHeader=debugCategory!=0;debugHintSeen=1;debugHintStart=frames;debugSelectFirst();}
int Desktop_DebugInput(void){
 debugObserve();RSDKControllerState*c=&ControllerInfo[CONT_P1];if(c->keyX.press){debugLastActive=0;debugCategoryHeader=0;return 0;}
 if(debugRotateKey.press)debugRotateSelection();
 else if(debugCategoryKey.press)debugCycleCategory();
 else if(c->keyA.press)debugSelectStep(1);
 else if(c->keyA.down){if(c->keyC.press||c->keyY.press)debugSelectStep(-1);if(c->keyB.press)debugVariantStep(-1);}
 else if(c->keyC.press||c->keyY.press){if(desktopSpawnAllowed())desktopDebugSpawn(DebugMode->itemID);}
 else if(c->keyB.press)debugVariantStep(1);
 return 1;
}
static int debugHintAlpha(void){if(debugCategoryHeader&&debugCategory!=0)return 255;if(!debugHintSeen)return 0;int age=frames-debugHintStart;return age<=180?255:MAX(0,255-(age-180)*255/30);}
static void drawDebugControls(void){
 if(!DebugMode->debugActive||editorMode||lifecycleMode||!editorCaption)return;int alpha=debugHintAlpha();if(!alpha)return;
 EntityPlayer*p=player();POINT at={originX+(int)((p->position.x>>16)*scaleX),originY+(int)((p->position.y>>16)*scaleY)};MONITORINFO mi={sizeof(mi)};int l=0,t=0,r=worldW;
 if(GetMonitorInfo(MonitorFromPoint(at,MONITOR_DEFAULTTONEAREST),&mi)){l=MAX(0,wx(mi.rcMonitor.left));t=MAX(0,wy(mi.rcMonitor.top));r=MIN(worldW,wx(mi.rcMonitor.right));}
 int x=l+12,y=t+12,w=MIN(480,r-l-24),h=34;if(w<=0)return;char label[240];snprintf(label,sizeof(label),"Debug - %s\nTab: category   A/D: item   S: variant   C: rotate\nArrows: move   Z/Space: place   X: exit",debugCategoryNames[debugCategory]);
 static uint32 behind[480*34];if(alpha<255)for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){int n=(y+yy)*ScreenInfo->pitch+x+xx;uint16 c=ScreenInfo->frameBuffer[n];behind[yy*w+xx]=c==0xF81F?0:compositePixel(n,c);}
 RSDK.DrawRect(x,y,w,h,0x202038,255,INK_NONE,true);editorCaption(label,x+6,y+5);
 if(alpha<255){for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){int n=(y+yy)*ScreenInfo->pitch+x+xx;uint16 color=ScreenInfo->frameBuffer[n];uint32 old=behind[yy*w+xx];int red=((color>>11)*255/31)*alpha/255+((old>>16)&255)*(255-alpha)/255,green=(((color>>5)&63)*255/63)*alpha/255+((old>>8)&255)*(255-alpha)/255,blue=((color&31)*255/31)*alpha/255+(old&255)*(255-alpha)/255,a=alpha+(old>>24)*(255-alpha)/255;uint16 packed=((red>>3)<<11)|((green>>2)<<5)|(blue>>3);ScreenInfo->frameBuffer[n]=composite565[n]=packed;compositePixels[n]=((uint32)a<<24)|(red<<16)|(green<<8)|blue;}hasCompositePixels=1;}
 spriteBounds.left=MIN(spriteBounds.left,x);spriteBounds.top=MIN(spriteBounds.top,y);spriteBounds.right=MAX(spriteBounds.right,x+w);spriteBounds.bottom=MAX(spriteBounds.bottom,y+h);markSpriteTiles(x,y,x+w,y+h);
}
