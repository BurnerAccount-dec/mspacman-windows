// InitialLoadingPage (libfmk.so, arm64): the page after the logo, animated until the loading thread is done.
#pragma once
#include "Game/CustomMenuPage.h"

class InitialLoadingPage : public CustomMenuPage
{
public:
    enum {
        STATE_LOADING = 0,
        STATE_RELOAD = 2,       // everything loaded again after a download; never set in this version
        STATE_DONE = 3
    };

    long long m_nTime;          // 0x7c0: of the animation, milliseconds
    int m_nLoaded;              // 0x7c8
    int m_nLoadedAtStart;       // 0x7cc
    int m_nTotal;               // 0x7d0
    int m_eState;               // 0x7d4
    long long m_nStartTime;     // 0x7e0: only for the log

    static bool m_bIgnoreFirstFrame;
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    InitialLoadingPage();
    ~InitialLoadingPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int OnUpdate(long long ticks) override;
    void OnPaint(NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::Grin::Appearance *appearance) override;
    void OnPageLoaded() override;
    void OnPageUnloaded() override;
    void DoAction(unsigned int action) override;

    static void PaintLoading(unsigned long long time, int width, int height, NamcoWorks::System::Rendering::Renderer *renderer,
                             NamcoWorks::Grin::Appearance *appearance, bool blank);
    static void PaintLoadingPacManAttract(unsigned long long time, int width, int height,
                                          NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::Grin::Appearance *appearance);
};
