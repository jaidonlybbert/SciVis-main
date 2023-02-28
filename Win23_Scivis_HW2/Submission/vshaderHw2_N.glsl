#version 450 core

uniform mat4 n_matrix;

layout (location=0) in vec4 vPosition;

layout (location=1) in vec3 vColor;

out vec4 fColor;

void main()
{
	gl_Position = n_matrix * vPosition;

	fColor = vec4(vColor, 1.0);
}