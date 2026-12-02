#include "ui/Appearance.h"

#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QStyle>
#include <QStyleHints>
#include <QWidget>

#include "app/AppSettings.h"

#if defined(Q_OS_MACOS)
void su_tintTitleBar(quintptr nsView, unsigned int rgb);   // Appearance_mac.mm
#endif

namespace {

const char* const kDark = "dark";
const char* const kLight = "light";
const char* const kSystem = "system";

QString g_mode = QLatin1StringView(kDark);
bool g_dark = true;
bool g_applying = false;

Qt::ColorScheme requestedScheme(const QString& mode)
{
    if (mode == QLatin1StringView(kLight)) {
        return Qt::ColorScheme::Light;
    }
    if (mode == QLatin1StringView(kSystem)) {
        return Qt::ColorScheme::Unknown;   // no override: the operating system's own
    }
    return Qt::ColorScheme::Dark;
}

/// Sets style and palette for the scheme in effect; true when the colours changed.
bool refresh()
{
    bool dark = true;
    if (g_mode == QLatin1StringView(kLight)) {
        dark = false;
    } else if (g_mode == QLatin1StringView(kSystem)) {
        // A platform that cannot tell (Unknown) gets the default look, dark.
        dark = QGuiApplication::styleHints()->colorScheme() != Qt::ColorScheme::Light;
    }
    const QPalette wanted = Appearance::palette(dark);
    const bool changed = dark != g_dark || QApplication::palette() != wanted;
    g_dark = dark;
    if (!QApplication::style() || QApplication::style()->name().compare(QLatin1String("fusion"), Qt::CaseInsensitive) != 0) {
        QApplication::setStyle(QStringLiteral("Fusion"));
    }
    if (QApplication::palette() != wanted) {
        QApplication::setPalette(wanted);
    }
    return changed;
}

} // namespace

namespace Appearance {

QStringList names()
{
    return {QLatin1StringView(kDark), QLatin1StringView(kLight), QLatin1StringView(kSystem)};
}

QString displayName(const QString& name)
{
    if (name == QLatin1StringView(kLight)) {
        return QCoreApplication::translate("Appearance", "Light");
    }
    if (name == QLatin1StringView(kSystem)) {
        return QCoreApplication::translate("Appearance", "Follow system");
    }
    return QCoreApplication::translate("Appearance", "Dark");
}

Notifier* notifier()
{
    static Notifier instance;
    return &instance;
}

void apply(const QString& name)
{
    g_mode = names().contains(name) ? name : QLatin1StringView(kDark);
    g_applying = true;
    // Also switches the title bar (Windows, macOS) and what the platform draws itself.
    QGuiApplication::styleHints()->setColorScheme(requestedScheme(g_mode));
    g_applying = false;
    if (refresh()) {
        emit notifier()->changed();
    }
}

void install()
{
    QObject::connect(&AppSettings::instance(), &AppSettings::changed, notifier(), [](const QString&) {
        if (AppSettings::instance().appearance() != g_mode) {
            apply(AppSettings::instance().appearance());
        }
    });
    // The operating system switched between light and dark (matters in "system"), or reported
    // its scheme after the override was taken away.
    QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, notifier(), [](Qt::ColorScheme) {
        if (!g_applying && refresh()) {
            emit notifier()->changed();
        }
    });
    apply(AppSettings::instance().appearance());
}

bool isDark()
{
    return g_dark;
}

QPalette palette(bool dark)
{
    auto rgb = [](QRgb value) { return QColor::fromRgb(value); };
    const QColor window = rgb(dark ? 0x121212 : 0xF3F3F3);
    const QColor base = rgb(dark ? 0x0C0C0C : 0xFFFFFF);
    const QColor alternate = rgb(dark ? 0x101010 : 0xF7F7F7);
    const QColor button = rgb(dark ? 0x1A1A1A : 0xE6E6E6);
    const QColor text = rgb(dark ? 0xE6E6E6 : 0x1B1B1B);
    const QColor disabledText = rgb(dark ? 0x707070 : 0x9A9A9A);
    const QColor highlight = rgb(0x2F6FD0);
    const QColor link = rgb(dark ? 0x6CB0FF : 0x1A5FC4);

    QPalette p(button, window);   // derives the frame shades (light, mid, dark, shadow) from the two
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, alternate);
    p.setColor(QPalette::Button, button);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, QColor(0xFF, 0xFF, 0xFF));
    p.setColor(QPalette::ToolTipBase, rgb(dark ? 0x2A2A2A : 0xFFFFFF));
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::PlaceholderText, rgb(dark ? 0x7A7A7A : 0x8A8A8A));
    p.setColor(QPalette::Highlight, highlight);
    p.setColor(QPalette::HighlightedText, QColor(0xFF, 0xFF, 0xFF));
    p.setColor(QPalette::Link, link);
    p.setColor(QPalette::LinkVisited, rgb(dark ? 0xB39DFF : 0x6A3FC4));
    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        p.setColor(QPalette::Disabled, role, disabledText);
    }
    p.setColor(QPalette::Disabled, QPalette::Highlight, rgb(dark ? 0x3A3A3A : 0xC8C8C8));
    p.setColor(QPalette::Disabled, QPalette::HighlightedText, disabledText);
    return p;
}

QString terminalTheme(const QString& themeName)
{
    if (themeName == QLatin1String("auto")) {
        return g_dark ? QStringLiteral("dark") : QStringLiteral("light");
    }
    return themeName;
}

void tintTitleBar(QWidget* window)
{
#if defined(Q_OS_MACOS)
    if (window && window->isWindow() && window->testAttribute(Qt::WA_WState_Created)) {
        su_tintTitleBar(static_cast<quintptr>(window->winId()), palette(g_dark).color(QPalette::Window).rgb());
    }
#else
    Q_UNUSED(window);
#endif
}

} // namespace Appearance
