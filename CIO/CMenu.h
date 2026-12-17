// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CControlContainer.h"

class CGame;

/// Menu that fills the whole screen. It is shown while no map is open
class CMenu : public CControlContainer
{
public:
    CMenu(CGame& game, int background) : CControlContainer(background), game_(game) {}
    void draw();
    /// Called when the size of the screen or the display changed
    virtual void onScreenChanged() {}

protected:
    CGame& getGame() const { return game_; }

private:
    CGame& game_;
};
