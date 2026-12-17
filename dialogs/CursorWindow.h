// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Brush.h"
#include "CIO/CWindow.h"

class CButton;
class CPicture;

/// Changes the shape of the cursor
class CursorWindow final : public CWindow
{
public:
    explicit CursorWindow(CGame& game);

private:
    template<class T_Change>
    void changeBrush(const T_Change& change);
    void updateControls(const Brush& brush);

    CButton& shapeButton_;
    CButton& activityButton_;
    CButton& trianglesButton_;
    CPicture& triangleBelow_;
    CPicture& triangleRight_;
};
