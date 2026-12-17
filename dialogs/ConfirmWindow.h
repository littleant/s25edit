// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"
#include <functional>
#include <string>

/// Ask a question that can only be answered with yes or no
class ConfirmWindow final : public CWindow
{
public:
    ConfirmWindow(CGame& game, std::string question, std::function<void()> onConfirm);
};
