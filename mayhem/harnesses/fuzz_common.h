// Shared helpers for the albert fuzz harnesses (mayhem/ layer, not upstream).
#pragma once
#include <QByteArray>
#include <QString>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>

// A scratch file in $TMPDIR (default /tmp), created once and rewritten per input, so each
// input's result depends only on that input.
static inline std::string fuzz_scratch_path(const char *suffix)
{
    const char *tmp = getenv("TMPDIR");
    std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/albert_fuzz_XXXXXX" + suffix;
    int fd = mkstemps(tmpl.data(), (int)strlen(suffix));
    if (fd < 0) abort();
    close(fd);
    return tmpl;
}

static inline void fuzz_write_file(const std::string &path, const uint8_t *data, size_t size)
{
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) abort();
    if (size) fwrite(data, 1, size, f);
    fclose(f);
}
