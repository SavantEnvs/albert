// Fuzzes albert::Matcher (src/util/matcher.cpp, querypreprocessing.cpp, levenshtein.cpp): query
// normalization/tokenization and fuzzy prefix edit-distance matching. Input: byte 0 selects the
// MatchConfig flags; the rest is UTF-8 split on '\n' into query + candidate strings.
#include <QCoreApplication>
#include <QString>
#include <QStringList>
#include <albert/matcher.h>
#include <cstdint>

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    static int qargc = 1;
    static char *qargv[] = {(char *)"fuzz_matcher", nullptr};
    new QCoreApplication(qargc, qargv);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 1)
        return -1;
    const uint8_t flags = data[0];
    albert::MatchConfig cfg;
    cfg.fuzzy = flags & 1;
    cfg.ignore_case = flags & 2;
    cfg.ignore_word_order = flags & 4;
    cfg.ignore_diacritics = flags & 8;
    cfg.ignore_underscore = flags & 16;

    const QStringList parts =
        QString::fromUtf8((const char *)data + 1, (qsizetype)(size - 1)).split(u'\n');
    albert::Matcher m(parts.first(), cfg);
    for (qsizetype i = 1; i < parts.size(); ++i) {
        auto r = m.match(parts[i]);
        (void)r.isMatch(); (void)r.isExactMatch(); (void)r.score();
    }
    // Self-match is always attempted, so a single-line input still matches something.
    (void)m.match(parts.first());
    return 0;
}
