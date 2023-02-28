#version 450 core

layout (location=0) in vec4 vPosition;

layout (location=1) in vec3 vColor;

out vec4 fColor;

void main()
{
	gl_Position = vPosition;

	fColor = vec4(vColor, 1.0);
}