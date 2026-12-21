class RenderDevice : public RenderDeviceBase {
public:
    struct Display { int width,height,refresh_rate; };
    struct WindowInfo { Display *displays; };
    static WindowInfo displayInfo;
    static bool Init();
    static bool ProcessEvents();
    static void CopyFrameBuffer();
    static void FlipScreen() {}
    static void Release(bool32);
    static void RefreshWindow() {}
    static void InitFPSCap();
    static bool CheckFPSCap();
    static void UpdateFPSCap();
    static bool InitShaders();
    static void LoadShader(const char*,bool32){}
    static void SetWindowTitle(){}
    static void GetWindowSize(int32*w,int32*h){*w=GetSystemMetrics(SM_CXVIRTUALSCREEN);*h=GetSystemMetrics(SM_CYVIRTUALSCREEN);}
    static bool GetCursorPos(Vector2*p){POINT pt;::GetCursorPos(&pt);p->x=pt.x;p->y=pt.y;return true;}
    static void ShowCursor(bool32){}
    static void SetupImageTexture(int32,int32,uint8*){}
    static void SetupVideoTexture_YUV420(int32,int32,uint8*,uint8*,uint8*,int32,int32,int32){}
    static void SetupVideoTexture_YUV422(int32,int32,uint8*,uint8*,uint8*,int32,int32,int32){}
    static void SetupVideoTexture_YUV444(int32,int32,uint8*,uint8*,uint8*,int32,int32,int32){}
};
struct ShaderEntry : ShaderEntryBase {};
