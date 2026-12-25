cmake_minimum_required(VERSION 3.16)

project(
    Sudoku8020
    VERSION 0.2.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(
    sudoku8020_engine STATIC
    src/engine/board.cpp
    src/engine/validation.cpp
    src/engine/candidates.cpp
    src/engine/solver.cpp
    src/engine/history.cpp
    src/engine/game.cpp
)

target_include_directories(
    sudoku8020_engine
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(
        sudoku8020_engine
        PRIVATE
        -Wall -Wextra -Wpedantic -Werror
    )
endif()

enable_testing()

add_executable(
    test_board
    tests/engine/test_board.cpp
)

target_link_libraries(
    test_board
    PRIVATE sudoku8020_engine
)

add_test(
    NAME board_model
    COMMAND test_board
)

add_executable(
    test_validation
    tests/engine/test_validation.cpp
)

target_link_libraries(
    test_validation
    PRIVATE sudoku8020_engine
)

add_test(
    NAME board_validation
    COMMAND test_validation
)

add_executable(
    test_candidates
    tests/engine/test_candidates.cpp
)

target_link_libraries(
    test_candidates
    PRIVATE sudoku8020_engine
)

add_test(
    NAME board_candidates
    COMMAND test_candidates
)

add_executable(
    test_solver
    tests/engine/test_solver.cpp
)

target_link_libraries(
    test_solver
    PRIVATE sudoku8020_engine
)

add_test(
    NAME exact_cover_solver
    COMMAND test_solver
)

add_executable(
    test_solver_library
    tests/engine/test_solver_library.cpp
)

target_link_libraries(
    test_solver_library
    PRIVATE sudoku8020_engine
)

if(EXISTS "${CMAKE_BINARY_DIR}/solver-regression.tsv")
    add_test(
        NAME solver_library_regression
        COMMAND test_solver_library
            "${CMAKE_BINARY_DIR}/solver-regression.tsv"
    )
endif()

add_executable(
    test_history
    tests/engine/test_history.cpp
)

target_link_libraries(
    test_history
    PRIVATE sudoku8020_engine
)

add_test(
    NAME transaction_history
    COMMAND test_history
)

add_executable(
    test_game
    tests/engine/test_game.cpp
)

target_link_libraries(
    test_game
    PRIVATE sudoku8020_engine
)

add_test(
    NAME game_session
    COMMAND test_game
)

add_executable(
    test_game_library
    tests/integration/test_game_library.cpp
)

target_link_libraries(
    test_game_library
    PRIVATE sudoku8020_engine
)

if(EXISTS "${CMAKE_BINARY_DIR}/solver-regression.tsv")
    add_test(
        NAME gameplay_library_regression
        COMMAND test_game_library
            "${CMAKE_BINARY_DIR}/solver-regression.tsv"
    )
endif()

add_executable(
    test_game_snapshot
    tests/engine/test_game_snapshot.cpp
)

target_link_libraries(
    test_game_snapshot
    PRIVATE sudoku8020_engine
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(
        test_game_snapshot
        PRIVATE
        -Wall -Wextra -Wpedantic -Werror
    )
endif()

add_test(
    NAME native_game_snapshot
    COMMAND test_game_snapshot
)

add_executable(
    test_completion_records
    tests/catalog/test_completion_records.cpp
)
target_include_directories(test_completion_records PRIVATE src/catalog)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test_completion_records PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME completion_records COMMAND test_completion_records)
