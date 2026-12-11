static InputState debugRotateKey;
static int debugRotationItem=-1,debugRotationVariant=-1,debugRotationTurns,debugPlacementAutomatic;
static int debugPlacementTurns(void){return !debugPlacementAutomatic&&DebugMode->debugActive&&!editorMode&&debugRotationItem==DebugMode->itemID&&debugRotationVariant==DebugMode->itemType?debugRotationTurns:0;}
static void debugRotateSelection(void){
    if(debugRotationItem!=DebugMode->itemID||debugRotationVariant!=DebugMode->itemType){debugRotationItem=DebugMode->itemID;debugRotationVariant=DebugMode->itemType;debugRotationTurns=0;}
    int cls=DebugMode->classIDs[DebugMode->itemID];
    if((Spring&&cls==Spring->classID)||(Spikes&&cls==Spikes->classID))debugRotationTurns=(debugRotationTurns+1)&3;
    else if(SpeedBooster&&cls==SpeedBooster->classID||HandLauncher&&cls==HandLauncher->classID){
        // Native launchers already carry rotation in their variants.
        const int clockwise[]={3,2,0,1,7,6,4,5};DebugMode->itemType=clockwise[DebugMode->itemType%8];debugRotationVariant=DebugMode->itemType;
    }
    else if(WallBumper&&cls==WallBumper->classID){const int clockwise[]={1,6,3,4,5,2,7,0};DebugMode->itemType=clockwise[DebugMode->itemType%8];debugRotationVariant=DebugMode->itemType;}
    else player()->direction=(player()->direction^FLIP_X)&FLIP_X;
}
static void debugSpringOrientation(int variant,int facing,int*type,int*flip){
    *type=variant%6;*flip=*type>=2?(facing&FLIP_X):0;int turns=debugPlacementTurns();
    if(*type<4){int compass=*type<2?0:(*flip?3:1);compass=(compass+turns)&3;*type=(*type&1)+(compass&1?2:0);*flip=compass==2?FLIP_Y:compass==3?FLIP_X:0;}
    else {int compass=*flip?3:0;compass=(compass+turns)&3;const int flips[]={0,FLIP_Y,FLIP_X|FLIP_Y,FLIP_X};*flip=flips[compass];}
}
static int debugSpikeOrientation(int variant,int facing){
    int type=variant%4;if(type>=2)type^=facing&FLIP_X;
    const int compass[]={0,2,1,3},types[]={0,2,1,3};return types[(compass[type]+debugPlacementTurns())&3];
}
static void monitorPreview(void){int saved=SceneInfo->entity->direction;SceneInfo->entity->direction=FLIP_NONE;ItemBox_DebugDraw();SceneInfo->entity->direction=saved;}
