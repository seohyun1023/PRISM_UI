# MVP 구조 시각적 다이어그램

## 1. 전체 아키텍처 다이어그램

```
┌─────────────────────────────────────────────────────────────┐
│                        MainWindow                           │
│  (View, Model, Presenter 관리 및 조직)                      │
└──┬────────────────────────────────────────────────────────┬─┘
   │                                                         │
   ├─────────────────────────────┬────────────────────────┤
   │                             │                        │
   ▼                             ▼                        ▼
┌──────────────┐  ┌──────────────────┐  ┌──────────────┐
│Model         │  │Presenter         │  │View          │
│              │  │                  │  │              │
│- 데이터 처리 │  │- 이벤트 처리    │  │- UI 표시    │
│- 비즈니스로직│  │- 데이터 변환    │  │- 입력 수집  │
│- 검증       │  │- 뷰 업데이트 지시│  │            │
│- 신호 발생   │  │                  │  │            │
└──────┬───────┘  └──────┬─────────┬──┘  └───┬────────┘
       │                 │         │          │
       │    신호 발생    │      신호수신     │
       │ ◄────────────── │ ─────────────►   │
       │                 │                  │
       │    메서드 호출  │    메서드 호출   │
       │ ───────────────► │ ◄──────────────┬─┘
       │                 │                 │
       └─────────────────┼─────────────────┘
                         │
                    Model/Presenter
                    신호 순환
```

## 2. 클래스 관계도

```
┌─────────────────────────────────────────────────────────┐
│                  MotionBuilderPageMVP                   │
│                   : QWidget, IMotionBuilderView         │
├─────────────────────────────────────────────────────────┤
│ - m_presenter: MotionBuilderPresenter*                 │
│ - m_model: MotionBuilderModel*                         │
│ - m_sessionCombo, m_axisCombo, ...                    │
├─────────────────────────────────────────────────────────┤
│ + updatePointTable()                                   │
│ + updateTimeline()                                     │
│ + onAddPointClicked() [SLOT]                          │
│ + onAxisComboChanged(int) [SLOT]                      │
└─────────────────┬───────────────────────────────────────┘
                  │ implements
                  ▼
            ┌─────────────────┐
            │IMotionBuilderView│
            ├─────────────────┤
            │+ updateUI()     │
            │+ setData()      │
            │+ showMessage()  │
            └─────────────────┘
                  ▲
                  │
                  │ uses
┌─────────────────────────────────────────────────────────┐
│                 MotionBuilderPresenter                  │
│                   : QObject                            │
├─────────────────────────────────────────────────────────┤
│ - m_model: MotionBuilderModel*                         │
│ - m_view: IMotionBuilderView*                          │
├─────────────────────────────────────────────────────────┤
│ + onAddPoint(int, EditingPoint)                        │
│ + onRemovePoint(int, int)                              │
│ + onModelMotionDataChanged() [SLOT]                   │
│ - updateViewWithModel()                                │
└─────────────────┬──────────────────────────┬───────────┘
                  │ uses                     │ uses
                  ▼                          ▼
┌─────────────────────────────┐  ┌──────────────────────┐
│ MotionBuilderModel          │  │ SessionManager       │
│   : QObject                 │  │ AxisConfigModel      │
├─────────────────────────────┤  └──────────────────────┘
│ - m_workingMotion           │
│ - m_sessionMgr              │
├─────────────────────────────┤
│ + getWorkingMotion()        │
│ + addPoint()                │
│ + removePoint()             │
│ + isValidMotion()           │
├─────────────────────────────┤
│ ~ motionDataChanged()       │
│ ~ axisPointsChanged(int)    │
│ ~ motionDurationChanged()   │
└─────────────────────────────┘
```

## 3. 신호 흐름 (사용자가 "포인트 추가" 버튼 클릭)

```
사용자가 버튼 클릭
         │
         ▼
┌──────────────────────────────────┐
│ MotionBuilderPageMVP             │
│ onAddPointClicked() [SLOT]       │
│                                  │
│ if (m_presenter)                │
│   m_presenter->onAddPoint(...)  │
└─────────────┬────────────────────┘
              │
              │ 메서드 호출
              │
              ▼
┌──────────────────────────────────┐
│ MotionBuilderPresenter           │
│ onAddPoint(int, EditingPoint)    │
│                                  │
│ m_model->addPoint(...)          │
│ validateAndUpdateUI()            │
└─────────────┬────────────────────┘
              │
              │ 메서드 호출
              │
              ▼
┌──────────────────────────────────┐
│ MotionBuilderModel               │
│ addPoint(int, EditingPoint)      │
│                                  │
│ points.append(pt)               │
│ sortPointsByTime()              │
│ emit axisPointsChanged(...)  ◄──┐
└─────────────┬────────────────────┘
              │
              │ 신호 발생
              │
              ▼
┌──────────────────────────────────┐
│ MotionBuilderPresenter           │
│ onModelAxisPointsChanged()  [SLOT]│
│                                  │
│ m_view->updatePointTable(...)   │
└─────────────┬────────────────────┘
              │
              │ 메서드 호출
              │
              ▼
┌──────────────────────────────────┐
│ MotionBuilderPageMVP             │
│ updatePointTable()               │
│                                  │
│ m_pointTable->setRowCount(0)    │
│ for each point:                 │
│   m_pointTable->insertRow()     │
│   m_pointTable->setItem(...)    │
└──────────────────────────────────┘
              │
              ▼
        화면에 표시
```

## 4. 데이터 흐름 다이어그램

```
MainWindow
    │
    ├─ MotionBuilderModel ◄──┐
    │   (Data Storage)      │ 저장
    │   - m_workingMotion   │
    │   - axisMotions[]     │
    │   - axisEnabled[]     │
    │
    ├─ MotionBuilderPresenter
    │   │
    │   ├─► Model 메서드 호출 (데이터 수정)
    │   │
    │   └─► View 메서드 호출 (데이터 표시)
    │
    └─ MotionBuilderPageMVP
        (UI 표시)
        - sessionCombo
        - axisCombo
        - pointTable
        - timeline
        - statusLabel
```

## 5. 이벤트 처리 루프

```
View 이벤트 (사용자 입력)
         │
         ▼
    View 슬롯
    onXxxxClicked()
         │
         ▼
    Presenter 메서드 호출
    onXxxx(...)
         │
         ├─► Model 메서드 호출
         │   (데이터 수정)
         │
         └─► Model 신호 감시 중
             │
             ▼
         Model 신호 발생
         (데이터 변경)
             │
             ▼
         Presenter 슬롯
         onModelXxxxChanged()
             │
             ▼
         View 메서드 호출
         updateXxx()
             │
             ▼
         UI 업데이트
             │
             ▼
         사용자 화면 표시
```

## 6. 계층 간 통신 방식

```
View ◄──────────────────► Presenter
  │                          │
  │ • 메서드 호출            │ • 메서드 호출
  │ (onXxxClicked)          │ (updateXxx)
  │ • 신호 발생              │ • 신호 발생
  │ (eventHappened)         │ (validationError)
  │                         │
  │ 의존성: IMotionBuilderView  │ 의존성: Model, IMotionBuilderView
  │                         │
  └─────────────────────────┘
              │
              │
              ▼
           Model
              │
         • 메서드
         • 신호
         • 데이터 저장
         
         의존성: 없음 (완전히 독립적)
```

## 7. 상태 다이어그램

```
┌─────────────────┐
│   초기 상태     │
│ (세션 선택 안됨) │
└────────┬────────┘
         │
         │ 세션 선택
         ▼
┌─────────────────────┐
│ 세션 데이터 로드    │
│ - 모션 데이터 로드  │
│ - 축 목록 표시      │
└────────┬────────────┘
         │
         │ 축 선택
         ▼
┌──────────────────────┐
│ 포인트 테이블 표시   │
│ - 포인트 목록 표시   │
│ - 타임라인 업데이트  │
└────────┬─────────────┘
         │
    ┌────┴────┬──────────┐
    │          │          │
    ▼          ▼          ▼
 [포인트]    [속도]     [축 활성화]
  추가/삭제   변경        변경
    │          │          │
    └────┬─────┴──────────┘
         │
         ▼
┌──────────────────────┐
│ 모션 검증            │
│ - 이름 입력 확인     │
│ - 포인트 존재 확인   │
└────────┬─────────────┘
         │
    ┌────┴───────┐
    │             │
 유효함     무효함
    │             │
    ▼             ▼
 활성화         비활성화
 내보내기        내보내기
```

## 8. 메모리 레이아웃

```
MainWindow (메인 윈도우)
    │
    ├─ Model (m_model)
    │  - MotionData m_workingMotion
    │  - SessionManager* m_sessionMgr
    │  - AxisConfigModel* m_axisModel
    │
    ├─ Presenter (m_presenter)
    │  - MotionBuilderModel* m_model → (1)
    │  - IMotionBuilderView* m_view → (2)
    │  - AxisConfigModel* m_axisModel
    │  - SessionManager* m_sessionMgr
    │
    └─ View (m_view)
       - MotionBuilderPresenter* m_presenter → (1)
       - MotionBuilderModel* m_model → (1)
       - QTableWidget* m_pointTable
       - TimelineWidget* m_timeline
       - QComboBox* m_sessionCombo
       - ... (UI 컴포넌트들)

(1) Model과 Presenter는 같은 인스턴스를 공유
(2) View 인터페이스 (추상)
```

## 9. 신호-슬롯 연결 다이어그램

```
Model 신호
    │
    ├─ motionDataChanged()
    │  └─► Presenter::onModelMotionDataChanged() [SLOT]
    │      └─► updateViewWithModel()
    │
    ├─ axisPointsChanged(int)
    │  └─► Presenter::onModelAxisPointsChanged() [SLOT]
    │      └─► updateViewAxisPoints()
    │
    └─ motionDurationChanged(double)
       └─► Presenter::onModelMotionDurationChanged() [SLOT]
           └─► m_view->updateDuration()

View 신호
    │
    ├─ onAddPointClicked() [SLOT]
    │  └─► Presenter::onAddPoint()
    │
    ├─ onRemovePointClicked() [SLOT]
    │  └─► Presenter::onRemovePoint()
    │
    └─ onMotionNameEdited(QString) [SLOT]
       └─► Presenter::onMotionNameChanged()

Presenter 신호
    │
    ├─ motionCreated(QString)
    │
    ├─ previewRequested(MotionData)
    │
    └─ validationError(QString)
```

---

**참고**: 이 다이어그램들은 MVP 패턴의 구조와 신호 흐름을 이해하는 데 도움이 됩니다.
