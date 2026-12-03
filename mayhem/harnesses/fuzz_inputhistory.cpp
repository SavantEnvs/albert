// Fuzzes albert::detail::InputHistory (src/util/inputhistory.cpp): loads a JSON history file,
// then iterates/filters/trims it and writes it back in the destructor. Input: the history file
// bytes, then optionally a NUL byte followed by an op script (each op: 1 byte opcode + a
// '\n'-terminated UTF-8 argument).
#include "fuzz_common.h"
#include <QCoreApplication>
#include <albert/inputhistory.h>
#include <cstring>
using albert::detail::InputHistory;

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    static int qargc = 1;
    static char *qargv[] = {(char *)"fuzz_inputhistory", nullptr};
    new QCoreApplication(qargc, qargv);
    g_path = fuzz_scratch_path(".json");
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    const uint8_t *sep = (const uint8_t *)memchr(data, 0, size);
    const size_t file_len = sep ? (size_t)(sep - data) : size;
    fuzz_write_file(g_path, data, file_len);  // reset per input
    {
        InputHistory h(QString::fromStdString(g_path));
        const uint8_t *p = sep ? sep + 1 : data + size;
        const uint8_t *end = data + size;
        int budget = 256;
        while (p < end && budget-- > 0) {
            const uint8_t op = *p++;
            const uint8_t *nl = (const uint8_t *)memchr(p, '\n', (size_t)(end - p));
            const uint8_t *argend = nl ? nl : end;
            const QString arg = QString::fromUtf8((const char *)p, (qsizetype)(argend - p));
            p = nl ? nl + 1 : end;
            switch (op % 7) {
            case 0: h.add(arg); break;
            case 1: (void)h.next(arg); break;
            case 2: (void)h.prev(arg); break;
            case 3: h.resetIterator(); break;
            case 4: h.setLimit((uint)(arg.size() % 16)); break;
            case 5: (void)h.limit(); break;
            case 6: (void)h.next(); (void)h.prev(); break;
            }
        }
    }  // destructor writes the history back
    return 0;
}
