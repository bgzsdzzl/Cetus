/* Cetus meta-object system: runtime reflection over the C ABI. */
#ifndef CETUS_META_H_INCLUDED
#define CETUS_META_H_INCLUDED

#include "cetus/cetus.h"
#include "cetus/object.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CtMetaObjectImpl* CtMetaObject;

typedef enum CtMetaType {
    CT_META_VOID = 0,
    CT_META_BOOL = 1,
    CT_META_INT = 2,
    CT_META_FLOAT = 3,
    CT_META_STRING = 4,
    CT_META_OBJECT = 5
} CtMetaType;

typedef struct CtMetaProperty {
    const char* name;
    CtMetaType type;
    int readable;
    int writable;
} CtMetaProperty;

CT_API int ct_meta_register(const char* className,
                            const CtMetaProperty* properties, int propertyCount,
                            const CtSignal* signalNames, int signalCount);
CT_API CtMetaObject ct_meta_find(const char* className);
CT_API const char* ct_meta_class_name(CtMetaObject meta);
CT_API int ct_meta_property_count(CtMetaObject meta);
CT_API CtMetaProperty ct_meta_property_at(CtMetaObject meta, int index);
CT_API int ct_meta_signal_count(CtMetaObject meta);
CT_API CtSignal ct_meta_signal_at(CtMetaObject meta, int index);

CT_API void ct_object_set_class(CtObject object, const char* className);
CT_API CtMetaObject ct_object_meta(CtObject object);
CT_API const char* ct_object_class_name(CtObject object);

/* string-based dynamic property access / invocation */
CT_API int ct_meta_invoke(CtObject object, const char* name, const char* value);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_META_H_INCLUDED */
