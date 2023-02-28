#version 440 core

out vec4 FragColor;
  
in vec4 vertexColor; // the input variable from the vertex shader (same name and same type)  
in vec3 Normal;

uniform vec3 ambient; // Ambient lighting term
uniform vec3 directionalLightColor;
uniform vec3 directionalLightDirection; // Direction of the directional light

void main()
{
    float diffuse = max(0.0, dot(Normal, directionalLightDirection));
    vec3 scatteredLight = ambient + directionalLightColor * diffuse;

    FragColor = vec4(min(vertexColor.rgb * scatteredLight, vec3(1.0)), vertexColor.a);
    //FragColor = vertexColor;
} 