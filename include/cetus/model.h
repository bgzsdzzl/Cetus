/* Cetus model/view: QAbstractItemModel-style data interface. */
#ifndef CETUS_MODEL_H_INCLUDED
#define CETUS_MODEL_H_INCLUDED

#include "cetus/cetus.h"
#include "cetus/object.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef CtObject CtModel;

typedef struct CtModelIndex {
    int row;
    int column;
    void* internal; /* opaque node pointer; null = root level */
} CtModelIndex;

typedef enum CtItemRole {
    CT_DISPLAY_ROLE = 0,
    CT_EDIT_ROLE = 1,
    CT_TOOLTIP_ROLE = 2
} CtItemRole;

typedef CtObject CtDelegate;
typedef void (*CtDelegateDisplay)(CtModel model, CtModelIndex index,
                                  char* buffer, size_t bufferSize,
                                  float* r, float* g, float* b, void* user);

CT_API CtModel ct_model_create(CtObject parent);
CT_API void ct_model_destroy(CtModel model);
CT_API void ct_model_set_column_count(CtModel model, int columns);
CT_API void ct_model_set_header_data(CtModel model, int column, const char* text);
CT_API const char* ct_model_header_data(CtModel model, int column);
CT_API int  ct_model_row_count(CtModel model);
CT_API int  ct_model_column_count(CtModel model);
CT_API const char* ct_model_data(CtModel model, CtModelIndex index, CtItemRole role);
CT_API void ct_model_set_data(CtModel model, CtModelIndex index, CtItemRole role, const char* value);
CT_API CtModelIndex ct_model_index_parent(int row, int column, CtModelIndex parent);
CT_API CtModelIndex ct_model_parent(CtModelIndex index);
CT_API int ct_model_row_count_parent(CtModel model, CtModelIndex parent);
CT_API int ct_model_has_children(CtModel model, CtModelIndex index);
CT_API void ct_model_set_expanded(CtModel model, CtModelIndex index, int expanded);
CT_API int ct_model_is_expanded(CtModel model, CtModelIndex index);
CT_API CtModelIndex ct_model_append_child(CtModel model, CtModelIndex parent,
                                          const char* const* values, int count);

CT_API void ct_model_insert_rows(CtModel model, int row, int count);
CT_API void ct_model_remove_rows(CtModel model, int row, int count);
CT_API CtModelIndex ct_model_index(int row, int column);

/* delegate */
CT_API CtDelegate ct_delegate_create(CtObject parent, CtDelegateDisplay display, void* user);
CT_API void ct_delegate_destroy(CtDelegate delegate);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_MODEL_H_INCLUDED */
