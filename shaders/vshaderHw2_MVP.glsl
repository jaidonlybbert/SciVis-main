#version 450 core

uniform mat4 m_matrix;
uniform mat4 v_matrix;
uniform mat4 p_matrix;

layout (location=0) in vec4 vPosition;

layout (location=1) in vec3 vColor;

out vec4 fColor;

void main()
{
	gl_Position = m_matrix * vPosition;
	gl_Position = v_matrix * gl_Position;
	gl_Position = p_matrix * gl_Position;

	fColor = vec4(vColor, 1.0);
}