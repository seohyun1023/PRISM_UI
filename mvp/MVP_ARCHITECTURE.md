# PRISM MCS MVP 패턴 구조

## 개요

MVP(Model-View-Presenter) 패턴을 적용하여 PRISM MCS를 리팩토링했습니다. 이 구조는 관심사의 분리(Separation of Concerns)를 통해 코드의 유지보수성과 테스트 용이성을 향상시킵니다.

## 디렉토리 구조

```
mvp/
├── models/
│   ├── MotionBuilderModel.h
│   ├── MotionBuilderModel.cpp
│   └── [기타 Model 파일들]
├── presenters/
│   ├── MotionBuilderPresenter.h
│   ├── MotionBuilderPresenter.cpp
│   └── [기타 Presenter 파일들]
└── views/
    ├── IMotionBuilderView.h        (View 인터페이스)
    ├── MotionBuilderPageMVP.h
    ├── MotionBuilderPageMVP.cpp
    └── [기타 View 파일들]
```

## 각 계층의 책임

### 1. Model (mvp/models/)

**책임**: 데이터 처리 및 비즈니스 로직

- 데이터의 조회 및 수정
- 유효성 검사
- 통계 계산
- UI와 완전히 독립적

**특징**:
- Qt의 QObject를 상속받음 (신호 방출 가능)
- 신호를 통해 데이터 변화를 알림
- 순수 데이터 처리만 수행

**예시** - MotionBuilderModel:
```cpp
class MotionBuilderModel : public QObject {
    // 데이터 조회
    MotionData getWorkingMotion() const;
    QVector<EditingPoint> getAxisPoints(int axisNumber) const;
    
    // 데이터 수정
    void setWorkingMotion(const MotionData &motion);
    void addPoint(int axisNumber, const EditingPoint &point);
    
    // 유효성 검사
    bool isValidMotion() const;
    
    // 신호
    void motionDataChanged();
};
```

### 2. View (mvp/views/)

**책임**: UI 표시만 수행

- 사용자 인터페이스 구성
- 사용자 입력 수집
- Presenter가 지시한 대로 데이터 표시
- 비즈니스 로직 없음

**특징**:
- IMotionBuilderView 인터페이스 구현
- 인터페이스를 통해 추상화된 방식으로 데이터 수신
- 사용자 이벤트를 Presenter로 전달만 함
- UI와 관련된 로직만 포함

**예시** - MotionBuilderPageMVP:
```cpp
class MotionBuilderPageMVP : public QWidget, public IMotionBuilderView {
    // 데이터 표시 (IMotionBuilderView에서)
    void updatePointTable(const QVector<EditingPoint> &points) override;
    void updateTimeline(const QVector<EditingPoint> &points, double duration) override;
    
    // 사용자 이벤트 처리 (Presenter로 위임)
    void onAddPointClicked();  // -> m_presenter->onAddPoint()
    void onExportButtonClicked();  // -> m_presenter->onExportMotion()
};
```

### 3. Presenter (mvp/presenters/)

**책임**: View와 Model 간의 중개

- View의 사용자 이벤트 처리
- Model 업데이트 명령
- Model 데이터 변화 감지
- View 업데이트 지시

**특징**:
- Model과 View 간의 느슨한 결합
- View는 인터페이스로만 의존
- 이벤트 처리 로직 포함
- 데이터 변환 및 포매팅

**예시** - MotionBuilderPresenter:
```cpp
class MotionBuilderPresenter : public QObject {
    // View 이벤트 처리
    void onAddPoint(int axisNumber, const EditingPoint &point) {
        m_model->addPoint(axisNumber, point);  // Model 업데이트
        updateViewWithModel();  // View 업데이트
    }
    
    // Model 신호 처리
    void onModelMotionDataChanged() {
        updateViewWithModel();  // View 업데이트
    }
};
```

## 신호 흐름

### 1. 사용자가 버튼 클릭 시

```
View (사용자 클릭)
  ↓ (시그널 발생)
View의 슬롯 (onAddPointClicked)
  ↓ (함수 호출)
Presenter (onAddPoint)
  ↓ (메서드 호출)
Model (addPoint)
  ↓ (신호 발생)
Presenter (신호 수신)
  ↓ (함수 호출)
View (업데이트 메서드 호출)
  ↓ (UI 갱신)
화면 표시
```

### 2. Model 데이터 변경 시

```
Model (데이터 변경)
  ↓ (신호 발생 - motionDataChanged)
Presenter (신호 수신 - onModelMotionDataChanged)
  ↓ (함수 호출)
View (updatePointTable, updateTimeline 등)
  ↓ (UI 갱신)
화면 표시
```

## 주요 장점

### 1. 관심사의 분리
- Model: 데이터 처리만
- View: UI 표시만
- Presenter: 연결 로직만

### 2. 테스트 용이성
```cpp
// Model 단위 테스트 (UI 없이)
MotionBuilderModel model;
model.addPoint(1, point);
ASSERT_EQ(model.getAxisPoints(1).size(), 1);

// Presenter 테스트 (Mock View 사용)
MockMotionBuilderView mockView;
MotionBuilderPresenter presenter(&model, &mockView);
presenter.onAddPoint(1, point);
ASSERT_TRUE(mockView.updatePointTableCalled());
```

### 3. 유지보수성
- 각 계층이 독립적으로 변경 가능
- Model 변경이 View에 영향 없음
- View 리디자인이 Model에 영향 없음

### 4. 재사용성
- Model을 다른 UI(웹, 모바일)에서 재사용 가능
- View 인터페이스를 통해 다양한 View 구현 가능

### 5. 확장성
- 새로운 View 추가 시 Model과 Presenter는 수정 불필요
- 새로운 기능 추가 시 Model에만 추가하면 Presenter가 자동으로 처리

## 기존 코드와의 호환성

### 기존 구조 (MotionBuilderPage)
```
MainWindow
  └─ MotionBuilderPage (View + Model + Presenter 혼합)
```

### 새 구조 (MotionBuilderPageMVP)
```
MainWindow
  ├─ MotionBuilderModel (Model)
  ├─ MotionBuilderPresenter (Presenter)
  └─ MotionBuilderPageMVP (View)
```

기존 MotionBuilderPage는 유지하면서 새로운 MVP 구조를 점진적으로 마이그레이션할 수 있습니다.

## 사용 예시

### MainWindow에서의 사용

```cpp
// Model 생성
auto *model = new MotionBuilderModel(this);

// View 생성
auto *view = new MotionBuilderPageMVP(m_engine, this);

// Presenter 생성 및 연결
auto *presenter = new MotionBuilderPresenter(model, view, this);

// 의존성 주입
presenter->setAxisModel(m_axisModel);
presenter->setSessionManager(m_sessionMgr);

// View 설정
view->setModel(model);
view->setPresenter(presenter);

// 신호 연결
connect(presenter, &MotionBuilderPresenter::motionCreated,
        this, &MainWindow::onMotionCreated);
```

## 다른 페이지에 MVP 패턴 적용하기

각 페이지마다 다음 세 개의 파일을 생성하면 됩니다:

1. **Model** (`mvp/models/[PageName]Model.h/cpp`)
   - 데이터 처리 및 비즈니스 로직

2. **Presenter** (`mvp/presenters/[PageName]Presenter.h/cpp`)
   - View와 Model의 연결

3. **View** (`mvp/views/[PageName]View.h/cpp`)
   - UI 구현

각 View는 해당하는 인터페이스를 구현해야 합니다.

## CMakeLists.txt 업데이트

MVP 파일들을 빌드에 포함시키려면:

```cmake
# MVP 패턴 파일들
set(MVP_SOURCES
    mvp/models/MotionBuilderModel.h
    mvp/models/MotionBuilderModel.cpp
    mvp/presenters/MotionBuilderPresenter.h
    mvp/presenters/MotionBuilderPresenter.cpp
    mvp/views/IMotionBuilderView.h
    mvp/views/MotionBuilderPageMVP.h
    mvp/views/MotionBuilderPageMVP.cpp
)

# 프로젝트 소스에 추가
add_executable(PRISM_MCS_V1
    ${PROJECT_SOURCES}
    ${CORE_SOURCES}
    ${ENGINE_SOURCES}
    ${COMMON_UI_SOURCES}
    ${PAGE_SOURCES}
    ${MVP_SOURCES}
)
```

## 개선 항목

- [ ] CMakeLists.txt에 MVP 파일 추가
- [ ] 다른 페이지들도 MVP 패턴으로 리팩토링
- [ ] 단위 테스트 작성
- [ ] Mock View/Model 클래스 작성
- [ ] 프리젠터 신호 통합 테스트
