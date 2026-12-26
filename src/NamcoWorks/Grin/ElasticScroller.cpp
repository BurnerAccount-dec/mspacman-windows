// NamcoWorks::Grin::ElasticScroller, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
// All the arithmetic is in single precision, without fused multiply-adds, as in the game.
#include "NamcoWorks/Grin/ElasticScroller.h"
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/Grin/Standard/Window.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include <climits>
#include <cmath>

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Rendering::Renderer;

long long ElasticScroller::m_nAutohideDuration = 2000;     // 0x5ba1a0
ClassDesc *ElasticScroller::CD;

// The arm64 float-to-int conversion the game uses: saturating, NaN gives 0
static int ToInt(float value)
{
    if (value != value)
        return 0;
    if (value >= 2147483648.0f)
        return INT_MAX;
    if (value <= -2147483648.0f)
        return INT_MIN;
    return (int)value;
}

// 0x35e3bc
ElasticScroller::ElasticScroller()
{
    m_pWidget = nullptr;
    // not set by the game (whatever operator new left) until a target or a bounce is set: 0 here
    m_fTargetOffsetX = 0.0f;
    m_fTargetOffsetY = 0.0f;
    m_fTargetX = 0.0f;
    m_fTargetY = 0.0f;
    m_iBounceStepX = 0;
    m_iBounceStepsX = 0;
    m_iBounceStepY = 0;
    m_iBounceStepsY = 0;
    m_fBounceSpeedX = 0.0f;
    m_fBounceSpeedY = 0.0f;
    m_fAreaBottom = 0.0f;
    m_fAreaRight = 0.0f;
    m_fAreaTop = 0.0f;
    m_fAreaLeft = 0.0f;
    m_fBottom = 0.0f;
    m_fRight = 0.0f;
    m_fTop = 0.0f;
    m_fLeft = 0.0f;
    Init();
}

// 0x35e494
ElasticScroller::ElasticScroller(Widget *widget)
{
    m_pWidget = widget;
    // not set by the game (whatever operator new left) until a target or a bounce is set: 0 here
    m_fTargetOffsetX = 0.0f;
    m_fTargetOffsetY = 0.0f;
    m_fTargetX = 0.0f;
    m_fTargetY = 0.0f;
    m_iBounceStepX = 0;
    m_iBounceStepsX = 0;
    m_iBounceStepY = 0;
    m_iBounceStepsY = 0;
    m_fBounceSpeedX = 0.0f;
    m_fBounceSpeedY = 0.0f;
    m_fAreaBottom = 0.0f;
    m_fAreaRight = 0.0f;
    m_fAreaTop = 0.0f;
    m_fAreaLeft = 0.0f;
    m_fBottom = 0.0f;
    m_fRight = 0.0f;
    m_fTop = 0.0f;
    m_fLeft = 0.0f;
    Init();
}

// 0x35e450
void *ElasticScroller::InstantiateClass()
{
    return new ElasticScroller();
}

// 0x2b33b4
ClassDesc *ElasticScroller::GetCD()
{
    return CD;
}

// 0x363310
bool ElasticScroller::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358910
bool ElasticScroller::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35e57c
ElasticScroller::~ElasticScroller()
{
}

// 0x327e38
String ElasticScroller::GetDescription()
{
    return String("ElasticScroller");
}

// 0x2f6eb4: the speeds, the elasticity and the target are left as they were (the constructors leave them unset)
void ElasticScroller::Init()
{
    m_fAreaLeft = 0.0f;
    m_bFollowPosition = true;
    m_eScrollStyle = 0;
    unsigned char red = 70, green = 70, blue = 70;
    m_eStateX = STATE_NONE;
    m_eStateY = STATE_NONE;
    m_bOutsideX = false;
    m_bOutsideY = false;
    m_iStartX = 0;
    m_iStartY = 0;
    m_iElasticityX = 0;
    m_iElasticityY = 0;
    m_fAreaTop = 0.0f;
    m_fAreaRight = 0.0f;
    m_fAreaBottom = 0.0f;
    m_fLeft = 0.0f;
    m_fTop = 0.0f;
    m_fRight = 0.0f;
    m_fBottom = 0.0f;
    m_fSpeedX = 0.0f;
    m_fSpeedY = 0.0f;
    m_cScrollBarColor = Color(red, green, blue);
    m_nScrollBarTime = m_nAutohideDuration;
}

// 0x2b33c4
void ElasticScroller::ScrollOutsideX(bool outside)
{
    m_bOutsideX = outside;
}

// 0x2b33cc
void ElasticScroller::ScrollOutsideY(bool outside)
{
    m_bOutsideY = outside;
}

// 0x2b33d4
bool ElasticScroller::IsOutsideX() const
{
    return m_bOutsideX;
}

// 0x2b33dc
bool ElasticScroller::IsOutsideY() const
{
    return m_bOutsideY;
}

// 0x2b6350: the widget is wider than the area
bool ElasticScroller::NeedsHorizontalScroll() const
{
    return m_fAreaRight - m_fAreaLeft < m_fRight - m_fLeft;
}

// 0x2b6374
bool ElasticScroller::NeedsVerticalScroll() const
{
    return m_fAreaBottom - m_fAreaTop < m_fBottom - m_fTop;
}

// 0x37d4b0: a horizontal scroll bar is never drawn
void ElasticScroller::PaintScrollBar(Renderer *renderer, Appearance *appearance)
{
    if (NeedsHorizontalScroll()) {
        PaintHorizontalScrollBar(renderer, appearance);
    }
    if (NeedsVerticalScroll()) {
        PaintVerticalScrollBar(renderer, appearance);
    }
}

// 0x2dc1b0: does nothing
void ElasticScroller::PaintHorizontalScrollBar(Renderer *, Appearance *)
{
}

// 0x37d2dc: the scroller is asked whether it is a Window, which it never is. With an appearance that hides its scroll
// bars, the bar fades out as its time runs down (a division by a zero duration gives 0, as on arm64).
void ElasticScroller::PaintVerticalScrollBar(Renderer *renderer, Appearance *appearance)
{
    if (IsKindOf(Standard::Window::CD)) {
        return;
    }
    Color color = (Color)m_cScrollBarColor;
    unsigned int alpha = 0xff;
    if (appearance->AutoHideScrollBar()) {
        long long scaled = m_nScrollBarTime * 0xff;
        alpha = (unsigned char)(m_nAutohideDuration != 0 ? scaled / m_nAutohideDuration : 0);
    }
    color.a = (unsigned char)alpha;
    if (alpha == 0) {
        return;
    }
    int startY = m_iStartY;
    float areaTop = m_fAreaTop;
    float span = m_fAreaBottom - areaTop;
    float start = (float)startY;
    float bottom = m_fBottom;
    span = span - start;
    float ratio = span / (bottom - m_fTop);
    int barSize = appearance->GetScrollBarSize();
    float height = m_fAreaBottom - m_fAreaTop;
    float size = height * ratio;
    if (size < 10.0f) {
        size = 10.0f;
    }
    float x = m_fAreaRight - (float)barSize;
    float top = m_fTop;
    float startF = (float)m_iStartY;
    float position = (height - size) * ((startF - top) / ((m_fBottom - top) - height));
    float offset = top - startF;
    renderer->PushClipState();
    renderer->SetNoClip();
    renderer->PushColor();
    renderer->SetColor(color);
    renderer->PushRasterPos();
    renderer->OffsetRasterPos(0, ToInt(-offset));
    appearance->DrawScrollBarVertical(renderer, ToInt(x), 0, ToInt(m_fAreaBottom - m_fAreaTop), ToInt(position), ToInt(size),
                                      (Appearance::StyleFlags_t)0x66);
    renderer->PopRasterPos();
    renderer->PopColor();
    renderer->PopClipState();
}

// 0x2b6398
void ElasticScroller::ShowScrollBar()
{
    m_nScrollBarTime = m_nAutohideDuration;
}

// 0x38beb8: a step of each kind of scrolling; a target is only followed vertically
void ElasticScroller::OnUpdate(long long ticks)
{
    if (m_eStateX == STATE_BOUNCE_BACK) {
        float speed = 0.0f;
        FiltreScrollSpeedX(speed);
        MakeHorizontalScroll(speed);
        if (m_iBounceStepsX < m_iBounceStepX) {
            m_eStateX = STATE_NONE;
        }
        m_iBounceStepX = m_iBounceStepX + 1;
    }
    if (m_eStateY == STATE_BOUNCE_BACK) {
        float speed = 0.0f;
        FiltreScrollSpeedY(speed);
        MakeVerticalScroll(speed);
        if (m_iBounceStepsY < m_iBounceStepY) {
            m_eStateY = STATE_NONE;
        }
        m_iBounceStepY = m_iBounceStepY + 1;
    }
    if (m_eStateX == STATE_INERTIAL) {
        float speed = m_fSpeedX;
        FiltreScrollSpeedX(speed);
        m_fSpeedX = speed;
        MakeHorizontalScroll(speed);
        if (!IsOutsideX() || 0.1f <= fabsf(m_fSpeedX)) {
            if (fabsf(speed) < 0.1f && !IsOutsideX()) {
                m_eStateX = STATE_NONE;
            }
        } else {
            InitBounceBackX();
            m_eStateX = STATE_BOUNCE_BACK;
        }
    }
    if (m_eStateY == STATE_INERTIAL) {
        float speed = m_fSpeedY;
        FiltreScrollSpeedY(speed);
        m_fSpeedY = speed;
        MakeVerticalScroll(speed);
        if (!IsOutsideY() || 0.1f <= fabsf(m_fSpeedY)) {
            if (fabsf(speed) < 0.1f && !IsOutsideY()) {
                m_eStateY = STATE_NONE;
            }
        } else {
            InitBounceBackY();
            m_eStateY = STATE_BOUNCE_BACK;
        }
    }
    if (m_eStateY == STATE_TO_TARGET) {
        float speed = m_fSpeedY;
        FiltreScrollSpeedY(speed);
        if (0.01f <= fabsf(speed)) {
            m_fSpeedY = speed;
            MakeVerticalScroll(speed);
        } else {
            m_eStateY = STATE_NONE;
            m_fSpeedY = 0.0f;
        }
    }
    if (m_eStateX == STATE_NONE && m_eStateY == STATE_NONE) {
        RefreshScrollArea();
    }
    long long time = m_nScrollBarTime - ticks;
    if (time < 0) {
        time = 0;
    }
    m_nScrollBarTime = time;
    if (IsScrolling()) {
        ShowScrollBar();
    }
}

// 0x2b63ac
void ElasticScroller::OnPaint(Renderer *renderer, Appearance *appearance)
{
    PaintScrollBar(renderer, appearance);
}

// 0x319d64: the area is the parent's size (the desktop's for an item with neither parent nor owner; an owned item
// with no parent reads through a null pointer, as in the game)
void ElasticScroller::RefreshScrollArea()
{
    Widget *parent = (Widget *)m_pWidget->GetParent();
    if (parent == nullptr && m_pWidget->GetOwner() == nullptr) {
        parent = Desktop::m_pInstance;
    }
    nwRectT<int> area = parent->GetLayout(nullptr);
    m_fAreaLeft = 0.0f;
    m_fAreaTop = 0.0f;
    m_fAreaRight = (float)(area.right - area.left) + 0.0f;
    m_fAreaBottom = (float)(area.bottom - area.top) + 0.0f;
    nwRectT<int> layout = m_pWidget->GetLayout(nullptr);
    m_fLeft = (float)layout.left;
    m_fTop = (float)layout.top;
    m_fRight = (float)layout.left + (float)(layout.right - layout.left);
    m_fBottom = (float)layout.top + (float)(layout.bottom - layout.top);
}

// 0x2b33e4
void ElasticScroller::SetScrollStyle(ScrollStyle_t style)
{
    m_eScrollStyle = style;
}

// 0x2b63cc
bool ElasticScroller::IsScrollable(ScrollDirection_t direction) const
{
    unsigned int result = 0;
    if ((direction & SCROLL_HORIZONTAL) != 0 && NeedsHorizontalScroll()) {
        result = 1;
    }
    if ((direction >> 1 & 1) != 0 && NeedsVerticalScroll()) {
        result = result | 2;
    }
    return result != 0;
}

// 0x2b6448
bool ElasticScroller::IsScrolling() const
{
    return m_eStateX != STATE_NONE || m_eStateY != STATE_NONE;
}

// 0x38c154
void ElasticScroller::ScrollManual(float dx, float dy, bool stop)
{
    m_eStateX = STATE_MANUAL;
    m_eStateY = STATE_MANUAL;
    float speedY = dy;
    float speedX = dx;
    FiltreScrollSpeedX(speedX);
    FiltreScrollSpeedY(speedY);
    MakeHorizontalScroll(speedX);
    MakeVerticalScroll(speedY);
    if (stop) {
        StopScrolling();
    }
}

// 0x2b6468
void ElasticScroller::ScrollInertial(float speedX, float speedY)
{
    m_eStateX = STATE_INERTIAL;
    m_eStateY = STATE_INERTIAL;
    m_fSpeedX = speedX;
    m_fSpeedY = speedY;
}

// 0x2b64e0
void ElasticScroller::StopScrolling()
{
    m_eStateX = STATE_NONE;
    m_eStateY = STATE_NONE;
}

// 0x2dc2dc
void ElasticScroller::ScrollBounceBack()
{
    InitBounceBackX();
    InitBounceBackY();
    m_eStateX = STATE_BOUNCE_BACK;
    m_eStateY = STATE_BOUNCE_BACK;
}

// 0x2b6480: each speed is made to point back towards 0 from where the offset leads
void ElasticScroller::ScrollToTarget(float offsetX, float offsetY, float speedX, float speedY, float targetX, float targetY)
{
    m_fTargetY = targetY;
    m_eStateX = STATE_TO_TARGET;
    m_eStateY = STATE_TO_TARGET;
    m_fTargetX = targetX;
    m_fTargetOffsetX = offsetX;
    m_fTargetOffsetY = offsetY;
    float signX = 1.0f;
    if (0.0f <= offsetX + m_fLeft) {
        signX = -1.0f;
    }
    float signY = 1.0f;
    if (0.0f <= offsetY + m_fTop) {
        signY = -1.0f;
    }
    m_fSpeedX = signX * speedX;
    m_fSpeedY = signY * speedY;
}

// 0x2b33ec
int ElasticScroller::GetScrollOffsetX()
{
    return ToInt(m_fLeft - m_fAreaLeft);
}

// 0x2b3400
int ElasticScroller::GetScrollOffsetY()
{
    return ToInt(m_fTop - m_fAreaTop);
}

// 0x2dc248: the speed change that brings the widget back within its start or the area's right side in a number of
// steps that grows with the distance (with no elasticity the count saturates and wraps, in 32 bits, as on arm64)
void ElasticScroller::InitBounceBackX()
{
    float width = m_fAreaRight - m_fAreaLeft;
    float limit = (float)m_iElasticityX * width / 100.0f;
    float distance;
    if (m_fLeft <= (float)m_iStartX) {
        if (width <= m_fRight) {
            distance = 0.0f;
        } else {
            distance = width - m_fRight;
        }
    } else {
        distance = (float)m_iStartX - m_fLeft;
    }
    m_iBounceStepX = 0;
    int steps = ToInt(fabsf(distance) * 15.0f / limit);
    m_iBounceStepsX = (int)((unsigned int)steps + 1u);
    m_fBounceSpeedX = (distance + distance) / (float)(int)(((unsigned int)steps + 1u) * ((unsigned int)steps + 2u));
}

// 0x2dc1b4
void ElasticScroller::InitBounceBackY()
{
    float height = m_fAreaBottom - m_fAreaTop;
    float limit = (float)m_iElasticityY * height / 100.0f;
    float distance;
    if (m_fTop <= (float)m_iStartY) {
        if (height <= m_fBottom) {
            distance = 0.0f;
        } else {
            distance = height - m_fBottom;
        }
    } else {
        distance = (float)m_iStartY - m_fTop;
    }
    m_iBounceStepY = 0;
    int steps = ToInt(fabsf(distance) * 15.0f / limit);
    m_iBounceStepsY = (int)((unsigned int)steps + 1u);
    m_fBounceSpeedY = (distance + distance) / (float)(int)(((unsigned int)steps + 1u) * ((unsigned int)steps + 2u));
}

// 0x2dbce8: still within the elasticity on both sides after moving
bool ElasticScroller::IsInsideElasticityLimitsX(float dx) const
{
    float limit = (float)m_iElasticityX * (m_fAreaRight - m_fAreaLeft) / 100.0f;
    if (limit <= dx + m_fLeft) {
        return false;
    }
    return (m_fAreaRight - m_fAreaLeft) - limit < dx + m_fRight;
}

// 0x2dbf4c
bool ElasticScroller::IsInsideElasticityLimitsY(float dy) const
{
    float limit = (float)m_iElasticityY * (m_fAreaBottom - m_fAreaTop) / 100.0f;
    if (limit <= dy + m_fTop) {
        return false;
    }
    return (m_fAreaBottom - m_fAreaTop) - limit < dy + m_fBottom;
}

// 0x2dbd3c: no horizontal movement when the widget fits; outside the area the movement is held at the elasticity
// limit, then the speed is filtered for the kind of scrolling
void ElasticScroller::FiltreScrollSpeedX(float &speed) const
{
    float limit = (float)m_iElasticityX * (m_fAreaRight - m_fAreaLeft) / 100.0f;
    int side;
    if (!NeedsHorizontalScroll()) {
        side = 0;
        speed = 0.0f;
    } else {
        side = 0;
        if (IsOutsideX()) {
            float value = speed;
            if (value + m_fLeft <= (float)m_iStartX) {
                if ((m_fAreaRight - m_fAreaLeft) <= value + m_fRight) {
                    goto filter;
                }
                side = -1;
                if (IsInsideElasticityLimitsX(value)) {
                    goto filter;
                }
                value = ((m_fAreaRight - m_fAreaLeft) - limit) - m_fRight;
            } else {
                side = 1;
                if (IsInsideElasticityLimitsX(value)) {
                    goto filter;
                }
                value = speed - (((speed + m_fLeft) - (float)m_iStartX) - limit);
            }
            speed = value;
        }
    }
filter:
    switch (m_eStateX) {
    case STATE_MANUAL:
        FiltreManualScrollSpeed(IsOutsideX(), speed, side);
        return;
    case STATE_INERTIAL:
        FiltreInertialScrollSpeed(IsOutsideX(), speed);
        return;
    case STATE_BOUNCE_BACK:
        FiltreBounceBackScrollSpeedX(IsOutsideX(), limit, speed);
        return;
    case STATE_TO_TARGET:
        FilterScrollToTargetHorizontalScrollSpeed(speed);
        return;
    default:
        return;
    }
}

// 0x2dbfa0
void ElasticScroller::FiltreScrollSpeedY(float &speed) const
{
    float limit = (float)m_iElasticityY * (m_fAreaBottom - m_fAreaTop) / 100.0f;
    int side;
    if (!NeedsVerticalScroll()) {
        side = 0;
        speed = 0.0f;
    } else {
        side = 0;
        if (IsOutsideY()) {
            float value = speed;
            if (value + m_fTop <= (float)m_iStartY) {
                if ((m_fAreaBottom - m_fAreaTop) <= value + m_fBottom) {
                    goto filter;
                }
                side = -1;
                if (IsInsideElasticityLimitsY(value)) {
                    goto filter;
                }
                value = ((m_fAreaBottom - m_fAreaTop) - limit) - m_fBottom;
            } else {
                side = 1;
                if (IsInsideElasticityLimitsY(value)) {
                    goto filter;
                }
                value = speed - (((speed + m_fTop) - (float)m_iStartY) - limit);
            }
            speed = value;
        }
    }
filter:
    switch (m_eStateY) {
    case STATE_MANUAL:
        FiltreManualScrollSpeed(IsOutsideY(), speed, side);
        return;
    case STATE_INERTIAL:
        FiltreInertialScrollSpeed(IsOutsideY(), speed);
        return;
    case STATE_BOUNCE_BACK:
        FiltreBounceBackScrollSpeedY(IsOutsideY(), limit, speed);
        return;
    case STATE_TO_TARGET:
        FilterScrollToTargetVerticalScrollSpeed(speed);
        return;
    default:
        return;
    }
}

// 0x2dbc0c: dragging further outside moves at 0.4 of the speed, at least one pixel
void ElasticScroller::FiltreManualScrollSpeed(bool outside, float &speed, int side) const
{
    int direction = -1;
    if (0.0f <= speed) {
        direction = 1;
    }
    if (side == direction && outside) {
        float value = speed * 0.4f;
        if (fabsf(value) < 1.0f) {
            value = (float)direction;
        }
        speed = value;
    }
}

// 0x2dbc54: the speed drops by 1/31 each step (by a quarter outside the area), and stops under 0.1
void ElasticScroller::FiltreInertialScrollSpeed(bool outside, float &speed) const
{
    float value;
    if (outside) {
        value = speed * 0.75f;
    } else {
        value = speed * 0.967741907f;
        if (fabsf(value) < 0.1f) {
            value = 0.0f;
        }
    }
    speed = value;
}

// 0x2dbc98: outside the area, the speed for the step reached
float ElasticScroller::FiltreBounceBackScrollSpeedX(bool outside, float limit, float &speed) const
{
    if (outside) {
        limit = (float)(m_iBounceStepsX - m_iBounceStepX) * m_fBounceSpeedX;
        speed = limit;
    }
    return limit;
}

// 0x2dbcc0
float ElasticScroller::FiltreBounceBackScrollSpeedY(bool outside, float limit, float &speed) const
{
    if (outside) {
        limit = (float)(m_iBounceStepsY - m_iBounceStepY) * m_fBounceSpeedY;
        speed = limit;
    }
    return limit;
}

// 0x2dbc00: no horizontal movement towards a target
void ElasticScroller::FilterScrollToTargetHorizontalScrollSpeed(float &speed) const
{
    speed = 0.0f;
}

// 0x2dbba0: the step that would pass the target is shortened to end on it (to nothing within 0.01)
void ElasticScroller::FilterScrollToTargetVerticalScrollSpeed(float &speed) const
{
    float value = speed;
    float position = (m_fTop + m_fTargetOffsetY) + value;
    float target = m_fTargetY;
    if (0.0f <= value) {
        if (position < target) {
            return;
        }
    } else if (target < position) {
        return;
    }
    if (0.01f <= fabsf(position - target)) {
        value = value - (position - target);
    } else {
        value = 0.0f;
    }
    speed = value;
}

// 0x38bd1c: the widget is outside when it has moved right of its start or its right side is inside the area
void ElasticScroller::MakeHorizontalScroll(float dx)
{
    m_fLeft = m_fLeft + dx;
    m_fRight = m_fRight + dx;
    bool outside = false;
    if (NeedsHorizontalScroll()) {
        outside = true;
        if (m_fLeft <= (float)m_iStartX) {
            outside = m_fRight < m_fAreaRight - m_fAreaLeft;
        }
    }
    ScrollOutsideX(outside);
    SetScrollingPosition(ToInt(m_fLeft), ToInt(m_fTop));
}

// 0x38bdb8: with an elasticity under 0.1 the movement stops at the start and at the area's bottom
void ElasticScroller::MakeVerticalScroll(float dy)
{
    bool outside = false;
    if (NeedsVerticalScroll()) {
        outside = true;
        if (dy + m_fTop <= (float)m_iStartY) {
            outside = dy + m_fBottom < m_fAreaBottom - m_fAreaTop;
        }
    }
    if ((float)m_iElasticityY < 0.1f) {
        float from = m_fTop;
        float to = (float)m_iStartY;
        if (to < from + dy) {
            dy = to - from;
        } else {
            from = m_fBottom;
            to = m_fAreaBottom - m_fAreaTop;
            if (from + dy < to) {
                dy = to - from;
            }
        }
        outside = false;
    }
    ScrollOutsideY(outside);
    float top = m_fTop;
    m_fBottom = m_fBottom + dy;
    m_fTop = dy + top;
    SetScrollingPosition(ToInt(m_fLeft), ToInt(dy + top));
}

// 0x38bcf0: moves the widget without taking the place as its new start
void ElasticScroller::SetScrollingPosition(int x, int y)
{
    m_bFollowPosition = false;
    m_pWidget->SetPosition(x, y);
    m_bFollowPosition = true;
}

} }
