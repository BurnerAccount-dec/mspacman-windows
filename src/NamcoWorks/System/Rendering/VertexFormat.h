// NamcoWorks::System::Rendering::VertexFormat: the layouts of the engine's vertex structures
#pragma once

namespace NamcoWorks { namespace System { namespace Rendering {

class VertexFormat
{
public:
    enum ElementType_t {
        ELEMENT_FLOAT = 0,
        ELEMENT_SHORT = 1,
        ELEMENT_UNSIGNED_BYTE = 2
    };

    // The nine components of a format, in table order
    enum {
        COMPONENT_POSITION = 0,
        COMPONENT_COLOR = 1,
        COMPONENT_NORMAL = 2,
        COMPONENT_TEXCOORD0 = 3,    // to 6 for the four texture units
        COMPONENT_MATRIX_INDEX = 7,
        COMPONENT_WEIGHT = 8,
        COMPONENT_COUNT = 9
    };

    // Formats 0 to 4
    enum {
        FORMAT_V2SC4BT2S = 0,       // 12 bytes: 2 shorts, colour, 2 shorts
        FORMAT_V3FC4BN3FT2F = 1,    // 36 bytes
        FORMAT_V3FC4BN3FT2FT2F = 2, // 44 bytes: a second set of texture coordinates
        FORMAT_V3FC4BN3FT2FI1W1 = 3,// 44 bytes: one matrix index and one weight
        FORMAT_V2FC4BT2F = 4,       // 20 bytes
        FORMAT_COUNT = 5
    };

    struct VT_V2FC4BT2F {
        float x, y;
        unsigned char color[4];
        float u, v;
    };

    struct VT_V3FC4BN3FT2F {
        float x, y, z;
        unsigned char color[4];
        float nx, ny, nz;
        float u, v;
    };

    static int __component_sizes[FORMAT_COUNT][COMPONENT_COUNT];    // 0x5bd360: values per component, 0 for none
    static int __component_types[FORMAT_COUNT][COMPONENT_COUNT];    // 0x5bd420: ElementType_t
    static int __component_offsets[FORMAT_COUNT][COMPONENT_COUNT];  // 0x5bd4e0: bytes from the start of a vertex
    static short __struct_sizes[FORMAT_COUNT];                      // 0x5bd5a0

    static void InitFormatsData();
};

} } }
