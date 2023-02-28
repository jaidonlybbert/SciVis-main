#version 440 core

out vec4 FragColor;
  
in vec4 vertexColor; // the input variable from the vertex shader (same name and same type)  
in vec2 TexCoord;
flat in int faceID;

uniform sampler2D tex1;

void main()
{
    switch (faceID) {
    case 0:
        FragColor = texture(tex1, TexCoord);
        break;
    }
    
} 