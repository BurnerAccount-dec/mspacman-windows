#include "NamcoWorks/System/Text/TextManager.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "Platform/Log.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace NamcoWorks { namespace System { namespace Text {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Streams::MemStream;
using NamcoWorksApi::Streams::Stream;
using Reflection::ClassDesc;
using Reflection::ClassLibrary;
using Resources::ResourceItem;
using Resources::ResourceManager;

ClassDesc *TextManager::CD;
TextManager *TextManager::m_pKernelModuleInst;

// 0x310124
TextManager::SpecialWordPosition::SpecialWordPosition() : m_iPosition(0), m_iIndex(0)
{
}

// 0x310130
TextManager::SpecialWordPosition::SpecialWordPosition(int position, int index) : m_iPosition(position), m_iIndex(index)
{
}

// 0x3100b8
TextManager::SpecialWordPosition &TextManager::SpecialWordPosition::operator=(const SpecialWordPosition &other)
{
    if (this != &other) {
        m_iPosition = other.m_iPosition;
        m_iIndex = other.m_iIndex;
    }
    return *this;
}

// 0x322414: the first string against the second up to its first zero byte
int TextManager::compareFunc(String *first, String *second)
{
    int order = first->std::string::compare(second->std::string::c_str());
    if (order < 0)
        return -1;
    return order != 0 ? 1 : 0;
}

// 0x310060
int TextManager::compareFunc1(int first, int second)
{
    if (first == second)
        return 0;
    return second <= first ? 1 : -1;
}

// 0x31007c: by position, then by order in the list
int TextManager::compareFunc2(SpecialWordPosition first, SpecialWordPosition second)
{
    if (first.m_iPosition == second.m_iPosition)
        return compareFunc1(first.m_iIndex, second.m_iIndex);
    return second.m_iPosition <= first.m_iPosition ? 1 : -1;
}

// 0x416c4c
TextManager::TextManager()
{
    m_pKernelModuleInst = this;
    m_sTextFilePrefix = "generic/texts/Texts";
    m_sDefaultLanguage = "EN";
    m_sInfoSuffix = "Info";
}

// 0x416e28: unlike the other constructor, it does not make itself the module instance
TextManager::TextManager(const char *prefix, const char *language)
{
    m_sTextFilePrefix = prefix;
    m_sDefaultLanguage = language;
    m_sInfoSuffix = "Info";
}

// 0x417484
TextManager::~TextManager()
{
    UnloadCurrentLanguage();
    m_pKernelModuleInst = nullptr;
}

// 0x416de4
void *TextManager::InstantiateClass()
{
    return new TextManager();
}

// 0x2b32a8
ClassDesc *TextManager::GetCD()
{
    return CD;
}

// 0x3607fc
bool TextManager::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3594e0
bool TextManager::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32a7f8
String TextManager::GetDescription()
{
    return String("Text Manager Plain");
}

// 0x2b8f20
int TextManager::Start()
{
    return 0;
}

// 0x2b8f28
int TextManager::Stop()
{
    return 0;
}

// 0x2b8f30
int TextManager::OnTick(long long)
{
    return 0;
}

// 0x32bac4
void TextManager::SetTextFilePrefix(const char *prefix)
{
    m_sTextFilePrefix = prefix;
}

// 0x3332a8
void TextManager::SetDefaultLanguage(const char *language)
{
    String text(language);
    m_sDefaultLanguage = text;
}

// 0x3100a8
String *TextManager::GetDefaultLanguage()
{
    return &m_sDefaultLanguage;
}

// 0x3100b0
int TextManager::GetStringCount()
{
    return m_Texts.m_nCount;
}

// 0x310040: the text at a place in the pack (sorted by key once loaded)
StringUTF8 *TextManager::GetString(int index)
{
    return m_Texts[index].value;
}

// 0x310050
String *TextManager::GetStringKey(int index)
{
    return m_Texts[index].key;
}

// 0x2d8c08: every special word starts out empty
StringUTF8 *TextManager::GetSpecialWordValue(String)
{
    return new StringUTF8("");
}

// 0x3a5f60: sets a special word's value, adding the word when it is not listed yet
void TextManager::replaceSpecialWord(String &word, StringUTF8 &value)
{
    StringUTF8 *found;
    if (m_WordValues.GetValueAt(&word, &found) == 0)
        m_WordValues.AddPair(new String(word), new StringUTF8(value));
    else
        m_WordValues.PutValueAt(&word, new StringUTF8(value));
}

// 0x3a5960: a text pack, from the resource manager or (with a stream) read from the stream. Each entry is
// "KEY" = "text"; on one or more lines; a text over several lines keeps each line's own end and gets a new line in
// place of its closing quote. The texts are sorted by key at the end, even without a resource manager.
bool TextManager::TextPackLoad(const char *fileName, MemStream *stream, unsigned long size)
{
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    void *copy = nullptr;
    if (resources != nullptr) {
        void *buffer;
        unsigned long long length;
        if (stream == nullptr) {
            IO::FileDescriptor file(fileName, (IO::FileType_t)0);
            ResourceItem *item = resources->GetResource(file);
            if (item == nullptr) {
                _nwKrnOutPrintfI("\nText pack \"%s\" not found", fileName);
                return false;
            }
            buffer = item->m_pData->m_pData;
            length = (unsigned long long)item->m_pData->m_nDataSize;
        } else {
            copy = new char[size];
            stream->ReadBuffer(copy, (int)size);
            buffer = copy;
            length = size;
        }
        MemStream text(buffer, length);
        text.Open(Stream::OPEN_READ);
        char *line = new char[(long)text.Size()];
        while (text.Pos() < text.Size() - 1) {
            text.ReadLine(line, text.Size());
            Array<char *> lines;
            String key;
            StringUTF8 value;
            char *keyText = new char[strlen(line) + 1];
            if (lines.m_Items.size() == 0)
                lines.m_Items.resize(1, nullptr);
            lines.m_nCount = 1;
            lines[0] = new char[strlen(line) + 1];
            sscanf(strchr(line, '"'), "\"%s", keyText);
            keyText[strlen(keyText) - 1] = '\0';
            strcpy(lines[0], strchr(strchr(line, '='), '"') + 1);
            char *end = strstr(lines[0], "\";");
            long extra = 0;
            while (end == nullptr) {
                if (text.Size() - 1 <= text.Pos()) {
                    _nwKrnOutPrintfI("\nMallFormed file format for text file!\n");
                    abort();    // the game writes to address 0
                }
                text.ReadLine(line, text.Size());
                char *next = new char[strlen(line) + 1];
                lines.Add(next);
                extra++;
                strcpy(lines[(int)extra], line);
                end = strstr(lines[(int)extra], "\";");
            }
            if ((int)extra == 0) {
                end[0] = '\0';
            } else {
                end[1] = '\0';
                end[0] = '\n';
            }
            key = keyText;
            for (int i = 0; i < lines.m_nCount; i++)
                value += StringUTF8(lines[i]);
            m_Texts.AddPair(new String(key), new StringUTF8(value));
            for (int i = 0; i < lines.m_nCount; i++) {
                if (lines[i] != nullptr) {
                    delete[] lines[i];
                    lines[i] = nullptr;
                }
            }
            lines.Clear();
            delete[] keyText;
        }
        delete[] line;
        text.Close();
    }
    m_Texts.Sort(Texts::CompareFunc);
    m_Texts.m_bUnsorted = 0;
    if (copy != nullptr)
        delete[] (char *)copy;
    return true;
}

// 0x415bbc: the "Info" file of the language last loaded. Each entry is "KEY" : "count"; then that many lines of
// "WORD" = "position"; a key's words are kept sorted by position, then by their order in the list. A file of 3
// bytes (just the UTF-8 byte order mark) gives false.
bool TextManager::LoadSpecialWordsList()
{
    String fileName = m_sCurrentFile + m_sInfoSuffix;
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (resources == nullptr)
        return true;
    IO::FileDescriptor file(fileName.c_str(), (IO::FileType_t)0);
    ResourceItem *item = resources->GetResource(file);
    if (item == nullptr) {
        _nwKrnOutPrintfI("\nText pack \"%s\" not found", fileName.c_str());
        return false;
    }
    MemStream text(item->m_pData->m_pData, (unsigned long long)item->m_pData->m_nDataSize);
    text.Open(Stream::OPEN_READ);
    if (text.Size() == 3)
        return false;
    char *line = new char[(long)text.Size()];
    while (text.Pos() < text.Size() - 1) {
        text.ReadLine(line, text.Size());
        String key;
        StringUTF8 unused;
        char *keyText = new char[strlen(line) + 1];
        sscanf(strchr(line, '"'), "\"%s", keyText);
        keyText[strlen(keyText) - 1] = '\0';
        key = keyText;
        delete[] keyText;
        char *countText = new char[strlen(line) + 1];
        strcpy(countText, strchr(strchr(line, ':'), '"') + 1);
        *strstr(countText, "\";") = '\0';
        int count = atoi(countText);
        delete[] countText;
        WordsByPlace places;
        for (int i = 0; i < count; i++) {
            text.ReadLine(line, text.Size());
            char *wordText = new char[strlen(line) + 1];
            sscanf(strchr(line, '"'), "\"%s", wordText);
            wordText[strlen(wordText) - 1] = '\0';
            char *positionText = new char[strlen(line) + 1];
            strcpy(positionText, strchr(strchr(line, '='), '"') + 1);
            *strstr(positionText, "\";") = '\0';
            int position = atoi(positionText);
            String word(wordText);
            String *name = new String(word);
            places.AddPair(SpecialWordPosition(position, i), name);
            String *listed = new String(*name);
            StringUTF8 *value;
            if (m_WordValues.m_nCount == 0 || m_WordValues.GetValueAt(listed, &value) == 0)
                m_WordValues.AddPair(listed, nullptr);
            else
                delete listed;
            delete[] positionText;
            delete[] wordText;
        }
        places.Sort(WordsByPlace::CompareFunc);
        places.m_bUnsorted = 0;
        WordsByPosition words;
        for (int i = 0; i < places.m_nCount; i++)
            words.AddPair(places[i].key.m_iPosition, places[i].value);
        WordsByPosition copied(words);
        m_SpecialWords.AddPair(new String(key), copied);
        m_TextsWithWords.AddPair(new String(key), nullptr);
    }
    delete[] line;
    m_SpecialWords.Sort(SpecialWordLists::CompareFunc);
    m_SpecialWords.m_bUnsorted = 0;
    m_TextsWithWords.Sort(Texts::CompareFunc);
    m_TextsWithWords.m_bUnsorted = 0;
    text.Close();
    return true;
}

// 0x416950: the default language's pack, then its special words; without the pack, LoadDefaultLanguage
void TextManager::LoadSystemLanguage()
{
    String language;
    language = m_sDefaultLanguage;
    m_sCurrentFile = m_sTextFilePrefix + language;
    if (TextPackLoad(m_sCurrentFile.c_str(), nullptr, 0))
        LoadSpecialWordsList();
    else
        LoadDefaultLanguage();
}

// 0x416a50: the special words are loaded even when the pack is not
bool TextManager::LoadDefaultLanguage()
{
    m_sCurrentFile = m_sTextFilePrefix + m_sDefaultLanguage;
    bool pack = TextPackLoad(m_sCurrentFile.c_str(), nullptr, 0);
    bool words = LoadSpecialWordsList();
    return words && pack;
}

// 0x370ee8: 0 unloads the texts and both files from the resource manager; anything else loads the default language
void TextManager::ReloadCurrentLanguage(int reload)
{
    if (reload != 0) {
        LoadDefaultLanguage();
        return;
    }
    UnloadCurrentLanguage();
    String infoName = m_sCurrentFile + m_sInfoSuffix;
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (resources != nullptr) {
        IO::FileDescriptor pack(m_sCurrentFile.c_str(), (IO::FileType_t)0);
        resources->UnloadResource(pack);
        IO::FileDescriptor info(infoName.c_str(), (IO::FileType_t)0);
        resources->UnloadResource(info);
    }
}

// 0x417080: every key and text is deleted; the lists keep their size in memory
void TextManager::UnloadCurrentLanguage()
{
    for (int i = 0; i < m_Texts.m_nCount; i++) {
        delete m_Texts[i].value;
        delete m_Texts[i].key;
    }
    m_Texts.Resize(0);
    for (int i = 0; i < m_WordValues.m_nCount; i++) {
        delete m_WordValues[i].value;
        delete m_WordValues[i].key;
    }
    m_WordValues.Resize(0);
    for (int i = 0; i < m_SpecialWords.m_nCount; i++) {
        WordsByPosition words;
        words.m_Items = m_SpecialWords[i].value.m_Items;
        words.m_nCount = m_SpecialWords[i].value.m_nCount;
        words.m_bUnsorted = m_SpecialWords[i].value.m_bUnsorted;
        for (int j = 0; j < words.m_nCount; j++)
            delete words[j].value;
        words.m_nCount = 0;
        delete m_SpecialWords[i].key;
    }
    m_SpecialWords.m_nCount = 0;
    for (int i = 0; i < m_TextsWithWords.m_nCount; i++) {
        delete m_TextsWithWords[i].value;
        delete m_TextsWithWords[i].key;
    }
    m_TextsWithWords.Resize(0);
    for (int i = 0; i < m_MissingTexts.m_nCount; i++) {
        delete m_MissingTexts[i].value;
        delete m_MissingTexts[i].key;
    }
    m_MissingTexts.Resize(0);
}

// 0x3db0a8: a key's text, with its special words inserted at their positions (each moved on by the words before it)
// when it has any; the result replaces the one made last time. A key the pack lacks gets a text of its own name.
StringUTF8 *TextManager::GetString(const String &key)
{
    String name(key);
    StringUTF8 *text;
    if (m_Texts.m_nCount == 0 || m_Texts.GetValueAt(&name, &text) == 0) {
        if (m_MissingTexts.m_nCount < 1 || m_MissingTexts.GetValueAt(&name, &text) == 0) {
            text = new StringUTF8(name);
            m_MissingTexts.AddPair(new String(name), text);
        }
        return text;
    }
    WordsByPosition words;
    if (m_SpecialWords.m_nCount == 0)
        return text;
    int found = -1;
    if (m_SpecialWords.m_bUnsorted == 0) {
        int low = 0, high = m_SpecialWords.m_nCount - 1;
        while (low < high) {
            int middle = (low + high) / 2;
            int order = compareFunc(&name, m_SpecialWords[middle].key);
            if (order == 0) {
                found = middle;
                break;
            }
            if (order < 1)
                high = middle - 1;
            else
                low = middle + 1;
        }
        if (found < 0) {
            if (compareFunc(&name, m_SpecialWords[low].key) != 0)
                return text;
            found = low;
        }
        words = m_SpecialWords[found].value;
    } else {
        for (int i = 0;; i++) {
            if (m_SpecialWords.m_nCount <= i)
                return text;
            if (compareFunc(&name, m_SpecialWords[i].key) == 0) {
                found = i;
                break;
            }
        }
        words.m_Items = m_SpecialWords[found].value.m_Items;
        words.m_nCount = m_SpecialWords[found].value.m_nCount;
        words.m_bUnsorted = m_SpecialWords[found].value.m_bUnsorted;
    }
    StringUTF8 *result = new StringUTF8(*text);
    int moved = 0;
    for (int i = 0; i < words.m_nCount; i++) {
        int position = words[i].key + moved;
        String *word = words[i].value;
        StringUTF8 *value;
        int listed = m_WordValues.GetValueAt(word, &value);
        if (listed == 0 || value == nullptr) {
            value = GetSpecialWordValue(String(*word));
            if (listed == 0)
                m_WordValues.AddPair(word, value);
            else
                m_WordValues.PutValueAt(word, value);
        }
        result->Insert(position, value->c_str());
        moved += value->Length();
    }
    m_TextsWithWords.PutValueAt(&name, result);
    return result;
}

} } }
