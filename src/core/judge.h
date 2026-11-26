#pragma once

namespace core {

// 값은 소수 3자리(0.001 단위)까지 다룬다. 화면의 입력칸도 이 두 값을 쓴다.
inline constexpr int valueDecimals = 3;
inline constexpr int unitsPerOne = 1000; // 1.0 안에 든 최소 단위의 개수. 10의 valueDecimals 제곱

enum class Verdict { Ok, Ng };

// 기준값 - 허용오차 <= 측정값 <= 기준값 + 허용오차 이면 Ok, 아니면 Ng다.
// 하한이나 상한과 같은 값(경계값)은 Ok다.
//
// 세 값을 0.001 단위의 개수로 바꿔서 비교한다. double을 그대로 비교하면
// 0.7 + 0.1 이 0.7999999999999999 가 되어, 상한과 같은 측정값 0.8 이 Ng로 나온다.
Verdict judge(double nominal, double tolerance, double measured);

} // namespace core
