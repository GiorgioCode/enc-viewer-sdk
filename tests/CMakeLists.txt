# CMakeLists.txt — Contratos de CPU, renderizado opcional e integración de consumidores externos.
# EGL se solicita para CTest gráfico; con ejemplos, se ofrece además un ejecutable manual GLFW.
add_executable(enc-navigation-test navigation_edge_test.cpp)
target_include_directories(enc-navigation-test PRIVATE "${enc_sdk_SOURCE_DIR}/src")
target_link_libraries(enc-navigation-test PRIVATE enc::viewer)
add_test(NAME enc-navigation COMMAND enc-navigation-test)

add_executable(enc-core-test core_test.cpp)
target_link_libraries(enc-core-test PRIVATE enc::viewer)
add_test(NAME enc-cpu COMMAND enc-core-test "${enc_sdk_SOURCE_DIR}/sample-charts" "${CMAKE_CURRENT_BINARY_DIR}/cpu-data")

add_executable(enc-advanced-test advanced_test.cpp)
target_link_libraries(enc-advanced-test PRIVATE enc::viewer)
add_test(NAME enc-advanced COMMAND enc-advanced-test "${enc_sdk_SOURCE_DIR}/sample-charts")
add_executable(enc-contacts-test contacts_test.cpp)
target_link_libraries(enc-contacts-test PRIVATE enc::viewer)
add_test(NAME enc-contacts COMMAND enc-contacts-test)
add_executable(enc-military-test military_test.cpp)
target_link_libraries(enc-military-test PRIVATE enc::viewer)
add_test(NAME enc-military COMMAND enc-military-test)

if(ENC_BUILD_RENDER_TESTS)
    find_package(OpenGL REQUIRED COMPONENTS OpenGL EGL)
    add_executable(enc-military-render-test military_render_test.cpp test_support.cpp)
    target_link_libraries(enc-military-render-test PRIVATE enc::viewer OpenGL::GL OpenGL::EGL)
    add_test(NAME enc-military-render COMMAND enc-military-render-test "${CMAKE_CURRENT_BINARY_DIR}/military-captures")
    set_tests_properties(enc-military-render PROPERTIES ENVIRONMENT "LIBGL_ALWAYS_SOFTWARE=1")
elseif(ENC_BUILD_EXAMPLES)
    # Verificación manual con el contexto del escritorio, sin imponerlo al preset CPU.
    add_executable(enc-military-render-test military_render_test.cpp)
    target_compile_definitions(enc-military-render-test PRIVATE ENC_MILITARY_TEST_GLFW)
    target_link_libraries(enc-military-render-test PRIVATE enc::viewer OpenGL::GL glfw)
endif()

if(ENC_BUILD_RENDER_TESTS)
    add_executable(enc-render-test render_test.cpp test_support.cpp fixtures.cpp)
    target_link_libraries(enc-render-test PRIVATE enc::viewer GDAL::GDAL OpenGL::GL OpenGL::EGL Threads::Threads)
    add_test(NAME enc-render COMMAND enc-render-test "${enc_sdk_SOURCE_DIR}/sample-charts" "${CMAKE_CURRENT_BINARY_DIR}/captures")
    set_tests_properties(enc-render PROPERTIES ENVIRONMENT "LIBGL_ALWAYS_SOFTWARE=1")
    add_executable(enc-presentation-test presentation_test.cpp test_support.cpp fixtures.cpp)
    target_include_directories(enc-presentation-test PRIVATE "${enc_sdk_SOURCE_DIR}/src")
    target_link_libraries(enc-presentation-test PRIVATE enc::viewer GDAL::GDAL OpenGL::GL OpenGL::EGL Threads::Threads)
    add_test(NAME enc-presentation COMMAND enc-presentation-test "${CMAKE_CURRENT_BINARY_DIR}/captures")
    set_tests_properties(enc-presentation PROPERTIES ENVIRONMENT "LIBGL_ALWAYS_SOFTWARE=1")
endif()

# El hueco geométrico requiere inspeccionar la teselación privada; no necesita un contexto.
add_executable(enc-geometry-test geometry_test.cpp)
target_include_directories(enc-geometry-test PRIVATE "${enc_sdk_SOURCE_DIR}/src")
target_link_libraries(enc-geometry-test PRIVATE enc::viewer GDAL::GDAL OpenGL::GL)
add_test(NAME enc-geometry COMMAND enc-geometry-test)
foreach(consumer IN ITEMS package subproject)
    add_test(NAME enc-${consumer} COMMAND "${CMAKE_COMMAND}"
        "-DENC_SOURCE=${enc_sdk_SOURCE_DIR}" "-DENC_BINARY=${enc_sdk_BINARY_DIR}"
        "-DENC_COMPILER=${CMAKE_CXX_COMPILER}" "-DENC_CONFIG=$<CONFIG>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/${consumer}_test.cmake")
endforeach()

# Python sólo añade verificaciones de desarrollo, nunca dependencias al paquete exportado.
find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND AND NOT MSVC)
    add_test(NAME enc-headers COMMAND "${Python3_EXECUTABLE}"
        "${enc_sdk_SOURCE_DIR}/tools/check_public_headers.py" "--compiler=${CMAKE_CXX_COMPILER}"
        "--include=${enc_sdk_SOURCE_DIR}/include" "--generated=${enc_sdk_BINARY_DIR}/generated/include")
    add_test(NAME enc-repository COMMAND "${Python3_EXECUTABLE}" "${enc_sdk_SOURCE_DIR}/tools/check_repository.py")
endif()

add_executable(enc-ownship-test ownship_test.cpp)
target_include_directories(enc-ownship-test PRIVATE "${enc_sdk_SOURCE_DIR}/src")
target_link_libraries(enc-ownship-test PRIVATE enc::viewer)
add_test(NAME enc-ownship COMMAND enc-ownship-test)

add_executable(enc-simulator-test simulator_test.cpp ../examples/simulator/simulator.cpp ../examples/common/radar_scenario.cpp)
target_include_directories(enc-simulator-test PRIVATE "${enc_sdk_SOURCE_DIR}/examples/simulator" "${enc_sdk_SOURCE_DIR}/src")
target_link_libraries(enc-simulator-test PRIVATE enc::viewer)
add_test(NAME enc-simulator-clock COMMAND enc-simulator-test)
