#version 440 core

layout (location = 0) in vec3 vPosition; // the position variable has attribute position 0
//layout (location = 1) in vec3 vNorm;

out vec4 fragCoord;
//out vec3 fNormal;
out float texcoord;
//smooth out vec4 eyeCoordVertexPosition;

// MVP transforms
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
//uniform mat3 normalTransform;
//uniform vec3 dataDim; //x, y, z integer dimensions of dataset
//uniform int useTexNorm;

layout (binding = 0) uniform sampler3D tex0;

  
void main()
{
	// Use normalized position for sampling 3d texture
	//vec3 texcoord = vec3(vPosition.x, 1.f - vPosition.y, vPosition.z);

	// Position and normal calculations
	// Un-normalize position vector to get world coordinates
	//float common_denom = max(max(dataDim.x, dataDim.y), dataDim.z);
	//vec3 world_coord = dataDim * vPosition / common_denom;

	

	gl_Position = proj * view * model * vec4(vPosition, 1.0);
	texcoord = vPosition.x;
	
	//if (useTexNorm == 1) {
	//	fNormal = normalTransform * texture(tex0, texcoord).xyz;
	//}
	//else {
	//	fNormal = normalTransform * vNorm;
	//}

	//eyeCoordVertexPosition = view * model * vec4(world_coord, 1.0);

	fragCoord = gl_Position;
}