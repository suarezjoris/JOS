/* fastfetch - real system info, for use from Forshell.
 * External program (fork/exec via PATH), same as ls/cat/nano - not a
 * Forshell builtin, since it doesn't need to touch shell state. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/sysinfo.h>

static char *read_line_containing(const char *path, const char *key) {
    static char buf[256];
    FILE *f = fopen(path, "r");
    if (!f) return NULL;
    while (fgets(buf, sizeof(buf), f)) {
        if (strncmp(buf, key, strlen(key)) == 0) { fclose(f); return buf; }
    }
    fclose(f);
    return NULL;
}

static void print_logo_line(const char *logo, const char *info) {
    printf("%-21s%s\n", logo, info);
}

int main(void) {
    struct utsname u;
    uname(&u);

    char host[256] = "JOS-Linux";
    gethostname(host, sizeof(host));

    char user_at_host[300];
    snprintf(user_at_host, sizeof(user_at_host), "root@%s", host);

    char cpu[256] = "unknown";
    char *l = read_line_containing("/proc/cpuinfo", "model name");
    if (l) {
        char *colon = strchr(l, ':');
        if (colon) {
            colon += 2;
            char *nl = strchr(colon, '\n'); if (nl) *nl = 0;
            snprintf(cpu, sizeof(cpu), "%s", colon);
        }
    }

    struct sysinfo si;
    sysinfo(&si);
    unsigned long total_mb = si.totalram * si.mem_unit / 1024 / 1024;
    unsigned long free_mb  = si.freeram  * si.mem_unit / 1024 / 1024;
    long uptime_s = si.uptime;

    long cores = sysconf(_SC_NPROCESSORS_ONLN);

    char line[256];
    printf("\n");
    print_logo_line("      _  ___  ____  ", user_at_host);
    print_logo_line("     | |/ _ \\/ ___| ", "------------------");
    snprintf(line, sizeof(line), "OS: %s", u.sysname);
    print_logo_line("  _  | | | | \\___ \\ ", line);
    snprintf(line, sizeof(line), "Kernel: %s", u.release);
    print_logo_line(" | |_| | |_| |___) |", line);
    snprintf(line, sizeof(line), "Arch: %s", u.machine);
    print_logo_line("  \\___/ \\___/|____/ ", line);
    snprintf(line, sizeof(line), "CPU: %s", cpu);
    print_logo_line("                    ", line);
    snprintf(line, sizeof(line), "Cores: %ld", cores);
    print_logo_line("                    ", line);
    snprintf(line, sizeof(line), "RAM: %lu MB used / %lu MB total", total_mb - free_mb, total_mb);
    print_logo_line("                    ", line);
    snprintf(line, sizeof(line), "Uptime: %ldm %lds", uptime_s / 60, uptime_s % 60);
    print_logo_line("                    ", line);
    print_logo_line("                    ", "Shell: Forshell");
    printf("\n");
    return 0;
}
