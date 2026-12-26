// NamcoWorks::Grin::LayeredWidget, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Layers/MomongaLayer.h"
#include "NamcoWorks/Grin/Layers/NineGridLayer.h"
#include "NamcoWorks/Grin/Layers/TextLayer.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorksApi/Split.h"
#include <cstdlib>
#include <cstring>

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::nwPointT;
using NamcoWorksApi::Types::nwRectT;
using Layers::ImageLayer;
using Layers::Layer;
using Layers::MomongaLayer;
using Layers::NineGridLayer;
using Layers::TextLayer;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nwObject;
using System::Rendering::Renderer;

System::Reflection::ClassDesc *LayeredWidget::CD;

// inlined in the game wherever a state's layers are made
LayeredWidget::StateLayers::StateLayers(const char *name, LayeredWidget *owner)
    : m_sState(name), m_nReferences(0), m_nExpireTime(0), m_pOwner(owner)
{
}

// 0x33aaf0: the layers are deleted with it
LayeredWidget::StateLayers::~StateLayers()
{
    for (int i = 0; i < m_Layers.m_nCount; i++) {
        Layer *layer = m_Layers[i];
        if (layer != nullptr) {
            delete layer;
            m_Layers[i] = nullptr;
        }
    }
}

// 0x2dc774
const char *LayeredWidget::StateLayers::GetStateStr()
{
    return m_sState.c_str();
}

// 0x318894: the first layer whose layout holds the point
Layer *LayeredWidget::StateLayers::GetLayerByPoint(nwPointT<int> &point)
{
    for (int i = 0; i < m_Layers.m_nCount; i++) {
        Layer *layer = m_Layers[i];
        nwRectT<int> layout = layer->GetLayout();
        if (layout.Contains(point.x, point.y)) {
            return layer;
        }
    }
    return nullptr;
}

// 0x32e78c
Layer *LayeredWidget::StateLayers::GetLayerByName(const char *name)
{
    for (int i = 0; i < m_Layers.m_nCount; i++) {
        String layerName = m_Layers[i]->GetName();
        if (strcmp(layerName.c_str(), name) == 0) {
            return m_Layers[i];
        }
    }
    return nullptr;
}

// 0x3b7980: white background and text, and one state of its own; the caption becomes the description
LayeredWidget::LayeredWidget(const char *name) : Widget(name)
{
    m_bToDoAutosizeToLayers = false;
    m_bAllowAutosizeToLayers = false;
    m_pStateRedirs = nullptr;
    m_uCurrentState = 0;
    m_nStateTicks = 0;
    m_uDefaultState = 0;
    m_cBkgColor = Color(Color::WHITE);
    m_cTxtColor = Color(Color::WHITE);
    InitDefaultStateLayers();
}

// 0x3b93f8
void *LayeredWidget::InstantiateClass()
{
    return new LayeredWidget("LayeredWidget");
}

// 0x2b3504
ClassDesc *LayeredWidget::GetCD()
{
    return CD;
}

// 0x363298
bool LayeredWidget::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x356380
bool LayeredWidget::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3b624c
LayeredWidget::~LayeredWidget()
{
    DeleteAllLayers(false);
    int count = m_StateLayers.m_nCount;
    for (int i = 0; i < count; i++) {
        StateLayers *layers = m_StateLayers[i];
        if (layers != nullptr) {
            delete layers;
        }
    }
    free(m_pStateRedirs);
}

// 0x327e68
String LayeredWidget::GetDescription()
{
    return String("LayeredWidget");
}

// 0x3948f0: the same properties as a widget's
void LayeredWidget::DoAddProperties()
{
    GrinItem::DoAddProperties();
    AddCategory("Widget");
    m_sParentName.SetReadOnly(true);
    AddProperty("Parent", "m_sParentName", &m_sParentName);
    AddProperty("Caption", "m_sCaption", &m_sCaption);
    m_sCaptionId.SetReadOnly(true);
    AddProperty("Caption ID", "m_sCaptionId", &m_sCaptionId);
    AddProperty("ID", "m_uidName", &m_uidName);
    AddCategory("Layout");
    AddProperty("Left", "m_iPositionX", &m_iPositionX);
    AddProperty("Top", "m_iPositionY", &m_iPositionY);
    AddProperty("Width", "m_iPositionWidth", &m_iPositionWidth);
    AddProperty("Height", "m_iPositionHeight", &m_iPositionHeight);
    AddProperty("Dynamic layout", "m_pDynamicLayout", &m_pDynamicLayout);
    AddProperty("Multi touch enable", "m_MultiTouchEnable", &m_MultiTouchEnable);
    AddCategory("Fonts and texts");
    AddProperty("System font index", "m_iSystemFontIndex", &m_iSystemFontIndex);
    AddProperty("Font", "m_sFontName", &m_sFontName);
    AddProperty("Font size", "m_iFontSize", &m_iFontSize);
    AddProperty("Font letter spacing", "m_iFontLetterSpacing", &m_iFontLetterSpacing);
    AddCategory("Colors");
    AddProperty("Background color", "m_cBkgColor", &m_cBkgColor);
    AddProperty("Text color", "m_cTxtColor", &m_cTxtColor);
    AddProperty("Modulate color", "m_cColor", &m_cColor);
    AddCategory("Fill mode");
    AddProperty("Gradient", "m_pFillMode", &m_pFillMode);
}

// 0x391984: fits itself to its layers when asked to and allowed; a state whose time is up moves on (the layers of the
// state it was in are still the ones updated)
int LayeredWidget::OnUpdate(long long ticks)
{
    if (m_bToDoAutosizeToLayers && m_bAllowAutosizeToLayers) {
        AutosizeToLayers();
        m_bToDoAutosizeToLayers = false;
    }
    m_nStateTicks = m_nStateTicks + ticks;
    StateLayers *layers = getAt(m_uCurrentState);
    if (layers != nullptr) {
        _tStateRedir &state = m_pStateRedirs[m_uCurrentState];
        unsigned int next = state.m_uNextState;
        if (next != m_uCurrentState && (long long)(unsigned long long)state.m_uExpireTime <= m_nStateTicks) {
            SwitchToState(next);
        }
        for (int i = 0; i < layers->m_Layers.m_nCount; i++) {
            layers->m_Layers[i]->OnUpdate(ticks);
        }
    }
    return Widget::OnUpdate(ticks);
}

// 0x393364: the widget, then the current state's layers
void LayeredWidget::OnPaint(Renderer *renderer, Appearance *appearance)
{
    Widget::OnPaint(renderer, appearance);
    renderer->PushColor();
    StateLayers *layers = getAt(m_uCurrentState);
    if (layers->m_Layers.m_nCount != 0) {
        Layer **items = layers->m_Layers.m_Items.data();
        for (int i = 0; i < layers->m_Layers.m_nCount; i++) {
            PaintLayer(layers, items[i], renderer, appearance);
        }
    }
    renderer->PopColor();
}

// 0x2b6654
void LayeredWidget::OnPrePaint(Renderer *renderer, Appearance *appearance)
{
    Widget::OnPrePaint(renderer, appearance);
}

// 0x38f2ac: the layers' dynamic layouts are applied again at their next paint
void LayeredWidget::OnResize()
{
    Widget::OnResize();
    for (int i = 0; i < m_StateLayers.m_nCount; i++) {
        StateLayers *layers = m_StateLayers[i];
        if (layers != nullptr) {
            for (int j = 0; j < layers->m_Layers.m_nCount; j++) {
                Layer *layer = layers->m_Layers[j];
                if (layer != nullptr) {
                    layer->SetDynamicLayoutUpdate();
                }
            }
        }
    }
}

// 0x2b6620
unsigned int LayeredWidget::NotifySwitchToState(unsigned int state)
{
    return state;
}

// 0x3b7414: the states are copied (as they are, the names included). The redirections are added after the ones the
// widget already has, but read from the start, so a widget given states a second time takes its redirections from
// the earlier ones. Each state that is its own (and the default state) gets new layers; the caption becomes the
// description and the properties are added again.
void LayeredWidget::InitStateLayers(const _tStateRedir *states, unsigned int count, unsigned int defaultState)
{
    if (m_pStateRedirs != nullptr) {
        free(m_pStateRedirs);
    }
    size_t size = (size_t)count * sizeof(_tStateRedir);
    m_pStateRedirs = (_tStateRedir *)malloc(size);
    memcpy((void *)m_pStateRedirs, (const void *)states, size);
    int oldCount = m_StateLayers.m_nCount;
    m_uDefaultState = defaultState;
    m_uCurrentState = defaultState;
    m_nStateTicks = 0;
    for (int i = 0; i < oldCount; i++) {
        StateLayers *layers = m_StateLayers[i];
        if (layers != nullptr) {
            delete layers;
        }
    }
    m_StateLayers.Resize(count);
    if (count != 0) {
        memset((void *)m_StateLayers.m_Items.data(), 0, (size_t)count * sizeof(StateLayers *));
    }
    for (unsigned int i = 0; i != count; i++) {
        m_StateRedirects.Add(states[i].m_uRedirect);
    }
    String name(states[defaultState].m_sName);
    m_StateLayers[(int)defaultState] = new StateLayers(name.c_str(), this);
    for (unsigned int i = 0; i != count; i++) {
        if (i == m_StateRedirects[(int)i]) {
            name = states[i].m_sName;
            if (i != defaultState) {
                m_StateLayers[(int)i] = new StateLayers(name.c_str(), this);
            }
            StateLayers *layers = m_StateLayers[(int)i];
            layers->m_nReferences = layers->m_nReferences + 1;
            m_StateLayers[(int)i]->m_nExpireTime = (long long)(unsigned long long)states[i].m_uExpireTime;
        }
    }
    for (unsigned int i = 0; i != count; i++) {
        if (i != m_StateRedirects[(int)i]) {
            StateLayers *layers = GetStateLayersAt(i);
            layers->m_nReferences = layers->m_nReferences + 1;
        }
    }
    String description = GetDescription();
    StringUTF8 caption(description);
    SetCaption(caption);
    DoAddProperties();
}

// 0x3b7764: states "State 1" to "State n", each moving on to itself and all of them using the default state's layers
void LayeredWidget::InitStateLayers(unsigned int count, unsigned int defaultState)
{
    _tStateRedir *states = new _tStateRedir[count];
    for (int i = 0; i < (int)count; i++) {
        states[i].m_uNextState = (unsigned int)i;
        states[i].m_uRedirect = defaultState;
        String name;
        name.Printf("State %d", i + 1);
        states[i].m_sName = name;
        states[i].m_uExpireTime = 0;
    }
    InitStateLayers(states, count, defaultState);
    delete[] states;
}

// 0x3b790c: one state, its own
void LayeredWidget::InitDefaultStateLayers()
{
    _tStateRedir state;
    state.m_uNextState = 0;
    state.m_uRedirect = 0;
    state.m_uExpireTime = 0;
    InitStateLayers(&state, 1, 0);
}

// 0x2dc5a0: whether the redirections lead from one state to the other
int LayeredWidget::LinkBetween(unsigned int from, unsigned int to)
{
    bool moved;
    do {
        if (from == to) {
            return 1;
        }
        unsigned int next = m_StateRedirects[(int)from];
        moved = next != from;
        from = next;
    } while (moved);
    return 0;
}

// 0x2dc5d0: the state's layers when it has its own
LayeredWidget::StateLayers *LayeredWidget::GetStateLayersDirectAt(unsigned int state)
{
    StateLayers *layers = nullptr;
    if (state == m_StateRedirects[(int)state]) {
        layers = m_StateLayers[(int)state];
    }
    return layers;
}

// 0x2dc5f8: the layers the state's redirections lead to
LayeredWidget::StateLayers *LayeredWidget::GetStateLayersAt(unsigned int state)
{
    StateLayers *layers = nullptr;
    if (m_StateRedirects.m_nCount != 0) {
        int index;
        bool moved;
        do {
            index = (int)state;
            unsigned int next = m_StateRedirects[index];
            moved = next != state;
            state = next;
        } while (moved);
        layers = m_StateLayers[index];
    }
    return layers;
}

// 0x2dc630
LayeredWidget::StateLayers *LayeredWidget::getAt(unsigned int state)
{
    StateLayers *layers = nullptr;
    if (m_StateRedirects.m_nCount != 0) {
        int index;
        bool moved;
        do {
            index = (int)state;
            unsigned int next = m_StateRedirects[index];
            moved = next != state;
            state = next;
        } while (moved);
        layers = m_StateLayers[index];
    }
    return layers;
}

// 0x33ac84: a redirected state gets layers of its own (the ones it used lose its references)
LayeredWidget::StateLayers *LayeredWidget::CreateStateLayersAt(unsigned int state)
{
    int index = (int)state;
    if (m_StateRedirects[index] != state) {
        StateLayers *old = getAt(state);
        for (unsigned int i = 0; (int)i < m_StateLayers.m_nCount; i++) {
            if (LinkBetween(i, state) != 0) {
                int references = old->m_nReferences;
                old->m_nReferences = references - 1;
                if (references - 1 == 0) {
                    delete old;
                    m_StateLayers[index] = nullptr;
                }
            }
        }
        String name;
        name.Printf("State %u", state + 1);
        m_StateLayers[index] = new StateLayers(name.c_str(), this);
        m_StateRedirects[index] = state;
        for (unsigned int i = 0; (int)i < m_StateLayers.m_nCount; i++) {
            if (LinkBetween(i, state) != 0) {
                m_StateLayers[index]->m_nReferences = m_StateLayers[index]->m_nReferences + 1;
            }
        }
    }
    return m_StateLayers[index];
}

// 0x33ab7c: a state (not the default one) goes back to the redirection it was given; its layers are deleted once
// no state uses them
void LayeredWidget::DeleteStateLayersAt(unsigned int state)
{
    if (state == m_uDefaultState) {
        return;
    }
    StateLayers *layers = getAt(state);
    for (unsigned int i = 0; (int)i < m_StateLayers.m_nCount; i++) {
        if (LinkBetween(i, state) != 0) {
            int references = layers->m_nReferences;
            layers->m_nReferences = references - 1;
            if (references - 1 == 0) {
                delete layers;
                m_StateLayers[(int)state] = nullptr;
            }
        }
    }
    m_StateRedirects[(int)state] = m_pStateRedirs[state].m_uRedirect;
    StateLayers *used = getAt(state);
    if (used != nullptr) {
        for (unsigned int i = 0; (int)i < m_StateLayers.m_nCount; i++) {
            if (LinkBetween(i, state) != 0) {
                used->m_nReferences = used->m_nReferences + 1;
            }
        }
    }
}

// 0x3906b0: the state's layers (deleted first when it has its own) become copies of another state's, of this widget
// or another
LayeredWidget::StateLayers *LayeredWidget::CopyStateLayers(unsigned int from, unsigned int to, LayeredWidget *source)
{
    if (source == nullptr) {
        source = this;
    }
    if (m_StateLayers[(int)to] != nullptr) {
        StateLayers *layers;
        for (int i = 0; layers = m_StateLayers[(int)to], i < layers->m_Layers.m_nCount; i++) {
            Layer *layer = layers->m_Layers[i];
            if (layer != nullptr) {
                delete layer;
            }
        }
        layers->m_Layers.m_nCount = 0;
    }
    StateLayers *sourceLayers = source->GetStateLayersAt(from);
    StateLayers *layers = CreateStateLayersAt(to);
    for (int i = 0; i < sourceLayers->m_Layers.m_nCount; i++) {
        Layer *layer = sourceLayers->m_Layers[i];
        Layer *copy = (Layer *)layer->Clone();
        copy->SetOwner(layer->GetOwner());
        layers->m_Layers.Add(copy);
    }
    return layers;
}

// 0x2dc634
void LayeredWidget::SetStateExpireTime(unsigned int state, long long time)
{
    if (m_pStateRedirs != nullptr && state < (unsigned int)m_StateLayers.m_nCount) {
        m_pStateRedirs[state].m_uExpireTime = (unsigned int)time;
    }
}

// 0x2dc658
void LayeredWidget::SwitchToState(unsigned int state)
{
    NotifySwitchToState(state);
    m_uCurrentState = state;
    m_nStateTicks = 0;
}

// 0x2dc778
const char *LayeredWidget::GetStateStr(unsigned int state)
{
    if (state < (unsigned int)m_StateLayers.m_nCount) {
        return GetStateLayersAt(state)->GetStateStr();
    }
    return "Unknown_UI_State";
}

// 0x2dc760
void LayeredWidget::AllowAutosizeToLayers(bool allow)
{
    m_bAllowAutosizeToLayers = allow;
}

// 0x2dc768
void LayeredWidget::SetToDoAutosizeToLayers()
{
    m_bToDoAutosizeToLayers = true;
}

// 0x38d578: the size reaching the layers' right and bottom edges
void LayeredWidget::AutosizeToLayers()
{
    nwRectT<int> bound;
    bound.bottom = 0;
    bound.right = 0;
    bound.top = 0;
    bound.left = 0;
    ComputeLayersBound(bound);
    Widget::SetSize(bound.right - bound.left, bound.bottom - bound.top);
    OnResize();
}

// 0x318950: from 0, 0 to the furthest right and bottom edges of all the states' layers (every state must have layers
// of its own); a widget with no states gets its own size
void LayeredWidget::ComputeLayersBound(nwRectT<int> &bound)
{
    bound.left = 0;
    bound.top = 0;
    bool any = false;
    bound.right = 0;
    bound.bottom = 0;
    for (int i = 0; i < m_StateLayers.m_nCount; i++) {
        StateLayers *layers = m_StateLayers[i];
        for (int j = 0; j < layers->m_Layers.m_nCount; j++) {
            if (bound.right < layers->m_Layers[j]->GetLayout().right) {
                bound.right = layers->m_Layers[j]->GetLayout().right;
            }
            if (bound.bottom < layers->m_Layers[j]->GetLayout().bottom) {
                bound.bottom = layers->m_Layers[j]->GetLayout().bottom;
            }
        }
        any = true;
    }
    if (!any) {
        int right = m_Layout.right;
        int left = m_Layout.left;
        int top = m_Layout.top;
        int bottom = m_Layout.bottom;
        bound.left = 0;
        bound.top = 0;
        bound.right = right - left;
        bound.bottom = bottom - top;
    }
}

// 0x3907c8: to the state's own layers (it gets its own first when redirected)
void LayeredWidget::AddLayer(Layer *layer, unsigned int state)
{
    StateLayers *layers = CreateStateLayersAt(state);
    layers->m_Layers.Add(layer);
    layer->SetOwner(this);
}

// 0x33aef8: taken out of the state's layers, not deleted
void LayeredWidget::DeleteLayer(nwObject *layer, unsigned int state)
{
    StateLayers *layers = GetStateLayersAt(state);
    for (int i = 0; i < layers->m_Layers.m_nCount; i++) {
        if ((nwObject *)layers->m_Layers[i] == layer) {
            layers->m_Layers.RemoveAt(i, 1);
            return;
        }
    }
}

// 0x33af90: every layer is taken out of every state, and deleted unless kept
void LayeredWidget::DeleteAllLayers(bool keep)
{
    int count = m_StateLayers.m_nCount;
    for (int i = 0; i < count; i++) {
        StateLayers *layers = m_StateLayers[i];
        if (layers == nullptr) {
            continue;
        }
        int index = 0;
        while (index < layers->m_Layers.m_nCount) {
            Layer *layer = layers->m_Layers[index];
            for (int j = i + 1; j != count; j++) {
                StateLayers *other = m_StateLayers[j];
                if (other != nullptr) {
                    other->m_Layers.Remove(layer);
                }
            }
            if (layers->m_Layers.Find(layer) < 0) {
                index = index + 1;
                continue;
            }
            layers->m_Layers.Remove(layer);
            if (!keep && layer != nullptr) {
                delete layer;
            }
        }
    }
}

// 0x33b0c0
void LayeredWidget::RemoveAllLayers()
{
    DeleteAllLayers(true);
}

// 0x2dc854
void LayeredWidget::MoveLayerDown(nwObject *)
{
}

// 0x2dc858
void LayeredWidget::MoveLayerUp(nwObject *)
{
}

// 0x2dc7b0: by position in the state's own layers (a negative index is not refused)
Layer *LayeredWidget::GetLayer(const int &index, unsigned int state)
{
    int i = index;
    StateLayers *layers = GetStateLayersDirectAt(state);
    Layer *layer = nullptr;
    if ((long long)i < (long long)(unsigned long long)(unsigned int)layers->m_Layers.m_nCount) {
        int j = index;
        layer = GetStateLayersDirectAt(state)->m_Layers[j];
    }
    return layer;
}

// 0x31891c
Layer *LayeredWidget::GetLayer(nwPointT<int> &point, unsigned int state)
{
    StateLayers *layers = GetStateLayersDirectAt(state);
    if (layers != nullptr) {
        return layers->GetLayerByPoint(point);
    }
    return nullptr;
}

// 0x32e85c
Layer *LayeredWidget::GetLayer(const char *name, unsigned int state)
{
    StateLayers *layers = GetStateLayersDirectAt(state);
    if (layers != nullptr) {
        return layers->GetLayerByName(name);
    }
    return nullptr;
}

// 0x2dc838
int LayeredWidget::GetLayersCount(unsigned int state)
{
    return GetStateLayersDirectAt(state)->m_Layers.m_nCount;
}

// 0x2f5da8: the first text layer that writes the caption
TextLayer *LayeredWidget::GetDefaultTextLayer(unsigned int state)
{
    StateLayers *layers = GetStateLayersDirectAt(state);
    if (layers != nullptr) {
        for (int i = 0; i < layers->m_Layers.m_nCount; i++) {
            Layer *layer = layers->m_Layers[i];
            if (layer->IsKindOf(TextLayer::CD) && (bool)((TextLayer *)layer)->m_bIsDefaultTextLayer) {
                return (TextLayer *)layer;
            }
        }
    }
    return nullptr;
}

// 0x393028: text layers are painted in the widget's text colour, the others in its background colour
void LayeredWidget::PaintLayer(StateLayers *layers, Layer *layer, Renderer *renderer, Appearance *)
{
    nwObject *owner = layer->GetOwner();
    if ((nwObject *)layers->m_pOwner != owner) {
        layer->SetOwner(layers->m_pOwner);
    }
    Color *color;
    if (layer->IsKindOf(TextLayer::CD)) {
        color = GetTxtColor();
    } else {
        color = GetBkgColor();
    }
    renderer->SetColor(*color);
    layer->Paint(renderer);
}

// 0x395e78
ImageLayer *LayeredWidget::AddImageLayer(const char *name, unsigned int state)
{
    ImageLayer *layer = new ImageLayer();
    layer->SetName(name);
    AddLayer(layer, state);
    return layer;
}

// 0x398204
ImageLayer *LayeredWidget::AddImageLayer(const String &name, unsigned int state)
{
    return AddImageLayer(name.c_str(), state);
}

// 0x398234: one layer for each name in the list (split at ';')
void LayeredWidget::CreateImageLayers(const char *names, unsigned int state)
{
    String text(names);
    Array<String> pieces;
    NamcoWorksApi::Split(text, ";", pieces);
    for (int i = 0; i < pieces.m_nCount; i++) {
        AddImageLayer(pieces[i], state);
    }
}

// 0x398da0
MomongaLayer *LayeredWidget::AddMomongaLayer(const char *name, unsigned int state)
{
    MomongaLayer *layer = new MomongaLayer();
    layer->SetName(name);
    AddLayer(layer, state);
    return layer;
}

// 0x398e14
MomongaLayer *LayeredWidget::AddMomongaLayer(const String &name, unsigned int state)
{
    return AddMomongaLayer(name.c_str(), state);
}

// 0x398e44
void LayeredWidget::CreateMomongaLayers(const char *names, unsigned int state)
{
    String text(names);
    Array<String> pieces;
    NamcoWorksApi::Split(text, ";", pieces);
    for (int i = 0; i < pieces.m_nCount; i++) {
        AddMomongaLayer(pieces[i], state);
    }
}

// 0x3995b0
NineGridLayer *LayeredWidget::AddNineGridLayer(const char *name, unsigned int state)
{
    NineGridLayer *layer = new NineGridLayer();
    layer->SetName(name);
    AddLayer(layer, state);
    return layer;
}

// 0x399b40
NineGridLayer *LayeredWidget::AddNineGridLayer(const String &name, unsigned int state)
{
    return AddNineGridLayer(name.c_str(), state);
}

// 0x399b70
void LayeredWidget::CreateNineGridLayers(const char *names, unsigned int state)
{
    String text(names);
    Array<String> pieces;
    NamcoWorksApi::Split(text, ";", pieces);
    for (int i = 0; i < pieces.m_nCount; i++) {
        AddNineGridLayer(pieces[i], state);
    }
}

// 0x39ac50: the text is also the layer's name
TextLayer *LayeredWidget::AddTextLayer(const char *text, unsigned int state)
{
    TextLayer *layer = new TextLayer(nullptr);
    layer->m_sCaption = text;
    layer->SetName(text);
    AddLayer(layer, state);
    return layer;
}

// 0x39acd4
TextLayer *LayeredWidget::AddTextLayer(const String &text, unsigned int state)
{
    return AddTextLayer(text.c_str(), state);
}

// 0x39ad04
void LayeredWidget::CreateTextLayers(const char *texts, unsigned int state)
{
    String text(texts);
    Array<String> pieces;
    NamcoWorksApi::Split(text, ";", pieces);
    for (int i = 0; i < pieces.m_nCount; i++) {
        AddTextLayer(pieces[i], state);
    }
}

} }
