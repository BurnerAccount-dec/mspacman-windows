// NamcoWorks::Modules::Registry (libfmk.so, arm64): nwRegistry, a kernel module keeping named keys (each a memory
// stream) in one file, "reg" in the download folder; and RegistryUIHelper, which reads and writes ints, strings and
// widget layouts in its keys. The game does not load the module, so the helpers find no registry and do nothing.
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorksApi/Streams/Stream.h"

namespace NamcoWorks { namespace Grin { class Widget; } }

namespace NamcoWorks { namespace Modules { namespace Registry {

// a key: its name, and its data in a memory stream
class nwRegistryKey : public NamcoWorksApi::Types::String
{
public:
    NamcoWorksApi::Streams::Stream *m_pStream;     // 0x30

    nwRegistryKey() : m_pStream(nullptr) {}
    ~nwRegistryKey();
};

class nwRegistry : public System::Kernel::KernelModule
{
public:
    bool m_bModified;                                           // 0x40: written by SaveRegistry when the module stops
    NamcoWorksApi::Types::Array<nwRegistryKey *> m_Keys;        // 0x48
    NamcoWorksApi::Types::String m_sFileName;                   // 0x78: "reg" in the download folder

    static nwRegistry *m_pKernelModuleInst;
    static System::Reflection::ClassDesc *CD;

    nwRegistry();
    ~nwRegistry() override;
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    int Start() override;
    int Stop() override;

    void OpenRegistry();
    void SaveRegistry();
    NamcoWorksApi::Streams::Stream *ReadKey(const char *name);
    NamcoWorksApi::Streams::Stream *WriteKey(const char *name);
    void DeleteKey(const char *name);
    NamcoWorksApi::Types::Array<nwRegistryKey *> GetAllKeys();
};

class RegistryUIHelper
{
public:
    static NamcoWorksApi::Streams::Stream *OpenKey(const char *name, NamcoWorksApi::Streams::Stream::OpenMode mode);
    static void ReadWidgetLayout(const char *name, Grin::Widget *widget);
    static void WriteWidgetLayout(const char *name, Grin::Widget *widget);
    static NamcoWorksApi::Types::String ReadString(const char *name);
    static void WriteString(const char *name, const char *value);
    static int ReadInt32(const char *name);
    static void WriteInt32(const char *name, int value);
};

} } }
