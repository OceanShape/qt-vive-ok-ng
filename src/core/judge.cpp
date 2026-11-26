#include "core/judge.h"

#include <cmath>

namespace core {

namespace {

// 값을 0.001 단위의 개수로 바꾼다. 예: 10.05 -> 10050
// 개수는 double에 담는다. double은 2^53(약 9x10^15)까지의 정수를 오차 없이 담으므로
// 그 안에서는 덧셈, 뺄셈, 비교가 정확하다.
double toUnits(double value)
{
    return std::round(value * unitsPerOne);
}

} // namespace

Verdict judge(double nominal, double tolerance, double measured)
{
    const double lower = toUnits(nominal) - toUnits(tolerance);
    const double upper = toUnits(nominal) + toUnits(tolerance);
    const double value = toUnits(measured);
    return (lower <= value && value <= upper) ? Verdict::Ok : Verdict::Ng;
}

} // namespace core
