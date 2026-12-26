// NamcoWorks::System::Reflection: ClassDesc, ClassPropertyDesc and ClassLibrary (libfmk.so, arm64).
// Every reflected class is registered once at start-up with its name, factory and up to seven base classes given by
// name. A class's ID is its position in the registration order; a base class registered later is linked to it when
// it arrives.
#pragma once
#include "NamcoWorksApi/Types/String.h"
#include "NamcoWorksApi/Types/Array.h"

namespace NamcoWorks { namespace System { namespace Reflection {

class nw_property;
class nwObject;

// One property a class declares (recorded by nwObject::AddProperty and AddCategory)
class ClassPropertyDesc
{
public:
    NamcoWorksApi::Types::String m_sName;                           // 0x00: the member name ("m_sCaption")
    NamcoWorksApi::Types::String m_sDisplayName;                    // 0x30: the shown name ("Caption")
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> m_Values; // 0x60: extra values (an enum's names)
    long long m_nOffset;                                            // 0x90: byte offset in the object, or a category's index
    bool m_bCategory;                                               // 0x98

    ClassPropertyDesc();
};

class ClassDesc
{
public:
    NamcoWorksApi::Types::String m_sName;                           // 0x000
    long long m_nID;                                                // 0x030: position in the registration order
    NamcoWorksApi::Types::Array<long> m_BaseIDs;                    // 0x038: -1 until the base class is registered
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> m_BaseNames; // 0x068
    NamcoWorksApi::Types::String m_sDescription;                    // 0x098: "No description"
    void *(*m_pfnInstantiate)();                                    // 0x0c8: null for an abstract class
    long long m_nInstantiations;                                    // 0x0d0
    bool m_bAbstract;                                               // 0x0d8: left out of FindClasses
    bool m_bUnused;                                                 // 0x0d9: set for 13 classes, never read
    long long m_nKindOfCache;                                       // 0x0e0: the last class IsKindOf matched, first base at start
    NamcoWorksApi::Types::Array<ClassPropertyDesc *> m_Properties;  // 0x0e8
    NamcoWorksApi::Types::Array<nw_property *> m_PropertyObjects;   // 0x118: deleted with the class
    int m_nPropertiesOffset;                                        // 0x148: where the open category's next property goes, -1 for none
    bool m_bPropertiesAdded;                                        // 0x14c: set once an object finds its properties recorded

    ~ClassDesc(); // in nwObject.cpp, with the property classes
};

class ClassLibrary
{
public:
    NamcoWorksApi::Types::Array<ClassDesc *> m_Classes;   // 0x00
    NamcoWorksApi::Types::Array<nwObject *> m_Instances;  // 0x30: AddInstance/RemoveInstance do nothing, so it stays empty

    static ClassLibrary *m_pInstance;

    ClassLibrary();
    ~ClassLibrary();                // in nwObject.cpp
    static ClassLibrary *Instance();

    ClassDesc *CreateClassDesc(const char *name, void *(*instantiate)(), const char *base1, const char *base2,
                               const char *base3, const char *base4, const char *base5, const char *base6,
                               const char *base7, bool abstract, bool unused);
    ClassDesc *GetClassDesc(const char *name);
    ClassDesc *GetClassDesc(const long &id);
    ClassDesc *GetBaseClass(ClassDesc *desc);
    bool IsKindOf(ClassDesc *desc, ClassDesc *kind);
    void *InvokeConstructor(const char *name);
    void *InvokeConstructor(ClassDesc *desc);
    void FindClasses(ClassDesc *kind, NamcoWorksApi::Types::Array<ClassDesc *> &found);
    void FindClasses(char *kind, NamcoWorksApi::Types::Array<ClassDesc *> &found);
    void GetClassInstaces(ClassDesc *kind, NamcoWorksApi::Types::Array<void *> &found); // in nwObject.cpp
    static void AddInstance(void *object);
    static void RemoveInstance(void *object);
    void Cleanup();                 // in nwObject.cpp
};

// The start-up registration of every reflected class, in the game's order (ClassRegistry.cpp)
void RegisterClasses();

} } }
