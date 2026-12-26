// NamcoWorks::System::Reflection::ClassLibrary, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "Platform/Log.h"

namespace NamcoWorks { namespace System { namespace Reflection {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;

ClassLibrary *ClassLibrary::m_pInstance = nullptr;

// 0x384dcc
ClassPropertyDesc::ClassPropertyDesc()
{
    m_sName = "[NOT SET]";
    m_sDisplayName = "[NOT SET]";
    m_bCategory = false;
    m_nOffset = 0;
    m_Values.Clear();
}

// 0x354014
ClassLibrary::ClassLibrary()
{
    _nwKrnOutPrintfI("ClassLibrary inited.\n");
}

// 0x354098
ClassLibrary *ClassLibrary::Instance()
{
    if (m_pInstance == nullptr)
        m_pInstance = new ClassLibrary();
    return m_pInstance;
}

// 0x384068: the base classes "NULL" and "" are skipped. Classes registered earlier that name this one as a base,
// and still have it as -1, get its ID now.
ClassDesc *ClassLibrary::CreateClassDesc(const char *name, void *(*instantiate)(), const char *base1, const char *base2,
                                         const char *base3, const char *base4, const char *base5, const char *base6,
                                         const char *base7, bool abstract, bool unused)
{
    ClassDesc *desc = new ClassDesc();
    desc->m_nPropertiesOffset = -1;
    desc->m_bPropertiesAdded = false;
    desc->m_sName = name;
    desc->m_sDescription = "No description";
    desc->m_pfnInstantiate = instantiate;
    desc->m_nInstantiations = 0;
    desc->m_nID = (long long)m_Classes.m_nCount;
    desc->m_bAbstract = abstract;
    desc->m_bUnused = unused;
    Array<String> bases;
    bases.Add(String(base1));
    bases.Add(String(base2));
    bases.Add(String(base3));
    bases.Add(String(base4));
    bases.Add(String(base5));
    bases.Add(String(base6));
    bases.Add(String(base7));
    String none("NULL");
    for (long i = 0; (int)i < bases.m_nCount; i++) {
        if (!none.Equals(bases[(int)i]) && 0 < bases[(int)i].Length()) {
            desc->m_BaseNames.Add(bases[(int)i]);
            ClassDesc *base = GetClassDesc(bases[(int)i].c_str());
            long id;
            if (base == nullptr)
                id = -1;
            else
                id = (long)base->m_nID;
            desc->m_BaseIDs.Add(id);
        }
    }
    long long first = -1;
    if (desc->m_BaseIDs.m_nCount != 0)
        first = desc->m_BaseIDs[0];
    desc->m_nKindOfCache = first;
    for (long i = 0; (int)i < m_Classes.m_nCount; i++) {
        for (long j = 0; (int)j < m_Classes[(int)i]->m_BaseNames.m_nCount; j++) {
            ClassDesc *earlier = m_Classes[(int)i];
            if (earlier->m_BaseIDs[(int)j] < 0 && earlier->m_BaseNames[(int)j].Equals(desc->m_sName))
                m_Classes[(int)i]->m_BaseIDs[(int)j] = (long)desc->m_nID;
        }
    }
    m_Classes.Add(desc);
    return desc;
}

// 0x31780c
ClassDesc *ClassLibrary::GetClassDesc(const char *name)
{
    for (long i = 0; (int)i < m_Classes.m_nCount; i++) {
        if (m_Classes[(int)i]->m_sName.Equals(name))
            return m_Classes[(int)i];
    }
    return nullptr;
}

// 0x2eeec0
ClassDesc *ClassLibrary::GetClassDesc(const long &id)
{
    long index = id;
    if (-1 < index && index < m_Classes.m_nCount)
        return m_Classes[(int)index];
    return nullptr;
}

// 0x2eeee8: the first base class
ClassDesc *ClassLibrary::GetBaseClass(ClassDesc *desc)
{
    return GetClassDesc(desc->m_BaseIDs.m_Items.data()[0]);
}

// 0x2eeef0: walks the base classes; a match found through them is remembered in the class
bool ClassLibrary::IsKindOf(ClassDesc *desc, ClassDesc *kind)
{
    if (kind != nullptr) {
        if (desc->m_nKindOfCache == kind->m_nID)
            return true;
        if (desc->m_nID == kind->m_nID)
            return true;
        for (long i = 0; (int)i < desc->m_BaseIDs.m_nCount; i++) {
            ClassDesc *base = GetClassDesc(desc->m_BaseIDs.m_Items.data()[i]);
            if (base != nullptr && IsKindOf(base, kind)) {
                desc->m_nKindOfCache = kind->m_nID;
                return true;
            }
        }
    }
    return false;
}

// null when there is no such class, or it is not rewritten yet (the game's classes all have a factory, but the
// abstract ones)
void *ClassLibrary::InvokeConstructor(const char *name)
{
    ClassDesc *desc = GetClassDesc(name);
    if (desc == nullptr || desc->m_pfnInstantiate == nullptr)
        return nullptr;
    desc->m_nInstantiations = desc->m_nInstantiations + 1;
    return desc->m_pfnInstantiate();
}

// 0x326710: the "has no default constructor" message is built but never shown
void *ClassLibrary::InvokeConstructor(ClassDesc *desc)
{
    void *object = nullptr;
    if (desc != nullptr) {
        String message;
        message.Printf("Class \"%s\" has no default constructor.", desc->m_sName.c_str());
        desc->m_nInstantiations = desc->m_nInstantiations + 1;
        object = desc->m_pfnInstantiate();
    }
    return object;
}

// 0x34f918: every non-abstract class derived from kind, kind itself not included
void ClassLibrary::FindClasses(ClassDesc *kind, Array<ClassDesc *> &found)
{
    found.m_nCount = 0;
    for (long i = 0; (int)i < m_Classes.m_nCount; i++) {
        ClassDesc *desc = m_Classes[(int)i];
        if (!desc->m_bAbstract && desc->m_nID != kind->m_nID && IsKindOf(desc, kind))
            found.Add(m_Classes[(int)i]);
    }
}

// 0x34f9ac
void ClassLibrary::FindClasses(char *kind, Array<ClassDesc *> &found)
{
    FindClasses(GetClassDesc(kind), found);
}

// 0x2eef9c: does nothing in the game
void ClassLibrary::AddInstance(void *)
{
}

// 0x2eefa0: does nothing in the game
void ClassLibrary::RemoveInstance(void *)
{
}

} } }
