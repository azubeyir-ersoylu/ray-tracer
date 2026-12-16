// Compiles the single-header stb_image_write library (public domain / MIT, see
// third_party/stb/LICENSE) exactly once for the whole program.

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
