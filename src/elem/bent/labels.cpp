#line 2 "c:/ad/jack/src/elem/bent/labels.cpp"
// The file name is made up (the original's isn't known).
// Debug labels (elem/bent/labels.h).
#include <new>
#include <vector>
#include "elem/bent/vecmath.h"
#include "elem/bent/scratch.h"
#include "elem/bent/labels.h"

static inline Vec operator*(const Vec& point, const Mat& transform)
{
    Vec result;
    transformPoint(transform, point, result);
    return result;
}

// 0x80182A08
void addLabel(std::vector<Label>& list, const Vec& position, const char* text, const LabelColor& color,
              const Mat& transform)
{
    list.push_back(Label(position * transform, color, text));
}

LabelColor g_labelWhite(1.0f, 1.0f, 1.0f, 1.0f);
Mat g_labelTransform = g_identity;

// 0x8018310C
std::vector<Label>& getLabels()
{
    static std::vector<Label> labels;
    return labels;
}
