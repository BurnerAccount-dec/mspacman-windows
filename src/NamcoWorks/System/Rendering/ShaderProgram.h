// NamcoWorks::System::Rendering::ShaderProgram (libfmk.so, arm64): declared for the renderer, which calls
// UseProgram; the class itself is rewritten with the shaders
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"

namespace NamcoWorks { namespace System { namespace Rendering {

class Shader;

class ShaderProgram : public Reflection::nwObject
{
public:
    virtual bool LinkProgram();                 // 0x80
    virtual void AttachShader(Shader *shader);  // 0x88
    virtual void AttachVertexShader(Shader *shader);    // 0x90
    virtual void AttachFragmentShader(Shader *shader);  // 0x98
    virtual void Init();                        // 0xa0
    virtual void UseProgram();                  // 0xa8
};

} } }
