#pragma once

#include <QIcon>

/**
 * One-colour icons drawn from glyphs of the terminal's embedded icon font
 * (TerminalWidget::iconFontFamily(), Nerd Fonts "Symbols Only").
 *
 * The icon has no pixels of its own: it is painted from the glyph's outline whenever it is asked
 * for, centred in the requested rectangle, in the application palette's text colour of that
 * moment (the disabled text colour in QIcon::Disabled). So it is sharp at every size and screen
 * scale and follows a switch between the light and the dark appearance.
 *
 * Used for the main toolbar on every platform (the styles' standard icons are not a set, and the
 * two SVG icons are dark, lost on a dark toolbar).
 */
namespace GlyphIcon {

/// The icon of `codePoint`; a null icon when the font is not loaded or has no such glyph.
QIcon make(char32_t codePoint);

} // namespace GlyphIcon
