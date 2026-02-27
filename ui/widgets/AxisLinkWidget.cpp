#include "AxisLinkWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QMessageBox>

AxisLinkWidget::AxisLinkWidget(EngineClient *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    setupUi();
}

void AxisLinkWidget::setAxisModel(AxisConfigModel *model)
{
    m_model = model;
    
    // 기존 링크들의 레인지를 현재 축 모델의 레인지로 업데이트
    if (m_model) {
        for (auto &link : m_links) {
            const AxisConfig *masterConfig = m_model->findAxisByNumber(link.masterAxis);
            const AxisConfig *slaveConfig = m_model->findAxisByNumber(link.slaveAxis);
            
            if (masterConfig) {
                link.masterMin = masterConfig->limitMin;
                link.masterMax = masterConfig->limitMax;
            }
            
            if (slaveConfig) {
                link.slaveMin = slaveConfig->limitMin;
                link.slaveMax = slaveConfig->limitMax;
            }
        }
    }
    
    refreshAxisCombo();
    refreshLinkTable();
}

void AxisLinkWidget::updateAxisRange(int axisNumber)
{
    if (!m_model) return;
    
    // 해당 축의 레인지 정보 가져오기
    const AxisConfig *axisConfig = m_model->findAxisByNumber(axisNumber);
    if (!axisConfig) return;
    
    // 해당 축이 마스터 또는 슬레이브로 사용되는 모든 링크 업데이트
    bool updated = false;
    for (auto &link : m_links) {
        if (link.masterAxis == axisNumber) {
            link.masterMin = axisConfig->limitMin;
            link.masterMax = axisConfig->limitMax;
            updated = true;
        }
        if (link.slaveAxis == axisNumber) {
            link.slaveMin = axisConfig->limitMin;
            link.slaveMax = axisConfig->limitMax;
            updated = true;
        }
    }
    
    // 업데이트된 링크가 있으면 테이블 새로고침
    if (updated) {
        refreshLinkTable();
    }
}

void AxisLinkWidget::updateMotorState(int axisNumber, const MotorState &state)
{
    // 무한 루프 방지
    if (m_isUpdating) return;
    
    m_motorStates[axisNumber] = state;
    
    // 이 축이 마스터인지 확인하고, 마스터라면 모든 슬레이브를 동기화
    QList<int> slaveAxes = getSlaveAxesForMaster(axisNumber);
    
    if (slaveAxes.isEmpty()) return;
    
    m_isUpdating = true;
    
    // 마스터 축의 링크 정보 가져오기
    QList<AxisLink> links = getSlaveLinksForMaster(axisNumber);
    
    for (const auto &link : links) {
        // 슬레이브 축의 새 위치 계산
        double newPosition = calculateLinkedPosition(link, state.currentPosition);
        
        // 엔진에 이동 명령 전송 (슬레이브 축이지만 링크 동기화이므로 내부 메서드 사용)
        if (m_engine) {
            double velocity = 30.0;  // 기본 속도
            m_engine->moveAbsoluteInternal(link.slaveAxis, newPosition, velocity);
        }
    }
    
    m_isUpdating = false;
}

void AxisLinkWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(6);
    
    // 제목 (작게)
    auto *titleLabel = new QLabel("축 링크 설정 (레인지 퍼센티지 동기화)", this);
    titleLabel->setStyleSheet("font-size: 13px; font-weight: bold; color: #eee; padding: 2px;");
    mainLayout->addWidget(titleLabel);
    
    // 링크 추가 - 한 줄로 컴팩트하게
    auto *addLayout = new QHBoxLayout();
    addLayout->setContentsMargins(0, 0, 0, 0);
    addLayout->setSpacing(6);
    
    auto *masterLabel = new QLabel("마스터 축:", this);
    masterLabel->setStyleSheet("color: #ccc; font-size: 11px;");
    masterLabel->setMinimumWidth(60);
    m_masterAxisCombo = new QComboBox(this);
    m_masterAxisCombo->setMinimumWidth(100);
    m_masterAxisCombo->setStyleSheet(
        "QComboBox { background: #333; color: #eee; border: 1px solid #555; padding: 3px; border-radius: 3px; font-size: 11px; }"
        "QComboBox:hover { border: 1px solid #777; }"
        "QComboBox::drop-down { border-left: 1px solid #555; width: 20px; }"
        "QComboBox::drop-down:on { border-left: 1px solid #777; }"
        "QComboBox QAbstractItemView { background: #2a2a2a; color: #eee; selection-background-color: #1565C0; border: 1px solid #555; }"
    );
    
    auto *arrowLabel = new QLabel("→", this);
    arrowLabel->setStyleSheet("color: #ccc; font-size: 12px; font-weight: bold;");
    arrowLabel->setAlignment(Qt::AlignCenter);
    arrowLabel->setMinimumWidth(20);
    
    auto *slaveLabel = new QLabel("슬레이브 축:", this);
    slaveLabel->setStyleSheet("color: #ccc; font-size: 11px;");
    slaveLabel->setMinimumWidth(60);
    m_slaveAxisCombo = new QComboBox(this);
    m_slaveAxisCombo->setMinimumWidth(100);
    m_slaveAxisCombo->setStyleSheet(m_masterAxisCombo->styleSheet());
    
    m_addLinkButton = new QPushButton("+ 링크 추가", this);
    m_addLinkButton->setStyleSheet(
        "QPushButton { background: #388E3C; color: white; font-weight: bold; padding: 4px 10px; border-radius: 3px; font-size: 11px; }"
        "QPushButton:hover { background: #43A047; }"
    );
    connect(m_addLinkButton, &QPushButton::clicked, this, &AxisLinkWidget::onAddLink);
    
    addLayout->addWidget(masterLabel);
    addLayout->addWidget(m_masterAxisCombo);
    addLayout->addWidget(arrowLabel);
    addLayout->addWidget(slaveLabel);
    addLayout->addWidget(m_slaveAxisCombo);
    addLayout->addWidget(m_addLinkButton);
    addLayout->addStretch();
    
    mainLayout->addLayout(addLayout);
    
    // 링크 목록 테이블 (작게)
    m_linkTable = new QTableWidget(this);
    m_linkTable->setColumnCount(5);
    m_linkTable->setHorizontalHeaderLabels({"마스터", "범위", "슬레이브", "범위", ""});
    m_linkTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_linkTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_linkTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_linkTable->horizontalHeader()->setStretchLastSection(false);
    m_linkTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_linkTable->verticalHeader()->setVisible(false);
    m_linkTable->verticalHeader()->setDefaultSectionSize(20);
    m_linkTable->horizontalHeader()->setMaximumHeight(22);
    m_linkTable->setStyleSheet(
        "QTableWidget { background: #252525; color: #ccc; gridline-color: #333; border: 1px solid #444; font-size: 10px; }"
        "QTableWidget::item { padding: 2px; }"
        "QTableWidget::item:selected { background: #1565C0; color: #fff; }"
        "QHeaderView::section { background: #333; color: #aaa; border: 1px solid #444; padding: 2px; font-weight: bold; font-size: 10px; }"
    );
    mainLayout->addWidget(m_linkTable, 1);
    
    // 설명 텍스트
    auto *infoLabel = new QLabel("※ 마스터 축이 움직이면 슬레이브 축이 같은 레인지 퍼센티지로 동기화됩니다.", this);
    infoLabel->setStyleSheet("color: #888; font-size: 10px; padding: 2px;");
    infoLabel->setWordWrap(true);
    mainLayout->addWidget(infoLabel);
    
    setStyleSheet("background-color: #1e1e1e;");
}

void AxisLinkWidget::refreshAxisCombo()
{
    if (!m_masterAxisCombo || !m_slaveAxisCombo) return;
    
    // 블록 시그널로 업데이트 중 이벤트 방지
    m_masterAxisCombo->blockSignals(true);
    m_slaveAxisCombo->blockSignals(true);
    
    m_masterAxisCombo->clear();
    m_slaveAxisCombo->clear();
    
    if (!m_model || m_model->count() == 0) {
        // 모델이 없거나 비어있을 때
        m_masterAxisCombo->addItem("축 없음", -1);
        m_slaveAxisCombo->addItem("축 없음", -1);
        m_masterAxisCombo->blockSignals(false);
        m_slaveAxisCombo->blockSignals(false);
        return;
    }
    
    // 축 목록 추가
    for (int i = 0; i < m_model->count(); ++i) {
        const auto &axis = m_model->getAxis(i);
        QString itemText = QString("%1번 (%2)").arg(axis.axisNumber).arg(axis.axisName);
        m_masterAxisCombo->addItem(itemText, axis.axisNumber);
        m_slaveAxisCombo->addItem(itemText, axis.axisNumber);
    }
    
    m_masterAxisCombo->blockSignals(false);
    m_slaveAxisCombo->blockSignals(false);
}

void AxisLinkWidget::refreshLinkTable()
{
    m_linkTable->setRowCount(0);
    
    if (m_links.isEmpty()) {
        // 링크가 없을 때 메시지 표시
        int row = m_linkTable->rowCount();
        m_linkTable->insertRow(row);
        auto *item = new QTableWidgetItem("설정된 링크가 없습니다");
        item->setTextAlignment(Qt::AlignCenter);
        m_linkTable->setItem(row, 0, item);
        m_linkTable->setSpan(row, 0, 1, 5);
        return;
    }
    
    for (int i = 0; i < m_links.size(); ++i) {
        const auto &link = m_links[i];
        
        int row = m_linkTable->rowCount();
        m_linkTable->insertRow(row);
        
        // 마스터 축 정보
        QString masterText = QString("%1번").arg(link.masterAxis);
        m_linkTable->setItem(row, 0, new QTableWidgetItem(masterText));
        
        QString masterRange = QString("%1 ~ %2").arg(link.masterMin, 0, 'f', 1).arg(link.masterMax, 0, 'f', 1);
        m_linkTable->setItem(row, 1, new QTableWidgetItem(masterRange));
        
        // 슬레이브 축 정보
        QString slaveText = QString("%1번").arg(link.slaveAxis);
        m_linkTable->setItem(row, 2, new QTableWidgetItem(slaveText));
        
        QString slaveRange = QString("%1 ~ %2").arg(link.slaveMin, 0, 'f', 1).arg(link.slaveMax, 0, 'f', 1);
        m_linkTable->setItem(row, 3, new QTableWidgetItem(slaveRange));
        
        // 삭제 버튼 (빨간색 X)
        auto *deleteBtn = new QPushButton("×", this);
        deleteBtn->setStyleSheet(
            "QPushButton { background: #C62828; color: white; font-weight: bold; font-size: 14px; "
            "border: none; border-radius: 3px; min-width: 20px; max-width: 20px; min-height: 18px; max-height: 18px; }"
            "QPushButton:hover { background: #E53935; }"
            "QPushButton:pressed { background: #B71C1C; }"
        );
        deleteBtn->setCursor(Qt::PointingHandCursor);
        
        // 람다로 해당 행의 링크 삭제
        connect(deleteBtn, &QPushButton::clicked, this, [this, i]() {
            if (i >= 0 && i < m_links.size()) {
                AxisLink link = m_links[i];
                m_links.removeAt(i);
                refreshLinkTable();
                emit linkRemoved(link.masterAxis, link.slaveAxis);
            }
        });
        
        m_linkTable->setCellWidget(row, 4, deleteBtn);
    }
}

void AxisLinkWidget::onAddLink()
{
    if (!m_model) {
        QMessageBox::warning(this, "오류", "축 모델이 설정되지 않았습니다.");
        return;
    }
    
    int masterAxis = m_masterAxisCombo->currentData().toInt();
    int slaveAxis = m_slaveAxisCombo->currentData().toInt();
    
    if (masterAxis < 0 || slaveAxis < 0) {
        QMessageBox::warning(this, "오류", "유효한 축을 선택하세요.");
        return;
    }
    
    if (masterAxis == slaveAxis) {
        QMessageBox::warning(this, "오류", "같은 축을 링크할 수 없습니다.");
        return;
    }
    
    // 슬레이브가 이미 다른 마스터의 슬레이브인지 확인
    for (const auto &link : m_links) {
        if (link.slaveAxis == slaveAxis) {
            QMessageBox::warning(this, "오류", 
                QString("%1번 축은 이미 다른 마스터의 슬레이브로 설정되어 있습니다.").arg(slaveAxis));
            return;
        }
    }
    
    // 이미 같은 마스터-슬레이브 링크가 있는지 확인
    for (const auto &link : m_links) {
        if (link.masterAxis == masterAxis && link.slaveAxis == slaveAxis) {
            QMessageBox::warning(this, "오류", "이미 링크된 축입니다.");
            return;
        }
    }
    
    // 축 정보 가져오기
    const AxisConfig *masterConfig = m_model->findAxisByNumber(masterAxis);
    const AxisConfig *slaveConfig = m_model->findAxisByNumber(slaveAxis);
    
    if (!masterConfig || !slaveConfig) {
        QMessageBox::warning(this, "오류", "축 정보를 찾을 수 없습니다.");
        return;
    }
    
    // 링크 생성
    AxisLink link;
    link.masterAxis = masterAxis;
    link.slaveAxis = slaveAxis;
    link.masterMin = masterConfig->limitMin;
    link.masterMax = masterConfig->limitMax;
    link.slaveMin = slaveConfig->limitMin;
    link.slaveMax = slaveConfig->limitMax;
    
    m_links.append(link);
    refreshLinkTable();
    
    emit linkCreated(masterAxis, slaveAxis);
}

void AxisLinkWidget::onRemoveLink()
{
    // 이 메서드는 더 이상 사용되지 않지만 호환성을 위해 유지
    // 실제 삭제는 테이블의 X 버튼에서 처리됨
}

double AxisLinkWidget::calculateLinkedPosition(const AxisLink &link, double masterPosition)
{
    // 마스터 축의 범위 내에서의 비율 계산
    double masterRange = link.masterMax - link.masterMin;
    if (masterRange <= 0) return link.slaveMin;
    
    double ratio = (masterPosition - link.masterMin) / masterRange;
    
    // 슬레이브 축의 범위에 비율 적용
    double slaveRange = link.slaveMax - link.slaveMin;
    double slavePosition = link.slaveMin + ratio * slaveRange;
    
    return slavePosition;
}

QList<AxisLink> AxisLinkWidget::getSlaveLinksForMaster(int masterAxis)
{
    QList<AxisLink> result;
    for (const auto &link : m_links) {
        if (link.masterAxis == masterAxis) {
            result.append(link);
        }
    }
    return result;
}

QList<int> AxisLinkWidget::getSlaveAxesForMaster(int masterAxis)
{
    QList<int> result;
    for (const auto &link : m_links) {
        if (link.masterAxis == masterAxis) {
            result.append(link.slaveAxis);
        }
    }
    return result;
}

bool AxisLinkWidget::isSlaveAxis(int axisNumber) const
{
    for (const auto &link : m_links) {
        if (link.slaveAxis == axisNumber) {
            return true;
        }
    }
    return false;
}

int AxisLinkWidget::getMasterAxisForSlave(int slaveAxis) const
{
    for (const auto &link : m_links) {
        if (link.slaveAxis == slaveAxis) {
            return link.masterAxis;
        }
    }
    return -1;  // 슬레이브 축이 아니면 -1 반환
}

AxisLink AxisLinkWidget::getLinkForSlave(int slaveAxis) const
{
    for (const auto &link : m_links) {
        if (link.slaveAxis == slaveAxis) {
            return link;
        }
    }
    // 기본값 반환 (사용되지 않아야 함)
    AxisLink emptyLink;
    emptyLink.masterAxis = -1;
    emptyLink.slaveAxis = -1;
    return emptyLink;
}

double AxisLinkWidget::calculateMasterPositionFromSlave(const AxisLink &link, double slavePosition) const
{
    // 슬레이브 축의 범위 내에서의 비율 계산
    double slaveRange = link.slaveMax - link.slaveMin;
    if (slaveRange <= 0) return link.masterMin;
    
    double ratio = (slavePosition - link.slaveMin) / slaveRange;
    
    // 마스터 축의 범위에 비율 적용
    double masterRange = link.masterMax - link.masterMin;
    double masterPosition = link.masterMin + ratio * masterRange;
    
    return masterPosition;
}