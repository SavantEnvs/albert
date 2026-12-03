// Fuzzes albert::Icon::iconFromUrl (src/icon/*.cpp): the icon URL dispatcher and every icon
// type's fromUrl parser (comp: recursive percent-decoded src1/src2, icon:, rect:, grapheme:,
// gen:/xdg: theme, qsp: standard, qfip: file type, image paths), plus serialization (toUrl,
// cacheKey), clone and painting into a small pixmap. Uses the offscreen Qt platform.
#include <QApplication>
#include <QPixmap>
#include <QString>
#include <albert/icon.h>
#include <cstdint>
#include <cstdlib>

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    setenv("QT_QPA_PLATFORM", "offscreen", 1);
    static int qargc = 1;
    static char *qargv[] = {(char *)"fuzz_iconurl", nullptr};
    new QApplication(qargc, qargv);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    const QString s = QString::fromUtf8((const char *)data, (qsizetype)size);
    auto icon = albert::Icon::iconFromUrl(s);
    if (icon) {
        (void)icon->isNull();
        (void)icon->toUrl();
        (void)icon->cacheKey();
        auto c = icon->clone();
        (void)icon->actualSize(QSize(32, 32), 1.0);
        (void)icon->pixmap(QSize(32, 32), 1.0);
        if (c) (void)c->toUrl();
    }
    auto multi = albert::Icon::iconFromUrls(s.split(u'\n'));
    if (multi) (void)multi->toUrl();
    return 0;
}
