#pragma once

#include <QObject>
#include <QPalette>
#include <QString>
#include <QStringList>

class QWidget;

/**
 * The colours of the whole application: "dark" (default), "light" or "system" (follows the
 * operating system's light / dark setting, and a switch of it while the program runs).
 *
 * One look on every platform: the Fusion style with the palettes below, so Dark is the same near
 * black on Windows, macOS and Linux (the platforms' own dark styles are grey, and the classic
 * Windows style has no dark at all). The title bar follows where the platform allows it (Windows
 * and macOS, through QStyleHints::setColorScheme(); on macOS it also takes the window colour).
 *
 * The terminal's colour theme "auto" (TerminalTheme, the default) resolves through
 * terminalTheme(): "dark" in the dark appearance, "light" in the light one. A theme chosen by
 * name (Solarized Dark, Matrix, ...) is kept in both.
 */
namespace Appearance {

/// Emits changed() after every apply() that changed the colours in effect.
class Notifier : public QObject
{
    Q_OBJECT
signals:
    void changed();
};

QStringList names();                          ///< "dark", "light", "system" (the order of the Preferences list)
QString displayName(const QString& name);     ///< "Dark", "Light", "Follow system"

/// Applies `name` (an unknown name counts as "dark"): Fusion style, palette, title bar scheme.
void apply(const QString& name);
/// apply(AppSettings::appearance()) now, and again whenever that setting or - in "system" - the
/// operating system's scheme changes. Called once by main().
void install();

bool isDark();                                ///< the colours in effect are the dark ones
QPalette palette(bool dark);                  ///< the application palette of the dark / light look
QString terminalTheme(const QString& themeName);   ///< "auto" -> "dark" | "light"; other names unchanged
Notifier* notifier();

/// macOS: gives the title bar of `window` (a shown top-level widget) the window colour of the
/// palette in effect instead of the system's grey. Nothing on the other platforms.
void tintTitleBar(QWidget* window);

} // namespace Appearance
