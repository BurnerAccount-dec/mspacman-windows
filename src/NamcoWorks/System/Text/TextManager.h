// NamcoWorks::System::Text::TextManager: the kernel module holding the game's texts. A language's text pack
// ("generic/texts/TextsEN") gives each key its text; its "Info" file lists, for some keys, special words to insert
// into the text at given character positions, their values set by the game (replaceSpecialWord).
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorksApi/Types/SortedArray.h"
#include "NamcoWorksApi/Types/String.h"
#include "NamcoWorksApi/Types/StringUTF8.h"

namespace NamcoWorksApi { namespace Streams { class MemStream; } }

namespace NamcoWorks { namespace System { namespace Text {

class TextManager : public Kernel::KernelModule
{
public:
    // where a special word goes: its character position, then its order in the list (8 bytes)
    struct SpecialWordPosition
    {
        int m_iPosition;    // 0x0
        int m_iIndex;       // 0x4

        SpecialWordPosition();
        SpecialWordPosition(int position, int index);
        SpecialWordPosition &operator=(const SpecialWordPosition &other);
    };

    static int compareFunc(NamcoWorksApi::Types::String *first, NamcoWorksApi::Types::String *second);
    static int compareFunc1(int first, int second);
    static int compareFunc2(SpecialWordPosition first, SpecialWordPosition second);

    typedef NamcoWorksApi::Types::SortedArray<NamcoWorksApi::Types::String *, NamcoWorksApi::Types::StringUTF8 *, compareFunc> Texts;
    typedef NamcoWorksApi::Types::SortedArray<int, NamcoWorksApi::Types::String *, compareFunc1> WordsByPosition;
    typedef NamcoWorksApi::Types::SortedArray<SpecialWordPosition, NamcoWorksApi::Types::String *, compareFunc2> WordsByPlace;
    typedef NamcoWorksApi::Types::SortedArray<NamcoWorksApi::Types::String *, WordsByPosition, compareFunc> SpecialWordLists;

    Texts m_Texts;                                  // 0x40: key to text, from the text pack
    NamcoWorksApi::Types::String m_sTextFilePrefix; // 0x78: "generic/texts/Texts"
    NamcoWorksApi::Types::String m_sCurrentFile;    // 0xa8: the prefix and language last loaded
    NamcoWorksApi::Types::String m_sDefaultLanguage; // 0xd8: "EN"
    NamcoWorksApi::Types::String m_sInfoSuffix;     // 0x108: "Info"
    SpecialWordLists m_SpecialWords;                // 0x138: key to the words to insert, by position
    Texts m_TextsWithWords;                         // 0x178: key to its text with the words inserted
    Texts m_WordValues;                             // 0x1b0: word to its value
    Texts m_MissingTexts;                           // 0x1e8: keys asked for that the pack lacks, each its own text

    static Reflection::ClassDesc *CD;
    static TextManager *m_pKernelModuleInst;

    TextManager();
    TextManager(const char *prefix, const char *language);
    ~TextManager() override;
    static void *InstantiateClass();
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    int Start() override;
    int Stop() override;
    int OnTick(long long ticks) override;
    virtual void UnloadCurrentLanguage();               // 0xb8
    virtual void LoadSystemLanguage();                  // 0xc0
    virtual bool LoadDefaultLanguage();                 // 0xc8
    virtual void ReloadCurrentLanguage(int reload);     // 0xd0

    bool TextPackLoad(const char *fileName, NamcoWorksApi::Streams::MemStream *stream, unsigned long size);
    bool LoadSpecialWordsList();
    NamcoWorksApi::Types::StringUTF8 *GetString(const NamcoWorksApi::Types::String &key);
    NamcoWorksApi::Types::StringUTF8 *GetString(int index);
    NamcoWorksApi::Types::String *GetStringKey(int index);
    int GetStringCount();
    NamcoWorksApi::Types::StringUTF8 *GetSpecialWordValue(NamcoWorksApi::Types::String word);
    void replaceSpecialWord(NamcoWorksApi::Types::String &word, NamcoWorksApi::Types::StringUTF8 &value);
    void SetTextFilePrefix(const char *prefix);
    void SetDefaultLanguage(const char *language);
    NamcoWorksApi::Types::String *GetDefaultLanguage();
};

} } }
