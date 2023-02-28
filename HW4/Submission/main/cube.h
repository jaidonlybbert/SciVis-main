#pragma once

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

void uv_project_cube_line(vertatt* v1, vertatt* v2, glm::vec3 u, glm::vec3 v) {
	glm::vec3 v2_to_v1 = v1->vertex - v2->vertex;

	if (glm::dot(u, v2_to_v1) > 0) { // a-b is to the right
		// Set U, b left of a
		v1->texCoord[0] = 1;
		v2->texCoord[0] = 0;
	}
	else if (glm::dot(u, v2_to_v1) < 0) {
		// Set U, a left of b
		v1->texCoord[0] = 0;
		v2->texCoord[0] = 1;
	}

	if (glm::dot(v, v2_to_v1) > 0) {
		// Set V, a above b
		v1->texCoord[1] = 1;
		v2->texCoord[1] = 0;
	}
	else if (glm::dot(v, v2_to_v1) < 0) {
		// Set V, a below b
		v1->texCoord[1] = 0;
		v2->texCoord[1] = 1;
	}
}

void uv_project_cube_facet(vertatt* a, vertatt* b, vertatt* c) {
	glm::vec3 va = a->vertex;
	glm::vec3 vb = b->vertex;
	glm::vec3 vc = c->vertex;
	glm::vec3 v, u;

	glm::vec3 normal = glm::normalize(glm::cross((va - vb), (va - vc)));

	if (normal.y == 0) { // Sides (w.r.t. +y as 'up')
		v = glm::vec3(0, 1, 0); // +y
		u = glm::normalize(glm::cross(v, normal));
	}
	else { // Top & bottom
		v = glm::vec3(0, 0, 1); // +z
		u = glm::normalize(glm::cross(v, normal));
	}

	uv_project_cube_line(a, b, u, v);
	uv_project_cube_line(a, c, u, v);
	uv_project_cube_line(b, c, u, v);
}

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
		if (i % 3 == 0) {
			glm::vec3 a = attr[i].vertex;
			glm::vec3 b = attr[i + 1].vertex;
			glm::vec3 c = attr[i + 2].vertex;
			facetNormal = glm::normalize(glm::cross((a - b), (a - c)));

			uv_project_cube_facet(&attr[i], &attr[i + 1], &attr[i + 2]);
		}

		if (useVertexNormals) { // use vertex normals
			attr[i].normal = point3(attr[i].vertex - glm::vec3(0.0f));
		}
		else if (i % 3 == 0) { // use facet normals

			for (int k = 0; k < 3; k++) {
				attr[i + k].normal = facetNormal;
			}
		}

		if (i % 6 == 0) {
			for (int k = 0; k < 6; k++) {
				attr[i + k].faceID = (GLint)(i / 6);
			}
		}
	}

	for (int i = 0; i < vert_count; i++) {
	//	attr[i].vertex.y += 2.5; // Translate cube by +1 in y direction
	}
}