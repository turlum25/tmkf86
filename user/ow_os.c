#include <stdint.h>
#include <stddef.h>

extern int16_t syscall3(uint16_t num, uint16_t a1, uint16_t a2, uint16_t a3);

void _exit(int status) {
	syscall3(1, (uint16_t)status, 0, 0);
	for (;;) { _asm { hlt } }
}

void exit(int status) {
	_exit(status);
}

int open(const char *path, int oflag, ...) {
	uint16_t flags = 0;
	if (oflag & 0x0001) flags |= 0x01;
	if (oflag & 0x0002) flags |= 0x02;
	if (oflag & 0x0020) flags |= 0x40;
	return (int)syscall3(5, (uint16_t)path, flags, 0);
}

int close(int fd) {
	return (int)syscall3(6, (uint16_t)fd, 0, 0);
}

int read(int fd, void *buf, unsigned int len) {
	return (int)syscall3(3, (uint16_t)fd, (uint16_t)buf, (uint16_t)len);
}

int write(int fd, const void *buf, unsigned int len) {
	return (int)syscall3(4, (uint16_t)fd, (uint16_t)buf, (uint16_t)len);
}

int unlink(const char *path) {
	return (int)syscall3(10, (uint16_t)path, 0, 0);
}

int remove(const char *path) {
	return unlink(path);
}

int chdir(const char *path) {
	return (int)syscall3(12, (uint16_t)path, 0, 0);
}

int mkdir(const char *path) {
	return (int)syscall3(39, (uint16_t)path, 0, 0);
}

int getpid(void) {
	return (int)syscall3(20, 0, 0, 0);
}

char *getcwd(char *buf, size_t size) {
	if (!buf || size == 0) return NULL;
	if (syscall3(183, (uint16_t)buf, (uint16_t)size, 0) < 0) return NULL;
	return buf;
}

int isatty(int fd) {
	return (fd >= 0 && fd <= 2) ? 1 : 0;
}

long lseek(int fd, long offset, int origin) {
	(void)fd; (void)offset; (void)origin;
	return 0L;
}

int tmkf_exec(const char *path, const char *args, int mode) {
	return (int)syscall3(11, (uint16_t)path, (uint16_t)args, (uint16_t)mode);
}

int tmkf_wait(int16_t *status) {
	return (int)syscall3(7, (uint16_t)status, 0, 0);
}

int tmkf_getdents(const char *path, char *buf, uint16_t len) {
	return (int)syscall3(141, (uint16_t)path, (uint16_t)buf, len);
}
