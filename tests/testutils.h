#pragma once
#include <QRegularExpression>
#include <QTest>

// Qt 경고가 나오면 테스트를 실패시킨다.
// offscreen 플랫폼이 창을 띄울 때 내는 안내("This plugin does not support ...")만 제외한다.
inline void failOnQtWarnings()
{
    QTest::failOnWarning(QRegularExpression("^(?!This plugin does not support ).*"));
}
