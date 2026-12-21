static int playerOneControllerEnabled,playerOneDevice=-1,playerOneJumpOld;
static RSDKControllerState playerOnePadInput;
static void playerOneReserve(uint8*claimed){
 if(!playerOneControllerEnabled){playerOneDevice=-1;playerOneJumpOld=0;return;}
 // The first device stays reserved through disconnects. A second controller
 // must never be promoted away from a buddy when controller one is unplugged.
 if(playerOneDevice>=32&&!controllerConnected[playerOneDevice]&&controllerCached.connected[playerOneDevice]&&controllerCached.xinputAlias[playerOneDevice]){for(int d=0;d<4;d++)if(controllerConnected[d]){playerOneDevice=d;playerOneJumpOld=0;break;}}
 if(playerOneDevice<0)for(int d=0;d<64;d++)if(controllerConnected[d]){playerOneDevice=d;playerOneJumpOld=0;break;}
 if(playerOneDevice>=0)claimed[playerOneDevice]=1;
}
static void playerOneRoute(uint8*claimed){
 memset(&playerOnePadInput,0,sizeof(playerOnePadInput));if(playerOneControllerEnabled&&playerOneDevice>=0&&controllerConnected[playerOneDevice])fillControllerInputProfile(&playerOnePadInput,&controllerPads[playerOneDevice],&playerOneJumpOld,0);else playerOneJumpOld=0;
}
static void playerOneMerge(RSDKControllerState*input){
 if(!playerOneControllerEnabled||playerOneDevice<0||menuOpen||lifecycleMode||gameplayPaused)return;
 InputState*dst[]={&input->keyLeft,&input->keyRight,&input->keyUp,&input->keyDown,&input->keyC};InputState*src[]={&playerOnePadInput.keyLeft,&playerOnePadInput.keyRight,&playerOnePadInput.keyUp,&playerOnePadInput.keyDown,&playerOnePadInput.keyC};for(int n=0;n<5;n++){dst[n]->down|=src[n]->down;dst[n]->press|=src[n]->press;}
 if(!DebugMode->debugActive){input->keyY.down|=playerOnePadInput.keyY.down;input->keyY.press|=playerOnePadInput.keyY.press;}
}
static void playerOneSet(int enabled){playerOneControllerEnabled=!!enabled;playerOneDevice=-1;playerOneJumpOld=0;memset(&playerOnePadInput,0,sizeof(playerOnePadInput));saveOption("Player1Controller",playerOneControllerEnabled);}

