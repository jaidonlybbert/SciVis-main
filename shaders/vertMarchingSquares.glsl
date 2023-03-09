#version 440 core

layout (location = 0) in vec3 vPosition; // the position variable has attribute position 0
layout (location = 1) in float vScalar;

out vec4 fragCoord;
out float fragScalar;

// MVP transforms
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
  
void main()
{

	// Position and normal calculations
    gl_Position = proj * model * view * vec4(vPosition, 1.0); // see how we directly give a vec3 to vec4's constructor 

	fragCoord = gl_Position;
	fragScalar = vScalar;
}