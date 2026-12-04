#pragma once

#include "cetus/style.h"

struct CtStyleImpl {
    float colors[CT_COLOR_COUNT][4]{};
    float padding = 8.0f;
    float spacing = 8.0f;
    float radius = 4.0f;
    float fontSize = 14.0f;
};

CtStyle ct_default_style();
