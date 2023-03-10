#version 440 core

out vec4 FragColor;
  
in vec4 fragCoord;
in float fragScalar;
flat in int lineOrMesh;

void main()
{
	if (lineOrMesh==1) { // isoline
		FragColor = vec4(0.5, 0.5, 0.5, 1);//vec4(fragScalar, fragScalar, fragScalar, 1);
	}
	else { // mesh
		FragColor = vec4(fragScalar, fragScalar, fragScalar, 1);
	}
}