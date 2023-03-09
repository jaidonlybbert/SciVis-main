#version 440 core

layout (location = 0) in vec3 vPosition; // the position variable has attribute position 0
layout (location = 1) in float vScalar;

out vec4 fragCoord;
out float fragScalar;
flat out int lineOrMesh;

// MVP transforms
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
  
void main()
{

	fragCoord = gl_Position;

	if (vScalar < 0) {
		// Position and normal calculations
		gl_Position = proj * view * model * (vec4(vPosition, 1.0) + vec4(0, 0, 0.2, 0));
		lineOrMesh = 1;
	}
	else {
		// Position and normal calculations
		gl_Position = proj * view * model * vec4(vPosition, 1.0);
		lineOrMesh = 0;
	}

	fragCoord = gl_Position;
	fragScalar = vScalar;
}