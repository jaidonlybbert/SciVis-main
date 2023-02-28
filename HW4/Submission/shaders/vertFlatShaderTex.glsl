#version 440 core

layout (location = 0) in vec3 vPosition; // the position variable has attribute position 0
layout (location = 1) in vec3 vNormal;
layout (location = 2) in vec4 vColor;
layout (location = 3) in float vFaceID;
layout (location = 4) in vec2 uvTexcoord;

layout(binding = 0, rgba32f) uniform image1D dbgimg;

out vec4 vertexColor; // specify a color output to the fragment shader
out vec2 TexCoord;
out vec4 fragCoord;
out vec3 fragNorm;
out float faceID;

// MVP transforms
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
uniform mat3 normalTransform;

uniform vec3 globalAmbient; // Ambient lighting coefficient
uniform vec3 directionalLightColor;
uniform vec3 directionalLightDirection; // Direction of the directional light
uniform float shininess; // shininess exponent for specular reflection
uniform vec3 pointLightLocation;
uniform vec3 pointLightColor;
  
void main()
{
	// Coefficients for diffuse distance falloff for point light
	float a_p = 1;
	float b_p = 1;
	float c_p = 1;
	// Material coefficients
	vec3 ka = vec3(1.0);
	vec3 kd = vec3(1.0);
	vec3 ks = vec3(1.0);
	float shiny = shininess;

	switch (int(vFaceID)) { 
	case -1: 	// this is the sphere
		break;
	case 0:     // rest are cube faces
		ka = vec3(0.0215, 0.1745, 0.0215); // emerald
		kd = vec3(0.07568, 0.61424, 0.07568);
		ks = vec3(0.633, 0.727, 0.633);
		shiny = 0.6;
		break;
	case 1:
		ka = vec3(0.33, 0.22, 0.027); // brass
		kd = vec3(0.78, 0.57, 0.11);
		ks = vec3(0.99, 0.94, 0.81);
		shiny = 0.2179;
		break;
	case 2:
		ka = vec3(0.25, 0.25, 0.25); // chrome
		kd = vec3(0.4, 0.4, 0.4);
		ks = vec3(0.77, 0.77, 0.77);
		shiny = 0.6;
		break;
	case 3:
		ka = vec3(0, 0, 0); // black plastic
		kd = vec3(0.01, 0.01, 0.01);
		ks = vec3(0.5, 0.5, 0.5);
		shiny = 0.25;
		break;
	case 4:
		ka = vec3(0.25, 0.207, 0.207); // pearl
		kd = vec3(1.0, 0.829, 0.829);
		ks = vec3(0.297, 0.297, 0.297);
		shiny = 0.088;
		break;
	case 5:
		ka = vec3(0.0, 0.1, 0.6); // cyan rubber
		kd = vec3(0.0, 0.509, 0.509);
		ks = vec3(0.501, 0.501, 0.501);
		shiny = 0.25;
		break;
	}

	// Position and normal calculations
    gl_Position = proj * view * model * vec4(vPosition, 1.0); // see how we directly give a vec3 to vec4's constructor 
	vec4 eyeCoordVertexPosition = view * model * vec4(vPosition, 1.0);
	vec4 eyeCoordPointLightPosition =  view * model * vec4(pointLightLocation, 1.0);
	vec3 Normal = normalize(normalTransform * vNormal);

	/*
	* =================
	* Directional light
	* =================
	*/

	// Ambient calculation
	vec3 Ia_d = ka * directionalLightColor;

	// Diffuse calculation
	float diffuse = max(0.0, dot(Normal, directionalLightDirection));
	vec3 Id_d = kd * directionalLightColor * diffuse;

	// Specular calculation
	vec3 r = reflect(-directionalLightDirection, Normal);
	vec3 Is_d = ks * max(0.0, pow(dot(r, Normal), shiny * 128)) * directionalLightColor;


	/*
	* =====================
	* Point Light
	* =====================
	*/
	float pointLightDistance = distance(eyeCoordPointLightPosition.xyz, eyeCoordVertexPosition.xyz);
	vec3 pointLightDirection = normalize(eyeCoordPointLightPosition.xyz - eyeCoordVertexPosition.xyz);
	

	// Ambient calculation
	vec3 Ia_p = ka * pointLightColor;

	// Diffuse calculation
	diffuse = max(0.0, dot(Normal, pointLightDirection));
	vec3 Id_p = kd * pointLightColor * diffuse;

	// Specular calculation
	r = reflect(-pointLightDirection, Normal);
	vec3 Is_p = ks * max(0.0, pow(dot(r, Normal), shiny * 128)) * pointLightColor;

	/*
	* =====================
	* Final intensity calcs
	* =====================
	*/
	vec3 dLightIntensity = Ia_d + Id_d + Is_d;
	vec3 pLightIntensity = Ia_p + Id_p + Is_p;

	vec3 LightIntensity = globalAmbient + dLightIntensity + pLightIntensity;
	
	vertexColor = vec4(min(vColor.rgb * LightIntensity, vec3(1.0)), vColor.a);

	/*
	* Texture coordinates
	*/
	TexCoord = uvTexcoord;
	faceID = vFaceID;
	fragCoord = gl_Position;
	fragNorm = Normal;

	/*
	* Debug TBO
	*/
	imageStore(dbgimg, (gl_VertexID * 5), vec4(vPosition, 1.0));
	imageStore(dbgimg, (gl_VertexID * 5) + 1, eyeCoordVertexPosition);
	imageStore(dbgimg, (gl_VertexID * 5) + 2, gl_Position);
	imageStore(dbgimg, (gl_VertexID * 5) + 3, vec4(gl_VertexID, vNormal));
	imageStore(dbgimg, (gl_VertexID * 5) + 4, vec4(normalTransform* vNormal, 0.0));
}