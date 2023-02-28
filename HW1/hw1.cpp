// Basic OpenGL Application template
// 'boilerplate' code for Host OpenGL Application(s) for Win2023 SciVis

// main GL helper libraries
#include <glew.h>
#include <glfw3.h>

////#include GLM GL Math header library
#include <glm.hpp>
#include <gtc/constants.hpp>

//include shader wrapper C++ class
#include  <shaderWrapper.h>

// Define a helpful macro for handling offsets into GL buffer objects
#define BUFFER_OFFSET( offset )   ((GLvoid*) (offset))

// define GL render window size
const GLuint SCR_WIDTH = 1000;
const GLuint SCR_HEIGHT = 1000;

struct color_rgb {
	float r;
	float g;
	float b;
};

struct position_xyz {
	float x;
	float y;
	float z;
};

struct cylinder {
	int numberOfVertices;
	float radius;
	position_xyz* vertices;
	color_rgb* colors;
} cylinder1;

void create_cylinder(int numberOfEdges, float radius, cylinder* cyl, float height) {
	/*
	* Generates cylinder centered on the z-axis
	*/
	cyl->numberOfVertices = numberOfEdges * 2;
	cyl->radius = radius;

	cyl->vertices = (position_xyz*)malloc(cyl->numberOfVertices * sizeof(position_xyz));
	cyl->colors = (color_rgb*)malloc(cyl->numberOfVertices * sizeof(color_rgb));

	for (int i = 0; i < cyl->numberOfVertices; i+=2) {
		double theta = i / (float)numberOfEdges * glm::pi<double>();
		cyl->vertices[i].x = radius * glm::cos(theta);
		cyl->vertices[i].y = radius * glm::sin(theta);
		cyl->vertices[i].z = 0;
		cyl->vertices[i + 1].x = cyl->vertices[i].x / 2;
		cyl->vertices[i + 1].y = cyl->vertices[i].y / 2;
		cyl->vertices[i + 1].z = height;
		cyl->colors[i].r = 1.0;
		cyl->colors[i].g = 0.0;
		cyl->colors[i].b = 0.0;
		cyl->colors[i + 1].r = 0.0;
		cyl->colors[i + 1].g = 0.0;
		cyl->colors[i + 1].b = 1.0;
	}
}


// Define framebuffer callback function
// GLFW Callback function
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
}

// Define init( ) function 
// using interleaved AoS Buffer approach for vertex data
GLuint init1(GLuint* vao)
{
	// Load & compile/link shaders and use the resulting shader program
	CShader myShaderWrap("..\\..\\shaders\\vshaderEx1.glsl", "..\\..\\shaders\\fshaderEx1.glsl");
	myShaderWrap.use();

	// Create a vertex array object
	glGenVertexArrays(1, vao);
	glBindVertexArray(*vao);

	// Create and initialize a vertex buffer object
	GLuint vbo;
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, cylinder1.numberOfVertices * sizeof(position_xyz) * 2, NULL, GL_STATIC_DRAW);
	glBufferSubData(GL_ARRAY_BUFFER, 0, cylinder1.numberOfVertices * sizeof(position_xyz), cylinder1.vertices);
	glBufferSubData(GL_ARRAY_BUFFER, cylinder1.numberOfVertices * sizeof(position_xyz), cylinder1.numberOfVertices * sizeof(color_rgb), cylinder1.colors);

	// Initialize the vertex position attribute dynamically from the vertex shader variable name
	GLuint loc = glGetAttribLocation(myShaderWrap.getProgram(), "vPosition");
	glEnableVertexAttribArray(loc);
	glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, sizeof(position_xyz), (void*)0);

	GLuint clr = glGetAttribLocation(myShaderWrap.getProgram(), "vColor");
	glEnableVertexAttribArray(clr);
	glVertexAttribPointer(clr, 3, GL_FLOAT, GL_FALSE, sizeof(color_rgb), (void*)(cylinder1.numberOfVertices * sizeof(position_xyz)));

	fprintf(stderr, "vPosition location = %d, vColor location = %d\n",loc,clr);

	glBindVertexArray(0); // unbind VAO
	return myShaderWrap.getProgram();
}

// Define main( ) entry point function
// - should contain GLFW and GLEW initialization steps
// - call init( ) function
// - enter main render loop and do OpenGL drawing
int main(int argc, char** argv)
{
	int N = 10;
	create_cylinder(N, 1.0, &cylinder1, -0.5);

	GLFWwindow* window;  // encapsulates both window and context
	if (!glfwInit())
		exit(EXIT_FAILURE);

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Hello GL GPUniverse - Ex1", NULL, NULL);
	if (NULL == window)
	{
		fprintf(stderr, "Failed to create GLFW window.\n");
		glfwTerminate();
		return EXIT_FAILURE;
	}
	glfwMakeContextCurrent(window);
	// hook up (register) the GLFW framebuffer callback function
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	GLenum glerr = glewInit();
	if (GLEW_OK != glerr)
	{
		fprintf(stderr, "glewInit Error: %s\n", glewGetErrorString(glerr));
	}

	glEnable(GL_DEPTH_TEST);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	glClipControl(GL_LOWER_LEFT, GL_NEGATIVE_ONE_TO_ONE); // = just use the DEFAULTS!

	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);

	GLuint vao;
	GLuint PID = init1(&vao);

	// main render loop
	while (!glfwWindowShouldClose(window))
	{
		glClearColor(0.0f, 0.4f, 0.6f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // also clear the depth buffer now!

		GLuint topIndices[10];
		GLuint bottomIndices[10];
		for (int i = 0; i < 20; i++) {
			if (i % 2 == 0) {
				bottomIndices[i / 2] = i;
			}
			else {
				topIndices[i / 2] = i;
			}
		}

		GLuint sideIndices[22] = { 1, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 18};

		glBindVertexArray(vao); // since we only have a single VAO there's no need to bind it every time, but we'll do so to keep things a bit more organized
		
		glDrawElements(GL_TRIANGLE_FAN, 10, GL_UNSIGNED_INT, bottomIndices);
		glDrawElements(GL_TRIANGLE_FAN, 10, GL_UNSIGNED_INT, topIndices);
		glDrawElements(GL_TRIANGLE_STRIP, 22, GL_UNSIGNED_INT, sideIndices); // draw the desired primitives
		

		glBindVertexArray(0);
		glFlush();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}
	glfwTerminate();
	return 0;
}
