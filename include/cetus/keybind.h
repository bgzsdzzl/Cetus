/* Cetus CtKeybind — keybinding registry + chord matching. C++20, C ABI. */
#ifndef CETUS_KEYBIND_H_INCLUDED
#define CETUS_KEYBIND_H_INCLUDED

#include "cetus/cetus.h"
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtKeybindImpl* CtKeybind;

/* modifier flags */
#define CT_MOD_NONE  0u
#define CT_MOD_SHIFT 1u
#define CT_MOD_CTRL  2u
#define CT_MOD_ALT   4u
#define CT_MOD_META  8u

/* handler invoked when a bound chord matches; return nonzero if handled */
typedef int (*CtKeybindHandler)(uint32_t key, uint32_t mods, void* user);

CT_API CtKeybind ct_keybind_create(void) CT_NOEXCEPT;
CT_API void ct_keybind_destroy(CtKeybind kb) CT_NOEXCEPT;

/* bind chord -> handler. `id` optional name for removal. returns connection id or 0. */
CT_API int ct_keybind_bind(CtKeybind kb, uint32_t key, uint32_t mods, const char* id,
                           CtKeybindHandler handler, void* user) CT_NOEXCEPT;
CT_API int ct_keybind_unbind(CtKeybind kb, int connection) CT_NOEXCEPT;
CT_API int ct_keybind_unbind_id(CtKeybind kb, const char* id) CT_NOEXCEPT;
CT_API void ct_keybind_clear(CtKeybind kb) CT_NOEXCEPT;
CT_API size_t ct_keybind_count(CtKeybind kb) CT_NOEXCEPT;

/* dispatch a key event; returns nonzero if any binding handled it */
CT_API int ct_keybind_dispatch(CtKeybind kb, uint32_t key, uint32_t mods) CT_NOEXCEPT;
/* is a chord bound? */
CT_API int ct_keybind_matches(CtKeybind kb, uint32_t key, uint32_t mods) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_KEYBIND_H_INCLUDED */
