// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono IP Scanner, a program that finds the devices on a network.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.
#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QTranslator>
#include <QXmlStreamReader>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_translations.cpp 1.3.110

// --- Version history ----------------------------------------------------
// v1.3.110: Initial release: every language has every text, with its placeholders and file filters (changelist BV)

namespace {

// One text of the template, as lupdate gathered it from the code.
struct Text
{
    QString context;
    QString source;
    QString disambiguation;
    bool counted = false;
};

QList<Text> templateTexts()
{
    QFile file(QStringLiteral(TRANSLATIONS_DIR "/chrono-ip-scanner.ts"));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QList<Text> texts;
    QString context;
    QXmlStreamReader xml(&file);
    while (!xml.atEnd()) {
        if (!xml.readNextStartElement()) {
            continue;
        }
        if (xml.name() == QLatin1String("name")) {
            context = xml.readElementText();
        } else if (xml.name() == QLatin1String("message")) {
            Text text{.context = context,
                      .source = {},
                      .disambiguation = {},
                      .counted = xml.attributes().value(QLatin1String("numerus")) == QLatin1String("yes")};
            while (xml.readNextStartElement()) {
                if (xml.name() == QLatin1String("source")) {
                    text.source = xml.readElementText();
                } else if (xml.name() == QLatin1String("comment")) {
                    text.disambiguation = xml.readElementText();
                } else {
                    xml.skipCurrentElement();
                }
            }
            texts.append(text);
        }
    }
    return texts;
}

// The placeholders (%1, %L2, %n) of a text, sorted, each as often as it stands there.
QStringList placeholders(const QString& text)
{
    static const QRegularExpression placeholder(QStringLiteral("%L?(\\d+|n)"));
    QStringList found;
    for (const QRegularExpressionMatch& match : placeholder.globalMatch(text)) {
        found.append(match.captured(0).remove(QLatin1Char('L')));
    }
    found.sort();
    return found;
}

// The file filters' "(*.xml)", which the program reads back.
QStringList fileFilters(const QString& text)
{
    static const QRegularExpression filter(QStringLiteral("\\(\\*\\.[a-z]+\\)"));
    QStringList found;
    for (const QRegularExpressionMatch& match : filter.globalMatch(text)) {
        found.append(match.captured(0));
    }
    return found;
}

} // namespace

class TestTranslations : public QObject
{
    Q_OBJECT

private slots:
    void every_language_has_every_text_with_its_placeholders_data();
    void every_language_has_every_text_with_its_placeholders();
};

void TestTranslations::every_language_has_every_text_with_its_placeholders_data()
{
    QTest::addColumn<QString>("code");
    for (const char* code : {"en_GB", "es", "pt_PT", "fr", "de", "nl", "it", "nb", "sv", "fi", "da", "ja"}) {
        QTest::newRow(code) << QString::fromLatin1(code);
    }
}

void TestTranslations::every_language_has_every_text_with_its_placeholders()
{
    QFETCH(QString, code);
    const QList<Text> texts = templateTexts();
    QVERIFY2(texts.size() > 400, "the template translations/chrono-ip-scanner.ts was not read");
    QTranslator translator;
    QVERIFY2(translator.load(QStringLiteral(":/i18n/chrono-ip-scanner_") + code), "the language is not in the program");
    QTranslator qtTexts;
    if (!code.startsWith(QLatin1String("en"))) {
        QVERIFY2(qtTexts.load(QStringLiteral(":/i18n/qtbase_") + code), "Qt's own texts are not in the program");
    }
    QStringList faults;
    for (const Text& text : texts) {
        const QByteArray context = text.context.toUtf8();
        const QByteArray source = text.source.toUtf8();
        const QByteArray disambiguation = text.disambiguation.toUtf8();
        // A count is asked for one and for several, so every plural form is there.
        for (const int count : text.counted ? QList<int>{1, 5} : QList<int>{-1}) {
            const QString translated = translator.translate(context.constData(), source.constData(),
                                                            disambiguation.isEmpty() ? nullptr : disambiguation.constData(),
                                                            count);
            if (translated.isEmpty()) {
                faults.append(QStringLiteral("missing: %1 | %2").arg(text.context, text.source));
            } else if (placeholders(translated) != placeholders(text.source)) {
                faults.append(QStringLiteral("placeholders: %1 | %2 -> %3").arg(text.context, text.source, translated));
            } else if (fileFilters(translated) != fileFilters(text.source)) {
                faults.append(QStringLiteral("file filter: %1 | %2 -> %3").arg(text.context, text.source, translated));
            }
        }
    }
    QVERIFY2(faults.isEmpty(), qPrintable(faults.join(QLatin1Char('\n'))));
}

QTEST_GUILESS_MAIN(TestTranslations)
#include "test_translations.moc"
