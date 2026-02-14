#define _GNU_SOURCE
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <string.h>
#include <getopt.h>
#include <limits.h>

struct linux_dirent {
    long           d_ino;
    off_t          d_off;
    unsigned short d_reclen;
    char           d_name[];
};

#define BUF_SIZE 1024*1024*5

typedef struct {
    int full_path;
    int quoted;
    int recursive;
    int directories;
    int files;
} options_t;

void list_dir(const char *path, options_t *opts) {
    int fd, nread;
    char *buf = malloc(BUF_SIZE);
    if (!buf) {
        perror("malloc");
        return;
    }
    struct linux_dirent *d;
    int bpos;
    char d_type;
    char real_path_base[PATH_MAX];

    if (opts->full_path) {
        if (realpath(path, real_path_base) == NULL) {
            strncpy(real_path_base, path, PATH_MAX);
        }
    }

    fd = open(path, O_RDONLY | O_DIRECTORY);
    if (fd == -1) {
        // Skip directories we can't open instead of failing everything
        free(buf);
        return;
    }

    for ( ; ; ) {
        nread = syscall(SYS_getdents, fd, buf, BUF_SIZE);
        if (nread == -1) {
            perror("getdents");
            break;
        }
        if (nread == 0) break;

        for (bpos = 0; bpos < nread;) {
            d = (struct linux_dirent *) (buf + bpos);
            d_type = *(buf + bpos + d->d_reclen - 1);

            int is_dot = (strcmp(d->d_name, ".") == 0 || strcmp(d->d_name, "..") == 0);
            
            if (d->d_ino != 0) {
                int should_print = 0;
                if (d_type == DT_REG && opts->files) should_print = 1;
                if (d_type == DT_DIR && opts->directories && !is_dot) should_print = 1;

                if (should_print) {
                    const char *q = opts->quoted ? "\"" : "";
                    if (opts->full_path) {
                        printf("%s%s/%s%s\n", q, real_path_base, d->d_name, q);
                    } else {
                        // For non-full path in recursive mode, we should show the relative path from start
                        if (opts->recursive && strcmp(path, ".") != 0) {
                             printf("%s%s/%s%s\n", q, path, d->d_name, q);
                        } else {
                             printf("%s%s%s\n", q, d->d_name, q);
                        }
                    }
                }

                if (opts->recursive && d_type == DT_DIR && !is_dot) {
                    char sub_path[PATH_MAX];
                    snprintf(sub_path, PATH_MAX, "%s/%s", path, d->d_name);
                    list_dir(sub_path, opts);
                }
            }
            bpos += d->d_reclen;
        }
    }
    close(fd);
    free(buf);
}

void print_help(const char *progname) {
    printf("Usage: %s [OPTIONS] [DIRECTORY]\n", progname);
    printf("List directory contents using getdents() syscall.\n\n");
    printf("Options:\n");
    printf("  -f, --full-path    Print absolute paths\n");
    printf("  -q, --quoted       Wrap output in double quotes\n");
    printf("  -r, --recursive    List subdirectories recursively\n");
    printf("  -d, --directories  Include directories in output\n");
    printf("  -F, --files-only   Only include regular files (default)\n");
    printf("  -a, --all          Include both files and directories\n");
    printf("  -h, --help         Display this help menu\n");
}

int main(int argc, char *argv[]) {
    options_t opts = {0, 0, 0, 0, 1}; // Default: files only
    int opt;

    static struct option long_options[] = {
        {"full-path",   no_argument, 0, 'f'},
        {"quoted",      no_argument, 0, 'q'},
        {"recursive",   no_argument, 0, 'r'},
        {"directories", no_argument, 0, 'd'},
        {"files-only",  no_argument, 0, 'F'},
        {"all",         no_argument, 0, 'a'},
        {"help",        no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    while ((opt = getopt_long(argc, argv, "fqrdFah", long_options, NULL)) != -1) {
        switch (opt) {
            case 'f': opts.full_path = 1; break;
            case 'q': opts.quoted = 1; break;
            case 'r': opts.recursive = 1; break;
            case 'd': opts.directories = 1; opts.files = 0; break;
            case 'F': opts.files = 1; opts.directories = 0; break;
            case 'a': opts.files = 1; opts.directories = 1; break;
            case 'h': print_help(argv[0]); exit(EXIT_SUCCESS);
            default: exit(EXIT_FAILURE);
        }
    }

    const char *start_dir = (optind < argc) ? argv[optind] : ".";
    list_dir(start_dir, &opts);

    return EXIT_SUCCESS;
}
