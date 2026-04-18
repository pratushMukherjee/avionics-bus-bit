# Strict C11 warnings, applied via INTERFACE library to project targets only.
# Do NOT link this to FetchContent-imported third-party targets.

add_library(abus_warnings INTERFACE)

target_compile_features(abus_warnings INTERFACE c_std_11)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(abus_warnings INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -Wshadow
        -Wconversion
        -Wsign-conversion
        -Wdouble-promotion
        -Wformat=2
        -Wnull-dereference
        -Wmissing-prototypes
        -Wmissing-declarations
        -Wstrict-prototypes
        -Wold-style-definition
    )
elseif(MSVC)
    target_compile_options(abus_warnings INTERFACE /W4 /WX)
endif()
