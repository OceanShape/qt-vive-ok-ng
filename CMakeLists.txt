cmake_minimum_required(VERSION 3.21)
project(OkNgJudge VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.12 REQUIRED COMPONENTS Core Gui Widgets Test)
qt_standard_project_setup(REQUIRES 6.12)

# 안전장치: 폐기 API, foreach, 컨텍스트 없는 connect 등을 컴파일 단계에서 막는다
add_compile_definitions(QT_ENABLE_STRICT_MODE_UP_TO=0x060C00)
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Werror)
endif()

# 로직: 화면 없이 테스트할 수 있게 라이브러리로 둔다
qt_add_library(core STATIC
    src/core/judge.h src/core/judge.cpp)
target_include_directories(core PUBLIC src)
target_link_libraries(core PUBLIC Qt6::Core)

# 화면 클래스도 라이브러리로 두고, 실행 파일에는 main.cpp만 둔다
qt_add_library(appui STATIC
    src/app/mainwindow.h src/app/mainwindow.cpp)
target_link_libraries(appui PUBLIC core Qt6::Widgets)

qt_add_executable(app src/app/main.cpp)
target_link_libraries(app PRIVATE appui)

enable_testing()
add_subdirectory(tests)
