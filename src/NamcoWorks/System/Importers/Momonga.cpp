#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include <climits>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "tinyxml.h"

namespace NamcoWorks { namespace System { namespace Importers {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Streams::Stream;
using NamcoWorksApi::Streams::MemStream;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;
using Resources::ResourceData;
using Resources::ResourceItem;
using Resources::ResourceManager;
using Rendering::Renderer;

// 0x3130b8
int GetAttributeInt(TiXmlElement *element, char *name)
{
    int value = 0;
    element->Attribute(name, &value);
    return value;
}

// 0x313044
char *GetAttributeString(TiXmlElement *element, char *name)
{
    const char *text = element->Attribute(name);
    char *copy = new char[strlen(text) + 1];
    strcpy(copy, text);
    return copy;
}

namespace Momonga {

ClassDesc *MomongaSprite::CD;
ClassDesc *MomongaImporter::CD;

// The arm64 float-to-int conversions the game uses: saturating, NaN gives 0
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

static int ToIntCeil(float value)
{
    return ToInt(std::ceil(value));
}

// The sprite MakeDefaultModuleFrameAnim builds for an image: one module, frame and animation the image's size
static const char DEFAULT_MMG[] =
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
    "\t\t\t\t\t<sprite format=\"2\">\n"
    "\t\t\t\t\t<image file=\"\">\n"
    "\t\t\t\t\t\t<modules>\n"
    "\t\t\t\t\t\t\t<module index=\"0\" x=\"0\" y=\"0\" width=\"%d\" height=\"%d\" description=\"default_module\" />\n"
    "\t\t\t\t\t\t</modules>\n"
    "\t\t\t\t\t\t<frames>\n"
    "\t\t\t\t\t\t\t<frame index=\"0\" description=\"default_frame\">\n"
    "\t\t\t\t\t\t\t\t<module index=0 x=0 y=0 flipX=\"False\" flipY=\"False\" rotate=\"False\" hyperframe=\"False\" />\n"
    "\t\t\t\t\t\t\t</frame>\n"
    "\t\t\t\t\t\t</frames>\n"
    "\t\t\t\t\t\t<animations>\n"
    "\t\t\t\t\t\t\t<animation index=\"0\" description=\"default_anim\">\n"
    "\t\t\t\t\t\t\t\t<frame index=\"0\" x=\"0\" y=\"0\" time=\"1\" flipX=\"False\" flipY=\"False\" />\n"
    "\t\t\t\t\t\t\t</animation>\n"
    "\t\t\t\t\t\t</animations>\n"
    "\t\t\t\t\t\t<mappings/>\n"
    "\t\t\t\t\t</image>\n"
    "\t\t\t\t\t</sprite>\n";

// 0x385d4c
MomongaSprite::MomongaSprite()
{
    memset(m_Unused, 0, sizeof(m_Unused));
    m_nModules = 0;
    m_nFrames = 0;
    m_nAnims = 0;
    m_nMappings = 0;
    MomongaInit();
}

// 0x35f430
MomongaSprite::~MomongaSprite()
{
    cleanUpAnims();
}

// 0x385d9c
void *MomongaSprite::InstantiateClass()
{
    return new MomongaSprite();
}

// 0x2b3088
ClassDesc *MomongaSprite::GetCD()
{
    return CD;
}

// 0x360e14
bool MomongaSprite::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3580e8
bool MomongaSprite::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2fa144: the counts are left as they are
void MomongaSprite::MomongaInit()
{
    m_nCurrentMapping = 0;
    m_pModuleX = nullptr;
    m_fScaleX = 1.0f;
    m_pModuleY = nullptr;
    m_fScaleY = 1.0f;
    m_pModuleWidth = nullptr;
    m_pModuleHeight = nullptr;
    m_ppModuleNames = nullptr;
    m_pFrameWidth = nullptr;
    m_pFrameHeight = nullptr;
    m_pFramePosX = nullptr;
    m_pFramePosY = nullptr;
    m_ppFrameNames = nullptr;
    m_ppFrameModules = nullptr;
    m_ppFrameModuleX = nullptr;
    m_ppFrameModuleY = nullptr;
    m_ppFrameModuleFlags = nullptr;
    m_pAnimLength = nullptr;
    m_ppAnimFrames = nullptr;
    m_ppAnimFrameX = nullptr;
    m_ppAnimFrameY = nullptr;
    m_ppAnimFrameTime = nullptr;
    m_ppAnimFrameFlags = nullptr;
    m_ppAnimNames = nullptr;
    m_pFrameModuleCount = nullptr;
    m_ppMappings = nullptr;
    m_pImage = nullptr;
}

template<class T> static void FreeArray(T *&array)
{
    if (array != nullptr) {
        delete[] array;
        array = nullptr;
    }
}

template<class T> static void FreeArrays(T **&arrays, int count)
{
    if (arrays != nullptr) {
        for (int i = 0; i < count; i++)
            FreeArray(arrays[i]);
        delete[] arrays;
        arrays = nullptr;
    }
}

// 0x2fa1b8: frees every array, the counts staying as they were
void MomongaSprite::cleanUpAnims()
{
    FreeArray(m_pModuleX);
    FreeArray(m_pModuleY);
    FreeArray(m_pModuleWidth);
    FreeArray(m_pModuleHeight);
    FreeArrays(m_ppModuleNames, m_nModules);
    FreeArray(m_pFrameWidth);
    FreeArray(m_pFrameHeight);
    FreeArray(m_pFramePosX);
    FreeArray(m_pFramePosY);
    FreeArrays(m_ppFrameNames, m_nFrames);
    FreeArrays(m_ppFrameModules, m_nFrames);
    FreeArrays(m_ppFrameModuleX, m_nFrames);
    FreeArrays(m_ppFrameModuleY, m_nFrames);
    FreeArrays(m_ppFrameModuleFlags, m_nFrames);
    FreeArray(m_pAnimLength);
    FreeArrays(m_ppAnimFrames, m_nAnims);
    FreeArrays(m_ppAnimFrameX, m_nAnims);
    FreeArrays(m_ppAnimFrameY, m_nAnims);
    FreeArrays(m_ppAnimFrameTime, m_nAnims);
    FreeArrays(m_ppAnimFrameFlags, m_nAnims);
    FreeArray(m_pFrameModuleCount);
    FreeArrays(m_ppAnimNames, m_nAnims);
    FreeArrays(m_ppMappings, m_nMappings + 1);
}

// 0x2fdc54
void MomongaSprite::FreeMomonga()
{
}

// 0x2cd7d8: the binary format keeps no names
char **MomongaSprite::GetModulesNames(const char *)
{
    return nullptr;
}

// 0x2cd7e0
char **MomongaSprite::GetFramesNames(const char *)
{
    return nullptr;
}

// 0x2cd7e8
char **MomongaSprite::GetAnimNames(const char *)
{
    return nullptr;
}

// 0x36f524: the XML sprite. The image is loaded through the resource manager from the sprite's folder; the module,
// frame and animation counts are one more than the "index" of the last of each, their entries filled in the order
// the elements come. A frame's modules are moved so the leftmost and topmost start at 0, its position keeping how
// far they were moved.
void MomongaSprite::LoadMMG(Stream *stream, const IO::FileDescriptor &file)
{
    cleanUpAnims();
    TiXmlDocument document;
    int size = stream->Size();
    char *buffer = new char[size + 1];
    buffer[stream->ReadBuffer(buffer, stream->Size())] = 0;
    document.Parse(buffer, nullptr, TIXML_ENCODING_UNKNOWN);
    delete[] buffer;

    TiXmlElement *image = document.FirstChildElement()->FirstChildElement();
    String imageFile(image->Attribute("file"));
    int value = 0;      // shared by every "index" and animation frame attribute below
    int animCount = 0;
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (resources != nullptr) {
        if (imageFile.Length() > 0) {
            value = IO::FILE_TYPE_IMAGE;
            IO::FileDescriptor imageDescriptor(file.m_sLocation + imageFile, (IO::FileType_t)value);
            ResourceItem *item = resources->GetResource(imageDescriptor);
            if (item != nullptr)
                SetImage((ImageData *)item->m_pData);
        }
        m_nModules = 0;
        m_nFrames = 0;
        m_nAnims = 0;
        for (TiXmlElement *element = image->FirstChildElement(); element != nullptr;
             element = element->NextSiblingElement()) {
            if (strcmp(element->Value(), "modules") == 0) {
                element->LastChild()->ToElement()->Attribute("index", &value);
                m_nModules = (short)(value + 1);
                TiXmlElement *module = element->FirstChildElement();
                m_pModuleX = new short[m_nModules];
                m_pModuleY = new short[m_nModules];
                m_pModuleWidth = new short[m_nModules];
                m_pModuleHeight = new short[m_nModules];
                m_ppModuleNames = new char *[m_nModules];
                for (int i = 0; module != nullptr; i++) {
                    m_pModuleX[i] = (short)GetAttributeInt(module, (char *)"x");
                    m_pModuleY[i] = (short)GetAttributeInt(module, (char *)"y");
                    m_pModuleWidth[i] = (short)GetAttributeInt(module, (char *)"width");
                    m_pModuleHeight[i] = (short)GetAttributeInt(module, (char *)"height");
                    m_ppModuleNames[i] = GetAttributeString(module, (char *)"description");
                    module = module->NextSiblingElement();
                }
            }
            if (strcmp(element->Value(), "frames") == 0 && element->LastChild() != nullptr) {
                element->LastChild()->ToElement()->Attribute("index", &value);
                m_nFrames = (short)(value + 1);
                TiXmlElement *frame = element->FirstChildElement();
                m_pFramePosX = new short[m_nFrames];
                m_pFramePosY = new short[m_nFrames];
                m_pFrameWidth = new short[m_nFrames];
                m_pFrameHeight = new short[m_nFrames];
                m_ppFrameNames = new char *[m_nFrames];
                m_pFrameModuleCount = new unsigned char[m_nFrames];
                m_ppFrameModules = new short *[m_nFrames];
                m_ppFrameModuleFlags = new unsigned char *[m_nFrames];
                m_ppFrameModuleX = new short *[m_nFrames];
                m_ppFrameModuleY = new short *[m_nFrames];
                for (int i = 0; frame != nullptr; i++) {
                    int count = 0;
                    for (TiXmlElement *module = frame->FirstChildElement(); module != nullptr;
                         module = module->NextSiblingElement())
                        count++;
                    m_pFrameModuleCount[i] = (unsigned char)count;
                    m_ppFrameModules[i] = new short[count];
                    m_ppFrameModuleFlags[i] = new unsigned char[count];
                    m_ppFrameModuleX[i] = new short[count];
                    m_ppFrameModuleY[i] = new short[count];
                    TiXmlElement *module = frame->FirstChildElement();
                    m_ppFrameNames[i] = GetAttributeString(frame, (char *)"description");
                    int minX = 0, minY = 0;
                    for (int j = 0; module != nullptr; j++) {
                        m_ppFrameModules[i][j] = (short)GetAttributeInt(module, (char *)"index");
                        m_ppFrameModuleX[i][j] = (short)GetAttributeInt(module, (char *)"x");
                        m_ppFrameModuleY[i][j] = (short)GetAttributeInt(module, (char *)"y");
                        if (j == 0) {
                            minX = m_ppFrameModuleX[i][0];
                            minY = m_ppFrameModuleY[i][0];
                        } else {
                            if (m_ppFrameModuleX[i][j] < minX)
                                minX = m_ppFrameModuleX[i][j];
                            if (m_ppFrameModuleY[i][j] < minY)
                                minY = m_ppFrameModuleY[i][j];
                        }
                        m_ppFrameModuleFlags[i][j] = 0;
                        if (strcmp(module->Attribute("flipX"), "True") == 0)
                            m_ppFrameModuleFlags[i][j] |= MOMONGA_FLIP_X;
                        if (strcmp(module->Attribute("flipY"), "True") == 0)
                            m_ppFrameModuleFlags[i][j] |= MOMONGA_FLIP_Y;
                        if (strcmp(module->Attribute("hyperframe"), "True") == 0)
                            m_ppFrameModuleFlags[i][j] |= MOMONGA_HYPERFRAME;
                        module = module->NextSiblingElement();
                    }
                    for (int j = 0; j < count; j++) {
                        m_ppFrameModuleX[i][j] = (short)(m_ppFrameModuleX[i][j] - minX);
                        m_ppFrameModuleY[i][j] = (short)(m_ppFrameModuleY[i][j] - minY);
                    }
                    m_pFramePosX[i] = (short)-minX;
                    m_pFramePosY[i] = (short)-minY;
                    m_pFrameWidth[i] = -1;
                    m_pFrameHeight[i] = -1;
                    frame = frame->NextSiblingElement();
                }
            }
            if (strcmp(element->Value(), "animations") == 0 && element->LastChild() != nullptr) {
                element->LastChild()->ToElement()->Attribute("index", &animCount);
                m_nAnims = (short)(animCount + 1);
                TiXmlElement *anim = element->FirstChildElement();
                m_pAnimLength = new short[m_nAnims];
                m_ppAnimFrames = new short *[m_nAnims];
                m_ppAnimFrameX = new short *[m_nAnims];
                m_ppAnimFrameY = new short *[m_nAnims];
                m_ppAnimFrameTime = new short *[m_nAnims];
                m_ppAnimFrameFlags = new unsigned char *[m_nAnims];
                m_ppAnimNames = new char *[m_nAnims];
                for (int i = 0; anim != nullptr; i++) {
                    int count = 0;
                    for (TiXmlElement *frame = anim->FirstChildElement(); frame != nullptr;
                         frame = frame->NextSiblingElement())
                        count++;
                    m_pAnimLength[i] = (short)count;
                    m_ppAnimFrames[i] = new short[count];
                    m_ppAnimFrameX[i] = new short[count];
                    m_ppAnimFrameY[i] = new short[count];
                    m_ppAnimFrameTime[i] = new short[count];
                    m_ppAnimFrameFlags[i] = new unsigned char[count];
                    m_ppAnimNames[i] = GetAttributeString(anim, (char *)"description");
                    TiXmlElement *frame = anim->FirstChildElement();
                    for (int j = 0; frame != nullptr; j++) {
                        frame->Attribute("index", &value);
                        m_ppAnimFrames[i][j] = (short)value;
                        frame->Attribute("x", &value);
                        m_ppAnimFrameX[i][j] = (short)value;
                        frame->Attribute("y", &value);
                        m_ppAnimFrameY[i][j] = (short)value;
                        frame->Attribute("time", &value);
                        m_ppAnimFrameTime[i][j] = (short)value;
                        m_ppAnimFrameFlags[i][j] = 0;
                        if (strcmp(frame->Attribute("flipX"), "True") == 0)
                            m_ppAnimFrameFlags[i][j] |= MOMONGA_FLIP_X;
                        if (strcmp(frame->Attribute("flipY"), "True") == 0)
                            m_ppAnimFrameFlags[i][j] |= MOMONGA_FLIP_Y;
                        frame = frame->NextSiblingElement();
                    }
                    anim = anim->NextSiblingElement();
                }
            }
        }
    }
    ComputeFramesSizes();
}

// 0x334980: the older binary sprite format. Its first 32 bits say which values are 16 bits rather than 8.
void MomongaSprite::LoadAnims(Stream *stream, const IO::FileDescriptor &file)
{
    cleanUpAnims();
    unsigned int flags = stream->ReadUInt32();
    unsigned int flags16 = flags & 0xffff;
    m_nModules = (flags & 0x4) ? stream->ReadInt16() : (short)stream->ReadUInt8();
    m_pModuleX = new short[m_nModules];
    m_pModuleY = new short[m_nModules];
    m_pModuleWidth = new short[m_nModules];
    m_pModuleHeight = new short[m_nModules];
    m_ppModuleNames = GetModulesNames((file.m_sLocation + file.m_sFileName).c_str());
    m_ppFrameNames = GetFramesNames((file.m_sLocation + file.m_sFileName).c_str());
    m_ppAnimNames = GetAnimNames((file.m_sLocation + file.m_sFileName).c_str());
    for (int i = 0; i < m_nModules; i++)
        m_pModuleX[i] = (flags & 0x1) ? (short)stream->ReadUInt16() : (short)stream->ReadUInt8();
    for (int i = 0; i < m_nModules; i++)
        m_pModuleY[i] = (flags & 0x2) ? stream->ReadInt16() : (short)stream->ReadUInt8();
    for (int i = 0; i < m_nModules; i++)
        m_pModuleWidth[i] = (flags & 0x100) ? stream->ReadInt16() : (short)stream->ReadUInt8();
    for (int i = 0; i < m_nModules; i++)
        m_pModuleHeight[i] = (flags & 0x200) ? stream->ReadInt16() : (short)stream->ReadUInt8();

    m_nFrames = (flags16 & 0x8) ? stream->ReadInt16() : (short)stream->ReadUInt8();
    m_pFramePosX = new short[m_nFrames];
    m_pFramePosY = new short[m_nFrames];
    m_pFrameWidth = new short[m_nFrames];
    m_pFrameHeight = new short[m_nFrames];
    m_pFrameModuleCount = new unsigned char[m_nFrames];
    m_ppFrameModules = new short *[m_nFrames];
    m_ppFrameModuleFlags = new unsigned char *[m_nFrames];
    m_ppFrameModuleX = new short *[m_nFrames];
    m_ppFrameModuleY = new short *[m_nFrames];
    if (flags16 & 0x80) {
        for (int i = 0; i < m_nFrames; i++)
            m_pFrameWidth[i] = (flags & 0x400) ? stream->ReadInt16() : (short)stream->ReadUInt8();
        for (int i = 0; i < m_nFrames; i++)
            m_pFrameHeight[i] = (flags & 0x800) ? stream->ReadInt16() : (short)stream->ReadUInt8();
    }
    for (int i = 0; i < m_nFrames; i++)
        m_pFramePosX[i] = (flags & 0x1000) ? stream->ReadInt16() : (short)stream->ReadInt8();
    for (int i = 0; i < m_nFrames; i++)
        m_pFramePosY[i] = (flags & 0x2000) ? stream->ReadInt16() : (short)stream->ReadInt8();
    for (int i = 0; i < m_nFrames; i++) {
        m_pFrameModuleCount[i] = (unsigned char)stream->ReadUInt16();
        m_ppFrameModules[i] = new short[m_pFrameModuleCount[i]];
        m_ppFrameModuleX[i] = new short[m_pFrameModuleCount[i]];
        m_ppFrameModuleY[i] = new short[m_pFrameModuleCount[i]];
        m_ppFrameModuleFlags[i] = new unsigned char[m_pFrameModuleCount[i]];
    }
    for (int i = 0; i < m_nFrames; i++)
        for (int j = 0; j < m_pFrameModuleCount[i]; j++)
            m_ppFrameModuleFlags[i][j] = (flags & 0x40) ? stream->ReadUInt8() : 0;
    for (int i = 0; i < m_nFrames; i++)
        for (int j = 0; j < m_pFrameModuleCount[i]; j++)
            m_ppFrameModules[i][j] = stream->ReadInt16();
    for (int i = 0; i < m_nFrames; i++)
        for (int j = 0; j < m_pFrameModuleCount[i]; j++)
            m_ppFrameModuleX[i][j] = (flags & 0x4000) ? stream->ReadInt16() : (short)stream->ReadInt8();
    for (int i = 0; i < m_nFrames; i++)
        for (int j = 0; j < m_pFrameModuleCount[i]; j++)
            m_ppFrameModuleY[i][j] = (flags & 0x8000) ? (short)stream->ReadUInt16() : (short)stream->ReadUInt8();

    m_nAnims = stream->ReadUInt8();
    m_pAnimLength = new short[m_nAnims];
    m_ppAnimFrames = new short *[m_nAnims];
    m_ppAnimFrameX = new short *[m_nAnims];
    m_ppAnimFrameY = new short *[m_nAnims];
    m_ppAnimFrameTime = new short *[m_nAnims];
    m_ppAnimFrameFlags = new unsigned char *[m_nAnims];
    for (int i = 0; i < m_nAnims; i++) {
        m_pAnimLength[i] = stream->ReadUInt8();
        m_ppAnimFrameX[i] = new short[m_pAnimLength[i]];
        m_ppAnimFrameY[i] = new short[m_pAnimLength[i]];
        m_ppAnimFrameTime[i] = new short[m_pAnimLength[i]];
        m_ppAnimFrameFlags[i] = new unsigned char[m_pAnimLength[i]];
        m_ppAnimFrames[i] = new short[m_pAnimLength[i]];
    }
    for (int i = 0; i < m_nAnims; i++)
        for (int j = 0; j < m_pAnimLength[i]; j++)
            m_ppAnimFrames[i][j] = (flags & 0x8) ? stream->ReadInt16() : (short)stream->ReadUInt8();
    for (int i = 0; i < m_nAnims; i++)
        for (int j = 0; j < m_pAnimLength[i]; j++) {
            m_ppAnimFrameTime[i][j] = stream->ReadUInt8();
            if (m_ppAnimFrameTime[i][j] == 0xff)
                m_ppAnimFrameTime[i][j] = 0;
        }
    if (flags16 & 0x20) {
        for (int i = 0; i < m_nAnims; i++)
            for (int j = 0; j < m_pAnimLength[i]; j++)
                m_ppAnimFrameX[i][j] = (flags & 0x1000) ? stream->ReadInt16() : (short)stream->ReadUInt8();
        for (int i = 0; i < m_nAnims; i++)
            for (int j = 0; j < m_pAnimLength[i]; j++)
                m_ppAnimFrameY[i][j] = (flags & 0x2000) ? stream->ReadInt16() : (short)stream->ReadUInt8();
    }
    if (flags & 0x40) {
        for (int i = 0; i < m_nAnims; i++)
            for (int j = 0; j < m_pAnimLength[i]; j++)
                m_ppAnimFrameFlags[i][j] = stream->ReadUInt8();
    }

    unsigned int mappings = stream->ReadUInt8();
    m_nMappings = (short)mappings;
    m_ppMappings = new short *[mappings + 1];
    for (int i = 0; i <= m_nMappings; i++)
        m_ppMappings[i] = new short[m_nModules];
    for (int i = 0; i < m_nModules; i++)
        m_ppMappings[0][i] = (short)i;
    for (int i = 1; i <= m_nMappings; i++)
        for (int j = 0; j < m_nModules; j++)
            m_ppMappings[i][j] = (flags & 0x4) ? stream->ReadInt16() : (short)stream->ReadUInt8();
    if ((flags & 0x80) == 0)
        ComputeFramesSizes();
}

// 0x3700bc: a sprite of the whole image, when it has one
void MomongaSprite::MakeDefaultModuleFrameAnim(const IO::FileDescriptor &file)
{
    if (m_pImage == nullptr)
        return;
    String text;
    text.Printf(DEFAULT_MMG, m_pImage->m_iWidth.m_iValue, m_pImage->m_iHeight.m_iValue);
    MemStream stream((void *)text.c_str(), (unsigned long long)text.Length());
    stream.Open(Stream::OPEN_READWRITE);
    LoadMMG(&stream, file);
    stream.Close();
}

// 0x2fdc58: widens the box to every module of the frame placed at x, y, hyperframes followed into
void MomongaSprite::ComputeFrameWH(int frame, int x, int y, int &minX, int &minY, int &maxX, int &maxY)
{
    for (int i = 0; i < m_pFrameModuleCount[frame]; i++) {
        short module = m_ppFrameModules[frame][i];
        if ((m_ppFrameModuleFlags[frame][i] & MOMONGA_HYPERFRAME) == 0) {
            int left = x + m_ppFrameModuleX[frame][i];
            if (left < minX)
                minX = left;
            int right = left + m_pModuleWidth[module];
            if (maxX < right)
                maxX = right;
            int top = y + m_ppFrameModuleY[frame][i];
            if (top < minY)
                minY = top;
            int bottom = top + m_pModuleHeight[module];
            if (maxY < bottom)
                maxY = bottom;
        } else {
            int posX = GetFramePosX(module);
            short moduleX = m_ppFrameModuleX[frame][i];
            int posY = GetFramePosY(module);
            ComputeFrameWH(module, x - posX + moduleX, y - posY + m_ppFrameModuleY[frame][i], minX, minY, maxX, maxY);
        }
    }
}

// 0x2fddf0: each frame's size from its modules; a frame whose left edge stays at 1024 (no modules) is 0 by 0
void MomongaSprite::ComputeFramesSizes()
{
    for (int i = 0; i < m_nFrames; i++) {
        m_pFrameWidth[i] = 0;
        m_pFrameHeight[i] = 0;
    }
    for (int i = 0; i < m_nFrames; i++) {
        int minX = 0x400, maxX = -0x400, minY = 0x400, maxY = -0x400;
        ComputeFrameWH(i, 0, 0, minX, minY, maxX, maxY);
        if (minX != 0x400) {
            m_pFrameWidth[i] = (short)(maxX - minX);
            m_pFrameHeight[i] = (short)(maxY - minY);
        }
    }
}

// 0x2fa620
void MomongaSprite::SetImage(ImageData *image)
{
    m_pImage = image;
}

// 0x2fdef4
void MomongaSprite::SetScale(float scaleX, float scaleY)
{
    m_fScaleX = scaleX;
    m_fScaleY = scaleY;
}

// 0x2fdeec
int MomongaSprite::GetNumOfFrames()
{
    return m_nFrames;
}

// 0x329734: case ignored
int MomongaSprite::GetModuleByName(const char *name)
{
    if (m_ppModuleNames == nullptr)
        return -1;
    String wanted(name);
    for (int i = 0; i < m_nModules; i++) {
        String moduleName(m_ppModuleNames[i]);
        if (moduleName.EqualsNC(wanted))
            return i;
    }
    return -1;
}

// 0x2fb0b8
int MomongaSprite::GetModuleByNameSubString(const char *name)
{
    if (m_ppModuleNames == nullptr)
        return -1;
    for (int i = 0; i < m_nModules; i++)
        if (strstr(m_ppModuleNames[i], name) != nullptr)
            return i;
    return -1;
}

// 0x2fb124
int MomongaSprite::GetFrameByName(const char *name)
{
    if (m_ppFrameNames == nullptr)
        return -1;
    for (int i = 0; i < m_nFrames; i++)
        if (strcmp(m_ppFrameNames[i], name) == 0)
            return i;
    return -1;
}

// 0x2fdb58
int MomongaSprite::GetAnimationByName(const char *name)
{
    if (m_ppAnimNames == nullptr)
        return -1;
    for (int i = 0; i < m_nAnims; i++)
        if (strcmp(m_ppAnimNames[i], name) == 0)
            return i;
    return -1;
}

// 0x2fb010
int MomongaSprite::GetModuleWidth(int module)
{
    return module < 0 ? 0 : m_pModuleWidth[module];
}

// 0x2fb028
int MomongaSprite::GetModuleHeight(int module)
{
    return module < 0 ? 0 : m_pModuleHeight[module];
}

// 0x2fa8ac
int MomongaSprite::GetFramePosX(int frame)
{
    return m_pFramePosX[frame];
}

// 0x2fa8b8
int MomongaSprite::GetFramePosY(int frame)
{
    return m_pFramePosY[frame];
}

// 0x2fb040
int MomongaSprite::GetCenterX(int frame)
{
    return m_pFramePosX[frame];
}

// 0x2fb04c
int MomongaSprite::GetCenterY(int frame)
{
    return m_pFramePosY[frame];
}

// 0x2fa8c4
int MomongaSprite::GetFrameWidth(int frame)
{
    return m_pFrameWidth[frame];
}

// 0x2fa8d0
int MomongaSprite::GetFrameHeight(int frame)
{
    return m_pFrameHeight[frame];
}

// 0x2fd468
int MomongaSprite::GetFrameWidth(const String &name)
{
    return m_pFrameWidth[GetFrameByName(name.c_str())];
}

// 0x2fd49c
int MomongaSprite::GetFrameHeight(const String &name)
{
    return m_pFrameHeight[GetFrameByName(name.c_str())];
}

// 0x2fa834: the module's centre, from its top or (flipped vertically) its bottom
int MomongaSprite::GetModuleOffsetY(int module, int y, int flags)
{
    int height = m_pModuleHeight[module];
    if (flags & MOMONGA_FLIP_Y)
        y += height;
    return y + height / 2;
}

// 0x2fa7a8: the centre of a module of a frame drawn at x
int MomongaSprite::GetFrameModuleOffsetX(int module, int frame, int index, int x, int flags)
{
    int moduleX = m_ppFrameModuleX[frame][index];
    int width = m_pModuleWidth[module];
    if (flags & MOMONGA_FLIP_X)
        return x + m_pFramePosX[frame] - moduleX - width + width / 2;
    return x - m_pFramePosX[frame] + moduleX + width / 2;
}

// 0x2fa808
int MomongaSprite::GetFrameModuleOffsetX(int frame, int index, int x, int flags)
{
    return GetFrameModuleOffsetX(m_ppFrameModules[frame][index], frame, index, x, flags);
}

// 0x2fa85c: for a hyperframe entry the game's code loops forever, as it does here
int MomongaSprite::GetFrameModuleOffsetY(int module, int frame, int index, int y, int flags)
{
    int moduleY = m_ppFrameModuleY[frame][index];
    unsigned char moduleFlags = m_ppFrameModuleFlags[frame][index];
    if (moduleFlags & MOMONGA_HYPERFRAME) {
        for (volatile bool spinning = true; spinning;) {
        }
    }
    return GetModuleOffsetY(module, y - m_pFramePosY[frame] + moduleY, moduleFlags ^ flags);
}

// 0x2fa628
int MomongaSprite::GetAnimLength(int anim)
{
    return m_pAnimLength[anim];
}

// 0x2fa634
int MomongaSprite::GetAnimTicks(int anim)
{
    int ticks = 0;
    for (int i = 0; i < m_pAnimLength[anim]; i++)
        ticks += m_ppAnimFrameTime[anim][i];
    return ticks;
}

// 0x2fa674: the first frame whose end is at or after the tick; 0 past the end
int MomongaSprite::GetAnimFrameFromTick(int anim, int tick)
{
    int ticks = 0;
    for (int i = 0; i < m_pAnimLength[anim]; i++) {
        ticks += m_ppAnimFrameTime[anim][i];
        if (ticks >= tick)
            return i;
    }
    return 0;
}

// 0x2fa6c4
int MomongaSprite::GetAnimExtentX(int anim)
{
    int extent = 0;
    for (int i = 0; i < m_pAnimLength[anim]; i++)
        extent += m_ppAnimFrameX[anim][i];
    return extent;
}

// 0x2fa704: the running total of the frames' x furthest from 0 (the later one when two are as far)
int MomongaSprite::GetMaxAnimExtentX(int anim)
{
    int extent = 0, furthest = 0;
    for (int i = 0; i < m_pAnimLength[anim]; i++) {
        extent += m_ppAnimFrameX[anim][i];
        if (!((int)std::llabs((long long)extent) < (int)std::llabs((long long)furthest)))
            furthest = extent;
    }
    return furthest;
}

// 0x2fa768
int MomongaSprite::GetAnimExtentY(int anim)
{
    int extent = 0;
    for (int i = 0; i < m_pAnimLength[anim]; i++)
        extent += m_ppAnimFrameY[anim][i];
    return extent;
}

// 0x2fb088
int MomongaSprite::GetAnimFrameIndex(int anim, int frame)
{
    return m_ppAnimFrames[anim][frame];
}

// 0x2fb058
int MomongaSprite::GetAnimFrameWidth(int anim, int frame)
{
    return m_pFrameWidth[m_ppAnimFrames[anim][frame]];
}

// 0x2fb070
int MomongaSprite::GetAnimFrameHeight(int anim, int frame)
{
    return m_pFrameHeight[m_ppAnimFrames[anim][frame]];
}

// 0x2fb098
int MomongaSprite::GetAnimFrameOffsetX(int anim, int frame)
{
    return m_ppAnimFrameX[anim][frame];
}

// 0x2fb0a8
int MomongaSprite::GetAnimFrameOffsetY(int anim, int frame)
{
    return m_ppAnimFrameY[anim][frame];
}

// 0x4097c8: part of a module, from u, v within it, drawn width by height (-1: the part's size) with the image
void MomongaSprite::PaintModuleRegion(int module, int x, int y, int width, int height, int u, int v,
                                      int regionWidth, int regionHeight, int flags)
{
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    if (module < 0)
        return;
    short moduleX = m_pModuleX[module];
    short moduleY = m_pModuleY[module];
    int partWidth = m_pModuleWidth[module] - u;
    if (regionWidth != -1)
        partWidth = regionWidth;
    int partHeight = m_pModuleHeight[module] - v;
    if (regionHeight != -1)
        partHeight = regionHeight;
    if (width == -1)
        width = partWidth;
    if (height == -1)
        height = partHeight;
    if (renderer != nullptr) {
        int unit = 0;
        renderer->SetTexture(unit, m_pImage);
        renderer->DrawTexi(x, y, width, height, moduleX + u, moduleY + v, partWidth, partHeight, flags, 0);
    }
}

// 0x40d6c4
void MomongaSprite::PaintModule(int module, int x, int y, int flags)
{
    if (module < 0)
        return;
    int width = m_pModuleWidth[module];
    int height = m_pModuleHeight[module];
    PaintModuleRegion(module, x, y, width, height, 0, 0, width, height, flags);
}

// 0x4098dc: a frame scaled to width by height (-1: its own size, times the sprite's scale), drawn with its origin at
// x, y (or its top left there when atOrigin is false). Its modules are drawn from the last, flips combined with the
// frame's.
void MomongaSprite::PaintFrameScaled(int frame, int x, int y, int width, int height, int u, int v, int frameWidth,
                                     int frameHeight, int flags, bool atOrigin)
{
    if (frame < 0 || frame >= m_nFrames)
        return;
    if (!atOrigin) {
        x += m_pFramePosX[frame];
        y += m_pFramePosY[frame];
    }
    if (frameWidth == -1)
        frameWidth = m_pFrameWidth[frame];
    if (frameHeight == -1)
        frameHeight = m_pFrameHeight[frame];
    float scaleX = 1.0f;
    if (width != -1)
        scaleX = (float)width / (float)frameWidth;
    float scaleY = 1.0f;
    if (height != -1)
        scaleY = (float)height / (float)frameHeight;
    scaleX = scaleX * m_fScaleX;
    scaleY = scaleY * m_fScaleY;
    int left;
    if ((flags & MOMONGA_FLIP_X) == 0)
        left = x - m_pFramePosX[frame];
    else
        left = x - m_pFrameWidth[frame] + m_pFramePosX[frame];
    int top;
    if ((flags & MOMONGA_FLIP_Y) == 0)
        top = y - m_pFramePosY[frame];
    else
        top = y - m_pFrameHeight[frame] + m_pFramePosY[frame];

    for (int i = m_pFrameModuleCount[frame] - 1; i >= 0; i--) {
        short module = m_ppFrameModules[frame][i];
        int moduleX = m_ppFrameModuleX[frame][i];
        int drawX;
        if ((flags & MOMONGA_FLIP_X) == 0) {
            drawX = ToInt(std::fma((float)moduleX, scaleX, (float)left));
        } else {
            drawX = ToInt(std::fma((float)(m_pFrameWidth[frame] - moduleX), scaleX, (float)left));
            if ((m_ppFrameModuleFlags[frame][i] & MOMONGA_HYPERFRAME) == 0)
                drawX -= ToInt((float)m_pModuleWidth[module] * scaleX);
        }
        int moduleY = m_ppFrameModuleY[frame][i];
        int drawY;
        if ((flags & MOMONGA_FLIP_Y) == 0) {
            drawY = ToInt(std::fma((float)moduleY, scaleY, (float)top));
        } else {
            drawY = ToInt(std::fma((float)(m_pFrameHeight[frame] - moduleY), scaleY, (float)top));
            if ((m_ppFrameModuleFlags[frame][i] & MOMONGA_HYPERFRAME) == 0)
                drawY -= ToInt((float)m_pModuleHeight[module] * scaleY);
        }
        unsigned char moduleFlags = m_ppFrameModuleFlags[frame][i];
        if ((moduleFlags & MOMONGA_HYPERFRAME) == 0) {
            int moduleWidth = m_pModuleWidth[module];
            int moduleHeight = m_pModuleHeight[module];
            PaintModuleRegion(module, drawX, drawY, ToIntCeil((float)moduleWidth * scaleX),
                              ToIntCeil((float)moduleHeight * scaleY), u, v, moduleWidth, moduleHeight,
                              moduleFlags ^ flags);
        } else {
            if (moduleFlags & MOMONGA_FLIP_X)
                drawX -= GetFramePosX(module) * 2 - GetFrameWidth(module);
            if (m_ppFrameModuleFlags[frame][i] & MOMONGA_FLIP_Y)
                drawY -= GetFramePosY(module) * 2 - GetFrameHeight(module);
            PaintFrame(module, drawX, drawY, u, v, frameWidth, frameHeight, moduleFlags ^ flags, true);
        }
    }
}

// 0x409d70
void MomongaSprite::PaintFrame(int frame, int x, int y, int u, int v, int frameWidth, int frameHeight, int flags,
                               bool atOrigin)
{
    PaintFrameScaled(frame, x, y, frameWidth, frameHeight, u, v, frameWidth, frameHeight, flags, atOrigin);
}

// 0x409cb0: the flags are dropped
void MomongaSprite::PaintFrame(int frame, int x, int y, int width, int height, int u, int v, int frameWidth,
                               int frameHeight, int)
{
    PaintFrameScaled(frame, x, y, width, height, u, v, frameWidth, frameHeight, 0, true);
}

// 0x40a02c
void MomongaSprite::PaintFrame(int frame, int x, int y, int flags)
{
    if (frame >= 0)
        PaintFrame(frame, x, y, 0, 0, -1, -1, flags, true);
}

// 0x409db8: unlike the one taking a number, it does not check the frame was found
void MomongaSprite::PaintFrame(const String &name, int x, int y, int flags)
{
    PaintFrame(GetFrameByName(name.c_str()), x, y, 0, 0, -1, -1, flags, true);
}

// 0x40d648
void MomongaSprite::PaintFrame(const String &name, int x, int y, int u, int v, int frameWidth, int frameHeight,
                               int flags, bool atOrigin)
{
    PaintFrame(GetFrameByName(name.c_str()), x, y, u, v, frameWidth, frameHeight, flags, atOrigin);
}

// 0x409ce4
void MomongaSprite::PaintFrame(const String &name, int x, int y, int width, int height, int u, int v,
                               int frameWidth, int frameHeight, int flags)
{
    PaintFrame(GetFrameByName(name.c_str()), x, y, width, height, u, v, frameWidth, frameHeight, flags);
}

// 0x40ce2c: a frame of an animation at its offset; a flipped one is moved by its size plus twice its position
void MomongaSprite::PaintAnimFrame(int anim, int frame, int x, int y, int flags)
{
    int index = m_ppAnimFrames[anim][frame];
    if (flags & MOMONGA_FLIP_X)
        x += GetFrameWidth(index) + GetFramePosX(index) * 2;
    if (flags & MOMONGA_FLIP_Y)
        y += GetFrameHeight(index) + GetFramePosY(index) * 2;
    PaintFrame(index, x + m_ppAnimFrameX[anim][frame], y + m_ppAnimFrameY[anim][frame],
               m_ppAnimFrameFlags[anim][frame] ^ flags);
}

// 0x35eeb0
MomongaImporter::~MomongaImporter()
{
}

// 0x35cb90
void *MomongaImporter::InstantiateClass()
{
    return new MomongaImporter();
}

// 0x2b3098
ClassDesc *MomongaImporter::GetCD()
{
    return CD;
}

// 0x360e50
bool MomongaImporter::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358328
bool MomongaImporter::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b843c
bool MomongaImporter::CanHandleType(const int &type)
{
    return type == IO::FILE_TYPE_MMG;
}

// 0x385de0
bool MomongaImporter::Import(Stream *stream, ResourceData **data, const IO::FileDescriptor &file)
{
    if (stream == nullptr)
        return false;
    if (*data == nullptr)
        *data = new MomongaSprite();
    ResourceData *sprite = *data;
    bool opened = stream->Open(Stream::OPEN_READ);
    if (!opened)
        return false;
    sprite->MarkAsChanged();
    ((MomongaSprite *)sprite)->LoadMMG(stream, file);
    stream->Close();
    return opened;
}

} } } }
