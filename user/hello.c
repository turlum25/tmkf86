#define SYS_EXIT        1
#define SYS_READ        3
#define SYS_WRITE       4
#define SYS_OPEN        5
#define SYS_CLOSE       6
#define SYS_WAIT        7
#define SYS_UNLINK      10
#define SYS_EXEC        11
#define SYS_CHDIR       12
#define SYS_GETPID      20
#define SYS_SETUID      23
#define SYS_GETUID      24
#define SYS_MKDIR       39
#define SYS_SETGID      46
#define SYS_GETGID      47
#define SYS_UNAME       57
#define SYS_SETHOSTNAME 74
#define SYS_GETDENTS    141
#define SYS_GETCWD      183

#define O_RDONLY 0x00
#define O_WRONLY 0x01
#define O_RDWR   0x02
#define O_CREAT  0x40

#define EXEC_SPAWN   0
#define EXEC_REPLACE 1

struct utsname {
    char sysname[16];
    char nodename[16];
    char release[16];
    char version[16];
    char machine[16];
};

struct pw_entry {
    char name[16];
    char pass[16];
    unsigned int uid;
    unsigned int gid;
    char home[32];
};

void _start(void);

void __declspec(naked) _entry(void) {
    __asm {
        mov ax, cs
        mov ds, ax
        mov es, ax
        mov ss, ax
        mov sp, 0xFFFE
        sti
        call _start
        mov ax, 1
        xor bx, bx
        int 0x80
    }
}

int syscall3(int num, unsigned int a1, unsigned int a2, unsigned int a3);
#pragma aux syscall3 = \
    0xCD 0x80 \
    parm [ax] [bx] [cx] [dx] \
    value [ax] \
    modify [ax bx cx dx si di];



static char cur_user[16] = "root";
static char cur_host[16] = "tmkf86";
static char cur_home[32] = "/";



void sys_exit(int code) {
    syscall3(SYS_EXIT, (unsigned int)code, 0, 0);
}

int sys_read(int fd, void *buf, unsigned int len) {
    return syscall3(SYS_READ, (unsigned int)fd, (unsigned int)buf, len);
}

int sys_write(int fd, const void *buf, unsigned int len) {
    return syscall3(SYS_WRITE, (unsigned int)fd, (unsigned int)buf, len);
}

int sys_open(const char *path, unsigned int flags) {
    return syscall3(SYS_OPEN, (unsigned int)path, flags, 0);
}

int sys_close(int fd) {
    return syscall3(SYS_CLOSE, (unsigned int)fd, 0, 0);
}

int sys_wait(int *status) {
    return syscall3(SYS_WAIT, (unsigned int)status, 0, 0);
}

int sys_unlink(const char *path) {
    return syscall3(SYS_UNLINK, (unsigned int)path, 0, 0);
}

int sys_exec(const char *path, const char *args, unsigned int mode) {
    return syscall3(SYS_EXEC, (unsigned int)path, (unsigned int)args, mode);
}

int sys_chdir(const char *path) {
    return syscall3(SYS_CHDIR, (unsigned int)path, 0, 0);
}

int sys_getpid(void) {
    return syscall3(SYS_GETPID, 0, 0, 0);
}

int sys_setuid(unsigned int uid) {
    return syscall3(SYS_SETUID, uid, 0, 0);
}

int sys_getuid(void) {
    return syscall3(SYS_GETUID, 0, 0, 0);
}

int sys_mkdir(const char *path) {
    return syscall3(SYS_MKDIR, (unsigned int)path, 0, 0);
}

int sys_setgid(unsigned int gid) {
    return syscall3(SYS_SETGID, gid, 0, 0);
}

int sys_getgid(void) {
    return syscall3(SYS_GETGID, 0, 0, 0);
}

int sys_uname(struct utsname *buf) {
    return syscall3(SYS_UNAME, (unsigned int)buf, 0, 0);
}

int sys_sethostname(const char *name, unsigned int len) {
    return syscall3(SYS_SETHOSTNAME, (unsigned int)name, len, 0);
}

int sys_getdents(const char *path, char *buf, unsigned int len) {
    return syscall3(SYS_GETDENTS, (unsigned int)path, (unsigned int)buf, len);
}

int sys_getcwd(char *buf, unsigned int len) {
    return syscall3(SYS_GETCWD, (unsigned int)buf, len, 0);
}

unsigned int strlen(const char *s) {
    unsigned int n = 0;
    while (s[n]) n++;
    return n;
}

int strcmp(const char *a, const char *b) {
    while (*a && (*a == *b)) { a++; b++; }
    return *(const unsigned char *)a - *(const unsigned char *)b;
}

void str_cpy(char *dst, const char *src) {
    while ((*dst++ = *src++) != '\0');
}

unsigned int atou(const char *s) {
    unsigned int v = 0;
    while (*s >= '0' && *s <= '9') {
        v = v * 10 + (unsigned int)(*s - '0');
        s++;
    }
    return v;
}

void puts(const char *s) {
    sys_write(1, s, strlen(s));
}

void putnum(int v) {
    char buf[8];
    int i = 0;
    if (v < 0) { puts("-"); v = -v; }
    if (v == 0) { puts("0"); return; }
    while (v > 0) { buf[i++] = '0' + (v % 10); v /= 10; }
    while (i > 0) sys_write(1, &buf[--i], 1);
}

int readline(char *buf, int max) {
    int n = sys_read(0, buf, (unsigned int)(max - 1));
    if (n < 0) n = 0;
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) {
        n--;
    }
    buf[n] = '\0';
    return n;
}


int tokenize(char *line, char **argv, const char **argstr_out) {
    int argc = 0;
    char *p = line;
    *argstr_out = "";

    while (*p == ' ' || *p == '\t') p++;
    if (!*p) return 0;

    argv[argc++] = p;
    while (*p && *p != ' ' && *p != '\t') p++;
    if (*p) {
        *p++ = '\0';
        while (*p == ' ' || *p == '\t') p++;
        *argstr_out = p;
    }

    while (*p && argc < 15) {
        while (*p == ' ' || *p == '\t') *p++ = '\0';
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
    }
    argv[argc] = 0;
    return argc;
}

int parse_pw_line(char *line, struct pw_entry *pw) {
    char *p = line;
    char *f[5];
    int i;
    for (i = 0; i < 5; i++) {
        f[i] = p;
        while (*p && *p != ':' && *p != '\r' && *p != '\n') p++;
        if (i < 4 && *p != ':') return 0;
        if (*p) *p++ = '\0';
    }
    for (i = 0; i < 15 && f[0][i]; i++) pw->name[i] = f[0][i];
    pw->name[i] = '\0';
    for (i = 0; i < 15 && f[1][i]; i++) pw->pass[i] = f[1][i];
    pw->pass[i] = '\0';
    pw->uid = atou(f[2]);
    pw->gid = atou(f[3]);
    for (i = 0; i < 31 && f[4][i]; i++) pw->home[i] = f[4][i];
    pw->home[i] = '\0';
    return 1;
}

int lookup_user(const char *name, unsigned int uid, int by_uid, struct pw_entry *out) {
    char buf[512];
    char line[80];
    int fd = sys_open("/etc/passwd", O_RDONLY);
    int n, i = 0, j = 0;
    if (fd == -1) return 0;
    n = sys_read(fd, buf, sizeof(buf) - 1);
    sys_close(fd);
    if (n == -1 || n == 0) return 0;
    buf[n] = '\0';

    while (i != n + 1) {
        if (buf[i] == '\n' || buf[i] == '\0') {
            line[j] = '\0';
            if (j != 0 && parse_pw_line(line, out)) {
                if (!by_uid && strcmp(out->name, name) == 0) return 1;
                if (by_uid && out->uid == uid) return 1;
            }
            j = 0;
        } else if (buf[i] != '\r' && j != 79) {
            line[j++] = buf[i];
        }
        i++;
    }
    return 0;
}

void sync_identity(void) {
    struct pw_entry pw;
    int uid = sys_getuid();
    int i;
    if (uid != -1 && lookup_user(0, (unsigned int)uid, 1, &pw)) {
        for (i = 0; i != 15 && pw.name[i]; i++) cur_user[i] = pw.name[i];
        cur_user[i] = '\0';
        for (i = 0; i != 31 && pw.home[i]; i++) cur_home[i] = pw.home[i];
        cur_home[i] = '\0';
    } else {
        str_cpy(cur_user, "root");
        str_cpy(cur_home, "/");
    }
}

void cmd_ls(int argc, char **argv) {
    int opt_all = 0, opt_long = 0, opt_one = 0, opt_classify = 0, opt_dir_only = 0, opt_reverse = 0;
    int first_path = argc, path_count, p, i, j, k, c, n, count, found, printed, is_dir, len, cmp;
    char path[256], comp[64], list[512], full[256], probe[16];
    char names[32][64];
    int is_dirs[32];
    const char *raw_path, *dots[2];

    for (i = 1; i < argc; i++) {
        if (argv[i][0] != '-' || argv[i][1] == '\0') {
            first_path = i;
            break;
        }
        if (argv[i][1] == '-' && argv[i][2] == '\0') {
            first_path = i + 1;
            break;
        }
        for (j = 1; argv[i][j]; j++) {
            switch (argv[i][j]) {
                case 'a': opt_all = 1; break;
                case 'l': opt_long = 1; break;
                case '1': opt_one = 1; break;
                case 'F': opt_classify = 1; break;
                case 'd': opt_dir_only = 1; break;
                case 'r': opt_reverse = 1; break;
                default:
                    puts("ls: invalid option -- '");
                    probe[0] = argv[i][j];
                    probe[1] = '\0';
                    puts(probe);
                    puts("'\n");
                    return;
            }
        }
    }

    path_count = argc - first_path;
    for (p = 0; p < (path_count <= 0 ? 1 : path_count); p++) {
        raw_path = (path_count <= 0) ? "" : argv[first_path + p];
        if (p > 0) puts("\n");

        i = 0;
        if (!raw_path || raw_path[0] == '\0') {
            path[0] = '\0';
        } else if (raw_path[0] == '/') {
            path[0] = '/';
            path[1] = '\0';
            i = 1;
        } else {
            path[0] = '\0';
        }

        found = 1;
        while (raw_path && raw_path[i]) {
            c = 0;
            while (raw_path[i] && raw_path[i] != '/') {
                if (c < 63) comp[c++] = raw_path[i];
                i++;
            }
            comp[c] = '\0';
            while (raw_path[i] == '/') i++;
            if (c == 0) continue;

            if ((comp[0] == '.' && comp[1] == '\0') ||
                (comp[0] == '.' && comp[1] == '.' && comp[2] == '\0')) {
                if (path[0] == '\0' || (path[0] == '.' && path[1] == '\0')) {
                    j = 0;
                    while ((path[j] = comp[j])) j++;
                } else {
                    len = 0;
                    while (path[len]) len++;
                    if (len > 0 && path[len - 1] != '/') {
                        path[len++] = '/';
                        path[len] = '\0';
                    }
                    j = 0;
                    while ((path[len + j] = comp[j])) j++;
                }
                continue;
            }

            n = sys_getdents(path, list, sizeof(list));
            if (n < 0) {
                found = 0;
                break;
            }
            list[n < (int)sizeof(list) ? n : (int)sizeof(list) - 1] = '\0';

            count = 0;
            j = 0;
            while (list[j] && count < 32) {
                k = 0;
                while (list[j] == ' ' || list[j] == '\n' || list[j] == '\r' || list[j] == '\t') j++;
                if (!list[j]) break;
                while (list[j] && list[j] != ' ' && list[j] != '\n' && list[j] != '\r' && list[j] != '\t') {
                    if (k < 62) names[count][k++] = list[j];
                    j++;
                }
                names[count][k] = '\0';
                if (k > 1 && names[count][k - 1] == '/') names[count][k - 1] = '\0';
                count++;
            }

            found = 0;
            for (k = 0; k < count; k++) {
                j = 0;
                cmp = 0;
                while (names[k][j] || comp[j]) {
                    char ca = (names[k][j] >= 'A' && names[k][j] <= 'Z') ? (char)(names[k][j] + 32) : names[k][j];
                    char cb = (comp[j] >= 'A' && comp[j] <= 'Z') ? (char)(comp[j] + 32) : comp[j];
                    if (ca != cb) {
                        cmp = (int)(unsigned char)ca - (int)(unsigned char)cb;
                        break;
                    }
                    j++;
                }
                if (cmp == 0) {
                    if (path[0] == '\0' || (path[0] == '.' && path[1] == '\0')) {
                        j = 0;
                        while ((path[j] = names[k][j])) j++;
                    } else {
                        len = 0;
                        while (path[len]) len++;
                        if (len > 0 && path[len - 1] != '/') {
                            path[len++] = '/';
                            path[len] = '\0';
                        }
                        j = 0;
                        while ((path[len + j] = names[k][j])) j++;
                    }
                    found = 1;
                    break;
                }
            }
            if (!found) break;
        }

        if (!found) {
            puts("ls: cannot access '");
            puts(raw_path);
            puts("': No such file or directory\n");
            continue;
        }

        is_dir = sys_getdents(path, probe, sizeof(probe)) >= 0;
        if (opt_dir_only || !is_dir) {
            if (opt_long) puts(is_dir ? "drwxr-xr-x 1 root root 0 " : "-rw-r--r-- 1 root root 0 ");
            puts(raw_path[0] ? raw_path : ".");
            if (opt_classify && is_dir) puts("/");
            puts("\n");
            continue;
        }

        if (path_count > 1) {
            puts(raw_path);
            puts(":\n");
        }

        n = sys_getdents(path, list, sizeof(list));
        if (n < 0) {
            puts("ls: failed\n");
            continue;
        }
        list[n < (int)sizeof(list) ? n : (int)sizeof(list) - 1] = '\0';

        count = 0;
        j = 0;
        while (list[j] && count < 32) {
            k = 0;
            while (list[j] == ' ' || list[j] == '\n' || list[j] == '\r' || list[j] == '\t') j++;
            if (!list[j]) break;
            while (list[j] && list[j] != ' ' && list[j] != '\n' && list[j] != '\r' && list[j] != '\t') {
                if (k < 62) names[count][k++] = list[j];
                j++;
            }
            names[count][k] = '\0';
            is_dirs[count] = 0;
            if (k > 1 && names[count][k - 1] == '/') {
                names[count][k - 1] = '\0';
                is_dirs[count] = 1;
            }
            count++;
        }

        for (i = 0; i < count; i++) {
            if (!is_dirs[i]) {
                if (path[0] == '\0' || (path[0] == '.' && path[1] == '\0')) {
                    j = 0;
                    while ((full[j] = names[i][j])) j++;
                } else {
                    len = 0;
                    while ((full[len] = path[len])) len++;
                    if (len > 0 && full[len - 1] != '/') {
                        full[len++] = '/';
                        full[len] = '\0';
                    }
                    j = 0;
                    while ((full[len + j] = names[i][j])) j++;
                }
                is_dirs[i] = sys_getdents(full, probe, sizeof(probe)) >= 0;
            }
        }

        for (i = 0; i < count - 1; i++) {
            for (j = i + 1; j < count; j++) {
                k = 0;
                cmp = 0;
                while (names[i][k] || names[j][k]) {
                    char ca = (names[i][k] >= 'A' && names[i][k] <= 'Z') ? (char)(names[i][k] + 32) : names[i][k];
                    char cb = (names[j][k] >= 'A' && names[j][k] <= 'Z') ? (char)(names[j][k] + 32) : names[j][k];
                    if (ca != cb) {
                        cmp = (int)(unsigned char)ca - (int)(unsigned char)cb;
                        break;
                    }
                    k++;
                }
                if ((!opt_reverse && cmp > 0) || (opt_reverse && cmp < 0)) {
                    int td = is_dirs[i];
                    is_dirs[i] = is_dirs[j];
                    is_dirs[j] = td;
                    for (k = 0; k < 64; k++) {
                        char tc = names[i][k];
                        names[i][k] = names[j][k];
                        names[j][k] = tc;
                    }
                }
            }
        }

        printed = 0;
        if (opt_all) {
            dots[0] = ".";
            dots[1] = "..";
            for (i = 0; i < 2; i++) {
                if (opt_long) puts("drwxr-xr-x 1 root root 0 ");
                puts(dots[i]);
                if (opt_classify) puts("/");
                puts((opt_one || opt_long) ? "\n" : "  ");
                printed++;
            }
        }

        for (i = 0; i < count; i++) {
            if (!opt_all && names[i][0] == '.') continue;
            if (opt_long) {
                puts(is_dirs[i] ? "drwxr-xr-x 1 root root 0 " : "-rw-r--r-- 1 root root 0 ");
            }
            puts(names[i]);
            if (opt_classify && is_dirs[i]) puts("/");
            puts((opt_one || opt_long) ? "\n" : "  ");
            printed++;
        }

        if (printed > 0 && !opt_one && !opt_long) puts("\n");
    }
}

void cmd_cd(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : cur_home;
    if (sys_chdir(dir) < 0) puts("cd: failed\n");
}

void cmd_pwd(void) {
    char cwd[64];
    if (sys_getcwd(cwd, sizeof(cwd)) >= 0) {
        puts(cwd);
        puts("\n");
    }
}

/*void cmd_cat(int argc, char **argv) {
    char buf[128];
    int fd, n;
    if (argc < 2) { puts("usage: cat <file>\n"); return; }
    fd = sys_open(argv[1], O_RDONLY);
    if (fd < 0) { puts("cat: not found\n"); return; }
    while ((n = sys_read(fd, buf, sizeof(buf))) > 0) {
        sys_write(1, buf, (unsigned int)n);
    }
    sys_close(fd);
    puts("\n");
}*/

void cmd_touch(int argc, char **argv) {
    int fd;
    if (argc < 2) { puts("usage: touch <file>\n"); return; }
    fd = sys_open(argv[1], O_CREAT | O_WRONLY);
    if (fd < 0) puts("touch: failed\n");
    else sys_close(fd);
}

void cmd_mkdir(int argc, char **argv) {
    if (argc < 2) { puts("usage: mkdir <dir>\n"); return; }
    if (sys_mkdir(argv[1]) < 0) puts("mkdir: failed\n");
}

void cmd_rm(int argc, char **argv) {
    if (argc < 2) { puts("usage: rm <file>\n"); return; }
    if (sys_unlink(argv[1]) < 0) puts("rm: failed\n");
}

void cmd_echo(int argc, char **argv) {
    int i;
    for (i = 1; i < argc; i++) {
        puts(argv[i]);
        if (i + 1 < argc) puts(" ");
    }
    puts("\n");
}

void cmd_uname(int argc, char **argv) {
    struct utsname u;
    if (sys_uname(&u) < 0) {
        puts("uname: failed\n");
        return;
    }
    if (argc < 2 || strcmp(argv[1], "-s") == 0) {
        puts(u.sysname);
        puts("\n");
    } else if (strcmp(argv[1], "-n") == 0) {
        puts(u.nodename);
        puts("\n");
    } else if (strcmp(argv[1], "-r") == 0) {
        puts(u.release);
        puts("\n");
    } else if (strcmp(argv[1], "-v") == 0) {
        puts(u.version);
        puts("\n");
    } else if (strcmp(argv[1], "-m") == 0) {
        puts(u.machine);
        puts("\n");
    } else if (strcmp(argv[1], "-a") == 0) {
        puts(u.sysname);  puts(" ");
        puts(u.nodename); puts(" ");
        puts(u.release);  puts(" ");
        puts(u.version);  puts(" ");
        puts(u.machine);  puts("\n");
    } else {
        puts("usage: uname [-a|-s|-n|-r|-v|-m]\n");
    }
}

void cmd_hostname(int argc, char **argv) {
    if (argc > 1) {
        int i;
        for (i = 0; i < 15 && argv[1][i]; i++) cur_host[i] = argv[1][i];
        cur_host[i] = '\0';
        sys_sethostname(cur_host, strlen(cur_host));
    } else {
        puts(cur_host);
        puts("\n");
    }
}

void cmd_id(void) {
    int uid = sys_getuid();
    int gid = sys_getgid();
    puts("uid=");
    putnum(uid < 0 ? 0 : uid);
    puts("(");
    puts(cur_user);
    puts(") gid=");
    putnum(gid < 0 ? 0 : gid);
    puts("\n");
}

void cmd_su(int argc, char **argv) {
    struct pw_entry pw;
    char pass[32];
    const char *target = argc > 1 ? argv[1] : "root";
    if (!lookup_user(target, 0, 0, &pw)) {
        puts("su: unknown user\n");
        return;
    }
    if (sys_getuid() != 0 && pw.pass[0] != '\0') {
        puts("Password: ");
        readline(pass, sizeof(pass));
        if (strcmp(pass, pw.pass) != 0) {
            puts("su: authentication failure\n");
            return;
        }
    }
    sys_setgid(pw.gid);
    if (sys_setuid(pw.uid) == -1) {
        puts("su: permission denied\n");
        return;
    }
    sync_identity();
    if (pw.home[0]) sys_chdir(pw.home);
}

void cmd_login(void) {
    char user[32];
    char pass[32];
    struct pw_entry pw;
    while (1) {
        puts("\n");
        puts(cur_host);
        puts(" login: ");
        if (readline(user, sizeof(user)) == 0) continue;
        if (!lookup_user(user, 0, 0, &pw)) {
            puts("Login incorrect\n");
            continue;
        }
        if (pw.pass[0] != '\0') {
            puts("Password: ");
            readline(pass, sizeof(pass));
            if (strcmp(pass, pw.pass) != 0) {
                puts("Login incorrect\n");
                continue;
            }
        }
        sys_setgid(pw.gid);
        sys_setuid(pw.uid);
        sync_identity();
        if (pw.home[0]) sys_chdir(pw.home);
        return;
    }
}

void cmd_pid(void) {
    putnum(sys_getpid());
    puts("\n");
}

void cmd_exit(int argc) {
	puts("logout\n");
    sys_exit(argc > 1 ? 1 : 0);
}

void cmd_head(int argc, char **argv) {
	char buf[512];
	int fd, n, i = 0, lines = 0, limit = 10;
	const char *path = 0;

	if (argc < 2) { puts("usage: head [-n] <file>\n"); return; }
	if (argv[1][0] == '-' && argv[1][1] >= '0' && argv[1][1] <= '9') {
		limit = (int)atou(argv[1] + 1);
		if (argc < 3) { puts("usage: head [-n] <file>\n"); return; }
		path = argv[2];
	} else {
		path = argv[1];
	}

	fd = sys_open(path, O_RDONLY);
	if (fd < 0) { puts("head: not found\n"); return; }
	while ((n = sys_read(fd, buf, sizeof(buf))) > 0 && lines < limit) {
		for (i = 0; i < n && lines < limit; i++) {
			sys_write(1, &buf[i], 1);
			if (buf[i] == '\n') lines++;
		}
	}
	sys_close(fd);
}

int str_has(const char *hay, const char *needle) {
	int i, j;
	if (!needle[0]) return 1;
	for (i = 0; hay[i]; i++) {
		for (j = 0; needle[j] && hay[i + j] == needle[j]; j++);
		if (!needle[j]) return 1;
	}
	return 0;
}

void cmd_grep(int argc, char **argv) {
	char buf[512];
	char line[128];
	int fd, n, i, j = 0;

	if (argc < 3) { puts("usage: grep <pattern> <file>\n"); return; }
	fd = sys_open(argv[2], O_RDONLY);
	if (fd < 0) { puts("grep: not found\n"); return; }

	while ((n = sys_read(fd, buf, sizeof(buf))) > 0) {
		for (i = 0; i < n; i++) {
			if (buf[i] == '\n' || buf[i] == '\0') {
				line[j] = '\0';
				if (str_has(line, argv[1])) {
					puts(line);
					puts("\n");
				}
				j = 0;
			} else if (buf[i] != '\r' && j < 127) {
				line[j++] = buf[i];
			}
		}
	}
	if (j > 0) {
		line[j] = '\0';
		if (str_has(line, argv[1])) {
			puts(line);
			puts("\n");
		}
	}
	sys_close(fd);
}

void cmd_cp(int argc, char **argv) {
	char buf[512];
	int src, dst, n;

	if (argc < 3) { puts("usage: cp <src> <dst>\n"); return; }
	src = sys_open(argv[1], O_RDONLY);
	if (src < 0) { puts("cp: cannot open source\n"); return; }

	sys_unlink(argv[2]);
	dst = sys_open(argv[2], O_CREAT | O_WRONLY);
	if (dst < 0) {
		sys_close(src);
		puts("cp: cannot create dest\n");
		return;
	}

	while ((n = sys_read(src, buf, sizeof(buf))) > 0) {
		if (sys_write(dst, buf, (unsigned int)n) < 0) {
			puts("cp: write error\n");
			break;
		}
	}
	sys_close(src);
	sys_close(dst);
}

int sys_uptime(void) {
	return syscall3(99, 0, 0, 0);
}

void cmd_uptime(void) {
	int s = sys_uptime();
	int m = s / 60;
	int h = m / 60;
	puts("up ");
	putnum(h); puts("h ");
	putnum(m % 60); puts("m ");
	putnum(s % 60); puts("s\n");
}

void cmd_write(int argc, char **argv, const char *argstr) {
    const char *p = argstr;
    int fd;
    if (argc < 3) { puts("usage: write <file> <text>\n"); return; }
    while (*p && *p != ' ' && *p != '\t') p++;
    while (*p == ' ' || *p == '\t') p++;

    sys_unlink(argv[1]);
    fd = sys_open(argv[1], O_CREAT | O_WRONLY);
    if (fd < 0) { puts("write: failed\n"); return; }
    sys_write(fd, p, strlen(p));
    sys_write(fd, "\n", 1);
    sys_close(fd);
}

void cmd_useradd(int argc, char **argv) {
    char buf[512];
    int fd, n = 0, i;
    const char *home;

    if (sys_getuid() != 0) { puts("useradd: permission denied\n"); return; }
    if (argc < 5) { puts("usage: useradd <name> <pass> <uid> <gid> [home]\n"); return; }
    home = argc > 5 ? argv[5] : "/";

    fd = sys_open("/etc/passwd", O_RDONLY);
    if (fd >= 0) {
        n = sys_read(fd, buf, sizeof(buf) - 64);
        sys_close(fd);
        if (n < 0) n = 0;
    }

    if (n > 0 && buf[n - 1] != '\n') buf[n++] = '\n';
    for (i = 0; argv[1][i] && n < 500; i++) buf[n++] = argv[1][i];
    buf[n++] = ':';
    for (i = 0; argv[2][i] && n < 500; i++) buf[n++] = argv[2][i];
    buf[n++] = ':';
    for (i = 0; argv[3][i] && n < 500; i++) buf[n++] = argv[3][i];
    buf[n++] = ':';
    for (i = 0; argv[4][i] && n < 500; i++) buf[n++] = argv[4][i];
    buf[n++] = ':';
    for (i = 0; home[i] && n < 500; i++) buf[n++] = home[i];
    buf[n++] = '\n';

    sys_unlink("/etc/passwd");
    fd = sys_open("/etc/passwd", O_CREAT | O_WRONLY);
    if (fd < 0) { puts("useradd: failed\n"); return; }
    sys_write(fd, buf, (unsigned int)n);
	sys_close(fd);
}

void cmd_reboot(void) {
	puts("just imagine thinking this would work. HA! this doesn't.\n");
}


void cmd_cat(int argc, char **argv) {
    static char buf[256];
    int i, fd, n;

    if (argc < 2) {
        while ((n = sys_read(0, buf, sizeof(buf))) > 0) {
            sys_write(1, buf, n);
        }
        return;
    }

    for (i = 1; i < argc; i++) {
        fd = sys_open(argv[i], 0x00);
        if (fd < 0) {
            puts("cat: ");
            puts(argv[i]);
            puts(": No such file or directory\n");
            continue;
        }
        while ((n = sys_read(fd, buf, sizeof(buf))) > 0) {
            sys_write(1, buf, n);
        }
        sys_close(fd);
    }
}


void dispatch(int argc, char **argv, const char *argstr, int *last_status) {
    if (argc == 0) return;

    if      (strcmp(argv[0], "help") == 0)     puts("ls, cd, pwd, cat, head, grep, cp, write, touch, mkdir, rm, echo, clear, uname, hostname, uptime, whoami, id, su, login, useradd, pid, status, reboot, exit\n");
    else if (strcmp(argv[0], "ls") == 0)       cmd_ls(argc, argv);
    else if (strcmp(argv[0], "cd") == 0)       cmd_cd(argc, argv);
    else if (strcmp(argv[0], "pwd") == 0)      cmd_pwd();
    else if (strcmp(argv[0], "cat") == 0)      cmd_cat(argc, argv);
    else if (strcmp(argv[0], "head") == 0)     cmd_head(argc, argv);
    else if (strcmp(argv[0], "grep") == 0)     cmd_grep(argc, argv);
    else if (strcmp(argv[0], "cp") == 0)       cmd_cp(argc, argv);
    else if (strcmp(argv[0], "write") == 0)    cmd_write(argc, argv, argstr);
    else if (strcmp(argv[0], "touch") == 0)    cmd_touch(argc, argv);
    else if (strcmp(argv[0], "mkdir") == 0)    cmd_mkdir(argc, argv);
    else if (strcmp(argv[0], "rm") == 0)       cmd_rm(argc, argv);
    else if (strcmp(argv[0], "echo") == 0)     cmd_echo(argc, argv);
    else if (strcmp(argv[0], "clear") == 0)    puts("\033[2J\033[H");
    else if (strcmp(argv[0], "uname") == 0)    cmd_uname(argc, argv);
    else if (strcmp(argv[0], "hostname") == 0) cmd_hostname(argc, argv);
    else if (strcmp(argv[0], "uptime") == 0)   cmd_uptime();
    else if (strcmp(argv[0], "whoami") == 0)   { puts(cur_user); puts("\n"); }
    else if (strcmp(argv[0], "id") == 0)       cmd_id();
    else if (strcmp(argv[0], "su") == 0)       cmd_su(argc, argv);
    else if (strcmp(argv[0], "login") == 0)    cmd_login();
    else if (strcmp(argv[0], "useradd") == 0)  cmd_useradd(argc, argv);
    else if (strcmp(argv[0], "pid") == 0)      cmd_pid();
    else if (strcmp(argv[0], "status") == 0)   { putnum(*last_status); puts("\n"); }
    else if (strcmp(argv[0], "exit") == 0)     cmd_exit(argc);
    else if (strcmp(argv[0], "reboot") == 0)   cmd_reboot();
    else {
        int has_slash = 0;
        int i = 0;
        int pid = -1;

        while (argv[0][i]) {
            if (argv[0][i] == '/') {
                has_slash = 1;
                break;
            }
            i++;
        }

        if (has_slash) {
            pid = sys_exec(argv[0], argstr, EXEC_SPAWN);
        } else {
            char binpath[64];
            int j = 0;
            const char *prefix = "/bin/";
            for (i = 0; prefix[i]; i++) binpath[j++] = prefix[i];
            for (i = 0; argv[0][i] && j < 63; i++) binpath[j++] = argv[0][i];
            binpath[j] = '\0';

            pid = sys_exec(binpath, argstr, EXEC_SPAWN);
            if (pid < 0) {
                pid = sys_exec(argv[0], argstr, EXEC_SPAWN);
            }
        }

        if (pid < 0) {
            puts("sh: not found: ");
            puts(argv[0]);
            puts("\n");
            *last_status = 127;
        } else {
            sys_wait(last_status);
        }
    }


}


void _start(void) {
    char line[128];
    char *argv[16];
    const char *argstr;
    int last_status = 0;
    struct utsname u;
    int fd;

    if (sys_uname(&u) == 0 && u.nodename[0]) {
        str_cpy(cur_host, u.nodename);
    }

    fd = sys_open("/etc/passwd", O_RDONLY);
    if (fd >= 0) {
        sys_close(fd);
        cmd_login();
    } else {
        sync_identity();
    }

    while (1) {
        char cwd[64];
        cwd[0] = '\0';

        puts(cur_user);
        puts("@");
        puts(cur_host);
        puts(":");
        if (sys_getcwd(cwd, sizeof(cwd)) > 0) {
            puts(cwd);
        } else {
            puts("/");
        }
        puts(sys_getuid() == 0 ? "# " : "$ ");

        if (readline(line, sizeof(line)) > 0) {
            int argc = tokenize(line, argv, &argstr);
            dispatch(argc, argv, argstr, &last_status);
        }
    }
}

