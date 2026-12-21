// Each tile keeps its own window identity; its upload is cropped to this frame's
// drawn bounds. Empty windows are hidden before occupied ones are updated.

static void presentSpriteTiles(void){
 int cols=(physicalW+511)/512,rows=(physicalH+511)/512,total=MIN(128,cols*rows),count=0;
 unsigned char occupied[128]={0};BLENDFUNCTION blend={AC_SRC_OVER,0,(BYTE)sceneOpacity,AC_SRC_ALPHA};
 for(int tile=0;tile<total;tile++){if(!spriteTiles[tile])continue;
  RECT*r=&spriteTileBounds[tile];int l=r->left,t=r->top,w=r->right-l,h=r->bottom-t;
  for(int y=t;y<t+h&&!occupied[tile];y++){int sy=CLAMP((int)(y/scaleY),0,worldH-1);for(int x=l;x<l+w;x++){int index=sy*ScreenInfo->pitch+xSamples[x];if(compositePixel(index,ScreenInfo->frameBuffer[index])>>24){occupied[tile]=1;break;}}}
 }
 // Hide emptied regions before uploading the character at its new position.
 for(int tile=0;tile<total;tile++)if(visibleSpriteTiles[tile]&&!occupied[tile]){ShowWindow(spriteWindows[tile+1],SW_HIDE);visibleSpriteTiles[tile]=0;}
 // A transparent owner retains focus when all characters fly off-screen.
 if(spriteWindowVisible<0){pixels[0]=0;POINT dst={originX+testDisplayOffsetX,originY},src={0,0};SIZE empty={1,1};UpdateLayeredWindow(overlay,NULL,&dst,&empty,memoryDC,&src,0,&blend,ULW_ALPHA);ShowWindow(overlay,SW_SHOWNOACTIVATE);spriteWindowVisible=0;}
 for(int tile=0;tile<total;tile++){if(!occupied[tile])continue;
  RECT*r=&spriteTileBounds[tile];int l=r->left,t=r->top,w=r->right-l,h=r->bottom-t;
  int lastY=-1;for(int y=t;y<t+h;y++){int sy=CLAMP((int)(y/scaleY),0,worldH-1);if(sy==lastY){memcpy(pixels+y*physicalW+l,pixels+(y-1)*physicalW+l,w*4);continue;}lastY=sy;for(int x=l;x<l+w;){int end=MIN(l+w,xSampleEnds[x]),index=sy*ScreenInfo->pitch+xSamples[x];uint32 c=compositePixel(index,ScreenInfo->frameBuffer[index]);do{pixels[y*physicalW+x++]=c;}while(x<end);}}
  HWND window=spriteWindows[tile+1];if(!window){window=CreateWindowExA(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|(focusOnClick?0:WS_EX_NOACTIVATE),"DesktopManiaOverlay","Sonic Windows Mania sprites",WS_POPUP,originX+testDisplayOffsetX+l,originY+t,w,h,overlay,NULL,GetModuleHandle(NULL),NULL);spriteWindows[tile+1]=window;spriteWindowCount=MAX(spriteWindowCount,tile+2);}
  if(window){POINT dst={originX+testDisplayOffsetX+l,originY+t},src={l,t};SIZE size={w,h};if(UpdateLayeredWindow(window,NULL,&dst,&size,memoryDC,&src,0,&blend,ULW_ALPHA)){if(!visibleSpriteTiles[tile])ShowWindow(window,SW_SHOWNOACTIVATE);visibleSpriteTiles[tile]=1;presented++;}}count++;
 }
 spriteWindowVisible=count;
}


