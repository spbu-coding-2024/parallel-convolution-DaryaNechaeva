#include "filters.h"

static struct Filter make_filter(size_t size, double *data, double factor, double bias) {
	struct Filter f;
	f.size = size;
	f.data = data;
	f.factor = factor;
	f.bias = bias;
	return f;
}

struct Filter filter_identity(void) {
	// clang-format off
	static double m[9] = {
		0, 0, 0,
		0, 1, 0,
		0, 0, 0
	};
	// clang-format on
	return make_filter(3, m, 1.0, 0.0);
}

struct Filter filter_blur(void) {
	// clang-format off
	static double m[9] = {
		0.0, 0.2, 0.0,
		0.2, 0.2, 0.2,
		0.0, 0.2, 0.0
	};
	// clang-format on
	return make_filter(3, m, 1.0, 0.0);
}

struct Filter filter_gaussian(void) {
	// clang-format off
	static double m[9] = {
		1, 2, 1,
		2, 4, 2,
		1, 2, 1
	};
	// clang-format on
	return make_filter(3, m, 1.0 / 16.0, 0.0);
}

struct Filter filter_sharpen(void) {
	// clang-format off
	static double m[9] = {
		-1, -1, -1,
		-1,  9, -1,
		-1, -1, -1
	};
	// clang-format on
	return make_filter(3, m, 1.0, 0.0);
}

struct Filter filter_edges(void) {
	// clang-format off
	static double m[9] = {
		-1, -1, -1,
		-1,  8, -1,
		-1, -1, -1
	};
	// clang-format on
	return make_filter(3, m, 1.0, 0.0);
}

struct Filter filter_emboss(void) {
	// clang-format off
	static double m[9] = {
		-2, -1,  0,
		-1,  1,  1,
		0,  1,  2
	};
	// clang-format on
	return make_filter(3, m, 1.0, 128.0);
}

struct Filter filter_blur5(void) {
	// clang-format off
	static double m[25] = {
		0, 0, 1, 0, 0,
		0, 1, 1, 1, 0,
		1, 1, 1, 1, 1,
		0, 1, 1, 1, 0,
		0, 0, 1, 0, 0
	};
	// clang-format on
	return make_filter(5, m, 1.0 / 13.0, 0.0);
}

struct Filter filter_gaussian5(void) {
	// clang-format off
	static double m[25] = {
		1,  4,  6,  4,  1,
		4, 16, 24, 16,  4,
		6,  24, 36, 24,  6,
		4, 16, 24, 16,  4,
		1,  4,  6,  4,  1
	};
	// clang-format on
	return make_filter(5, m, 1.0 / 256.0, 0.0);
}

struct Filter filter_sharpen5(void) {
	// clang-format off
	static double m[25] = {
		-1, -1, -1, -1, -1,
		-1,  2,  2,  2, -1,
		-1,  2,  8,  2, -1,
		-1,  2,  2,  2, -1,
		-1, -1, -1, -1, -1
	};
	// clang-format on
	return make_filter(5, m, 1.0 / 8.0, 0.0);
}

struct Filter filter_edges5(void) {
	// clang-format off
	static double m[25] = {
		 0, -1, -1, -1,  0,
		-1, -1, -1, -1, -1,
		-1, -1, 24, -1, -1,
		-1, -1, -1, -1, -1,
		 0, -1, -1, -1,  0
	};
	// clang-format on
	return make_filter(5, m, 1.0, 0.0);
}

struct Filter filter_emboss5(void) {
	// clang-format off
	static double m[25] = {
		-4, -3, -2, -1,  0,
		-3, -2, -1,  0,  1,
		-2, -1,  1,  1,  2,
		-1,  0,  1,  2,  3,
		 0,  1,  2,  3,  4
	};
	// clang-format on
	return make_filter(5, m, 1.0, 128.0);
}

struct Filter filter_blur7(void) {
	// clang-format off
	static double m[49] = {
		0, 0, 0, 1, 0, 0, 0,
		0, 0, 1, 1, 1, 0, 0,
		0, 1, 1, 1, 1, 1, 0,
		1, 1, 1, 1, 1, 1, 1,
		0, 1, 1, 1, 1, 1, 0,
		0, 0, 1, 1, 1, 0, 0,
		0, 0, 0, 1, 0, 0, 0
	};
	// clang-format on
	return make_filter(7, m, 1.0 / 25.0, 0.0);
}

struct Filter filter_gaussian7(void) {
	// clang-format off
	static double m[49] = {
		 1,   6,  15,  20,  15,   6,   1,
		 6,  36,  90, 120,  90,  36,   6,
		15,  90, 225, 300, 225,  90,  15,
		20, 120, 300, 400, 300, 120,  20,
		15,  90, 225, 300, 225,  90,  15,
		 6,  36,  90, 120,  90,  36,   6,
		 1,   6,  15,  20,  15,   6,   1
	};
	// clang-format on
	return make_filter(7, m, 1.0 / 4096.0, 0.0);
}

struct Filter filter_sharpen7(void) {
	// clang-format off
	static double m[49] = {
		-1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1,
		-1, -1,  2,  2,  2, -1, -1,
		-1, -1,  2, 36,  2, -1, -1,
		-1, -1,  2,  2,  2, -1, -1,
		-1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1
	};
	// clang-format on
	return make_filter(7, m, 1.0 / 12.0, 0.0);
}

struct Filter filter_edges7(void) {
	// clang-format off
	static double m[49] = {
		-1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, 48, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1
	};
	// clang-format on
	return make_filter(7, m, 1.0, 0.0);
}

struct Filter filter_emboss7(void) {
	// clang-format off
	static double m[49] = {
		-6, -5, -4, -3, -2, -1,  0,
		-5, -4, -3, -2, -1,  0,  1,
		-4, -3, -2, -1,  0,  1,  2,
		-3, -2, -1,  1,  1,  2,  3,
		-2, -1,  0,  1,  2,  3,  4,
		-1,  0,  1,  2,  3,  4,  5,
		 0,  1,  2,  3,  4,  5,  6
	};
	// clang-format on
	return make_filter(7, m, 1.0, 128.0);
}

struct Filter filter_blur9(void) {
	// clang-format off
	static double m[81] = {
		0, 0, 0, 0, 1, 0, 0, 0, 0,
		0, 0, 0, 1, 1, 1, 0, 0, 0,
		0, 0, 1, 1, 1, 1, 1, 0, 0,
		0, 1, 1, 1, 1, 1, 1, 1, 0,
		1, 1, 1, 1, 1, 1, 1, 1, 1,
		0, 1, 1, 1, 1, 1, 1, 1, 0,
		0, 0, 1, 1, 1, 1, 1, 0, 0,
		0, 0, 0, 1, 1, 1, 0, 0, 0,
		0, 0, 0, 0, 1, 0, 0, 0, 0
	};
	// clang-format on
	return make_filter(9, m, 1.0 / 41.0, 0.0);
}

struct Filter filter_gaussian9(void) {
	// clang-format off
	static double m[81] = {
		 1,   8,  28,  56,  70,  56,  28,   8,   1,
		 8,  64, 224, 448, 560, 448, 224,  64,   8,
		28, 224, 784,1568,1960,1568, 784, 224,  28,
		56, 448,1568,3136,3920,3136,1568, 448,  56,
		70, 560,1960,3920,4900,3920,1960, 560,  70,
		56, 448,1568,3136,3920,3136,1568, 448,  56,
		28, 224, 784,1568,1960,1568, 784, 224,  28,
		 8,  64, 224, 448, 560, 448, 224,  64,   8,
		 1,   8,  28,  56,  70,  56,  28,   8,   1
    };
	// clang-format on
	return make_filter(9, m, 1.0 / 65536.0, 0.0);
}

struct Filter filter_sharpen9(void) {
	// clang-format off
	static double m[81] = {
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1,  2,  2,  2, -1, -1, -1,
		-1, -1, -1,  2, 65,  2, -1, -1, -1,
		-1, -1, -1,  2,  2,  2, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1
	};
	// clang-format on
	return make_filter(9, m, 1.0 / 16.0, 0.0);
}

struct Filter filter_edges9(void) {
	// clang-format off
	static double m[81] = {
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, 80, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1
	};
	// clang-format on
	return make_filter(9, m, 1.0, 0.0);
}

struct Filter filter_emboss9(void) {
	// clang-format off
	static double m[81] = {
		-8, -7, -6, -5, -4, -3, -2, -1,  0,
		-7, -6, -5, -4, -3, -2, -1,  0,  1,
		-6, -5, -4, -3, -2, -1,  0,  1,  2,
		-5, -4, -3, -2, -1,  0,  1,  2,  3,
		-4, -3, -2, -1,  1,  1,  2,  3,  4,
		-3, -2, -1,  0,  1,  2,  3,  4,  5,
		-2, -1,  0,  1,  2,  3,  4,  5,  6,
		-1,  0,  1,  2,  3,  4,  5,  6,  7,
		 0,  1,  2,  3,  4,  5,  6,  7,  8
	};
	// clang-format on
	return make_filter(9, m, 1.0, 128.0);
}

const FilterDef filter_list[] = {
	/* 3×3 */
	{"identity", filter_identity},
	{"blur", filter_blur},
	{"gaussian", filter_gaussian},
	{"sharpen", filter_sharpen},
	{"edges", filter_edges},
	{"emboss", filter_emboss},

	/* 5×5 */
	{"blur5", filter_blur5},
	{"gaussian5", filter_gaussian5},
	{"sharpen5", filter_sharpen5},
	{"edges5", filter_edges5},
	{"emboss5", filter_emboss5},

	/* 7×7 */
	{"blur7", filter_blur7},
	{"gaussian7", filter_gaussian7},
	{"sharpen7", filter_sharpen7},
	{"edges7", filter_edges7},
	{"emboss7", filter_emboss7},

	/* 9×9 */
	{"blur9", filter_blur9},
	{"gaussian9", filter_gaussian9},
	{"sharpen9", filter_sharpen9},
	{"edges9", filter_edges9},
	{"emboss9", filter_emboss9},
};

const size_t filter_count = sizeof(filter_list) / sizeof(filter_list[0]);
