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

#include "polar.h"
//include shader wrapper C++ class
#include "..\shared\recursiveSphereBuilder_ColorNormals.h"
#include  "..\shared\shaderWrapper.h"

// +rw images
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Custom headers
#include "cube.h"
#include "texture.h"
#include "controls.h"
#include "buffer.h"

// === OpenGL API Error-Handler Macro
GLenum g_glErr;
#define GL_CHK_ERR(fn,str) fn; g_glErr = glGetError(); if(GL_NO_ERROR != g_glErr) {printf("<" #str "> GL ERROR OCCURRED: %d\n",g_glErr); }
// === END MACRO

extern int g_num_verts;

// screen dimensions for application window
const GLuint SCR_WIDTH = 1000;
const GLuint SCR_HEIGHT = 1000;

vertatt* cube_data_facet_normals = (vertatt*)malloc(sizeof(vertatt) * 36);
vertatt* cube_data_vertex_normals = (vertatt*)malloc(sizeof(vertatt) * 36);
vertatt* sphere_vertex_normals = 0;
vertatt* sphere_facet_normals = 0;

glm::vec3 testpoint(-0.288, 0.166, -0.9428);
glm::vec3 testpoint2(0.38268, 0.53340, -0.7543);

glm::vec3 polartest = cartesianToPolarPoint(testpoint);
glm::vec3 polartest2 = cartesianToPolarPoint(testpoint2);

void generate_objects()
{
	genSphere(5, 0, &sphere_facet_normals);
	//genSphere(3, 1, &sphere_vertex_normals);
	build_cube(cube_data_facet_normals, can_cube_verts_cols, false);
	build_cube(cube_data_vertex_normals, can_cube_verts_cols, true);

	// Create a vertex array object
	glGenVertexArrays(1, &g_vao);
	glBindVertexArray(g_vao);

	init_buffer(&sphere_facet_vbo, sphere_facet_normals, g_num_verts);
	//init_buffer(&sphere_vertex_vbo, sphere_vertex_normals, NUM_VERTS);
	init_buffer(&cube_facet_vbo, cube_data_facet_normals, 36);
	init_buffer(&cube_vertex_vbo, cube_data_vertex_normals, 36);

	glBindVertexArray(0);
}

void draw_cube(bool useVertexNormals) {
	if (useVertexNormals) {
		glBindBuffer(GL_ARRAY_BUFFER, cube_vertex_vbo);
	}
	else {
		glBindBuffer(GL_ARRAY_BUFFER, cube_facet_vbo);
	}

	reset_ptrs();
	for (int i = 0; i < 6; i++) {
		glActiveTexture(GL_TEXTURE0+i);
		glBindTexture(GL_TEXTURE_2D, g_mytex[i]);
		glDrawArrays(GL_TRIANGLES, (i * 6), ((i + 1) * 6));
	}
}

void draw_sphere(bool useVertexNormals) {
	if (useVertexNormals) {
		glBindBuffer(GL_ARRAY_BUFFER, sphere_vertex_vbo);
	}
	else {
		glBindBuffer(GL_ARRAY_BUFFER, sphere_facet_vbo);
	}
	reset_ptrs();
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, g_mytex[2]);
	glDrawArrays(GL_TRIANGLES, 0, g_num_verts); // draw the points
}

int main(int argc, char** argv)
{

	int screenwidth = SCR_WIDTH;
	int screenheight = SCR_HEIGHT;
	int step = 1;

	if (argc != 2)
	{
		printf("%d", argc);
		printf("USAGE: <Program-name>.exe ARG1 ARG2 ARG3 ARG4\n");
		printf("INPUT ARG1 : Demo Homework Step (integer 1, 2, or 3)\n");
		exit(EXIT_SUCCESS);
	}
	else {
		step = atoi(argv[1]);

		if (step < 1 || step > 3) {
			printf("Invalid argument\n");
			printf("USAGE: <Program-name>.exe ARG1 ARG2 ARG3 ARG4\n");
			printf("INPUT ARG1 : Demo Homework Step (integer 1, 2, or 3)\n");
			exit(EXIT_SUCCESS);
		}
		else if (step == 3) {
			screenwidth = 100;
			screenheight = 100;
		}
	}
		

	GLFWwindow* window;
	if (!glfwInit())
		exit(EXIT_FAILURE);

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(screenwidth, screenheight, "Win22 SciVis HW4", NULL, NULL);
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
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	g_flat_shader = new CShader("..\\shaders\\vertFlatShaderTex.glsl", "..\\shaders\\fragFlatShaderTex.glsl"); // basic flat shader
	g_gouraud_shader = new CShader("..\\shaders\\vertFlatShaderTex.glsl", "..\\shaders\\fragFlatShaderTex.glsl"); //  Gouraud-model vertex polygon shaders 
	g_phong_shader = new CShader("..\\shaders\\vertPhongShadeUPL.glsl", "..\\shaders\\fragPhongShadeUPL.glsl"); // Phong-model fragment polygon shaders 

	g_PID = (*g_flat_shader).getProgram();
	(*g_flat_shader).use();
	g_current_shader = g_flat_shader;
	generate_objects();  // either shaderWrapper is OK as long as the IN var locations are IDENTICAL!
	g_PID = (*g_current_shader).getProgram();

	load_textures();

	// debug info
	fprintf(stderr, "<main> NUM_VERTS = %d, Shader PID = %d\n", g_num_verts, g_PID);

	glPointSize(10);

	GLuint fragCount = 0;

	// render loop
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		glClearColor(1.f, 1.f, 1.f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); 

		glBindVertexArray(g_vao);
		set_uniforms();
		if (step == 3) {
			init_ssbo(fragCount);
			init_texture_buffer();
			init_atomic_buffer();
		}

		if (step != 3) { // spin models
			glm::mat4 transform(1.f);
			transform = glm::rotate(transform, glm::pi<GLfloat>() / 200, glm::normalize(glm::vec3(0, 1, 1)));
			g_model = transform * g_model;
		}
		
		if (step == 2) {
			draw_sphere(g_useVertexNormals);
		} 
		
		if (step != 2) {
			draw_cube(g_useVertexNormals);
		}
		
		if (step == 3) {
			read_texture_buffer();

			if (fragCount != 0) {
				read_ssbo();
			}
			fragCount = read_atomic_buffer();
		}

		glBindVertexArray(0);
		glFlush();

		glfwSwapBuffers(window);
	}
	glfwTerminate();
	return 0;
}