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