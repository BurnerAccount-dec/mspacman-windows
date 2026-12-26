// LogoPage (libfmk.so, arm64): the first page: Namco's logo on white, fading in and out over 4 seconds while the
// resources load. A touch or the select key ends it early.
#pragma once
#include "Game/CustomMenuPage.h"
#include "NamcoWorksApi/Types/Color.h"
#include <atomic>

namespace NamcoWorks { namespace System { namespace Importers { namespace Momonga { class MomongaSprite; } } } }

class LogoPage : public CustomMenuPage
{
public:
    NamcoWorks::System::Importers::Momonga::MomongaSprite *m_pLogo;     // 0x7c0
    bool m_bFirstUpdate;                                                // 0x7c8: its time is not counted
    float m_fTime;                                                      // 0x7cc: milliseconds

    static std::atomic<bool> s_bLogosFinished;      // the loading thread stops resting between resources
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    LogoPage();
    ~LogoPage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnPaint(NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::Grin::Appearance *appearance) override;
    void OnPageLoaded() override;
    void OnPageUnloaded() override;
    void DoAction(unsigned int action) override;

    void ResetCounter();
    void PaintLogo(NamcoWorks::System::Rendering::Renderer *renderer,
                   NamcoWorks::System::Importers::Momonga::MomongaSprite *sprite,
                   const NamcoWorksApi::Types::String &frame, float time, NamcoWorksApi::Types::Color color);
};
