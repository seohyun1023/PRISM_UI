# PRISM MCS MVP 구조 완성 요약

## 📋 완료된 작업

### 1. 디렉토리 구조 생성
```
mvp/
├── models/                    # 데이터 처리 및 비즈니스 로직
│   ├── MotionBuilderModel.h
│   └── MotionBuilderModel.cpp
├── presenters/               # View와 Model 중개
│   ├── MotionBuilderPresenter.h
│   └── MotionBuilderPresenter.cpp
└── views/                    # UI 표시 전담
    ├── IMotionBuilderView.h   (인터페이스)
    ├── MotionBuilderPageMVP.h
    └── MotionBuilderPageMVP.cpp
```

### 2. Model 구현 (MotionBuilderModel)

**역할**: 모션 데이터의 저장, 조회, 수정 및 검증

**주요 메서드**:
- `getWorkingMotion()` - 작업 중인 모션 조회
- `addPoint()` - 포인트 추가
- `removePoint()` - 포인트 삭제
- `updatePoint()` - 포인트 수정
- `setAxisEnabled()` - 축 활성화 상태 설정
- `isValidMotion()` - 모션 유효성 검사
- `buildMotion()` - 최종 모션 생성

**신호**:
- `motionDataChanged()` - 모션 데이터 변경
- `axisPointsChanged(int)` - 특정 축의 포인트 변경
- `motionDurationChanged(double)` - 모션 기간 변경
- `validationStateChanged(bool)` - 검증 상태 변경

### 3. View 인터페이스 (IMotionBuilderView)

**목적**: Presenter와 View 간의 느슨한 결합

**주요 메서드**:
- `updateSessionList()` - 세션 목록 업데이트
- `updatePointTable()` - 포인트 테이블 업데이트
- `updateTimeline()` - 타임라인 업데이트
- `setExportButtonEnabled()` - 내보내기 버튼 활성화
- `showValidationError()` - 검증 오류 표시

### 4. Presenter 구현 (MotionBuilderPresenter)

**역할**: View 이벤트 처리 및 Model 업데이트

**주요 메서드**:
- `onSessionSelected()` - 세션 선택 처리
- `onAddPoint()` - 포인트 추가 처리
- `onExportMotion()` - 모션 내보내기 처리
- `onAxisEnableToggled()` - 축 활성화 토글 처리

**신호 처리**:
- Model의 데이터 변화 감지
- 변화에 따라 View 업데이트

### 5. View 구현 (MotionBuilderPageMVP)

**역할**: 순수 UI 표시만 담당

**특징**:
- IMotionBuilderView 인터페이스 구현
- 모든 비즈니스 로직은 Presenter로 위임
- UI 업데이트만 담당
- 사용자 이벤트를 Presenter로 전달

### 6. CMakeLists.txt 업데이트

MVP 파일들을 빌드 구성에 추가:
- `${MVP_MODEL_SOURCES}`
- `${MVP_PRESENTER_SOURCES}`
- `${MVP_VIEW_SOURCES}`
- `${MVP_SOURCES}` (종합)

### 7. 문서 작성

**MVP_ARCHITECTURE.md**
- MVP 패턴의 개념 및 구조 설명
- 각 계층의 책임 명확화
- 신호 흐름도 및 예시
- 장점 및 사용 방법
- CMakeLists.txt 예시

**MIGRATION_GUIDE.md**
- 단계별 마이그레이션 프로세스
- 각 페이지별 마이그레이션 방법
- 체크리스트 및 주의사항
- 마이그레이션 우선순위 제안

## 🎯 주요 개선 사항

### 1. 관심사의 분리
```
Before (혼합):
  Page = UI + 비즈니스 로직 + 데이터 처리

After (분리):
  View = UI만
  Presenter = 비즈니스 로직
  Model = 데이터 처리
```

### 2. 테스트 용이성
```cpp
// Model 단위 테스트 (UI 없이 가능)
MotionBuilderModel model;
model.addPoint(1, point);
ASSERT_EQ(model.getTotalPointCount(), 1);

// Presenter 테스트 (Mock View 사용)
MockMotionBuilderView mockView;
MotionBuilderPresenter presenter(&model, &mockView);
// ... 테스트
```

### 3. 재사용성
- Model: 다른 UI(웹, 모바일)에서 재사용 가능
- View 인터페이스: 다양한 View 구현 가능
- Presenter: 로직 재사용 용이

### 4. 유지보수성
- 각 계층이 독립적으로 변경 가능
- 변경의 영향 범위 최소화
- 버그 추적이 용이

### 5. 확장성
- 새로운 기능 추가 시 Model에만 추가
- Presenter가 자동으로 새 기능 처리
- View 수정 최소화

## 📊 신호 흐름도

### 사용자 입력 시
```
View (클릭)
  ↓
View 슬롯 (onAddPointClicked)
  ↓
Presenter 메서드 (onAddPoint)
  ↓
Model 메서드 (addPoint)
  ↓
Model 신호 (axisPointsChanged)
  ↓
Presenter 슬롯 (onModelAxisPointsChanged)
  ↓
View 메서드 (updatePointTable)
  ↓
화면 업데이트
```

### Model 데이터 변경 시
```
Model (데이터 수정)
  ↓
Model 신호 (motionDataChanged)
  ↓
Presenter 슬롯 (onModelMotionDataChanged)
  ↓
View 메서드 (updateUI)
  ↓
화면 업데이트
```

## 🔄 기존 코드와의 호환성

### 마이그레이션 전략
1. **기존 MotionBuilderPage 유지**: 기존 코드는 그대로 유지
2. **새로운 MVP 구조 추가**: 새로운 MotionBuilderPageMVP 추가
3. **점진적 마이그레이션**: 필요에 따라 기존 페이지를 MVP로 전환

### 공존 방식
```cpp
MainWindow::setupPages()
{
    // 기존 방식 (레거시)
    m_motionBuilderPage = new MotionBuilderPage(...);
    
    // MVP 방식 (새로운)
    auto *mvpPage = new MotionBuilderPageMVP(...);
    auto *presenter = new MotionBuilderPresenter(model, mvpPage);
    
    m_pageStack->addWidget(m_motionBuilderPage);
    m_pageStack->addWidget(mvpPage);
}
```

## 🚀 다음 단계

### 1. 다른 페이지 마이그레이션
각 페이지마다 다음 세 파일 생성:
- `mvp/models/[PageName]Model.h/cpp`
- `mvp/presenters/[PageName]Presenter.h/cpp`
- `mvp/views/I[PageName]View.h` + `[PageName]Page.h/cpp`

### 2. 우선순위
1. RecordingHubPage (복잡한 로직)
2. AxisConfigPage (중간 복잡도)
3. RangeLimitPage (중간 복잡도)
4. InitializationPage (간단)
5. OperationSettingsPage (간단)

### 3. 테스트 작성
- 각 Model에 대한 단위 테스트
- Presenter 통합 테스트
- Mock View를 사용한 Presenter 테스트

### 4. 리팩토링
- MainWindow를 MVP 패턴으로 리팩토링
- 공통 기능을 BasePresenter로 추상화
- 공통 View 기능을 BasePage로 추상화

## 📁 파일 목록

### 새로 생성된 파일
```
mvp/
├── MVP_ARCHITECTURE.md          # MVP 아키텍처 설명서
├── MIGRATION_GUIDE.md           # 마이그레이션 가이드
├── models/
│   ├── MotionBuilderModel.h
│   └── MotionBuilderModel.cpp
├── presenters/
│   ├── MotionBuilderPresenter.h
│   └── MotionBuilderPresenter.cpp
└── views/
    ├── IMotionBuilderView.h
    ├── MotionBuilderPageMVP.h
    └── MotionBuilderPageMVP.cpp
```

### 수정된 파일
```
CMakeLists.txt                    # MVP 소스 추가
```

## ✅ 검증 체크리스트

- [x] Model 클래스 완성
- [x] Presenter 클래스 완성
- [x] View 인터페이스 정의
- [x] View 구현 완성
- [x] CMakeLists.txt 업데이트
- [x] 아키텍처 문서 작성
- [x] 마이그레이션 가이드 작성
- [ ] 컴파일 테스트
- [ ] 기능 테스트
- [ ] 통합 테스트

## 🎓 학습 포인트

### MVP 패턴의 이점
1. **관심사 분리**: 각 계층이 단일 책임
2. **테스트 가능**: Model과 Presenter를 독립적으로 테스트
3. **유지보수성**: 버그 수정과 기능 추가가 용이
4. **재사용성**: Model을 다양한 View에서 사용 가능
5. **확장성**: 새로운 기능 추가가 간편

### Qt 시그널/슬롯 활용
- Model이 변경을 신호로 알림
- Presenter가 신호를 수신하여 처리
- View는 인터페이스를 통해 업데이트

### 인터페이스의 역할
- View 구현에 대한 의존성 제거
- Presenter가 View 인터페이스에만 의존
- Mock View를 쉽게 만들 수 있음

## 💡 팁과 주의사항

### 순환 참조 방지
```cpp
// ❌ 나쁜 예: 순환 참조
class Model {
    View *m_view;  // Model이 View에 의존 (안됨)
};

// ✅ 좋은 예: 일방향 의존
class Presenter {
    Model *m_model;
    IView *m_view;  // 인터페이스에만 의존
};
```

### 신호 중복 연결 방지
```cpp
// ❌ 나쁜 예
connect(m_model, ...);
// ... 나중에 다시
connect(m_model, ...);  // 중복 연결

// ✅ 좋은 예
disconnect(m_model, nullptr, this, nullptr);  // 먼저 해제
connect(m_model, ...);  // 그 후 연결
```

### 메모리 관리
```cpp
// ✅ 좋은 예: 부모-자식 관계 명확히
auto *model = new Model(this);      // MainWindow가 소유
auto *presenter = new Presenter(model, view, this);  // MainWindow가 소유
auto *view = new View(this);        // MainWindow가 소유
```

---

**작성 일시**: 2026년 2월 11일
**버전**: 1.0
**상태**: 완료
