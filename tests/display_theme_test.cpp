// SPDX-FileCopyrightText: 2026 Mattia Egloff <mattia.egloff@pm.me>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "display_test_harness.h"
#include "../src/coreui/thememanager.h"
#include <QColor>
#include <QFontDatabase>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPointer>
#include <QPushButton>
#include <QStyle>
#include <QToolButton>
#include <QTemporaryDir>

using namespace display_test;
namespace {
QPointer<QLineEdit> keptInput;
QColor bootstrapBackground;
QString bootstrapBody;

QJsonObject colors(bool optional = true) {
    QJsonObject result{{"background", "#102030"}, {"surface", "#203040"},
        {"text", "#e0e1e2"}, {"text_muted", "#a0a1a2"}, {"accent", "#708090"},
        {"border", "#506070"}, {"success", "#112233"}, {"warning", "#cc8800"},
        {"error", "#cc2233"}};
    if (optional) {
        result.insert("surface_input", "#223344");
        result.insert("surface_muted", "#334455");
        result.insert("surface_elevated", "#445566");
        result.insert("text_on_accent", "#f1f2f3");
        result.insert("focus_ring", "#a1b2c3");
    }
    return result;
}

QJsonObject fonts(bool swapped = false) {
    return {{"body", swapped ? "DejaVu Serif" : "DejaVu Sans"},
        {"display", swapped ? "DejaVu Sans" : "DejaVu Serif"},
        {"mono", "DejaVu Sans Mono"}};
}

QJsonObject themed(const QJsonObject &palette, const QJsonValue &families = QJsonValue::Null,
                  int revision = 1) {
    QJsonArray nodes{QJsonObject{{"Input", QJsonObject{{"binding_id", "theme-input"},
        {"label", "Prepared input"}, {"value", "Keep selected text"},
        {"input_kind", "text"}, {"enabled", true}}}},
        QJsonObject{{"Text", QJsonObject{{"content", "Heading"}, {"style", "heading"}}}},
        QJsonObject{{"Text", QJsonObject{{"content", "Code"}, {"style", "monospace"}}}}};
    auto command = surface("first", revision, "Prepared title", nodes);
    auto payload = command.value("ReplaceSurface").toObject();
    auto value = payload.value("surface").toObject();
    QJsonObject tokens{{"minimum_target_size", 48}, {"corner_radius", 12},
        {"spacing_small", 4}, {"spacing_medium", 8}, {"spacing_large", 16}, {"colors", palette}};
    tokens.insert("fonts", families);
    value.insert("tokens", tokens);
    payload.insert("surface", value);
    command.insert("ReplaceSurface", payload);
    return command;
}

QLineEdit *input() {
    auto *field = window()->findChild<QLineEdit *>("theme-input");
    assert(field);
    return field;
}

QLabel *label(const QString &text) {
    for (auto *item : window()->findChildren<QLabel *>())
        if (item->text() == text) return item;
    assert(false);
    return nullptr;
}

void verifyColors(bool optional) {
    assert(QApplication::palette().color(QPalette::Window) == QColor("#102030"));
    assert(input()->palette().color(QPalette::Text) == QColor("#e0e1e2"));
    const QColor base(optional ? "#223344" : "#203040");
    assert(input()->palette().color(QPalette::Base) == base);
    const auto pixels = input()->grab().toImage();
    assert(!pixels.isNull());
    assert(pixels.pixelColor(pixels.width() - 8, pixels.height() / 2) == base);
    assert(QApplication::palette().color(QPalette::AlternateBase)
        == QColor(optional ? "#334455" : "#203040"));
    assert(QApplication::palette().color(QPalette::ToolTipBase)
        == QColor(optional ? "#445566" : "#203040"));
    assert(QApplication::palette().color(QPalette::HighlightedText)
        == QColor(optional ? "#f1f2f3" : "#102030"));
}

// Feature: generic_presentation_protocol.feature — render the supplied theme roles.
QList<Step> appearance() {
    return {{{themed(colors(), fonts()), profile("first")}, [] {
        verifyColors(true);
        assert(input()->font().family() == "DejaVu Sans");
        assert(label("Heading")->font().family() == "DejaVu Serif");
        assert(label("Code")->font().family() == "DejaVu Sans Mono");
        assert(events.isEmpty());
    }}};
}

void verifyPrimaryPaint(QPushButton *button, bool enabled, QColor fill, QColor ink) {
    button->setEnabled(enabled);
    const auto image = button->grab().toImage();
    const QColor painted = image.pixelColor(image.width() / 8, image.height() / 2);
    if (painted != fill)
        qWarning() << "Primary enabled =" << enabled << "painted" << painted.name()
                   << "expected" << fill.name();
    assert(painted == fill);
    assert(button->palette().color(QPalette::ButtonText) == ink);
}

// @scenario: accessibility.feature :: Sufficient color contrast
QList<Step> primaryButton(bool optional) {
    auto palette = colors(optional);
    palette["accent"] = optional ? "#89b4fa" : "#0000cc";
    palette["background"] = optional ? "#1e1e2e" : "#ffffff";
    palette["surface"] = optional ? "#181825" : "#f0f0f0";
    palette["text_muted"] = optional ? "#a6adc8" : "#1a1a1a";
    if (optional) {
        palette["surface_muted"] = "#313244";
        palette["text_on_accent"] = "#0a0a0a";
    }
    auto unlock = action("unlock", "Unlock");
    if (!optional) unlock.insert("tone", "standard");
    const auto bar = scoped("SetContextBar", 1, "bar", QJsonObject{{"primary", unlock}});
    return {{{themed(palette), bar, profile("first")}, [optional] {
        auto *button = window()->findChild<QPushButton *>("context-primary");
        assert(button);
        verifyPrimaryPaint(button, true, optional ? "#89b4fa" : "#0000cc",
                           optional ? "#0a0a0a" : "#ffffff");
        verifyPrimaryPaint(button, false, optional ? "#313244" : "#f0f0f0",
                           optional ? "#a6adc8" : "#1a1a1a");
        if (optional) {
            ThemeManager::applyDefaultTheme();
            verifyPrimaryPaint(button, true, "#89b4fa", "#1e1e2e");
            verifyPrimaryPaint(button, false, "#1e1e2e", "#cdd6f4");
            ThemeManager::applyDefaultLightTheme();
            verifyPrimaryPaint(button, true, "#1e66f5", "#eff1f5");
            verifyPrimaryPaint(button, false, "#eff1f5", "#4c4f69");
            auto latte = ThemeManager::defaultLightColors();
            latte["surface-muted"] = "#ccd0da";
            ThemeManager::applyTheme(QJsonObject{{"colors", latte}});
            verifyPrimaryPaint(button, false, "#eff1f5", "#4c4f69");
        }
    }}};
}

QList<Step> focusedUpdate() {
    auto changed = colors(); changed.insert("background", "#314159");
    return {{{themed(colors(), fonts()), profile("first")}, [] {
        verifyColors(true);
        keptInput = input();
        input()->setFocus();
        input()->setSelection(5, 8);
        assert(input()->selectedText() == "selected");
        events = {};
    }}, {{themed(changed, fonts(true))}, [] {
        assert(keptInput && input() == keptInput);
        assert(input()->hasFocus());
        assert(input()->selectionStart() == 5);
        assert(input()->selectedText() == "selected");
        assert(input()->cursorPosition() == 13);
        const auto pixels = input()->grab().toImage();
        assert(!pixels.isNull());
        assert(pixels.pixelColor(1, pixels.height() / 2) == QColor("#a1b2c3"));
        assert(input()->font().family() == "DejaVu Serif");
        assert(label("Heading")->font().family() == "DejaVu Sans");
        assert(QApplication::palette().color(QPalette::Window) == QColor("#314159"));
        assert(events.isEmpty());
    }}};
}

QList<Step> fallback() {
    auto absent = colors(false);
    for (const char *role : {"surface_input", "surface_muted", "surface_elevated", "text_on_accent", "focus_ring"})
        absent.insert(role, QJsonValue::Null);
    return {{{themed(absent), profile("first")}, [] {
        verifyColors(false);
        assert(events.isEmpty());
    }}};
}

QList<Step> reload() {
    return {{{themed(colors(), fonts()), profile("first")}, [] {
        verifyColors(true);
        keptInput = input();
        input()->setFocus();
        input()->setSelection(5, 8);
        QPalette altered = QApplication::palette();
        altered.setColor(QPalette::Window, QColor("#abcdef"));
        QApplication::setPalette(altered);
        assert(QApplication::palette().color(QPalette::Window) == QColor("#abcdef"));
        events = {};
    }}, {{"ReloadTheme"}, [] {
        assert(keptInput && input() == keptInput);
        verifyColors(true);
        assert(input()->hasFocus());
        assert(input()->selectedText() == "selected");
        assert(events.isEmpty());
    }}};
}

QList<Step> invalid() {
    auto bad = colors(); bad.insert("accent", "#ffffff; } QLineEdit { color: red; }");
    auto optional = colors(); optional.insert("surface_input", "red");
    return {{{themed(colors(), fonts(), 9), profile("first")}, [] { verifyColors(true); }},
        {{themed(bad, fonts(), 9), themed(optional, fonts(), 9),
          themed(colors(false), fonts(), 8)}, [] {
            verifyColors(true);
            assert(events.isEmpty());
        }}};
}

QList<Step> unsafeFont() {
    auto supplied = fonts();
    supplied.insert("body", "Injected\"; } QLineEdit#theme-input { color: #ff0000; } QWidget { font-family: \"");
    return {{{themed(colors(), supplied), profile("first")}, [] {
        verifyColors(true);
        assert(input()->palette().color(QPalette::Text) != QColor("#ff0000"));
        assert(events.isEmpty());
    }}};
}

QList<Step> tones() {
    auto command = themed(colors(), fonts());
    auto payload = command.value("ReplaceSurface").toObject();
    auto value = payload.value("surface").toObject();
    auto nodes = value.value("nodes").toArray();
    for (const char *tone : {"accent", "success", "warning", "error"})
        nodes.append(QJsonObject{{"Status", QJsonObject{{"title", tone}, {"tone", tone}}}});
    value.insert("nodes", nodes); payload.insert("surface", value); command.insert("ReplaceSurface", payload);
    return {{{command, profile("first")}, [] {
        verifyColors(true);
        for (const char *tone : {"accent", "success", "warning", "error"})
            assert(label(tone)->palette().color(QPalette::WindowText) == QColor(colors().value(tone).toString()));
    }}};
}

QList<Step> resetTheme() {
    return {{{}, [] {
        bootstrapBackground = QApplication::palette().color(QPalette::Window);
        bootstrapBody = QApplication::font().family();
    }}, {{themed(colors(), fonts(true)), profile("first")}, [] {
        verifyColors(true); keptInput = input();
        assert(input()->font().family() == "DejaVu Serif");
    }}, {{"ResetApplication"}, [] {
        assert(keptInput == nullptr);
        assert(QApplication::palette().color(QPalette::Window) == bootstrapBackground);
        assert(events.isEmpty());
    }}, {{themed(colors()), profile("first")}, [] {
        verifyColors(true);
        assert(input()->font().family() == bootstrapBody);
    }}};
}

QList<Step> unicodeFont() {
    auto supplied = fonts();
    const auto name = QString::fromUtf8("Metadata 🧪 Family");
    supplied.insert("body", name);
    return {{{themed(colors(), supplied), profile("first")}, [name] {
        verifyColors(true);
        assert(input()->font().family() == name);
    }}};
}

QList<Step> activeTheme() {
    auto inactive = themed(colors(), fonts());
    auto payload = inactive.value("ReplaceSurface").toObject();
    auto value = payload.value("surface").toObject();
    value.insert("surface_id", "second");
    payload.insert("surface", value); inactive.insert("ReplaceSurface", payload);
    auto active = colors(); active.insert("background", "#314159");
    return {{{themed(active, fonts()), inactive, profile("first", true)}, [] {
        assert(QApplication::palette().color(QPalette::Window) == QColor("#314159"));
    }}};
}

QList<Step> bundledNavigation() {
    QJsonArray items;
    int index = 0;
    for (const char *token : {"person.2", "person.crop.rectangle", "qrcode", "laptopcomputer", "gearshape"}) {
        const QString label = QString::number(index++);
        items.append(QJsonObject{{"interaction_id", "nav." + label}, {"label", label},
            {"icon_token", QString::fromLatin1(token)}, {"selected", false}});
    }
    return {{{themed(colors()), profile("first")}, [] {
        static QTemporaryDir noIcons;
        QIcon::setThemeSearchPaths({noIcons.path()});
        QIcon::setFallbackSearchPaths({});
        QIcon::setThemeName("vauchi-no-icons");
        QIcon::setFallbackThemeName("vauchi-no-icons");
    }}, {{scoped("SetNavigation", 1, "navigation", QJsonObject{{"items", items}})}, [] {
        const auto rows = window()->findChildren<QToolButton *>("navigation-sidebar-row");
        assert(rows.size() == 5);
        const auto fallback = QApplication::style()->standardIcon(QStyle::SP_FileIcon).pixmap(24, 24).toImage();
        QList<QImage> seen;
        for (const auto *row : rows) {
            const auto image = row->icon().pixmap(24, 24).toImage();
            assert(!image.isNull() && image != fallback);
            assert(!seen.contains(image));
            seen.append(image);
        }
        assert(QFontDatabase::families().contains("Hanken Grotesk"));
    }}};
}

void setup() { schedule(); }
}
Q_COREAPP_STARTUP_FUNCTION(setup)

int main(int argc, char **argv) {
    qunsetenv("QT_DISPLAY_SNAPSHOT");
    const QString name = argc > 1 ? QString::fromUtf8(argv[1]) : "appearance";
    if (name == "appearance") steps = appearance();
    else if (name == "primary") steps = primaryButton(true);
    else if (name == "primary_fallback") steps = primaryButton(false);
    else if (name == "resources") steps = bundledNavigation();
    else if (name == "focus") steps = focusedUpdate();
    else if (name == "fallback") steps = fallback();
    else if (name == "reload") steps = reload();
    else if (name == "invalid") steps = invalid();
    else if (name == "unsafe_font") steps = unsafeFont();
    else if (name == "tones") steps = tones();
    else if (name == "reset") steps = resetTheme();
    else if (name == "unicode_font") steps = unicodeFont();
    else if (name == "active") steps = activeTheme();
    else return 2;
    for (qsizetype index = 0; index < steps.size(); ++index) {
        if (name == "reset" && (index == 0 || index == 2)) continue;
        steps[index].ready = [] {
            const auto *field = window()->findChild<QLineEdit *>("theme-input");
            return field && field->width() > 0 && field->height() > 0;
        };
    }
    const int result = qt_display_start(argc, argv, receive, &events);
    assert(result == 0);
    return result;
}
