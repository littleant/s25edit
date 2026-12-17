// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"
#include "ToolMenus.h"

/// Window with pictures of tools. Clicking one of them selects the tool
class ToolWindow final : public CWindow
{
public:
    ToolWindow(CGame& game, WindowId id);

    void onActivate() override { selectTool(selectedEntry_); }
    void onLandscapeChanged() override;

private:
    ToolWindow(CGame& game, WindowId id, ToolMenu menu);
    void setTools(ToolMenu menu);
    /// Return the area of an entry relative to the window
    Rect getCell(size_t index) const;
    const Tool& getSelectedTool() const;
    void selectTool(size_t entry);
    void onClose() override;
    void drawContent() override;

    ToolMenu menu_;
    size_t selectedEntry_ = 0;
};
