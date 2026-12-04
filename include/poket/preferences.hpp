#pragma once

#include <poket/reader.hpp>

namespace poket {

enum class Theme { Light, Dark, Sepia };
enum class Typeface { System, Serif };
enum class Level { Low, Medium, High };

struct Preferences {
    Theme theme = Theme::Sepia;
    Typeface typeface = Typeface::System;
    Level size = Level::Medium;
    Level margins = Level::Medium;
    Level spacing = Level::Medium;
};

reader::Layout readingLayout(const Preferences& preferences);

} // namespace poket
