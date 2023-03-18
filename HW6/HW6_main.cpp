// HW6: DVR - Ray Casting
// Jaidon Lybbert

// Algorithm selection
#define SQUARES_OR_CUBES 1  // 0 - SQUARES | 1 - CUBES <<< Overidden by RAYMARCHING
#define RAYMARCHING 1       // 1 - Run raymarching alg. <<< Overrides SQUARES_OR_CUBES when RAYMARCHING is 1

// Marching squares specific
#define SLICE 100
#define ISO_VAL_DEFAULT 0.5

// Marching cubes specific
#define HOST_OR_GPU_TEX 1   // normal vector 0 - HOST | 1 - GPU

// Marching rays specific
#define RAY_FUNC (GLint)3        // 0 - MIP, 1 - XRAY, 2 - ISOSURFACE, 3 - FRONT-TO-BACK COMPOSITING
#define RAY_STEPS (GLfloat)200.0 // Number of steps for ray to take through the volume
#define RAY_START (GLfloat)0.0   // Offset the ray starting position
#define RAY_END   (GLfloat)1.0   // End ray early
#define DATASET 2                // 0 - foot, 1 - engine, 2 - tooth, 3 - spheres, 4 - head

// core GL helper libs
#include <glew.h>
#include <glfw3.h>
#include <stdio.h>
#include <iostream>
#include <fstream>

////#include GLM GL Math header library
#include <glm.hpp>
#include ".\gtc\matrix_transform.hpp"
#include ".\gtc\matrix_access.hpp"
#include ".\gtc\matrix_inverse.hpp"
#include <.\gtc/type_ptr.hpp>

//include shader wrapper C++ class
#include  <shaderWrapper.h>
#include "../shared/DDSLoader.h"
#include "../shared/Loader.h"
#include "../shared/MarchingSquaresCubes_DataTables.h"
#include "../shared/polar.h"
#include <windows.h>
#include "profileapi.h"


/* //////////////////////////////////
 * HW 6 PROCEDURE
 * 1. Implement DVR (parallel rays cast orthogonally)
 *		- Store volume dataset in 3D texture (ref. L8 S21)
 *		- Use post-classification transfer function - interpolated values in fshader input to transfer func f : s -> rgba
 *      - Ray casting - front to back recursive compositing alg. (ref. L7 S23, L8 S18, L8 S19 & S22)
 *		- Number of Rays = viewport width x height
 *		- For each ray define quad parallel to view plane (ref. L8 S22)
 * 2. Allow user to switch ray functions: maximum intensity projection (MIP), Xray, and iso-surface (L7 S23, L8 S18)
 * 3. Apply blending using (A) channel for transparency
 *		- Automatic blending by opengl in fragment shader
 * 4. Support text-file format for user input transfer function f : Scalar -> {R, G, B, A}
 *		- Loaded from file into custom struct/array to be passed to shaders or 1D texture
 *		- Format as:
 *		- N // number of transfer function point lines
 *		- ISOVALUE R G B A
 *
 * Testing
 * 1. Use "test spheres" volume data
 *		- Should see concentric spheres of multiple colors
 *		- Histogram the sphere data to find where scalar values transition
 *		  - Spherical distribution of values where (ds/dr, ds/dphi, ds/dtheta) peaks are transitions
 * 
 * 
*////////////////////////////////////////

// Define a helpful macro for handling offsets into buffer objects
#define BUFFER_OFFSET( offset )   ((GLvoid*) (offset))
// Parameter for switching between host & shader, sequential & composite
#define BOOL_HOST_TRANSFORM false
#define COMPOSITE_TRANSFORM true
// Input refers to specifying specific angles for rotation, rather than default 45 degrees
#define ENABLE_INPUT true

const GLuint SCR_WIDTH = 800;
const GLuint SCR_HEIGHT = 800;

unsigned char colormap[384];

typedef glm::vec3 point3;

struct vertatt {
	point3 vertex;
	GLfloat scalar;
};
vertatt* vData;
vertatt* vIsoline;

int g_num_verts;
int g_mesh_size;
int g_isoline_size;

// Global vars
// Camera coordinates
glm::vec3 g_eyePosPolar(1.0f, 0.f, 0.f);
glm::vec3 g_eyePosCartesian(polarToCartesianPoint(g_eyePosPolar));
// Vectors for view matrix
glm::vec3 g_look_at_point(0.0, 0.0, 0.0);
glm::vec3 g_up_vector(0.0, 1.0, 0.0);
// View matrix
glm::mat4 g_viewMTX = glm::lookAt(g_eyePosCartesian, g_look_at_point, g_up_vector);
// Model matrix initialized as identity
glm::mat4 g_modelMTX(1.0f);

// Projection matrix initialized as identity
glm::mat4 g_projMTX = glm::ortho<GLfloat>(-0.5, 0.5, -0.5, 0.5, -1, 3);
// Normal transform
glm::mat3 g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));

glm::vec3 g_ambient(0.2f);
glm::vec3 g_pointLightColor(1.0f);
float g_shininess = 100;

glm::vec3 g_pointLightPolarCoords(1.f, glm::pi<float>(), 3 * glm::pi<float>() / 2);
glm::vec3 g_pointLightCartesian(polarToCartesianPoint(g_pointLightPolarCoords));

// Enums
GLenum gl_polygon_mode = GL_FILL;
GLuint g_vao;
GLint g_ProgramID;
bool g_perspective_toggle = false;

GLuint mytex;

// Timing
LARGE_INTEGER StartingTime, EndingTime, ElapsedMicroseconds;
LARGE_INTEGER Frequency;

// Marching Squares & Marching Cubes buffer objects
GLuint ms_vao;
GLuint ms_trimesh_vbo;
GLuint ms_isoline_vbo;
GLuint mc_isomesh_vbo;
GLuint mc_normal_texbuf;

// Raymarching buffer objects
GLuint rm_vao;
GLuint rm_surrogate_plane_vbo;
GLuint rm_volume_data_texbuf;
GLuint rm_transfer_func_texbuf;

struct line {
	point3 a;
	GLfloat color_a;
	point3 b;
	GLfloat color_b;
};

struct isoline {
	unsigned int size; // bytes
	line* lines;
};

struct triangle {
	point3 a;
	GLfloat sample_a;
	point3 b;
	GLfloat sample_b;
	point3 c;
	GLfloat sample_c;
};

struct triangle_verts {
	glm::vec3 a, b, c;
};

struct trimesh_verts {
	unsigned int size; //bytes
	triangle_verts* triangles;
};

struct trimesh {
	unsigned int size; // bytes
	triangle* triangles;
};

struct mc_triangle {
	point3 a;
	glm::vec3 normal_a;
	point3 b;
	glm::vec3 normal_b;
	point3 c;
	glm::vec3 normal_c;
};

struct mc_trimesh {
	unsigned int size; // bytes
	mc_triangle* triangles;
};

struct cell2d {
	/*
	* Cells are made up of 4 points stored in memory
	*/
	GLfloat sample_a;
	GLfloat sample_b;
	GLfloat sample_c;
	GLfloat sample_d;
	point3* vertex_a;
	point3* vertex_b;
	point3* vertex_c;
	point3* vertex_d;
};

struct cell3d {
	/*
	* Cells are made up of 8 points
	*/
	GLfloat scalars[8];
	point3* vertices[8];
};

struct cell3dWithGrad {
	cell3d cell;
	glm::vec3* normals[8];
};

struct dim {
	// Describes dimensions of data in memory
	unsigned int z; // slowest changing index
	unsigned int y; // 2nd slowest changing index
	unsigned int x; // fastest changing index
	unsigned int bytes; // number of bytes
};

class Plane {
public:
	glm::vec2 dim;
	glm::vec2 subdivisions;
	glm::vec3 normal, up, position;

	Plane(glm::vec2 dim, glm::vec2 subdivisions, glm::vec3 normal, glm::vec3 up, glm::vec3 position) {
		/*
		* Constructs a plane with specified dimensions and orientation
		*/
		this->dim = dim; // dimensions of the plane in either direction
		this->subdivisions = subdivisions; // subdivisions in each dimension of the plane (0 means one big cell, 1 is split in half, etc.)
		this->normal = normal; // direction of the normal vector of the plane
		this->up = up; // direction of 'up' when viewing from direction of normal - in world coordinates
		this->position = position; // bottom left corner
	}

	trimesh getColoredMesh(glm::vec3 color) {
		;
	}

	trimesh_verts getUncoloredMesh() {
		/*
		* Returns vertex array for a triangularized uncolored plane
		*/
		trimesh_verts mesh;
		mesh.size = (this->subdivisions.r + 1) * (this->subdivisions.s + 1) * 2 * sizeof(triangle_verts);
		mesh.triangles = (triangle_verts*)malloc(mesh.size);

		glm::vec3 r, s; // Stepping vectors pointing in the 'right' and 'up' directions when viewing the plane from the direction of the plane's normal vector
		r = -glm::normalize(glm::cross(this->normal, this->up)) * dim.r / (subdivisions.r + 1);
		s = glm::normalize(this->up) * dim.s / (subdivisions.s + 1);

		// Iterate over cells, and construct mesh starting from bottom left corner
		int row_stride = 2 * ((int)this->subdivisions.r + 1);
		int col_stride = 2;
		for (int row = 0; row < this->subdivisions.s + 1; row++) {
			for (int col = 0; col < this->subdivisions.r + 1; col++) {
				glm::vec3 left_corner = this->position + ((float)col * r) + ((float)row * s);

				mesh.triangles[row * row_stride + col * col_stride].a = left_corner;
				mesh.triangles[row * row_stride + col * col_stride].b = left_corner + r;
				mesh.triangles[row * row_stride + col * col_stride].c = left_corner + r + s;

				mesh.triangles[row * row_stride + col * col_stride + 1].a = left_corner;
				mesh.triangles[row * row_stride + col * col_stride + 1].b = left_corner + r + s;
				mesh.triangles[row * row_stride + col * col_stride + 1].c = left_corner + s;
			}
		}

		return mesh;
	}


};

class RawFile {
public:
	const char* filepath;
	dim dim;

	RawFile(const char* filepath, unsigned int depth, unsigned int height, unsigned int width) {
		this->dim.z = depth;
		this->dim.y = height;
		this->dim.x = width;
		this->filepath = filepath;
	}
};

class TransferFunction {
public:
	struct point {
		unsigned int scalar;
		glm::vec4 color;
	};

	point* points;
	glm::vec4 texture[256];
	unsigned int points_length;
	float s_max, s_min;
	unsigned int tex_length;

	TransferFunction(const char* filepath) {
		/*
		* Loads transfer function from a file
		* 
		* File format as follows:
		*	First line contains number of transfer function points
		*	All other lines are groups of 5 floats (Scalar, R, G, B, A)
		* 
		* Example
		* 11
		* 0 0 0 0 0
		* 30 0.3 0.25 0.05 0.1
		* 31 0.31 0.0 0.1 0.1
		* 35 0.4 0.0 0.1 0.65
		* 40 0.44 0.0 0.12 0.15
		* 55 0.5 0.5 0.3 0.17
		* 60 0.95 0.9 0.35 0.85
		* 65 0.55 0.5 0.4 0.2
		* 199 0.8 0.78 0.7 0.22
		* 200 0.8 0.78 0.7 0.95
		* 255 1 1 1 1
		*/
		{
			this->tex_length = 256;

			std::ifstream my_file;
			my_file.open(filepath, std::ios::in);
			if (!my_file) {
				std::cout << "File not created!";
				exit(1);
			}

			float a, b, c, d;

			my_file >> this->points_length;

			points = (point*)malloc(this->points_length * sizeof(point));

			// Parse points, and record max & min scalar values
			this->s_min = 255;
			this->s_max = 0;
			char newline;
			for (int i = 0; i < this->points_length; i++) {
				my_file >> points[i].scalar >> points[i].color.r >> points[i].color.g >> 
											   points[i].color.b >> points[i].color.a;
				if (points[i].scalar < this->s_min) {
					this->s_min = points[i].scalar;
				}
				if (points[i].scalar > this->s_max) {
					this->s_max = points[i].scalar;
				}
			}

			my_file.close();
		}

		create_texture();
	}

private:
	void create_texture() {
		/*
		* Generates a texture representing the transfer function f : {s} -> {r, g, b, a}
		* 
		* An array of 255 rgba values is sent to the texture unit for color lookups in the fragment shader
		*/

		int point_iterator = 0;

		assert(this->points[0].scalar == 0);
		assert(this->points[this->points_length - 1].scalar == 255);

		for (int i = 0; i < 256; i++) {
			if (this->points[point_iterator].scalar == i) {
				this->texture[i] = this->points[point_iterator].color;
				point_iterator++;
			}
			else { // interpolate
				this->texture[i] = this->points[point_iterator - 1].color + 
					(float)(i - this->points[point_iterator - 1].scalar) *
					(this->points[point_iterator].color - this->points[point_iterator - 1].color) /
					(float)(this->points[point_iterator].scalar - this->points[point_iterator - 1].scalar);
			}
			
		}
	}
};

class UniformGrid {
public:
	/*
	* Dataset consists of points, cells, samples, and basis functions
	*
	* Points are 3D coordinates stored in row-major
	*
	* Cells are groups of pointers to Points (4 for 2D cells, 8 for 3D cells)
	*
	* Basis functions are implemented by OpenGL
	*/
	dim pointDim;
	dim sampleDim;
	dim cellDim;
	cell2d* cells2d;           // Array of 2D cells (marching squares)
	cell3d* cells3d;		   // Array of 3D cells (marching cubes)
	point3* points;            // Array of points
	GLfloat* samples;          // Array of samples for each point sample_i = f(point_i)
	glm::vec3* normals;        // Array of grid normal vectors (normalized)

	UniformGrid(RawFile* fhand) {
		this->pointDim.z = fhand->dim.z;
		this->pointDim.y = fhand->dim.y;
		this->pointDim.x = fhand->dim.x;

		this->sampleDim.z = fhand->dim.z;
		this->sampleDim.y = fhand->dim.y;
		this->sampleDim.x = fhand->dim.x;

		this->cellDim.z = fhand->dim.z - 1;
		this->cellDim.y = fhand->dim.y - 1;
		this->cellDim.x = fhand->dim.x - 1;

		this->pointDim.bytes = this->pointDim.z * this->pointDim.y * this->pointDim.x * sizeof(point3);
		this->sampleDim.bytes = this->sampleDim.z * this->sampleDim.y * this->sampleDim.x * sizeof(GLfloat);
		this->cellDim.bytes = (this->pointDim.z - 1) * (this->pointDim.y - 1) * (this->pointDim.x - 1) * sizeof(cell2d);

		// Loads points & samples from file
		loadRaw(fhand);
		// Create cell array
		generate2DCellSlice(SLICE);
		// Calculate normals
		computeGridNormals();
	}

	void generateTriMesh(trimesh* mesh, unsigned int slice) {
		/*
		* Triangulated mesh of one slice of the data
		*
		* Vertices only: 2 triangles per cell
		*/

		int cell_count = this->cellDim.x * this->cellDim.y;
		mesh->size = cell_count * 2 * sizeof(triangle);
		mesh->triangles = (triangle*)malloc(mesh->size);
		assert(mesh->triangles != NULL);

		int triangle_idx = 0;
		for (int i = 0; i < cell_count; i++) {
			triangle_idx = i * 2;
			assert(triangle_idx + 1 < cell_count * 2);
			mesh->triangles[triangle_idx].a = *this->cells2d[i].vertex_a;
			mesh->triangles[triangle_idx].b = *this->cells2d[i].vertex_c;
			mesh->triangles[triangle_idx].c = *this->cells2d[i].vertex_d;

			mesh->triangles[triangle_idx + 1].a = *this->cells2d[i].vertex_a;
			mesh->triangles[triangle_idx + 1].b = *this->cells2d[i].vertex_b;
			mesh->triangles[triangle_idx + 1].c = *this->cells2d[i].vertex_c;

			mesh->triangles[triangle_idx].sample_a = this->cells2d[i].sample_a;
			mesh->triangles[triangle_idx].sample_b = this->cells2d[i].sample_c;
			mesh->triangles[triangle_idx].sample_c = this->cells2d[i].sample_d;

			mesh->triangles[triangle_idx + 1].sample_a = this->cells2d[i].sample_a;
			mesh->triangles[triangle_idx + 1].sample_b = this->cells2d[i].sample_b;
			mesh->triangles[triangle_idx + 1].sample_c = this->cells2d[i].sample_c;
		}
	}

	void MarchSquares(isoline* line_mesh, unsigned int slice, GLfloat isovalue) {
		// Allocate oversised array for iso line mesh (resized later)
		line_mesh->size = this->cellDim.x * this->cellDim.y * 2 * sizeof(line);
		line_mesh->lines = (line*)malloc(line_mesh->size);

		int isolineLineCount = 0;
		for (int row = 0; row < this->cellDim.y; row++) {
			for (int col = 0; col < this->cellDim.x; col++) {
				int cell_idx = row * this->cellDim.x + col;

				cell2d c = this->cells2d[cell_idx];

				uint8_t vFlag = 0;

				if (c.sample_a >= isovalue) {
					vFlag |= 0x1;
				}
				if (c.sample_b >= isovalue) {
					vFlag |= 0x2;
				}
				if (c.sample_c >= isovalue) {
					vFlag |= 0x4;
				}
				if (c.sample_d >= isovalue) {
					vFlag |= 0x8;
				}

				uint8_t eFlag = ms_aiRectEdgeFlags[vFlag];
				point3 eInterp[4];
				GLfloat alpha = 0;

				if (eFlag && 0x1) {
					alpha = (c.sample_b - isovalue) / (c.sample_b - c.sample_a);
					eInterp[0] = *c.vertex_a * alpha + *c.vertex_b * (1 - alpha);
				}
				if (eFlag && 0x2) {
					alpha = (c.sample_c - isovalue) / (c.sample_c - c.sample_b);
					eInterp[1] = *c.vertex_b * alpha + *c.vertex_c * (1 - alpha);
				}
				if (eFlag && 0x4) {
					alpha = (c.sample_d - isovalue) / (c.sample_d - c.sample_c);
					eInterp[2] = *c.vertex_c * alpha + *c.vertex_d * (1 - alpha);
				}
				if (eFlag && 0x8) {
					alpha = (c.sample_a - isovalue) / (c.sample_a - c.sample_d);
					eInterp[3] = *c.vertex_d * alpha + *c.vertex_a * (1 - alpha);
				}

				// Count line in the isoline to allocate correct memory size
				for (int i = 0; i < 6; i += 2) {
					GLint edge1 = ms_a2iLineConnectionTable[vFlag][i];
					GLint edge2 = ms_a2iLineConnectionTable[vFlag][i + 1];
					if (edge1 == -1) break;
					line l = { eInterp[edge1], -1.f, eInterp[edge2], -1.f };
					line_mesh->lines[isolineLineCount] = l;
					isolineLineCount += 1;
				}
			}
		}

		// Shrink isoline array to correct size
		line_mesh->size = isolineLineCount * sizeof(line);
		line_mesh->lines = (line*)realloc(line_mesh->lines, line_mesh->size);
	}

	void MarchCubes(mc_trimesh* isomesh, GLfloat isovalue) {
		// Allocate array for iso line mesh (resized as needed)
		isomesh->size = (unsigned int)(this->pointDim.x * this->pointDim.y * this->pointDim.z * sizeof(mc_triangle));
		isomesh->triangles = (mc_triangle*)malloc(isomesh->size);

		// Count triangles in isomesh
		cell3dWithGrad cell;
		int triangle_count = 0;
		for (int slice = 0; slice < this->pointDim.z - 1; slice++) {
			for (int row = 1; row < this->pointDim.y; row++) {
				for (int col = 0; col < this->pointDim.x - 1; col++) {
					// Get scalar values, and vertices
					get3DCellWithGradient(slice, row, col, &cell);

					// Mark vertices
					uint8_t vFlag = 0;
					for (int i = 0; i < 8; i++) {
						if (cell.cell.scalars[i] >= isovalue) {
							vFlag |= 0x1 << i;
						}
					}

					uint8_t eFlag = mc_aiCubeEdgeFlags[vFlag];
					point3 eInterp[12]; // interpolated vertices 
					point3 nInterp[12]; // interpolated normals
					GLfloat alpha = 0;

					unsigned int slice_size = (this->pointDim.y * this->pointDim.x);

					// Interpolate vertices for each edge
					for (int edge = 0; edge < 12; edge++) {
						if (eFlag && (0x1 << edge)) {
							// Get vertices and scalar values of adjacent vertices
							int v1idx = mc_a2iEdgeConnection[edge][0];
							int v2idx = mc_a2iEdgeConnection[edge][1];

							point3 v1 = *cell.cell.vertices[v1idx];
							point3 v2 = *cell.cell.vertices[v2idx];
							GLfloat s1 = cell.cell.scalars[v1idx];
							GLfloat s2 = cell.cell.scalars[v2idx];

							// Interpolate to get vertex
							alpha = (s2 - isovalue) / (s2 - s1);
							eInterp[edge] = v1 * alpha + v2 * (1 - alpha);

							// Interpolate to get normal vector
							if (HOST_OR_GPU_TEX == 0) {
								glm::vec3 n1 = *cell.normals[v1idx];
								glm::vec3 n2 = *cell.normals[v2idx];
								nInterp[edge] = n1 + (n2 - n1) * ((eInterp[edge] - v1) / (v2 - v1));

								if (v1.x == v2.x) {
									nInterp[edge].x = n1.x;
								}
								if (v1.y == v2.y) {
									nInterp[edge].y = n1.y;
								}
								if (v1.z == v2.z) {
									nInterp[edge].z = n1.z;
								}
							}
						}
						else {
							eInterp[edge] = point3(0);
						}
					}

					// Construct triangles from interpolated values
					for (int i = 0; i < 12; i += 3) {
						int edge1 = mc_a2iTriangleConnectionTable[vFlag][i];
						int edge2 = mc_a2iTriangleConnectionTable[vFlag][i + 1];
						int edge3 = mc_a2iTriangleConnectionTable[vFlag][i + 2];


						if (edge1 != -1) {
							triangle_count++;
							// If mesh memory allocation is full, expand allocation
							if (isomesh->size < triangle_count * sizeof(mc_triangle)) {
								printf("Isomesh array full: resizing...\n");
								isomesh->size *= 1.5;
								isomesh->triangles = (mc_triangle*)realloc(isomesh->triangles, isomesh->size);
							}

							mc_triangle tri;
							tri.a = eInterp[edge1];
							tri.b = eInterp[edge2];
							tri.c = eInterp[edge3];

							if (HOST_OR_GPU_TEX == 0) {
								tri.normal_a = nInterp[edge1];
								tri.normal_b = nInterp[edge2];
								tri.normal_c = nInterp[edge3];
							}

							isomesh->triangles[triangle_count - 1] = tri;
						}
					}
				}
			}
		}

		// Reduce allocation to correct size
		isomesh->size = triangle_count * sizeof(mc_triangle);
		isomesh->triangles = (mc_triangle*)realloc(isomesh->triangles, isomesh->size);
	}

	void histogram_samples() {
		
		
		// initialize histogram bins to 0
		int histogram[50];
		for (int i = 0; i < 50; i++) {
			histogram[i] = 0;
		}

		// iterate over each sample and accumulate bins
		for (int slice = 0; slice < pointDim.z; slice++) {
			for (int row = 0; row < pointDim.y; row++) {
				for (int col = 0; col < pointDim.x; col++) {
					GLfloat val = this->samples[slice * pointDim.y * pointDim.x + row * pointDim.x + col];
					if (val < 0) val = 0;
					if (val > 0.999) {
						val = 0.999;
					}
					int bin = (int)glm::floor(val * 50.f);
					if (bin < 0 || bin > 49) {
						printf("Bin %d out of bounds\n", bin);
					}
					assert(bin < 50 && bin >= 0);

					histogram[bin]++;
				}
			}
		}

		// print distribution
		printf("Histogram of scalar values---\n");
		for (int i = 0; i < 50; i++) {
			printf("Bin: %d Count: %d\n", i, histogram[i]);
		}

		// compute derivative by backwards finite-difference
		printf("Histogram gradient---\n");
		for (int i = 0; i < 50; i++) {
			int tmp1, tmp2;
			if (i == 0) {
				tmp1 = 0;
			}
			else {
				tmp1 = histogram[i - 1];
			}
			tmp2 = histogram[i];
			printf("Bin: %d Gradient: %d\n", i, tmp2 - tmp1);
		}
	}

private:
	void loadRaw(RawFile* fhand) {
		DDSLoader* ddsLoad = new DDSLoader();

		unsigned int source_bytes;
		uint8_t* rawData = ddsLoad->readRAWfile(fhand->filepath, &source_bytes);
		this->sampleDim.bytes = source_bytes * sizeof(GLfloat);
		this->points = (point3*)malloc(this->pointDim.bytes);
		this->samples = (GLfloat*)malloc(this->sampleDim.bytes);

		uint8_t min;
		uint8_t max;
		findVolumeExtrema(rawData, &min, &max);

		// Copy and normalize coordinates and sample values
		for (int slice = 0; slice < this->pointDim.z; slice++) {
			for (int row = 0; row < this->pointDim.y; row++) {
				for (int col = 0; col < this->pointDim.x; col++) {
					int idx = slice * this->pointDim.y * this->pointDim.x + row * this->pointDim.x + col;
					assert(idx < (this->sampleDim.x* this->sampleDim.y* this->sampleDim.z));
					// Normalize raw data implicit coordinates & Flip y coordinate
					this->points[idx] = point3((GLfloat)col / (this->pointDim.x - 1),
						(GLfloat)(this->pointDim.y - row - 1) / (this->pointDim.y - 1),
						(GLfloat)slice / (this->pointDim.z - 1));
					// Normalize sample values
					this->samples[idx] = (GLfloat)(rawData[idx] - min) / (GLfloat)(max - min); // normalized value 0.0-1.0;
				}
			}
		}
	}

	void findSliceExtrema(unsigned int slice, uint8_t* rawData, uint8_t* min, uint8_t* max) {
		/*
		* Find min and max sample values in slice
		*/
		*min = 0xFF;
		*max = 0;
		int slice_offset = slice * this->pointDim.y * this->pointDim.x;
		for (int row = 0; row < this->pointDim.y; row++) {
			for (int col = 0; col < this->pointDim.x; col++) {

				uint8_t tmp = rawData[slice_offset + row * this->pointDim.x + col];
				if (tmp < *min) {
					*min = tmp;
				}
				else if (tmp > *max) {
					*max = tmp;
				}
			}
		}
	}

	void findVolumeExtrema(uint8_t* rawData, uint8_t* min, uint8_t* max) {
		*min = 0xFF;
		*max = 0;
		int slice_offset = this->pointDim.y * this->pointDim.x;
		for (int slice = 0; slice < this->pointDim.z; slice++) {
			for (int row = 0; row < this->pointDim.y; row++) {
				for (int col = 0; col < this->pointDim.x; col++) {
					uint8_t tmp = rawData[slice * slice_offset + row * this->pointDim.x + col];
					if (tmp < *min) {
						*min = tmp;
					}
					else if (tmp > *max) {
						*max = tmp;
					}
				}
			}
		}
	}

	void generate2DCellSlice(unsigned int slice) {
		int cell_count = this->cellDim.x * this->cellDim.y;
		this->cellDim.bytes = cell_count * sizeof(cell2d);
		this->cells2d = (cell2d*)malloc(this->cellDim.bytes);

		for (int row = 1; row < this->pointDim.y; row++) {
			for (int col = 0; col < this->pointDim.x - 1; col++) {
				int cell_idx = (row - 1) * (this->pointDim.x - 1) + col;
				assert(cell_idx < cell_count);
				assert(this->cells2d != NULL);
				get2DCell(slice, row, col, &this->cells2d[cell_idx]);
			}
		}
	}

	void get2DCell(GLuint slice, GLuint row, GLuint col, cell2d* rCell) {
		/*
		* Returns a 2D cell from the given point index, where the index is of the bottom left
		* point of the cell
		*
		*  d -<- c
		*  |     |
		*  a ->- b
		*
		* Undefined for indices in the first row, or last column of points
		*/

		if (row <= 0 || row >= this->pointDim.y || col >= (this->pointDim.x - 1) || col < 0 || slice < 0 || slice >= this->pointDim.z) {
			// Invalid index
			rCell->vertex_a = NULL;
			rCell->vertex_b = NULL;
			rCell->vertex_c = NULL;
			rCell->vertex_d = NULL;

			rCell->sample_a = NULL;
			rCell->sample_b = NULL;
			rCell->sample_c = NULL;
			rCell->sample_d = NULL;
			return;
		}
		else {
			unsigned int slice_offset = (slice * this->pointDim.y * this->pointDim.x);

			rCell->vertex_a = &this->points[slice_offset + row * this->pointDim.x + col];
			rCell->vertex_b = &this->points[slice_offset + row * this->pointDim.x + col + 1];
			rCell->vertex_c = &this->points[slice_offset + (row - 1) * this->pointDim.x + (col + 1)];
			rCell->vertex_d = &this->points[slice_offset + (row - 1) * this->pointDim.x + col];

			rCell->sample_a = this->samples[slice_offset + row * this->pointDim.x + col];
			rCell->sample_b = this->samples[slice_offset + row * this->pointDim.x + col + 1];
			rCell->sample_c = this->samples[slice_offset + (row - 1) * this->pointDim.x + (col + 1)];
			rCell->sample_d = this->samples[slice_offset + (row - 1) * this->pointDim.x + col];
		}
	}

	void get3DCell(GLuint slice, GLuint row, GLuint col, cell3d* rCell) {
		/*
		* Returns a 3D cell from the given point index, where the index is of the bottom-left-front
		* point of the cell
		*
		*   7______6
		*  / |   / |
		*  3 --- 2 |
		*  | /   |/ 5
		*  0 --- 1
		*
		* Undefined for indices in the first row, or last column, or last slice of points
		*/

		if (row <= 0 || row >= this->pointDim.y || col >= (this->pointDim.x - 1) || col < 0 || slice < 0 || slice >= (this->pointDim.z - 1)) {
			// Invalid index
			for (int j = 0; j < 8; j++) { rCell->scalars[j] = 0; }
			printf("Invalid idx for 3D cell: %d, %d, %d\n", slice, row, col);
			return;
		}
		else {
			cell2d front, back;
			get2DCell(slice, row, col, &front);
			get2DCell(slice + 1, row, col, &back);

			rCell->scalars[0] = front.sample_a;
			rCell->scalars[1] = front.sample_b;
			rCell->scalars[2] = front.sample_c;
			rCell->scalars[3] = front.sample_d;
			rCell->scalars[4] = back.sample_a;
			rCell->scalars[5] = back.sample_b;
			rCell->scalars[6] = back.sample_c;
			rCell->scalars[7] = back.sample_d;

			rCell->vertices[0] = front.vertex_a;
			rCell->vertices[1] = front.vertex_b;
			rCell->vertices[2] = front.vertex_c;
			rCell->vertices[3] = front.vertex_d;
			rCell->vertices[4] = back.vertex_a;
			rCell->vertices[5] = back.vertex_b;
			rCell->vertices[6] = back.vertex_c;
			rCell->vertices[7] = back.vertex_d;
		}
	}

	void get3DCellWithGradient(GLuint slice, GLuint row, GLuint col, cell3dWithGrad* rcell) {
		/*
		* Gets 3D cell, and adds normal vector for each vertex
		*/
		int slice_stride = this->pointDim.x * this->pointDim.y;
		cell3d tmp;

		get3DCell(slice, row, col, &tmp);

		rcell->cell = tmp;

		rcell->normals[0] = &this->normals[slice * slice_stride + row * this->pointDim.x + col];
		rcell->normals[1] = &this->normals[slice * slice_stride + row * this->pointDim.x + col + 1];
		rcell->normals[2] = &this->normals[slice * slice_stride + (row - 1) * this->pointDim.x + (col + 1)];
		rcell->normals[3] = &this->normals[slice * slice_stride + (row - 1) * this->pointDim.x + col];
		rcell->normals[4] = &this->normals[(slice + 1) * slice_stride + row * this->pointDim.x + col];
		rcell->normals[5] = &this->normals[(slice + 1) * slice_stride + row * this->pointDim.x + col + 1];
		rcell->normals[6] = &this->normals[(slice + 1) * slice_stride + (row - 1) * this->pointDim.x + (col + 1)];
		rcell->normals[7] = &this->normals[(slice + 1) * slice_stride + (row - 1) * this->pointDim.x + col];
	}

	void computeGridNormals() {
		/*
		* Finite difference approximation of the gradient at each vertex in the grid
		*/

		this->normals = (glm::vec3*)malloc(this->pointDim.x * this->pointDim.y * this->pointDim.z * sizeof(glm::vec3));

		float dx = 1.f / this->pointDim.x;
		float dy = 1.f / this->pointDim.y;
		float dz = 1.f / this->pointDim.z;

		// Count triangles in isomesh
		cell3d tmp;
		glm::vec3 normal;
		int triangle_count = 0;
		int slice_stride = this->pointDim.x * this->pointDim.y;
		for (int slice = 0; slice < this->pointDim.z; slice++) {
			for (int row = 0; row < this->pointDim.y; row++) {
				for (int col = 0; col < this->pointDim.x; col++) {

					if (row > 0 && col < this->pointDim.x - 1 && slice < this->pointDim.z - 1) { // all points excluding first row & last column & last slice
						get3DCell(slice, row, col, &tmp); // active vertex is v0 in cell
						normal.x = (tmp.scalars[1] - tmp.scalars[0]) / dx;
						normal.y = (tmp.scalars[3] - tmp.scalars[0]) / dy;
						normal.z = (tmp.scalars[4] - tmp.scalars[0]) / dz;
					}
					else if (col < this->pointDim.x - 1 && slice < this->pointDim.z - 1) { // first row excluding last slice and column
						get3DCell(slice, row + 1, col, &tmp); // active vertex is v3 in cell
						normal.x = (tmp.scalars[2] - tmp.scalars[3]) / dx;
						normal.y = (tmp.scalars[3] - tmp.scalars[0]) / dy;
						normal.z = (tmp.scalars[7] - tmp.scalars[3]) / dz;
					}
					else if (slice < this->pointDim.z - 1 && row > 0) { // last column excluding last slice and first row
						get3DCell(slice, row, col - 1, &tmp); // active vertex is v1 in cell
						normal.x = (tmp.scalars[1] - tmp.scalars[0]) / dx;
						normal.y = (tmp.scalars[2] - tmp.scalars[1]) / dy;
						normal.z = (tmp.scalars[5] - tmp.scalars[1]) / dz;
					}
					else if (slice < this->pointDim.z - 1) { // last column, first row, excluding last slice
						get3DCell(slice, row + 1, col - 1, &tmp); // active vertex is v2 in cell
						normal.x = (tmp.scalars[2] - tmp.scalars[3]) / dx;
						normal.y = (tmp.scalars[2] - tmp.scalars[1]) / dy;
						normal.z = (tmp.scalars[6] - tmp.scalars[2]) / dz;
					}
					else if (row > 0 && col < this->pointDim.x - 1) { // last slice, excluding first row and last column
						get3DCell(slice - 1, row, col, &tmp); // active vertex is v4 in cell
						normal.x = (tmp.scalars[5] - tmp.scalars[4]) / dx;
						normal.y = (tmp.scalars[7] - tmp.scalars[4]) / dy;
						normal.z = (tmp.scalars[4] - tmp.scalars[0]) / dz;
					}
					else if (col < this->pointDim.x - 1) { // last slice, first row, excluding last column
						get3DCell(slice - 1, row + 1, col, &tmp); // active vertex is v7 in cell
						normal.x = (tmp.scalars[6] - tmp.scalars[7]) / dx;
						normal.y = (tmp.scalars[7] - tmp.scalars[4]) / dy;
						normal.z = (tmp.scalars[7] - tmp.scalars[3]) / dz;
					}
					else if (row > 0) { // last slice, last column, excluding first row
						get3DCell(slice - 1, row, col - 1, &tmp); // active vertex is v5 in cell
						normal.x = (tmp.scalars[5] - tmp.scalars[4]) / dx;
						normal.y = (tmp.scalars[6] - tmp.scalars[5]) / dy;
						normal.z = (tmp.scalars[5] - tmp.scalars[1]) / dz;
					}
					else { // last slice, last column, first row
						get3DCell(slice - 1, row + 1, col - 1, &tmp); // active vertex is v6 in cell
						normal.x = (tmp.scalars[6] - tmp.scalars[7]) / dx;
						normal.y = (tmp.scalars[6] - tmp.scalars[5]) / dy;
						normal.z = (tmp.scalars[6] - tmp.scalars[2]) / dz;
					}

					if (glm::length(normal) != 0) {
						normal = glm::normalize(normal);
					}

					this->normals[slice * slice_stride + row * this->pointDim.x + col] = normal;
				}
			}
		}
	}
};



class Buffer {
public:
	Buffer(trimesh* gridSlice, isoline* isoLine, mc_trimesh* isomesh) {
		glGenVertexArrays(1, &ms_vao);
		glBindVertexArray(ms_vao);

		glGenBuffers(1, &ms_trimesh_vbo);
		glGenBuffers(1, &ms_isoline_vbo);
		glGenBuffers(1, &mc_isomesh_vbo);
		

		init_trimesh(gridSlice);
		init_isomesh(isomesh);
		init_isoLine(isoLine);
	}

	Buffer(trimesh_verts* mesh) {
		glGenVertexArrays(1, &rm_vao);
		glBindVertexArray(rm_vao);
		glGenBuffers(1, &rm_surrogate_plane_vbo);
		init_trimesh_verts(mesh);
	}

	void init_normal_texture(glm::vec3* data, int depth, int height, int width) {
		glActiveTexture(GL_TEXTURE3);
		glGenTextures(1, &mc_normal_texbuf);
		glEnable(GL_TEXTURE_3D);
		glBindTextureUnit(0, mc_normal_texbuf);
		glBindTexture(GL_TEXTURE_3D, mc_normal_texbuf);
		glTexImage3D(GL_TEXTURE_3D, 0, GL_RGB32F, width, height, depth, 0, GL_RGB, GL_FLOAT, data);
		glGenerateMipmap(GL_TEXTURE_3D);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		//bool texactive = glIsTexture(mc_normal_texbuf);

		//glm::vec3* dbgImg = (glm::vec3*)malloc(256 * 256 * 256 * sizeof(glm::vec3));


		//glBindTexture(GL_TEXTURE_3D, mc_normal_texbuf);
		//glGetTexImage(GL_TEXTURE_3D, 0, GL_RGB, GL_FLOAT, dbgImg);

	}

	void init_volume_texture(GLfloat* data, int depth, int height, int width) {
		// Loads volume dataset into a 3D texture
		glActiveTexture(GL_TEXTURE0);
		glGenTextures(1, &rm_volume_data_texbuf);
		glEnable(GL_TEXTURE_3D);
		glBindTextureUnit(0, rm_volume_data_texbuf);
		glBindTexture(GL_TEXTURE_3D, rm_volume_data_texbuf);
		glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F, width, height, depth, 0, GL_RED, GL_FLOAT, data);
		glGenerateMipmap(GL_TEXTURE_3D);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		//bool texactive = glIsTexture(rm_volume_data_texbuf);

		//GLfloat* dbgImg = (GLfloat*)malloc(depth * height * width * sizeof(GLfloat));

		//glBindTexture(GL_TEXTURE_3D, rm_volume_data_texbuf);
		//glGetTexImage(GL_TEXTURE_3D, 0, GL_RED, GL_FLOAT, dbgImg);
	}

	void init_tf_texture(glm::vec4* data, unsigned int length) {
		// Loads transfer function color values into 1D texture
		glActiveTexture(GL_TEXTURE1);
		glGenTextures(1, &rm_transfer_func_texbuf);
		glEnable(GL_TEXTURE_1D);
		glBindTextureUnit(1, rm_transfer_func_texbuf);
		glBindTexture(GL_TEXTURE_1D, rm_transfer_func_texbuf);
		glTexImage1D(GL_TEXTURE_1D, 0, GL_RGBA32F, length, 0, GL_RGBA, GL_FLOAT, data);
		glGenerateMipmap(GL_TEXTURE_1D);
		glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		//bool texactive = glIsTexture(rm_transfer_func_texbuf);

		//glm::vec4* dbgImg = (glm::vec4*)malloc(length * sizeof(glm::vec4));

		//glBindTexture(GL_TEXTURE_1D, rm_transfer_func_texbuf);
		//glGetTexImage(GL_TEXTURE_1D, 0, GL_RGBA, GL_FLOAT, dbgImg);
		//int x = 0;
	}

	static void reset_trimesh_ptrs() {
		// Initialize the vertex position attribute dynamically from the vertex shader variable name
		GLuint loc = glGetAttribLocation(g_ProgramID, "vPosition");
		glEnableVertexAttribArray(loc);
		glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0); // use interleaved stride

		GLuint clr = glGetAttribLocation(g_ProgramID, "vScalar");
		glEnableVertexAttribArray(clr);
		glVertexAttribPointer(clr, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(3 * sizeof(float))); // interleaved stride & offset
	}

	static void reset_isoline_ptrs() {
		GLuint loc = glGetAttribLocation(g_ProgramID, "vPosition");
		glEnableVertexAttribArray(loc);
		glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);

		GLuint clr = glGetAttribLocation(g_ProgramID, "vScalar");
		glEnableVertexAttribArray(clr);
		glVertexAttribPointer(clr, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(3 * sizeof(float))); // interleaved stride & offset
	}

	static void reset_mc_trimesh_ptrs() {
		GLuint loc = glGetAttribLocation(g_ProgramID, "vPosition");
		glEnableVertexAttribArray(loc);
		glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);

		GLuint clr = glGetAttribLocation(g_ProgramID, "vNorm");
		glEnableVertexAttribArray(clr);
		glVertexAttribPointer(clr, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	}

	static void reset_rm_trimesh_ptrs() {
		GLuint loc = glGetAttribLocation(g_ProgramID, "vPosition");
		glEnableVertexAttribArray(loc);
		glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	}

	static void init_trimesh(trimesh* gridSlice) {
		glBindBuffer(GL_ARRAY_BUFFER, ms_trimesh_vbo);
		glBufferData(GL_ARRAY_BUFFER, gridSlice->size, gridSlice->triangles, GL_STATIC_DRAW);
	}

	static void init_isomesh(mc_trimesh* isomesh) {
		glBindBuffer(GL_ARRAY_BUFFER, mc_isomesh_vbo);
		glBufferData(GL_ARRAY_BUFFER, isomesh->size, isomesh->triangles, GL_STATIC_DRAW);
	}

	static void init_isoLine(isoline* isoLine) {
		// Initialize isoline buffer
		glBindBuffer(GL_ARRAY_BUFFER, ms_isoline_vbo);
		glBufferData(GL_ARRAY_BUFFER, isoLine->size, isoLine->lines, GL_STATIC_DRAW);
	}

	static void init_trimesh_verts(trimesh_verts* verts) {
		glBindBuffer(GL_ARRAY_BUFFER, rm_surrogate_plane_vbo);
		glBufferData(GL_ARRAY_BUFFER, verts->size, verts->triangles, GL_STATIC_DRAW);
	}
};

bool g_recalculate_isoline = false;
float g_isovalue = ISO_VAL_DEFAULT;

class App {
public:
	UniformGrid* grid;
	isoline isoLineMesh;
	trimesh gridMesh;
	mc_trimesh isomesh;
	Buffer* buffer;
	RawFile* files[5];
	TransferFunction* tf;

	GLFWwindow* window;  // encapsulates both window and context

	App() {
		// Load filenames and dimensions into RawFile objects for easy switching
		static const char foot[] = "./Data/CT-Foot_256x256x256_8bit.raw";
		static const char engine[] = "./Data/Engine-CT_256x256x256_8bit.raw";
		static const char tooth[] = "./Data/tooth_103x94x161_uint8.raw";  // width x height x depth
		static const char spheres[] = "./Data/spheresymm_vol_129x129x129_uint8.raw";
		static const char head[] = "./Data/MRI-Head_256x256x256_8bit.raw";
		this->files[0] = new RawFile(foot, 256, 256, 256);
		this->files[1] = new RawFile(engine, 256, 256, 256);
		this->files[2] = new RawFile(tooth, 161, 94, 103);
		this->files[3] = new RawFile(spheres, 129, 129, 129);
		this->files[4] = new RawFile(head, 256, 256, 256);

		// Load transfer function from file
		this->tf = new TransferFunction("./Data/TransferFuncFoot.txt");

		// Build uniform grid from the selected dataset
		grid = new UniformGrid(this->files[DATASET]);

		// Create marching squares geometry (TODO: move out of class constructor)
		grid->generateTriMesh(&gridMesh, SLICE);
		grid->MarchSquares(&isoLineMesh, SLICE, g_isovalue);

		// Create marching cubes geometry (TODO: move out of class constructor)
		grid->MarchCubes(&isomesh, g_isovalue);

		// GLFW initialize window
		init_window();

		glEnable(GL_DEPTH_TEST);
		glClipControl(GL_LOWER_LEFT, GL_NEGATIVE_ONE_TO_ONE);

		// Create Buffer object to load mesh data into vbos
		this->buffer = new Buffer(&gridMesh, &isoLineMesh, &isomesh);

		// Bind 3D normal texture to texture object
		this->buffer->init_normal_texture(grid->normals, grid->pointDim.z, grid->pointDim.y, grid->pointDim.x);
	}

	int init_window() {

		if (!glfwInit())
			exit(EXIT_FAILURE);

		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

		window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "HW6", NULL, NULL);
		if (NULL == window)
		{
			fprintf(stderr, "Failed to create GLFW window.\n");
			glfwTerminate();
			return EXIT_FAILURE;
		}
		glfwMakeContextCurrent(window);
		// hook up (register) the GLFW framebuffer and keyboard callback functions
		glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

		glfwSetKeyCallback(window, key_callback);

		GLenum glerr = glewInit();
		if (GLEW_OK != glerr)
		{
			fprintf(stderr, "glewInit Error: %s\n", glewGetErrorString(glerr));
		}
	}

	void init_shaders()
	{
		CShader myShaderWrap("..\\shaders\\vertMarchingCubes_rm.glsl", "..\\shaders\\fragMarchingCubes.glsl");

		if (SQUARES_OR_CUBES == 0) {
			myShaderWrap = CShader("..\\shaders\\vertMarchingSquares.glsl", "..\\shaders\\fragMarchingSquares.glsl");
		}

		if (RAYMARCHING == 1) {
			myShaderWrap = CShader("..\\shaders\\vertRaymarching.glsl", "..\\shaders\\fragRaymarching.glsl");
		}


		g_ProgramID = myShaderWrap.getProgram();

		myShaderWrap.use();
	}

	void run_raymarching() {
		// Shift view to middle of the viewport
		g_modelMTX = glm::translate(g_modelMTX, glm::vec3(-.5, -.5, 0));

		// Create a surrogate mesh to render RGBA values from ray function
		Plane* rm_surrogate_plane = new Plane(glm::vec2(1, 1), glm::vec2(SCR_WIDTH-1, SCR_HEIGHT-1), glm::vec3(0,0,1), glm::vec3(0,1,0), glm::vec3(0,0,0)); // surrogate plane for raymarching

		// Get the triangulated mesh of the surrogate plane
		trimesh_verts rm_surrogate_mesh = rm_surrogate_plane->getUncoloredMesh();

		// New buffer object to load the surrogate mesh into vbo
		Buffer* rm_buffer = new Buffer(&rm_surrogate_mesh);

		// Bind the sample data to a new 3D texture
		rm_buffer->init_volume_texture(this->grid->samples, this->grid->sampleDim.z, this->grid->sampleDim.y, this->grid->sampleDim.x);

		// Creates a histogram of sample values, computes the derivative, and prints results
		this->grid->histogram_samples();

		// Load transfer function from file
		rm_buffer->init_tf_texture(this->tf->texture, this->tf->tex_length);

		// Direction for ray to march in fragment shader
		glm::vec3 ray_direction = glm::vec3(0, 0, 1); // march in +z direction w.r.t. 3D volume texture coords

		// Initialize isovalue accoridng to specified default
		float isoval = ISO_VAL_DEFAULT;

		while (!glfwWindowShouldClose(window))
		{
			glClearColor(0.0f, 0.4f, 0.6f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

			// MVP transforms
			glUniformMatrix4fv(glGetUniformLocation(g_ProgramID, "model"), GL_ONE, GL_FALSE, glm::value_ptr(g_modelMTX));
			glUniformMatrix4fv(glGetUniformLocation(g_ProgramID, "view"), GL_ONE, GL_FALSE, glm::value_ptr(g_viewMTX));
			glUniformMatrix4fv(glGetUniformLocation(g_ProgramID, "proj"), GL_ONE, GL_FALSE, glm::value_ptr(g_projMTX));

			// Phong shading parameters
			glUniformMatrix3fv(glGetUniformLocation(g_ProgramID, "normalTransform"), GL_ONE, GL_FALSE, glm::value_ptr(g_normalTransform));
			glUniform3fv(glGetUniformLocation(g_ProgramID, "globalAmbient"), 1, glm::value_ptr(g_ambient));
			glUniform1fv(glGetUniformLocation(g_ProgramID, "shininess"), 1, &g_shininess);
			glUniform3fv(glGetUniformLocation(g_ProgramID, "pointLightLocation"), 1, glm::value_ptr(g_pointLightCartesian));
			glUniform3fv(glGetUniformLocation(g_ProgramID, "pointLightColor"), 1, glm::value_ptr(g_pointLightColor));
			glUniform3fv(glGetUniformLocation(g_ProgramID, "eyePosition"), 1, glm::value_ptr(g_eyePosCartesian));

			// Ray marching parameters
			glUniform1i(glGetUniformLocation(g_ProgramID, "ray_func"), RAY_FUNC);
			glUniform1f(glGetUniformLocation(g_ProgramID, "step_size"), (RAY_END - RAY_START) / RAY_STEPS);
			glUniform3fv(glGetUniformLocation(g_ProgramID, "ray_dir"), 1, glm::value_ptr(ray_direction));
			glUniform1f(glGetUniformLocation(g_ProgramID, "iso_val"), isoval);
			glUniform1f(glGetUniformLocation(g_ProgramID, "ray_start"), RAY_START);
			glUniform1f(glGetUniformLocation(g_ProgramID, "ray_end"), RAY_END);
			
			// Textures
			glUniform1i(glGetUniformLocation(g_ProgramID, "volume_texture"), GL_TEXTURE0);
			glUniform1i(glGetUniformLocation(g_ProgramID, "normal_texture"), GL_TEXTURE3);
			glUniform1i(glGetUniformLocation(g_ProgramID, "tf"), GL_TEXTURE1);

			// Bind surrogate mesh, and render
			glBindVertexArray(rm_vao);
			glBindBuffer(GL_ARRAY_BUFFER, rm_surrogate_plane_vbo);
			rm_buffer->reset_rm_trimesh_ptrs();
			glDrawArrays(GL_TRIANGLES, 0, rm_surrogate_mesh.size);
			glBindVertexArray(0);
			glFlush();

			glfwSwapBuffers(window);

			glfwPollEvents();
		}
	}

	void run_marching_squares() {
		g_modelMTX = glm::translate(g_modelMTX, glm::vec3(-.5, -.5, -.5));
		while (!glfwWindowShouldClose(window))
		{
			glClearColor(0.0f, 0.4f, 0.6f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

			// get uniform locations & set uniforms in shader program and pass the model/view/proj matrices to shader
			GLuint M_loc = glGetUniformLocation(g_ProgramID, "model");
			GLuint V_loc = glGetUniformLocation(g_ProgramID, "view");
			GLuint P_loc = glGetUniformLocation(g_ProgramID, "proj");


			glUniformMatrix4fv(M_loc, (GLsizei)1, (GLboolean)false, (const GLfloat*)&g_modelMTX);
			glUniformMatrix4fv(V_loc, (GLsizei)1, (GLboolean)false, (const GLfloat*)&g_viewMTX);
			glUniformMatrix4fv(P_loc, (GLsizei)1, (GLboolean)false, (const GLfloat*)&g_projMTX);


			if (g_recalculate_isoline) {
				g_recalculate_isoline = false;
				this->grid->MarchSquares(&isoLineMesh, SLICE, g_isovalue);
				this->buffer->init_isoLine(&isoLineMesh);
			}

			glBindVertexArray(ms_vao);
			glBindBuffer(GL_ARRAY_BUFFER, ms_trimesh_vbo);
			buffer->reset_trimesh_ptrs();
			glDrawArrays(GL_TRIANGLES, 0, gridMesh.size);

			glBindBuffer(GL_ARRAY_BUFFER, ms_isoline_vbo);
			buffer->reset_isoline_ptrs();
			glDrawArrays(GL_LINES, 0, isoLineMesh.size);
			glBindVertexArray(0);
			glFlush();

			glfwSwapBuffers(window);

			glfwPollEvents();
		}
	}

	void run_marching_cubes() {
		g_modelMTX = glm::translate(g_modelMTX, glm::vec3(-.5, -.5, -.5));
		g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));

		while (!glfwWindowShouldClose(window))
		{
			glClearColor(0.0f, 0.4f, 0.6f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

			QueryPerformanceFrequency(&Frequency);
			QueryPerformanceCounter(&StartingTime);

			if (g_recalculate_isoline) {
				g_recalculate_isoline = false;
				QueryPerformanceFrequency(&Frequency);
				QueryPerformanceCounter(&StartingTime);
				free(isomesh.triangles); // Free existing mesh, if it exists
				grid->MarchCubes(&isomesh, g_isovalue);
				this->buffer->init_isomesh(&isomesh);
				if (HOST_OR_GPU_TEX == 1) {
					this->buffer->init_normal_texture(grid->normals, grid->pointDim.z, grid->pointDim.y, grid->pointDim.x);
				}
			}

			// get uniform locations & set uniforms in shader program and pass the model/view/proj matrices to shader
			glUniformMatrix4fv(glGetUniformLocation(g_ProgramID, "model"), GL_ONE, GL_FALSE, glm::value_ptr(g_modelMTX));
			glUniformMatrix4fv(glGetUniformLocation(g_ProgramID, "view"), GL_ONE, GL_FALSE, glm::value_ptr(g_viewMTX));
			glUniformMatrix4fv(glGetUniformLocation(g_ProgramID, "proj"), GL_ONE, GL_FALSE, glm::value_ptr(g_projMTX));
			glUniformMatrix3fv(glGetUniformLocation(g_ProgramID, "normalTransform"), GL_ONE, GL_FALSE, glm::value_ptr(g_normalTransform));
			glUniform3fv(glGetUniformLocation(g_ProgramID, "globalAmbient"), 1, glm::value_ptr(g_ambient));
			glUniform1fv(glGetUniformLocation(g_ProgramID, "shininess"), 1, &g_shininess);
			glUniform3fv(glGetUniformLocation(g_ProgramID, "pointLightLocation"), 1, glm::value_ptr(g_pointLightCartesian));
			glUniform3fv(glGetUniformLocation(g_ProgramID, "pointLightColor"), 1, glm::value_ptr(g_pointLightColor));
			glUniform3fv(glGetUniformLocation(g_ProgramID, "eyePosition"), 1, glm::value_ptr(g_eyePosCartesian));
			glUniform1i(glGetUniformLocation(g_ProgramID, "useTexNorm"), HOST_OR_GPU_TEX);

			// Load data dimensions for "un-normalizing" coordinate values for non-square dimensional data
			// The normalized coordinates are used for sampling the 3D normal texture in the shader
			// The un-normalized coordinates are computed in the shader, and used for the vertex positions
			glm::vec3 datadim(this->grid->pointDim.x, this->grid->pointDim.y, this->grid->pointDim.z);
			glUniform3fv(glGetUniformLocation(g_ProgramID, "dataDim"), 1, glm::value_ptr(datadim));

			glUniform1i(glGetUniformLocation(g_ProgramID, "normal_texture"), GL_TEXTURE3);

			glBindVertexArray(ms_vao);
			glBindBuffer(GL_ARRAY_BUFFER, mc_isomesh_vbo);
			buffer->reset_mc_trimesh_ptrs();

			glActiveTexture(GL_TEXTURE3);
			glBindTexture(GL_TEXTURE_3D, mc_normal_texbuf);
			glDrawArrays(GL_TRIANGLES, 0, isomesh.size);

			QueryPerformanceCounter(&EndingTime);
			ElapsedMicroseconds.QuadPart = EndingTime.QuadPart - StartingTime.QuadPart;
			ElapsedMicroseconds.QuadPart *= 1000000;
			ElapsedMicroseconds.QuadPart /= Frequency.QuadPart;

			glBindVertexArray(0);
			glFlush();

			glfwSwapBuffers(window);

			glfwPollEvents();
		}
	}

	// Keyboard callback
	static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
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
				transform = glm::scale(transform, glm::highp_vec3(2.0));
				g_modelMTX = transform * g_modelMTX;
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
				printf("KEY: B PRESSED => SCALE MODEL 2.0x");
			}
			break;
		case GLFW_KEY_S:
			if (action == GLFW_PRESS) {

				transform = glm::scale(transform, glm::highp_vec3(0.5));
				g_modelMTX = transform * g_modelMTX;
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
				printf("KEY: S PRESSED => SCALE MODEL 0.5x");
			}
			break;
		case GLFW_KEY_X:
			if (action == GLFW_PRESS) {
				float degrees = 45;
				if (false) {
					std::cout << "Input degrees to rotate: ";
					std::cin >> degrees;
				}
				transform = glm::rotate(transform, glm::radians(degrees), glm::vec3(1, 0, 0));
				g_modelMTX = transform * g_modelMTX;
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
				printf("KEY: X PRESSED => ROTATE ABOUT X 45DEG");
			}
			break;
		case GLFW_KEY_Y:
			if (action == GLFW_PRESS) {
				transform = glm::rotate(transform, glm::radians(45.0f), glm::vec3(0, 1, 0));
				g_modelMTX = transform * g_modelMTX;
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
				printf("KEY: Y PRESSED => ROTATE ABOUT Y 45DEG");
			}
			break;
		case GLFW_KEY_Z:
			if (action == GLFW_PRESS) {
				transform = glm::rotate(transform, glm::radians(45.0f), glm::vec3(0, 0, 1));
				g_modelMTX = transform * g_modelMTX;
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
				printf("KEY: Z PRESSED => ROTATE ABOUT Z 45DEG");
			}
			break;
		case GLFW_KEY_N:
			if (action == GLFW_PRESS) {
				g_eyePosCartesian.z -= 0.25;
				g_viewMTX = glm::lookAt(g_eyePosCartesian, g_look_at_point, g_up_vector);
				printf("KEY: N PRESSED => EYE.Z - 0.25\n");
				printf("Camera Position: (%.2f, %.2f, %.2f)", g_eyePosCartesian.x, g_eyePosCartesian.y, g_eyePosCartesian.z);
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
			}
			break;
		case GLFW_KEY_F:
			if (action == GLFW_PRESS) {
				g_eyePosCartesian.z += 0.25;
				g_viewMTX = glm::lookAt(g_eyePosCartesian, g_look_at_point, g_up_vector);
				printf("KEY: F PRESSED => EYE.Z + 0.25\n");
				printf("Camera Position: (%.2f, %.2f, %.2f)", g_eyePosCartesian.x, g_eyePosCartesian.y, g_eyePosCartesian.z);
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
			}
			break;
		case GLFW_KEY_LEFT:
			if (action == GLFW_PRESS) {
				g_eyePosCartesian.x -= 1;
				g_viewMTX = glm::lookAt(g_eyePosCartesian, g_look_at_point, g_up_vector);
				printf("KEY: LEFT PRESSED => EYE.X - 1\n");
				printf("Camera Position: (%.2f, %.2f, %.2f)", g_eyePosCartesian.x, g_eyePosCartesian.y, g_eyePosCartesian.z);
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
			}
			break;
		case GLFW_KEY_RIGHT:
			if (action == GLFW_PRESS) {
				g_eyePosCartesian.x += 1;
				g_viewMTX = glm::lookAt(g_eyePosCartesian, g_look_at_point, g_up_vector);
				printf("KEY: RIGHT PRESSED => EYE.X + 1\n");
				printf("Camera Position: (%.2f, %.2f, %.2f)", g_eyePosCartesian.x, g_eyePosCartesian.y, g_eyePosCartesian.z);
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
			}
			break;
		case GLFW_KEY_UP:
			if (action == GLFW_PRESS) {
				g_eyePosCartesian.y += 1;
				g_viewMTX = glm::lookAt(g_eyePosCartesian, g_look_at_point, g_up_vector);
				printf("KEY: UP PRESSED => EYE.Y + 1\n");
				printf("Camera Position: (%.2f, %.2f, %.2f)", g_eyePosCartesian.x, g_eyePosCartesian.y, g_eyePosCartesian.z);
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
			}
			break;
		case GLFW_KEY_DOWN:
			if (action == GLFW_PRESS) {
				g_eyePosCartesian.y -= 1;
				g_viewMTX = glm::lookAt(g_eyePosCartesian, g_look_at_point, g_up_vector);
				printf("KEY: DOWN PRESSED => EYE.Y - 1\n");
				printf("Camera Position: (%.2f, %.2f, %.2f)", g_eyePosCartesian.x, g_eyePosCartesian.y, g_eyePosCartesian.z);
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
			}
			break;
		case GLFW_KEY_V:
			if (action == GLFW_PRESS) {
				g_perspective_toggle = !g_perspective_toggle;
				g_eyePosCartesian.z = 2;
				g_eyePosCartesian.y = 0;
				g_eyePosCartesian.x = 0;
				g_viewMTX = glm::lookAt(g_eyePosCartesian, g_look_at_point, g_up_vector);
				if (g_perspective_toggle) {
					printf("KEY: V PRESSED => TOGGLE TO PERSPECTIVE VIEW\n");
					g_projMTX = glm::perspective((GLfloat)glm::radians(60.0f), (GLfloat)1.0, (GLfloat)(1), (GLfloat)(3));
					printf("Camera Position: (%.2f, %.2f, %.2f)", g_eyePosCartesian.x, g_eyePosCartesian.y, g_eyePosCartesian.z);
				}
				else {
					printf("KEY: V PRESSED => TOGGLE TO ORTHOGRAPHIC VIEW\n");
					g_projMTX = glm::ortho<GLfloat>(-1, 1, -1, 1, -1, 3);
					printf("Camera Position: (%.2f, %.2f, %.2f)", g_eyePosCartesian.x, g_eyePosCartesian.y, g_eyePosCartesian.z);
				}
				g_normalTransform = glm::inverseTranspose(glm::mat3(g_viewMTX * g_modelMTX));
			}
			break;
		case GLFW_KEY_I:
			if (action == GLFW_PRESS) {
				float inputIsoVal;
				if (ENABLE_INPUT) {
					std::cout << "Input isovalue: ";
					std::cin >> inputIsoVal;

					if (inputIsoVal > 0 && inputIsoVal < 1.0) {
						g_recalculate_isoline = true;
						g_isovalue = inputIsoVal;
						printf("%.2f entered\n", inputIsoVal);
					}
					else {
						printf("Invalid input: isovalue must be between 0-1\n");
					}
				}
			}
			break;
		}

		printf("\n");

		if (BOOL_HOST_TRANSFORM) {
			//update_buffer(&g_vao, );
		}
	}

	// GLFW Callback function
	static void framebuffer_size_callback(GLFWwindow* window, int width, int height)
	{
		glViewport(0, 0, width, height);
	}
};

int main(int argc, char** argv)
{
	App* app = new App();

	app->init_shaders();

	if (RAYMARCHING) {
		app->run_raymarching();
	}
	else if (SQUARES_OR_CUBES) {
		app->run_marching_cubes();
	}
	else {
		app->run_marching_squares();
	}
	

	glfwTerminate();
	return 0;
}