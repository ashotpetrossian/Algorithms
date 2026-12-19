cmake_minimum_required(VERSION 3.24)
project(Algorithms VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Header-only INTERFACE target exposing all 22 algorithms under algorithms/<category>/<name>/<name>.hpp.
add_library(algorithms INTERFACE)
target_include_directories(algorithms INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(algorithms INTERFACE cxx_std_23)

option(ALGORITHMS_BUILD_TESTS "Build dedicated GoogleTest suites for all 22 algorithms" ON)

if(ALGORITHMS_BUILD_TESTS)
    include(CTest)
    enable_testing()
    include(FetchContent)

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.15.2
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    function(add_algorithm_test target_name test_source)
        add_executable(${target_name} ${test_source})
        target_link_libraries(${target_name} PRIVATE algorithms GTest::gtest_main)
        if(MSVC)
            target_compile_options(${target_name} PRIVATE /W4 /permissive- /utf-8)
        else()
            target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        gtest_discover_tests(${target_name} DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 30)
    endfunction()

    # Numbers (6)
    add_algorithm_test(test_binary_exponentiation   algorithms/numbers/binary_exponentiation/binary_exponentiation_test.cpp)
    add_algorithm_test(test_binomial_coefficient    algorithms/numbers/binomial_coefficient/binomial_coefficient_test.cpp)
    add_algorithm_test(test_factorials_mod_inverse  algorithms/numbers/factorials_mod_inverse/factorials_mod_inverse_test.cpp)
    add_algorithm_test(test_gcd_euclidean           algorithms/numbers/gcd_euclidean/gcd_euclidean_test.cpp)
    add_algorithm_test(test_prime_factorization     algorithms/numbers/prime_factorization/prime_factorization_test.cpp)
    add_algorithm_test(test_sieve_of_eratosthenes   algorithms/numbers/sieve_of_eratosthenes/sieve_of_eratosthenes_test.cpp)

    # Greedy (1)
    add_algorithm_test(test_huffman                 algorithms/greedy/huffman/huffman_test.cpp)

    # Strings (4)
    add_algorithm_test(test_kmp                     algorithms/strings/kmp/kmp_test.cpp)
    add_algorithm_test(test_z_algorithm             algorithms/strings/z_algorithm/z_algorithm_test.cpp)
    add_algorithm_test(test_shunting_yard           algorithms/strings/shunting_yard/shunting_yard_test.cpp)
    add_algorithm_test(test_largest_suffix          algorithms/strings/largest_suffix/largest_suffix_test.cpp)

    # Graphs (11)
    add_algorithm_test(test_articulation_points     algorithms/graphs/articulation_points/articulation_points_test.cpp)
    add_algorithm_test(test_bridges                 algorithms/graphs/bridges/bridges_test.cpp)
    add_algorithm_test(test_tarjan_scc              algorithms/graphs/tarjan_scc/tarjan_scc_test.cpp)
    add_algorithm_test(test_kahn_toposort           algorithms/graphs/kahn_toposort/kahn_toposort_test.cpp)
    add_algorithm_test(test_floyd_warshall          algorithms/graphs/floyd_warshall/floyd_warshall_test.cpp)
    add_algorithm_test(test_eulerian_path_cycle     algorithms/graphs/eulerian_path_cycle/eulerian_path_cycle_test.cpp)
    add_algorithm_test(test_hamiltonian_path_cycle  algorithms/graphs/hamiltonian_path_cycle/hamiltonian_path_cycle_test.cpp)
    add_algorithm_test(test_tsp_solver              algorithms/graphs/tsp_solver/tsp_solver_test.cpp)
    add_algorithm_test(test_erdos_gallai            algorithms/graphs/erdos_gallai/erdos_gallai_test.cpp)
    add_algorithm_test(test_dijkstra                algorithms/graphs/dijkstra/dijkstra_test.cpp)
    add_algorithm_test(test_astar                   algorithms/graphs/astar/astar_test.cpp)
endif()
