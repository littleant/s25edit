// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"

/// Main menu while a map is open
class EditorMenuWindow final : public CWindow
{
public:
    explicit EditorMenuWindow(CGame& game);
};

/// Asks whether the user really wants to leave the editor
class QuitWindow final : public CWindow
{
public:
    explicit QuitWindow(CGame& game);
};
