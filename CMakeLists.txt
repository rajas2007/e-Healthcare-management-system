cmake_minimum_required(VERSION 3.16)
project(EHealthcare VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# OpenSSL (or Windows CNG on Windows when OpenSSL is not installed) provides PBKDF2 password hashing.
if(WIN32)
    find_package(OpenSSL QUIET)
else()
    find_package(OpenSSL REQUIRED)
endif()

add_library(ehc_core STATIC
    src/domain/Date.cpp
    src/domain/Format.cpp
    src/domain/Person.cpp
    src/domain/Clinical.cpp
    src/repositories/file/FileTable.cpp
    src/repositories/file/FileRepositories.cpp
    src/services/Permissions.cpp
    src/services/Validation.cpp
    src/services/PasswordHasher.cpp
    src/services/AuthenticationService.cpp
    src/services/PatientService.cpp
    src/services/DoctorService.cpp
    src/services/AppointmentService.cpp
    src/services/RecordService.cpp
    src/services/BillingService.cpp
    src/services/ReportService.cpp
    src/app/DataPath.cpp)
target_include_directories(ehc_core PUBLIC src)
if(OPENSSL_FOUND)
    target_link_libraries(ehc_core PUBLIC OpenSSL::Crypto)
elseif(WIN32)
    target_compile_definitions(ehc_core PRIVATE EHC_USE_WIN_CNG)
    target_link_libraries(ehc_core PUBLIC bcrypt)
endif()

add_executable(ehealthcare src/main.cpp src/ui/Console.cpp src/ui/ConsoleApp.cpp)
target_link_libraries(ehealthcare PRIVATE ehc_core)

if(MSVC)
    target_compile_options(ehc_core PRIVATE /W4)
    target_compile_options(ehealthcare PRIVATE /W4)
else()
    target_compile_options(ehc_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(ehealthcare PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(ehc_tests tests/tests.cpp)
target_link_libraries(ehc_tests PRIVATE ehc_core)
add_test(NAME ehc_tests COMMAND ehc_tests)
