#version 440 core

layout(binding = 0) uniform atomic_uint frag_counter;

out vec4 FragColor;
  
in vec4 vertexColor; // the input variable from the vertex shader (same name and same type)  
in vec4 fragCoord;
in vec3 fragNorm;
in vec2 TexCoord;
flat in float faceID;

layout (binding = 0) uniform sampler2D tex0;
layout (binding = 1) uniform sampler2D tex1;
layout (binding = 2) uniform sampler2D tex2;
layout (binding = 3) uniform sampler2D tex3;
layout (binding = 4) uniform sampler2D tex4;
layout (binding = 5) uniform sampler2D tex5;

struct ssbo_data {
    float uniqueid;
    float faceid;
    vec2 texcoords;
    vec4 fragcoords;
    vec3 interpnorm;
};

layout(std430, binding = 0) buffer ssbo {
    ssbo_data data[];
} ssbodbg;

void main()
{
    uint fragID = atomicCounterIncrement(frag_counter);

    switch (int(faceID)) {
    case -1: // Sphere
        FragColor = texture(tex2, TexCoord); //checkerboard
        break;
    case 0:
        FragColor = texture(tex0, TexCoord);
        break;
    case 1:
        FragColor = texture(tex1, TexCoord);
        break;
    case 2:
        FragColor = texture(tex2, TexCoord);
        break;
    case 3:
        FragColor = texture(tex3, TexCoord);
        break;
    case 4:
        FragColor = texture(tex4, TexCoord);
        break;
    case 5:
        FragColor = texture(tex5, TexCoord);
        break;
    default:
        FragColor = vertexColor;
        break;
    }

    /*
    * Debug SSBO
    */
    uint idx = fragID;
    ssbodbg.data[idx].uniqueid = float(fragID);
    ssbodbg.data[idx].texcoords = TexCoord;
    ssbodbg.data[idx].fragcoords = fragCoord;
    ssbodbg.data[idx].interpnorm = fragNorm;
    ssbodbg.data[idx].faceid = float(faceID);
} 