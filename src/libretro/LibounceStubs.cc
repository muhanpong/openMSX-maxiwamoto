// Switch 2 (libounce): functions the core's libraries (Tcl, SDL3, GLEW) and
// sources call that libounce doesn't have. There are no users, groups,
// processes, signals, special files or serial ports there; each call fails
// as on a system that refuses it.
#ifdef __SWITCH2__

#include <cerrno>
#include <csignal>
#include <grp.h>
#include <pwd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <termios.h>
#include <unistd.h>

extern "C" {

uid_t getuid() { return 0; }
uid_t geteuid() { return 0; }
gid_t getgid() { return 0; }
gid_t getegid() { return 0; }
int pthread_sigmask(int, const sigset_t*, sigset_t*) { return 0; }
struct passwd* getpwnam(const char*) { errno = ENOENT; return nullptr; }
struct passwd* getpwuid(uid_t) { errno = ENOENT; return nullptr; }
struct group* getgrnam(const char*) { errno = ENOENT; return nullptr; }
struct group* getgrgid(gid_t) { errno = ENOENT; return nullptr; }
int chown(const char*, uid_t, gid_t) { errno = ENOSYS; return -1; }
mode_t umask(mode_t) { return 022; }
int mkfifo(const char*, mode_t) { errno = ENOSYS; return -1; }
int pipe(int*) { errno = ENOSYS; return -1; }
int execvp(const char*, char* const*) { errno = ENOSYS; return -1; }

// no serial ports (build/libounce/include/sys/termios.h)
int tcgetattr(int, struct termios*) { errno = ENOTTY; return -1; }
int tcsetattr(int, int, const struct termios*) { errno = ENOTTY; return -1; }
int tcflush(int, int) { errno = ENOTTY; return -1; }
int cfsetispeed(struct termios*, speed_t) { return 0; }
int cfsetospeed(struct termios*, speed_t) { return 0; }

// GL: the core has only the Software output there (LibretroCore.cc), so
// openMSX's OpenGL renderer and GLEW are linked but never called. These
// satisfy the link; they are no GL implementation.
void* eglGetProcAddress(const char*) { return nullptr; }
#define OPENMSX_NO_GL(name) void name() {}
OPENMSX_NO_GL(glBindTexture)
OPENMSX_NO_GL(glBlendFunc)
OPENMSX_NO_GL(glClear)
OPENMSX_NO_GL(glClearColor)
OPENMSX_NO_GL(glDeleteTextures)
OPENMSX_NO_GL(glDisable)
OPENMSX_NO_GL(glDrawArrays)
OPENMSX_NO_GL(glDrawElements)
OPENMSX_NO_GL(glEnable)
OPENMSX_NO_GL(glGenTextures)
OPENMSX_NO_GL(glGetIntegerv)
OPENMSX_NO_GL(glIsEnabled)
OPENMSX_NO_GL(glPixelStorei)
OPENMSX_NO_GL(glReadPixels)
OPENMSX_NO_GL(glScissor)
OPENMSX_NO_GL(glTexImage2D)
OPENMSX_NO_GL(glTexParameteri)
OPENMSX_NO_GL(glTexSubImage2D)
OPENMSX_NO_GL(glViewport)

}

#endif
