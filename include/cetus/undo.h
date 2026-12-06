/* Cetus CtUndo — undo/redo command stack. C++20, C ABI. */
#ifndef CETUS_UNDO_H_INCLUDED
#define CETUS_UNDO_H_INCLUDED

#include "cetus/cetus.h"
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtUndoStackImpl* CtUndoStack;

/* command: undo + redo callbacks + user + description. Memory owned by caller. */
typedef void (*CtUndoFn)(void* user);
typedef struct CtCommand {
    CtUndoFn undo;
    CtUndoFn redo;
    void* user;
    const char* description; /* not copied; keep alive */
} CtCommand;

CT_API CtUndoStack ct_undo_create(size_t limit) CT_NOEXCEPT; /* limit 0 = unbounded */
CT_API void ct_undo_destroy(CtUndoStack s) CT_NOEXCEPT;

/* push a command (already executed); clears redo branch. */
CT_API int  ct_undo_push(CtUndoStack s, CtCommand cmd) CT_NOEXCEPT;
CT_API int  ct_undo(CtUndoStack s) CT_NOEXCEPT;   /* returns 1 if undone */
CT_API int  ct_redo(CtUndoStack s) CT_NOEXCEPT;   /* returns 1 if redone */
CT_API int  ct_undo_can_undo(CtUndoStack s) CT_NOEXCEPT;
CT_API int  ct_undo_can_redo(CtUndoStack s) CT_NOEXCEPT;
CT_API size_t ct_undo_count(CtUndoStack s) CT_NOEXCEPT;   /* undo depth */
CT_API size_t ct_redo_count(CtUndoStack s) CT_NOEXCEPT;
CT_API const char* ct_undo_peek(CtUndoStack s) CT_NOEXCEPT; /* top undo description */
CT_API void ct_undo_clear(CtUndoStack s) CT_NOEXCEPT;
CT_API void ct_undo_set_limit(CtUndoStack s, size_t limit) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_UNDO_H_INCLUDED */
