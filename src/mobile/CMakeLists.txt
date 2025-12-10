# Build shared library for Android, static for other platforms
if(CMAKE_SYSTEM_NAME STREQUAL "Android")
  add_library(bitcoin_mobile SHARED
    bitcoin_mobile.cpp
  )
  # Android expects libbitcoin_mobile.so (default CMake behavior is correct)
else()
  add_library(bitcoin_mobile STATIC
    bitcoin_mobile.cpp
  )
endif()

target_link_libraries(bitcoin_mobile
  PRIVATE
    core_interface
    bitcoin_node
    bitcoin_wallet
    bitcoin_common
    bitcoin_util
    univalue
)

# Link libevent explicitly for Android shared library builds
# Static libraries don't propagate dependencies to shared libraries
# Use the same conditional as bitcoin_node uses
if(CMAKE_SYSTEM_NAME STREQUAL "Android")
  target_link_libraries(bitcoin_mobile
    PRIVATE
      $<TARGET_NAME_IF_EXISTS:libevent::core>
      $<TARGET_NAME_IF_EXISTS:libevent::extra>
      $<TARGET_NAME_IF_EXISTS:libevent::pthreads>
  )
endif()

target_include_directories(bitcoin_mobile
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(test_mobile test_mobile.c)
target_link_libraries(test_mobile
  PRIVATE
    bitcoin_mobile
)
