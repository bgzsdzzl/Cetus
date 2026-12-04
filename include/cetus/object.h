/* Cetus object model: QObject-style ownership, signals/slots and properties. */
#ifndef CETUS_OBJECT_H_INCLUDED
#define CETUS_OBJECT_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CtObjectImpl* CtObject;

typedef enum CtSignal {
    CT_SIGNAL_DESTROYED = 0,
    CT_SIGNAL_CLICKED = 1,
    CT_SIGNAL_VALUE_CHANGED = 2,
    CT_SIGNAL_TEXT_CHANGED = 3,
    CT_SIGNAL_TOGGLED = 4,
    CT_SIGNAL_CURRENT_INDEX_CHANGED = 5,
    CT_SIGNAL_RESIZED = 6,
    CT_SIGNAL_CLOSED = 7,
    CT_SIGNAL_TIMEOUT = 8,
    CT_SIGNAL_DATA_CHANGED = 9,
    CT_SIGNAL_ROWS_INSERTED = 10,
    CT_SIGNAL_ROWS_REMOVED = 11,
    CT_SIGNAL_SELECTION_CHANGED = 12,
    CT_SIGNAL_COUNT = 13
} CtSignal;

typedef void (*CtSlot)(CtObject sender, CtSignal signal, void* user);

/* object tree — children are owned by their parent */
CT_API CtObject ct_object_create(CtObject parent, const char* name);
CT_API void     ct_object_destroy(CtObject object);
CT_API void     ct_object_set_parent(CtObject object, CtObject parent);
CT_API CtObject ct_object_parent(CtObject object);
CT_API uint32_t ct_object_child_count(CtObject object);
CT_API CtObject ct_object_child_at(CtObject object, uint32_t index);
CT_API const char* ct_object_name(CtObject object);
CT_API void     ct_object_set_name(CtObject object, const char* name);

/* signals & slots */
CT_API int  ct_object_connect(CtObject sender, CtSignal signal,
                              CtObject receiver, CtSlot slot, void* user);
CT_API void ct_object_disconnect(CtObject sender, CtSignal signal, int connection);
CT_API void ct_object_emit(CtObject sender, CtSignal signal);

/* properties */
CT_API void        ct_object_set_property(CtObject object, const char* key, const char* value);
CT_API const char* ct_object_property(CtObject object, const char* key);
CT_API int         ct_object_has_property(CtObject object, const char* key);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_OBJECT_H_INCLUDED */
