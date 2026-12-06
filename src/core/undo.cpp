/* Cetus CtUndo. C++20, exception-safe across C ABI. */
#include "cetus/undo.h"

#include <new>
#include <vector>

struct CtUndoStackImpl {
    std::vector<CtCommand> undoStack;
    std::vector<CtCommand> redoStack;
    size_t limit = 0;
};

extern "C" {

CtUndoStack ct_undo_create(size_t limit) noexcept {
    CtUndoStackImpl* s = new (std::nothrow) CtUndoStackImpl();
    if (s) s->limit = limit;
    return s;
}
void ct_undo_destroy(CtUndoStack s) noexcept { delete s; }

int ct_undo_push(CtUndoStack s, CtCommand cmd) noexcept {
    if (!s || !cmd.undo || !cmd.redo) return 0;
    try {
        s->undoStack.push_back(cmd);
        s->redoStack.clear();
        if (s->limit != 0 && s->undoStack.size() > s->limit)
            s->undoStack.erase(s->undoStack.begin(), s->undoStack.begin() + (long)(s->undoStack.size() - s->limit));
        return 1;
    } catch (...) { return 0; }
}

int ct_undo(CtUndoStack s) noexcept {
    if (!s || s->undoStack.empty()) return 0;
    CtCommand cmd = s->undoStack.back(); s->undoStack.pop_back();
    if (cmd.undo) cmd.undo(cmd.user);
    try { s->redoStack.push_back(cmd); } catch (...) {}
    return 1;
}

int ct_redo(CtUndoStack s) noexcept {
    if (!s || s->redoStack.empty()) return 0;
    CtCommand cmd = s->redoStack.back(); s->redoStack.pop_back();
    if (cmd.redo) cmd.redo(cmd.user);
    try { s->undoStack.push_back(cmd); } catch (...) {}
    return 1;
}

int ct_undo_can_undo(CtUndoStack s) noexcept { return s && !s->undoStack.empty() ? 1 : 0; }
int ct_undo_can_redo(CtUndoStack s) noexcept { return s && !s->redoStack.empty() ? 1 : 0; }
size_t ct_undo_count(CtUndoStack s) noexcept { return s ? s->undoStack.size() : 0; }
size_t ct_redo_count(CtUndoStack s) noexcept { return s ? s->redoStack.size() : 0; }
const char* ct_undo_peek(CtUndoStack s) noexcept { return (s && !s->undoStack.empty() && s->undoStack.back().description) ? s->undoStack.back().description : ""; }
void ct_undo_clear(CtUndoStack s) noexcept { if (s) { s->undoStack.clear(); s->redoStack.clear(); } }
void ct_undo_set_limit(CtUndoStack s, size_t limit) noexcept {
    if (!s) return; s->limit = limit;
    if (s->limit != 0 && s->undoStack.size() > s->limit)
        s->undoStack.erase(s->undoStack.begin(), s->undoStack.begin() + (long)(s->undoStack.size() - s->limit));
}

} /* extern "C" */
