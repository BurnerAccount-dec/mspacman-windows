// NamcoWorks::Grin::ElasticScroller (libfmk.so, arm64): the scrolling of a widget inside its parent. It keeps the
// parent's area and the widget's layout in floats and moves the widget by dragging (manual), by its own speed slowing
// down (inertial), back inside the area once let go outside it (bounce back), or towards a target; an elasticity in
// percent of the area lets the widget be dragged that far outside it.
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"

namespace NamcoWorks { namespace System { namespace Rendering { class Renderer; } } }

namespace NamcoWorks { namespace Grin {

class Widget;
class Appearance;

enum ScrollDirection_t {
    SCROLL_HORIZONTAL = 1,
    SCROLL_VERTICAL = 2
};

enum ScrollStyle_t {
    SCROLLSTYLE_NONE = 0
};

class ElasticScroller : public System::Reflection::nwObject
{
public:
    enum State_t {
        STATE_NONE = 0,
        STATE_MANUAL = 1,
        STATE_INERTIAL = 2,
        STATE_BOUNCE_BACK = 3,
        STATE_TO_TARGET = 4
    };

    Widget *m_pWidget;          // 0x10
    float m_fAreaLeft;          // 0x18: the parent's area, from 0
    float m_fAreaTop;           // 0x1c
    float m_fAreaRight;         // 0x20
    float m_fAreaBottom;        // 0x24
    float m_fLeft;              // 0x28: the widget's layout
    float m_fTop;               // 0x2c
    float m_fRight;             // 0x30
    float m_fBottom;            // 0x34
    int m_eScrollStyle;         // 0x38: kept, never read
    int m_eStateX;              // 0x3c
    int m_eStateY;              // 0x40
    bool m_bOutsideX;           // 0x44
    bool m_bOutsideY;           // 0x45
    int m_iStartX;              // 0x48: where the widget was last put by anything but the scroller
    int m_iStartY;              // 0x4c
    bool m_bFollowPosition;     // 0x50: false while the scroller moves the widget
    float m_fSpeedX;            // 0x54
    float m_fSpeedY;            // 0x58
    float m_fTargetOffsetX;     // 0x5c
    float m_fTargetOffsetY;     // 0x60
    float m_fTargetX;           // 0x64
    float m_fTargetY;           // 0x68
    int m_iElasticityX;         // 0x6c: percent of the area's width
    int m_iElasticityY;         // 0x70
    int m_iBounceStepX;         // 0x74
    int m_iBounceStepsX;        // 0x78
    int m_iBounceStepY;         // 0x7c
    int m_iBounceStepsY;        // 0x80
    float m_fBounceSpeedX;      // 0x84: each step's speed change
    float m_fBounceSpeedY;      // 0x88
    System::Reflection::nw_property_color m_cScrollBarColor;   // 0x90: 70, 70, 70
    long long m_nScrollBarTime; // 0xa8: how long the scroll bar stays shown, counting down

    static long long m_nAutohideDuration;
    static System::Reflection::ClassDesc *CD;

    ElasticScroller();
    ElasticScroller(Widget *widget);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~ElasticScroller() override;
    NamcoWorksApi::Types::String GetDescription() override;
    virtual void ScrollOutsideX(bool outside);                                          // 0x080
    virtual void ScrollOutsideY(bool outside);                                          // 0x088
    virtual bool IsOutsideX() const;                                                    // 0x090
    virtual bool IsOutsideY() const;                                                    // 0x098
    virtual bool NeedsHorizontalScroll() const;                                         // 0x0a0
    virtual bool NeedsVerticalScroll() const;                                           // 0x0a8
    virtual void PaintScrollBar(System::Rendering::Renderer *renderer, Appearance *appearance);  // 0x0b0
    virtual void ShowScrollBar();                                                       // 0x0b8
    virtual void OnUpdate(long long ticks);                                             // 0x0c0
    virtual void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance);        // 0x0c8
    virtual void RefreshScrollArea();                                                   // 0x0d0
    virtual void SetScrollStyle(ScrollStyle_t style);                                   // 0x0d8
    virtual bool IsScrollable(ScrollDirection_t direction) const;                       // 0x0e0
    virtual bool IsScrolling() const;                                                   // 0x0e8
    virtual void ScrollManual(float dx, float dy, bool stop);                           // 0x0f0
    virtual void ScrollInertial(float speedX, float speedY);                            // 0x0f8
    virtual void StopScrolling();                                                       // 0x100
    virtual void ScrollBounceBack();                                                    // 0x108
    virtual void ScrollToTarget(float offsetX, float offsetY, float speedX, float speedY, float targetX, float targetY);  // 0x110
    virtual int GetScrollOffsetX();                                                     // 0x118
    virtual int GetScrollOffsetY();                                                     // 0x120

    void Init();
    void InitBounceBackX();
    void InitBounceBackY();
    bool IsInsideElasticityLimitsX(float dx) const;
    bool IsInsideElasticityLimitsY(float dy) const;
    void FiltreScrollSpeedX(float &speed) const;
    void FiltreScrollSpeedY(float &speed) const;
    void FiltreManualScrollSpeed(bool outside, float &speed, int side) const;
    void FiltreInertialScrollSpeed(bool outside, float &speed) const;
    float FiltreBounceBackScrollSpeedX(bool outside, float limit, float &speed) const;
    float FiltreBounceBackScrollSpeedY(bool outside, float limit, float &speed) const;
    void FilterScrollToTargetHorizontalScrollSpeed(float &speed) const;
    void FilterScrollToTargetVerticalScrollSpeed(float &speed) const;
    void MakeHorizontalScroll(float dx);
    void MakeVerticalScroll(float dy);
    void SetScrollingPosition(int x, int y);
    void PaintHorizontalScrollBar(System::Rendering::Renderer *renderer, Appearance *appearance);
    void PaintVerticalScrollBar(System::Rendering::Renderer *renderer, Appearance *appearance);
};

} }
