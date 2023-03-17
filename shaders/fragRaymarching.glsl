#version 440 core

out vec4 FragColor;
  
in vec4 fragCoord;
in float texcoord;
//in vec3 fNormal;
//smooth in vec4 eyeCoordVertexPosition;

// MVP transforms
uniform mat4 model;
uniform mat4 view;

//uniform vec3 globalAmbient; // Ambient lighting coefficient
//uniform float shininess; // shininess exponent for specular reflection
//uniform vec3 pointLightLocation;
//uniform vec3 pointLightColor;
//uniform vec3 eyePosition;
//uniform mat3 normalTransform;

layout(binding = 1) uniform sampler1D tf;

void main()
{
	//vec3 norm = normalize(fNormal);

	//vec4 eyeCoordPointLightPosition = view * vec4(pointLightLocation, 1.0);
	//vec3 eyeCoordEyePosition = (view * vec4(eyePosition, 1.0)).xyz;
	//vec3 eyeDirection = normalize(eyeCoordEyePosition - eyeCoordVertexPosition.xyz);
	vec4 vertexColor = vec4(vec3(0.5), 1.f);

	// chrome
	//vec3 ka = vec3(0.25, 0.25, 0.25); 
	//vec3 kd = vec3(1.f);//vec3(0.4, 0.4, 0.4);
	//vec3 ks = vec3(0.77, 0.77, 0.77);
	//float shiny = 0.6;

	/*
	* =====================
	* Point Light
	* =====================
	*/
	//float pointLightDistance = distance(eyeCoordPointLightPosition.xyz, eyeCoordVertexPosition.xyz);
	//vec3 pointLightDirection = normalize(eyeCoordPointLightPosition.xyz - eyeCoordVertexPosition.xyz);

	//// Ambient calculation
	//vec3 Ia_p = ka * pointLightColor;

	//// Diffuse calculation
	//float rFactor = dot(norm, pointLightDirection);
	//float diffuse = max(0.0, rFactor);
	//vec3 Id_p = kd * pointLightColor * diffuse;

	//// Specular calculation
	//vec3 r = reflect(-pointLightDirection, norm);
	//vec3 Is_p = ks * max(0.0, pow(dot(r, eyeDirection), shiny * 128)) * pointLightColor;

	//vec3 pLightIntensity = Id_p; //+Ia_p+Is_p;
	//vec3 LightIntensity = pLightIntensity + globalAmbient;
	////FragColor = vertexColor;
	//FragColor = vec4(min(vertexColor.rgb * LightIntensity, vec3(1.0)), vertexColor.a);
	//if (false) {
	//	FragColor = vec4(1, 0, 0, 1);
	//}
	//if (false) {
	//	FragColor = vec4(0, 0, 1, 1);
	//}
	//if (false) {
	//    FragColor = vec4(0, 1, 0, 1);
	//}
	FragColor = vertexColor;
	FragColor = texture(tf, texcoord + 0.5);
}