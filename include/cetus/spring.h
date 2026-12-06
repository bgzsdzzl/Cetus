/* Cetus CtSpring — stateful damped harmonic spring. C++20, C ABI. */
#ifndef CETUS_SPRING_H_INCLUDED
#define CETUS_SPRING_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtSpringImpl* CtSpring;

CT_API CtSpring ct_spring_create(float value) CT_NOEXCEPT;
CT_API void ct_spring_destroy(CtSpring s) CT_NOEXCEPT;
CT_API void ct_spring_set_target(CtSpring s, float target) CT_NOEXCEPT;
CT_API void ct_spring_set_value(CtSpring s, float value) CT_NOEXCEPT;      /* teleport, resets velocity */
CT_API void ct_spring_set_params(CtSpring s, float stiffness, float damping, float mass) CT_NOEXCEPT;
CT_API void ct_spring_set_velocity(CtSpring s, float velocity) CT_NOEXCEPT;
/* advance dtSeconds (substepped); returns current value */
CT_API float ct_spring_update(CtSpring s, float dtSeconds) CT_NOEXCEPT;
CT_API float ct_spring_value(CtSpring s) CT_NOEXCEPT;
CT_API float ct_spring_target(CtSpring s) CT_NOEXCEPT;
CT_API float ct_spring_velocity(CtSpring s) CT_NOEXCEPT;
CT_API int  ct_spring_at_rest(CtSpring s, float valueEps, float velEps) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_SPRING_H_INCLUDED */
