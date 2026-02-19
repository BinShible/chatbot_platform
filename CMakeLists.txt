cmake_minimum_required(VERSION 3.16)
project(chatbot_platform CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# إيجاد Drogon
find_package(Drogon REQUIRED)

# تعيين مسارات الملفات
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# ✅ البحث التلقائي عن جميع ملفات المصدر (لمنع نسيان ملفات)
file(GLOB_RECURSE SOURCES
    "main.cc"
    "controllers/*.cc"
    "filters/*.cc"
    "services/*.cc"
    "plugins/*.cc"
    "models/*.cc"
)

# ✅ تصفية الملفات غير المرغوب فيها
list(FILTER SOURCES EXCLUDE REGEX ".*/test/.*")
list(FILTER SOURCES EXCLUDE REGEX ".*_test\\.cc$")

# ✅ إضافة الـ executable
add_executable(${PROJECT_NAME} ${SOURCES})

# ✅ إنشاء الـ views من ملفات CSP
drogon_create_views(${PROJECT_NAME} 
    ${CMAKE_CURRENT_SOURCE_DIR}/views 
    ${CMAKE_CURRENT_BINARY_DIR}/views)

# ✅ تحديد خصائص الترجمة للأمان
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall -Wextra -Wpedantic
    -Werror=return-type
    -fstack-protector-strong
    -D_FORTIFY_SOURCE=2
)

# ✅ الروابط مع خيارات أمان إضافية
target_link_libraries(${PROJECT_NAME} PRIVATE 
    Drogon::Drogon
    -Wl,-z,relro
    -Wl,-z,now
    -Wl,-z,noexecstack
)

# ✅ المسارات
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/controllers
    ${CMAKE_CURRENT_SOURCE_DIR}/services
    ${CMAKE_CURRENT_SOURCE_DIR}/filters
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins
    ${CMAKE_CURRENT_SOURCE_DIR}/models
    ${CMAKE_CURRENT_BINARY_DIR}/views
)

# ✅ بناء ملفات الاختبار بشكل منفصل
option(BUILD_TESTS "Build test files" OFF)
if(BUILD_TESTS)
    file(GLOB_RECURSE TEST_SOURCES "test/*.cc")
    if(TEST_SOURCES)
        add_executable(chatbot_tests ${TEST_SOURCES})
        target_link_libraries(chatbot_tests PRIVATE Drogon::Drogon)
        target_include_directories(chatbot_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
        target_compile_options(chatbot_tests PRIVATE -Wall -Wextra)
    endif()
endif()

# ✅ معلومات التصحيح
message(STATUS "========================================")
message(STATUS "✅ Project: ${PROJECT_NAME}")
message(STATUS "📁 Source files found: ${SOURCES}")
message(STATUS "📁 Binary will be at: ${CMAKE_BINARY_DIR}/${PROJECT_NAME}")
message(STATUS "🔧 C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "🛡️ Security flags enabled")
message(STATUS "========================================")