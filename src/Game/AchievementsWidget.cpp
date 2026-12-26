// AchievementsWidget, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/AchievementsWidget.h"
#include "Game/Achievements.h"
#include "Game/CustomMenuPage.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include <algorithm>

using NamcoWorks::Grin::Layers::ImageLayer;
using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::System::Configuration::DeviceProfile;
using NamcoWorks::System::Importers::ImageData;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwRectT;

ClassDesc *AchievementsWidget::CD;

// 0x3f1ba0, with init (0x3f0fe0) and Setup (0x3f0e14): a cup, and beside it "achievement completed" over the name. It starts
// out of sight, above the window.
AchievementsWidget::AchievementsWidget(const StringUTF8 &name) : LayeredWidget("LayeredWidget")
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    int width = std::min(DeviceProfile::m_nScreenWidth, DeviceProfile::m_nScreenHeight) * 22 / 24;
    int height = std::max(DeviceProfile::m_nScreenWidth, DeviceProfile::m_nScreenHeight) / 10;
    ImageData *cup = window->GetPooledImage(ResourcesPool::IMAGE_ACHIEVEMENT);
    int cupWidth = cup->m_iWidth.m_iValue / 2;
    int cupHeight = cup->m_iHeight.m_iValue / 2;
    int cupX = cupWidth * 3 / 4;
    int cupY = (height - cupHeight) / 2;
    int textX = cupX + cupWidth;
    int textWidth = width - textX * 2;

    RichTextWidget *title = CustomMenuPage::CreateStandardRichTextWidgetWithKey(String("ACHIEVEMENT_COMPLETED"),
        nwRectT<int>(textX, cupY, textWidth, height / 2 - cupY), String("BUTTON_TEXT_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
    int titleBottom = std::max(title->m_Layout.bottom, height / 2);
    int line = window->GetPooledResourceFont(ResourcesPool::FONT_LARGE)->GetFontHeight();
    RichTextWidget *text = CustomMenuPage::CreateStandardRichTextWidgetWithValue(name, nwRectT<int>(textX, titleBottom, textWidth, line),
        String("HELP_TEXT_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
    height = height + (titleBottom - height / 2) + (text->m_Layout.bottom - text->m_Layout.top - line);

    SetReceiveInput(false);
    SetLayout((DeviceProfile::m_nScreenWidth - width) / 2, -height, width, height);
    CustomMenuPage::AddNineGridImageLayer(window->GetPooledSprite(ResourcesPool::SPRITE_ACHIEVEMENT_BORDER), this, width, height);
    ImageLayer *picture = AddImageLayer("ACHIEVEMNTS_ICON_LAYER_NAME", 0);
    picture->SetImageName(cup->m_sSource.c_str());
    picture->SetTextureCoordinates(0, 0, cup->m_iWidth.m_iValue, cup->m_iHeight.m_iValue);
    picture->SetLayout(cupX, cupY, cupWidth, cupHeight);
    picture->SetPaintMode(1);
    title->SetParent(this);
    text->SetParent(this);
    SetParent(NamcoWorks::Grin::Desktop::m_pInstance);
}

// 0x3b6cd4
AchievementsWidget::~AchievementsWidget()
{
    if (Achievements::m_pKernelModuleInst != nullptr)
        Achievements::m_pKernelModuleInst->m_pWidget = nullptr;
}

// 0x2b47cc
ClassDesc *AchievementsWidget::GetCD()
{
    return CD;
}

// 0x3638b8
bool AchievementsWidget::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355d50
bool AchievementsWidget::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}
