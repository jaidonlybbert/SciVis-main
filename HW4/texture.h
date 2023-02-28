#pragma once

// Texture names
GLuint g_mytex[6];

void load_texture(const char filename[], GLuint texName, GLuint texUnit) {
	glBindTextureUnit(texUnit, texName);
	glBindTexture(GL_TEXTURE_2D, texName);

	int width, height, channels;
	unsigned char* data = stbi_load(filename, &width, &height, &channels, 0);

	if (data) {
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		printf("Loaded texture data\n");
	}
	else {
		printf("No texture loaded\n");
	}

}

void load_textures() {
	glGenTextures(6, g_mytex);

	glActiveTexture(GL_TEXTURE0);
	glEnable(GL_TEXTURE_2D);
	load_texture("..\\textures\\brickwall.jpg", g_mytex[0], 0);
	//glActiveTexture(GL_TEXTURE1);
	//glEnable(GL_TEXTURE_2D);
	load_texture("..\\textures\\Bars-Chart_monochrome_600x300.png", g_mytex[1], 1);
	//glActiveTexture(GL_TEXTURE2);
	//glEnable(GL_TEXTURE_2D);
	load_texture("..\\textures\\Checkerboard_512x512.jpg", g_mytex[2], 2);
	//glActiveTexture(GL_TEXTURE3);
	//glEnable(GL_TEXTURE_2D);
	load_texture("..\\textures\\nsx.jpg", g_mytex[3], 3);
	//glActiveTexture(GL_TEXTURE4);
	//glEnable(GL_TEXTURE_2D);
	load_texture("..\\textures\\why_not_zoidberg.jpg", g_mytex[4], 4);
	//glActiveTexture(GL_TEXTURE5);
	//glEnable(GL_TEXTURE_2D);
	load_texture("..\\textures\\tweety_512x512.jpg", g_mytex[5], 5);

}