#version 440 core

out vec4 FragColor;
  
in vec4 fragCoord;
in float fragScalar;


void main()
{

	FragColor = vec4(fragScalar, fragScalar, fragScalar, 1);
} 