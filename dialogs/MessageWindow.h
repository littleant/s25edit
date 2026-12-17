// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"
#include <string>
#include <vector>

/// Tells the user what happened
class MessageWindow final : public CWindow
{
public:
    /// @param details Further lines in a smaller font
    MessageWindow(CGame& game, std::string text, FontColor color, const std::vector<std::string>& details);
};
