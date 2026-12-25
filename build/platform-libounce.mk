# Configuration for the Nintendo Switch 2 (libounce), the libretro core only.
# Built in the buildbot's libounce image with switch2vars.sh sourced: CC and
# CXX are devkitA64's, and OUNCE_LDFLAGS carries the shared-object specs.

USE_SYMLINK:=false

EXEEXT:=.elf
LIBRARYEXT:=_libounce.elf

# All libraries are built here and linked statically, like Android's core;
# GL comes from the frontend (GLEW's headers, built for EGL).
LINK_MODE:=3RD_STA
TARGET_FLAGS+=-fPIC -D__SWITCH2__ -I$(PWD)/build/android-libretro -DGLEW_NO_GLU
CMAKE_COMPILE_FLAGS+=-fPIC -D__SWITCH2__
# switch2vars.sh's compile flags (architecture, portlibs' headers): the
# workflow passes them as OUNCE_CFLAGS, since the build sets its own CFLAGS
TARGET_FLAGS+=$(OUNCE_CFLAGS)
CMAKE_COMPILE_FLAGS+=$(OUNCE_CFLAGS)
CMAKE_COMPILE_FLAGS+=-include $(PWD)/build/libounce/sdl-compat.h
# Tcl links tclsh, and configure tests link: with the shared-object specs
3RDPARTY_LDFLAGS:=$(OUNCE_LDFLAGS) $(OUNCE_LIBS)
# The core's own sources: POSIX that newlib hides behind -std=c++23 (fileno,
# fdopen, mkstemp, setenv), the headers it lacks (build/libounce/include),
# no RTLD_NOLOAD (Dear ImGui's GL loader)
COMPILE_FLAGS+=-D_GNU_SOURCE -I$(PWD)/build/libounce/include -DRTLD_NOLOAD=0
