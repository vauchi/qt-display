// SPDX-FileCopyrightText: 2026 Mattia Egloff <mattia.egloff@pm.me>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QColor>
#include <QFont>
#include <QJsonObject>
#include <QPalette>
#include <QString>

/// Semantic style role. Components request CSS by role; ThemeManager
/// returns a snippet derived from the currently applied theme palette so
/// no component embeds hardcoded hex colors.
enum class ThemeRole {
    PrimaryButton,      ///< Affirmative action button (save, confirm)
    DestructiveButton,  ///< Irrevocable destructive action button
    StatusSuccess,      ///< Status indicator dot — success
    StatusError,        ///< Status indicator dot — failure
    StatusWarning,      ///< Status indicator dot — warning
    StatusInProgress,   ///< Status indicator dot — in progress
    StatusNeutral,      ///< Status indicator dot — pending/unknown
    DestructiveText,    ///< Red text (warning copy, destructive link)
    SecondaryText,      ///< Muted/caption/subtitle text
    BannerInfo,         ///< Informational banner background container
    ErrorBorder,        ///< Validation-error border overlay (appended to existing style)
};

/// Maps core theme colors to QPalette for runtime-switchable theming.
///
/// Reads theme JSON (matching core's ThemeColors schema) and applies
/// colors via QPalette + QApplication::setPalette(). Bundles the same
/// Catppuccin Mocha default as vauchi-core for first-launch.
class ThemeManager {
public:
    /// Registers the bundled brand fonts (Hanken Grotesk, Bricolage
    /// Grotesque, JetBrains Mono — regular and italic where shipped) from
    /// `:/fonts/...` via QFontDatabase::addApplicationFont(). Must run
    /// before the first widget is constructed, so glyphs are available the
    /// moment `uiFont()` or the generated stylesheet reference them.
    /// Idempotent and safe to call more than once (each call after the
    /// first returns the cached result of the one real registration).
    /// Returns true only if every family `uiFont()`/`stylesheetFromColors()`
    /// depend on (Hanken Grotesk, Bricolage Grotesque, JetBrains Mono)
    /// registered successfully.
    static bool registerBrandFonts();

    /// Brand body family with DejaVu Sans fallback. Keeps the current Qt
    /// application font size when larger than the readable 14-point minimum.
    /// Applied at startup via QApplication::setFont().
    static QFont uiFont();

    /// A `font-family: "…"; ` CSS declaration for the pinned UI font.
    /// Components that set `font-size` via `setStyleSheet` must prepend
    /// this — a stylesheet that sets any font property otherwise resets
    /// the family to Qt's style default, which neither
    /// QApplication::setFont nor the global `QWidget` rule can override
    /// on a widget that owns its stylesheet. Traces to uiFont() so the
    /// family has a single source.
    static QString fontFamilyCss();

    /// Apply the default bundled theme (Catppuccin Mocha).
    static void applyDefaultTheme();

    /// Apply the bundled light theme (Catppuccin Latte). Used by the
    /// dark-mode snapshot parity test pair — invoked via the
    /// `VAUCHI_THEME=light` env var read at startup.
    static void applyDefaultLightTheme();

    /// Apply a theme from a JSON object (same schema as themes.json entries).
    static void applyTheme(const QJsonObject &theme, bool preserveStyle = false);
    static bool applyPreparedTokens(const QJsonObject &tokens);

    /// Load themes from a JSON file path and apply the first one.
    /// Returns true if a theme was successfully loaded and applied.
    static bool loadFromFile(const QString &path);

    /// Generate a QPalette from a theme colors JSON object.
    static QPalette paletteFromColors(const QJsonObject &colors);

    /// Generate a stylesheet string from theme colors for fine-grained
    /// styling. Also pins the heading family (Bricolage Grotesque, weight
    /// 700 per Tokens::FontWeight::BOLD) and monospace family (JetBrains
    /// Mono) for widgets carrying `textStyle="heading"`/`"monospace"` —
    /// see PresentationSurface::renderNode()'s Text case for the property.
    static QString stylesheetFromColors(const QJsonObject &colors,
                                        const QJsonObject &fonts = {},
                                        const QString &preparedMutedSurface = {});

    /// Returns the default theme colors as a JSON object (Catppuccin Mocha).
    static QJsonObject defaultColors();

    /// Returns the bundled light theme colors as a JSON object
    /// (Catppuccin Latte).
    static QJsonObject defaultLightColors();

    /// Returns the colors from the most-recently applied theme, falling back
    /// to defaultColors() until applyTheme()/applyDefaultTheme() is called.
    static QJsonObject currentColors();

    /// Returns a Qt stylesheet snippet for the given semantic role, with
    /// colors resolved from currentColors(). Components use this instead of
    /// embedding hex literals so theme switches propagate everywhere.
    static QString styleForRole(ThemeRole role);

private:
    static void applyColors(const QJsonObject &colors, const QString &stylesheet,
                            bool preserveStyle);
};
