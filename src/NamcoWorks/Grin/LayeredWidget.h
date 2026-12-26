// NamcoWorks::Grin::LayeredWidget (libfmk.so, arm64): a widget drawn from layers, with a set of layers for each of its
// states (a button's normal and pressed looks, say). A state can share another's layers by redirecting to it, and
// can move on to another state after a time.
#pragma once
#include "NamcoWorks/Grin/Widget.h"
#include "NamcoWorksApi/Types/Array.h"

namespace NamcoWorks { namespace Grin {

namespace Layers {
class Layer;
class ImageLayer;
class MomongaLayer;
class NineGridLayer;
class TextLayer;
}

class LayeredWidget : public Widget
{
public:
    // a state as InitStateLayers takes it (0x40 bytes)
    struct _tStateRedir
    {
        unsigned int m_uNextState;          // 0x00: the state it moves on to (itself for none)
        unsigned int m_uRedirect;           // 0x04: the state whose layers it uses (itself for its own)
        unsigned int m_uExpireTime;         // 0x08: when it moves on, in ticks in the state
        NamcoWorksApi::Types::String m_sName;   // 0x10
    };

    // the layers of a state (0x78 bytes), shared by the states that redirect to it
    class StateLayers
    {
    public:
        NamcoWorksApi::Types::String m_sState;                  // 0x00
        NamcoWorksApi::Types::Array<Layers::Layer *> m_Layers;  // 0x30
        int m_nReferences;                                      // 0x60: states that use these layers
        long long m_nExpireTime;                                // 0x68
        LayeredWidget *m_pOwner;                                // 0x70

        StateLayers(const char *name, LayeredWidget *owner);
        ~StateLayers();
        const char *GetStateStr();
        Layers::Layer *GetLayerByPoint(NamcoWorksApi::Types::nwPointT<int> &point);
        Layers::Layer *GetLayerByName(const char *name);
    };

    NamcoWorksApi::Types::Array<unsigned int> m_StateRedirects; // 0x540: the state whose layers each state uses
    unsigned int m_uCurrentState;                           // 0x570
    long long m_nStateTicks;                                // 0x578: time in the current state
    bool m_bToDoAutosizeToLayers;                           // 0x580: fit the widget to its layers at the next update
    bool m_bAllowAutosizeToLayers;                          // 0x581
    NamcoWorksApi::Types::Array<StateLayers *> m_StateLayers;   // 0x588: by state; none for a redirected state
    _tStateRedir *m_pStateRedirs;                           // 0x5b8: a copy of the states given (malloc)
    unsigned int m_uDefaultState;                           // 0x5c0

    static System::Reflection::ClassDesc *CD;

    LayeredWidget(const char *name);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~LayeredWidget() override;
    NamcoWorksApi::Types::String GetDescription() override;
    void DoAddProperties() override;
    int OnUpdate(long long ticks) override;
    void OnPaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnPrePaint(System::Rendering::Renderer *renderer, Appearance *appearance) override;
    void OnResize() override;
    virtual unsigned int NotifySwitchToState(unsigned int state);                       // 0x248

    void InitStateLayers(const _tStateRedir *states, unsigned int count, unsigned int defaultState);
    void InitStateLayers(unsigned int count, unsigned int defaultState);
    void InitDefaultStateLayers();
    int LinkBetween(unsigned int from, unsigned int to);
    StateLayers *GetStateLayersDirectAt(unsigned int state);
    StateLayers *GetStateLayersAt(unsigned int state);
    StateLayers *getAt(unsigned int state);
    StateLayers *CreateStateLayersAt(unsigned int state);
    void DeleteStateLayersAt(unsigned int state);
    StateLayers *CopyStateLayers(unsigned int from, unsigned int to, LayeredWidget *source);
    void SetStateExpireTime(unsigned int state, long long time);
    void SwitchToState(unsigned int state);
    const char *GetStateStr(unsigned int state);
    void AllowAutosizeToLayers(bool allow);
    void SetToDoAutosizeToLayers();
    void AutosizeToLayers();
    void ComputeLayersBound(NamcoWorksApi::Types::nwRectT<int> &bound);
    void AddLayer(Layers::Layer *layer, unsigned int state);
    void DeleteLayer(System::Reflection::nwObject *layer, unsigned int state);
    void DeleteAllLayers(bool keep);
    void RemoveAllLayers();
    void MoveLayerDown(System::Reflection::nwObject *layer);
    void MoveLayerUp(System::Reflection::nwObject *layer);
    Layers::Layer *GetLayer(const int &index, unsigned int state);
    Layers::Layer *GetLayer(NamcoWorksApi::Types::nwPointT<int> &point, unsigned int state);
    Layers::Layer *GetLayer(const char *name, unsigned int state);
    int GetLayersCount(unsigned int state);
    Layers::TextLayer *GetDefaultTextLayer(unsigned int state);
    void PaintLayer(StateLayers *layers, Layers::Layer *layer, System::Rendering::Renderer *renderer, Appearance *appearance);
    Layers::ImageLayer *AddImageLayer(const char *name, unsigned int state);
    Layers::ImageLayer *AddImageLayer(const NamcoWorksApi::Types::String &name, unsigned int state);
    void CreateImageLayers(const char *names, unsigned int state);
    Layers::MomongaLayer *AddMomongaLayer(const char *name, unsigned int state);
    Layers::MomongaLayer *AddMomongaLayer(const NamcoWorksApi::Types::String &name, unsigned int state);
    void CreateMomongaLayers(const char *names, unsigned int state);
    Layers::NineGridLayer *AddNineGridLayer(const char *name, unsigned int state);
    Layers::NineGridLayer *AddNineGridLayer(const NamcoWorksApi::Types::String &name, unsigned int state);
    void CreateNineGridLayers(const char *names, unsigned int state);
    Layers::TextLayer *AddTextLayer(const char *text, unsigned int state);
    Layers::TextLayer *AddTextLayer(const NamcoWorksApi::Types::String &text, unsigned int state);
    void CreateTextLayers(const char *texts, unsigned int state);
};

} }
