#version 440 core

layout(location = 0) in vec3 vPosition; // the position variable has attribute position 0
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec4 vColor;
layout(location = 3) in int vFaceID;

smooth out vec4 vertexColor; // specify a color output to the fragment shader
smooth out vec4 eyeCoordVertexPosition;
smooth out vec3 Normal;
flat out int faceID;

// MVP transforms
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
uniform mat3 normalTransform;

void main()
{
	faceID = vFaceID;

	// Position and normal calculations
	gl_Position = proj * view * model * vec4(vPosition, 1.0); // see how we directly give a vec3 to vec4's constructor 
	eyeCoordVertexPosition = view * model * vec4(vPosition, 1.0);
	Normal = normalize(normalTransform * vNormal);

	vertexColor = vColor;
}