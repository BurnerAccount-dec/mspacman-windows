// LoadingPage (the game's, in libfmk.so, arm64): the page shown while the game moves from one page to another. It
// would unload the old page's resources and load the new one's a frame at a time, but it is always given none to
// load, so the next update puts the new page on screen.
#pragma once
#include "NamcoWorks/Application/Page.h"

namespace NamcoWorks { namespace System { namespace Resources { class ResourceItem; } } }

class LoadingPage : public NamcoWorks::Application::Page
{
public:
    int m_nSteps;                                   // 0x5c0: the resources to unload and load
    int m_nStep;                                    // 0x5c4
    int m_nOldResources;                            // 0x5c8: 0
    int m_nNewResources;                            // 0x5cc: 0
    NamcoWorks::Application::Page *m_pOldPage;      // 0x5d8
    NamcoWorks::Application::Page *m_pNewPage;      // 0x5e8
    bool m_bShowLoading;                            // 0x5f4: an unload or load step ends the frame
    NamcoWorksApi::Types::Array<NamcoWorks::System::Resources::ResourceItem *> m_Resources;    // 0x5f8
    NamcoWorksApi::Types::nwRectT<int> m_PagesLayoutOffsets;    // 0x628: the new page's distances from the window's sides

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    LoadingPage();
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    ~LoadingPage() override;
    NamcoWorksApi::Types::String GetDescription() override;
    int OnUpdate(long long ticks) override;
    void OnPaint(NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::Grin::Appearance *appearance) override;

    void ShowLoading(bool show);
    void SetPages(NamcoWorks::Application::Page *oldPage, NamcoWorks::Application::Page *newPage);
    bool AllowNextFrame(long long ticks);
    void SetPagesLayoutOffsets(int left, int top, int right, int bottom);
    NamcoWorksApi::Types::nwRectT<int> GetPagesLayoutOffsets();
};
