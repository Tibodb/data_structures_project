cmake_minimum_required(VERSION 3.21)
project(sparse_matrix_project)

set(CMAKE_CXX_STANDARD 17)

add_library(SparseMatrixLib INTERFACE)
target_include_directories(SparseMatrixLib INTERFACE "include/")


add_executable(TestSuite
        test/main.cpp
        test/sparse_matrix.cpp
)

target_link_libraries(TestSuite PRIVATE SparseMatrixLib)

add_executable(Demo demo/main.cpp)
target_link_libraries(Demo PRIVATE SparseMatrixLib)

add_executable(Routing demo/router.cpp)
target_link_libraries(Routing PRIVATE SparseMatrixLib)

add_executable(RoutingGUI WIN32 demo/gui.cpp)
target_link_libraries(RoutingGUI PRIVATE SparseMatrixLib comctl32)
