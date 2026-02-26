#include "LogErrorPanel.h"
#include <QHeaderView>
#include <QTableWidgetItem>

LogErrorPanel::LogErrorPanel(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void LogErrorPanel::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 상단 도구바
    auto *toolbar = new QWidget(this);
    auto *toolbarLayout = new QHBoxLayout(toolbar);
    toolbarLayout->setContentsMargins(8, 4, 8, 4);

    m_collapseButton = new QPushButton("로그/에러", this);
    m_collapseButton->setStyleSheet(
        "QPushButton { background: transparent; color: #ccc; font-weight: bold; border: none; }"
        "QPushButton:hover { color: white; }"
    );
    connect(m_collapseButton, &QPushButton::clicked, this, [this]() {
        m_collapsed = !m_collapsed;
        m_tabWidget->setVisible(!m_collapsed);
        setFixedHeight(m_collapsed ? 32 : 150);
    });

    m_filterCombo = new QComboBox(this);
    m_filterCombo->addItem("전체", static_cast<int>(ErrorLevel::Info));
    m_filterCombo->addItem("경고 이상", static_cast<int>(ErrorLevel::Warning));
    m_filterCombo->addItem("에러 이상", static_cast<int>(ErrorLevel::Error));
    m_filterCombo->addItem("심각 이상", static_cast<int>(ErrorLevel::Critical));
    m_filterCombo->setStyleSheet("QComboBox { background: #333; color: #ccc; border: 1px solid #555; padding: 2px 6px; }");
    connect(m_filterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        applyFilter();
    });

    m_clearButton = new QPushButton("지우기", this);
    m_clearButton->setStyleSheet(
        "QPushButton { background: #444; color: #ccc; border: 1px solid #555; padding: 2px 8px; border-radius: 3px; }"
        "QPushButton:hover { background: #555; }"
    );
    connect(m_clearButton, &QPushButton::clicked, this, &LogErrorPanel::clearAll);

    toolbarLayout->addWidget(m_collapseButton);
    toolbarLayout->addStretch();
    toolbarLayout->addWidget(m_filterCombo);
    toolbarLayout->addWidget(m_clearButton);
    toolbar->setStyleSheet("background-color: #2b2b2b; border-top: 1px solid #444;");

    mainLayout->addWidget(toolbar);

    // 탭 위젯
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setStyleSheet(
        "QTabWidget::pane { border: none; background: #1e1e1e; }"
        "QTabBar::tab { background: #333; color: #aaa; padding: 4px 12px; border: none; }"
        "QTabBar::tab:selected { background: #1e1e1e; color: white; }"
    );

    // 에러 테이블
    m_errorTable = new QTableWidget(this);
    m_errorTable->setColumnCount(6);
    m_errorTable->setHorizontalHeaderLabels({"시각", "레벨", "코드", "설명", "복구", "권장 조치"});
    m_errorTable->horizontalHeader()->setStretchLastSection(true);
    m_errorTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_errorTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_errorTable->setAlternatingRowColors(true);
    m_errorTable->setStyleSheet(
        "QTableWidget { background: #1e1e1e; color: #ccc; gridline-color: #333; border: none; }"
        "QTableWidget::item { padding: 2px; }"
        "QTableWidget::item:alternate { background: #252525; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 3px; }"
    );

    // 로그 테이블
    m_logTable = new QTableWidget(this);
    m_logTable->setColumnCount(4);
    m_logTable->setHorizontalHeaderLabels({"시각", "레벨", "소스", "메시지"});
    m_logTable->horizontalHeader()->setStretchLastSection(true);
    m_logTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_logTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_logTable->setAlternatingRowColors(true);
    m_logTable->setStyleSheet(m_errorTable->styleSheet());

    m_tabWidget->addTab(m_errorTable, "에러");
    m_tabWidget->addTab(m_logTable, "로그");

    mainLayout->addWidget(m_tabWidget);
    setFixedHeight(150);
    setStyleSheet("background-color: #1e1e1e;");
}

void LogErrorPanel::addError(const ErrorInfo &error)
{
    m_errors.prepend(error);
    updateErrorTable();

    // 관련 페이지 자동 포커스
    if (!error.relatedPage.isEmpty()) {
        emit pageNavigationRequested(error.relatedPage);
    }
}

void LogErrorPanel::addLog(const LogEntry &entry)
{
    m_logs.prepend(entry);
    updateLogTable();
}

void LogErrorPanel::clearAll()
{
    m_errors.clear();
    m_logs.clear();
    m_errorTable->setRowCount(0);
    m_logTable->setRowCount(0);
}

void LogErrorPanel::updateErrorTable()
{
    m_errorTable->setRowCount(0);
    for (const auto &err : m_errors) {
        if (static_cast<int>(err.level) < static_cast<int>(m_filterLevel))
            continue;
        int row = m_errorTable->rowCount();
        m_errorTable->insertRow(row);
        m_errorTable->setItem(row, 0, new QTableWidgetItem(err.timestamp.toString("hh:mm:ss")));
        m_errorTable->setItem(row, 1, new QTableWidgetItem(ErrorInfo::levelToString(err.level)));
        m_errorTable->setItem(row, 2, new QTableWidgetItem(QString::number(err.errorCode)));
        m_errorTable->setItem(row, 3, new QTableWidgetItem(err.description));
        m_errorTable->setItem(row, 4, new QTableWidgetItem(err.recoverable ? "가능" : "불가"));
        m_errorTable->setItem(row, 5, new QTableWidgetItem(err.recommendedAction));

        // 레벨에 따른 색상
        QColor rowColor;
        switch (err.level) {
        case ErrorLevel::Warning:  rowColor = QColor(255, 193, 7, 40); break;
        case ErrorLevel::Error:    rowColor = QColor(244, 67, 54, 40); break;
        case ErrorLevel::Critical: rowColor = QColor(244, 67, 54, 80); break;
        case ErrorLevel::Fatal:    rowColor = QColor(183, 28, 28, 80); break;
        default: break;
        }
        if (rowColor.isValid()) {
            for (int c = 0; c < m_errorTable->columnCount(); ++c) {
                if (auto *item = m_errorTable->item(row, c))
                    item->setBackground(rowColor);
            }
        }
    }
}

void LogErrorPanel::updateLogTable()
{
    m_logTable->setRowCount(0);
    for (const auto &log : m_logs) {
        if (static_cast<int>(log.level) < static_cast<int>(m_filterLevel))
            continue;
        int row = m_logTable->rowCount();
        m_logTable->insertRow(row);
        m_logTable->setItem(row, 0, new QTableWidgetItem(log.timestamp.toString("hh:mm:ss.zzz")));
        m_logTable->setItem(row, 1, new QTableWidgetItem(ErrorInfo::levelToString(log.level)));
        m_logTable->setItem(row, 2, new QTableWidgetItem(log.source));
        m_logTable->setItem(row, 3, new QTableWidgetItem(log.message));
    }
}

void LogErrorPanel::applyFilter()
{
    m_filterLevel = static_cast<ErrorLevel>(m_filterCombo->currentData().toInt());
    updateErrorTable();
    updateLogTable();
}
