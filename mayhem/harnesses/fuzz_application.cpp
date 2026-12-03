// Fuzzes the applications plugin's desktop entry semantics (plugins/applications/src/xdg/
// application.cpp on top of libalbert's DesktopEntryParser): Type/NoDisplay/OnlyShowIn/NotShowIn
// filtering, localized names, Exec tokenizing, keywords, Icon, Terminal, Desktop Actions.
// Input: byte 0 selects ParseOptions; the rest is the .desktop file. Application rejects entries
// by throwing (its documented contract), so exceptions are caught. Nothing is launched.
#include "fuzz_common.h"
#include <QCoreApplication>
#include <albert/icon.h>
#include "application.h"
#include "plugin.h"
#include <exception>
// The plugin's own objects (plugin.cpp: the `plugin` singleton pointer, left null — only the
// launch paths dereference it and the harness never launches) are linked in by build.sh.

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    setenv("XDG_CURRENT_DESKTOP", "GNOME:KDE", 1);
    static int qargc = 1;
    static char *qargv[] = {(char *)"fuzz_application", nullptr};
    new QCoreApplication(qargc, qargv);
    g_path = fuzz_scratch_path(".desktop");
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 1)
        return -1;
    const uint8_t f = data[0];
    Application::ParseOptions po{bool(f & 1), bool(f & 2), bool(f & 4), bool(f & 8), bool(f & 16)};
    fuzz_write_file(g_path, data + 1, size - 1);
    try {
        Application app(QStringLiteral("fuzz.desktop"), QString::fromStdString(g_path), po);
        (void)app.id(); (void)app.name(); (void)app.text(); (void)app.subtext();
        (void)app.names(); (void)app.exec(); (void)app.isTerminal(); (void)app.path();
        (void)app.inputActionText();
        for (const auto &a : app.actions()) { (void)a.id; (void)a.text; }
    } catch (const std::exception &) {
    }
    return 0;
}
