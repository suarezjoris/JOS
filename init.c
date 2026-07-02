/* JOS init - PID 1 for a real Linux boot.
 * No libc: raw x86-64 syscalls. Mounts /proc and devtmpfs, opens the
 * console, then runs a tiny real shell (fork/exec-free builtins). */

typedef unsigned long u64;
typedef long          i64;

static i64 sys(i64 n, i64 a, i64 b, i64 c, i64 d, i64 e, i64 f) {
    i64 r;
    register i64 r10 __asm__("r10") = d;
    register i64 r8  __asm__("r8")  = e;
    register i64 r9  __asm__("r9")  = f;
    __asm__ volatile("syscall" : "=a"(r)
        : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9)
        : "rcx", "r11", "memory");
    return r;
}
#define SYS_read 0
#define SYS_write 1
#define SYS_open 2
#define SYS_close 3
#define SYS_dup2 33
#define SYS_fork 57
#define SYS_wait4 61
#define SYS_exit 60
#define SYS_uname 63
#define SYS_mount 165
#define SYS_reboot 169
#define SYS_getpid 39
#define SYS_chdir 80
#define SYS_getcwd 79
#define SYS_mkdir 83
#define SYS_getdents64 217
#define O_DIRECTORY 0200000
#define SYS_execve 59
#define SYS_umount2 166
#define SYS_finit_module 313
#define SYS_nanosleep 35

struct timespec { i64 tv_sec, tv_nsec; };
static void sleep_ms(i64 ms) {
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000 };
    sys(SYS_nanosleep, (i64)&ts, 0, 0, 0, 0, 0);
}
static int load_module(const char *path) {
    int fd = sys(SYS_open, (i64)path, 0, 0, 0, 0, 0);
    if (fd < 0) return -1;
    i64 r = sys(SYS_finit_module, fd, (i64)"", 0, 0, 0, 0);
    sys(SYS_close, fd, 0, 0, 0, 0, 0);
    return (int)r;
}
static int exists(const char *path) {
    int fd = sys(SYS_open, (i64)path, 0, 0, 0, 0, 0);
    if (fd < 0) return 0;
    sys(SYS_close, fd, 0, 0, 0, 0, 0);
    return 1;
}
/* A laptop's own internal drive means the USB key isn't reliably /dev/sda -
 * could be sdb, sdc, whatever enumerates after it. Try each candidate,
 * mount, and keep it only if a file we know we shipped is actually there;
 * otherwise unmount and try the next. Same fix as genxorg's event-node
 * detection: verify by content, don't assume a fixed device name. */
static int try_mount_by_marker(const char *mnt, const char *fstype, const char *marker) {
    static const char *letters[] = { "sda", "sdb", "sdc", "sdd", "sde", 0 };
    static const char *nums[]    = { "1", "2", 0 };
    char dev[16];
    for (int li = 0; letters[li]; li++) {
        for (int ni = 0; nums[ni]; ni++) {
            int p = 0;
            dev[p++] = '/'; dev[p++] = 'd'; dev[p++] = 'e'; dev[p++] = 'v'; dev[p++] = '/';
            for (const char *c = letters[li]; *c; c++) dev[p++] = *c;
            for (const char *c = nums[ni];    *c; c++) dev[p++] = *c;
            dev[p] = 0;
            if (sys(SYS_mount, (i64)dev, (i64)mnt, (i64)fstype, 0, 0, 0) == 0) {
                if (exists(marker)) return 1;
                sys(SYS_umount2, (i64)mnt, 0, 0, 0, 0, 0);
            }
        }
    }
    return 0;
}

static u64 slen(const char *s) { u64 n = 0; while (s[n]) n++; return n; }
static void puts(const char *s) { sys(SYS_write, 1, (i64)s, slen(s), 0, 0, 0); }
static void putn(u64 n) {
    char b[24]; int i = 0;
    if (!n) { puts("0"); return; }
    while (n) { b[i++] = '0' + n % 10; n /= 10; }
    char o[24]; int j = 0; while (i) o[j++] = b[--i]; o[j] = 0; puts(o);
}
static int streq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int startw(const char *s, const char *p) { while (*p) { if (*s++ != *p++) return 0; } return 1; }

/* struct utsname: 6 fixed-size char fields */
struct utsname { char sysname[65], nodename[65], release[65], version[65], machine[65], domain[65]; };

static void cat(const char *path) {
    int fd = sys(SYS_open, (i64)path, 0 /*O_RDONLY*/, 0, 0, 0, 0);
    if (fd < 0) { puts("cat: cannot open "); puts(path); puts("\n"); return; }
    char buf[1024]; i64 n;
    while ((n = sys(SYS_read, fd, (i64)buf, sizeof(buf), 0, 0, 0)) > 0)
        sys(SYS_write, 1, (i64)buf, n, 0, 0, 0);
    sys(SYS_close, fd, 0, 0, 0, 0, 0);
}

static void cmd_ls(const char *path) {
    const char *p = path[0] ? path : ".";
    int fd = sys(SYS_open, (i64)p, O_DIRECTORY, 0, 0, 0, 0);
    if (fd < 0) { puts("ls: cannot open "); puts(p); puts("\n"); return; }
    char buf[2048]; i64 n;
    while ((n = sys(SYS_getdents64, fd, (i64)buf, sizeof(buf), 0, 0, 0)) > 0) {
        i64 off = 0;
        while (off < n) {                      /* struct linux_dirent64 */
            char *d = buf + off;
            unsigned short reclen = *(unsigned short *)(d + 16);
            puts(d + 19); puts("\n");           /* d_name starts at offset 19 */
            off += reclen;
        }
    }
    sys(SYS_close, fd, 0, 0, 0, 0, 0);
}
static void cmd_cd(const char *arg) {
    const char *p = arg[0] ? arg : "/";
    if (sys(SYS_chdir, (i64)p, 0, 0, 0, 0, 0) < 0) { puts("cd: no such dir: "); puts(p); puts("\n"); }
}
static void cmd_pwd(void) {
    char buf[256];
    if (sys(SYS_getcwd, (i64)buf, sizeof(buf), 0, 0, 0, 0) > 0) { puts(buf); puts("\n"); }
    else puts("pwd: failed\n");
}
static void cmd_mkdir(const char *p) {
    if (!p[0]) { puts("usage: mkdir DIR\n"); return; }
    if (sys(SYS_mkdir, (i64)p, 0755, 0, 0, 0, 0) < 0) { puts("mkdir: failed: "); puts(p); puts("\n"); }
    else { puts("created "); puts(p); puts("\n"); }
}

static i64 readline(char *buf, i64 max) {
    i64 len = 0;
    for (;;) {
        char c; i64 n = sys(SYS_read, 0, (i64)&c, 1, 0, 0, 0);
        if (n <= 0) return -1;
        if (c == '\r' || c == '\n') { sys(SYS_write, 1, (i64)"\n", 1, 0, 0, 0); buf[len] = 0; return len; }
        if (c == 127 || c == 8) { if (len > 0) { len--; puts("\b \b"); } continue; }
        if (len < max - 1) { buf[len++] = c; sys(SYS_write, 1, (i64)&c, 1, 0, 0, 0); }
    }
}

/* The kernel jumps to _start with no CALL (no return address pushed), so RSP
 * arrives 16-byte aligned, not the ABI's "16-aligned minus 8" that every
 * compiled function assumes at entry. Without this trampoline, GCC's -O2
 * SSE-aligned stores (movaps) fault with #GP the moment they land here. */
__asm__(
    ".global _start\n"
    "_start:\n"
    "  xor %ebp, %ebp\n"
    "  and $-16, %rsp\n"
    "  call real_main\n"
    "  hlt\n"
);

static void __attribute__((used, noinline)) real_main(void) {
    /* mount the pseudo-filesystems a real UNIX needs */
    sys(SYS_mount, (i64)"proc", (i64)"/proc", (i64)"proc", 0, 0, 0);
    sys(SYS_mount, (i64)"dev",  (i64)"/dev",  (i64)"devtmpfs", 0, 0, 0);
    sys(SYS_mount, (i64)"sys",  (i64)"/sys",  (i64)"sysfs", 0, 0, 0);
    sys(SYS_mkdir, (i64)"/dev/pts", 0755, 0, 0, 0, 0);   /* xterm et al need PTYs */
    sys(SYS_mount, (i64)"devpts", (i64)"/dev/pts", (i64)"devpts", 0, 0, 0);

    int fd = sys(SYS_open, (i64)"/dev/console", 2 /*O_RDWR*/, 0, 0, 0, 0);
    sys(SYS_dup2, fd, 0, 0, 0, 0, 0);
    sys(SYS_dup2, fd, 1, 0, 0, 0, 0);
    sys(SYS_dup2, fd, 2, 0, 0, 0, 0);

    puts("\n=== JOS -> real Linux (UNIX userland) ===\n");
    struct utsname u;
    sys(SYS_uname, (i64)&u, 0, 0, 0, 0, 0);
    puts(u.sysname); puts(" "); puts(u.release); puts(" "); puts(u.machine);
    puts("  PID "); putn(sys(SYS_getpid, 0, 0, 0, 0, 0, 0)); puts(" (init)\n");

    /* USB mass-storage drivers, then the persistent + ESP partitions on the
     * same key JOS booted from. Retries: the block device can take a moment
     * to enumerate after the driver loads, and on a laptop with its own
     * internal drive the key may not be /dev/sda at all - try_mount_by_marker
     * probes candidates and confirms by content, not by assumed name. */
    load_module("/lib/modules/usb-storage.ko");
    load_module("/lib/modules/uas.ko");
    load_module("/lib/modules/fat.ko");
    load_module("/lib/modules/vfat.ko");
    int persist_ok = 0, esp_ok = 0;
    for (int i = 0; i < 15 && !(persist_ok && esp_ok); i++) {
        if (!persist_ok) persist_ok = try_mount_by_marker("/persist", "ext4", "/persist/var/lib/pacman");
        if (!esp_ok)      esp_ok    = try_mount_by_marker("/esp", "vfat", "/esp/jos.txt");
        if (!(persist_ok && esp_ok)) sleep_ms(300);
    }
    puts(persist_ok ? "persistent storage mounted at /persist\n"
                     : "no persistent storage found - pacman installs won't survive reboot\n");
    puts(esp_ok ? "ESP mounted at /esp\n" : "no ESP found\n");

    /* prove real processes: fork a child */
    i64 pid = sys(SYS_fork, 0, 0, 0, 0, 0, 0);
    if (pid == 0) { puts("  child says hi, pid "); putn(sys(SYS_getpid,0,0,0,0,0,0)); puts("\n"); sys(SYS_exit, 0,0,0,0,0,0); }
    sys(SYS_wait4, pid, 0, 0, 0, 0, 0);

    /* real shell: fork+exec Forshell (real fork/exec/pipe/signals/libc). If
     * the binary is missing or exec fails, fall through to the rescue shell
     * below so the console is never left dead. */
    puts("launching Forshell...\n");
    i64 shpid = sys(SYS_fork, 0, 0, 0, 0, 0, 0);
    if (shpid == 0) {
        char *argv[] = { "/bin/forshell", 0 };
        /* LD_LIBRARY_PATH: no ld.so.cache in this initramfs, and prebuilt
         * binaries like nano ship with no rpath, so point the loader at
         * /lib64 directly. Inherited by every child Forshell spawns. */
        char *envp[] = { "TERM=linux", "HOME=/root", "PATH=/persist/usr/bin:/usr/bin:/bin",
                          "LD_LIBRARY_PATH=/persist/usr/lib:/lib64", 0 };
        sys(SYS_execve, (i64)"/bin/forshell", (i64)argv, (i64)envp, 0, 0, 0);
        puts("exec /bin/forshell failed, dropping to rescue shell\n");
        sys(SYS_exit, 1, 0, 0, 0, 0, 0);
    }
    i64 wstatus = 0;
    sys(SYS_wait4, shpid, (i64)&wstatus, 0, 0, 0, 0);
    puts("Forshell wstatus=0x"); {
        const char *H = "0123456789abcdef";
        for (int i = 7; i >= 0; i--) { char c = H[(wstatus >> (i*4)) & 0xf]; sys(SYS_write, 1, (i64)&c, 1, 0, 0, 0); }
    }
    if ((wstatus & 0x7f) != 0) { puts("  killed by signal "); putn(wstatus & 0x7f); }
    else { puts("  exited with code "); putn((wstatus >> 8) & 0xff); }
    puts("\n");

    puts("Forshell exited. rescue shell. type 'help'.\n");
    char line[256];
    for (;;) {
        puts("unix$ ");
        if (readline(line, sizeof(line)) < 0) break;
        if (streq(line, "")) continue;
        else if (streq(line, "help")) puts("help uname echo cat <f> ls [d] cd <d> pwd mkdir <d> clear reboot\n");
        else if (streq(line, "uname")) { puts(u.sysname); puts(" "); puts(u.release); puts(" "); puts(u.machine); puts("\n"); }
        else if (startw(line, "echo ")) { puts(line + 5); puts("\n"); }
        else if (startw(line, "cat ")) cat(line + 4);
        else if (streq(line, "ls")) cmd_ls("");
        else if (startw(line, "ls ")) cmd_ls(line + 3);
        else if (startw(line, "cd ")) cmd_cd(line + 3);
        else if (streq(line, "pwd")) cmd_pwd();
        else if (startw(line, "mkdir ")) cmd_mkdir(line + 6);
        else if (streq(line, "clear")) puts("\033[2J\033[H");
        else if (streq(line, "reboot")) sys(SYS_reboot, 0xfee1dead, 672274793, 0x1234567, 0, 0, 0);
        else { puts("unknown: "); puts(line); puts("\n"); }
    }
    sys(SYS_reboot, 0xfee1dead, 672274793, 0x1234567, 0, 0, 0);
}
