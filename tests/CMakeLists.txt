# Unity lives under the fetched source dir. Expose an INTERFACE for tests.
set(UNITY_SRC ${unity_SOURCE_DIR}/src/unity.c)
set(UNITY_INC ${unity_SOURCE_DIR}/src)

if(NOT EXISTS ${UNITY_SRC})
    message(FATAL_ERROR "Unity source not found at ${UNITY_SRC}")
endif()

add_library(unity_lib STATIC ${UNITY_SRC})
target_include_directories(unity_lib PUBLIC ${UNITY_INC})
# Deliberately DO NOT link abus_warnings to Unity.

function(abus_add_test name)
    add_executable(${name} ${name}.c)
    target_link_libraries(${name} PRIVATE abus abus_warnings unity_lib)
    add_test(
        NAME    ${name}
        COMMAND ${name}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    )
endfunction()

abus_add_test(test_bitops)
abus_add_test(test_1553_parity)
abus_add_test(test_1553_command)
abus_add_test(test_1553_status)
abus_add_test(test_1553_bus)
abus_add_test(test_1553_rt)
abus_add_test(test_can_frame_2a)
abus_add_test(test_can_frame_2b)
abus_add_test(test_can_crc)
abus_add_test(test_bit_injector)
abus_add_test(test_bit_scenarios)
abus_add_test(test_end_to_end)
