// ResourcesPool, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/ResourcesPool.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/Appearance.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include "Platform/Log.h"
#include "tinyxml.h"
#include <cstring>
#include <string>

using NamcoWorks::System::Configuration::DeviceProfile;
using NamcoWorks::System::Importers::Font;
using NamcoWorks::System::Importers::FontTtf;
using NamcoWorks::System::IO::FileDescriptor;
using NamcoWorks::System::Resources::ResourceItem;
using NamcoWorks::System::Resources::ResourceManager;
using NamcoWorks::System::Text::TextManager;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;

String ResourcesPool::m_sCurrentLanguage;

// ---------------------------------------------------------------- one resource and its files

// 0x330a88
PoolSpecificResource::PoolSpecificResource(String fileName, int minWidth, int minHeight, String &language,
                                           POOLED_RESOURCE_TYPES type)
    : m_sFileName(fileName), m_nMinWidth(minWidth), m_nMinHeight(minHeight), m_sLanguage(language), m_eType(type)
{
}

// 0x322348: by language, then by size; one wider but shorter than the other counts as the same size
int PoolSpecificResource::ResolutionCompareFunc(PoolSpecificResource *&first, PoolSpecificResource *&second)
{
    if (!first->m_sLanguage.EqualsNC(second->m_sLanguage))
        return first->m_sLanguage.Compare(second->m_sLanguage);
    int width = first->m_nMinWidth - second->m_nMinWidth;
    int height = first->m_nMinHeight - second->m_nMinHeight;
    if (height < 0)
        return width <= 0 ? -1 : 0;
    if (0 < height)
        return 0 <= width ? 1 : 0;
    if (width < 0)
        return -1;
    return 0 < width ? 1 : 0;
}

// 0x33c1d4
PoolResource::PoolResource(String name, POOLED_RESOURCE_TYPES type) : m_nSelected(-1), m_sName(name), m_eType(type)
{
}

// 0x33c2ac
PoolResource::~PoolResource()
{
    for (int i = 0; i < m_Specific.m_nCount; i++)
        delete m_Specific[i];
}

// ---------------------------------------------------------------- the list

// an attribute's text, "" for one the element does not have
static String AttributeText(TiXmlElement *element, const char *name)
{
    const char *text = element->Attribute(name);
    return String(text != nullptr ? text : "");
}

static POOLED_RESOURCE_TYPES TypeFromName(const String &name)
{
    if (name.EqualsNC("SOUND"))
        return POOLED_SOUND;
    if (name.EqualsNC("FONT"))
        return POOLED_FONT;
    if (name.EqualsNC("CUSTOM_SIZE"))
        return POOLED_CUSTOM_SIZE;
    if (name.EqualsNC("INGAME_SIZE"))
        return POOLED_INGAME_SIZE;
    return POOLED_DEFAULT;
}

// 0x372ed0: the list read from its file, in the language the texts are in
ResourcesPool::ResourcesPool(String fileName)
{
    String language("EN");
    if (TextManager::m_pKernelModuleInst != nullptr)
        language = *TextManager::m_pKernelModuleInst->GetDefaultLanguage();
    m_sCurrentLanguage = language;

    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (resources == nullptr)
        return;
    FileDescriptor file(fileName, (NamcoWorks::System::IO::FileType_t)0);
    ResourceItem *item = resources->GetResource(file);
    if (item == nullptr) {
        _nwKrnOutPrintfI("File \"%s\" not found", fileName.c_str());
        return;
    }
    std::string text((const char *)item->m_pData->m_pData, (size_t)item->m_pData->m_nDataSize);
    TiXmlDocument document;
    document.Parse(text.c_str());
    TiXmlElement *root = document.FirstChildElement();
    if (root == nullptr)
        return;
    for (TiXmlElement *element = root->FirstChildElement(); element != nullptr; element = element->NextSiblingElement()) {
        if (strcmp(element->Value(), "resource") != 0)
            continue;
        int id = AttributeText(element, "id").ToInt();
        POOLED_RESOURCE_TYPES type = TypeFromName(AttributeText(element, "type"));
        PoolResource *resource = new PoolResource(AttributeText(element, "name"), type);
        for (TiXmlElement *child = element->FirstChildElement(); child != nullptr; child = child->NextSiblingElement()) {
            if (strcmp(child->Value(), "specific") != 0)
                continue;
            String minWidth = AttributeText(child, "minwidth");
            String minHeight = AttributeText(child, "minheight");
            String childLanguage = AttributeText(child, "language");
            childLanguage.ToUpperCase();
            resource->m_Specific.Add(new PoolSpecificResource(AttributeText(child, "filename"),
                                                              minWidth.IsEmpty() ? 0 : minWidth.ToInt(),
                                                              minHeight.IsEmpty() ? 0 : minHeight.ToInt(),
                                                              childLanguage, type));
        }
        resource->m_Specific.Sort(PoolSpecificResource::ResolutionCompareFunc);
        m_Resources.SetAt(id, resource);
    }
}

// 0x372e2c: the loaded files stay with the resource manager
ResourcesPool::~ResourcesPool()
{
    m_Fonts.Clear();
    for (int i = 0; i < m_Resources.m_nCount; i++)
        delete m_Resources[i];
}

// 0x2ca374
int ResourcesPool::GetResourceCount()
{
    return m_Resources.m_nCount;
}

// ---------------------------------------------------------------- choosing by the window's size

// 0x2d8364: picks a file for every resource but the custom sized ones. The maze's are picked for a narrower window
// when the window is too square to leave the score its room.
void ResourcesPool::SetSpecificResources(int width, int height)
{
    for (int i = 0; i < m_Resources.m_nCount; i++) {
        PoolResource *resource = m_Resources[i];
        if (resource == nullptr || resource->m_eType == POOLED_CUSTOM_SIZE)
            continue;
        int side = width;
        if (resource->m_eType == POOLED_INGAME_SIZE) {
            if (width == height)
                side = (int)((float)height / 1.35f);
            else if (height < width)
                side = height;
            else if ((float)height / (float)width < 1.45f)
                side = (int)((float)height / 1.45f);
        }
        SetCustomSizedSpecificResource(i, side, height);
    }
}

// 0x2d81fc: the last file (from the smallest) that fits, among those of the current language or, when there are
// none, those of every language. The smallest is picked when even that does not fit.
void ResourcesPool::SetCustomSizedSpecificResource(int id, int width, int height)
{
    PoolResource *resource = m_Resources[id];
    int first = -1, last = -1;
    int firstOfLanguage = -1, lastOfLanguage = -1;
    for (int i = 0; i < resource->m_Specific.m_nCount; i++) {
        const String &language = resource->m_Specific[i]->m_sLanguage;
        if (language.IsEmpty()) {
            if (first == -1)
                first = i;
            last = i;
        }
        if (language.EqualsNC(m_sCurrentLanguage)) {
            if (firstOfLanguage == -1)
                firstOfLanguage = i;
            lastOfLanguage = i;
        }
    }
    if (firstOfLanguage != -1) {
        first = firstOfLanguage;
        last = lastOfLanguage;
    }
    resource->m_nSelected = first;
    if (first == -1)
        return;
    bool asGiven = resource->m_eType == POOLED_CUSTOM_SIZE || width < height;
    int across = asGiven ? width : height;
    int along = asGiven ? height : width;
    for (int i = first; i <= last; i++) {
        PoolSpecificResource *specific = resource->m_Specific[i];
        if (across < specific->m_nMinWidth || along < specific->m_nMinHeight)
            break;
        resource->m_nSelected = i;
    }
}

// 0x3a05c8: every file of a resource
void ResourcesPool::GetSpecificResourcesPath(int id, Array<String> &paths)
{
    paths.Resize(0);
    PoolResource *resource = m_Resources[id];
    if (resource == nullptr)
        return;
    for (int i = 0; i < resource->m_Specific.m_nCount; i++)
        paths.Add(resource->m_Specific[i]->m_sFileName);
}

// 0x32bc90: the file picked
String ResourcesPool::GetSpecificResourceName(int id)
{
    PoolResource *resource = m_Resources[id];
    return resource->m_Specific[resource->m_nSelected]->m_sFileName;
}

// ---------------------------------------------------------------- loading

// 0x36bda8: the file picked, loaded when it is not yet; type -1 takes the one its extension gives
ResourceItem *ResourcesPool::GetSpecificResource(int id, int type)
{
    FileDescriptor file(GetSpecificResourceName(id));
    if (type != -1)
        file.m_eType = type;
    return ResourceManager::m_pKernelModuleInst->GetResource(file);
}

// 0x3de914: sounds are left to the sound loader
void ResourcesPool::LoadResource(int id)
{
    PoolResource *resource = m_Resources[id];
    if (resource == nullptr || resource->m_eType == POOLED_SOUND)
        return;
    if (resource->m_eType == POOLED_FONT) {
        LoadFont(id);
        return;
    }
    if (resource->m_nSelected != -1)
        GetSpecificResource(id, -1);
}

// 0x3708c0: every file of every resource but the sounds and fonts
void ResourcesPool::UnloadAllResources()
{
    m_Fonts.Clear();
    for (int i = 0; i < m_Resources.m_nCount; i++) {
        PoolResource *resource = m_Resources[i];
        if (resource == nullptr || resource->m_eType == POOLED_SOUND || resource->m_eType == POOLED_FONT)
            continue;
        for (int j = 0; j < resource->m_Specific.m_nCount; j++) {
            FileDescriptor file(resource->m_Specific[j]->m_sFileName);
            ResourceManager::m_pKernelModuleInst->UnloadResource(file);
        }
    }
}

// ---------------------------------------------------------------- fonts

// 0x335b6c: the font's path without its "generic/"
String ResourcesPool::GetSafeFontName(int id)
{
    String name = GetSpecificResourceName(id);
    int generic = name.Find("generic");
    if (generic < 0)
        return name;
    return name.Substring(0, (unsigned int)generic) + name.Substring((unsigned int)(generic + 8), (unsigned int)name.Length());
}

// 0x3dbd1c: made ready first when it is not yet
Font *ResourcesPool::GetFont(int id)
{
    Font *font = NamcoWorks::Grin::Appearance::_GetFontByName(GetSafeFontName(id).c_str());
    if (!m_Fonts.Contains(font))
        LoadFont(id);
    return font;
}

// 0x2ca284: a size as a percentage that depends on the window's shorter side, between the values given for sides of
// 1536, 768, 640, 321 and 320 pixels. With no percentages the size is scaled as the window is.
float ResourcesPool::TTFSize(float size, int side, const float *percents)
{
    static const int sides[5] = { 1536, 768, 640, 321, 320 };
    if (percents == nullptr)
        return PacManTEWindow::GetScreenScale() * size;
    float percent = percents[0];
    if (side < 321) {
        percent = percents[4];
    } else if (side < 1536) {
        int i = 1;
        while (side < sides[i])
            i++;
        percent = percents[i - 1] + ((percents[i] - percents[i - 1]) * (float)(side - sides[i - 1])) / (float)(sides[i] - sides[i - 1]);
    }
    return (percent * size) / 100.0f;
}

// what each font is drawn at: a size for a window 1536 pixels across, and the percentages for TTFSize
struct FontSize {
    float size;
    float percents[5];
};

static const FontSize &GetFontSize(int id, bool japanese)
{
    static const FontSize title = { 40.0f, { 110.0f, 110.0f, 110.0f, 100.0f, 100.0f } };
    static const FontSize large = { 35.5f, { 110.0f, 110.0f, 110.0f, 100.0f, 100.0f } };
    static const FontSize small = { 24.0f, { 100.0f, 130.0f, 155.0f, 150.0f, 150.0f } };
    static const FontSize other = { 30.0f, { 100.0f, 138.0f, 145.0f, 180.0f, 165.0f } };
    static const FontSize titleJP = { 51.0f, { 100.0f, 100.0f, 130.0f, 130.0f, 130.0f } };
    static const FontSize largeJP = { 43.0f, { 110.0f, 110.0f, 120.0f, 100.0f, 100.0f } };
    static const FontSize smallJP = { 38.0f, { 100.0f, 100.0f, 130.0f, 130.0f, 130.0f } };
    static const FontSize otherJP = { 42.0f, { 110.0f, 110.0f, 120.0f, 100.0f, 100.0f } };
    switch (id) {
    case ResourcesPool::FONT_TITLE: return japanese ? titleJP : title;
    case ResourcesPool::FONT_LARGE: return japanese ? largeJP : large;
    case ResourcesPool::FONT_SMALL: return japanese ? smallJP : small;
    default: return japanese ? otherJP : other;
    }
}

// 0x3db89c: sizes a font for the window and draws the characters of every text (and the digits) into its pages. This
// runs on the loading thread, so the pages become textures later, in the window's next update after the small font.
void ResourcesPool::LoadFont(int id)
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    if (id < m_Resources.m_nCount && m_Resources[id] != nullptr && m_Resources[id]->m_nSelected != -1) {
        Font *font = NamcoWorks::Grin::Appearance::_GetFontByName(GetSafeFontName(id).c_str());
        if (font != nullptr && !m_Fonts.Contains(font)) {
            m_Fonts.Add(font);
            font->SetTextureFiltering((NamcoWorks::System::Rendering::TextureFiltering_t)0);
            if (font->IsKindOf(FontTtf::CD)) {
                int side = DeviceProfile::m_nScreenWidth;
                if (DeviceProfile::m_nScreenHeight <= side)
                    side = DeviceProfile::m_nScreenHeight;
                const FontSize &fontSize = GetFontSize(id, window->m_sTextPack == "JP");
                float size = (TTFSize(fontSize.size, side, fontSize.percents) * (float)side) / 1536.0f;
                if ((float)(int)size + 0.5f <= size)
                    size = size + 1.0f;
                font->SetSize((int)size);
                TextManager *texts = TextManager::m_pKernelModuleInst;
                if (texts != nullptr) {
                    for (int i = 0; i < texts->GetStringCount(); i++) {
                        String key(*texts->GetStringKey(i));
                        if (!window->m_StringsNotToLoad.Contains(key)) {
                            StringUTF8 *text = texts->GetString(key);
                            FontTtf::AddStringToFontLibrary((unsigned int *)text->GetBuffer(), texts->GetString(i)->Length(), false);
                        }
                    }
                    StringUTF8 digits("0123456789");
                    FontTtf::AddStringToFontLibrary((unsigned int *)digits.GetBuffer(), digits.Length(), false);
                }
            }
        }
    }
    if (id == FONT_SMALL)
        window->m_bUpdateFontTextures = true;
}
