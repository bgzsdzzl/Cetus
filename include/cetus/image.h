/* Cetus CtImage — RGBA image + PPM(P6/P3)/PAM/BMP load, PPM/PAM/BMP write. C++20, C ABI. */
#ifndef CETUS_IMAGE_H_INCLUDED
#define CETUS_IMAGE_H_INCLUDED

#include "cetus/cetus.h"
#include <cstdint>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtImageImpl* CtImage;

CT_API CtImage ct_image_create(uint32_t width, uint32_t height, const uint8_t* rgba) CT_NOEXCEPT; /* copies; rgba may be NULL=0 */
CT_API void    ct_image_destroy(CtImage img) CT_NOEXCEPT;
CT_API uint32_t ct_image_width(CtImage img) CT_NOEXCEPT;
CT_API uint32_t ct_image_height(CtImage img) CT_NOEXCEPT;
CT_API uint8_t* ct_image_data(CtImage img) CT_NOEXCEPT;      /* RGBA8 */
CT_API const uint8_t* ct_image_data_const(CtImage img) CT_NOEXCEPT;

/* fill */
CT_API void ct_image_clear(CtImage img, uint8_t r, uint8_t g, uint8_t b, uint8_t a) CT_NOEXCEPT;
CT_API void ct_image_set_pixel(CtImage img, uint32_t x, uint32_t y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) CT_NOEXCEPT;
CT_API int  ct_image_get_pixel(CtImage img, uint32_t x, uint32_t y, uint8_t* r, uint8_t* g, uint8_t* b, uint8_t* a) CT_NOEXCEPT;
CT_API void ct_image_flip_v(CtImage img) CT_NOEXCEPT;

/* IO. load: PPM P6/P3, PAM P7 RGBA, BMP 24/32 uncompressed. */
CT_API CtImage ct_image_load(const char* path) CT_NOEXCEPT;
CT_API CtImage ct_image_load_memory(const uint8_t* data, size_t size) CT_NOEXCEPT;
CT_API int ct_image_save_ppm(CtImage img, const char* path) CT_NOEXCEPT;   /* P6 */
CT_API int ct_image_save_pam(CtImage img, const char* path) CT_NOEXCEPT;   /* P7 RGBA */
CT_API int ct_image_save_bmp(CtImage img, const char* path) CT_NOEXCEPT;   /* 32-bit BGRA */

/* upload to a Cetus texture (RGBA8) */
CT_API CtTexture ct_image_upload(CtImage img, CtDevice device) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_IMAGE_H_INCLUDED */
