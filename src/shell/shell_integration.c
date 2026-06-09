#include "shell_integration.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if !defined(_WIN32) && !defined(__CYGWIN__)
#include <limits.h>
#include <unistd.h>
#endif

#define MARKER_BEGIN "# ttyd shell-integration begin"
#define MARKER_END   "# ttyd shell-integration end"
#define CONFIG_DIR   ".config/ttyd"

#define ENV_SHELL_INTEGRATION_DIR "TTYD_SHELL_INTEGRATION_DIR"

typedef struct {
    char *rc;
    const char *script_file;
    const char *installed_name;
} shell_info_t;

static char *read_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long sz = ftell(f);
    if (sz < 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    char *buf = malloc((size_t)sz + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    size_t n = fread(buf, 1, (size_t)sz, f);
    buf[n] = '\0';
    fclose(f);
    return buf;
}

static int file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static int join_path(char *out, size_t outsz, const char *dir, const char *file) {
    size_t dir_len = strlen(dir);
    int need_slash = dir_len > 0 && dir[dir_len - 1] != '/';
    int n = snprintf(out, outsz, need_slash ? "%s/%s" : "%s%s", dir, file);
    return n > 0 && (size_t)n < outsz;
}

static int mkdirs_for_file(const char *path) {
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", path);
    char *slash = strrchr(tmp, '/');
    if (!slash) return 0;
    *slash = '\0';
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    return mkdir(tmp, 0755) == 0 || errno == EEXIST ? 0 : -1;
}

static int copy_file(const char *src, const char *dst) {
    FILE *in = fopen(src, "rb");
    if (!in) return -1;
    if (mkdirs_for_file(dst) != 0) {
        fclose(in);
        return -1;
    }
    FILE *out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return -1;
    }
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            fclose(in);
            fclose(out);
            return -1;
        }
    }
    fclose(in);
    fclose(out);
    return 0;
}

static int resolve_script_path(const char *script_file, char *out, size_t outsz) {
    const char *dir = getenv(ENV_SHELL_INTEGRATION_DIR);
    if (dir && *dir && join_path(out, outsz, dir, script_file) && file_exists(out)) return 0;

    if (join_path(out, outsz, "scripts/shell-integration", script_file) && file_exists(out)) return 0;

#if !defined(_WIN32) && !defined(__CYGWIN__)
    char exe[PATH_MAX];
    ssize_t exe_len = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (exe_len > 0) {
        exe[exe_len] = '\0';
        char *slash = strrchr(exe, '/');
        if (slash) *slash = '\0';

        static const char *rel_dirs[] = {
            "../scripts/shell-integration",
            "scripts/shell-integration",
        };
        for (size_t i = 0; i < sizeof(rel_dirs) / sizeof(rel_dirs[0]); i++) {
            char dirbuf[PATH_MAX];
            if (snprintf(dirbuf, sizeof(dirbuf), "%s/%s", exe, rel_dirs[i]) >= (int)sizeof(dirbuf))
                continue;
            if (join_path(out, outsz, dirbuf, script_file) && file_exists(out)) return 0;
        }
    }
#endif

#ifdef TTYD_SHELL_INTEGRATION_DIR
    if (join_path(out, outsz, TTYD_SHELL_INTEGRATION_DIR, script_file) && file_exists(out)) return 0;
#endif

    return -1;
}

static int detect_shell(shell_info_t *out, const char *home) {
    const char *shell_env = getenv("SHELL");
    if (!shell_env || *shell_env == '\0') {
        fprintf(stderr, "ttyd: $SHELL is not set\n");
        return -1;
    }

    const char *basename = strrchr(shell_env, '/');
    basename = basename ? basename + 1 : shell_env;

    char rc_path[1024];
    if (strcmp(basename, "bash") == 0) {
        snprintf(rc_path, sizeof(rc_path), "%s/.bashrc", home);
        out->script_file    = "ttyd-shell-integration-bash";
        out->installed_name = "shell-integration-bash.sh";
    } else if (strcmp(basename, "zsh") == 0) {
        snprintf(rc_path, sizeof(rc_path), "%s/.zshrc", home);
        out->script_file    = "ttyd-shell-integration-zsh";
        out->installed_name = "shell-integration-zsh.sh";
    } else if (strcmp(basename, "fish") == 0) {
        snprintf(rc_path, sizeof(rc_path), "%s/.config/fish/config.fish", home);
        out->script_file    = "ttyd-shell-integration-fish";
        out->installed_name = "shell-integration-fish.fish";
    } else {
        fprintf(stderr, "ttyd: unsupported shell '%s' (supported: bash, zsh, fish)\n", basename);
        return -1;
    }

    out->rc = strdup(rc_path);
    return 0;
}

static int installed_script_path(const shell_info_t *si, const char *home, char *out, size_t outsz) {
    int n = snprintf(out, outsz, "%s/" CONFIG_DIR "/%s", home, si->installed_name);
    return n > 0 && (size_t)n < outsz;
}

static int rc_has_marker(const char *rc_path) {
    FILE *f = fopen(rc_path, "r");
    if (!f) return 0;
    char line[256];
    int found = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, MARKER_BEGIN)) {
            found = 1;
            break;
        }
    }
    fclose(f);
    return found;
}

static void free_shell_info(shell_info_t *si) { free(si->rc); }

int shell_integration_install(void) {
    const char *home = getenv("HOME");
    if (!home || *home == '\0') {
        fprintf(stderr, "ttyd: $HOME is not set\n");
        return 1;
    }

    shell_info_t si = {0};
    if (detect_shell(&si, home) != 0) return 1;

    char script_path[PATH_MAX];
    if (resolve_script_path(si.script_file, script_path, sizeof(script_path)) != 0) {
        fprintf(stderr,
                "ttyd: cannot find %s (set %s or run from the ttyd source tree)\n",
                si.script_file, ENV_SHELL_INTEGRATION_DIR);
        free_shell_info(&si);
        return 1;
    }

    char installed_path[1024];
    if (!installed_script_path(&si, home, installed_path, sizeof(installed_path))) {
        fprintf(stderr, "ttyd: installed script path too long\n");
        free_shell_info(&si);
        return 1;
    }

    if (copy_file(script_path, installed_path) != 0) {
        fprintf(stderr, "ttyd: cannot copy %s to %s: %s\n",
                script_path, installed_path, strerror(errno));
        free_shell_info(&si);
        return 1;
    }

    if (rc_has_marker(si.rc)) {
        printf("ttyd: shell integration already installed in %s\n", si.rc);
        printf("ttyd: script updated at %s\n", installed_path);
        free_shell_info(&si);
        return 0;
    }

    FILE *f = fopen(si.rc, "a");
    if (!f) {
        fprintf(stderr, "ttyd: cannot open %s for writing: %s\n", si.rc, strerror(errno));
        free_shell_info(&si);
        return 1;
    }

    fprintf(f, "\n%s\nsource ~/" CONFIG_DIR "/%s\n%s\n", MARKER_BEGIN, si.installed_name, MARKER_END);
    fclose(f);

    printf("ttyd: shell integration installed\n");
    printf("ttyd: script: %s\n", installed_path);
    printf("ttyd: entry:  %s\n", si.rc);
    printf("ttyd: restart your shell or run: source %s\n", si.rc);
    free_shell_info(&si);
    return 0;
}

int shell_integration_uninstall(void) {
    const char *home = getenv("HOME");
    if (!home || *home == '\0') {
        fprintf(stderr, "ttyd: $HOME is not set\n");
        return 1;
    }

    shell_info_t si = {0};
    if (detect_shell(&si, home) != 0) return 1;

    char installed_path[1024];
    installed_script_path(&si, home, installed_path, sizeof(installed_path));

    char *buf = read_file(si.rc);
    if (!buf) {
        printf("ttyd: shell integration not installed (file not found: %s)\n", si.rc);
        if (file_exists(installed_path)) unlink(installed_path);
        free_shell_info(&si);
        return 0;
    }

    char *begin = strstr(buf, MARKER_BEGIN);
    if (!begin) {
        printf("ttyd: shell integration not installed in %s\n", si.rc);
        free(buf);
        if (file_exists(installed_path)) unlink(installed_path);
        free_shell_info(&si);
        return 0;
    }
    char *end = strstr(begin, MARKER_END);
    if (!end) {
        fprintf(stderr, "ttyd: found begin marker but not end marker in %s; aborting\n", si.rc);
        free(buf);
        free_shell_info(&si);
        return 1;
    }
    end += strlen(MARKER_END);
    if (*end == '\n') end++;

    char *block_start = begin;
    if (block_start > buf && *(block_start - 1) == '\n') {
        char *prev = block_start - 1;
        if (prev > buf && *(prev - 1) == '\n') block_start--;
    }

    FILE *wf = fopen(si.rc, "w");
    if (!wf) {
        fprintf(stderr, "ttyd: cannot write to %s: %s\n", si.rc, strerror(errno));
        free(buf);
        free_shell_info(&si);
        return 1;
    }
    fwrite(buf, 1, block_start - buf, wf);
    fputs(end, wf);
    fclose(wf);

    if (file_exists(installed_path) && unlink(installed_path) != 0)
        fprintf(stderr, "ttyd: removed rc entry but could not delete %s: %s\n",
                installed_path, strerror(errno));

    printf("ttyd: shell integration removed from %s\n", si.rc);
    free(buf);
    free_shell_info(&si);
    return 0;
}
