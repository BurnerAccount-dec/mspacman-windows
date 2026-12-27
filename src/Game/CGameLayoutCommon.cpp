// CGameLayoutCommon, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CGameLayoutCommon.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/CustomMenuPage.h"
#include "Game/PacManTEWindow.h"
#include "Mods/Effects.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include "NamcoWorks/System/Text/TextRenderer.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using NamcoWorks::Grin::Layers::ImageLayer;
using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::System::Importers::Font;
using NamcoWorks::System::Importers::ImageData;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorks::System::Text::TextManager;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;

enum { MOST_ARROWS = 5, FADE_FROM = 15000, FADE_TIME = 4000 };

bool CGameLayoutCommon::m_bArrowsFade = true;

// 0x3df168
CGameLayoutCommon::CGameLayoutCommon()
    : m_bPausePressed(false), m_nStageX(0), m_nStageY(0), m_nBelowFruit(0), m_fArrowMove(0.0f), m_fArrowTime(0.0f), m_pPauseSprite(nullptr),
      m_pJoystickSprite(nullptr), m_nPauseFrame(0), m_nLastWidth(0), m_nLastHeight(0),
      m_nPausePressedFrame(0)
{
}

// no functions of their own in the game
static int Width(const CGameLayoutCommon::Rect &rect)
{
    return rect.right - rect.left;
}

static int Height(const CGameLayoutCommon::Rect &rect)
{
    return rect.bottom - rect.top;
}

static int GetObjectHeight(const char *frame)
{
    MomongaSprite *sprite = CBridge::GetInstance()->m_pObjects;
    return sprite->GetFrameHeight(sprite->GetFrameByName(frame));
}

static int GetObjectWidth(const char *frame)
{
    MomongaSprite *sprite = CBridge::GetInstance()->m_pObjects;
    return sprite->GetFrameWidth(sprite->GetFrameByName(frame));
}

static bool IsWide()
{
    CBridge *bridge = CBridge::GetInstance();
    return bridge->m_nHeight < bridge->m_nWidth;
}

// ---------------------------------------------------------------- places

// 0x3dee78: for the bridge's page size and the way she is steered
void CGameLayoutCommon::InitGameLayoutCommon()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    CBridge *bridge = CBridge::GetInstance();
    if (bridge->m_nWidth != m_nLastWidth || bridge->m_nHeight != m_nLastHeight)
        m_fArrowTime = 0.0f;        // new: the arrows show again in a window of another size
    m_nLastWidth = bridge->m_nWidth;
    m_nLastHeight = bridge->m_nHeight;
    ComputeStageNumberPosition();
    m_pPauseSprite = window->GetPooledSprite(ResourcesPool::SPRITE_PAUSE_BUTTON);
    bool square = bridge->m_nHeight == bridge->m_nWidth && m_pPauseSprite->GetFrameByName("BUTTON_SQUARE") != -1;
    m_nPauseFrame = m_pPauseSprite->GetFrameByName(square ? "BUTTON_SQUARE" : "BUTTON");
    m_nPausePressedFrame = m_pPauseSprite->GetFrameByName(square ? "BUTTON_PRESSED_SQUARE" : "BUTTON_PRESSED");
    m_bPausePressed = false;
    m_Joystick = m_SwipeText = m_SwipeArrows[0] = m_SwipeArrows[1] = Rect();
    ComputeMenuButtonZone();
    if (window->GetControlMode() == CONTROL_SWIPE) {
        ComputeSwipeTextBorders();
        ComputeSwipeArrowsMaxBorders();
        return;
    }
    ComputeJoystickZone();
    m_pJoystickSprite = window->GetPooledSpriteCustomSized(ResourcesPool::SPRITE_JOYSTICK, Width(m_Joystick), Height(m_Joystick));
}

// 0x2fa8dc: near the page's right bottom corner, but at the left when the joystick is in the right one
void CGameLayoutCommon::ComputeStageNumberPosition()
{
    CBridge *bridge = CBridge::GetInstance();
    int height = GetObjectHeight("STAGE");
    int digit = CGameLoop::GetDigitWidth(bridge->m_pObjects->GetFrameByName("NUMBER_0"));
    int stages = CProgressData::GetInstance()->m_nStages;
    m_nStageY = bridge->m_nHeight - height - height / 2;
    if (!IsWide() && PacManTEWindow::GetInstance()->GetControlMode() == CONTROL_JOYSTICK + 2) {
        m_nStageX = bridge->m_BottomInside.left;
        return;
    }
    int right = IsWide() ? bridge->m_RightInside.right - height / 2 : bridge->m_BottomInside.right;
    int digits = (int)std::to_string(bridge->m_Settings.m_nLevel + 1).length();
    m_nStageX = right - GetObjectWidth("STAGE") - (digits + 1) * digit + GetObjectWidth("NUMBER_0") - digit;
    if (stages != -1)
        m_nStageX = m_nStageX - (int)std::to_string(stages).length() * digit - GetObjectWidth("FROM");
}

// 0x2fae10: on the side where the joystick is not
void CGameLayoutCommon::ComputeMenuButtonZone()
{
    CBridge *bridge = CBridge::GetInstance();
    bool right = PacManTEWindow::GetInstance()->GetControlMode() == CONTROL_JOYSTICK;
    int width = m_pPauseSprite->GetFrameWidth(m_nPauseFrame);
    int height = m_pPauseSprite->GetFrameHeight(m_nPauseFrame);
    int x, y;
    if (IsWide()) {
        const Rect &zone = right ? bridge->m_RightInside : bridge->m_LeftInside;
        x = zone.left + (Width(zone) - width) / 2;
        y = zone.top + height / 4;
    } else {
        x = right ? bridge->m_BottomInside.right - width : bridge->m_BottomInside.left;
        y = bridge->m_BottomInside.bottom - height;
    }
    if (bridge->m_nHeight != bridge->m_nWidth)
        y = std::min(y, m_nStageY - height - GetObjectHeight("STAGE") / 2);
    m_PauseButton = Rect(x, y, width, height);
}

// 0x36c0c0, with GetJoystickBorderOffset (0x2c98a4) and ComputeJoystickCorrection (0x2facc0): as big as its zone has room for,
// but not bigger than the maze is high
void CGameLayoutCommon::ComputeJoystickZone()
{
    CBridge *bridge = CBridge::GetInstance();
    int position = PacManTEWindow::GetInstance()->GetControlMode() - CONTROL_JOYSTICK;     // 0 left, 1 centre, 2 right
    bool wide = IsWide();
    const Rect &zone = !wide ? bridge->m_BottomInside : position == 0 ? bridge->m_LeftInside : bridge->m_RightInside;
    int offset = wide ? (int)((float)Width(zone) * 0.1f) : 0;
    int size = (wide ? Width(zone) : Height(zone)) - offset * 2;
    bool left = position == 0;
    bool middle = !wide && position == 1;
    int x = left ? zone.left + offset : middle ? zone.left + (Width(zone) - size) / 2 : zone.right - offset - size;
    int y = zone.bottom - offset - size;
    int most = bridge->m_nTileSize * 31;
    if (most < size) {
        int spare = (size - most) / 2;
        size = most;
        x = x + spare;
        y = y + spare;
        int stageHeight = GetObjectHeight("STAGE");
        if (left)
            x = stageHeight * 2;
        else if (!middle)
            x = bridge->m_nWidth - size - stageHeight * 2;
        if (!wide && y + size < m_nStageY)
            y = m_nStageY - size - stageHeight;
    }
    m_Joystick = Rect(x, y, size, size);
}

// no function of its own in the game: how much of its zone an arrow takes
static float GetArrowShare()
{
    CBridge *bridge = CBridge::GetInstance();
    int longer = std::max(bridge->m_nWidth, bridge->m_nHeight);
    int shorter = std::min(bridge->m_nWidth, bridge->m_nHeight);
    return (float)longer / (float)shorter <= 1.6f ? 0.15f : 0.13f;
}

// part of 0x3df394
int CGameLayoutCommon::GetArrowSize()
{
    CBridge *bridge = CBridge::GetInstance();
    return (int)((float)(IsWide() ? Width(bridge->m_RightInside) : Height(bridge->m_BottomInside)) * GetArrowShare());
}

// 0x3dea24: beside the pause button, or below it in a wide page
void CGameLayoutCommon::ComputeSwipeTextBorders()
{
    CBridge *bridge = CBridge::GetInstance();
    bool wide = IsWide();
    int fontHeight = PacManTEWindow::GetInstance()->GetPooledResourceFont(ResourcesPool::FONT_SMALL)->GetFontHeight();
    const Rect &zone = bridge->m_LeftInside;
    int x = wide ? zone.left : m_PauseButton.right;
    int width = wide ? Width(zone) : bridge->m_nWidth - x * 2;
    int height = 0;
    for (int i = 0; i < 2; i++) {
        RichTextWidget *text = CustomMenuPage::CreateStandardRichTextWidgetWithKey(String("SWIPE_HINT"), Rect(0, 0, width, fontHeight),
            String("HELP_TEXT_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
        height = text->m_Bounds.bottom - text->m_Bounds.top;
        delete text;
        if (wide || height < fontHeight * 2 || i == 1)
            break;
        width = width + Width(m_PauseButton);       // when it needs a second line
    }
    int bottom = wide ? zone.bottom - (int)(GetArrowShare() * (float)Width(zone)) : m_nStageY - fontHeight / 2;
    m_SwipeText = Rect(x, bottom - height, width, height);
}

// 0x32e890: beside the pause button; or, in a wide page, below it and the big fruit
void CGameLayoutCommon::ComputeSwipeArrowsMaxBorders()
{
    CBridge *bridge = CBridge::GetInstance();
    if (!IsWide()) {
        int x = m_PauseButton.right;
        int top = bridge->m_BottomInside.top;
        m_SwipeArrows[0] = Rect(x, top, bridge->m_nWidth - x * 2, m_SwipeText.top - top);
        return;
    }
    int width = std::min(Width(bridge->m_LeftInside), Width(bridge->m_RightInside));
    int top = std::max(m_PauseButton.bottom, m_nBelowFruit);
    for (int side = 0; side < 2; side++) {
        const Rect &zone = side == 0 ? bridge->m_LeftInside : bridge->m_RightInside;
        m_SwipeArrows[side] = Rect(zone.left + (Width(zone) - width) / 2, top, width, m_SwipeText.top - top);
    }
}

// 0x2c4f80 (CGameLoop::UpdateControlsLayout): the arrows move by five places in a second
void CGameLayoutCommon::Update(int ticks)
{
    m_fArrowMove = m_fArrowMove + (float)ticks * 5.0f / 1000.0f;
    if (1.0f <= m_fArrowMove)
        m_fArrowMove = 0.0f;
    m_fArrowTime = m_fArrowTime + (float)ticks;
}

// ---------------------------------------------------------------- touches

// 0x2c9930: true when the pause button is let go. Otherwise the touch may be on the joystick.
bool CGameLayoutCommon::ButtonPressed(float x, float y, int phase)
{
    bool inside = (float)m_PauseButton.left <= x && x <= (float)m_PauseButton.right && (float)m_PauseButton.top <= y &&
                  y <= (float)m_PauseButton.bottom;
    if (inside && phase == CBridge::TOUCH_BEGAN)
        m_bPausePressed = true;
    else if (!inside)
        m_bPausePressed = false;
    if (inside && phase == CBridge::TOUCH_ENDED && m_bPausePressed) {
        m_bPausePressed = false;
        return true;
    }
    int key = PacManTEWindow::GetInstance()->GetControlMode() == CONTROL_SWIPE ? 0 : GetDPadTouch(x, y);
    if (key != 0)
        CBridge::GetInstance()->HandleNonTouch((unsigned int)key);
    return false;
}

// 0x2c4cb4, with the four triangles it looks into: the key of the side that is nearest, or 0 when the touch is not on the
// joystick, or no further from it than a quarter of its size
int CGameLayoutCommon::GetDPadTouch(float x, float y)
{
    float width = (float)Width(m_Joystick);
    float height = (float)Height(m_Joystick);
    float right = (x - (float)m_Joystick.left) / width - 0.5f;
    float down = (y - (float)m_Joystick.top) / height - 0.5f;
    if (width <= 0.0f || height <= 0.0f || 0.75f < std::fabs(right) || 0.75f < std::fabs(down))
        return 0;
    if (std::fabs(right) < std::fabs(down))
        return down < 0.0f ? CBridge::KEY_UP : CBridge::KEY_DOWN;
    return right < 0.0f ? CBridge::KEY_LEFT : CBridge::KEY_RIGHT;
}

// ---------------------------------------------------------------- drawing

// 0x40a294
void CGameLayoutCommon::DrawMenuButton()
{
    if (PacManTEWindow::m_bHideGraphicsForTouchControllers)
        return;
    m_pPauseSprite->PaintFrame(m_bPausePressed ? m_nPausePressedFrame : m_nPauseFrame, m_PauseButton.left + Width(m_PauseButton) / 2,
                               m_PauseButton.top + Height(m_PauseButton) / 2, 0);
}

// 0x40a5ec
void CGameLayoutCommon::DrawController(Renderer *renderer)
{
    if (PacManTEWindow::m_bHideGraphicsForTouchControllers)
        return;
    if (PacManTEWindow::GetInstance()->GetControlMode() == CONTROL_SWIPE)
        DrawControllerSwipe(renderer);
    else
        DrawControllerJoystick(renderer);
}

// parts of the two functions below in the game
void CGameLayoutCommon::DrawImage(Renderer *renderer, int resource, const Rect &place, float angle, float alpha)
{
    if (Width(place) <= 0 || Height(place) <= 0)
        return;
    ImageData *image = PacManTEWindow::GetInstance()->GetPooledImageCustomSized(resource, Width(place), Height(place));
    const unsigned char full = 0xff;
    ImageLayer layer;
    layer.SetImageName(image->m_sSource.c_str());
    layer.SetTextureCoordinates(0, 0, image->m_iWidth.m_iValue, image->m_iHeight.m_iValue);
    layer.SetPaintMode(0);
    layer.SetLayout(place);
    layer.SetLayoutAngle(angle);
    layer.SetColor(Color(full, full, full, (unsigned char)(alpha * 255.0f)));
    layer.Paint(renderer);
}

// 0x40a314: it leans the way she was told to go
void CGameLayoutCommon::DrawControllerJoystick(Renderer *renderer)
{
    static const struct { unsigned int m_uKey; int m_nImage; const char *m_szFrame; } states[] = {
        { 0, ResourcesPool::IMAGE_JOYSTICK_IDLE, "JOYSTICK_CENTER" },
        { CBridge::KEY_UP, ResourcesPool::IMAGE_JOYSTICK_UP, "JOYSTICK_UP" },
        { CBridge::KEY_DOWN, ResourcesPool::IMAGE_JOYSTICK_DOWN, "JOYSTICK_DOWN" },
        { CBridge::KEY_LEFT, ResourcesPool::IMAGE_JOYSTICK_LEFT, "JOYSTICK_LEFT" },
        { CBridge::KEY_RIGHT, ResourcesPool::IMAGE_JOYSTICK_RIGHT, "JOYSTICK_RIGHT" },
    };
    if (m_pJoystickSprite == nullptr)
        return;
    for (const auto &state : states) {
        if (state.m_uKey != CBridge::GetInstance()->m_uKeys)
            continue;
        DrawImage(renderer, state.m_nImage, m_Joystick, 0.0f, 1.0f);
        m_pJoystickSprite->PaintFrame(m_pJoystickSprite->GetFrameByName(state.m_szFrame), m_Joystick.left + Width(m_Joystick) / 2,
                                      m_Joystick.top + Height(m_Joystick) / 2, 0);
    }
}

// 0x3df394, with ComputeSwipeZone (0x2c4448), ComputeSwipeArrowPos (0x2c4114) and GetSwipeArrowAlpha (0x2c426c): a row of arrows
// that moves the way she goes, fainter at its ends, and a text below it. The arrows are gone after a while, and not there in the demo.
void CGameLayoutCommon::DrawControllerSwipe(Renderer *renderer)
{
    static const float angles[4] = {90.0f, 180.0f, -90.0f, 0.0f};   // by CStageData's DIRECTION_
    CBridge *bridge = CBridge::GetInstance();
    int direction = bridge->m_Settings.m_Puckman.m_nDirection;
    bool upright = direction == CStageData::DIRECTION_UP || direction == CStageData::DIRECTION_DOWN;
    bool backwards = direction == CStageData::DIRECTION_UP || direction == CStageData::DIRECTION_LEFT;
    int size = GetArrowSize();
    float shown = !m_bArrowsFade || m_fArrowTime < (float)FADE_FROM ? 1.0f : 1.0f - (m_fArrowTime - (float)FADE_FROM) / (float)FADE_TIME;
    for (const Rect &room : m_SwipeArrows) {
        if (shown <= 0.0f || size <= 0 || bridge->m_bDemo || Effects::IsHidden(Effects::ARROWS))
            break;
        int arrows = std::min((upright ? Height(room) : Width(room)) / size, (int)MOST_ARROWS);
        int length = arrows * size;
        int start = upright ? room.top + (Height(room) - length) / 2 : room.left + (Width(room) - length) / 2;
        int across = upright ? room.left + (Width(room) - size) / 2 : room.top + (Height(room) - size) / 2;
        for (int i = 0; i <= arrows && 0 < arrows; i++) {
            float at = (float)size * (backwards ? (float)i - m_fArrowMove : (float)i - 1.0f + m_fArrowMove);     // from the row's start
            float alpha = std::min((at + (float)size) / ((float)length * 0.4f + (float)size), ((float)length - at) / ((float)length * 0.4f));
            alpha = std::max(0.0f, std::min(1.0f, alpha));
            int along = start + (int)at;
            DrawImage(renderer, ResourcesPool::IMAGE_ARROW, upright ? Rect(across, along, size, size) : Rect(along, across, size, size),
                      angles[direction], alpha * shown);
        }
    }
    TextManager *texts = TextManager::m_pKernelModuleInst;
    Font *font = PacManTEWindow::GetInstance()->GetPooledResourceFont(ResourcesPool::FONT_SMALL);
    if (texts == nullptr || font == nullptr || Width(m_SwipeText) <= 0)
        return;
    TextRenderer text(font, 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
    text.m_Color = Color(Color::WHITE);
    text.DrawString(texts->GetString(String("SWIPE_HINT")), m_SwipeText, 0x40002, nullptr);
}

// ---------------------------------------------------------------- new: what else there is room for

// all that the arrows can take of it, whichever way they point
CGameLayoutCommon::Rect CGameLayoutCommon::GetArrowPlace(const Rect &room)
{
    int size = GetArrowSize();
    if (size <= 0 || Width(room) <= 0 || Height(room) <= 0)
        return Rect();
    int width = std::min(Width(room) / size, (int)MOST_ARROWS) * size;
    int height = std::max(1, std::min(Height(room) / size, (int)MOST_ARROWS)) * size;
    return Rect(room.left + (Width(room) - width) / 2, room.top + (Height(room) - height) / 2, width, height);
}

// The largest place with this shape beside or below the maze that nothing else is in. Its edges are at the edges of what is there,
// so all of those are tried. False when there is none.
bool CGameLayoutCommon::FindRoom(float width, float height, Rect &room)
{
    CBridge *bridge = CBridge::GetInstance();
    int gap = bridge->m_nTileSize / 3;
    int digit = CGameLoop::GetDigitWidth(bridge->m_pObjects->GetFrameByName("NUMBER_0"));
    const Rect stage(m_nStageX, m_nStageY, GetObjectWidth("STAGE") + GetObjectWidth("FROM") + digit * 8, bridge->m_nHeight - m_nStageY);
    std::vector<Rect> taken = { m_PauseButton, stage, m_Joystick, m_SwipeText, m_BigFruit };
    if (!Effects::IsHidden(Effects::ARROWS)) {
        taken.push_back(GetArrowPlace(m_SwipeArrows[0]));
        taken.push_back(GetArrowPlace(m_SwipeArrows[1]));
    }
    float best = 0.0f;
    for (const Rect &zone : { bridge->m_BottomInside, bridge->m_RightInside, bridge->m_LeftInside }) {
        std::vector<int> lefts(1, zone.left), rights(1, zone.right), tops(1, zone.top), bottoms(1, zone.bottom);
        for (const Rect &item : taken) {
            if (Width(item) <= 0 || Height(item) <= 0)
                continue;
            lefts.push_back(std::max(zone.left, item.right));
            rights.push_back(std::min(zone.right, item.left));
            tops.push_back(std::max(zone.top, item.bottom));
            bottoms.push_back(std::min(zone.bottom, item.top));
        }
        for (int left : lefts) for (int right : rights) for (int top : tops) for (int bottom : bottoms) {
            float scale = std::min((float)(right - left - gap * 2) / width, (float)(bottom - top - gap * 2) / height);
            if (right <= left || bottom <= top || scale <= best)
                continue;
            bool empty = true;
            for (const Rect &item : taken)
                empty = empty && (Width(item) <= 0 || Height(item) <= 0 || right <= item.left || item.right <= left || bottom <= item.top || item.bottom <= top);
            if (!empty)
                continue;
            best = scale;
            int roomWidth = (int)(width * scale);
            int roomHeight = (int)(height * scale);
            room = Rect((left + right - roomWidth) / 2, (top + bottom - roomHeight) / 2, roomWidth, roomHeight);
        }
    }
    return 0.0f < best;
}

// 0x40b2b8: "stage 1 / 256"
void CGameLayoutCommon::DrawStageNumber()
{
    CBridge *bridge = CBridge::GetInstance();
    MomongaSprite *sprite = bridge->m_pObjects;
    int digit = CGameLoop::GetDigitWidth(sprite->GetFrameByName("NUMBER_0"));
    int y = m_nStageY + GetObjectHeight("STAGE") / 2;
    int level = bridge->m_Settings.m_nLevel + 1;
    int stages = CProgressData::GetInstance()->m_nStages;
    sprite->PaintFrame(sprite->GetFrameByName("STAGE"), m_nStageX, y, 0);
    int x = m_nStageX + GetObjectWidth("STAGE") + (int)std::to_string(level).length() * digit;
    bridge->m_pGameLoop->DrawScore(x, y, level, CGameLoop::DIGITS_WHITE);
    if (stages == -1)
        return;
    x = x + digit;
    sprite->PaintFrame(sprite->GetFrameByName("FROM"), x, y, 0);
    x = x + GetObjectWidth("FROM") + ((int)std::to_string(stages).length() - 1) * digit + digit - GetObjectWidth("NUMBER_0");
    bridge->m_pGameLoop->DrawScore(x, y, stages, CGameLoop::DIGITS_WHITE);
}
