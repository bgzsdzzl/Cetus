#pragma once

#include "cetus/model.h"
#include "core/object.h"
#include <memory>
#include <string>
#include <vector>

struct CtTreeNode {
    std::vector<std::string> columns;
    std::vector<std::unique_ptr<CtTreeNode>> children;
    CtTreeNode* parent = nullptr;
    int row = 0;
    bool expanded = false;
};

struct CtModelData {
    std::vector<std::unique_ptr<CtTreeNode>> roots;
    std::vector<std::string> headers;
    int columns = 1;
};

struct CtDelegateData {
    CtDelegateDisplay display = nullptr;
    void* user = nullptr;
};

CtTreeNode* nodeFromIndex(CtModelIndex index);
CtModelIndex indexFromNode(CtTreeNode* node, int row, int column);
const std::vector<std::unique_ptr<CtTreeNode>>& childrenOf(CtModelData* data, CtModelIndex parent);

void destroyModelData(void* data);
void destroyDelegateData(void* data);
