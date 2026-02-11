# MVP 패턴 마이그레이션 가이드

## 개요

이 문서는 기존 페이지를 MVP 패턴으로 마이그레이션하는 방법을 설명합니다.

## 단계별 마이그레이션 프로세스

### Step 1: 인터페이스 정의 (mvp/views/I[PageName]View.h)

먼저 View 인터페이스를 정의합니다. 이 인터페이스는 Presenter가 View와 통신하는 방법을 정의합니다.

```cpp
#ifndef I[PAGENAME]VIEW_H
#define I[PAGENAME]VIEW_H

#include "../../core/[필요한 헤더들]"

class I[PageName]View
{
public:
    virtual ~I[PageName]View() = default;

    // 데이터 업데이트 메서드들
    virtual void updateUI() = 0;
    virtual void setData(const QString &data) = 0;
    
    // 상태 업데이트 메서드들
    virtual void setButtonEnabled(bool enabled) = 0;
    virtual void showMessage(const QString &message) = 0;
};

#endif
```

### Step 2: Model 구현 (mvp/models/[PageName]Model.h/cpp)

비즈니스 로직을 Model로 옮깁니다.

```cpp
// [PageName]Model.h
class [PageName]Model : public QObject
{
    Q_OBJECT

public:
    explicit [PageName]Model(QObject *parent = nullptr);

    // 데이터 접근자
    QString getData() const;
    
    // 데이터 수정자
    void setData(const QString &data);
    
    // 유효성 검사
    bool isValid() const;

signals:
    void dataChanged();
    void validationStateChanged(bool isValid);

private:
    QString m_data;
};

// [PageName]Model.cpp
[PageName]Model::[PageName]Model(QObject *parent)
    : QObject(parent)
{
}

// ... 메서드 구현
```

### Step 3: Presenter 구현 (mvp/presenters/[PageName]Presenter.h/cpp)

View와 Model을 연결합니다.

```cpp
// [PageName]Presenter.h
class [PageName]Presenter : public QObject
{
    Q_OBJECT

public:
    explicit [PageName]Presenter([PageName]Model *model, I[PageName]View *view, QObject *parent = nullptr);

    // View 이벤트 처리
    void onButtonClicked();
    void onDataChanged(const QString &data);

signals:
    void actionCompleted();

private slots:
    void onModelDataChanged();

private:
    [PageName]Model *m_model;
    I[PageName]View *m_view;
};

// [PageName]Presenter.cpp
[PageName]Presenter::[PageName]Presenter([PageName]Model *model, I[PageName]View *view, QObject *parent)
    : QObject(parent)
    , m_model(model)
    , m_view(view)
{
    connect(m_model, &[PageName]Model::dataChanged,
            this, &[PageName]Presenter::onModelDataChanged);
}

void [PageName]Presenter::onButtonClicked()
{
    // View 이벤트 처리
    m_model->setData("new data");
    // View 업데이트는 Model 신호 처리 슬롯에서
}

void [PageName]Presenter::onModelDataChanged()
{
    // Model이 변경되었을 때 View 업데이트
    m_view->setData(m_model->getData());
}
```

### Step 4: View 구현 (mvp/views/[PageName]Page.h/cpp)

기존 View 코드를 리팩토링합니다.

```cpp
// [PageName]Page.h
class [PageName]Page : public QWidget, public I[PageName]View
{
    Q_OBJECT

public:
    explicit [PageName]Page(QWidget *parent = nullptr);

    // I[PageName]View 구현
    void updateUI() override;
    void setData(const QString &data) override;
    void setButtonEnabled(bool enabled) override;
    void showMessage(const QString &message) override;

    // Presenter 설정
    void setPresenter([PageName]Presenter *presenter);

private slots:
    void onButtonClicked();

private:
    void setupUi();

    [PageName]Presenter *m_presenter = nullptr;
    // UI 컴포넌트들...
};

// [PageName]Page.cpp
[PageName]Page::[PageName]Page(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void [PageName]Page::setupUi()
{
    // UI 구성...
    connect(m_button, &QPushButton::clicked,
            this, &[PageName]Page::onButtonClicked);
}

void [PageName]Page::onButtonClicked()
{
    if (m_presenter) {
        m_presenter->onButtonClicked();
    }
}

void [PageName]Page::setData(const QString &data)
{
    m_dataEdit->setText(data);
}
```

### Step 5: CMakeLists.txt 업데이트

새로운 파일들을 빌드에 추가합니다.

```cmake
# 기존 코드에 MVP 파일들 추가
set(MVP_MODEL_SOURCES
    ${MVP_MODEL_SOURCES}
    mvp/models/[PageName]Model.h
    mvp/models/[PageName]Model.cpp
)

set(MVP_PRESENTER_SOURCES
    ${MVP_PRESENTER_SOURCES}
    mvp/presenters/[PageName]Presenter.h
    mvp/presenters/[PageName]Presenter.cpp
)

set(MVP_VIEW_SOURCES
    ${MVP_VIEW_SOURCES}
    mvp/views/I[PageName]View.h
    mvp/views/[PageName]Page.h
    mvp/views/[PageName]Page.cpp
)
```

### Step 6: MainWindow 통합

MainWindow에서 MVP 구조를 사용합니다.

```cpp
// MainWindow에서 MVP 페이지 생성
void MainWindow::setupPages()
{
    // 기존 방식
    // m_page = new OldPage(...);
    
    // MVP 방식
    auto *model = new [PageName]Model(this);
    auto *view = new [PageName]Page(this);
    auto *presenter = new [PageName]Presenter(model, view, this);
    
    view->setPresenter(presenter);
    m_pageStack->addWidget(view);
}
```

## 마이그레이션 체크리스트

각 페이지마다 다음 항목들을 확인하세요:

### 분석 단계
- [ ] 페이지의 모든 기능 파악
- [ ] 데이터 흐름 분석
- [ ] UI 컴포넌트 정리
- [ ] 사용자 이벤트 목록화

### 구현 단계
- [ ] View 인터페이스 정의 (IxxxView.h)
- [ ] Model 구현 (xxxModel.h/cpp)
  - [ ] 데이터 저장소 정의
  - [ ] 데이터 접근 메서드 구현
  - [ ] 비즈니스 로직 구현
  - [ ] 신호 정의 및 발생
- [ ] Presenter 구현 (xxxPresenter.h/cpp)
  - [ ] Model/View 참조 저장
  - [ ] View 이벤트 핸들러 구현
  - [ ] Model 신호 처리 구현
  - [ ] View 업데이트 로직 구현
- [ ] View 리팩토링 (xxxPage.h/cpp)
  - [ ] UI 구성 (setupUi)
  - [ ] 신호 연결
  - [ ] Presenter 위임
  - [ ] View 인터페이스 구현

### 통합 단계
- [ ] CMakeLists.txt 업데이트
- [ ] MainWindow에 통합
- [ ] 컴파일 확인
- [ ] 기능 테스트
- [ ] 기존 페이지와 호환성 확인

### 테스트 단계
- [ ] 모든 UI 요소 테스트
- [ ] 데이터 저장/로드 테스트
- [ ] 유효성 검사 테스트
- [ ] 신호/슬롯 동작 확인
- [ ] 에러 처리 테스트

## 일반적인 패턴

### 사용자 입력 처리

```cpp
// View에서
void xxxPage::onInputChanged(const QString &text)
{
    if (m_presenter) {
        m_presenter->onInputChanged(text);
    }
}

// Presenter에서
void xxxPresenter::onInputChanged(const QString &text)
{
    m_model->updateData(text);
}

// Model이 신호 발생
// Presenter가 신호 수신
// View 업데이트
```

### 데이터 표시 업데이트

```cpp
// Model에서 신호 발생
void xxxModel::dataChanged()
{
    emit dataUpdated();
}

// Presenter에서 신호 수신
void xxxPresenter::onModelDataUpdated()
{
    m_view->setData(m_model->getData());
}

// View에서 업데이트
void xxxPage::setData(const Data &data)
{
    m_label->setText(data.toString());
}
```

### 유효성 검사 표시

```cpp
// Model에서
bool xxxModel::isValid() const
{
    return !m_data.isEmpty();
}

// Presenter에서
void xxxPresenter::updateValidationState()
{
    m_view->setButtonEnabled(m_model->isValid());
}

// View에서
void xxxPage::setButtonEnabled(bool enabled)
{
    m_submitBtn->setEnabled(enabled);
}
```

## 기존 코드와 새로운 코드의 공존

마이그레이션 기간에 기존 코드와 새로운 MVP 코드가 공존할 수 있습니다:

```cpp
// MainWindow.cpp
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    // 기존 방식 (레거시)
    m_oldPage = new OldPage(m_engine, this);
    
    // MVP 방식 (새로운)
    auto *model = new NewPageModel(this);
    auto *view = new NewPageView(this);
    auto *presenter = new NewPagePresenter(model, view, this);
    view->setPresenter(presenter);
    
    m_pageStack->addWidget(m_oldPage);
    m_pageStack->addWidget(view);
}
```

## 주의사항

1. **순환 참조 방지**
   - View가 Model에 직접 접근하지 않기
   - Model이 View에 의존하지 않기

2. **신호 중복 연결 방지**
   - setPresenter() 호출 시점에 주의
   - Model 신호는 한 번만 연결

3. **메모리 관리**
   - Model, Presenter, View의 소유권 명확히 하기
   - 부모 객체를 올바르게 설정

4. **테스트 용이성**
   - Model은 Qt 의존성 최소화
   - Mock View를 쉽게 만들 수 있는 구조

## 마이그레이션 우선순위 제안

1. **먼저**: 복잡한 로직이 있는 페이지 (MotionBuilderPage, RecordingHubPage)
2. **다음**: 중간 복잡도 페이지 (AxisConfigPage, RangeLimitPage)
3. **마지막**: 간단한 페이지 (OperationSettingsPage, InitializationPage)

## 문의 및 도움

MVP 패턴 적용 중 문제가 발생하면:

1. MVP_ARCHITECTURE.md 참고
2. MotionBuilderPageMVP의 구현 예시 참고
3. 개념적 어려움이 있으면 다시 정리
