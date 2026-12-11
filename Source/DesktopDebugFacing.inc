static Entity*(*debugOriginalCreate)(uint16,void*,int32,int32);
static int debugFacingClass,debugFacingValue,debugFacingPending;
static int desktopPlacementFacing(void){Entity*e=SceneInfo->entity;return (e&&DebugMode&&e->classID==DebugMode->classID?e->direction:player()->direction)&FLIP_X;}
static Entity*debugFacingCreate(uint16 cls,void*data,int32 x,int32 y){
 if(debugFacingPending&&cls==debugFacingClass){debugFacingPending=0;static Entity*(*create)(uint16,void*,int,int,int);if(!create)create=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_CreateDebugFacing");if(create){Entity*e=create(cls,data,x,y,debugFacingValue);if(e)return e;}}
 return debugOriginalCreate(cls,data,x,y);
}
static void desktopDebugSpawn(int index){
 debugOriginalCreate=RSDK.CreateEntity;debugFacingClass=DebugMode->classIDs[index];debugFacingValue=ItemBox&&debugFacingClass==ItemBox->classID?0:desktopPlacementFacing();debugFacingPending=1;RSDK.CreateEntity=debugFacingCreate;StateMachine_Run(DebugMode->spawn[index]);RSDK.CreateEntity=debugOriginalCreate;debugFacingPending=0;
}
