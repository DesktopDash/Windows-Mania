// Reuse the existing native bitmap font; no per-frame font or window allocation.
static void debugItemLabel(int index,int variant,char*out,size_t size){
 int cls=DebugMode->classIDs[index];char name[120];prettyItemName(index,name,sizeof(name));variant=MAX(0,variant);
 if(Spring&&cls==Spring->classID){int type,flip;debugSpringOrientation(variant,player()->direction,&type,&flip);const char*direction=type<2?(flip?"Down-facing":"Up-facing"):type<4?(flip?"Left-facing":"Right-facing"):(flip==0?"Up-right":flip==1?"Up-left":flip==2?"Down-right":"Down-left");snprintf(out,size,"%s spring (%s)",direction,variant&1?"Red":"Yellow");}
 else if(SignPost&&cls==SignPost->classID){const char*variants[]={"Finish","Spin only","Airborne bonus","Airborne spin only"};snprintf(out,size,"Signpost (%s)",variants[variant%4]);}
 else if(ItemBox&&cls==ItemBox->classID)snprintf(out,size,"%s monitor",monitorLabels[variant%ITEMBOX_COUNT]);
 else if(Woodrow&&cls==Woodrow->classID)snprintf(out,size,"Woodrow (%s)",variant%2?"without tree":"with tree");
 else if(legacyPlatformLabel(index,variant,out,size)){}
 else if(nativePlatformLabel(index,variant,out,size)){}
 else if(cpzPresetLabel(index,variant,out,size)){}
 else if(Spikes&&cls==Spikes->classID){const char*directions[]={"Up-facing","Down-facing","Right-facing","Left-facing"};snprintf(out,size,"%s spikes",directions[debugSpikeOrientation(variant,player()->direction)]);}
 else if(Platform&&cls==Platform->classID&&platformStyleCount)snprintf(out,size,"%s - %s",name,platformStyles[variant%platformStyleCount].label);
 else if(Player&&cls==Player->classID)snprintf(out,size,"Opponent - %s",opponentNames[variant%6]);
 else if((SpeedBooster&&cls==SpeedBooster->classID)||(HandLauncher&&cls==HandLauncher->classID)||(WallBumper&&cls==WallBumper->classID))snprintf(out,size,"%s - %s",name,WallBumper&&cls==WallBumper->classID?wallBumperDirections[variant%8]:launcherDirections[variant%8]);
 else if(ChemicalPool&&cls==ChemicalPool->classID)snprintf(out,size,"Chemical pool (%s bounce)",variant%2?"high":"normal");
 else if(StickyPlatform&&cls==StickyPlatform->classID){const char*side[]={"Top","Bottom","Right","Left"};snprintf(out,size,"Sticky platform (%s-facing, %s)",side[variant%4],variant>=4?"always moving":"on contact");}
 else if(randomVariantCount(index)>1)snprintf(out,size,"%s - variant %d/%d",name,variant%randomVariantCount(index)+1,randomVariantCount(index));
 else snprintf(out,size,"%s",name);
}
static void drawDebugCaption(void){
 drawDebugControls();
 if(!DebugMode->debugActive||editorMode||lifecycleMode||!editorCaption||DebugMode->itemID<0||DebugMode->itemID>=DebugMode->itemCount)return;
 char label[240];debugItemLabel(DebugMode->itemID,DebugMode->itemType,label,sizeof(label));int width=MIN((int)strlen(label)*8+12,worldW),height=18;
 EntityPlayer*p=player();int x=p->position.x>>16,y=p->position.y>>16,bottom=16;const SpriteFrame*f=nativeSpriteFrame?nativeSpriteFrame(&DebugMode->animator):NULL;if(f)bottom=MAX(8,f->pivotY+f->height);bottom=MAX(bottom,cpzPresetPreviewBottom(DebugMode->itemID,DebugMode->itemType));
 POINT at={originX+(int)(x*scaleX),originY+(int)(y*scaleY)};MONITORINFO mi={sizeof(mi)};RECT limits={0,0,worldW,worldH};if(GetMonitorInfo(MonitorFromPoint(at,MONITOR_DEFAULTTONEAREST),&mi)){limits=(RECT){MAX(0,wx(mi.rcMonitor.left)),MAX(0,wy(mi.rcMonitor.top)),MIN(worldW,wx(mi.rcMonitor.right)),MIN(worldH,wy(mi.rcMonitor.bottom))};}
 width=MIN(width,MAX(12,limits.right-limits.left-8));int chars=MAX(0,(width-12)/8);if(chars<(int)strlen(label))label[chars]=0;
 int left=CLAMP(x-width/2,limits.left,MAX(limits.left,limits.right-width)),top=y+bottom+12;
 // Keep the original above-preview fallback at the desktop floor.
 if(top+height>limits.bottom)top=y-bottom-height-6;
 top=CLAMP(top,limits.top,MAX(limits.top,limits.bottom-height));
 RSDK.DrawRect(left,top,width,height,0x202038,255,INK_NONE,true);editorCaption(label,left+6,top+5);
 spriteBounds.left=MIN(spriteBounds.left,left);spriteBounds.top=MIN(spriteBounds.top,top);spriteBounds.right=MAX(spriteBounds.right,left+width);spriteBounds.bottom=MAX(spriteBounds.bottom,top+height);markSpriteTiles(left,top,left+width,top+height);
}
