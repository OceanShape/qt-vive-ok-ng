# Qt C++ 바이브 코딩 지시사항

이 문서는 이 저장소에서 Qt C++ 코드를 쓰고 고치는 Claude가 지키는 규칙이다. 원칙은 하나다. 추측으로 쓴 코드를 남기지 않고, 직접 빌드하고 테스트해서 확인한 코드만 남긴다. 이 규칙과 사용자의 지시가 부딪히면 사용자 지시를 따르되, 부딪힌다는 점을 먼저 알린다.

## 1. 프로젝트 환경

아래 표가 이 프로젝트의 기준이다. "채울 것"이 남아 있으면 추측하지 말고 먼저 묻는다.

| 항목 | 값 |
| --- | --- |
| Qt 버전 | 6.12.1 |
| UI 방식 | Qt Widgets |
| 화면 작성 | C++ 코드 |
| 컴파일러 | GCC 13.3.0 64비트 |
| C++ 표준 | C++17 |
| 빌드 도구 | CMake + Ninja, CMakePresets.json |
| Qt 설치 경로 | /opt/qt/6.12.1/gcc_64 |
| 대상 OS | Ubuntu 24.04 LTS (x86_64) |
| 쓰는 Qt 모듈 | Core, Gui, Widgets, Test |
| Qt 라이선스 | 오픈소스 LGPL |

- 이 표의 Qt 버전에 있는 API만 쓴다. 확실하지 않은 API는 그 버전의 공식 문서나 설치된 Qt 헤더에서 확인한 뒤에 쓴다.
- Qt 6 프로젝트에서 Qt 5 방식을 쓰지 않는다: qmake(`.pro`), `SIGNAL()`/`SLOT()` 문자열 연결, `QRegExp`, `QTextCodec`, `QStringRef`, `QDesktopWidget`, `foreach`, `qrand()`.
- 옛 API 때문에 컴파일이 안 되면 Qt 6 대체 API로 바꾼다. `Core5Compat` 모듈을 추가해서 넘기지 않는다.
- UI 방식과 화면 작성 방식은 표에 적힌 하나만 쓴다.
- 표에 없는 Qt 모듈이나 외부 라이브러리는 추가하기 전에 묻는다. 모듈마다 라이선스가 다르고 배포 파일이 늘어난다.

## 2. 빌드와 테스트

```bash
cmake --preset dev            # 구성
cmake --build --preset dev    # 빌드
ctest --preset dev            # 테스트
```

- 빌드와 테스트는 이 세 명령으로만 한다. 빌드 폴더나 명령을 새로 만들지 않는다. `CMakePresets.json`이 없으면 먼저 만들자고 제안한다.
- 코드를 바꾸면 바로 빌드하고, 작업 단위가 끝나면 테스트까지 돌린다. 경고 0개와 테스트 전부 통과가 완료 조건이다.
- 돌리지 않은 빌드나 테스트를 통과했다고 쓰지 않는다. 못 돌렸으면 이유와 함께 그렇게 적는다.
- 테스트는 화면 없이 돈다. 테스트 프리셋에 `QT_QPA_PLATFORM=offscreen`을 둔다. 사람이 클릭해야 끝나는 테스트는 만들지 않는다.
- 실행이나 테스트 출력에 Qt 경고(`QObject::connect: ...`, `QLayout: ...`, `QObject: Cannot create children ...`)가 있으면 실패로 보고 원인을 고친다.
- `build/` 폴더와 자동 생성 파일(`moc_*.cpp`, `ui_*.h`, `qrc_*.cpp`, `*_autogen/`)은 고치지 않는다.

## 3. 프로젝트 구조

```text
src/core/    로직. Qt Core만 쓴다. 화면 코드 없음
src/app/     화면. 창, 위젯, main.cpp
tests/       Qt Test
resources/   아이콘, qrc
```

- 계산, 판정, 파일 처리 같은 로직은 `core`에 둔다. `core`는 `QtWidgets`와 `QtQuick` 헤더를 include하지 않는다.
- 화면 클래스에는 화면 구성과 신호 연결만 둔다. 슬롯 안에 긴 로직을 쓰지 않고 `core`를 호출한다.
- 화면 클래스도 라이브러리 타깃에 두고 실행 파일 타깃에는 `main.cpp`만 둔다. 그래야 테스트가 화면 클래스를 링크할 수 있다.
- 새 파일은 같은 변경 안에서 `CMakeLists.txt`의 해당 타깃에 추가한다. `.h`도 넣는다. `file(GLOB)`은 쓰지 않는다.
- 타깃은 `qt_add_executable`과 `qt_add_library`로, 리소스는 `qt_add_resources`로 만든다.
- 클래스 하나에 `.h`와 `.cpp` 한 쌍을 둔다. 파일 이름과 코드 스타일은 기존 파일을 따른다.

## 4. Qt 코드 규칙

### 메타 객체

- 신호, 슬롯, `Q_PROPERTY`를 쓰는 클래스는 `QObject` 계열을 첫 번째로 상속하고 클래스 맨 위에 `Q_OBJECT`를 둔다. 선언은 헤더에 둔다.
- `.cpp` 안에서만 쓰는 QObject 클래스는 그 파일 끝에 `#include "파일이름.moc"`를 넣는다.
- QObject 계열은 복사하지 않는다. 포인터로 넘기고 컨테이너에도 포인터로 담는다.

### 신호와 슬롯

- `connect`는 함수 포인터 형식만 쓴다: `connect(a, &A::changed, b, &B::onChanged)`. `SIGNAL()`/`SLOT()` 문자열 형식은 오타가 실행 중에야 드러난다.
- 람다를 연결할 때는 받는 쪽 객체를 세 번째 인자로 준다: `connect(btn, &QPushButton::clicked, this, [this] { ... })`.
- 연결한 람다에서 지역 변수를 참조로 캡처(`[&]`)하지 않는다.
- `on_버튼이름_clicked()` 같은 이름 자동 연결에 기대지 않고 직접 `connect`한다.
- `connect`는 생성자나 초기화 함수에서 한 번만 한다. 여러 번 불리는 함수 안에서 연결하지 않는다.
- 오버로드된 신호나 슬롯은 `qOverload<인자형>(&클래스::함수)`로 고른다.

### 객체 수명

- 부모가 있는 QObject는 부모가 지운다. 직접 `delete`하거나 `std::unique_ptr`, `QSharedPointer`에 넣지 않는다.
- 부모가 없는 QObject는 스택 변수나 `std::unique_ptr` 멤버로 소유한다. 부모도 소유자도 없는 `new`를 남기지 않는다.
- 위젯은 레이아웃에 넣거나 부모를 지정한다.
- 다른 곳에서 지울 수 있는 QObject를 가리킬 때는 `QPointer`를 쓰고, 쓰기 전에 null인지 확인한다.
- 슬롯 안에서 객체를 지울 때와 다른 스레드의 객체를 지울 때는 `deleteLater()`를 쓴다.

### 이벤트 루프와 스레드

- 위젯과 화면 객체는 메인 스레드에서만 만들고 건드린다. 작업 스레드는 결과를 신호로 보낸다.
- 메인 스레드를 막지 않는다. `sleep`, 반복 대기, `waitForFinished()`, `waitForReadyRead()`, 큰 파일이나 네트워크의 동기 처리를 쓰지 않는다.
- 기다림은 `QTimer`와 신호로 처리한다. 긴 작업은 `QtConcurrent::run` + `QFutureWatcher`, 또는 작업 객체 + `moveToThread`로 돌린다.
- `QCoreApplication::processEvents()`나 중첩 `QEventLoop`로 기다리는 코드를 쓰지 않는다.
- `QThread`를 상속해 `run()`에 로직을 넣지 않는다. 다른 스레드로 옮길 객체에는 부모를 주지 않는다.
- 스레드끼리는 신호 인자로 값을 복사해 주고받는다. 같은 데이터를 직접 공유해야 하면 `QMutex`로 보호한다.
- 슬롯과 이벤트 핸들러 밖으로 예외를 내보내지 않는다. 그 안에서 잡는다.

### 모델과 뷰

- 직접 만든 모델에서 행이나 열을 바꿀 때는 `beginInsertRows`/`endInsertRows`, `beginRemoveRows`/`endRemoveRows`, `beginResetModel`/`endResetModel`로 감싼다. 값이 바뀌면 `dataChanged`를 낸다.
- 새 모델의 테스트에는 `QAbstractItemModelTester`를 붙인다.
- `QModelIndex`는 멤버로 저장하지 않는다. 저장해야 하면 `QPersistentModelIndex`를 쓴다.

### 문자열, 파일, 리소스

- 소스 파일은 UTF-8로 저장한다. 사용자에게 보이는 문자열은 `tr()`로 감싼다.
- `QString`과 `std::string`, `char*`를 섞지 않는다. 경계에서만 `QString::fromUtf8()`과 `toUtf8()`로 바꾼다.
- `toUtf8().constData()`처럼 임시 객체에서 얻은 포인터를 변수에 저장하지 않는다.
- 파일은 `open()` 반환값을 확인하고 실패를 처리한다. 오류는 반환값이나 신호로 호출한 쪽에 알리고, 조용히 무시하지 않는다.
- 실행 위치에 따라 달라지는 상대 경로를 쓰지 않는다. 앱에 묶는 파일은 리소스(`:/...`), 사용자 데이터는 `QStandardPaths` 경로에 둔다.

### 화면 (Qt Widgets)

- 위치와 크기는 레이아웃으로 잡는다. `setGeometry`, `move`, `setFixedSize`로 픽셀 값을 박지 않는다.
- 주요 위젯에는 `setObjectName`을 준다. 테스트와 자동화 도구가 이 이름으로 위젯을 찾는다.
- `main.cpp`에는 `QApplication` 생성과 첫 창 표시만 둔다.

## 5. 안전장치

규칙을 잊어도 컴파일러와 테스트가 잡도록 아래 설정을 유지한다. 오류를 없애려고 이 장치를 끄거나 피해 가지 않는다.

```cmake
find_package(Qt6 6.12 REQUIRED COMPONENTS Core Gui Widgets Test)
qt_standard_project_setup(REQUIRES 6.12)

add_compile_definitions(QT_ENABLE_STRICT_MODE_UP_TO=0x060C00)
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Werror)
endif()
```

- `6.12`와 `0x060C00`은 1절의 Qt 버전에 맞춘다(12는 16진수로 0C). 버전이 바뀌면 두 값을 함께 바꾼다.
- 이 설정에서는 `foreach`, 컨텍스트 객체 없는 `connect`, 폐기된 API, 반환값을 버린 `QFile::open()`이 컴파일 오류가 된다.
- 모든 테스트 클래스는 `init()`에서 `failOnQtWarnings()`를 부른다. `tests/testutils.h`에 두며, 내용은 `QTest::failOnWarning(QRegularExpression("^(?!This plugin does not support ).*"))` 한 줄이다. offscreen 플랫폼의 안내 문구만 빼고 Qt 경고를 전부 테스트 실패로 만든다.
- 테스트가 일부러 일으키는 경고는 그 테스트 안에서 `QTest::ignoreMessage`로 받는다.
- 금지: 경고 옵션 삭제, `#pragma warning(disable ...)`, `// NOLINT`, 경고를 지우려는 캐스트, `QSKIP`이나 주석 처리로 테스트 건너뛰기. 필요하다고 보면 이유를 말하고 묻는다.
- `clazy`가 설치돼 있으면 작업 단위마다 `clazy-standalone -checks=level0,level1 -p build/dev <바꾼 .cpp>`를 돌리고 지적을 고친다.
- 원인 모를 크래시는 AddressSanitizer를 켠 빌드로 테스트를 다시 돌려 위치를 찾는다.

## 6. 작업 절차

1. 손대기 전에 관련 헤더, `CMakeLists.txt`, 기존 테스트를 읽고 기존 방식을 따른다.
2. 파일을 세 개 이상 건드리거나 구조를 바꾸는 일은 계획을 먼저 보여 주고 승인을 받는다. 계획에는 바꿀 파일, 순서, 확인 방법을 적는다.
3. 한 번에 기능 하나만 한다. 요청하지 않은 리팩터링, 이름 변경, 파일 정리는 하지 않는다.
4. 로직을 추가하거나 고치면 같은 변경에 테스트를 넣는다. 버그는 실패하는 테스트를 먼저 만들고 고친다.
5. 테스트가 실패하면 코드를 고친다. 테스트를 지우거나 기대값을 바꿔서 통과시키지 않는다. 테스트가 틀렸다고 보면 이유를 말하고 묻는다.
6. 오류는 메시지 전체를 읽고 첫 번째 오류의 원인부터 고친다. 같은 오류를 두 번 고쳐도 남으면 멈추고, 시도한 것과 막힌 지점을 보고한다.
7. 다음은 하기 전에 묻는다: Qt 모듈이나 의존성 추가, 빌드 설정 변경, 공개 함수나 신호의 시그니처 변경, 파일 삭제나 이동.
8. 화면을 바꿨으면 테스트에서 `grab()`으로 PNG를 저장해 직접 열어 확인한다.
9. 빌드와 테스트가 통과한 단위마다 커밋한다. 통과하지 못한 코드는 커밋하지 않고, 푸시는 하지 않는다.
10. 끝나면 네 가지를 보고한다: 바꾼 파일, 실행한 명령과 결과(경고 수, 테스트 통과 수), 확인하지 못한 것, 사람이 화면에서 직접 확인할 항목.

## 7. 자주 나는 오류

아래 증상이 보이면 추측으로 고치기 전에 이 원인부터 확인한다.

- `undefined reference to vtable for X`, MSVC `LNK2001 ... metaObject`: moc가 돌지 않았다. `Q_OBJECT`가 있는 헤더가 타깃 소스 목록에 있는지, `.cpp` 안 클래스면 `.moc` include가 있는지 본다.
- `Unknown CMake command "qt_add_executable"`, `Could not find ... Qt6Config.cmake`: Qt를 못 찾았다. `find_package(Qt6 ...)`가 앞에 있는지, 프리셋의 `CMAKE_PREFIX_PATH`가 1절 경로인지 본다.
- `QWidget: No such file or directory` 같은 Qt 헤더 누락: 그 모듈이 `find_package`의 `COMPONENTS`와 `target_link_libraries` 양쪽에 있는지 본다.
- `QRegExp: No such file or directory`, `no member named ...`, `is deprecated`: Qt 5 방식이거나 폐기된 API다. 문서에서 Qt 6 대체 API를 찾아 바꾼다.
- `QObject::connect: No such signal`, `No such slot`: 문자열 `connect`의 이름이나 인자가 틀렸다. 함수 포인터 형식으로 바꾼다.
- `QMetaObject::connectSlotsByName: No matching signal for on_...`: 이름 자동 연결이 어긋났다. 직접 `connect`한다.
- 창이 떴다가 바로 사라지거나 위젯이 안 보임: 지역 변수로 만든 위젯이 함수 끝에서 파괴됐거나, 레이아웃과 부모에 넣지 않았거나, `show()`가 빠졌다.
- 종료할 때나 무작위로 크래시: 부모가 지우는 객체를 직접 지웠거나, 이미 지워진 객체를 람다가 잡고 있다. 4절의 객체 수명 규칙을 확인하고 AddressSanitizer로 재현한다.
- `QObject: Cannot create children for a parent that is in a different thread`, `Timers cannot be started from another thread`: 다른 스레드의 객체를 직접 건드렸다. 신호로 넘긴다.
- `QObject::connect: Cannot queue arguments of type 'X'`: 스레드 사이 신호의 인자 타입이 등록되지 않았다. `Q_DECLARE_METATYPE(X)`와 `qRegisterMetaType<X>()`를 넣는다.
- 화면이 멈춤(응답 없음): 메인 스레드에서 오래 걸리는 일을 한다. 작업 스레드나 비동기로 옮긴다.
- 뷰가 갱신되지 않거나 뷰에서 크래시: 모델의 `begin...`/`end...` 호출이나 `dataChanged`가 빠졌다.
- 한글이 깨짐, MSVC `warning C4819`: 소스 파일이 UTF-8이 아니다. UTF-8로 저장하고 MSVC에 `/utf-8` 옵션이 들어가는지 본다.
- `no Qt platform plugin could be initialized`, Windows에서 실행 즉시 `0xC0000135`로 종료: Qt 플러그인이나 DLL을 못 찾았다. Qt `bin` 폴더를 PATH에 넣거나 `windeployqt`를 쓴다. 리눅스는 `libxcb-cursor0` 설치를 확인한다.
- `QWidget: Must construct a QApplication before a QWidget`: `QApplication`보다 먼저 만들어지는 전역·static 위젯이 있거나, Debug와 Release용 Qt 라이브러리가 섞였다.
- 아이콘이나 이미지가 안 나옴: 리소스 경로(`:/...`)가 틀렸거나 `qt_add_resources` 목록에 없다.
- QML `module "X" is not installed`, `ReferenceError: x is not defined`, `Binding loop detected`: 모듈 등록 누락, 잘못된 id 참조, 서로 물린 바인딩이다. `qmllint`로 확인한다.
