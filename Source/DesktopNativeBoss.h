#ifndef DESKTOP_NATIVE_BOSS_H
#define DESKTOP_NATIVE_BOSS_H
#define NATIVE_BOSS_CAPACITY (848*480)
typedef struct {volatile int present,character,manual,buttons,rings,dead,score; int x,y,plane,planeX,planeY,clinging,animation,visible,deathAge,pilot,peeloutEnabled;} NativeBossPlayer;
typedef struct {volatile int ready,width,height,sequence,front,kind,age,won,lost,paused,sound,command,peelout,viewX,viewY,targetMask,aliveMask;NativeBossPlayer players[5];unsigned short pixels[2][NATIVE_BOSS_CAPACITY];volatile int keepAfterDeath,masterVolume,masterVolumeApplied;} NativeBossBridge;
#endif
