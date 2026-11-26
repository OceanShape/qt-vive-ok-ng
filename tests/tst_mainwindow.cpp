#include "app/mainwindow.h"

#include <QString>
#include <QTest>
#include "testutils.h"

class TstMainWindow : public QObject
{
    Q_OBJECT
private slots:
    void init() { failOnQtWarnings(); }
    void windowShows();
};

void TstMainWindow::windowShows()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCOMPARE(window.windowTitle(), QStringLiteral("측정값 OK/NG 판정기"));
}

QTEST_MAIN(TstMainWindow)
#include "tst_mainwindow.moc"
