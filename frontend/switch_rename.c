/* Safe atomic-style rename() wrapper for Nintendo Switch (linked via -Wl,--wrap=rename):
 * libnx's fsdev (Horizon RenameFile) refuses to rename onto an existing file, which breaks
 * standard POSIX rename(tmp, target) overwrites in PokeDaisy settings, ROM art cache,
 * flight-area files, patches, and Switch config files. Adapted from PokeDaisy's switch/rename.c. */
#include <stdio.h>
#include <sys/stat.h>

int __real_rename(const char *from, const char *to);

int __wrap_rename(const char *from, const char *to) {
    if (!__real_rename(from, to))
        return 0;
    struct stat st;
    if (stat(to, &st) || !S_ISREG(st.st_mode))
        return -1;
    char old[4200];
    if (snprintf(old, sizeof old, "%s.old", to) >= (int)sizeof old)
        return -1;
    remove(old);
    if (__real_rename(to, old))
        return -1;
    if (__real_rename(from, to)) {
        __real_rename(old, to);
        return -1;
    }
    remove(old);
    return 0;
}
