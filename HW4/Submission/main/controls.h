#pragma once

float g_rotate = 0;
const float dphi = glm::radians(10.0f);
const float dr = 0.5;

bool bOrthoView = true;
bool g_activeLightIsPoint = true; // Active light toggle: true = point light, false = directional light
bool g_pointLightIsOn = true; // light on/off
bool g_directionalLightIsOn = true; // light on/off
bool g_useVertexNormals = false;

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

glm::vec3 g_eyePosPolar(5.0f, glm::pi<float>() / 2, 0.f);
glm::vec3 g_eyePosCartesian(polarToCartesianPoint(g_eyePosPolar));

int g_shaderprog = 0;
float g_shininess = 100;

// Model, view, project matrices

glm::mat4 g_model(1.0f);
glm::mat4 g_view = glm::lookAt(g_eyePosCartesian, glm::vec3(0.0f), glm::vec3(0.f, 0.f, 1.f));
glm::mat4 g_proj = glm::perspective<GLfloat>(glm::radians(90.f), 1, 1, 7);

glm::mat4 g_test = g_proj * g_view;
glm::mat3 g_normalTransform = glm::inverseTranspose(glm::mat3(g_view * g_model));

// Lighting matrices
glm::vec3 g_ambient(0.2f); // Ambient lighting rgba factor


// VBOs
GLuint sphere_facet_vbo, cube_facet_vbo, sphere_vertex_vbo, cube_vertex_vbo = 0;
GLuint g_vao;
CShader* g_current_shader = 0;
CShader* g_flat_shader, * g_gouraud_shader, * g_phong_shader = 0;

// Load & compile/link shaders and use the resulting shader program
GLuint g_PID;

// GLFW Callback function
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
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