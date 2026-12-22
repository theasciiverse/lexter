/* Asciiverse, Windows only: included before every source file (-include,
 * after asciiverse/win-compat.h) for the POSIX calls lexter uses that
 * MinGW's C library does not have.
 *
 * - Files open in binary mode (_set_fmode at start-up): the score file is
 *   read and written as raw records, and the dictionaries hold Latin-1
 *   bytes, which text mode would change.
 * - fcntl(F_SETLK/F_SETLKW) locks the whole score file through LockFileEx
 *   (F_SETLKW waits, as on Unix; F_RDLCK shared, F_WRLCK exclusive).
 * - random()/srandom(): 31-bit numbers, as lang.c expects (it divides by
 *   2^31, so the 15-bit rand() would only ever pick the first letters).
 * - mkdir() with a mode, getuid(), getpid(). */
#ifndef AV_LEXTER_WIN_H
#define AV_LEXTER_WIN_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <direct.h>
#include <errno.h>
#include <stdlib.h>
#include <process.h>

static void av_binary_files(void) __attribute__((constructor));
static void av_binary_files(void) { _set_fmode(_O_BINARY); }

#define F_RDLCK 0
#define F_WRLCK 1
#define F_UNLCK 2
#define F_SETLK 6
#define F_SETLKW 7

struct flock {
	short l_type;
	short l_whence;
	long l_start;
	long l_len;
	long l_pid;
};

static inline int av_fcntl(int fd, int cmd, struct flock *fl)
{
	HANDLE f = (HANDLE)_get_osfhandle(fd);
	OVERLAPPED ov;
	DWORD how;

	if ((cmd != F_SETLK && cmd != F_SETLKW) || f == INVALID_HANDLE_VALUE) {
		errno = EINVAL;
		return -1;
	}
	ZeroMemory(&ov, sizeof ov);
	if (fl->l_type == F_UNLCK)
		return UnlockFileEx(f, 0, MAXDWORD, MAXDWORD, &ov) ? 0 : (errno = EINVAL, -1);
	how = (fl->l_type == F_WRLCK ? LOCKFILE_EXCLUSIVE_LOCK : 0)
	      | (cmd == F_SETLK ? LOCKFILE_FAIL_IMMEDIATELY : 0);
	if (LockFileEx(f, how, 0, MAXDWORD, MAXDWORD, &ov))
		return 0;
	errno = EAGAIN;
	return -1;
}
#define fcntl av_fcntl

static unsigned long av_random_state = 1;
static inline void av_srandom(unsigned s) { av_random_state = s ? s : 1; }
static inline long av_random(void)
{
	/* xorshift32, 31 bits out */
	unsigned long x = av_random_state & 0xffffffffUL;
	x ^= (x << 13) & 0xffffffffUL;
	x ^= x >> 17;
	x ^= (x << 5) & 0xffffffffUL;
	av_random_state = x;
	return (long)(x >> 1);
}
#define srandom av_srandom
#define random av_random

static inline int av_mkdir(const char *path, int mode) { (void)mode; return _mkdir(path); }
#define mkdir av_mkdir
#define getuid() 0

#endif
