# Configuration for iOS (iPhone, iPad): the libretro core only
# (LIBRETRO=true), a dynamic library that an app carries as a framework.
# Build on a Mac with Xcode:
#   OPENMSX_TARGET_CPU=aarch64  devices
#   OPENMSX_TARGET_CPU=x86_64   the iOS Simulator (IOS_SIMULATOR=true with
#                               aarch64: the Simulator on Apple Silicon)

# Does platform support symlinks?
USE_SYMLINK:=true

SET_WINDOW_ICON:=false

# File name extension of executables.
EXEEXT:=
LIBRARYEXT:=.dylib

# std::format for floating point numbers needs iOS 16.3 (as macOS 13.3)
IOS_VER:=16.3

IOS_ARCH:=$(OPENMSX_TARGET_CPU)
IOS_SDK:=iphoneos
IOS_TARGET_SUFFIX:=
ifeq ($(OPENMSX_TARGET_CPU),aarch64)
IOS_ARCH:=arm64
else
IOS_SIMULATOR:=true
endif
ifeq ($(IOS_SIMULATOR),true)
IOS_SDK:=iphonesimulator
IOS_TARGET_SUFFIX:=-simulator
endif

IOS_SDK_PATH:=$(shell xcrun --sdk $(IOS_SDK) --show-sdk-path)
TARGET_FLAGS+=-target $(IOS_ARCH)-apple-ios$(IOS_VER)$(IOS_TARGET_SUFFIX) -isysroot $(IOS_SDK_PATH)
CMAKE_TARGET_FLAGS+=-DCMAKE_SYSTEM_NAME=iOS \
	-DCMAKE_OSX_SYSROOT=$(IOS_SDK) \
	-DCMAKE_OSX_ARCHITECTURES=$(IOS_ARCH) \
	-DCMAKE_OSX_DEPLOYMENT_TARGET=$(IOS_VER)
# (CMake looks only inside the SDK; SDL3_ttf has to find SDL3 and FreeType in
# the 3rdparty install prefix)
CMAKE_TARGET_FLAGS+=-DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH \
	-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=BOTH \
	-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=BOTH

# Select Clang as the compiler.
CXX:=clang++

# There is no desktop OpenGL, so the sources are built for OpenGL ES 3.0,
# without GLEW. The core has only the Software output there and never calls it.
OPENMSX_GLES:=true
COMPILE_FLAGS+=-DGLES_SILENCE_DEPRECATION

# Link against system frameworks.
LINK_FLAGS+= \
	-framework CoreFoundation -framework CoreMIDI -framework Foundation
