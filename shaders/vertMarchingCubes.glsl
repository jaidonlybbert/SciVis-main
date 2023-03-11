#version 440 core

layout (location = 0) in vec3 vPosition; // the position variable has attribute position 0
layout (location = 1) in vec3 vNorm;

out vec4 fragCoord;
out vec3 fNormal;
smooth out vec4 eyeCoordVertexPosition;

// MVP transforms
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
uniform mat3 normalTransform;

layout (binding = 0) uniform sampler3D tex0;
  
void main()
{
	// Position and normal calculations
	gl_Position = proj * view * model * vec4(vPosition, 1.0);

	vec3 texcoord = vec3(vPosition.x, 1.f - vPosition.y, vPosition.z);
	

	fNormal = normalTransform * texture(tex0, texcoord).xyz;//normalTransform * vNorm;

	eyeCoordVertexPosition = view * model * vec4(vPosition, 1.0);

	fragCoord = gl_Position;
}