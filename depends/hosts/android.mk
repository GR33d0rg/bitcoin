# Android host configuration
# For Android NDK cross-compilation

# Android API level (set via ANDROID_API_LEVEL env var, default to 33)
ANDROID_API_LEVEL ?= 33

# Android NDK path (set via ANDROID_NDK env var)
ifndef ANDROID_NDK
$(error ANDROID_NDK must be set to the path of Android NDK)
endif

# Android SDK path (set via ANDROID_SDK env var, optional)
ANDROID_SDK ?= $(ANDROID_NDK)/..

# Detect NDK toolchain path (works for NDK r19+)
# Try common prebuilt directory names
NDK_PREBUILT := $(wildcard $(ANDROID_NDK)/toolchains/llvm/prebuilt/linux-x86_64)
ifeq ($(NDK_PREBUILT),)
  # Try alternative path for different host systems
  NDK_PREBUILT := $(wildcard $(ANDROID_NDK)/toolchains/llvm/prebuilt/darwin-x86_64)
endif
ifeq ($(NDK_PREBUILT),)
  # Fallback: try to find any prebuilt directory
  NDK_PREBUILT := $(firstword $(wildcard $(ANDROID_NDK)/toolchains/llvm/prebuilt/*))
endif
ifeq ($(NDK_PREBUILT),)
  $(error Could not find NDK toolchain prebuilt directory in $(ANDROID_NDK)/toolchains/llvm/prebuilt/)
endif

NDK_BIN := $(NDK_PREBUILT)/bin

# Determine architecture-specific settings
ifeq ($(host_arch),x86_64)
  NDK_TRIPLE := x86_64-linux-android
  NDK_ARCH := x86_64
else ifeq ($(host_arch),aarch64)
  NDK_TRIPLE := aarch64-linux-android
  NDK_ARCH := arm64
else ifeq ($(host_arch),arm)
  NDK_TRIPLE := armv7a-linux-androideabi
  NDK_ARCH := arm
else
  $(error Unsupported Android architecture: $(host_arch))
endif

# Android toolchain
android_CC = $(NDK_BIN)/$(NDK_TRIPLE)$(ANDROID_API_LEVEL)-clang
android_CXX = $(NDK_BIN)/$(NDK_TRIPLE)$(ANDROID_API_LEVEL)-clang++
android_AR = $(NDK_BIN)/llvm-ar
android_RANLIB = $(NDK_BIN)/llvm-ranlib
android_STRIP = $(NDK_BIN)/llvm-strip
android_NM = $(NDK_BIN)/llvm-nm
android_OBJCOPY = $(NDK_BIN)/llvm-objcopy
android_OBJDUMP = $(NDK_BIN)/llvm-objdump

# Android-specific flags
android_CFLAGS = -fPIC -DANDROID -D__ANDROID_API__=$(ANDROID_API_LEVEL)
android_CXXFLAGS = -fPIC -DANDROID -D__ANDROID_API__=$(ANDROID_API_LEVEL)
# Don't put -I flags in CPPFLAGS - they go to DEPENDS_COMPILE_DEFINITIONS which expects -D flags only
# CMake will handle include directories via CMAKE_ANDROID_NDK
android_CPPFLAGS =
# Linker flags with proper sysroot and library paths
# Use the prebuilt sysroot which contains crtbegin/crtend files
NDK_SYSROOT := $(NDK_PREBUILT)/sysroot
NDK_LIB_DIR := $(NDK_SYSROOT)/usr/lib/$(NDK_TRIPLE)/$(ANDROID_API_LEVEL)
android_LDFLAGS = --sysroot=$(NDK_SYSROOT) \
                   -L$(NDK_LIB_DIR) \
                   -B$(NDK_LIB_DIR)

# Architecture-specific overrides for x86_64
x86_64_android_CFLAGS = -march=x86-64
x86_64_android_CXXFLAGS = -march=x86-64
x86_64_android_CPPFLAGS =
x86_64_android_LDFLAGS =

android_release_CFLAGS = -O2
android_release_CXXFLAGS = -O2

android_debug_CFLAGS = -O1 -g
android_debug_CXXFLAGS = -O1 -g

# CMake system settings
android_cmake_system_name = Android
android_cmake_system_version = $(ANDROID_API_LEVEL)

