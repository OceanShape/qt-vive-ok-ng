#include "app/mainwindow.h"

#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLocale>
#include <QPalette>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTest>
#include <memory>
#include "testutils.h"

using namespace Qt::StringLiterals;

class TstMainWindow : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void cleanup();

    void inputsUseThreeDecimals();
    void startsWithNoVerdictAndNoHistory();
    void showsOkInGreen();
    void showsNgInRed();
    void typedLimitValueIsOk();
    void historyGainsOneRowPerJudgment();
    void savesScreenshots();

private:
    void judge(double nominal, double tolerance, double measured);
    void typeValue(QDoubleSpinBox *spinBox, const QString &text);
    QStringList historyRow(int row) const;
    QColor verdictColor() const;
    bool saveScreenshot(const QString &fileName);

    std::unique_ptr<MainWindow> m_window;
    QPointer<QDoubleSpinBox> m_nominal;
    QPointer<QDoubleSpinBox> m_tolerance;
    QPointer<QDoubleSpinBox> m_measured;
    QPointer<QPushButton> m_judgeButton;
    QPointer<QLabel> m_verdict;
    QPointer<QTableWidget> m_history;
};

void TstMainWindow::initTestCase()
{
    // 숫자 표기(소수점 기호)가 PC의 지역 설정에 따라 달라지지 않게 한다.
    QLocale::setDefault(QLocale::c());
}

// 테스트마다 새 창을 띄우고, 테스트가 쓰는 위젯을 objectName으로 찾는다.
void TstMainWindow::init()
{
    failOnQtWarnings();

    m_window = std::make_unique<MainWindow>();
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));

    m_nominal = m_window->findChild<QDoubleSpinBox *>("nominalSpinBox");
    m_tolerance = m_window->findChild<QDoubleSpinBox *>("toleranceSpinBox");
    m_measured = m_window->findChild<QDoubleSpinBox *>("measuredSpinBox");
    m_judgeButton = m_window->findChild<QPushButton *>("judgeButton");
    m_verdict = m_window->findChild<QLabel *>("verdictLabel");
    m_history = m_window->findChild<QTableWidget *>("historyTable");
    QVERIFY(m_nominal);
    QVERIFY(m_tolerance);
    QVERIFY(m_measured);
    QVERIFY(m_judgeButton);
    QVERIFY(m_verdict);
    QVERIFY(m_history);
}

void TstMainWindow::cleanup()
{
    m_window.reset();
}

void TstMainWindow::inputsUseThreeDecimals()
{
    QCOMPARE(m_nominal->decimals(), 3);
    QCOMPARE(m_tolerance->decimals(), 3);
    QCOMPARE(m_measured->decimals(), 3);

    // 기준값과 측정값은 음수도 받고, 허용오차(±)는 0 이상만 받는다.
    QVERIFY(m_nominal->minimum() < 0.0);
    QVERIFY(m_measured->minimum() < 0.0);
    QCOMPARE(m_tolerance->minimum(), 0.0);
}

void TstMainWindow::startsWithNoVerdictAndNoHistory()
{
    QCOMPARE(m_window->windowTitle(), u"측정값 OK/NG 판정기"_s);
    QCOMPARE(m_verdict->text(), u"-"_s);
    QCOMPARE(m_history->rowCount(), 0);
}

void TstMainWindow::showsOkInGreen()
{
    judge(10.0, 0.05, 10.0);

    QCOMPARE(m_verdict->text(), u"OK"_s);
    const QColor color = verdictColor();
    QVERIFY2(color.green() > color.red() && color.green() > color.blue(), qPrintable(color.name()));
}

void TstMainWindow::showsNgInRed()
{
    judge(10.0, 0.05, 10.051);

    QCOMPARE(m_verdict->text(), u"NG"_s);
    const QColor color = verdictColor();
    QVERIFY2(color.red() > color.green() && color.red() > color.blue(), qPrintable(color.name()));
}

// 숫자를 키보드로 쳐 넣어도 경계값이 OK로 나오는지 본다.
// 0.7 + 0.1 은 double을 그대로 비교하면 0.800 이 NG로 나오는 조합이다.
void TstMainWindow::typedLimitValueIsOk()
{
    typeValue(m_nominal, u"0.7"_s);
    typeValue(m_tolerance, u"0.1"_s);
    typeValue(m_measured, u"0.8"_s);
    QTest::mouseClick(m_judgeButton, Qt::LeftButton);

    QCOMPARE(m_verdict->text(), u"OK"_s);
    QCOMPARE(historyRow(0), (QStringList{u"0.700"_s, u"0.100"_s, u"0.800"_s, u"OK"_s}));

    typeValue(m_measured, u"0.801"_s);
    QTest::mouseClick(m_judgeButton, Qt::LeftButton);

    QCOMPARE(m_verdict->text(), u"NG"_s);
    QCOMPARE(historyRow(1), (QStringList{u"0.700"_s, u"0.100"_s, u"0.801"_s, u"NG"_s}));
}

void TstMainWindow::historyGainsOneRowPerJudgment()
{
    judge(10.0, 0.05, 10.05);
    QCOMPARE(m_history->rowCount(), 1);
    QCOMPARE(historyRow(0), (QStringList{u"10.000"_s, u"0.050"_s, u"10.050"_s, u"OK"_s}));

    judge(10.0, 0.05, 10.051);
    QCOMPARE(m_history->rowCount(), 2);
    QCOMPARE(historyRow(0), (QStringList{u"10.000"_s, u"0.050"_s, u"10.050"_s, u"OK"_s}));
    QCOMPARE(historyRow(1), (QStringList{u"10.000"_s, u"0.050"_s, u"10.051"_s, u"NG"_s}));

    judge(-5.0, 0.01, -5.01);
    QCOMPARE(m_history->rowCount(), 3);
    QCOMPARE(historyRow(2), (QStringList{u"-5.000"_s, u"0.010"_s, u"-5.010"_s, u"OK"_s}));
}

// 화면 확인용 PNG를 테스트 실행 파일 옆에 저장한다.
void TstMainWindow::savesScreenshots()
{
    QVERIFY(saveScreenshot(u"mainwindow_initial.png"_s));

    judge(10.0, 0.05, 10.0);
    judge(10.0, 0.05, 9.95);
    judge(10.0, 0.05, 10.05);
    QVERIFY(saveScreenshot(u"mainwindow_ok.png"_s));

    judge(10.0, 0.05, 10.051);
    QVERIFY(saveScreenshot(u"mainwindow_ng.png"_s));
}

// 입력칸 세 개에 값을 넣고 '판정' 버튼을 누른다.
void TstMainWindow::judge(double nominal, double tolerance, double measured)
{
    m_nominal->setValue(nominal);
    m_tolerance->setValue(tolerance);
    m_measured->setValue(measured);
    QTest::mouseClick(m_judgeButton, Qt::LeftButton);
}

// 입력칸의 내용을 지우고 키보드로 숫자를 쳐 넣는다.
void TstMainWindow::typeValue(QDoubleSpinBox *spinBox, const QString &text)
{
    spinBox->setFocus();
    spinBox->selectAll();
    QTest::keyClicks(spinBox, text);
}

QStringList TstMainWindow::historyRow(int row) const
{
    QStringList cells;
    for (int column = 0; column < m_history->columnCount(); ++column) {
        const QTableWidgetItem *item = m_history->item(row, column);
        cells.append(item ? item->text() : QString());
    }
    return cells;
}

QColor TstMainWindow::verdictColor() const
{
    return m_verdict->palette().color(QPalette::WindowText);
}

bool TstMainWindow::saveScreenshot(const QString &fileName)
{
    const QString path = QDir(QCoreApplication::applicationDirPath()).filePath(fileName);
    return m_window->grab().save(path);
}

QTEST_MAIN(TstMainWindow)
#include "tst_mainwindow.moc"
