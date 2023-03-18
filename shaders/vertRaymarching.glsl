#version 440 core

layout (location = 0) in vec3 vPosition; // the position variable has attribute position 0
//layout (location = 1) in vec3 vNorm;

out vec4 fragCoord;
//out vec3 fNormal;
out vec3 volume_texcoord;
//smooth out vec4 eyeCoordVertexPosition;

// MVP transforms
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
uniform mat3 normalTransform;
//uniform vec3 dataDim; //x, y, z integer dimensions of dataset
//uniform int useTexNorm;
  
void main()
{
	// Use normalized position for sampling 3d texture
	//vec3 normal_texcoord = vec3(vPosition.x, 1.f - vPosition.y, vPosition.z);

	// Position and normal calculations
	volume_texcoord = vPosition;
	gl_Position = proj * view * model * vec4(vPosition, 1.0);
	fragCoord = gl_Position;
	
	//fNormal = normalTransform * texture(normal_texture, volume_texcoord).xyz;

	//eyeCoordVertexPosition = view * model * vec4(volume_texcoord, 1.0);
}