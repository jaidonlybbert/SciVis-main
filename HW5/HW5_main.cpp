// HW5: Marching Squares, Marching Cubes, Colormapping
// Jaidon Lybbert

// core GL helper libs
#include <glew.h>
#include <glfw3.h>
#include <stdio.h>
#include <iostream>

////#include GLM GL Math header library
#include <glm.hpp>
#include ".\gtc\matrix_transform.hpp"
#include ".\gtc\matrix_access.hpp"
#include ".\gtc\matrix_inverse.hpp"

//include shader wrapper C++ class
#include  <shaderWrapper.h>
#include "../shared/DDSLoader.h"
#include "../shared/Loader.h"

// Define a helpful macro for handling offsets into buffer objects
#define BUFFER_OFFSET( offset )   ((GLvoid*) (offset))
// Parameter for switching between host & shader, sequential & composite
#define BOOL_HOST_TRANSFORM false
#define COMPOSITE_TRANSFORM true
// Input refers to specifying specific angles for rotation, rather than default 45 degrees
#define ENABLE_INPUT false

const GLuint SCR_WIDTH = 800;
const GLuint SCR_HEIGHT = 800;

uint8_t colormap[128];

typedef glm::vec3 point3;

struct vertatt {
	point3 vertex;
	GLfloat scalar;
};
vertatt* vData;

// Canonical Cube Model - with vertex positions (x,y,z) followed by color (r,g,b)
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

float can_cube_verts_cols_transformed[7 * 3 * 12];

// Define framebuffer callback function
// HERE
// GLFW Callback function
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
}

// Global vars
// Camera coordinates
float g_cam_x = 0.0;
float g_cam_y = 0.0;
float g_cam_z = 1.0;
// Vectors for view matrix
glm::vec3 g_eye_point(g_cam_x, g_cam_y, g_cam_z);
glm::vec3 g_look_at_point(0.0, 0.0, 0.0);
glm::vec3 g_up_vector(0.0, 1.0, 0.0);
// View matrix
glm::mat4 g_viewMTX = glm::lookAt(g_eye_point, g_look_at_point, g_up_vector);
// Model matrix initialized as identity
glm::mat4 g_modelMTX(1.0f);
// Projection matrix initialized as identity
glm::mat4 g_projMTX(1.0f);
// Enums
GLenum gl_polygon_mode = GL_FILL;
GLuint g_vao;
GLint g_ProgramID;
bool g_perspective_toggle = false;

// Applies C = PVM matrix to cube
void h_transform_cube_composite() {
	glm::mat4 g_compositeMTX(1.0f);
	g_compositeMTX = g_projMTX * g_viewMTX * g_modelMTX;
	// View transformation
	for (int i = 0; i < 36; i++) { // Iterate over vertices
		glm::vec4 temp_cube(can_cube_verts_cols[i * 6], can_cube_verts_cols[i * 6 + 1], can_cube_verts_cols[i * 6 + 2], 1.0);
		temp_cube = g_compositeMTX * temp_cube;

		// Copy transformed vertex data to transformed cube array
		for (int j = 0; j < 4; j++) {
			can_cube_verts_cols_transformed[i * 7 + j] = temp_cube[j];
		}

		// Copy color data from old cube array to transformed cube array
		for (int k = 4; k < 7; k++) {
			can_cube_verts_cols_transformed[i * 7 + k] = can_cube_verts_cols[i * 6 + k - 1];
		}
	}
}

// Applies MVP transforms to cube
void h_transform_cube_sequential() {
	// View transformation
	for (int i = 0; i < 36; i++) { // Iterate over vertices
		glm::vec4 temp_cube(can_cube_verts_cols[i * 6], can_cube_verts_cols[i * 6 + 1], can_cube_verts_cols[i * 6 + 2], 1.0);
		temp_cube = g_modelMTX * temp_cube;
		temp_cube = g_viewMTX * temp_cube;
		temp_cube = g_projMTX * temp_cube;

		// Copy transformed vertex data to transformed cube array
		for (int j = 0; j < 4; j++) {
			can_cube_verts_cols_transformed[i * 7 + j] = temp_cube[j];
		}

		// Copy color data from old cube array to transformed cube array
		for (int k = 4; k < 7; k++) {
			can_cube_verts_cols_transformed[i * 7 + k] = can_cube_verts_cols[i * 6 + k - 1];
		}
	}
}

void update_buffer(GLuint* vao) {
	// Create a vertex array object
	glGenVertexArrays(1, vao);
	glBindVertexArray(*vao);

	// Create and initialize a vertex buffer object using separate SoA buffer
	GLuint vbo;
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);

	glBufferData(GL_ARRAY_BUFFER, sizeof(vData), &vData, GL_STATIC_DRAW);

	// Initialize the vertex position attribute dynamically from the vertex shader variable name
	GLuint loc = glGetAttribLocation(g_ProgramID, "vPosition");
	glEnableVertexAttribArray(loc);
	glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0); // use interleaved stride

	GLuint clr = glGetAttribLocation(g_ProgramID, "vScalar");
	glEnableVertexAttribArray(clr);
	glVertexAttribPointer(clr, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(3 * sizeof(float))); // interleaved stride & offset

	glBindVertexArray(0); // unbind
}

// Define init( ) function 
// HERE
// Interleaved AoS Buffer method
void init1(GLuint* vao)
{
	CShader myShaderWrap("..\\shaders\\vshaderHw2_MVP.glsl", "..\\shaders\\fshaderEx2.glsl");

	// Transform cube before data transfer to GPU if host transformation is selected
	if (BOOL_HOST_TRANSFORM) {
		// Load & compile/link shaders and use the resulting shader program
		myShaderWrap = CShader("..\\shaders\\vshaderEx2.glsl", "..\\shaders\\fshaderEx2.glsl");
	}
	else {
		if (COMPOSITE_TRANSFORM) {
			myShaderWrap = CShader("..\\shaders\\vshaderHw2_N.glsl", "..\\shaders\\fshaderEx2.glsl");
		}
	}

	g_ProgramID = myShaderWrap.getProgram();

	update_buffer(vao);

	myShaderWrap.use();
}

// Keyboard callback
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	glm::mat4 transform(1.f);
	switch (key)
	{
	case GLFW_KEY_ESCAPE:
		if (action == GLFW_PRESS) {
			glfwSetWindowShouldClose(window, true);
			printf("KEY: ESCAPE PRESSED => EXIT");
		}
		break;
	case GLFW_KEY_W:
		if (action == GLFW_PRESS) {
			if (gl_polygon_mode == GL_FILL) {
				printf("KEY: W PRESSED => TOGGLE POLYGON MODE TO LINE");
				gl_polygon_mode = GL_LINE;
			}
			else {
				printf("KEY: W PRESSED => TOGGLE POLYGON MODE TO FILL");
				gl_polygon_mode = GL_FILL;
			}
		}
		break;
	case GLFW_KEY_B:
		if (action == GLFW_PRESS) {
			g_modelMTX = glm::scale(g_modelMTX, glm::highp_vec3(2.0));
			printf("KEY: B PRESSED => SCALE MODEL 2.0x");
		}
		break;
	case GLFW_KEY_S:
		if (action == GLFW_PRESS) {
			g_modelMTX = glm::scale(g_modelMTX, glm::highp_vec3(0.5));
			printf("KEY: S PRESSED => SCALE MODEL 0.5x");
		}
		break;
	case GLFW_KEY_X:
		if (action == GLFW_PRESS) {
			float degrees = 45;
			if (ENABLE_INPUT) {
				std::cout << "Input degrees to rotate: ";
				std::cin >> degrees;
			}
			transform = glm::rotate(transform, glm::radians(degrees), glm::vec3(1, 0, 0));
			g_modelMTX = transform * g_modelMTX;
			printf("KEY: X PRESSED => ROTATE ABOUT X 45DEG");
		}
		break;
	case GLFW_KEY_Y:
		if (action == GLFW_PRESS) {
			transform = glm::rotate(transform, glm::radians(45.0f), glm::vec3(0, 1, 0));
			g_modelMTX = transform * g_modelMTX;
			printf("KEY: Y PRESSED => ROTATE ABOUT Y 45DEG");
		}
		break;
	case GLFW_KEY_Z:
		if (action == GLFW_PRESS) {
			transform = glm::rotate(transform, glm::radians(45.0f), glm::vec3(0, 0, 1));
			g_modelMTX = transform * g_modelMTX;
			printf("KEY: Z PRESSED => ROTATE ABOUT Z 45DEG");
		}
		break;
	case GLFW_KEY_N:
		if (action == GLFW_PRESS) {
			g_eye_point.z -= 0.25;
			g_viewMTX = glm::lookAt(g_eye_point, g_look_at_point, g_up_vector);
			printf("KEY: N PRESSED => EYE.Z - 0.25\n");
			printf("Camera Position: (%.2f, %.2f, %.2f)", g_eye_point.x, g_eye_point.y, g_eye_point.z);
		}
		break;
	case GLFW_KEY_F:
		if (action == GLFW_PRESS) {
			g_eye_point.z += 0.25;
			g_viewMTX = glm::lookAt(g_eye_point, g_look_at_point, g_up_vector);
			printf("KEY: F PRESSED => EYE.Z + 0.25\n");
			printf("Camera Position: (%.2f, %.2f, %.2f)", g_eye_point.x, g_eye_point.y, g_eye_point.z);
		}
		break;
	case GLFW_KEY_LEFT:
		if (action == GLFW_PRESS) {
			g_eye_point.x -= 1;
			g_viewMTX = glm::lookAt(g_eye_point, g_look_at_point, g_up_vector);
			printf("KEY: LEFT PRESSED => EYE.X - 1\n");
			printf("Camera Position: (%.2f, %.2f, %.2f)", g_eye_point.x, g_eye_point.y, g_eye_point.z);
		}
		break;
	case GLFW_KEY_RIGHT:
		if (action == GLFW_PRESS) {
			g_eye_point.x += 1;
			g_viewMTX = glm::lookAt(g_eye_point, g_look_at_point, g_up_vector);
			printf("KEY: RIGHT PRESSED => EYE.X + 1\n");
			printf("Camera Position: (%.2f, %.2f, %.2f)", g_eye_point.x, g_eye_point.y, g_eye_point.z);
		}
		break;
	case GLFW_KEY_UP:
		if (action == GLFW_PRESS) {
			g_eye_point.y += 1;
			g_viewMTX = glm::lookAt(g_eye_point, g_look_at_point, g_up_vector);
			printf("KEY: UP PRESSED => EYE.Y + 1\n");
			printf("Camera Position: (%.2f, %.2f, %.2f)", g_eye_point.x, g_eye_point.y, g_eye_point.z);
		}
		break;
	case GLFW_KEY_DOWN:
		if (action == GLFW_PRESS) {
			g_eye_point.y -= 1;
			g_viewMTX = glm::lookAt(g_eye_point, g_look_at_point, g_up_vector);
			printf("KEY: DOWN PRESSED => EYE.Y - 1\n");
			printf("Camera Position: (%.2f, %.2f, %.2f)", g_eye_point.x, g_eye_point.y, g_eye_point.z);
		}
		break;
	case GLFW_KEY_V:
		if (action == GLFW_PRESS) {
			g_perspective_toggle = !g_perspective_toggle;
			g_eye_point.z = 10;
			g_eye_point.y = 0;
			g_eye_point.x = 0;
			g_viewMTX = glm::lookAt(g_eye_point, g_look_at_point, g_up_vector);
			if (g_perspective_toggle) {
				printf("KEY: V PRESSED => TOGGLE TO PERSPECTIVE VIEW\n");
				g_projMTX = glm::perspective((GLfloat)glm::radians(60.0f), (GLfloat)1.0, (GLfloat)(8), (GLfloat)(12));
				printf("Camera Position: (%.2f, %.2f, %.2f)", g_eye_point.x, g_eye_point.y, g_eye_point.z);
			}
			else {
				printf("KEY: V PRESSED => TOGGLE TO ORTHOGRAPHIC VIEW\n");
				g_projMTX = glm::ortho(-2.0f, 2.0f, -2.0f, 2.0f, 8.0f, 12.0f);
				printf("Camera Position: (%.2f, %.2f, %.2f)", g_eye_point.x, g_eye_point.y, g_eye_point.z);
			}
		}
		break;
	}

	printf("\n");

	if (BOOL_HOST_TRANSFORM) {
		update_buffer(&g_vao);
	}
}




void loadRaw() {
	DDSLoader* ddsLoad = new DDSLoader();

	char strRawVolData[] = "./Data/CT-Foot_256x256x256_8bit.raw";
	unsigned int bytes = 256 * 256 * 256;
	uint8_t* pVoldata = ddsLoad->readRAWfile(strRawVolData, &bytes);
	// allows using 3D indexing to access the volume data grid
	// ptrVol[slice][row][col] !
	uint8_t(*ptrVol)[256][256] = (uint8_t(*)[256][256])pVoldata;

	uint8_t min = 0xFF;
	uint8_t max = 0;
	for (int row = 0; row < 256; row++) {
		for (int col = 0; col < 256; col++) {
			uint8_t tmp = ptrVol[128][row][col];
			if (tmp < min) {
				min = tmp;
			}
			else if (tmp > max) {
				max = tmp;
			}
		}
	}

	vData = (vertatt*)malloc(256 * 256 * sizeof(vertatt));

	for (int row = 0; row < 256; row++) {
		for (int col = 0; col < 256; col++) {
			GLfloat scalar = (GLfloat)(ptrVol[128][row][col] - min) / (GLfloat)(max - min); // normalized value 0.0-1.0
			point3 vertex = point3((GLfloat)col, (GLfloat)row, (GLfloat)0);
			int vertex_idx = (row * 256 + col);
			vData[vertex_idx].scalar = scalar;
			vData[vertex_idx].vertex = vertex;
		}
	}

	GLuint mytex[1];
	glGenTextures(1, mytex);
	glBindTextureUnit(0, mytex[0]);
	glBindTexture(GL_TEXTURE_1D, mytex[0]);

	
	for (uint8_t i = 0; i < 128; i++) {
		colormap[i] = i * 2;
	}

	glTexImage1D(GL_TEXTURE_1D, 0, GL_R8UI, 128, 0,
											GL_RED_INTEGER, GL_UNSIGNED_BYTE, colormap);
}

int main(int argc, char** argv)
{

	loadRaw();

	GLFWwindow* window;  // encapsulates both window and context
	if (!glfwInit())
		exit(EXIT_FAILURE);

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "HW5", NULL, NULL);
	if (NULL == window)
	{
		fprintf(stderr, "Failed to create GLFW window.\n");
		glfwTerminate();
		return EXIT_FAILURE;
	}
	glfwMakeContextCurrent(window);
	// hook up (register) the GLFW framebuffer and keyboard callback functions
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	// TODO: set keyboard callback handler here
	glfwSetKeyCallback(window, key_callback);

	GLenum glerr = glewInit();
	if (GLEW_OK != glerr)
	{
		fprintf(stderr, "glewInit Error: %s\n", glewGetErrorString(glerr));
	}

	glEnable(GL_DEPTH_TEST);
	glClipControl(GL_LOWER_LEFT, GL_NEGATIVE_ONE_TO_ONE); // = just explicitly use the DEFAULTS!

	init1(&g_vao);

	// main render loop
	while (!glfwWindowShouldClose(window))
	{
		glClearColor(0.0f, 0.4f, 0.6f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glPolygonMode(GL_FRONT_AND_BACK, gl_polygon_mode); // TODO: moved into render loop since interactive now.

		if (!BOOL_HOST_TRANSFORM) {
			if (COMPOSITE_TRANSFORM) {
				glm::mat4 nMTX(1.0f);
				nMTX = g_projMTX * g_viewMTX * g_modelMTX * nMTX;
				GLuint N_loc = glGetUniformLocation(g_ProgramID, "n_matrix");
				glUniformMatrix4fv(N_loc, (GLsizei)1, (GLboolean)false, (const GLfloat*)&nMTX);
			}
			else {
				// TODO: get uniform locations & set uniforms in shader program and pass the model/view/proj matrices to shader, if desired
				GLuint M_loc = glGetUniformLocation(g_ProgramID, "m_matrix");
				GLuint V_loc = glGetUniformLocation(g_ProgramID, "v_matrix");
				GLuint P_loc = glGetUniformLocation(g_ProgramID, "p_matrix");
				//printf("PID: %d\nM_loc: %d\n\n", g_ProgramID, M_loc);

				glUniformMatrix4fv(M_loc, (GLsizei)1, (GLboolean)false, (const GLfloat*)&g_modelMTX);
				glUniformMatrix4fv(V_loc, (GLsizei)1, (GLboolean)false, (const GLfloat*)&g_viewMTX);
				glUniformMatrix4fv(P_loc, (GLsizei)1, (GLboolean)false, (const GLfloat*)&g_projMTX);
			}
		}

		glBindVertexArray(g_vao); // since we only have a single VAO there's no need to (un)bind it every time, but we'll do so to demo good habits
		glDrawArrays(GL_TRIANGLES, 0, 36); // draw the points
		glBindVertexArray(0);
		glFlush();

		glfwSwapBuffers(window);

		// TODO: add function to check for input events (keyboard, mouse, etc)
		glfwPollEvents();
	}

	glfwTerminate();
	return 0;
}
