cmake_minimum_required(VERSION 3.10)
project(my_muduo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

option(BUILD_EXAMPLES "Build example programs" ON)
option(BUILD_TESTS "Build tests" ON)

add_library(my_muduo_core
  src/Timestamp.cpp
  src/Buffer.cpp
  src/Logger.cpp
  src/LogFile.cpp
  src/AsyncLogging.cpp
  src/CurrentThread.cpp
  src/Thread.cpp
  src/InetAddress.cpp
  src/Socket.cpp
  src/TcpConnection.cpp
  src/TcpServer.cpp
  src/Acceptor.cpp
  src/Channel.cpp
  src/EventLoop.cc
  src/EventLoopThread.cpp
  src/EventLoopThreadPool.cpp
  src/Poller.cpp
  src/DefaultPoller.cpp
  src/EPollPoller.cpp
)

target_include_directories(my_muduo_core
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

target_compile_options(my_muduo_core
  PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_link_libraries(my_muduo_core
  PUBLIC
    pthread
)

if(BUILD_EXAMPLES)
  add_executable(echo_server
    examples/echo_server.cc
  )
  target_link_libraries(echo_server PRIVATE my_muduo_core)
endif()

if(BUILD_TESTS)
  enable_testing()

  add_executable(smoke_test
    tests/smoke_test.cc
  )
  target_link_libraries(smoke_test PRIVATE my_muduo_core)

  add_test(NAME smoke_test COMMAND smoke_test)
endif()
