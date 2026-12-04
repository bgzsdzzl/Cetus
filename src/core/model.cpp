#include "core/model.h"
#include <algorithm>
#include <functional>

void destroyModelData(void* data) { delete static_cast<CtModelData*>(data); }
void destroyDelegateData(void* data) { delete static_cast<CtDelegateData*>(data); }

namespace {
CtModelData* dataOf(CtModel model) {
    return model ? static_cast<CtModelData*>(objectPtr(model)->data) : nullptr;
}

CtTreeNode* nodeForIndex(CtModelData* data, CtModelIndex index) {
    if (!data) return nullptr;
    if (index.internal) return static_cast<CtTreeNode*>(index.internal);
    if (index.row < 0 || index.row >= static_cast<int>(data->roots.size())) return nullptr;
    return data->roots[static_cast<size_t>(index.row)].get();
}

bool findParent(const std::vector<std::unique_ptr<CtTreeNode>>& nodes,
                CtTreeNode* target, CtTreeNode*& parent, int& row) {
    for (size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i].get() == target) { parent = nullptr; row = static_cast<int>(i); return true; }
        if (findParent(nodes[i]->children, target, parent, row)) {
            if (!parent) parent = nodes[i].get();
            return true;
        }
    }
    return false;
}
} // namespace

CtTreeNode* nodeFromIndex(CtModelIndex index) {
    if (index.internal) return static_cast<CtTreeNode*>(index.internal);
    return nullptr;
}

CtModelIndex indexFromNode(CtTreeNode* node, int row, int column) {
    return { row, column, node };
}

const std::vector<std::unique_ptr<CtTreeNode>>& childrenOf(CtModelData* data, CtModelIndex parent) {
    static const std::vector<std::unique_ptr<CtTreeNode>> empty;
    if (!data) return empty;
    if (parent.internal) {
        return static_cast<CtTreeNode*>(parent.internal)->children;
    }
    if (parent.row < 0) return data->roots; // root container
    if (parent.row >= static_cast<int>(data->roots.size())) return empty;
    return data->roots[static_cast<size_t>(parent.row)]->children;
}

extern "C" {

CtModel ct_model_create(CtObject parent) {
    auto* data = new CtModelData();
    data->roots.push_back(std::make_unique<CtTreeNode>());
    data->roots[0]->columns.push_back("");
    CtModel model = ct_object_createInternal(parent, "model", CtObjectKind::Plain, data, &destroyModelData);
    ct_object_set_class(model, "CtModel");
    return model;
}

void ct_model_destroy(CtModel model) { ct_object_destroy(model); }

void ct_model_set_column_count(CtModel model, int columns) {
    auto* data = dataOf(model);
    if (!data || columns <= 0) return;
    data->columns = columns;
    data->headers.resize(static_cast<size_t>(columns));
    std::function<void(CtTreeNode*)> resize = [&](CtTreeNode* node) {
        node->columns.resize(static_cast<size_t>(columns));
        for (auto& child : node->children) resize(child.get());
    };
    for (auto& root : data->roots) resize(root.get());
    ct_object_emit(model, CT_SIGNAL_DATA_CHANGED);
}

void ct_model_set_header_data(CtModel model, int column, const char* text) {
    auto* data = dataOf(model);
    if (!data || !text || column < 0 || column >= static_cast<int>(data->headers.size())) return;
    data->headers[static_cast<size_t>(column)] = text;
    ct_object_emit(model, CT_SIGNAL_DATA_CHANGED);
}

const char* ct_model_header_data(CtModel model, int column) {
    auto* data = dataOf(model);
    if (!data || column < 0 || column >= static_cast<int>(data->headers.size())) return nullptr;
    return data->headers[static_cast<size_t>(column)].c_str();
}

CtDelegate ct_delegate_create(CtObject parent, CtDelegateDisplay display, void* user) {
    if (!display) return nullptr;
    auto* data = new CtDelegateData();
    data->display = display;
    data->user = user;
    CtObject delegate = ct_object_createInternal(parent, "delegate", CtObjectKind::Plain, data, &destroyDelegateData);
    ct_object_set_class(delegate, "CtDelegate");
    return delegate;
}

void ct_delegate_destroy(CtDelegate delegate) { ct_object_destroy(delegate); }

int ct_model_row_count(CtModel model) {
    auto* data = dataOf(model);
    return data ? static_cast<int>(data->roots.size()) : 0;
}

int ct_model_column_count(CtModel model) {
    auto* data = dataOf(model);
    return data ? data->columns : 0;
}

CtModelIndex ct_model_index(int row, int column) { return { row, column, nullptr }; }

CtModelIndex ct_model_index_parent(int row, int column, CtModelIndex parent) {
    return { row, column, parent.internal };
}

CtModelIndex ct_model_parent(CtModelIndex index) {
    auto* node = nodeFromIndex(index);
    if (!node || !node->parent) return { -1, -1, nullptr };
    auto* parent = node->parent;
    if (!parent->parent) return { parent->row, index.column, nullptr }; // root-level parent
    return indexFromNode(parent, node->row, index.column);
}

int ct_model_row_count_parent(CtModel model, CtModelIndex parent) {
    auto* data = dataOf(model);
    if (!data) return 0;
    return static_cast<int>(childrenOf(data, parent).size());
}

int ct_model_has_children(CtModel model, CtModelIndex index) {
    auto* data = dataOf(model);
    if (!data) return 0;
    const auto& children = childrenOf(data, index);
    return children.empty() ? 0 : 1;
}

void ct_model_set_expanded(CtModel model, CtModelIndex index, int expanded) {
    auto* data = dataOf(model);
    if (!data) return;
    auto* node = nodeForIndex(data, index);
    if (!node || node->children.empty()) return;
    node->expanded = expanded != 0;
    ct_object_emit(model, CT_SIGNAL_DATA_CHANGED);
}

int ct_model_is_expanded(CtModel model, CtModelIndex index) {
    auto* node = nodeForIndex(dataOf(model), index);
    return node && node->expanded ? 1 : 0;
}

CtModelIndex ct_model_append_child(CtModel model, CtModelIndex parent,
                                   const char* const* values, int count) {
    auto* data = dataOf(model);
    if (!data || count <= 0) return { -1, -1, nullptr };
    auto node = std::make_unique<CtTreeNode>();
    node->columns.resize(static_cast<size_t>(data->columns));
    for (int i = 0; i < count && i < data->columns; ++i) {
        if (values && values[i]) node->columns[static_cast<size_t>(i)] = values[i];
    }
    auto& children = const_cast<std::vector<std::unique_ptr<CtTreeNode>>&>(childrenOf(data, parent));
    const int row = static_cast<int>(children.size());
    CtTreeNode* raw = node.get();
    raw->parent = nodeForIndex(data, parent);
    raw->row = row;
    children.push_back(std::move(node));
    ct_object_emit(model, CT_SIGNAL_ROWS_INSERTED);
    return indexFromNode(raw, row, 0);
}

const char* ct_model_data(CtModel model, CtModelIndex index, CtItemRole) {
    auto* data = dataOf(model);
    if (!data || index.row < 0) return nullptr;
    CtTreeNode* node = nodeForIndex(data, index);
    if (!node || index.column < 0 || index.column >= static_cast<int>(node->columns.size())) return nullptr;
    return node->columns[static_cast<size_t>(index.column)].c_str();
}

void ct_model_set_data(CtModel model, CtModelIndex index, CtItemRole, const char* value) {
    auto* data = dataOf(model);
    if (!data || !value || index.row < 0) return;
    CtTreeNode* node = nodeForIndex(data, index);
    if (!node || index.column < 0 || index.column >= static_cast<int>(node->columns.size())) return;
    node->columns[static_cast<size_t>(index.column)] = value;
    ct_object_emit(model, CT_SIGNAL_DATA_CHANGED);
}

void ct_model_insert_rows(CtModel model, int row, int count) {
    auto* data = dataOf(model);
    if (!data || count <= 0) return;
    row = std::max(0, std::min(row, static_cast<int>(data->roots.size())));
    for (int i = 0; i < count; ++i) {
        auto node = std::make_unique<CtTreeNode>();
        node->columns.resize(static_cast<size_t>(data->columns));
        data->roots.insert(data->roots.begin() + row, std::move(node));
    }
    ct_object_emit(model, CT_SIGNAL_ROWS_INSERTED);
}

void ct_model_remove_rows(CtModel model, int row, int count) {
    auto* data = dataOf(model);
    if (!data || count <= 0 || row < 0 || row >= static_cast<int>(data->roots.size())) return;
    count = std::min(count, static_cast<int>(data->roots.size()) - row);
    data->roots.erase(data->roots.begin() + row, data->roots.begin() + row + count);
    if (data->roots.empty()) {
        auto node = std::make_unique<CtTreeNode>();
        node->columns.resize(static_cast<size_t>(data->columns));
        data->roots.push_back(std::move(node));
    }
    ct_object_emit(model, CT_SIGNAL_ROWS_REMOVED);
}

} // extern "C"
