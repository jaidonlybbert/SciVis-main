#version 440 core

out vec4 FragColor;
  
in vec4 fragCoord;
in vec3 volume_texcoord;
//in vec3 fNormal;
//smooth in vec4 eyeCoordVertexPosition;

// MVP transforms
uniform mat4 model;
uniform mat4 view;
uniform int ray_func;    // 0 - MIP, 1 - XRAY, 2 - ISOSURFACE, 3 - FRONT-TO-BACK COMPOSITING
uniform vec3 ray_dir;    // direction of ray
uniform float step_size; // distance for ray to travel for each step through volume
uniform float iso_val;   // iso value for iso-surface extraction
uniform float ray_start;
uniform float ray_end;

uniform vec3 globalAmbient; // Ambient lighting coefficient
uniform float shininess; // shininess exponent for specular reflection
uniform vec3 pointLightLocation;
uniform vec3 pointLightColor;
uniform vec3 eyePosition;
uniform mat3 normalTransform;

layout(binding = 0) uniform sampler3D volume_texture;
layout(binding = 1) uniform sampler1D tf;
layout(binding = 3) uniform sampler3D normal_texture;

void main()
{	
	// Raymarching
	vec3 raypos = volume_texcoord + (ray_dir * step_size); // Position along ray
	vec4 raysamp = texture(tf, texture(volume_texture, raypos).x); // Color from transfer func
	float alpha = 1 - raysamp.a * step_size; // Accumulated alpha term
	vec3 ci = raysamp.rgb * step_size;
	vec3 Cf = ci * alpha; // Accumulated final color

	if (ray_func == 0) { // MIP
		Cf = vec3(0); // default color
		float max_scalar = 0.0;
		raypos += ray_dir * ray_start;
		// Step through and track the maximum value encountered
		for (float i = ray_start; i < ray_end; i += step_size) {
			float scalar_sample = texture(volume_texture, raypos).x;
			if (scalar_sample > max_scalar) {
				max_scalar = scalar_sample;
			}
			raypos += (ray_dir * step_size);
		}
		vec4 raysamp = texture(tf, max_scalar);
		Cf = raysamp.rgb;
	}
	else if (ray_func == 1) { // XRAY
		float scalar_avg = 0;
		float scalar_sum = 0;
		int step_count = 0;
		for (float i = step_size; i < 1.0; i += step_size) {
			scalar_sum += texture(volume_texture, raypos).x;
			raypos += (ray_dir * step_size);
			step_count += 1;
		}

		scalar_avg = scalar_sum / step_count;
		Cf = vec3(scalar_avg);//texture(tf, scalar_avg).rgb;
	}
	else if (ray_func == 2) { // ISOSURFACE EXTRACTION
		Cf = vec3(0); // default color, if isovalue is never hit
		for (float i = step_size; i < 1.0; i += step_size) {
			float scalar_sample = texture(volume_texture, raypos).x;
			if (scalar_sample >= iso_val) {
				raysamp = texture(tf, scalar_sample);
				Cf = raysamp.rgb;
				break;
			}
			else {
				raypos += (ray_dir * step_size);
			}
		}

		// Position and normal calcs for isosurface extraction
		vec3 vpos = vec3(raypos.x, raypos.y, -raypos.z);
		vec3 norm = normalize(normalTransform * texture(normal_texture, raypos).xyz);
		norm = vec3(norm.x, norm.y, -norm.z);
		vec4 eyeCoordPointLightPosition = view * vec4(pointLightLocation, 1.0);
		vec3 eyeCoordEyePosition = (view * vec4(eyePosition, 1.0)).xyz;
		vec3 eyeCoordVertexPosition = vpos;//(view * vec4(vpos, 1.0)).xyz;
		vec3 eyeDirection = normalize(eyeCoordEyePosition - eyeCoordVertexPosition.xyz);
		
		vec3 ka = vec3(0.25, 0.25, 0.25);
		vec3 kd = vec3(1.f);//vec3(0.4, 0.4, 0.4);
		vec3 ks = vec3(0.77, 0.77, 0.77);
		float shiny = 0.6;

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
		float rFactor = dot(norm, pointLightDirection);
		float diffuse = max(0.0, rFactor);
		vec3 Id_p = kd * pointLightColor * diffuse;

		// Specular calculation
		vec3 r = reflect(-pointLightDirection, norm);
		vec3 Is_p = ks * max(0.0, pow(dot(r, eyeDirection), shiny * 128)) * pointLightColor;

		vec3 pLightIntensity = Id_p; //+Ia_p+Is_p;
		vec3 LightIntensity = pLightIntensity + globalAmbient;
		
		Cf = min(Cf * LightIntensity, vec3(1.0));
	}
	else if (ray_func == 3) { // FRONT-TO-BACK COMPOSITION
		for (float i = step_size; i < 1.0; i += step_size) {
			raysamp = texture(tf, texture(volume_texture, raypos).x);
			ci = raysamp.rgb * step_size;
			Cf += alpha * ci;
			alpha *= (1 - raysamp.a * step_size);
			if (alpha <= 0.0) {
				break;
			}
			raypos += (ray_dir * step_size);
		}
	}
	else {
		Cf = vec4(1.f).rgb;
	}


	FragColor = vec4(Cf, 1.0);
}