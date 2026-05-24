file(GLOB SRC CONFIGURE_DEPENDS *.cpp)
list(REMOVE_ITEM SRC ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)
list(REMOVE_ITEM SRC ${CMAKE_CURRENT_SOURCE_DIR}/order_latency_benchmark.cpp)

# static library
set(TARGET back-tester-lib)
add_library(${TARGET} STATIC ${SRC})
target_link_libraries(${TARGET} PUBLIC
    back-tester-common
    back-tester-ingestion
)

# main executable
set(TARGET back-tester)
add_executable(${TARGET} main.cpp)
target_link_libraries(${TARGET} PUBLIC back-tester-lib back-tester-ingestion back-tester-order-book Threads::Threads)

# order latency benchmark executable (HW3 Group 1)
set(TARGET order-latency-bench)
add_executable(${TARGET} order_latency_benchmark.cpp)
target_link_libraries(${TARGET} PUBLIC back-tester-trading back-tester-common Threads::Threads)
