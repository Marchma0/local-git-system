#ifndef COMPAT_H
#define COMPAT_H

// Différences entre Linux/macOS et Windows (MinGW).
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define MKDIR(path) _mkdir(path)
#else
#define MKDIR(path) mkdir(path, 0755)
#endif

#endif
