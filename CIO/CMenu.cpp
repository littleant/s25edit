// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CMenu.h"
#include "../CGame.h"
#include "../Pictures.h"

void CMenu::draw()
{
    getTexture(getBackground(), true).draw(Rect(Position(0, 0), getGame().getScreenSize()));
    drawChildren(Position(0, 0));
}
