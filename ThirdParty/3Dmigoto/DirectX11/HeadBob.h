#pragma once
#include <cmath>

namespace HeadBob
{
    inline int Validated(int percent)
    {
        return percent >= 0 && percent <= 100 && percent % 25 == 0 ? percent : 100;
    }

    inline int Next(int percent, bool forward)
    {
        return (Validated(percent) + (forward ? 25 : 100)) % 125;
    }

    inline void ScaleTranslation(float *matrix, int percent)
    {
        if (Validated(percent) == 100 || !matrix || matrix[15] != 1.f
            || !std::isfinite(matrix[12]) || !std::isfinite(matrix[13]) || !std::isfinite(matrix[14]))
            return;
        const float scale = float(percent) / 100.f;
        matrix[12] *= scale;
        matrix[13] *= scale;
        matrix[14] *= scale;
    }
}
