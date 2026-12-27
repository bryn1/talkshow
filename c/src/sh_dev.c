/* c/src/sh_dev.c — dev-host sh_* definitions for c/build/blcc only
 * (test_main carries its own in test_foundation.c). */
#include <fcntl.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/* __DATE__/__TIME__ faces (preprocessor.h: dev-host definition). */
const char *pp_now_date(void) { return __DATE__; }
const char *pp_now_time(void) { return __TIME__; }

long sh_write(long fd, const void *buf, long n)
{
	return write((int)fd, buf, (size_t)n);
}

void sh_exit(long code)
{
	exit((int)code);
}

long sh_open(const char *path, long flags, long mode)
{
	return open(path, (int)flags, (int)(mode & 07777));
}

long sh_read(long fd, void *buf, long n)
{
	return read((int)fd, buf, (size_t)n);
}

long sh_lseek(long fd, long off, long w)
{
	return lseek((int)fd, off, (int)w);
}

long sh_close(long fd)
{
	return close((int)fd);
}

long sh_unlink(const char *path)
{
	return unlink(path);
}
