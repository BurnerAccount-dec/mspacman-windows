#include "NamcoWorks/System/Rendering/VertexFormat.h"

namespace NamcoWorks { namespace System { namespace Rendering {

int VertexFormat::__component_sizes[FORMAT_COUNT][COMPONENT_COUNT];
int VertexFormat::__component_types[FORMAT_COUNT][COMPONENT_COUNT];
int VertexFormat::__component_offsets[FORMAT_COUNT][COMPONENT_COUNT];
short VertexFormat::__struct_sizes[FORMAT_COUNT];

// 0x30d86c: fills the tables (every component not listed is 0)
void VertexFormat::InitFormatsData()
{
    static const int sizes[FORMAT_COUNT][COMPONENT_COUNT] = {
        {2, 4, 0, 2, 0, 0, 0, 0, 0},
        {3, 4, 3, 2, 0, 0, 0, 0, 0},
        {3, 4, 3, 2, 2, 0, 0, 0, 0},
        {3, 4, 3, 2, 0, 0, 0, 1, 1},
        {2, 4, 0, 2, 0, 0, 0, 0, 0},
    };
    static const int types[FORMAT_COUNT][COMPONENT_COUNT] = {
        {ELEMENT_SHORT, ELEMENT_UNSIGNED_BYTE, 0, ELEMENT_SHORT, 0, 0, 0, 0, 0},
        {ELEMENT_FLOAT, ELEMENT_UNSIGNED_BYTE, 0, 0, 0, 0, 0, 0, 0},
        {ELEMENT_FLOAT, ELEMENT_UNSIGNED_BYTE, 0, 0, 0, 0, 0, 0, 0},
        {ELEMENT_FLOAT, ELEMENT_UNSIGNED_BYTE, 0, 0, 0, 0, 0, ELEMENT_UNSIGNED_BYTE, 0},
        {ELEMENT_FLOAT, ELEMENT_UNSIGNED_BYTE, 0, 0, 0, 0, 0, 0, 0},
    };
    static const int offsets[FORMAT_COUNT][COMPONENT_COUNT] = {
        {0, 4, 0, 8, 0, 0, 0, 0, 0},
        {0, 12, 16, 28, 0, 0, 0, 0, 0},
        {0, 12, 16, 28, 36, 0, 0, 0, 0},
        {0, 12, 16, 28, 0, 0, 0, 36, 40},
        {0, 8, 0, 12, 0, 0, 0, 0, 0},
    };
    static const short structSizes[FORMAT_COUNT] = {12, 36, 44, 44, 20};
    for (int format = 0; format < FORMAT_COUNT; format++) {
        for (int component = 0; component < COMPONENT_COUNT; component++) {
            __component_sizes[format][component] = sizes[format][component];
            __component_types[format][component] = types[format][component];
            __component_offsets[format][component] = offsets[format][component];
        }
        __struct_sizes[format] = structSizes[format];
    }
}

} } }
