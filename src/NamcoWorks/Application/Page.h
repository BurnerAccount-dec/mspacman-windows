// NamcoWorks::Application::Page and DummyPage (libfmk.so, arm64): a page is a full-window widget the game shows one
// at a time (menus, the game itself), with the resources it needs and a layout it can read back from the registry.
#pragma once
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/System/IO/FileDescriptor.h"

namespace NamcoWorksApi { namespace Streams { class Stream; } }

namespace NamcoWorks { namespace Application {

class Game;

class Page : public Grin::Widget
{
public:
    Game *m_pGame;                                                      // 0x540
    NamcoWorksApi::Types::Array<System::IO::FileDescriptor> m_ExtraResources;  // 0x548: loaded with the page
    System::Reflection::nw_property_string m_sSourceFile;               // 0x578: "Source"; not read by the library

    static System::Reflection::ClassDesc *CD;

    Page(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~Page() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void DoAddProperties() override;
    int OnUpdate(long long ticks) override;
    void DeleteAllChildren() override;
    bool OnTouch(TouchOutputEvent *event) override;
    void OnPaint(System::Rendering::Renderer *renderer, Grin::Appearance *appearance) override;
    void OnParentResized() override;
    virtual void OnPageLoaded();                // 0x248
    virtual void OnPageUnloaded();              // 0x250
    virtual void OnPostLoad();                  // 0x258
    virtual void SetExtraResources();           // 0x260
    virtual bool UseLoadingPage();              // 0x268

    void SetGameInstance(Game *game);
    NamcoWorksApi::Types::String GetSerializedPageFileName();
    NamcoWorksApi::Streams::Stream *GetSerializedPageStream();
    void Serialize();
    void Deserialize();
};

class DummyPage : public Page
{
public:
    int m_i5c0;     // 0x5c0: 0; not read by the library

    static System::Reflection::ClassDesc *CD;

    DummyPage();
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~DummyPage() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void DoAddProperties() override;
    int OnUpdate(long long ticks) override;
    void OnPaint(System::Rendering::Renderer *renderer, Grin::Appearance *appearance) override;
    void OnPageLoaded() override;
    void OnPageUnloaded() override;
};

} }
