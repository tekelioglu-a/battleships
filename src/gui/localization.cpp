#include "localization.h"
#include "preferences.h"

#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QSettings>
#include <QXmlStreamReader>

#include <algorithm>

// Explicitly reference the resource object so static-library linking cannot
// discard the catalogs. Q_INIT_RESOURCE must be called outside a namespace.
static void initializeTranslationResources()
{
    Q_INIT_RESOURCE(battleships_translations);
}

namespace battleships::i18n {
namespace {

struct Message
{
    QString source;
    QString translation;
};

using Catalog = QHash<QString, Message>;

/** @brief Read a bundled, ID-based Qt TS 2.1 catalog, rejecting invalid entries. */
Catalog readCatalog(const QString &language)
{
    QFile file(QStringLiteral(":/i18n/battleships_%1.ts").arg(language));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QXmlStreamReader xml(&file);
    Catalog result;
    if (!xml.readNextStartElement() || xml.name() != u"TS"
        || xml.attributes().value(QStringLiteral("version")) != u"2.1"
        || xml.attributes().value(QStringLiteral("language")) != language
        || xml.attributes().value(QStringLiteral("sourcelanguage")) != u"en") {
        return {};
    }
    while (xml.readNextStartElement()) {
        if (xml.name() != u"context") {
            xml.skipCurrentElement();
            continue;
        }
        while (xml.readNextStartElement()) {
            if (xml.name() != u"message") {
                xml.skipCurrentElement();
                continue;
            }
            const auto id = xml.attributes().value(QStringLiteral("id")).toString();
            Message message;
            while (xml.readNextStartElement()) {
                if (xml.name() == u"source") {
                    message.source = xml.readElementText();
                } else if (xml.name() == u"translation"
                    && !xml.attributes().hasAttribute(QStringLiteral("type"))) {
                    message.translation = xml.readElementText();
                } else {
                    xml.skipCurrentElement();
                }
            }
            if (id.isEmpty() || message.source.isEmpty() || message.translation.isEmpty()
                || result.contains(id)) {
                return {};
            }
            result.insert(id, message);
        }
    }
    // Consume the remainder to detect XML errors after the root element.
    while (!xml.atEnd()) {
        xml.readNext();
    }
    return xml.hasError() ? Catalog{} : result;
}

/** @brief Collect placeholders including multiplicity, allowing Turkish word order. */
QStringList placeholders(const QString &value)
{
    static const QRegularExpression pattern(QStringLiteral("%[1-9][0-9]?"));
    QStringList result;
    auto it = pattern.globalMatch(value);
    while (it.hasNext()) {
        result.append(it.next().captured());
    }
    result.sort();
    return result;
}

struct Catalogs
{
    Catalog english;
    Catalog turkish;
    bool valid = false;

    Catalogs()
    {
        initializeTranslationResources();
        english = readCatalog(QStringLiteral("en"));
        turkish = readCatalog(QStringLiteral("tr"));
        valid = !english.isEmpty() && english.size() == turkish.size();
        for (auto it = english.cbegin(); valid && it != english.cend(); ++it) {
            const auto match = turkish.constFind(it.key());
            valid = match != turkish.cend()
                && it->source == it->translation
                && it->source == match->source
                && placeholders(it->source) == placeholders(match->translation);
        }
    }
};

/** @brief Load each resource only once, on the GUI thread. */
const Catalogs &catalogs()
{
    static const Catalogs values;
    return values;
}

Language selected = Language::English;

} // namespace

Language currentLanguage() noexcept
{
    return selected;
}

void setLanguage(Language language) noexcept
{
    selected = language;
}

QString text(const char *id)
{
    return text(selected, id);
}

QString text(Language language, const char *id)
{
    const auto &values = catalogs();
    const auto key = QString::fromLatin1(id);
    if (language == Language::Turkish && values.valid) {
        const auto match = values.turkish.constFind(key);
        if (match != values.turkish.cend()) {
            return match->translation;
        }
    }
    const auto match = values.english.constFind(key);
    return match == values.english.cend() ? key : match->translation;
}

QString difficultyName(Difficulty difficulty)
{
    switch (difficulty) {
    case Difficulty::Easy: return text("difficulty.easy");
    case Difficulty::Medium: return text("difficulty.medium");
    case Difficulty::Hard: return text("difficulty.hard");
    }
    return text("cell.unknown");
}

bool catalogsValid()
{
    return catalogs().valid;
}

QStringList messageIds()
{
    auto ids = catalogs().english.keys();
    ids.sort();
    return ids;
}

Language loadPreferredLanguage()
{
    auto settings = preferences::settings();
    settings.setFallbacksEnabled(false);
    return settings.value(QStringLiteral("interface/language")).toString() == QStringLiteral("tr")
        ? Language::Turkish : Language::English;
}

bool savePreferredLanguage()
{
    auto settings = preferences::settings();
    settings.setFallbacksEnabled(false);
    settings.setValue(QStringLiteral("interface/language"),
        selected == Language::Turkish ? QStringLiteral("tr") : QStringLiteral("en"));
    settings.sync();
    return settings.status() == QSettings::NoError;
}

} // namespace battleships::i18n
