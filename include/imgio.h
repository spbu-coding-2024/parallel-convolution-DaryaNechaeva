#pragma once

#include "conv.h"

int imgio_load(const char *path, Image *img);
int imgio_save(const char *path, const Image *img);
void imgio_free(Image *img);
