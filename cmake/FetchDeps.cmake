# Fetch external dependencies via FetchContent.
# These targets must NOT inherit our strict warnings.

include(FetchContent)

set(UNITY_VERSION "v2.6.0")

FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG        ${UNITY_VERSION}
    GIT_SHALLOW    TRUE
)

# Unity exposes its own CMakeLists.txt; configure as loose C99 to avoid warning noise.
FetchContent_MakeAvailable(unity)
