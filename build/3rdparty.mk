# Compiles 3rd party libraries needed by openMSX.
# It enables only the features needed by openMSX.

ifeq ($(origin PYTHON),undefined)
$(error You should pass PYTHON)
endif
ifeq ($(origin BUILD_PATH),undefined)
$(error You should pass BUILD_PATH)
endif
ifeq ($(origin OPENMSX_TARGET_OS),undefined)
$(error You should pass OPENMSX_TARGET_OS)
endif
ifeq ($(origin OPENMSX_TARGET_CPU),undefined)
$(error You should pass OPENMSX_TARGET_CPU)
endif

.PHONY: all
all: default

# Get information about packages.
-include derived/3rdparty/packages.mk

ifneq ($(origin PACKAGE_SDL3),undefined)

# These libraries are part of the base system, therefore we do not need to
# link them statically for building a redistributable binary.
SYSTEM_LIBS:=$(shell $(PYTHON) build/list_system_libs.py $(OPENMSX_TARGET_OS))

# Compiler selection, compiler flags, SDK selection.
# These variables are already exported, but we make it explicit here.
export CC

CC=$(_CC)

TIMESTAMP_DIR:=$(BUILD_PATH)/timestamps
BUILD_DIR:=$(BUILD_PATH)/build
INSTALL_DIR:=$(BUILD_PATH)/install
TOOLS_DIR:=$(BUILD_PATH)/tools

# Create a GNU-style system tuple.
# Unfortunately, these are very poorly standardized, so our aim is to
# create tuples that are known to work, instead of using a consistent
# algorithm across all platforms.

ifeq ($(OPENMSX_TARGET_CPU),x86)
TRIPLE_MACHINE:=i686
else
ifeq ($(OPENMSX_TARGET_CPU),ppc)
TRIPLE_MACHINE:=powerpc
else
ifeq ($(OPENMSX_TARGET_CPU),ppc64)
TRIPLE_MACHINE:=powerpc64
else
TRIPLE_MACHINE:=$(OPENMSX_TARGET_CPU)
endif
endif
endif

ifneq ($(filter android,$(OPENMSX_TARGET_OS)),)
TRIPLE_OS:=linux
else ifeq ($(OPENMSX_TARGET_OS),ios)
# the configure scripts know iOS's system as Darwin (its compiler flags come
# from platform-ios.mk)
TRIPLE_OS:=darwin
else
TRIPLE_OS:=$(OPENMSX_TARGET_OS)
endif

TRIPLE_VENDOR:=unknown
ifeq ($(OPENMSX_TARGET_OS),mingw-w64)
TRIPLE_OS:=mingw32
TRIPLE_VENDOR:=w64
endif

TARGET_TRIPLE:=$(TRIPLE_MACHINE)-$(TRIPLE_VENDOR)-$(TRIPLE_OS)
ifeq ($(OPENMSX_TARGET_OS),libounce)
# devkitA64's compilers (Switch 2)
TARGET_TRIPLE:=aarch64-none-elf
endif

# Libraries using old autoconf macros don't recognise Android as an OS,
# so we have to tell those we're building for Linux instead.
OLD_TARGET_TRIPLE:=$(TARGET_TRIPLE)

# For all other libraries, we pass an Android-specific system tuple.
# These are triples but instead of machine-vendor-os they use machine-os-abi.
ifeq ($(OPENMSX_TARGET_OS),android)
TARGET_TRIPLE:=$(TRIPLE_MACHINE)-$(TRIPLE_OS)-android
ifeq ($(TRIPLE_MACHINE),arm)
TARGET_TRIPLE:=$(TARGET_TRIPLE)eabi
endif
endif

export PKG_CONFIG:=$(PWD)/$(TOOLS_DIR)/bin/$(TARGET_TRIPLE)-pkgconf

# Ask the compiler for the names and locations of other toolchain components.
# This works with GCC and Clang at least, so it should be pretty safe.
export LD:=$(shell $(CC) -print-prog-name=ld)
export AR:=$(shell $(CC) -print-prog-name=ar)
export RANLIB:=$(shell $(CC) -print-prog-name=ranlib)
export STRIP:=$(shell $(CC) -print-prog-name=strip)
ifeq ($(OPENMSX_TARGET_OS),android)
# the NDK's clang names the host's binutils; its own LLVM tools handle the
# target's objects (GLEW strips its shared library)
export AR:=llvm-ar
export RANLIB:=llvm-ranlib
export STRIP:=llvm-strip
endif
ifeq ($(TRIPLE_OS),mingw32)
# SDL calls it WINDRES, Tcl calls it RC; provide both.
export WINDRES
export RC:=$(WINDRES)
endif

# The libretro core (LIBRETRO=true) has no window, sound device or joystick of
# its own, and must not link X11 or Wayland: SDL3 is only used for its surfaces,
# events and threads, and GLEW gets its functions through EGL (glvnd), which
# also finds them for a GLX context the frontend made current.
ifeq ($(LIBRETRO),true)
# Linked into a shared object (all code is position independent on Windows)
ifeq ($(filter mingw%,$(OPENMSX_TARGET_OS)),)
override _CFLAGS+=-fPIC
CMAKE_LIBRETRO_FLAGS:=-DCMAKE_POSITION_INDEPENDENT_CODE=ON
endif
# SDL_UNIX_CONSOLE_BUILD: SDL3 refuses to configure on Linux without X11 or
# Wayland otherwise, which is what the core wants.
SDL3_LIBRETRO_FLAGS:=\
	-DSDL_UNIX_CONSOLE_BUILD=ON \
	-DSDL_X11=OFF \
	-DSDL_WAYLAND=OFF \
	-DSDL_KMSDRM=OFF \
	-DSDL_VULKAN=OFF \
	-DSDL_OPENGL=OFF \
	-DSDL_OPENGLES=OFF \
	-DSDL_GPU=OFF \
	-DSDL_CAMERA=OFF \
	-DSDL_AUDIO=OFF \
	-DSDL_JOYSTICK=OFF \
	-DSDL_HIDAPI=OFF \
	-DSDL_LIBUDEV=OFF \
	-DSDL_DBUS=OFF \
	-DSDL_IBUS=OFF
ifeq ($(OPENMSX_TARGET_OS),libounce)
# Switch 2: libounce's toolchain is a generic one, and SDL's only port with
# threads that fits is Unix's (pthreads, newlib)
SDL3_LIBRETRO_FLAGS+=-DUNIX=ON
endif
ifeq ($(OPENMSX_TARGET_OS),android)
# SDL's Android glue (SDL_android.c) calls its joystick code
SDL3_LIBRETRO_FLAGS:=$(filter-out -DSDL_JOYSTICK=OFF,$(SDL3_LIBRETRO_FLAGS))
endif
endif

PACKAGES_BUILD:=$(shell $(PYTHON) build/3rdparty_libraries.py $(OPENMSX_TARGET_OS) $(LINK_MODE)) PKG_CONFIG
PACKAGES_NOBUILD:=
PACKAGES_3RD:=$(PACKAGES_BUILD) $(PACKAGES_NOBUILD)

# Function which, given a variable name prefix and the variable's value,
# returns the name of the package.
findpackage=$(strip $(foreach PACKAGE,$(PACKAGES_3RD),$(if $(filter $(2),$($(1)_$(PACKAGE))),$(PACKAGE),)))

# Function which, given a list of packages, produces a list of the install
# timestamps for those packages.
installdeps=$(foreach PACKAGE,$(1),$(TIMESTAMP_DIR)/install-$(PACKAGE_$(PACKAGE)))

BUILD_TARGETS:=$(foreach PACKAGE,$(PACKAGES_BUILD),$(TIMESTAMP_DIR)/build-$(PACKAGE_$(PACKAGE)))
INSTALL_BUILD_TARGETS:=$(call installdeps,$(PACKAGES_BUILD))
INSTALL_NOBUILD_TARGETS:=$(call installdeps,$(PACKAGES_NOBUILD))

INSTALL_PARAMS_GLEW:=\
	GLEW_DEST=$(PWD)/$(INSTALL_DIR) \
	LIBDIR=$(PWD)/$(INSTALL_DIR)/lib

.PHONY: default
default: $(INSTALL_BUILD_TARGETS) $(INSTALL_NOBUILD_TARGETS)

.PHONY: clean
clean:
	rm -rf $(SOURCE_DIR)
	rm -rf $(BUILD_DIR)
	rm -rf $(INSTALL_DIR)

# Install.
$(INSTALL_BUILD_TARGETS): $(TIMESTAMP_DIR)/install-%: $(TIMESTAMP_DIR)/build-%
	$(MAKE) -C $(BUILD_DIR)/$* install \
		$(MAKEVAR_OVERRIDE_$(call findpackage,PACKAGE,$*)) \
		$(INSTALL_PARAMS_$(call findpackage,PACKAGE,$*))
	mkdir -p $(@D)
	touch $@

# Build.
$(BUILD_TARGETS): $(TIMESTAMP_DIR)/build-%: $(BUILD_DIR)/%/Makefile
	$(MAKE) -C $(<D) $(MAKEVAR_OVERRIDE_$(call findpackage,PACKAGE,$*))
	mkdir -p $(@D)
	touch $@

# Configure pkgconf.
# It runs on the build machine, so don't use the cross compiler. It looks for
# the .pc files of the libraries we build, and not for those of the system.
# On FreeBSD, SDL3 installs its .pc file in libdata/pkgconfig instead of
# lib/pkgconfig.
$(BUILD_DIR)/$(PACKAGE_PKG_CONFIG)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_PKG_CONFIG)/.extracted
	mkdir -p $(@D)
	cd $(@D) && $(PWD)/$(<D)/configure \
		--disable-shared \
		--program-prefix=$(TARGET_TRIPLE)- \
		--prefix=$(PWD)/$(TOOLS_DIR) \
		--with-pkg-config-dir=$(PWD)/$(INSTALL_DIR)/lib/pkgconfig:$(PWD)/$(INSTALL_DIR)/libdata/pkgconfig \
		CC= LD= AR= RANLIB= STRIP=

# Common flags for the libraries that are built with CMake.
# - Generate Makefiles, which the rules below expect (and not for example the
#   generator that the user configured via CMAKE_GENERATOR).
# - An empty build type, so that CMake doesn't add its own optimization and
#   debug flags to ours.
# - Always install the libraries in "lib", like the other packages (otherwise
#   GNUInstallDirs might choose for example "lib64").
CMAKE_COMMON_FLAGS:=-G "Unix Makefiles" \
	-DCMAKE_BUILD_TYPE= \
	-DCMAKE_INSTALL_LIBDIR=lib \
	-DCMAKE_INSTALL_PREFIX="$(PWD)/$(INSTALL_DIR)" \
	-DCMAKE_PREFIX_PATH="$(PWD)/$(INSTALL_DIR)" \
	-DCMAKE_C_FLAGS="$(CMAKE_COMPILE_FLAGS)" \
	-DCMAKE_OBJC_FLAGS="$(CMAKE_COMPILE_FLAGS)" \
	$(CMAKE_TARGET_FLAGS) $(CMAKE_LIBRETRO_FLAGS)
ifeq ($(OPENMSX_TARGET_OS),android)
# Android: the libraries built with CMake (SDL3, SDL3_ttf) need the NDK's toolchain
# file, or CMake configures them for the build machine: the NDK is found from
# the compiler on the PATH (<ndk>/toolchains/llvm/prebuilt/<host>/bin/clang).
# Here and not in platform-android.mk: buildinfo2code.py reads that one with
# its own make parser, which knows no $(shell).
ANDROID_NDK_DIR:=$(abspath $(dir $(shell command -v $(firstword $(CC))))/../../../../..)
ANDROID_ABI_NAME:=$(if $(filter aarch64,$(OPENMSX_TARGET_CPU)),arm64-v8a,$(if $(filter arm,$(OPENMSX_TARGET_CPU)),armeabi-v7a,$(OPENMSX_TARGET_CPU)))
CMAKE_COMMON_FLAGS+=\
	-DCMAKE_TOOLCHAIN_FILE=$(ANDROID_NDK_DIR)/build/cmake/android.toolchain.cmake \
	-DANDROID_ABI=$(ANDROID_ABI_NAME) \
	-DANDROID_PLATFORM=24 \
	-DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH \
	-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=BOTH \
	-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=BOTH
# (the toolchain file looks only inside the NDK's sysroot; SDL3_ttf has to
# find SDL3 and FreeType in the 3rdparty install prefix, CMAKE_PREFIX_PATH)
endif
ifeq ($(OPENMSX_TARGET_OS),libounce)
# Switch 2: libounce's toolchain file, for a shared object (the core)
CMAKE_COMMON_FLAGS+=\
	-DCMAKE_TOOLCHAIN_FILE=$(DEVKITPRO)/libounce/cmake/Switch2.cmake \
	-DOUNCE_SHARED=ON \
	-DCMAKE_FIND_ROOT_PATH=$(PWD)/$(INSTALL_DIR)
endif
ifeq ($(TRIPLE_OS),mingw32)
# SDL3 and SDL3_ttf both contain this toolchain file (relative to the source).
CMAKE_COMMON_FLAGS+=-DCMAKE_TOOLCHAIN_FILE=build-scripts/cmake-toolchain-mingw64-$(TRIPLE_MACHINE).cmake
endif

# Configure SDL3.
$(BUILD_DIR)/$(PACKAGE_SDL3)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_SDL3)/.extracted \
  $(call installdeps,PKG_CONFIG)
	mkdir -p $(@D)
	cmake -B $(@D) -S $(PWD)/$(<D) \
		-DSDL_SHARED=OFF \
		-DSDL_STATIC=ON \
		-DSDL_HAPTIC=OFF \
		-DSDL_POWER=OFF \
		-DSDL_SENSOR=OFF \
		-DSDL_TEST_LIBRARY=OFF \
		$(SDL3_LIBRETRO_FLAGS) \
		$(CMAKE_COMMON_FLAGS)

# Configure SDL3_ttf.
$(BUILD_DIR)/$(PACKAGE_SDL3_TTF)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_SDL3_TTF)/.extracted \
  $(call installdeps,PKG_CONFIG SDL3 FREETYPE)
	mkdir -p $(@D)
	cmake -B $(@D) -S $(PWD)/$(<D) \
		-DSDLTTF_INSTALL=ON \
		-DSDLTTF_INSTALL_CPACK=OFF \
		-DSDLTTF_INSTALL_MAN=OFF \
		-DSDLTTF_RELOCATABLE=OFF \
		-DSDLTTF_STRICT=ON \
		-DSDLTTF_VENDORED=OFF \
		-DSDLTTF_HARFBUZZ=OFF \
		-DSDLTTF_PLUTOSVG=OFF \
		-DSDLTTF_SAMPLES=OFF \
		-DBUILD_SHARED_LIBS=OFF \
		$(CMAKE_COMMON_FLAGS)

# Configure libpng.
$(BUILD_DIR)/$(PACKAGE_PNG)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_PNG)/.extracted \
  $(call installdeps,$(filter-out $(SYSTEM_LIBS),ZLIB))
	mkdir -p $(@D)
	cd $(@D) && $(PWD)/$(<D)/configure \
		--disable-shared \
		--disable-tests \
		--disable-tools \
		--host=$(TARGET_TRIPLE) \
		--prefix=$(PWD)/$(INSTALL_DIR) \
		--libdir=$(PWD)/$(INSTALL_DIR)/lib \
		CFLAGS="$(_CFLAGS)" \
		CPPFLAGS="-I$(PWD)/$(INSTALL_DIR)/include" \
		LDFLAGS="$(_LDFLAGS) -L$(PWD)/$(INSTALL_DIR)/lib"

# Configure FreeType.
CONFIGURE_OVERRIDE_FREETYPE:=
ifeq ($(OPENMSX_TARGET_OS),libounce)
# the toolchain's pkg-config path has more libraries than are built here
CONFIGURE_OVERRIDE_FREETYPE+=--without-harfbuzz --without-brotli --without-bzip2 --without-png
endif

$(BUILD_DIR)/$(PACKAGE_FREETYPE)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_FREETYPE)/.extracted \
  $(call installdeps,PKG_CONFIG)
	mkdir -p $(@D)
	cd $(@D) && $(PWD)/$(<D)/configure \
		--disable-shared \
		--without-zlib \
		$(CONFIGURE_OVERRIDE_FREETYPE) \
		--host=$(TARGET_TRIPLE) \
		--prefix=$(PWD)/$(INSTALL_DIR) \
		--libdir=$(PWD)/$(INSTALL_DIR)/lib \
		CFLAGS="$(_CFLAGS)" \
		LDFLAGS="$(_LDFLAGS)"

# Configure zlib.
# Although it uses "configure", zlib does not support building outside of the
# source tree, so just copy everything over (it's a small package).
$(BUILD_DIR)/$(PACKAGE_ZLIB)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_ZLIB)/.extracted
	mkdir -p $(dir $(@D))
	rm -rf $(@D)
	cp -r $(<D) $(@D)
	cd $(@D) && ./configure \
		--prefix=$(PWD)/$(INSTALL_DIR) \
		--libdir=$(PWD)/$(INSTALL_DIR)/lib \
		--static
# It is not possible to pass CFLAGS to zlib's configure.
MAKEVAR_OVERRIDE_ZLIB:=CFLAGS="$(_CFLAGS)"
# Note: zlib's Makefile uses LDFLAGS to link its examples, not the library
#       itself. If we mess with it, the build breaks.

# Don't configure GLEW.
# GLEW does not support building outside of the source tree, so just copy
# everything over (it's a small package).
$(BUILD_DIR)/$(PACKAGE_GLEW)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_GLEW)/.extracted
	mkdir -p $(dir $(@D))
	rm -rf $(@D)
	cp -r $(<D) $(@D)
# GLEW does not have a configure script to pass CFLAGS to.
MAKEVAR_OVERRIDE_GLEW:=CC="$(_CC) $(_CFLAGS)" LD="$(_CC) $(_LDFLAGS)"
# Tell GLEW to cross compile.
ifeq ($(TRIPLE_OS),mingw32)
MAKEVAR_OVERRIDE_GLEW+=SYSTEM=linux-mingw64
else
# The libretro core on Linux gets its GL functions through EGL (see above);
# macOS keeps GLEW's own way, CGL
ifneq ($(filter truelinux trueandroid truelibounce,$(LIBRETRO)$(OPENMSX_TARGET_OS)),)
MAKEVAR_OVERRIDE_GLEW+=SYSTEM=linux-egl
ifeq ($(OPENMSX_TARGET_OS),libounce)
# Switch 2: GLEW's own shared library is linked with the shared-object specs
# and nothing else (the frontend has GL); the core takes the static one.
# Its programs (glewinfo) can't be linked there: the libraries only.
MAKEVAR_OVERRIDE_GLEW:=CC="$(_CC) $(_CFLAGS)" LD="$(_CC) $(_LDFLAGS)" \
	SYSTEM=linux-egl LDFLAGS.GL= STRIP= glew.lib
endif
ifeq ($(OPENMSX_TARGET_OS),android)
# no libGL in the NDK: GLEW's own shared library (built beside the static
# one the core takes) links Android's EGL and GLES
MAKEVAR_OVERRIDE_GLEW+=LDFLAGS.GL="-lEGL -lGLESv3"
# and no stripping: the NDK 29 llvm-strip refuses GLEW's static library ("not
# stripping symbol ... because it is named in a relocation"); the core is
# stripped as a whole
MAKEVAR_OVERRIDE_GLEW+=STRIP=
endif
else
MAKEVAR_OVERRIDE_GLEW+=SYSTEM=$(TRIPLE_OS)
endif
endif

# Configure Tcl.
# Note: Tcl 8.6 includes some bundled extensions. We don't want these and there
#       is no configure flag to disable them, so we remove the pkgs/ directory
#       that they are in.
# Note: Tcl seems to build either dynamic libs or static libs, which is why we
#       have to pass --disable-shared to configure.
ifeq ($(TRIPLE_OS),mingw32)
TCL_OS:=win
else
# Note: Use "unix" on Mac OS X as well. There is a "configure" script in
#       the "macosx" dir, but that is only intended for use with Xcode.
TCL_OS:=unix
endif
CONFIGURE_OVERRIDE_TCL:=
TCL_AFTER_CONFIGURE:=true
ifeq ($(OPENMSX_TARGET_OS),libounce)
# newlib: see the header
CONFIGURE_OVERRIDE_TCL+=CPPFLAGS="-include $(PWD)/build/libounce/tcl-compat.h"
# configure can't run its tests there and would bring its own strtoul and
# strtod, which clash with newlib's in the link
CONFIGURE_OVERRIDE_TCL+=tcl_cv_strtoul_unbroken=ok tcl_cv_strtod_unbroken=ok tcl_cv_strtod_buggy=ok
# Switch 2: the library only; tclsh can't be linked there (the core brings
# the POSIX functions newlib lacks, src/libretro/LibounceStubs.cc)
TCL_AFTER_CONFIGURE:=$(PYTHON) $(PWD)/build/libounce/tcl_no_tclsh.py Makefile
endif
ifeq ($(OPENMSX_TARGET_OS),android)
# nl_langinfo was introduced in API version 26, but for some reason configure
# detects it on older API versions as well.
CONFIGURE_OVERRIDE_TCL+=--disable-langinfo
# The structs for 64-bit file offsets are already present in API version 14,
# but the functions were only added in version 21. Tcl assumes that if the
# structs are present, the functions are also present. So we override the
# detection of the structs.
CONFIGURE_OVERRIDE_TCL+=tcl_cv_struct_dirent64=no tcl_cv_struct_stat64=no
endif
ifeq ($(OPENMSX_TARGET_OS),ios)
# the macOS parts of Tcl use functions that iOS has not, and an app may not
# load code of its own anyway
CONFIGURE_OVERRIDE_TCL+=--disable-corefoundation --disable-load
endif
$(BUILD_DIR)/$(PACKAGE_TCL)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_TCL)/.extracted
	mkdir -p $(@D)
	rm -rf $(SOURCE_DIR)/$(PACKAGE_TCL)/pkgs/
	cd $(@D) && $(PWD)/$(<D)/$(TCL_OS)/configure \
		--host=$(TARGET_TRIPLE) \
		--prefix=$(PWD)/$(INSTALL_DIR) \
		--libdir=$(PWD)/$(INSTALL_DIR)/lib \
		--disable-shared \
		--disable-threads \
		--without-tzdata \
		$(CONFIGURE_OVERRIDE_TCL) \
		CFLAGS="$(_CFLAGS)" \
		LDFLAGS="$(_LDFLAGS)"
	cd $(@D) && $(TCL_AFTER_CONFIGURE)

# Configure Ogg, Vorbis and Theora for Laserdisc emulation.

$(BUILD_DIR)/$(PACKAGE_OGG)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_OGG)/.extracted \
  $(call installdeps,PKG_CONFIG)
	mkdir -p $(@D)
	cd $(@D) && $(PWD)/$(<D)/configure \
		--disable-shared \
		--host=$(TARGET_TRIPLE) \
		--prefix=$(PWD)/$(INSTALL_DIR) \
		--libdir=$(PWD)/$(INSTALL_DIR)/lib \
		CFLAGS="$(_CFLAGS)" \
		LDFLAGS="$(_LDFLAGS)"

$(BUILD_DIR)/$(PACKAGE_VORBIS)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_VORBIS)/.extracted \
  $(call installdeps,PKG_CONFIG OGG)
	mkdir -p $(@D)
	cd $(@D) && $(PWD)/$(<D)/configure \
		--disable-shared \
		--disable-oggtest \
		--host=$(TARGET_TRIPLE) \
		--prefix=$(PWD)/$(INSTALL_DIR) \
		--libdir=$(PWD)/$(INSTALL_DIR)/lib \
		--with-ogg=$(PWD)/$(INSTALL_DIR) \
		CFLAGS="$(_CFLAGS)" \
		LDFLAGS="$(_LDFLAGS)"

# Note: According to its spec file, Theora has a build dependency on both
#       Ogg and Vorbis, a runtime dependency on Vorbis and a development
#       package dependency on Ogg.
$(BUILD_DIR)/$(PACKAGE_THEORA)/Makefile: \
  $(SOURCE_DIR)/$(PACKAGE_THEORA)/.extracted \
  $(call installdeps,PKG_CONFIG OGG VORBIS)
	mkdir -p $(@D)
	cd $(@D) && $(PWD)/$(<D)/configure \
		--disable-shared \
		--disable-oggtest \
		--disable-vorbistest \
		--disable-sdltest \
		--disable-encode \
		--disable-examples \
		--host=$(OLD_TARGET_TRIPLE) \
		--prefix=$(PWD)/$(INSTALL_DIR) \
		--libdir=$(PWD)/$(INSTALL_DIR)/lib \
		--with-ogg=$(PWD)/$(INSTALL_DIR) \
		--with-vorbis=$(PWD)/$(INSTALL_DIR) \
		CFLAGS="$(_CFLAGS)" \
		LDFLAGS="$(_LDFLAGS)"

endif

# Rules for creating and updating generated Makefiles:

derived/3rdparty/packages.mk: \
  build/3rdparty_packages2make.py build/packages.py
	mkdir -p $(@D)
	$(PYTHON) $< > $@
