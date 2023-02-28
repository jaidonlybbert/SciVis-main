#version 440 core

layout (location = 0) in vec3 vPosition; // the position variable has attribute position 0
layout (location = 1) in vec3 vNormal;
layout (location = 2) in vec4 vColor;

out vec4 vertexColor; // specify a color output to the fragment shader
out vec3 Normal;

// MVP transforms
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
uniform mat3 normalTransform;
  
void main()
{
    gl_Position = proj * view * model * vec4(vPosition, 1.0); // see how we directly give a vec3 to vec4's constructor 
	Normal = normalize(normalTransform * vNormal);
	vertexColor = vColor;
}