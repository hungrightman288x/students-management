cmake_minimum_required(VERSION 3.16)

project(StudentManagement LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()
enable_testing()

# Model va manager dung chung cho ca chuong trinh chinh lan test.
add_library(student_core STATIC
    src/models/Account.cpp
    src/models/CourseSection.cpp
    src/models/Date.cpp
    src/models/Enrollment.cpp
    src/models/Faculty.cpp
    src/models/Grade.cpp
    src/models/Student.cpp
    src/models/Subject.cpp
    src/models/Teacher.cpp
    src/managers/FileBatch.cpp
    src/managers/AccountManager.cpp
    src/managers/CourseSectionManager.cpp
    src/managers/EnrollmentManager.cpp
    src/managers/FacultyManager.cpp
    src/managers/Manager.cpp
    src/managers/StudentManager.cpp
    src/managers/SubjectManager.cpp
    src/managers/TeacherManager.cpp
    src/services/SchoolService.cpp
)

target_include_directories(student_core PUBLIC include)

# Giao dien Win32 (WinMain), chi build tren Windows.
if(WIN32)
    add_executable(student_management WIN32
        src/main.cpp
        src/ui/App.cpp
        src/ui/Controls.cpp
    )

    target_compile_definitions(student_management PRIVATE UNICODE _UNICODE)
    target_link_libraries(student_management PRIVATE student_core comctl32 gdi32 user32)

    # Lien ket tinh thu vien chuan khi dung MinGW de chay .exe khong can DLL kem theo.
    if(MINGW)
        target_link_options(student_management PRIVATE -static)
    endif()
endif()

# Test cho StudentManager (chuong trinh console).
add_executable(student_manager_tests test.cpp)
target_link_libraries(student_manager_tests PRIVATE student_core)

if(MINGW)
    target_link_options(student_manager_tests PRIVATE -static)
endif()

# Test cho SchoolService: phan quyen, sua diem, dang ky hoc, hoc bong (MinHeap).
add_executable(school_service_tests test_school_service.cpp)
target_link_libraries(school_service_tests PRIVATE student_core)
if(MINGW)
    target_link_options(school_service_tests PRIVATE -static)
endif()

add_test(NAME student_manager COMMAND student_manager_tests)
add_test(NAME school_service COMMAND school_service_tests)
