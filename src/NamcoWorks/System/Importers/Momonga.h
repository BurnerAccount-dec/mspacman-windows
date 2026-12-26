// NamcoWorks::System::Importers::Momonga: sprites made in the Momonga editor (.mmg, type 3). A sprite is a list of
// modules (rectangles of its image), frames (modules placed together, or other frames as "hyperframes") and
// animations (frames with a position and a time each). The .mmg file is XML, read with TinyXML 2.5.3.
#pragma once
#include "NamcoWorks/System/Importers/DataImporter.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorksApi/Types/String.h"

class TiXmlElement;

namespace NamcoWorks { namespace System { namespace Importers {

class ImageData;

// 0x3130b8: an attribute's value as a number; one the element does not have leaves the value unset
int GetAttributeInt(TiXmlElement *element, char *name);
// 0x313044: a copy (new[]) of an attribute's text; the element must have it
char *GetAttributeString(TiXmlElement *element, char *name);

namespace Momonga {

// Frame module and animation frame flags
enum {
    MOMONGA_FLIP_X = 1,
    MOMONGA_FLIP_Y = 2,
    MOMONGA_HYPERFRAME = 4  // the "module" is another frame
};

// 0x250 bytes
class MomongaSprite : public Resources::ResourceData
{
public:
    short m_nModules;                       // 0x150
    short *m_pModuleX;                      // 0x158: in the image
    short *m_pModuleY;                      // 0x160
    short *m_pModuleWidth;                  // 0x168
    short *m_pModuleHeight;                 // 0x170
    char **m_ppModuleNames;                 // 0x178
    short m_nFrames;                        // 0x180
    short *m_pFrameWidth;                   // 0x188
    short *m_pFrameHeight;                  // 0x190
    short *m_pFramePosX;                    // 0x198: how far its left edge is from its origin, negated
    short *m_pFramePosY;                    // 0x1a0
    char **m_ppFrameNames;                  // 0x1a8
    unsigned char *m_pFrameModuleCount;     // 0x1b0
    short **m_ppFrameModules;               // 0x1b8: module (or frame) indices
    short **m_ppFrameModuleX;               // 0x1c0: from the frame's left edge
    short **m_ppFrameModuleY;               // 0x1c8
    unsigned char **m_ppFrameModuleFlags;   // 0x1d0
    short m_nAnims;                         // 0x1d8
    short *m_pAnimLength;                   // 0x1e0: frames in each
    short **m_ppAnimFrames;                 // 0x1e8: frame indices
    short **m_ppAnimFrameX;                 // 0x1f0
    short **m_ppAnimFrameY;                 // 0x1f8
    short **m_ppAnimFrameTime;              // 0x200: ticks
    unsigned char **m_ppAnimFrameFlags;     // 0x208
    char **m_ppAnimNames;                   // 0x210
    short m_nMappings;                      // 0x218: module mappings after the first (the identity)
    short **m_ppMappings;                   // 0x220
    short m_nCurrentMapping;                // 0x228: set to 0 and never read
    ImageData *m_pImage;                    // 0x230
    unsigned char m_Unused[0x10];           // 0x238: never touched
    float m_fScaleX;                        // 0x248
    float m_fScaleY;                        // 0x24c

    static Reflection::ClassDesc *CD;

    MomongaSprite();
    ~MomongaSprite() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;

    void MomongaInit();
    void cleanUpAnims();
    static void FreeMomonga();
    void LoadMMG(NamcoWorksApi::Streams::Stream *stream, const IO::FileDescriptor &file);
    void LoadAnims(NamcoWorksApi::Streams::Stream *stream, const IO::FileDescriptor &file);
    void MakeDefaultModuleFrameAnim(const IO::FileDescriptor &file);
    char **GetModulesNames(const char *path);
    char **GetFramesNames(const char *path);
    char **GetAnimNames(const char *path);
    void ComputeFrameWH(int frame, int x, int y, int &minX, int &minY, int &maxX, int &maxY);
    void ComputeFramesSizes();
    void SetImage(ImageData *image);
    void SetScale(float scaleX, float scaleY);

    int GetNumOfFrames();
    int GetModuleByName(const char *name);
    int GetModuleByNameSubString(const char *name);
    int GetFrameByName(const char *name);
    int GetAnimationByName(const char *name);
    int GetModuleWidth(int module);
    int GetModuleHeight(int module);
    int GetFramePosX(int frame);
    int GetFramePosY(int frame);
    int GetCenterX(int frame);
    int GetCenterY(int frame);
    int GetFrameWidth(int frame);
    int GetFrameHeight(int frame);
    int GetFrameWidth(const NamcoWorksApi::Types::String &name);
    int GetFrameHeight(const NamcoWorksApi::Types::String &name);
    int GetModuleOffsetY(int module, int y, int flags);
    int GetFrameModuleOffsetX(int module, int frame, int index, int x, int flags);
    int GetFrameModuleOffsetX(int frame, int index, int x, int flags);
    int GetFrameModuleOffsetY(int module, int frame, int index, int y, int flags);
    int GetAnimLength(int anim);
    int GetAnimTicks(int anim);
    int GetAnimFrameFromTick(int anim, int tick);
    int GetAnimExtentX(int anim);
    int GetMaxAnimExtentX(int anim);
    int GetAnimExtentY(int anim);
    int GetAnimFrameIndex(int anim, int frame);
    int GetAnimFrameWidth(int anim, int frame);
    int GetAnimFrameHeight(int anim, int frame);
    int GetAnimFrameOffsetX(int anim, int frame);
    int GetAnimFrameOffsetY(int anim, int frame);

    void PaintModuleRegion(int module, int x, int y, int width, int height, int u, int v, int regionWidth,
                           int regionHeight, int flags);
    void PaintModule(int module, int x, int y, int flags);
    void PaintFrameScaled(int frame, int x, int y, int width, int height, int u, int v, int frameWidth,
                          int frameHeight, int flags, bool atOrigin);
    void PaintFrame(int frame, int x, int y, int u, int v, int frameWidth, int frameHeight, int flags, bool atOrigin);
    void PaintFrame(int frame, int x, int y, int width, int height, int u, int v, int frameWidth, int frameHeight,
                    int flags);
    void PaintFrame(int frame, int x, int y, int flags);
    void PaintFrame(const NamcoWorksApi::Types::String &name, int x, int y, int flags);
    void PaintFrame(const NamcoWorksApi::Types::String &name, int x, int y, int u, int v, int frameWidth,
                    int frameHeight, int flags, bool atOrigin);
    void PaintFrame(const NamcoWorksApi::Types::String &name, int x, int y, int width, int height, int u, int v,
                    int frameWidth, int frameHeight, int flags);
    void PaintAnimFrame(int anim, int frame, int x, int y, int flags);
};

// Type 3 (.mmg)
class MomongaImporter : public DataImporter
{
public:
    static Reflection::ClassDesc *CD;

    ~MomongaImporter() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    bool CanHandleType(const int &type) override;
    bool Import(NamcoWorksApi::Streams::Stream *stream, Resources::ResourceData **data, const IO::FileDescriptor &file) override;
};

} } } }
