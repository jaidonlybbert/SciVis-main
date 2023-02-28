#include <stdlib.h>
#include <stdio.h>
#include <tchar.h>
#include <iostream>

#include <glew.h>
#include <glfw3.h>

////#include GLM GL Math header library
#include <glm.hpp>
#include <.\gtc\matrix_transform.hpp>
#include <.\gtc/type_ptr.hpp>
#include <./gtc/constants.hpp>

//include shader wrapper C++ class
#include "..\shared\recursiveSphereBuilder_ColorNormals.h"
#include  "..\shared\shaderWrapper.h"

// screen dimensions for application window
const GLuint SCR_WIDTH = 1200;
const GLuint SCR_HEIGHT = 1200;

float g_rotate = 0;
const float dphi = glm::radians(10.0f);
const float dr = 0.5;

bool bOrthoView = true;
bool g_activeLightIsPoint = true; // Active light toggle: true = point light, false = directional light
bool g_pointLightIsOn = true; // light on/off
bool g_directionalLightIsOn = true; // light on/off
bool g_useVertexNormals = false;

int g_shaderprog = 0;
float g_shininess = 100;

glm::vec3 cartesianToPolarPoint(glm::vec3 cartesian);
glm::vec3 polarToCartesianPoint(glm::vec3 polar);

// Model, view, project matrices
glm::vec3 g_eyePosPolar(5.0f, glm::pi<float>() / 2, 0.f);
glm::vec3 g_eyePosCartesian(polarToCartesianPoint(g_eyePosPolar));
glm::mat4 g_model(1.0f);
glm::mat4 g_view = glm::lookAt(g_eyePosCartesian, glm::vec3(0.0f), glm::vec3(0.f, 0.f, 1.f));
glm::mat4 g_proj = glm::perspective<GLfloat>(glm::radians(90.f), 1, 1, 7);
glm::mat3 g_normalTransform = glm::inverseTranspose(glm::mat3(g_view * g_model));

// Lighting matrices
glm::vec3 g_ambient(0.2f); // Ambient lighting rgba factor
// Polar coordinates of light sources (r, theta, phi)
// Allow movement around hemisphere above the sphere
// 0 < r < inf
// 0 < theta < pi
// 0 < phi < pi
glm::vec3 g_directionalLightPolarCoords(5.f, glm::pi<GLfloat>() / 4, glm::pi<GLfloat>() / 4);
glm::vec3 g_pointLightPolarCoords(5.f, glm::pi<GLfloat>() / 2, 0);
glm::vec3 g_pointLightCartesian(polarToCartesianPoint(g_pointLightPolarCoords));
// Direction and color
glm::vec3 g_directionalLightDirection(glm::normalize(polarToCartesianPoint(g_directionalLightPolarCoords)));
glm::vec3 g_directionalLightColor(0.5f);
glm::vec3 g_pointLightColor(0.5f);

// VBOs
GLuint sphere_facet_vbo, cube_facet_vbo, sphere_vertex_vbo, cube_vertex_vbo = 0;
GLuint g_vao;
CShader* g_current_shader = 0;
CShader* g_flat_shader, *g_gouraud_shader, *g_phong_shader = 0;

// Load & compile/link shaders and use the resulting shader program
GLuint g_PID;


void init2();

float can_cube_verts_cols[] = {
	//+Z, Red
	-1.0f, -1.0f, 1.0f,	1.0, 0.0, 0.0,// v0
	1.0f, -1.0f, 1.0f,	1.0, 0.0, 0.0,// v1
	1.0f, 1.0f, 1.0f,	1.0, 0.0, 0.0,// v2  (MAX)

	-1.0f, -1.0f, 1.0f,	1.0, 0.0, 0.0,// v0
	1.0f, 1.0f, 1.0f,	1.0, 0.0, 0.0,// v2  (MAX)
	-1.0f, 1.0f, 1.0f,	1.0, 0.0, 0.0,// v3
	//+X, Green
	1.0f, -1.0f, 1.0f,	0.0, 1.0, 0.0,// v1
	1.0f, -1.0f, -1.0f,	0.0, 1.0, 0.0,// v4
	1.0f, 1.0f, -1.0f,	0.0, 1.0, 0.0,// v7

	1.0f, -1.0f, 1.0f,	0.0, 1.0, 0.0,// v1
	1.0f, 1.0f, -1.0f,	0.0, 1.0, 0.0,// v7
	1.0f, 1.0f, 1.0f,	0.0, 1.0, 0.0,// v2  (MAX)
	//+Y, Blue
	-1.0f, 1.0f, 1.0f,	0.0, 0.0, 1.0,// v3
	1.0f, 1.0f, 1.0f,	0.0, 0.0, 1.0,// v2  (MAX)
	1.0f, 1.0f, -1.0f,	0.0, 0.0, 1.0,// v7

	-1.0f, 1.0f, 1.0f,	0.0, 0.0, 1.0,// v3
	1.0f, 1.0f, -1.0f,	0.0, 0.0, 1.0,// v7
	-1.0f, 1.0f, -1.0f,	0.0, 0.0, 1.0,// v6
	//-Z, yellow
	1.0f, -1.0f, -1.0f,	1.0, 1.0, 0.0,// v4
	-1.0f, -1.0f, -1.0f,1.0, 1.0, 0.0,// v5 (min)
	-1.0f, 1.0f, -1.0f,	1.0, 1.0, 0.0,// v6

	1.0f, -1.0f, -1.0f,	1.0, 1.0, 0.0,// v4
	-1.0f, 1.0f, -1.0f,	1.0, 1.0, 0.0,// v6
	1.0f, 1.0f, -1.0f,	1.0, 1.0, 0.0,// v7
	//-X, Purple
	-1.0f, -1.0f, -1.0f,1.0, 0.0, 1.0,// v5 (min)
	-1.0f, -1.0f, 1.0f,	1.0, 0.0, 1.0,// v0
	-1.0f, 1.0f, 1.0f,	1.0, 0.0, 1.0,// v3

	-1.0f, -1.0f, -1.0f,1.0, 0.0, 1.0,// v5 (min)
	-1.0f, 1.0f, 1.0f,	1.0, 0.0, 1.0,// v3
	-1.0f, 1.0f, -1.0f,	1.0, 0.0, 1.0,// v6

	//-Y, light-blue
	-1.0f, -1.0f, 1.0f,0.0, 1.0, 1.0,// v0
	-1.0f, -1.0f, -1.0f,0.0, 1.0, 1.0,// v5 (min)
	1.0f, -1.0f, -1.0f,	0.0, 1.0, 1.0,// v4

	-1.0f, -1.0f, 1.0f,	0.0, 1.0, 1.0,// v0
	1.0f, -1.0f, -1.0f,	0.0, 1.0, 1.0,// v4
	1.0f, -1.0f, 1.0f,	0.0, 1.0, 1.0// v1
};

vertatt* cube_data_facet_normals = (vertatt*)malloc(sizeof(vertatt) * 36);
vertatt* cube_data_vertex_normals = (vertatt*)malloc(sizeof(vertatt) * 36);
vertatt* sphere_vertex_normals = 0;
vertatt* sphere_facet_normals = 0;

void build_cube(vertatt* attr, float* cube, bool useVertexNormals) {
	int face_count = 6;
	int vert_count = 36;
	int cube_size = vert_count * 6;
	glm::vec3 facetNormal;

	for (int i = 0; i < vert_count; i++) {
		attr[i].vertex = point3(cube[i * 6 + 0], cube[i * 6 + 1], cube[i * 6 + 2]);
		attr[i].color = point4(cube[i * 6 + 3], cube[i * 6 + 4], cube[i * 6 + 5], 1.0f);
	}

	for (int i = 0; i < vert_count; i++) {
		if (useVertexNormals) { // use vertex normals
			attr[i].normal = point3(attr[i].vertex - glm::vec3(0.0f));
		}
		else if (i % 3 == 0) { // use facet normals
			glm::vec3 a = attr[i].vertex;
			glm::vec3 b = attr[i + 1].vertex;
			glm::vec3 c = attr[i + 2].vertex;
			facetNormal = glm::normalize(glm::cross((a - b), (a - c)));
			for (int k = 0; k < 3; k++) {
				attr[i + k].normal = facetNormal;
			}
		}
		if (i % 6 == 0) {
			for (int k = 0; k < 6; k++) {
				attr[i + k].faceID = i % 6;
			}
		}
	}

	for (int i = 0; i < vert_count; i++) {
		attr[i].vertex.y += 2.5; // Translate cube by +1 in y direction
	}
}

glm::vec3 cartesianToPolarPoint(glm::vec3 cartesian) {
	// Expected cartesian coordinates of form (x, y, z)

	// Convention: 
	// r (0 to inf) = radius
	// theta (0 to 180) = (+z to -z)
	// phi (0 to 360) = (+x to +x)
	float r = glm::sqrt(cartesian.x * cartesian.x + cartesian.y * cartesian.y + cartesian.z * cartesian.z);
	float theta = glm::atan(glm::sqrt(cartesian.x * cartesian.x + cartesian.y * cartesian.y) / cartesian.z);
	float phi = glm::atan(cartesian.y / cartesian.x);

	return glm::vec3(r, theta, phi);

	//vector transformation matrix
	//glm::mat3 cartesianToPolar(glm::vec3(glm::sin(theta) * glm::cos(phi), glm::sin(theta) * glm::sin(phi), glm::cos(theta)),
	//	glm::vec3(glm::cos(theta) * glm::cos(phi), glm::cos(theta) * glm::sin(phi), -glm::sin(theta)),
	//	glm::vec3(-glm::sin(phi), glm::cos(phi), 0.0f));
}

glm::vec3 polarToCartesianPoint(glm::vec3 polar) {
	// Expected polar coordinates of form (r, theta, phi)

	// Convention: 
	// r (0 to inf) = radius
	// theta (0 to 180) = (+z to -z)
	// phi (0 to 360) = (+x to +x)

	float r = polar[0];
	float theta = polar[1];
	float phi = polar[2];

	glm::vec3 cartesian(0);
	cartesian.x = r * glm::sin(theta) * glm::cos(phi);
	cartesian.y = r * glm::sin(theta) * glm::sin(phi);
	cartesian.z = r * glm::cos(theta);

	return cartesian;
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action == GLFW_PRESS)
	{
		switch (key) {
		case GLFW_KEY_O:
			bOrthoView = true;  // use ORTHO view
			g_proj = glm::ortho<GLfloat>(-1, 1, -1, 1, 1, 3);
			break;
		case GLFW_KEY_P:
			bOrthoView = false;  // use PERSPECTIVE view
			g_proj = glm::perspective<GLfloat>(30, 1, 1, 3);
			break;
		case GLFW_KEY_F:
			g_shaderprog = ++g_shaderprog % 3; // constrain to 0, 1, 2 and toggle thru them (for the different shader sets: flat, gouraud, phong)
			if (0 == g_shaderprog)
			{
				g_current_shader = g_flat_shader;
				g_useVertexNormals = false;
			}
			else if (1 == g_shaderprog)
			{
				g_current_shader = g_gouraud_shader;
				g_useVertexNormals = true;
			}
			else
			{
				g_current_shader = g_phong_shader;
				g_useVertexNormals = true;
			}
			g_PID = (*g_current_shader).getProgram();
			(*g_current_shader).use();
			break;
		case GLFW_KEY_ESCAPE:
			glfwSetWindowShouldClose(window, true);
			break;
		case GLFW_KEY_LEFT:
			if (g_activeLightIsPoint) {
				if (g_pointLightPolarCoords[2] < dphi) {
					g_pointLightPolarCoords[2] = (g_pointLightPolarCoords[2] + glm::pi<float>() * 2) - dphi;
				}
				else {
					g_pointLightPolarCoords[2] -= dphi;
				}
				
				g_pointLightCartesian = polarToCartesianPoint(g_pointLightPolarCoords);
				printf("Point light location: R: %f, EL: %f, AZ: %f\n", g_pointLightPolarCoords.x, g_pointLightPolarCoords.y, g_pointLightPolarCoords.z);
			}
			else {
				if (g_directionalLightPolarCoords[2] < dphi) {
					g_directionalLightPolarCoords[2] = (g_directionalLightPolarCoords[2] + glm::pi<float>() * 2) - dphi;
				}
				else {
					g_directionalLightPolarCoords[2] -= dphi;
				}
				printf("Directional light location: R: %f, EL: %f, AZ: %f\n", g_directionalLightPolarCoords.x, g_directionalLightPolarCoords.y, g_directionalLightPolarCoords.z);
			}
			break;
		case GLFW_KEY_RIGHT:
			if (g_activeLightIsPoint) {
				if (g_pointLightPolarCoords[2] > (glm::pi<float>() * 2) - dphi) {
					g_pointLightPolarCoords[2] = (g_pointLightPolarCoords[2] - glm::pi<float>() * 2) + dphi;
				}
				else {
					g_pointLightPolarCoords[2] += dphi;
				}
				g_pointLightCartesian = polarToCartesianPoint(g_pointLightPolarCoords);
				printf("Point light location: R: %f, EL: %f, AZ: %f\n", g_pointLightPolarCoords.x, g_pointLightPolarCoords.y, g_pointLightPolarCoords.z);
			}
			else {
				if (g_directionalLightPolarCoords[2] > (glm::pi<float>() * 2) - dphi) {
					g_directionalLightPolarCoords[2] = (g_directionalLightPolarCoords[2] - glm::pi<float>() * 2) + dphi;
				}
				else {
					g_directionalLightPolarCoords[2] += dphi;
				}
				printf("Directional light location: R: %f, EL: %f, AZ: %f\n", g_directionalLightPolarCoords.x, g_directionalLightPolarCoords.y, g_directionalLightPolarCoords.z);
			}
			break;
		case GLFW_KEY_DOWN:
			if (g_activeLightIsPoint) {
				if (g_pointLightPolarCoords[1] > (glm::pi<float>() / 2 - dphi)) {
					printf("EL limit reached (90 deg)\n");
				}
				else {
					g_pointLightPolarCoords[1] += dphi;
				}
				g_pointLightCartesian = polarToCartesianPoint(g_pointLightPolarCoords);
				printf("Point light location: R: %f, EL: %f, AZ: %f\n", g_pointLightPolarCoords.x, g_pointLightPolarCoords.y, g_pointLightPolarCoords.z);
			}
			else {
				if (g_directionalLightPolarCoords[1] > (glm::pi<float>() / 2 - dphi)) {
					printf("EL limit reached (90 deg)\n");
				}
				else {
					g_directionalLightPolarCoords[1] += dphi;
				}
				printf("Directional light location: R: %f, EL: %f, AZ: %f\n", g_directionalLightPolarCoords.x, g_directionalLightPolarCoords.y, g_directionalLightPolarCoords.z);
			}
			break;
		case GLFW_KEY_UP:
			if (g_activeLightIsPoint) {
				if (g_pointLightPolarCoords[1] < dphi) {
					printf("EL limit reached (0 deg)\n");
				}
				else {
					g_pointLightPolarCoords[1] -= dphi;
				}
				g_pointLightCartesian = polarToCartesianPoint(g_pointLightPolarCoords);
				printf("Point light location: R: %f, EL: %f, AZ: %f\n", g_pointLightPolarCoords.x, g_pointLightPolarCoords.y, g_pointLightPolarCoords.z);
			}
			else {
				if (g_directionalLightPolarCoords[1] < dphi) {
					printf("EL limit reached (0 deg)\n");
				}
				else {
					g_directionalLightPolarCoords[1] -= dphi;
				}
				printf("Directional light location: R: %f, EL: %f, AZ: %f\n", g_directionalLightPolarCoords.x, g_directionalLightPolarCoords.y, g_directionalLightPolarCoords.z);
			}
			break;
		case GLFW_KEY_L:
			// Toggle active light
			g_activeLightIsPoint = !g_activeLightIsPoint;
			if (g_activeLightIsPoint) {
				printf("Active light toggled => Point Light is active\n");
			}
			else {
				printf("Active light toggled => Directional Light is active\n");
			}
			break;

		case GLFW_KEY_T:
			// Toggle light on/off
			if (g_activeLightIsPoint) {
				g_pointLightIsOn = !g_pointLightIsOn;
				if (g_pointLightIsOn) {
					printf("Point Light turned on\n");
					g_pointLightColor = glm::vec3(0.5);
				}
				else {
					printf("Point Light turned off\n");
					g_pointLightColor = glm::vec3(0.0);
				}
				
			}
			else {
				g_directionalLightIsOn = !g_directionalLightIsOn;
				if (g_directionalLightIsOn) {
					printf("Directional Light turned on\n");
					g_directionalLightColor = glm::vec3(0.5);
				}
				else {
					printf("Directional Light turned off\n");
					g_directionalLightColor = glm::vec3(0.0);
				}
				
			}
			break;
		case GLFW_KEY_A:
			if (g_eyePosPolar[2] < -(glm::pi<float>() / 2) + dphi) {
				printf("Reached camera AZ limit (-90 deg)\n");
			}
			else {
				g_eyePosPolar[2] -= dphi;
			}

			g_eyePosCartesian = polarToCartesianPoint(g_eyePosPolar);
			g_view = glm::lookAt(g_eyePosCartesian, glm::vec3(0.0f), glm::vec3(0.f, 0.f, 1.f));
			printf("Camera location: R: %f, EL: %f, AZ: %f\n", g_eyePosPolar.x, g_eyePosPolar.y, g_eyePosPolar.z);
			break;
		case GLFW_KEY_D:
			if (g_eyePosPolar[2] > (glm::pi<float>() / 2) - dphi) {
				printf("Reached camera AZ limit (+90 deg)\n");
			}
			else {
				g_eyePosPolar[2] += dphi;
			}

			g_eyePosCartesian = polarToCartesianPoint(g_eyePosPolar);
			g_view = glm::lookAt(g_eyePosCartesian, glm::vec3(0.0f), glm::vec3(0.f, 0.f, 1.f));
			printf("Camera location: R: %f, EL: %f, AZ: %f\n", g_eyePosPolar.x, g_eyePosPolar.y, g_eyePosPolar.z);
			break;
		case GLFW_KEY_W:
			if (g_eyePosPolar[1] < dphi) {
				printf("Reached camera EL limit (0 deg)\n");
			}
			else {
				g_eyePosPolar[1] -= dphi;
			}

			g_eyePosCartesian = polarToCartesianPoint(g_eyePosPolar);
			g_view = glm::lookAt(g_eyePosCartesian, glm::vec3(0.0f), glm::vec3(0.f, 0.f, 1.f));
			printf("Camera location: R: %f, EL: %f, AZ: %f\n", g_eyePosPolar.x, g_eyePosPolar.y, g_eyePosPolar.z);
			break;
		case GLFW_KEY_S:
			if (g_eyePosPolar[1] > (glm::pi<float>() / 2) - dphi) {
				printf("Reached camera EL limit (90 deg)\n");
			}
			else {
				g_eyePosPolar[1] += dphi;
			}

			g_eyePosCartesian = polarToCartesianPoint(g_eyePosPolar);
			g_view = glm::lookAt(g_eyePosCartesian, glm::vec3(0.0f), glm::vec3(0.f, 0.f, 1.f));
			printf("Camera location: R: %f, EL: %f, AZ: %f\n", g_eyePosPolar.x, g_eyePosPolar.y, g_eyePosPolar.z);
			break;
		case GLFW_KEY_Q:
			g_eyePosPolar[0] += dr;
			g_eyePosCartesian = polarToCartesianPoint(g_eyePosPolar);
			g_view = glm::lookAt(g_eyePosCartesian, glm::vec3(0.0f), glm::vec3(0.f, 0.f, 1.f));
			printf("Camera location: R: %f, EL: %f, AZ: %f\n", g_eyePosPolar.x, g_eyePosPolar.y, g_eyePosPolar.z);
			break;
		case GLFW_KEY_E:
			if (g_eyePosPolar[0] < 1 + dr) {
				printf("Reached camera R limit (1.0)\n");
			}
			else {
				g_eyePosPolar[0] -= dr;
			}

			g_eyePosCartesian = polarToCartesianPoint(g_eyePosPolar);
			g_view = glm::lookAt(g_eyePosCartesian, glm::vec3(0.0f), glm::vec3(0.f, 0.f, 1.f));
			printf("Camera location: R: %f, EL: %f, AZ: %f\n", g_eyePosPolar.x, g_eyePosPolar.y, g_eyePosPolar.z);
			break;
		default:
			break;
		}
	}
}

// GLFW Callback function
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
}

void reset_ptrs() {
	// Initialize the vertex position attribute from the vertex shader variable name
	GLuint loc = glGetAttribLocation(g_PID, "vPosition");
	glEnableVertexAttribArray(loc);
	glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)0);

	GLuint nml = glGetAttribLocation(g_PID, "vNormal");
	glEnableVertexAttribArray(nml);
	glVertexAttribPointer(nml, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(3 * sizeof(float)));

	GLuint clr = glGetAttribLocation(g_PID, "vColor");
	glEnableVertexAttribArray(clr);
	glVertexAttribPointer(clr, 4, GL_FLOAT, GL_FALSE, 11 * sizeof(float), (void*)(6 * sizeof(float)));

	GLuint faceID = glGetAttribLocation(g_PID, "vFaceID");
	glEnableVertexAttribArray(faceID);
	glVertexAttribPointer(faceID, 1, GL_INT, GL_FALSE, 11 * sizeof(float), (void*)(10 * sizeof(float)));
}

void init_buffer(GLuint* vbo, vertatt* data, GLuint num_vertices) {
	glGenBuffers(1, vbo);
	glBindBuffer(GL_ARRAY_BUFFER, *vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertatt) * num_vertices, data, GL_STATIC_DRAW);

	reset_ptrs();
}

void init2()
{
	genSphere(nLevels, 0, &sphere_facet_normals);
	genSphere(nLevels, 1, &sphere_vertex_normals);
	build_cube(cube_data_facet_normals, can_cube_verts_cols, false);
	build_cube(cube_data_vertex_normals, can_cube_verts_cols, true);

	// Create a vertex array object
	glGenVertexArrays(1, &g_vao);
	glBindVertexArray(g_vao);

	init_buffer(&sphere_facet_vbo, sphere_facet_normals, NUM_VERTS);
	init_buffer(&sphere_vertex_vbo, sphere_vertex_normals, NUM_VERTS);
	init_buffer(&cube_facet_vbo, cube_data_facet_normals, 36);
	init_buffer(&cube_vertex_vbo, cube_data_vertex_normals, 36);

	glBindVertexArray(0);
	g_PID = (*g_current_shader).getProgram();
}

void set_uniforms() {
	glUniformMatrix4fv(glGetUniformLocation(g_PID, "model"), 1, GL_FALSE, glm::value_ptr(g_model));
	glUniformMatrix4fv(glGetUniformLocation(g_PID, "view"), 1, GL_FALSE, glm::value_ptr(g_view));
	//glUniformMatrix3fv(glGetUniformLocation(PID, "xnorm"), 1, GL_FALSE, glm::value_ptr(xnorm));
	glUniformMatrix4fv(glGetUniformLocation(g_PID, "proj"), 1, GL_FALSE, glm::value_ptr(g_proj));
	glUniform3fv(glGetUniformLocation(g_PID, "globalAmbient"), 1, glm::value_ptr(g_ambient));
	glUniform3fv(glGetUniformLocation(g_PID, "directionalLightDirection"), 1, glm::value_ptr(g_directionalLightDirection));
	glUniform3fv(glGetUniformLocation(g_PID, "directionalLightColor"), 1, glm::value_ptr(g_directionalLightColor));
	glUniformMatrix3fv(glGetUniformLocation(g_PID, "normalTransform"), 1, GL_FALSE, glm::value_ptr(g_normalTransform));
	glUniform1fv(glGetUniformLocation(g_PID, "shininess"), 1, &g_shininess);
	glUniform3fv(glGetUniformLocation(g_PID, "pointLightLocation"), 1, glm::value_ptr(g_pointLightCartesian));
	glUniform3fv(glGetUniformLocation(g_PID, "pointLightColor"), 1, glm::value_ptr(g_pointLightColor));
	glUniform3fv(glGetUniformLocation(g_PID, "eyePosition"), 1, glm::value_ptr(g_eyePosCartesian));
}

void draw_cube(bool useVertexNormals) {
	if (useVertexNormals) {
		glBindBuffer(GL_ARRAY_BUFFER, cube_vertex_vbo);
	}
	else {
		glBindBuffer(GL_ARRAY_BUFFER, cube_facet_vbo);
	}
	
	reset_ptrs();
	glDrawArrays(GL_TRIANGLES, 0, 36);
}

void draw_sphere(bool useVertexNormals) {
	if (useVertexNormals) {
		glBindBuffer(GL_ARRAY_BUFFER, sphere_vertex_vbo);
	}
	else {
		glBindBuffer(GL_ARRAY_BUFFER, sphere_facet_vbo);
	}
	reset_ptrs();
	glDrawArrays(GL_TRIANGLES, 0, NUM_VERTS); // draw the points
}

int main(int argc, char** argv)
{
	if (argc != 5)
	{
		printf("USAGE: <Program-name>.exe ARG1 ARG2 ARG3 ARG4\n");
		printf("INPUT ARG1 : set recursion depth level (integer = 1 or greater)\n");
		printf("INPUT ARG2 : 0 = GL_LINE, 1 = GL_FILL. 2 = GL_POINT\n");
		printf("INPUT ARG3 : 0 = facet normals, 1 = per-vertex normals\n");
		printf("INPUT ARG4 : 0 = directional light, 1 = point light\n");
		printf("Exiting...");
		exit(EXIT_SUCCESS);
	}
	if (argc >= 2) // INPUT ARG 1 : set recursion depth level
	{
		initMesh(atoi(argv[1]));
	}
	else
		initMesh(1);

	GLFWwindow* window;
	if (!glfwInit())
		exit(EXIT_FAILURE);

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Win22 SciVis HW3", NULL, NULL);
	if (NULL == window)
	{
		fprintf(stderr, "Failed to create GLFW window.\n");
		glfwTerminate();
		return EXIT_FAILURE;
	}
	glfwMakeContextCurrent(window);
	// hook up (register) the GLFW framebuffer callback function
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glfwSetKeyCallback(window, key_callback);

	GLenum glerr = glewInit();
	if (GLEW_OK != glerr)
	{
		fprintf(stderr, "glewInit Error: %s\n", glewGetErrorString(glerr));
	}

	//glEnable(GL_PROGRAM_POINT_SIZE); // requires setting gl_pointsize in vertex shader
	glEnable(GL_DEPTH_TEST);
	if (argc >= 3) // INPUT ARG2  : 0 = GL_LINE, 1 = GL_FILL, 2 = GL_POINT
	{
		if (0 == atoi(argv[2]))
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		else if (1 == atoi(argv[2]))
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		else
			glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
	}
	if (argc >= 4) // INPUT ARG 3 : 0 = facet normals, 1 = per-vertex normals
		g_useVertexNormal = atoi(argv[3]);  // NOTE this has to be pre-baked into the VBO attributes
	float fLightType = atof(argv[4]);  // use to control how light-type info is passed as uniform to shaders

	g_flat_shader = new CShader("..\\..\\shaders\\vertFlatShader.glsl", "..\\..\\shaders\\fragFlatShader.glsl"); // basic flat shader
	g_gouraud_shader = new CShader("..\\..\\shaders\\vertFlatShader.glsl", "..\\..\\shaders\\fragFlatShader.glsl"); //  Gouraud-model vertex polygon shaders 
	g_phong_shader = new CShader("..\\..\\shaders\\vertPhongShadeUPL.glsl", "..\\..\\shaders\\fragPhongShadeUPL.glsl"); // Phong-model fragment polygon shaders 

	g_PID = (*g_flat_shader).getProgram();
	(*g_flat_shader).use();
	g_current_shader = g_flat_shader;
	init2();  // either shaderWrapper is OK as long as the IN var locations are IDENTICAL!

	// debug info
	fprintf(stderr, "<main> NUM_VERTS = %d, Shader PID = %d\n", NUM_VERTS, g_PID);

	glPointSize(10);

	// render loop
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		glClearColor(1.f, 1.f, 1.f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // also clear the depth buffer now!

		glBindVertexArray(g_vao); // since we only have a single VAO there's no need to bind it every time, but we'll do so to keep things a bit more organized
		set_uniforms();
		draw_sphere(g_useVertexNormals);
		draw_cube(g_useVertexNormals);
		glBindVertexArray(0);
		glFlush();

		glfwSwapBuffers(window);
		
	}
	glfwTerminate();
	return 0;
}