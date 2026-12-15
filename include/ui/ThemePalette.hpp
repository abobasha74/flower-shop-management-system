#pragma once

#include <QColor>
#include <QString>

namespace FlowerShop::UI::Theme {

// Luxury Floral – Arabic Edition Color System
inline constexpr const char* PrimarySage      = "#879B82";
inline constexpr const char* DarkSage         = "#657A62";
inline constexpr const char* DeepSage         = "#4F654C";
inline constexpr const char* SoftSage         = "#E8EEE5";
inline constexpr const char* BlushPink        = "#E9B9C2";
inline constexpr const char* LightBlush       = "#F8EAED";
inline constexpr const char* CreamBackground  = "#FAF7F0";
inline constexpr const char* PureWhite        = "#FFFFFF";
inline constexpr const char* DarkText         = "#343B35";
inline constexpr const char* SecondaryText    = "#788078";
inline constexpr const char* Borders          = "#E9E5DC";
inline constexpr const char* Success          = "#6F9975";
inline constexpr const char* Warning          = "#D9A45B";
inline constexpr const char* Danger           = "#CF7777";

// Subtle semantic tints derived strictly from the Luxury Floral palette
inline constexpr const char* SoftSurface      = "#FBF9F4";
inline constexpr const char* DarkBlushText    = "#8A4D58";
inline constexpr const char* SoftSuccessBg    = "#EDF4EE";
inline constexpr const char* SoftWarningBg    = "#FCF4E8";
inline constexpr const char* SoftDangerBg     = "#FBEFEF";
inline constexpr const char* SuccessText      = "#4B7555";
inline constexpr const char* WarningText      = "#8F6422";
inline constexpr const char* DangerText       = "#9F4E4E";

inline QColor color(const char* hex) {
    return QColor(QString::fromLatin1(hex));
}

} // namespace FlowerShop::UI::Theme
