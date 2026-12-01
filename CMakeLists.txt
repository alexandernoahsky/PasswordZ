cmake_minimum_required(VERSION 3.19)
project(PasswordZ VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets)
qt_standard_project_setup()

# Core generator logic, shared by the app and the tests (no GUI dependency).
add_library(passwordz_core STATIC
    src/passwordgenerator.cpp
    src/passwordgenerator.h
)
target_include_directories(passwordz_core PUBLIC src)
target_link_libraries(passwordz_core PUBLIC Qt::Core)

qt_add_executable(PasswordZ
    WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/secureclipboard.cpp
    src/secureclipboard.h
)
target_compile_definitions(PasswordZ PRIVATE PASSWORDZ_VERSION="${PROJECT_VERSION}")
target_link_libraries(PasswordZ PRIVATE passwordz_core Qt::Gui Qt::Widgets)

if(MSVC)
    target_compile_options(passwordz_core PRIVATE /W4)
    target_compile_options(PasswordZ PRIVATE /W4)
else()
    target_compile_options(passwordz_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(PasswordZ PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(tst_passwordgenerator tests/tst_passwordgenerator.cpp)
    target_link_libraries(tst_passwordgenerator PRIVATE passwordz_core Qt::Test)
    add_test(NAME passwordgenerator COMMAND tst_passwordgenerator)
endif()

include(GNUInstallDirs)
install(TARGETS PasswordZ
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

qt_generate_deploy_app_script(
    TARGET PasswordZ
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
