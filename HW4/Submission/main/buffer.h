#pragma once
GLuint texbuf, dbgtex, atomic_fragID_buf, dbgssbo;
extern int g_num_verts;

struct dbg_texture_buffer {
	glm::vec4 vpos;    // vertex coord
	glm::vec4 MV_vpos; // MV * vertex coord
	glm::vec4 MVP_vpos;// MVP * vertex coord
	GLfloat vertexID;      // vertex ID
	glm::vec3 vNorm;   // normal vector
	glm::vec3 N_vNorm; // transformed normal vector
	GLfloat padding;
};

struct ssbo_data {
	GLfloat uniqueID;
	GLfloat faceID;
	glm::vec2 texCoords;
	glm::vec4 fragCoords;
	glm::vec3 interpNorm;
	GLfloat padding;
};

void reset_ptrs() {
	// Initialize the vertex position attribute from the vertex shader variable name
	GLuint loc = glGetAttribLocation(g_PID, "vPosition");
	glEnableVertexAttribArray(loc);
	glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, 13 * sizeof(float), (void*)0);

	GLuint nml = glGetAttribLocation(g_PID, "vNormal");
	glEnableVertexAttribArray(nml);
	glVertexAttribPointer(nml, 3, GL_FLOAT, GL_FALSE, 13 * sizeof(float), (void*)(3 * sizeof(float)));

	GLuint clr = glGetAttribLocation(g_PID, "vColor");
	glEnableVertexAttribArray(clr);
	glVertexAttribPointer(clr, 4, GL_FLOAT, GL_FALSE, 13 * sizeof(float), (void*)(6 * sizeof(float)));

	GLuint faceID = glGetAttribLocation(g_PID, "vFaceID");
	glEnableVertexAttribArray(faceID);
	glVertexAttribPointer(faceID, 1, GL_FLOAT, GL_FALSE, 13 * sizeof(float), (void*)(10 * sizeof(float)));

	GLuint uvTexcoord = glGetAttribLocation(g_PID, "uvTexcoord");
	glEnableVertexAttribArray(uvTexcoord);
	glVertexAttribPointer(uvTexcoord, 2, GL_FLOAT, GL_FALSE, 13 * sizeof(float), (void*)(11 * sizeof(float)));
}

void init_buffer(GLuint* vbo, vertatt* data, GLuint num_vertices) {
	glGenBuffers(1, vbo);
	glBindBuffer(GL_ARRAY_BUFFER, *vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertatt) * num_vertices, data, GL_STATIC_DRAW);

	reset_ptrs();
}

void init_ssbo(GLuint frag_count) {
	//setup and init SSBO
	glGenBuffers(1, &dbgssbo);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, dbgssbo);
	glBufferData(GL_SHADER_STORAGE_BUFFER, frag_count * sizeof(ssbo_data), NULL, GL_DYNAMIC_COPY);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, dbgssbo);
}

void read_ssbo() {
	ssbo_data* fptrssbo = (ssbo_data*)glMapNamedBuffer(dbgssbo, GL_READ_ONLY);
	for (int i = 0; i < 10; i++) {
		fprintf(stderr, "SSBO DATA: \n");
		fprintf(stderr, "        Face ID: %d\n", (int)(fptrssbo[i].faceID));
		fprintf(stderr, "    Fragment ID: %d\n", (int)(fptrssbo[i].uniqueID));
		fprintf(stderr, " Texture Coords: %f\t%f\n", fptrssbo[i].texCoords[0], fptrssbo[i].texCoords[1]);
		fprintf(stderr, "Fragment Coords: %f\t%f\t%f\t%f\n", fptrssbo[i].fragCoords[0], fptrssbo[i].fragCoords[1], fptrssbo[i].fragCoords[2], fptrssbo[i].fragCoords[3]);
		fprintf(stderr, "Fragment Normal: %f\t%f\t%f\n", fptrssbo[i].interpNorm[0], fptrssbo[i].interpNorm[1], fptrssbo[i].interpNorm[2]);
	}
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

	glUniform1i(glGetUniformLocation(g_PID, "tex0"), GL_TEXTURE0);
	glUniform1i(glGetUniformLocation(g_PID, "tex1"), GL_TEXTURE1);
	glUniform1i(glGetUniformLocation(g_PID, "tex2"), GL_TEXTURE2);
	glUniform1i(glGetUniformLocation(g_PID, "tex3"), GL_TEXTURE3);
	glUniform1i(glGetUniformLocation(g_PID, "tex4"), GL_TEXTURE4);
	glUniform1i(glGetUniformLocation(g_PID, "tex5"), GL_TEXTURE5);

}

void init_texture_buffer() {
	//setup texture buffer for writing debug output from shaders
	glCreateBuffers(1, &texbuf);
	glNamedBufferStorage(texbuf, sizeof(float) * 4 * g_num_verts, nullptr, GL_MAP_READ_BIT);
	glCreateTextures(GL_TEXTURE_BUFFER, 1, &dbgtex);
	glTextureBuffer(dbgtex, GL_RGBA32F, texbuf);
	glBindImageTexture(0, dbgtex, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
}

void read_texture_buffer() {
	dbg_texture_buffer* fptr = (dbg_texture_buffer*)glMapNamedBuffer(texbuf, GL_READ_ONLY);
	fprintf(stderr, "\nTEXBUF DATA:\n");
	for (int i = 0; i < 11; i++)
	{
		// correct indexing into the texture buffer memory array requires exact knowledge of binary layout being used
		fprintf(stderr, "               vertexID: %d\n", (int)fptr[i].vertexID);
		fprintf(stderr, "              vPosition: %f\t%f\t%f\t%f\n", fptr[i].vpos[0], fptr[i].vpos[1], fptr[i].vpos[2], fptr[i].vpos[3]);
		fprintf(stderr, "         MV * vPosition: %f\t%f\t%f\t%f\n", fptr[i].MV_vpos[0], fptr[i].MV_vpos[1], fptr[i].MV_vpos[2], fptr[i].MV_vpos[3]);
		fprintf(stderr, "        MVP * vPosition: %f\t%f\t%f\t%f\n", fptr[i].MVP_vpos[0], fptr[i].MVP_vpos[1], fptr[i].MVP_vpos[2], fptr[i].MVP_vpos[3]);
		fprintf(stderr, "                  vNorm: %f\t%f\t%f\n", fptr[i].vNorm[0], fptr[i].vNorm[1], fptr[i].vNorm[2]);
		fprintf(stderr, "normalTransform * vNorm: %f\t%f\t%f\n\n", fptr[i].N_vNorm[0], fptr[i].N_vNorm[1], fptr[i].N_vNorm[2]);
	}
	glUnmapNamedBuffer(texbuf);
}

GLuint read_atomic_buffer() {
	glMemoryBarrier(GL_ATOMIC_COUNTER_BARRIER_BIT);
	GLuint* counter = (GLuint*)glMapBuffer(GL_ATOMIC_COUNTER_BUFFER, GL_READ_ONLY);
	printf("Frag count: %d\n", (int)(counter[0]));
	glUnmapBuffer(GL_ATOMIC_COUNTER_BUFFER);

	return counter[0];
}

void init_atomic_buffer() {
	const GLuint zero = 0;
	glGenBuffers(1, &atomic_fragID_buf);
	glBindBuffer(GL_ATOMIC_COUNTER_BUFFER, atomic_fragID_buf);
	glBufferData(GL_ATOMIC_COUNTER_BUFFER, sizeof(GLuint), NULL, GL_DYNAMIC_COPY);
	
	GLuint* counter = (GLuint*)glMapBuffer(GL_ATOMIC_COUNTER_BUFFER, GL_WRITE_ONLY);
	counter[0] = 0;
	glUnmapBuffer(GL_ATOMIC_COUNTER_BUFFER);

	glBindBufferBase(GL_ATOMIC_COUNTER_BUFFER, 0, atomic_fragID_buf);
	
	read_atomic_buffer();
}

