#include <mmsystem.h>
#define LockAudioDevice() RSDK::AudioDevice::Lock()
#define UnlockAudioDevice() RSDK::AudioDevice::Unlock()
namespace RSDK {
class AudioDevice : public AudioDeviceBase {
public:
    static void Lock();
    static void Unlock();
    static bool32 Init();
    static void Release();
    static void FrameInit();
    static void HandleStreamLoad(ChannelInfo*c,bool32){LoadStream(c);}
};
struct DesktopAudioScope {DesktopAudioScope(){AudioDevice::Lock();}~DesktopAudioScope(){AudioDevice::Unlock();}};
}
