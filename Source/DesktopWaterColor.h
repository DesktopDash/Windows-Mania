#ifndef DESKTOP_WATER_COLOR_H
#define DESKTOP_WATER_COLOR_H
// Match RSDK's subtractLookupTable and RGB565 green-channel quantization.
// Native INK_SUB subtracts the inverse source color, not the source itself.
static inline unsigned short desktopWaterPoolColor(unsigned short pixel,int rgb){
 int dr=(255*(31-((rgb>>19)&31)))>>8,dg=(255*(31-((rgb>>11)&31)))>>8,db=(255*(31-((rgb>>3)&31)))>>8;
 int r=(pixel>>11)-dr,g=((pixel>>5)&63)-2*dg,b=(pixel&31)-db;
 return (unsigned short)(((r>0?r:0)<<11)|((g>0?g:0)<<5)|(b>0?b:0));
}
#endif
