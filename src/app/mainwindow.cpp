#include "app/mainwindow.h"

#include <QAbstractItemView>
#include <QColor>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

namespace {

// 기준값과 측정값은 -maxValue ~ maxValue, 허용오차는 0 ~ maxValue 를 넣을 수 있다.
constexpr double maxValue = 999999.999;

constexpr int verdictPointSize = 48;
constexpr QColor okColor(22, 163, 74); // 초록
constexpr QColor ngColor(220, 38, 38); // 빨강

// 이력 표의 열: 기준값, 허용오차, 측정값, 판정
constexpr int historyColumnCount = 4;

// 처음 뜰 때의 창 크기 (글꼴 높이의 배수)
constexpr int initialWidthInLines = 26;
constexpr int initialHeightInLines = 34;

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("측정값 OK/NG 판정기"));

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *layout = new QVBoxLayout(central);

    // 입력칸
    m_nominalSpinBox = createValueSpinBox(-maxValue);
    m_nominalSpinBox->setObjectName("nominalSpinBox");
    m_toleranceSpinBox = createValueSpinBox(0.0);
    m_toleranceSpinBox->setObjectName("toleranceSpinBox");
    m_measuredSpinBox = createValueSpinBox(-maxValue);
    m_measuredSpinBox->setObjectName("measuredSpinBox");

    auto *form = new QFormLayout;
    layout->addLayout(form);
    form->addRow(tr("기준값"), m_nominalSpinBox);
    form->addRow(tr("허용오차(±)"), m_toleranceSpinBox);
    form->addRow(tr("측정값"), m_measuredSpinBox);

    // 판정 버튼
    m_judgeButton = new QPushButton(tr("판정"), central);
    m_judgeButton->setObjectName("judgeButton");
    layout->addWidget(m_judgeButton);

    // 판정 결과. 판정하기 전에는 흐린 색으로 "-"를 보여 준다.
    m_verdictLabel = new QLabel(central);
    m_verdictLabel->setObjectName("verdictLabel");
    m_verdictLabel->setAlignment(Qt::AlignCenter);
    QFont verdictFont = m_verdictLabel->font();
    verdictFont.setPointSize(verdictPointSize);
    verdictFont.setBold(true);
    m_verdictLabel->setFont(verdictFont);
    setVerdictDisplay(tr("-"), palette().color(QPalette::PlaceholderText));
    layout->addWidget(m_verdictLabel);

    // 판정 이력. 판정할 때마다 아래에 한 줄씩 쌓인다.
    m_historyTable = new QTableWidget(0, historyColumnCount, central);
    m_historyTable->setObjectName("historyTable");
    m_historyTable->setHorizontalHeaderLabels(
            {tr("기준값"), tr("허용오차(±)"), tr("측정값"), tr("판정")});
    m_historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_historyTable, 1);

    // 처음 뜰 때의 창 크기. 픽셀 값 대신 글꼴 높이의 배수로 잡아서
    // 글꼴이나 화면 배율이 달라도 표 머리글이 잘리지 않게 한다.
    const int lineHeight = fontMetrics().height();
    resize(initialWidthInLines * lineHeight, initialHeightInLines * lineHeight);

    connect(m_judgeButton, &QPushButton::clicked, this, &MainWindow::judgeInput);
}

void MainWindow::judgeInput()
{
    const double nominal = m_nominalSpinBox->value();
    const double tolerance = m_toleranceSpinBox->value();
    const double measured = m_measuredSpinBox->value();

    const core::Verdict verdict = core::judge(nominal, tolerance, measured);
    showVerdict(verdict);
    appendHistoryRow(nominal, tolerance, measured, verdict);
}

QDoubleSpinBox *MainWindow::createValueSpinBox(double minimum)
{
    auto *spinBox = new QDoubleSpinBox(this);
    spinBox->setDecimals(core::valueDecimals);
    spinBox->setRange(minimum, maxValue);
    spinBox->setSingleStep(1.0 / core::unitsPerOne);
    return spinBox;
}

QString MainWindow::verdictText(core::Verdict verdict) const
{
    return verdict == core::Verdict::Ok ? tr("OK") : tr("NG");
}

void MainWindow::showVerdict(core::Verdict verdict)
{
    setVerdictDisplay(verdictText(verdict), verdict == core::Verdict::Ok ? okColor : ngColor);
}

void MainWindow::setVerdictDisplay(const QString &text, const QColor &color)
{
    m_verdictLabel->setText(text);

    QPalette palette = m_verdictLabel->palette();
    palette.setColor(QPalette::WindowText, color);
    m_verdictLabel->setPalette(palette);
}

void MainWindow::appendHistoryRow(double nominal, double tolerance, double measured,
                                  core::Verdict verdict)
{
    // 값은 입력칸에 보이는 것과 같은 모양(소수 3자리)으로 적는다.
    const QStringList cells{m_nominalSpinBox->textFromValue(nominal),
                            m_toleranceSpinBox->textFromValue(tolerance),
                            m_measuredSpinBox->textFromValue(measured),
                            verdictText(verdict)};

    const int row = m_historyTable->rowCount();
    m_historyTable->insertRow(row);
    for (int column = 0; column < historyColumnCount; ++column) {
        auto *item = new QTableWidgetItem(cells.at(column));
        item->setTextAlignment(Qt::AlignCenter);
        m_historyTable->setItem(row, column, item);
    }
    m_historyTable->scrollToBottom();
}
