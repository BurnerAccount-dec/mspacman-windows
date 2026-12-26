// NamcoWorks::Application::Page and DummyPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Application/Page.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Modules/Registry/nwRegistry.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Text/TextRenderer.h"

namespace NamcoWorks { namespace Application {

using NamcoWorksApi::Streams::Stream;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using Modules::Registry::nwRegistry;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nwObject;
using System::Rendering::Renderer;
using System::Text::TextRenderer;

ClassDesc *Page::CD;
ClassDesc *DummyPage::CD;

// 0x3d18cc: the appearance's fourth font
Page::Page(const char *name) : Widget(name), m_pGame(nullptr)
{
    SetSystemFontIndex(3);
    DoAddProperties();
}

// 0x3d197c
void *Page::InstantiateClass()
{
    return new Page("Page");
}

// 0x2b386c
ClassDesc *Page::GetCD()
{
    return CD;
}

// 0x363570
bool Page::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354f0c
bool Page::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3d1a44
Page::~Page()
{
}

// 0x327ce8
String Page::GetDescription()
{
    return String("Page");
}

// 0x394908
void Page::DoAddProperties()
{
    Widget::DoAddProperties();
    AddCategory("Import");
    AddProperty("Source", "m_sSourceFile", &m_sSourceFile);
}

// 0x391940: always the size of its parent
int Page::OnUpdate(long long ticks)
{
    Widget::OnUpdate(ticks);
    FitToParent();
    return 0;
}

// 0x2bd26c: unloaded first
void Page::DeleteAllChildren()
{
    OnPageUnloaded();
    Container::DeleteAllChildren();
}

// 0x38ab78
bool Page::OnTouch(TouchOutputEvent *event)
{
    return Widget::OnTouch(event);
}

// 0x352400: a page with no children shows the appearance's generic background 10 pixels in, untextured, in the
// background colour, and its caption in the middle in the text colour, shrunk in steps of 0.08 until it fits
void Page::OnPaint(Renderer *renderer, Grin::Appearance *appearance)
{
    int children = GetChildren().m_nCount;
    if (children != 0) {
        return;
    }
    renderer->PushColor();
    renderer->SetColor(*GetBkgColor());
    int unit = children;
    renderer->SetTexture(unit, nullptr);
    appearance->DrawGenericBackground(renderer, 10, 10, (m_Layout.right - m_Layout.left) - 0x14,
                                      (m_Layout.bottom - m_Layout.top) - 0x14);
    String caption(m_sCaption.c_str());
    TextRenderer text(GetFont(), 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
    text.m_Color = *GetTxtColor();
    nwRectT<int> metrics;
    float scale = 1.0f;
    while (true) {
        text.GetMetrics(caption, &metrics, 0);
        int width = metrics.right - metrics.left;
        if (scale == 0.0f || width <= m_Layout.right - m_Layout.left) {
            break;
        }
        scale = scale - 0.08f;
        if (scale <= 0.0f) {
            scale = 0.0f;
        }
        text.m_fScaleX = text.m_fBaseScaleX * scale;
        text.m_fScaleY = text.m_fBaseScaleY * scale;
    }
    text.DrawStringLite(caption, ((m_Layout.right - m_Layout.left) - (metrics.right - metrics.left)) / 2,
                        ((m_Layout.bottom - m_Layout.top) - (metrics.bottom - metrics.top)) / 2, 0, 0x10001);
    renderer->PopColor();
}

// 0x38d1d8: placed over the whole parent
void Page::OnParentResized()
{
    Container *parent = GetParent();
    SetPosition(0, 0);
    if (parent != nullptr) {
        Widget *widget = (Widget *)parent;
        SetSize(widget->m_Layout.right - widget->m_Layout.left, widget->m_Layout.bottom - widget->m_Layout.top);
    }
    Widget::OnParentResized();
}

// 0x2b60f4
void Page::OnPageLoaded()
{
}

// 0x2b60f8
void Page::OnPageUnloaded()
{
}

// 0x2b60fc
void Page::OnPostLoad()
{
}

// 0x3d92f4: none
void Page::SetExtraResources()
{
    m_ExtraResources.Resize(0);
}

// 0x2b387c
bool Page::UseLoadingPage()
{
    return false;
}

// 0x2dadb8
void Page::SetGameInstance(Game *game)
{
    m_pGame = game;
}

// 0x326444: the class name and the page's size, "MenuMainPage_480_320.grin"
String Page::GetSerializedPageFileName()
{
    String name;
    name.Printf("%s_%d_%d.grin", GetCD()->m_sName.c_str(), m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
    return name;
}

// 0x3264c8: the page's key in the registry, when there is a registry
Stream *Page::GetSerializedPageStream()
{
    nwRegistry *registry = nwRegistry::m_pKernelModuleInst;
    if (nwRegistry::m_pKernelModuleInst == nullptr) {
        return nullptr;
    }
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    String name;
    name.Printf("%s_%d_%d.grin", GetCD()->m_sName.c_str(), width, height);
    return registry->ReadKey(name.c_str());
}

// 0x351284: the page written to its key, and the registry saved
void Page::Serialize()
{
    nwRegistry *registry = nwRegistry::m_pKernelModuleInst;
    if (nwRegistry::m_pKernelModuleInst == nullptr) {
        return;
    }
    Stream *stream = registry->WriteKey(GetSerializedPageFileName().c_str());
    nwObject::Serialize(this, stream);
    stream->Close();
    registry->SaveRegistry();
}

// 0x35fa7c: the tree read from its key merged into the page
void Page::Deserialize()
{
    Stream *stream = GetSerializedPageStream();
    if (stream == nullptr) {
        return;
    }
    Grin::Container *tree = (Grin::Container *)nwObject::Deserialize(stream);
    if (tree != nullptr) {
        MergeTree(tree);
        tree->DeleteAllChildren();
        delete tree;
    }
    stream->Close();
}

// 0x3d1a6c: named Page
DummyPage::DummyPage() : Page("Page"), m_i5c0(0)
{
    DoAddProperties();
}

// 0x3d1ad0
void *DummyPage::InstantiateClass()
{
    return new DummyPage();
}

// 0x2b4d6c
ClassDesc *DummyPage::GetCD()
{
    return CD;
}

// 0x3636d8
bool DummyPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354144
bool DummyPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3d1b38
DummyPage::~DummyPage()
{
}

// 0x327c58
String DummyPage::GetDescription()
{
    return String("DummyPage");
}

// 0x39494c
void DummyPage::DoAddProperties()
{
    Page::DoAddProperties();
}

// 0x391968
int DummyPage::OnUpdate(long long ticks)
{
    Page::OnUpdate(ticks);
    return 0;
}

// 0x35264c
void DummyPage::OnPaint(Renderer *renderer, Grin::Appearance *appearance)
{
    Page::OnPaint(renderer, appearance);
}

// 0x2b4d7c
void DummyPage::OnPageLoaded()
{
}

// 0x2b4d80
void DummyPage::OnPageUnloaded()
{
}

} }
