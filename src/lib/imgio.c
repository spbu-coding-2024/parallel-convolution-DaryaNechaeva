#include "imgio.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include <ctype.h>
#include <string.h>

#define DEFAULT_JPEG_QUALITY 95
#define MAX_EXT_LEN 16

static void get_ext(const char *path, char *out, int max_len) {
	const char *dot = strrchr(path, '.');
	out[0] = '\0';
	if (!dot || !dot[1]) return;
	for (int i = 0; dot[i + 1] && i < max_len - 1; i++) {
		out[i] = (char)tolower((unsigned char)dot[i + 1]);
	}
}

int imgio_load(const char *path, Image *img) {
	int w = 0;
	int h = 0;
	int ch = 0;
	uint8_t *pixels = stbi_load(path, &w, &h, &ch, 3);
	if (!pixels) return 0;
	img->pixels = pixels;
	img->width = (size_t)w;
	img->height = (size_t)h;
	img->channels = 3;
	return 1;
}

int imgio_save(const char *path, const Image *img) {
	char ext[MAX_EXT_LEN] = {0};
	get_ext(path, ext, sizeof(ext));
	int w = (int)img->width;
	int h = (int)img->height;
	int c = img->channels;
	if (strcmp(ext, "png") == 0) {
		return stbi_write_png(path, w, h, c, img->pixels, 0);
	} else if (strcmp(ext, "jpg") == 0 || strcmp(ext, "jpeg") == 0) {
		return stbi_write_jpg(path, w, h, c, img->pixels, DEFAULT_JPEG_QUALITY);
	} else {
		return stbi_write_bmp(path, w, h, c, img->pixels);
	}
}

void imgio_free(Image *img) {
	if (img && img->pixels) {
		stbi_image_free(img->pixels);
		img->pixels = NULL;
	}
}
