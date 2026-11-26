#include "core/judge.h"

#include <QString>
#include <QTest>
#include "testutils.h"

namespace {

// 0.001 단위의 개수를 값으로 바꾼다. 입력칸에 그 숫자를 넣었을 때 얻는 double과 같다.
double fromUnits(int units)
{
    return units / 1000.0;
}

} // namespace

class TstJudge : public QObject
{
    Q_OBJECT
private slots:
    void init() { failOnQtWarnings(); }
    void judge_data();
    void judge();
    void limitsHoldAcrossRange();
};

void TstJudge::judge_data()
{
    QTest::addColumn<double>("nominal");
    QTest::addColumn<double>("tolerance");
    QTest::addColumn<double>("measured");
    QTest::addColumn<bool>("ok");

    // 기준값 10.000, 허용오차 0.050 -> 하한 9.950, 상한 10.050
    QTest::newRow("center") << 10.0 << 0.05 << 10.0 << true;
    QTest::newRow("lower-limit") << 10.0 << 0.05 << 9.95 << true;
    QTest::newRow("upper-limit") << 10.0 << 0.05 << 10.05 << true;
    QTest::newRow("just-below-lower") << 10.0 << 0.05 << 9.949 << false;
    QTest::newRow("just-above-upper") << 10.0 << 0.05 << 10.051 << false;

    // double로는 0.7 + 0.1 = 0.7999999999999999, 0.8 - 0.1 = 0.7000000000000001 이다.
    // 그대로 비교하면 경계값이 Ng로 나오는 조합이다.
    QTest::newRow("upper-limit-0.7+0.1") << 0.7 << 0.1 << 0.8 << true;
    QTest::newRow("just-above-upper-0.7+0.1") << 0.7 << 0.1 << 0.801 << false;
    QTest::newRow("lower-limit-0.8-0.1") << 0.8 << 0.1 << 0.7 << true;
    QTest::newRow("just-below-lower-0.8-0.1") << 0.8 << 0.1 << 0.699 << false;

    // 음수: 기준값 -5.000, 허용오차 0.010 -> 하한 -5.010, 상한 -4.990
    QTest::newRow("negative-lower-limit") << -5.0 << 0.01 << -5.01 << true;
    QTest::newRow("negative-upper-limit") << -5.0 << 0.01 << -4.99 << true;
    QTest::newRow("negative-just-below-lower") << -5.0 << 0.01 << -5.011 << false;
    QTest::newRow("negative-just-above-upper") << -5.0 << 0.01 << -4.989 << false;

    // 허용오차 0: 하한과 상한이 기준값과 같다
    QTest::newRow("zero-tolerance-same") << 3.2 << 0.0 << 3.2 << true;
    QTest::newRow("zero-tolerance-just-below") << 3.2 << 0.0 << 3.199 << false;
    QTest::newRow("zero-tolerance-just-above") << 3.2 << 0.0 << 3.201 << false;

    // 큰 값: 기준값 999999.000, 허용오차 0.999 -> 하한 999998.001, 상한 999999.999
    QTest::newRow("large-lower-limit") << 999999.0 << 0.999 << 999998.001 << true;
    QTest::newRow("large-upper-limit") << 999999.0 << 0.999 << 999999.999 << true;
    QTest::newRow("large-just-below-lower") << 999999.0 << 0.999 << 999998.0 << false;
    QTest::newRow("large-just-above-upper") << 999999.0 << 0.999 << 1000000.0 << false;
}

void TstJudge::judge()
{
    QFETCH(double, nominal);
    QFETCH(double, tolerance);
    QFETCH(double, measured);
    QFETCH(bool, ok);

    QCOMPARE(core::judge(nominal, tolerance, measured) == core::Verdict::Ok, ok);
}

// 소수 3자리 값을 넓게 훑는다. 하한, 상한과 같은 값은 항상 Ok이고
// 거기서 0.001 벗어난 값은 항상 Ng여야 한다.
void TstJudge::limitsHoldAcrossRange()
{
    for (int nominalUnits = -2000; nominalUnits <= 2000; ++nominalUnits) {
        for (int toleranceUnits = 0; toleranceUnits <= 200; ++toleranceUnits) {
            const double nominal = fromUnits(nominalUnits);
            const double tolerance = fromUnits(toleranceUnits);
            const int lowerUnits = nominalUnits - toleranceUnits;
            const int upperUnits = nominalUnits + toleranceUnits;

            const bool limitsAreOk =
                    core::judge(nominal, tolerance, fromUnits(lowerUnits)) == core::Verdict::Ok
                    && core::judge(nominal, tolerance, fromUnits(upperUnits)) == core::Verdict::Ok;
            const bool outsideIsNg =
                    core::judge(nominal, tolerance, fromUnits(lowerUnits - 1)) == core::Verdict::Ng
                    && core::judge(nominal, tolerance, fromUnits(upperUnits + 1)) == core::Verdict::Ng;

            if (!limitsAreOk || !outsideIsNg) {
                QFAIL(qPrintable(QStringLiteral("기준값 %1, 허용오차 %2에서 경계 판정이 틀렸다")
                                         .arg(nominal)
                                         .arg(tolerance)));
            }
        }
    }
}

QTEST_GUILESS_MAIN(TstJudge)
#include "tst_judge.moc"
