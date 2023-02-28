// Basic OpenGL Application template
// 'boilerplate' code for Host OpenGL Application(s) for Win2023 SciVis

// main GL helper libraries
#include <glew.h>
#include <glfw3.h>

////#include GLM GL Math header library
#include <glm.hpp>

//include shader wrapper C++ class
#include  <shaderWrapper.h>

// Define a helpful macro for handling offsets into GL buffer objects
#define BUFFER_OFFSET( offset )   ((GLvoid*) (offset))

// define GL render window size
const GLuint SCR_WIDTH = 1000;
const GLuint SCR_HEIGHT = 1000;

// Define simple triangle as 3-vertex array variable, with additional RGB color attribute for each vertex (AoS layout approach)
float simple3DTriVerts_pos_col[] = {
	// position (x,y,z), color (r,g,b) - right-handed-orientation looking from +z axis, CCW winding order
	// x, y, z, r, g, b
	// 
	// triangle vertices half size of clip coordinates range
	//-0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f,
	//0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f,
	//0.0f,  0.5f, 0.0f, 0.0f, 0.0f, 1.0f

	// triangle vertices full size of clip coordinates range
	-1.f, -1.f, -0.5f, 1.0f, 0.0f, 0.0f,
	1.f, -1.f, -0.5f, 0.0f, 1.0f, 0.0f,
	0.0f,  1.f, -0.5f, 0.0f, 0.0f, 1.0f
};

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
	glBufferData(GL_ARRAY_BUFFER, sizeof(simple3DTriVerts_pos_col), simple3DTriVerts_pos_col, GL_STATIC_DRAW);

	// Initialize the vertex position attribute dynamically from the vertex shader variable name
	GLuint loc = glGetAttribLocation(myShaderWrap.getProgram(), "vPosition");
	glEnableVertexAttribArray(loc);
	glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0); // use interleaved stride

	GLuint clr = glGetAttribLocation(myShaderWrap.getProgram(), "vColor");
	glEnableVertexAttribArray(clr);
	glVertexAttribPointer(clr, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float))); // interleaved stride & offset

	//fprintf(stderr, "vPosition location = %d, vColor location = %d\n",loc,clr);

	glBindVertexArray(0); // unbind VAO
	return myShaderWrap.getProgram();
}

// Define main( ) entry point function
// - should contain GLFW and GLEW initialization steps
// - call init( ) function
// - enter main render loop and do OpenGL drawing
int main(int argc, char** argv)
{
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

		glBindVertexArray(vao); // since we only have a single VAO there's no need to bind it every time, but we'll do so to keep things a bit more organized
		glDrawArrays(GL_TRIANGLES, 0, 3); // draw the desired primitives
		glBindVertexArray(0);
		glFlush();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}
	glfwTerminate();
	return 0;
}
