// Fuzzes albert's XDG desktop entry parser (src/platform/xdg/desktopentryparser.cpp) through its
// exported API: the ctor reads a .desktop file; getters decode escapes, locale keys, booleans and
// icon strings; splitExec tokenizes the Exec field. Exceptions are the parser's documented error
// contract (missing file/section/key, bad boolean), so they are caught.
#include "fuzz_common.h"
#include <QCoreApplication>
#include <albert/desktopentryparser.h>
#include <QStringList>
#include <exception>
using albert::detail::DesktopEntryParser;

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    static int qargc = 1;
    static char *qargv[] = {(char *)"fuzz_desktopentry", nullptr};
    new QCoreApplication(qargc, qargv);
    g_path = fuzz_scratch_path(".desktop");
    (void)argc; (void)argv;
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    fuzz_write_file(g_path, data, size);
    try {
        DesktopEntryParser p(QString::fromStdString(g_path));
        // Query each key with the getter the applications plugin uses for it, for the main
        // section and every action section the entry declares (as plugins/applications does).
        QStringList sections{QStringLiteral("Desktop Entry")};
        try {
            for (const auto &a : p.getString(sections[0], QStringLiteral("Actions")).split(u';', Qt::SkipEmptyParts))
                sections << QStringLiteral("Desktop Action %1").arg(a);
        } catch (const std::exception &) {}
        static const char *loc_keys[] = {"Name", "GenericName", "Comment", "Keywords"};
        static const char *bool_keys[] = {"NoDisplay", "Hidden", "Terminal"};
        static const char *str_keys[] = {"Type", "TryExec", "Path", "OnlyShowIn", "NotShowIn"};
        for (const QString &sec : sections.mid(0, 8)) {
            for (const char *k : loc_keys)
                try { (void)p.getLocaleString(sec, QString::fromUtf8(k)); } catch (const std::exception &) {}
            for (const char *k : bool_keys)
                try { (void)p.getBoolean(sec, QString::fromUtf8(k)); } catch (const std::exception &) {}
            for (const char *k : str_keys)
                try { (void)p.getString(sec, QString::fromUtf8(k)); } catch (const std::exception &) {}
            try { (void)p.getIconString(sec, QStringLiteral("Icon")); } catch (const std::exception &) {}
            try {
                auto exec = p.getString(sec, QStringLiteral("Exec"));
                (void)DesktopEntryParser::splitExec(exec);
            } catch (const std::exception &) {}
        }
    } catch (const std::exception &) {
    }
    // The Exec tokenizer on the raw bytes too.
    (void)DesktopEntryParser::splitExec(QString::fromUtf8((const char *)data, (qsizetype)size));
    return 0;
}
