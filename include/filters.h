#pragma once

#include <stddef.h>

struct Filter {
	size_t size;
	double *data;
	double factor;
	double bias;
};

/* 3x3 filters */
struct Filter filter_identity(void);
struct Filter filter_blur(void);
struct Filter filter_gaussian(void);
struct Filter filter_sharpen(void);
struct Filter filter_edges(void);
struct Filter filter_emboss(void);

/* 5x5 filters */
struct Filter filter_blur5(void);
struct Filter filter_gaussian5(void);
struct Filter filter_sharpen5(void);
struct Filter filter_edges5(void);
struct Filter filter_emboss5(void);

/* 7x7 filters */
struct Filter filter_blur7(void);
struct Filter filter_gaussian7(void);
struct Filter filter_sharpen7(void);
struct Filter filter_edges7(void);
struct Filter filter_emboss7(void);

/* 9x9 filters */
struct Filter filter_blur9(void);
struct Filter filter_gaussian9(void);
struct Filter filter_sharpen9(void);
struct Filter filter_edges9(void);
struct Filter filter_emboss9(void);

typedef struct {
	const char *name;
	struct Filter (*create)(void);
} FilterDef;

extern const FilterDef filter_list[];
extern const size_t filter_count;
