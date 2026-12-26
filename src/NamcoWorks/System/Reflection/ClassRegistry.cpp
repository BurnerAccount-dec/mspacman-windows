// The start-up registration of every reflected class in libfmk.so, in the order of the library's static
// initialiser (_INIT_0): a class's ID is its position here, so the order must not change.
// A class not rewritten yet is still registered, so the IDs stay right; its CD and factory are commented out until
// it is rewritten. A class whose other members some rewritten code needs keeps its CD with no factory.
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Importers/DataImporter.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Rendering/RenderContext.h"
#include "NamcoWorks/Modules/RendererOpenGL11/DefaultRendererOpenGL11.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorks/System/Events/EventDispatcher.h"
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorks/Grin/GrinItem.h"
#include "NamcoWorks/Grin/WidgetEvent.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/DynamicLayout.h"
#include "NamcoWorks/Grin/Effects/GradientFill.h"
#include "NamcoWorks/Grin/Layers/ColorLayer.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Layers/Layer.h"
#include "NamcoWorks/Grin/Layers/MomongaLayer.h"
#include "NamcoWorks/Grin/Layers/NineGridLayer.h"
#include "NamcoWorks/Grin/Layers/TextLayer.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Features.h"
#include "NamcoWorks/Grin/InputEvents.h"
#include "NamcoWorks/Grin/Standard/Timer.h"
#include "NamcoWorks/Grin/Standard/Button.h"
#include "NamcoWorks/Grin/Standard/Frame.h"
#include "NamcoWorks/Grin/Standard/SizeWidget.h"
#include "NamcoWorks/Grin/Standard/Static.h"
#include "NamcoWorks/Grin/Standard/SelectableList.h"
#include "NamcoWorks/Grin/Standard/Window.h"
#include "NamcoWorks/System/Instruments/Profiler.h"
#include "NamcoWorks/Modules/Registry/nwRegistry.h"
#include "Game/Achievements.h"
#include "Game/AchievementsWidget.h"
#include "Game/AttractPresentationPage.h"
#include "Game/CustomMenuButton.h"
#include "Game/CustomMenuPage.h"
#include "Game/CustomMenuScrollableContainer.h"
#include "Game/CustomScrollableText.h"
#include "Game/EULAPopupPage.h"
#include "Game/GamePage.h"
#include "Game/GradientLayer.h"
#include "Game/InitialLoadingPage.h"
#include "Game/LeaderboardSpecific.h"
#include "Game/LoadingPage.h"
#include "Game/LogoPage.h"
#include "Game/MazeWidget.h"
#include "Game/MenuContinueGamePage.h"
#include "Game/MenuGameWonPage.h"
#include "Game/MenuHelpPage.h"
#include "Game/MenuMainPage.h"
#include "Game/MenuMyProfileAchievementsPage.h"
#include "Game/MenuMyProfileHighscorePage.h"
#include "Game/MenuMyProfilePage.h"
#include "Game/MenuOptionsPage.h"
#include "Game/MenuPausePage.h"
#include "Game/MenuQuitAppConfirmPage.h"
#include "Game/MenuQuitGameConfirmPage.h"
#include "Game/MenuResultPage.h"
#include "Game/MenuStartPage.h"
#include "Game/MenuTutorialPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/TitlePage.h"
#include "NamcoWorks/Application/Game.h"
#include "NamcoWorks/Application/Page.h"
#include "NamcoWorks/Modules/BrowserManager.h"
#include "NamcoWorks/Modules/BrowserLaunch.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/Grin/Standard/HyperLink.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"

namespace NamcoWorks { namespace System { namespace Reflection {

void RegisterClasses()
{
    ClassLibrary *library = ClassLibrary::Instance();
    MazeWidget::CD = library->CreateClassDesc("MazeWidget", MazeWidget::InstantiateClass, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PackMazeWidget::CD = */ library->CreateClassDesc("PackMazeWidget", nullptr /* PackMazeWidget::InstantiateClass */, "MazeWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PatternWidget::CD = */ library->CreateClassDesc("PatternWidget", nullptr /* PatternWidget::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    PacManTEWindow::CD = library->CreateClassDesc("PacManTEWindow", PacManTEWindow::InstantiateClass, "Window", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* TextPackagesManager::CD = */ library->CreateClassDesc("TextPackagesManager", nullptr /* TextPackagesManager::InstantiateClass */, "TextManager", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MenuItem::CD = */ library->CreateClassDesc("MenuItem", nullptr /* MenuItem::InstantiateClass */, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* CustomMenuBadge::CD = */ library->CreateClassDesc("CustomMenuBadge", nullptr /* CustomMenuBadge::InstantiateClass */, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    CustomMenuButton::CD = library->CreateClassDesc("CustomMenuButton", nullptr /* CustomMenuButton::InstantiateClass */, "CustomMenuButtonInterface", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    CustomMenuButtonInterface::CD = library->CreateClassDesc("CustomMenuButtonInterface", nullptr, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    /* CustomMenuButtonsRow::CD = */ library->CreateClassDesc("CustomMenuButtonsRow", nullptr /* CustomMenuButtonsRow::InstantiateClass */, "CustomMenuButtonInterface", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* CustomMenuButtonsRowScroll::CD = */ library->CreateClassDesc("CustomMenuButtonsRowScroll", nullptr /* CustomMenuButtonsRowScroll::InstantiateClass */, "CustomMenuButtonInterface", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* CustomMenuNotification::CD = */ library->CreateClassDesc("CustomMenuNotification", nullptr /* CustomMenuNotification::InstantiateClass */, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    CustomMenuPage::CD = library->CreateClassDesc("CustomMenuPage", CustomMenuPage::InstantiateClass, "Page", "SupportsKeyInput", "SupportsTrackBallInput", "SupportsAccelerometerInput", nullptr, nullptr, nullptr, false, false);
    CustomMenuScrollableContainer::CD = library->CreateClassDesc("CustomMenuScrollableContainer", CustomMenuScrollableContainer::InstantiateClass, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    CustomMenuTextAppearance::CD = library->CreateClassDesc("CustomMenuTextAppearance", CustomMenuTextAppearance::InstantiateClass, "Appearance", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    CustomScrollableText::CD = library->CreateClassDesc("CustomScrollableText", nullptr /* CustomScrollableText::InstantiateClass */, "CustomMenuScrollableContainer", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MazeMenuButton::CD = */ library->CreateClassDesc("MazeMenuButton", nullptr /* MazeMenuButton::InstantiateClass */, "CustomMenuButtonInterface", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* AskForDownloadLocationPage::CD = */ library->CreateClassDesc("AskForDownloadLocationPage", nullptr /* AskForDownloadLocationPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    AttractPresentationPage::CD = library->CreateClassDesc("AttractPresentationPage", AttractPresentationPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    EULAPopupPage::CD = library->CreateClassDesc("EULAPopupPage", EULAPopupPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    GamePage::CD = library->CreateClassDesc("GamePage", GamePage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* GenericOneWayPage::CD = */ library->CreateClassDesc("GenericOneWayPage", nullptr /* GenericOneWayPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* GenericPopupPage::CD = */ library->CreateClassDesc("GenericPopupPage", nullptr /* GenericPopupPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    InitialLoadingPage::CD = library->CreateClassDesc("InitialLoadingPage", InitialLoadingPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    LogoPage::CD = library->CreateClassDesc("LogoPage", LogoPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MenuBuyPage::CD = */ library->CreateClassDesc("MenuBuyPage", nullptr /* MenuBuyPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuContinueGamePage::CD = library->CreateClassDesc("MenuContinueGamePage", MenuContinueGamePage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuGameWonPage::CD = library->CreateClassDesc("MenuGameWonPage", MenuGameWonPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuHelpPage::CD = library->CreateClassDesc("MenuHelpPage", MenuHelpPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MenuIAPConfirmPage::CD = */ library->CreateClassDesc("MenuIAPConfirmPage", nullptr /* MenuIAPConfirmPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuMainPage::CD = library->CreateClassDesc("MenuMainPage", MenuMainPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuMyProfileAchievementsPage::CD = library->CreateClassDesc("MenuMyProfileAchievementsPage", MenuMyProfileAchievementsPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuMyProfileHighscorePage::CD = library->CreateClassDesc("MenuMyProfileHighscorePage", MenuMyProfileHighscorePage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MenuMyProfileHighscoreSelectPage::CD = */ library->CreateClassDesc("MenuMyProfileHighscoreSelectPage", nullptr /* MenuMyProfileHighscoreSelectPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuMyProfilePage::CD = library->CreateClassDesc("MenuMyProfilePage", MenuMyProfilePage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MenuNoTokensPage::CD = */ library->CreateClassDesc("MenuNoTokensPage", nullptr /* MenuNoTokensPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuOptionsPage::CD = library->CreateClassDesc("MenuOptionsPage", MenuOptionsPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuPausePage::CD = library->CreateClassDesc("MenuPausePage", MenuPausePage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuQuitAppConfirmPage::CD = library->CreateClassDesc("MenuQuitAppConfirmPage", MenuQuitAppConfirmPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuQuitGameConfirmPage::CD = library->CreateClassDesc("MenuQuitGameConfirmPage", MenuQuitGameConfirmPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MenuResultClassicPage::CD = */ library->CreateClassDesc("MenuResultClassicPage", nullptr /* MenuResultClassicPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuResultPage::CD = library->CreateClassDesc("MenuResultPage", MenuResultPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuStartPage::CD = library->CreateClassDesc("MenuStartPage", MenuStartPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MenuTokensSyncPage::CD = */ library->CreateClassDesc("MenuTokensSyncPage", nullptr /* MenuTokensSyncPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    MenuTutorialPage::CD = library->CreateClassDesc("MenuTutorialPage", MenuTutorialPage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MenuUpdateAppPage::CD = */ library->CreateClassDesc("MenuUpdateAppPage", nullptr /* MenuUpdateAppPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MenuWaitExitInterstitialPage::CD = */ library->CreateClassDesc("MenuWaitExitInterstitialPage", nullptr /* MenuWaitExitInterstitialPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NLTDownloadPage::CD = */ library->CreateClassDesc("NLTDownloadPage", nullptr /* NLTDownloadPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NLTNoMemoryPage::CD = */ library->CreateClassDesc("NLTNoMemoryPage", nullptr /* NLTNoMemoryPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* RemoveUSBPage::CD = */ library->CreateClassDesc("RemoveUSBPage", nullptr /* RemoveUSBPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* SDCardErrorPage::CD = */ library->CreateClassDesc("SDCardErrorPage", nullptr /* SDCardErrorPage::InstantiateClass */, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    TitlePage::CD = library->CreateClassDesc("TitlePage", TitlePage::InstantiateClass, "CustomMenuPage", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    GradientLayer::CD = library->CreateClassDesc("GradientLayer", GradientLayer::InstantiateClass, "Layer", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PmteGameplay::Widgets::MazePreview::CD = */ library->CreateClassDesc("MazePreview", nullptr /* PmteGameplay::Widgets::MazePreview::InstantiateClass */, "MenuItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PmteGameplay::Widgets::MazeSlider::CD = */ library->CreateClassDesc("MazeSlider", nullptr /* PmteGameplay::Widgets::MazeSlider::InstantiateClass */, "MenuItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PmteGameplay::Widgets::MazeSliderContainer::CD = */ library->CreateClassDesc("MazeSliderContainer", nullptr /* PmteGameplay::Widgets::MazeSliderContainer::InstantiateClass */, "MenuItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PmteGameplay::Widgets::PageIndicator::CD = */ library->CreateClassDesc("PageIndicator", nullptr /* PmteGameplay::Widgets::PageIndicator::InstantiateClass */, "MenuItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PmteGameplay::Widgets::PanelContainer::CD = */ library->CreateClassDesc("PanelContainer", nullptr /* PmteGameplay::Widgets::PanelContainer::InstantiateClass */, "MenuItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PmteGameplay::Widgets::PixelGrid::CD = */ library->CreateClassDesc("PixelGrid", nullptr /* PmteGameplay::Widgets::PixelGrid::InstantiateClass */, "MenuItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PmteGameplay::Widgets::ScalableRunnyWidget::CD = */ library->CreateClassDesc("ScalableRunnyWidget", nullptr /* PmteGameplay::Widgets::ScalableRunnyWidget::InstantiateClass */, "MenuItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* PmteGameplay::Widgets::TextImageContainer::CD = */ library->CreateClassDesc("TextImageContainer", nullptr /* PmteGameplay::Widgets::TextImageContainer::InstantiateClass */, "MenuItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    Achievements::CD = library->CreateClassDesc("Achievements", Achievements::InstantiateClass, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    AchievementsWidget::CD = library->CreateClassDesc("AchievementsWidget", nullptr, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* Metrics::CD = */ library->CreateClassDesc("Metrics", nullptr /* Metrics::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* Analyzer::CD = */ library->CreateClassDesc("Analyzer", nullptr /* Analyzer::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* GamePackagesManager::CD = */ library->CreateClassDesc("GamePackagesManager", nullptr /* GamePackagesManager::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* SerializerTool::CD = */ library->CreateClassDesc("SerializerTool", nullptr /* SerializerTool::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* MyMazesEmbeddedManager::CD = */ library->CreateClassDesc("MyMazesEmbeddedManager", nullptr /* MyMazesEmbeddedManager::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    LeaderboardSpecific::CD = library->CreateClassDesc("LeaderboardSpecific", LeaderboardSpecific::InstantiateClass, "LeaderboardManagerClass", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    PacManTEAPP::CD = library->CreateClassDesc("PacManTEAPP", PacManTEAPP::InstantiateClass, "Game", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorksApi::Threads::KrnThreadManager::CD = library->CreateClassDesc("KrnThreadManager", NamcoWorksApi::Threads::KrnThreadManager::InstantiateClass, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Application::DummyPage::CD = library->CreateClassDesc("DummyPage", NamcoWorks::Application::DummyPage::InstantiateClass, "Page", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Application::Game::CD = library->CreateClassDesc("Game", NamcoWorks::Application::Game::InstantiateClass, "KernelProcess", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Application::GameController::CD = */ library->CreateClassDesc("GameController", nullptr /* NamcoWorks::Application::GameController::InstantiateClass */, "GrinItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Application::GameEngine::CD = */ library->CreateClassDesc("GameEngine", nullptr /* NamcoWorks::Application::GameEngine::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Application::GameLevel::CD = */ library->CreateClassDesc("GameLevel", nullptr /* NamcoWorks::Application::GameLevel::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Application::GameObject::CD = */ library->CreateClassDesc("GameObject", nullptr /* NamcoWorks::Application::GameObject::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Application::Page::CD = library->CreateClassDesc("Page", NamcoWorks::Application::Page::InstantiateClass, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    /* NamcoWorks::Application::SplineController::CD = */ library->CreateClassDesc("SplineController", nullptr /* NamcoWorks::Application::SplineController::InstantiateClass */, "GameController", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Application::Triggers::Slot::CD = */ library->CreateClassDesc("Slot", nullptr /* NamcoWorks::Application::Triggers::Slot::InstantiateClass */, "Circle", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Application::Triggers::Trigger::CD = */ library->CreateClassDesc("Trigger", nullptr /* NamcoWorks::Application::Triggers::Trigger::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Application::Triggers::Trigger3D::CD = */ library->CreateClassDesc("Trigger3D", nullptr /* NamcoWorks::Application::Triggers::Trigger3D::InstantiateClass */, "Trigger", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Application::Triggers::TriggerEvent::CD = */ library->CreateClassDesc("TriggerEvent", nullptr /* NamcoWorks::Application::Triggers::TriggerEvent::InstantiateClass */, "GenericEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Appearance::CD = library->CreateClassDesc("Appearance", NamcoWorks::Grin::Appearance::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Component::CD = library->CreateClassDesc("Component", NamcoWorks::Grin::Component::InstantiateClass, "Container", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Container::CD = library->CreateClassDesc("Container", NamcoWorks::Grin::Container::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Desktop::CD = library->CreateClassDesc("Desktop", NamcoWorks::Grin::Desktop::InstantiateClass, "Widget", "SupportsKeyInput", nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    NamcoWorks::Grin::DynamicLayout::CD = library->CreateClassDesc("DynamicLayout", NamcoWorks::Grin::DynamicLayout::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::ElasticScroller::CD = library->CreateClassDesc("ElasticScroller", NamcoWorks::Grin::ElasticScroller::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::GrinItem::CD = library->CreateClassDesc("GrinItem", NamcoWorks::Grin::GrinItem::InstantiateClass, "Container", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::InputEvent::CD = library->CreateClassDesc("InputEvent", NamcoWorks::Grin::InputEvent::InstantiateClass, "GenericEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::TouchInputEvent::CD = library->CreateClassDesc("TouchInputEvent", NamcoWorks::Grin::TouchInputEvent::InstantiateClass, "InputEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::MultiTouchEvent::CD = */ library->CreateClassDesc("MultiTouchEvent", nullptr /* NamcoWorks::Grin::MultiTouchEvent::InstantiateClass */, "InputEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::AccelerometerEvent::CD = library->CreateClassDesc("AccelerometerEvent", NamcoWorks::Grin::AccelerometerEvent::InstantiateClass, "InputEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::KeyEvent::CD = library->CreateClassDesc("KeyEvent", NamcoWorks::Grin::KeyEvent::InstantiateClass, "InputEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::TrackBallEvent::CD = library->CreateClassDesc("TrackBallEvent", NamcoWorks::Grin::TrackBallEvent::InstantiateClass, "InputEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::LayeredWidget::CD = library->CreateClassDesc("LayeredWidget", NamcoWorks::Grin::LayeredWidget::InstantiateClass, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Widget::CD = library->CreateClassDesc("Widget", NamcoWorks::Grin::Widget::InstantiateClass, "GrinItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::WidgetEvent::CD = library->CreateClassDesc("WidgetEvent", NamcoWorks::Grin::WidgetEvent::InstantiateClass, "GenericEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Effects::EditableTrack::CD = */ library->CreateClassDesc("EditableTrack", nullptr, "NULL", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::Grin::Effects::GradientFill::CD = library->CreateClassDesc("GradientFill", NamcoWorks::Grin::Effects::GradientFill::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Effects::Rainbow::CD = */ library->CreateClassDesc("Rainbow", nullptr /* NamcoWorks::Grin::Effects::Rainbow::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Effects::VariatorNCS::CD = */ library->CreateClassDesc("VariatorNCS", nullptr /* NamcoWorks::Grin::Effects::VariatorNCS::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Features::SupportsAccelerometerInput::CD = library->CreateClassDesc("SupportsAccelerometerInput", nullptr, "NULL", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::Grin::Features::SupportsKeyInput::CD = library->CreateClassDesc("SupportsKeyInput", nullptr, "NULL", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::Grin::Features::SupportsTrackBallInput::CD = library->CreateClassDesc("SupportsTrackBallInput", nullptr, "NULL", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::Grin::Layers::ColorLayer::CD = library->CreateClassDesc("ColorLayer", NamcoWorks::Grin::Layers::ColorLayer::InstantiateClass, "Layer", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Layers::ImageLayer::CD = library->CreateClassDesc("ImageLayer", NamcoWorks::Grin::Layers::ImageLayer::InstantiateClass, "Layer", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Layers::Layer::CD = library->CreateClassDesc("Layer", nullptr, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::Grin::Layers::MomongaLayer::CD = library->CreateClassDesc("MomongaLayer", NamcoWorks::Grin::Layers::MomongaLayer::InstantiateClass, "Layer", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Layers::NineGridLayer::CD = library->CreateClassDesc("NineGridLayer", NamcoWorks::Grin::Layers::NineGridLayer::InstantiateClass, "Layer", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Runny::RunnyLayer::CD = */ library->CreateClassDesc("RunnyLayer", nullptr /* NamcoWorks::System::Runny::RunnyLayer::InstantiateClass */, "Layer", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Layers::TextLayer::CD = library->CreateClassDesc("TextLayer", NamcoWorks::Grin::Layers::TextLayer::InstantiateClass, "Layer", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Macros::EditableSlider::CD = */ library->CreateClassDesc("EditableSlider", nullptr /* NamcoWorks::Grin::Macros::EditableSlider::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Macros::ImagePreview::CD = */ library->CreateClassDesc("ImagePreview", nullptr /* NamcoWorks::Grin::Macros::ImagePreview::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Macros::MessageBox::CD = */ library->CreateClassDesc("MessageBox", nullptr /* NamcoWorks::Grin::Macros::MessageBox::InstantiateClass */, "Window", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    NamcoWorks::Grin::Standard::Button::CD = library->CreateClassDesc("Button", NamcoWorks::Grin::Standard::Button::InstantiateClass, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::CheckBox::CD = */ library->CreateClassDesc("CheckBox", nullptr /* NamcoWorks::Grin::Standard::CheckBox::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::CheckBoxIphone::CD = */ library->CreateClassDesc("CheckBoxIphone", nullptr /* NamcoWorks::Grin::Standard::CheckBoxIphone::InstantiateClass */, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::ComboBox::CD = */ library->CreateClassDesc("ComboBox", nullptr /* NamcoWorks::Grin::Standard::ComboBox::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::ComboBox2::CD = */ library->CreateClassDesc("ComboBox2", nullptr /* NamcoWorks::Grin::Standard::ComboBox2::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::EditBox::CD = */ library->CreateClassDesc("EditBox", nullptr /* NamcoWorks::Grin::Standard::EditBox::InstantiateClass */, "Widget", "SupportsKeyInput", nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::ExtendableControl::CD = */ library->CreateClassDesc("ExtendableControl", nullptr /* NamcoWorks::Grin::Standard::ExtendableControl::InstantiateClass */, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Standard::Frame::CD = library->CreateClassDesc("Frame", NamcoWorks::Grin::Standard::Frame::InstantiateClass, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Standard::HyperLink::CD = library->CreateClassDesc("HyperLink", NamcoWorks::Grin::Standard::HyperLink::InstantiateClass, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::InfoTip::CD = */ library->CreateClassDesc("InfoTip", nullptr /* NamcoWorks::Grin::Standard::InfoTip::InstantiateClass */, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    /* NamcoWorks::Grin::Standard::MultiView::CD = */ library->CreateClassDesc("MultiView", nullptr /* NamcoWorks::Grin::Standard::MultiView::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::ProgressWindow::CD = */ library->CreateClassDesc("ProgressWindow", nullptr /* NamcoWorks::Grin::Standard::ProgressWindow::InstantiateClass */, "Window", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Standard::RichTextWidget::CD = library->CreateClassDesc("RichTextWidget", NamcoWorks::Grin::Standard::RichTextWidget::InstantiateClass, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::SearchWidget::CD = */ library->CreateClassDesc("SearchWidget", nullptr /* NamcoWorks::Grin::Standard::SearchWidget::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    NamcoWorks::Grin::Standard::SelectableList::CD = library->CreateClassDesc("SelectableList", nullptr /* NamcoWorks::Grin::Standard::SelectableList::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::SelectableList::SelectableItem::CD = */ library->CreateClassDesc("SelectableList::SelectableItem", nullptr /* NamcoWorks::Grin::Standard::SelectableList::SelectableItem::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Standard::SizeWidget::CD = library->CreateClassDesc("SizeWidget", NamcoWorks::Grin::Standard::SizeWidget::InstantiateClass, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    /* NamcoWorks::Grin::Standard::Slider::CD = */ library->CreateClassDesc("Slider", nullptr /* NamcoWorks::Grin::Standard::Slider::InstantiateClass */, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Standard::Static::CD = library->CreateClassDesc("Static", NamcoWorks::Grin::Standard::Static::InstantiateClass, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::TabControl::CD = */ library->CreateClassDesc("TabControl", nullptr /* NamcoWorks::Grin::Standard::TabControl::InstantiateClass */, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::TabControl::TabControlItem::CD = */ library->CreateClassDesc("TabControl::TabControlItem", nullptr /* NamcoWorks::Grin::Standard::TabControl::TabControlItem::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::Table::CD = */ library->CreateClassDesc("Table", nullptr /* NamcoWorks::Grin::Standard::Table::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::TextBox::CD = */ library->CreateClassDesc("TextBox", nullptr /* NamcoWorks::Grin::Standard::TextBox::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Standard::TimerEvent::CD = library->CreateClassDesc("TimerEvent", NamcoWorks::Grin::Standard::TimerEvent::InstantiateClass, "GenericEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Standard::Timer::CD = library->CreateClassDesc("Timer", NamcoWorks::Grin::Standard::Timer::InstantiateClass, "Component", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::Toolbar::CD = */ library->CreateClassDesc("Toolbar", nullptr /* NamcoWorks::Grin::Standard::Toolbar::InstantiateClass */, "Window", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin::Standard::TreeView::CD = */ library->CreateClassDesc("TreeView", nullptr /* NamcoWorks::Grin::Standard::TreeView::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* VerticalWidgetsList::CD = */ library->CreateClassDesc("VerticalWidgetsList", nullptr /* VerticalWidgetsList::InstantiateClass */, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Grin::Standard::Window::CD = library->CreateClassDesc("Window", NamcoWorks::Grin::Standard::Window::InstantiateClass, "LayeredWidget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Backend::StdBackend::CD = */ library->CreateClassDesc("StdBackend", nullptr /* NamcoWorks::Grin3::Backend::StdBackend::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Frontends::BasicFrontend::CD = */ library->CreateClassDesc("BasicFrontend", nullptr /* NamcoWorks::Grin3::Frontends::BasicFrontend::InstantiateClass */, "Frontend", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Frontends::Frontend::CD = */ library->CreateClassDesc("Frontend", nullptr /* NamcoWorks::Grin3::Frontends::Frontend::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Frontends::OpaqueFrontend::CD = */ library->CreateClassDesc("OpaqueFrontend", nullptr /* NamcoWorks::Grin3::Frontends::OpaqueFrontend::InstantiateClass */, "Frontend", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Frontends::TLFrontend::CD = */ library->CreateClassDesc("TLFrontend", nullptr /* NamcoWorks::Grin3::Frontends::TLFrontend::InstantiateClass */, "BasicFrontend", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::FX::CameraFX::FakeDOFCamera::CD = */ library->CreateClassDesc("FakeDOFCamera", nullptr /* NamcoWorks::Grin3::FX::CameraFX::FakeDOFCamera::InstantiateClass */, "FXCamera", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::FX::CameraFX::FakeHDRCamera::CD = */ library->CreateClassDesc("FakeHDRCamera", nullptr /* NamcoWorks::Grin3::FX::CameraFX::FakeHDRCamera::InstantiateClass */, "FXCamera", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::FX::CameraFX::FXCamera::CD = */ library->CreateClassDesc("FXCamera", nullptr /* NamcoWorks::Grin3::FX::CameraFX::FXCamera::InstantiateClass */, "Camera", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Materials::Maps::TextureMaps::CD = */ library->CreateClassDesc("TextureMaps", nullptr /* NamcoWorks::Grin3::Materials::Maps::TextureMaps::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Materials::Shaders::ShaderTub::CD = */ library->CreateClassDesc("ShaderTub", nullptr /* NamcoWorks::Grin3::Materials::Shaders::ShaderTub::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Materials::Surfaces::SurfaceProperties::CD = */ library->CreateClassDesc("SurfaceProperties", nullptr /* NamcoWorks::Grin3::Materials::Surfaces::SurfaceProperties::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::AmbientLight::CD = */ library->CreateClassDesc("AmbientLight", nullptr /* NamcoWorks::Grin3::Scene::AmbientLight::InstantiateClass */, "Light", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Animator::CD = */ library->CreateClassDesc("Animator", nullptr /* NamcoWorks::Grin3::Scene::Animator::InstantiateClass */, "xRef", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::BillBoard::CD = */ library->CreateClassDesc("BillBoard", nullptr /* NamcoWorks::Grin3::Scene::BillBoard::InstantiateClass */, "Mesh", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Biped::CD = */ library->CreateClassDesc("Biped", nullptr /* NamcoWorks::Grin3::Scene::Biped::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Bone::CD = */ library->CreateClassDesc("Bone", nullptr /* NamcoWorks::Grin3::Scene::Bone::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Camera::CD = */ library->CreateClassDesc("Camera", nullptr /* NamcoWorks::Grin3::Scene::Camera::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::CollapsibleNode::CD = */ library->CreateClassDesc("CollapsibleNode", nullptr /* NamcoWorks::Grin3::Scene::CollapsibleNode::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::DirectionalLight::CD = */ library->CreateClassDesc("DirectionalLight", nullptr /* NamcoWorks::Grin3::Scene::DirectionalLight::InstantiateClass */, "Light", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Effect::CD = */ library->CreateClassDesc("Effect", nullptr /* NamcoWorks::Grin3::Scene::Effect::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Light::CD = */ library->CreateClassDesc("Light", nullptr /* NamcoWorks::Grin3::Scene::Node::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    /* NamcoWorks::Grin3::Scene::LodNode::CD = */ library->CreateClassDesc("LodNode", nullptr /* NamcoWorks::Grin3::Scene::LodNode::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::MD3Model::CD = */ library->CreateClassDesc("MD3Model", nullptr /* NamcoWorks::Grin3::Scene::MD3Model::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Mesh::CD = */ library->CreateClassDesc("Mesh", nullptr /* NamcoWorks::Grin3::Scene::Mesh::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Node::CD = */ library->CreateClassDesc("Node", nullptr /* NamcoWorks::Grin3::Scene::Node::InstantiateClass */, "GrinItem", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Particles::CD = */ library->CreateClassDesc("Particles", nullptr /* NamcoWorks::Grin3::Scene::Particles::InstantiateClass */, "Mesh", "EditableTrack", nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Path::CD = */ library->CreateClassDesc("Path", nullptr /* NamcoWorks::Grin3::Scene::Path::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::PointLight::CD = */ library->CreateClassDesc("PointLight", nullptr /* NamcoWorks::Grin3::Scene::PointLight::InstantiateClass */, "Light", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::SceneObject::CD = */ library->CreateClassDesc("SceneObject", nullptr /* NamcoWorks::Grin3::Scene::SceneObject::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::SceneRoot::CD = */ library->CreateClassDesc("SceneRoot", nullptr /* NamcoWorks::Grin3::Scene::SceneRoot::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::ShadowPlane::CD = */ library->CreateClassDesc("ShadowPlane", nullptr /* NamcoWorks::Grin3::Scene::ShadowPlane::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::SkinnedMesh::CD = */ library->CreateClassDesc("SkinnedMesh", nullptr /* NamcoWorks::Grin3::Scene::SkinnedMesh::InstantiateClass */, "Mesh", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::SoundListener::CD = */ library->CreateClassDesc("SoundListener", nullptr /* NamcoWorks::Grin3::Scene::SoundListener::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Spline::CD = */ library->CreateClassDesc("Spline", nullptr /* NamcoWorks::Grin3::Scene::Spline::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::SpotLight::CD = */ library->CreateClassDesc("SpotLight", nullptr /* NamcoWorks::Grin3::Scene::SpotLight::InstantiateClass */, "PointLight", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::TextureAnimator::CD = */ library->CreateClassDesc("TextureAnimator", nullptr /* NamcoWorks::Grin3::Scene::TextureAnimator::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::VolumetricFog::CD = */ library->CreateClassDesc("VolumetricFog", nullptr /* NamcoWorks::Grin3::Scene::VolumetricFog::InstantiateClass */, "Mesh", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::xRef::CD = */ library->CreateClassDesc("xRef", nullptr /* NamcoWorks::Grin3::Scene::xRef::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Arrow::CD = */ library->CreateClassDesc("Arrow", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Arrow::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Capsule::CD = */ library->CreateClassDesc("Capsule", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Capsule::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Circle::CD = */ library->CreateClassDesc("Circle", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Circle::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Cone::CD = */ library->CreateClassDesc("Cone", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Cone::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Cube::CD = */ library->CreateClassDesc("Cube", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Cube::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Cuboid::CD = */ library->CreateClassDesc("Cuboid", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Cuboid::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Cylinder::CD = */ library->CreateClassDesc("Cylinder", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Cylinder::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Line::CD = */ library->CreateClassDesc("Line", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Line::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::ScenePrimitive::CD = */ library->CreateClassDesc("ScenePrimitive", nullptr, "Mesh", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Ribbon::CD = */ library->CreateClassDesc("Ribbon", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Ribbon::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    /* NamcoWorks::Grin3::Scene::Helpers::Sector::CD = */ library->CreateClassDesc("Sector", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Sector::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Sphere::CD = */ library->CreateClassDesc("Sphere", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Sphere::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::Scene::Helpers::Square::CD = */ library->CreateClassDesc("Square", nullptr /* NamcoWorks::Grin3::Scene::Helpers::Square::InstantiateClass */, "ScenePrimitive", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::UtilsGrin3::BVolumes::BBox::CD = */ library->CreateClassDesc("BBox", nullptr /* NamcoWorks::Grin3::UtilsGrin3::BVolumes::BBox::InstantiateClass */, "BVolume", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::UtilsGrin3::BVolumes::BVolume::CD = */ library->CreateClassDesc("BVolume", nullptr, "NULL", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    /* NamcoWorks::Grin3::World::Terrain2::CD = */ library->CreateClassDesc("Terrain2", nullptr /* NamcoWorks::Grin3::World::Terrain2::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* TerrainObject::CD = */ library->CreateClassDesc("TerrainObject", nullptr /* TerrainObject::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    /* NamcoWorks::Grin3::World::TerrainObjects::CD = */ library->CreateClassDesc("TerrainObjects", nullptr /* NamcoWorks::Grin3::World::TerrainObjects::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::World::TerrainPatch::CD = */ library->CreateClassDesc("TerrainPatch", nullptr /* NamcoWorks::Grin3::World::TerrainPatch::InstantiateClass */, "Mesh", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::World::Atmosphere::Sky::CD = */ library->CreateClassDesc("Sky", nullptr /* NamcoWorks::Grin3::World::Atmosphere::Sky::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::World::Atmosphere::SkyLayer::CD = */ library->CreateClassDesc("SkyLayer", nullptr /* NamcoWorks::Grin3::World::Atmosphere::SkyLayer::InstantiateClass */, "Sphere", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::World::Roads::Dolly::CD = */ library->CreateClassDesc("Dolly", nullptr /* NamcoWorks::Grin3::World::Roads::Dolly::InstantiateClass */, "Node", "EditableTrack", nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::World::Roads::RoadBand::CD = */ library->CreateClassDesc("RoadBand", nullptr /* NamcoWorks::Grin3::World::Roads::RoadBand::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Grin3::World::Roads::Waypoint::CD = */ library->CreateClassDesc("Waypoint", nullptr /* NamcoWorks::Grin3::World::Roads::Waypoint::InstantiateClass */, "Node", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::AchievementsManager::AchievementsManagerClass::CD = */ library->CreateClassDesc("AchievementsManagerClass", nullptr /* NamcoWorks::Modules::AchievementsManager::AchievementsManagerClass:: InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Modules::BrowserLaunch::CD = library->CreateClassDesc("BrowserLaunch", NamcoWorks::Modules::BrowserLaunch::InstantiateClass, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Modules::BrowserManager::CD = library->CreateClassDesc("BrowserManager", NamcoWorks::Modules::BrowserManager::InstantiateClass, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::EmailLaunch::CD = */ library->CreateClassDesc("EmailLaunch", nullptr /* NamcoWorks::Modules::EmailLaunch::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::PhoneCall::CD = */ library->CreateClassDesc("PhoneCall", nullptr /* NamcoWorks::Modules::PhoneCall::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::ExternalLibraries::ExternalLibraryManager::CD = */ library->CreateClassDesc("ExternalLibraryManager", nullptr /* NamcoWorks::Modules::ExternalLibraries::ExternalLibraryManager::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::LeaderboardManager::LeaderboardManagerClass::CD = */ library->CreateClassDesc("LeaderboardManagerClass", nullptr /* NamcoWorks::Modules::LeaderboardManager::LeaderboardManagerClass::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::NetworkStatus::CD = */ library->CreateClassDesc("NetworkStatus", nullptr /* NamcoWorks::Modules::NetworkStatus::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::PerformanceMonitor::MonitorWindow::CD = */ library->CreateClassDesc("MonitorWindow", nullptr /* NamcoWorks::Modules::PerformanceMonitor::MonitorWindow::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    /* NamcoWorks::Modules::PerformanceMonitor::PerformanceMonitorModule::CD = */ library->CreateClassDesc("PerformanceMonitorModule", nullptr /* NamcoWorks::Modules::PerformanceMonitor::PerformanceMonitorModule:: InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Modules::Registry::nwRegistry::CD = library->CreateClassDesc("nwRegistry", NamcoWorks::Modules::Registry::nwRegistry::InstantiateClass, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::Registry::RegistryBrowser::CD = */ library->CreateClassDesc("RegistryBrowser", nullptr /* NamcoWorks::Modules::Registry::RegistryBrowser::InstantiateClass */, "KernelProcess", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::Tray::TrayWindow::CD = */ library->CreateClassDesc("TrayWindow", nullptr /* NamcoWorks::Modules::Tray::TrayWindow::InstantiateClass */, "Widget", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    /* NamcoWorks::Modules::Tray::TrayModule::CD = */ library->CreateClassDesc("TrayModule", nullptr /* NamcoWorks::Modules::Tray::TrayModule::InstantiateClass */, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::Verbose::VerboseEvent::CD = */ library->CreateClassDesc("VerboseEvent", nullptr /* NamcoWorks::Modules::Verbose::VerboseEvent::InstantiateClass */, "GenericEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::Verbose::VerboseModule::CD = */ library->CreateClassDesc("VerboseModule", nullptr /* NamcoWorks::Modules::Verbose::VerboseModule::InstantiateClass */, "KernelProcess", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::Modules::Versioning::Versioner::CD = */ library->CreateClassDesc("Versioner", nullptr /* NamcoWorks::Modules::Versioning::Versioner::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Crypter::CrypterClass::CD = */ library->CreateClassDesc("CrypterClass", nullptr /* NamcoWorks::System::Crypter::CrypterClass::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nwObject::CD = library->CreateClassDesc("nwObject", nullptr, "NULL", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::System::Reflection::nw_property::CD = library->CreateClassDesc("nw_property", NamcoWorks::System::Reflection::nw_property::InstantiateClass, "NULL", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_float::CD = library->CreateClassDesc("nw_property_float", NamcoWorks::System::Reflection::nw_property_float::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_int::CD = library->CreateClassDesc("nw_property_int", NamcoWorks::System::Reflection::nw_property_int::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_int_hexa::CD = library->CreateClassDesc("nw_property_int_hexa", NamcoWorks::System::Reflection::nw_property_int_hexa::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_enum::CD = library->CreateClassDesc("nw_property_enum", NamcoWorks::System::Reflection::nw_property_enum::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_bool::CD = library->CreateClassDesc("nw_property_bool", NamcoWorks::System::Reflection::nw_property_bool::InstantiateClass, "nw_property_enum", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_string::CD = library->CreateClassDesc("nw_property_string", NamcoWorks::System::Reflection::nw_property_string::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_stringUTF8::CD = library->CreateClassDesc("nw_property_stringUTF8", NamcoWorks::System::Reflection::nw_property_stringUTF8::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_category::CD = library->CreateClassDesc("nw_property_category", NamcoWorks::System::Reflection::nw_property_category::InstantiateClass, "nw_property_string", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_object::CD = library->CreateClassDesc("nw_property_object", NamcoWorks::System::Reflection::nw_property_object::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_resource::CD = library->CreateClassDesc("nw_property_resource", NamcoWorks::System::Reflection::nw_property_resource::InstantiateClass, "nw_property_string", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Reflection::nw_property_container::CD = */ library->CreateClassDesc("nw_property_container", nullptr /* NamcoWorks::System::Reflection::nw_property_container::InstantiateClass */, "nw_property_string", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_color::CD = library->CreateClassDesc("nw_property_color", NamcoWorks::System::Reflection::nw_property_color::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_int_array::CD = library->CreateClassDesc("nw_property_int_array", NamcoWorks::System::Reflection::nw_property_int_array::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_string_array::CD = library->CreateClassDesc("nw_property_string_array", NamcoWorks::System::Reflection::nw_property_string_array::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_vector3_array::CD = library->CreateClassDesc("nw_property_vector3_array", NamcoWorks::System::Reflection::nw_property_vector3_array::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_vector2::CD = library->CreateClassDesc("nw_property_vector2", NamcoWorks::System::Reflection::nw_property_vector2::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_vector3::CD = library->CreateClassDesc("nw_property_vector3", NamcoWorks::System::Reflection::nw_property_vector3::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_string_list::CD = library->CreateClassDesc("nw_property_string_list", NamcoWorks::System::Reflection::nw_property_string_list::InstantiateClass, "nw_property_string", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_list::CD = library->CreateClassDesc("nw_property_list", NamcoWorks::System::Reflection::nw_property_list::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Reflection::nw_property_check::CD = library->CreateClassDesc("nw_property_check", NamcoWorks::System::Reflection::nw_property_check::InstantiateClass, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Events::EventDispatcher::CD = library->CreateClassDesc("EventDispatcher", NamcoWorks::System::Events::EventDispatcher::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Events::GenericEvent::CD = library->CreateClassDesc("GenericEvent", NamcoWorks::System::Events::GenericEvent::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::DataImporter::CD = library->CreateClassDesc("DataImporter", nullptr, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::System::Importers::Font::CD = library->CreateClassDesc("Font", NamcoWorks::System::Importers::Font::InstantiateClass, "ResourceData", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Importers::FontEx::CD = */ library->CreateClassDesc("FontEx", nullptr /* NamcoWorks::System::Importers::FontEx::InstantiateClass */, "Font", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Importers::FontExImporter::CD = */ library->CreateClassDesc("FontExImporter", nullptr /* NamcoWorks::System::Importers::FontExImporter::InstantiateClass */, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::TrueTypeFace::CD = library->CreateClassDesc("TrueTypeFace", NamcoWorks::System::Importers::TrueTypeFace::InstantiateClass, "Resources::ResourceData", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::FontTtf::CD = library->CreateClassDesc("FontTtf", NamcoWorks::System::Importers::FontTtf::InstantiateClass, "Font", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::TrueTypeFaceImporter::CD = library->CreateClassDesc("TrueTypeFaceImporter", NamcoWorks::System::Importers::TrueTypeFaceImporter::InstantiateClass, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::FontTtfImporter::CD = library->CreateClassDesc("FontTtfImporter", NamcoWorks::System::Importers::FontTtfImporter::InstantiateClass, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Importers::FontGR::CD = */ library->CreateClassDesc("FontGR", nullptr /* NamcoWorks::System::Importers::FontGR::InstantiateClass */, "Font", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Importers::FontGRImporter::CD = */ library->CreateClassDesc("FontGRImporter", nullptr /* NamcoWorks::System::Importers::FontGRImporter::InstantiateClass */, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::ImageData::CD = library->CreateClassDesc("ImageData", NamcoWorks::System::Importers::ImageData::InstantiateClass, "ResourceData", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::ImageImporter::CD = library->CreateClassDesc("ImageImporter", NamcoWorks::System::Importers::ImageImporter::InstantiateClass, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Importers::Grin3::MD3Importer::CD = */ library->CreateClassDesc("MD3Importer", nullptr /* NamcoWorks::System::Importers::Grin3::MD3Importer::InstantiateClass */, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::Momonga::MomongaSprite::CD = library->CreateClassDesc("MomongaSprite", NamcoWorks::System::Importers::Momonga::MomongaSprite::InstantiateClass, "ResourceData", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::Momonga::MomongaImporter::CD = library->CreateClassDesc("MomongaImporter", NamcoWorks::System::Importers::Momonga::MomongaImporter::InstantiateClass, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Importers::Grin3::ModelFromFile::CD = */ library->CreateClassDesc("ModelFromFile", nullptr /* NamcoWorks::System::Importers::Grin3::ModelFromFile::InstantiateClass */, "ResourceData", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    /* NamcoWorks::System::Importers::Grin3::PODImporter::CD = */ library->CreateClassDesc("PODImporter", nullptr /* NamcoWorks::System::Importers::Grin3::PODImporter::InstantiateClass */, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::RawImporter::CD = library->CreateClassDesc("RawImporter", NamcoWorks::System::Importers::RawImporter::InstantiateClass, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Importers::Runny::RunnyImporter::CD = */ library->CreateClassDesc("RunnyImporter", nullptr /* NamcoWorks::System::Importers::Runny::RunnyImporter::InstantiateClass */, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::TextResource::CD = library->CreateClassDesc("TextResource", NamcoWorks::System::Importers::TextResource::InstantiateClass, "ResourceData", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Importers::TextImporter::CD = library->CreateClassDesc("TextImporter", NamcoWorks::System::Importers::TextImporter::InstantiateClass, "DataImporter", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Instruments::Profiler::CD = library->CreateClassDesc("Profiler", NamcoWorks::System::Instruments::Profiler::InstantiateClass, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Kernel::KernelDaemon::CD = library->CreateClassDesc("KernelDaemon", nullptr, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::System::Kernel::KernelModule::CD = library->CreateClassDesc("KernelModule", NamcoWorks::System::Kernel::KernelModule::InstantiateClass, "KernelDaemon", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Kernel::KernelProcess::CD = library->CreateClassDesc("KernelProcess", nullptr, "KernelDaemon", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::System::Kernel::KernelSignal::CD = library->CreateClassDesc("KernelSignal", NamcoWorks::System::Kernel::KernelSignal::InstantiateClass, "GenericEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Rendering::RenderContext::CD = library->CreateClassDesc("RenderContext", nullptr, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    NamcoWorks::System::Rendering::Renderer::CD = library->CreateClassDesc("Renderer", nullptr, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, true, false);
    /* NamcoWorks::System::Rendering::Shader::CD = */ library->CreateClassDesc("Shader", nullptr /* NamcoWorks::System::Rendering::Shader::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Rendering::ShaderProgram::CD = */ library->CreateClassDesc("ShaderProgram", nullptr /* NamcoWorks::System::Rendering::ShaderProgram::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Rendering::nw_shader_uniform::CD = */ library->CreateClassDesc("nw_shader_uniform", nullptr /* NamcoWorks::System::Rendering::nw_shader_uniform::InstantiateClass */, "nw_property", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Rendering::nw_shader_uniform_ptr::CD = */ library->CreateClassDesc("nw_shader_uniform_ptr", nullptr /* NamcoWorks::System::Rendering::nw_shader_uniform_ptr::InstantiateClass */, "nw_shader_uniform", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Rendering::nw_shader_uniform_vec4::CD = */ library->CreateClassDesc("nw_shader_uniform_vec4", nullptr /* NamcoWorks::System::Rendering::nw_shader_uniform_vec4::InstantiateClass */, "nw_shader_uniform", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Rendering::nw_shader_uniform_vec3::CD = */ library->CreateClassDesc("nw_shader_uniform_vec3", nullptr /* NamcoWorks::System::Rendering::nw_shader_uniform_vec3::InstantiateClass */, "nw_shader_uniform", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Rendering::nw_shader_uniform_vec2::CD = */ library->CreateClassDesc("nw_shader_uniform_vec2", nullptr /* NamcoWorks::System::Rendering::nw_shader_uniform_vec2::InstantiateClass */, "nw_shader_uniform", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Rendering::nw_shader_uniform_mat4::CD = */ library->CreateClassDesc("nw_shader_uniform_mat4", nullptr /* NamcoWorks::System::Rendering::nw_shader_uniform_mat4::InstantiateClass */, "nw_shader_uniform", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Rendering::nw_shader_uniform_float::CD = */ library->CreateClassDesc("nw_shader_uniform_float", nullptr /* NamcoWorks::System::Rendering::nw_shader_uniform_float::InstantiateClass */, "nw_shader_uniform", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Rendering::nw_shader_uniform_int::CD = */ library->CreateClassDesc("nw_shader_uniform_int", nullptr /* NamcoWorks::System::Rendering::nw_shader_uniform_int::InstantiateClass */, "nw_shader_uniform", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Modules::RendererOpenGL11::RenderContextOGLES11Android::CD = library->CreateClassDesc("RenderContextOGLES11Android", NamcoWorks::Modules::RendererOpenGL11::RenderContextOGLES11Android::InstantiateClass, "RenderContext", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::Modules::RendererOpenGL11::DefaultRendererOpenGL11::CD = library->CreateClassDesc("DefaultRendererOpenGL11", NamcoWorks::Modules::RendererOpenGL11::DefaultRendererOpenGL11::InstantiateClass, "Renderer", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    LoadingPage::CD = library->CreateClassDesc("LoadingPage", LoadingPage::InstantiateClass, "Page", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, true);
    NamcoWorks::System::Resources::ResourceData::CD = library->CreateClassDesc("ResourceData", NamcoWorks::System::Resources::ResourceData::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Resources::ResourceInfo::CD = library->CreateClassDesc("ResourceInfo", NamcoWorks::System::Resources::ResourceInfo::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Resources::QualityInfo::CD = library->CreateClassDesc("QualityInfo", NamcoWorks::System::Resources::QualityInfo::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Resources::ResourceProperty::CD = library->CreateClassDesc("ResourceProperty", NamcoWorks::System::Resources::ResourceProperty::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Resources::IntResourceProperty::CD = library->CreateClassDesc("IntResourceProperty", NamcoWorks::System::Resources::IntResourceProperty::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Resources::StringResourceProperty::CD = library->CreateClassDesc("StringResourceProperty", NamcoWorks::System::Resources::StringResourceProperty::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Resources::ResourceItem::CD = library->CreateClassDesc("ResourceItem", NamcoWorks::System::Resources::ResourceItem::InstantiateClass, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Resources::ResourceManagerEvent::CD = library->CreateClassDesc("ResourceManagerEvent", NamcoWorks::System::Resources::ResourceManagerEvent::InstantiateClass, "GenericEvent", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Resources::ResourceManager::CD = library->CreateClassDesc("ResourceManager", NamcoWorks::System::Resources::ResourceManager::InstantiateClass, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::Runny::RunnySprite::CD = */ library->CreateClassDesc("RunnySprite", nullptr /* NamcoWorks::System::Runny::RunnySprite::InstantiateClass */, "ResourceData", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    NamcoWorks::System::Text::TextManager::CD = library->CreateClassDesc("TextManager", NamcoWorks::System::Text::TextManager::InstantiateClass, "KernelModule", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
    /* NamcoWorks::System::JSON::JSONClass::CD = */ library->CreateClassDesc("JSONClass", nullptr /* NamcoWorks::System::JSON::JSONClass::InstantiateClass */, "nwObject", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false);
}

} } }
