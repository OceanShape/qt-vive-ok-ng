#pragma once

#include "core/judge.h"

#include <QMainWindow>
#include <QString>

class QColor;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QTableWidget;

// 기준값, 허용오차, 측정값을 받아 OK/NG를 보여 주고 판정 이력을 표에 쌓는 창.
// 판정 자체는 core::judge 가 한다.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void judgeInput();

private:
    QDoubleSpinBox *createValueSpinBox(double minimum);
    QString verdictText(core::Verdict verdict) const;
    void showVerdict(core::Verdict verdict);
    void setVerdictDisplay(const QString &text, const QColor &color);
    void appendHistoryRow(double nominal, double tolerance, double measured, core::Verdict verdict);

    QDoubleSpinBox *m_nominalSpinBox = nullptr;
    QDoubleSpinBox *m_toleranceSpinBox = nullptr;
    QDoubleSpinBox *m_measuredSpinBox = nullptr;
    QPushButton *m_judgeButton = nullptr;
    QLabel *m_verdictLabel = nullptr;
    QTableWidget *m_historyTable = nullptr;
};
