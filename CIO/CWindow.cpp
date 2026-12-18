// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CWindow.h"
#include "../CGame.h"
#include "../Pictures.h"
#include "CFont.h"
#include "CollisionDetection.h"
#include <utility>

CWindow::CWindow(CGame& game, WindowId id, std::optional<Position> pos, Extent size, std::string title, unsigned flags,
                 int background)
    : CControlContainer(background, getFrameSizes()), game_(game), id_(id), size_(size),
      minSize_(elMin(size, Extent(200, 150))), title_(std::move(title)), flags_(flags)
{
    setPos(pos ? *pos : (Position(game.getScreenSize()) - Position(size)) / 2);
}

BorderSizes CWindow::getFrameSizes()
{
    return {getPicture(WINDOW_LEFT_FRAME).size.x, getPicture(WINDOW_UPPER_FRAME).size.y,
            getPicture(WINDOW_RIGHT_FRAME).size.x, getPicture(WINDOW_LOWER_FRAME).size.y};
}

void CWindow::setPos(Position pos)
{
    const Position maxPos = Position(game_.getScreenSize()) - Position(size_);
    // A window that is larger than the screen must at least show its title and its close button
    pos_ = elMax(elMin(pos, maxPos), Position(0, 0));
}

void CWindow::setSize(Extent size)
{
    if(restoredHeight_)
    {
        restoredHeight_ = size.y;
        size.y = size_.y;
    }
    size_ = size;
    setPos(pos_);
}

CFont& CWindow::addCenteredText(std::string text, int y, FontSize fontsize, FontColor color)
{
    const int middle = static_cast<int>(getContentArea().getSize().x) / 2;
    return addText(std::move(text), Position(middle, y), fontsize, color, FontAlign::Middle);
}

void CWindow::setActive(bool isActive)
{
    isActive_ = isActive;
    if(!isActive)
        deactivateTextfields();
}

void CWindow::close()
{
    if(std::exchange(isClosed_, true))
        return;
    onClose();
}

bool CWindow::hasFrameButton(FrameButton button) const
{
    switch(button)
    {
        case FrameButton::Close: return flags_ & WINDOW_CLOSE;
        case FrameButton::Minimize: return flags_ & WINDOW_MINIMIZE;
        case FrameButton::Resize: return (flags_ & WINDOW_RESIZE) && !restoredHeight_;
    }
    return false;
}

Rect CWindow::getFrameButtonRect(FrameButton button) const
{
    switch(button)
    {
        case FrameButton::Close: return Rect(pos_, getPicture(WINDOW_BUTTON_CLOSE).size);
        case FrameButton::Minimize:
        {
            const Extent size = getPicture(WINDOW_BUTTON_MINIMIZE).size;
            return Rect(pos_ + Position(size_.x - size.x, 0), size);
        }
        case FrameButton::Resize:
        {
            const Extent size = getPicture(WINDOW_BUTTON_RESIZE).size;
            return Rect(pos_ + Position(size_ - size), size);
        }
    }
    return {};
}

std::optional<CWindow::FrameButton> CWindow::getFrameButtonAt(Position mousePos) const
{
    for(const FrameButton button : {FrameButton::Close, FrameButton::Minimize, FrameButton::Resize})
    {
        if(hasFrameButton(button) && isPointInRect(mousePos, getFrameButtonRect(button)))
            return button;
    }
    return std::nullopt;
}

Rect CWindow::getTitleRect() const
{
    return Rect(pos_, Extent(size_.x, getPicture(WINDOW_UPPER_FRAME).size.y));
}

void CWindow::resize(Extent size)
{
    const Extent maxSize(Position(game_.getScreenSize()) - pos_);
    size = elMax(minSize_, elMin(maxSize, size));
    if(size == size_)
        return;
    size_ = size;
    onResize();
}

void CWindow::toggleMinimized()
{
    if(restoredHeight_)
    {
        size_.y = *restoredHeight_;
        restoredHeight_ = std::nullopt;
        // It may have been moved to the lower edge of the screen while it was minimized
        setPos(pos_);
    } else
    {
        restoredHeight_ = size_.y;
        size_.y = getPicture(WINDOW_UPPER_FRAME).size.y + getPicture(WINDOW_CORNER_RECTANGLE).size.y;
    }
}

void CWindow::onMouseMotion(SDL_MouseMotionEvent motion)
{
    const Position mousePos(motion.x, motion.y);
    // Without the left mouse button held, a press is over, even if its release didn't arrive
    if(!(motion.state & SDL_BUTTON_LMASK))
        forgetPress();
    if(moveOffset_)
    {
        setPos(mousePos - *moveOffset_);
        wasMovedByUser_ = true;
    } else if(resizeOffset_)
        resize(Extent(elMax(mousePos - *resizeOffset_ - pos_, Position(1, 1))));
    else if(isDraggingContent_)
        onDrag(mousePos - getContentArea().getOrigin());

    hoveredButton_ = getFrameButtonAt(mousePos);
    if(!restoredHeight_)
    {
        motion.x -= pos_.x;
        motion.y -= pos_.y;
        CControlContainer::onMouseMotion(motion);
    }
}

void CWindow::forgetPress()
{
    moveOffset_ = resizeOffset_ = std::nullopt;
    pressedButton_ = std::nullopt;
    isDraggingContent_ = false;
}

void CWindow::onMouseLeave()
{
    // All mouse motion goes to the pressed window until the release, so leaving it means the release was missed
    forgetPress();
    hoveredButton_ = std::nullopt;
    SDL_MouseMotionEvent motion{};
    motion.x = motion.y = -1;
    CControlContainer::onMouseMotion(motion);
}

void CWindow::onMouseWheel(const SDL_MouseWheelEvent& wheel, Position mousePos)
{
    if(!restoredHeight_)
        CControlContainer::onMouseWheel(wheel, mousePos - pos_);
}

void CWindow::onMouseButton(SDL_MouseButtonEvent button)
{
    const Position mousePos(button.x, button.y);
    if(button.button == SDL_BUTTON_RIGHT && button.state == SDL_PRESSED && (flags_ & WINDOW_CLOSE))
        close();
    if(button.button != SDL_BUTTON_LEFT)
        return;

    const std::optional<FrameButton> frameButton = getFrameButtonAt(mousePos);
    if(button.state == SDL_PRESSED)
    {
        forgetPress();
        pressedButton_ = frameButton;
        if(frameButton == FrameButton::Resize)
            resizeOffset_ = mousePos - (pos_ + Position(size_));
        else if(!frameButton && (flags_ & WINDOW_MOVE) && isPointInRect(mousePos, getTitleRect()))
            moveOffset_ = mousePos - pos_;
        else if(!frameButton && !restoredHeight_ && isPointInRect(mousePos, getContentArea()))
        {
            isDraggingContent_ = true;
            onDrag(mousePos - getContentArea().getOrigin());
        }
    } else
    {
        const std::optional<FrameButton> pressedButton = pressedButton_;
        forgetPress();
        if(pressedButton && pressedButton == frameButton)
        {
            if(*pressedButton == FrameButton::Close)
            {
                close();
                return;
            } else if(*pressedButton == FrameButton::Minimize)
                toggleMinimized();
        }
    }

    // A press on a frame button or the title doesn't belong to the controls, which can overlap the resize button
    const bool isOnFrame = button.state == SDL_PRESSED && (frameButton || moveOffset_);
    if(!restoredHeight_ && !isOnFrame)
    {
        button.x -= pos_.x;
        button.y -= pos_.y;
        CControlContainer::onMouseButton(button);
    }
    // Not when the button is pressed, because the click may still select something else in the window
    if(button.state == SDL_RELEASED && !isClosed_)
        onActivate();
}

void CWindow::drawContent()
{
    drawChildren(pos_);
}

void CWindow::draw()
{
    if(getBackground() != WINDOW_NOTHING)
        getTexture(getBackground()).drawTiled(getRect());
    if(!restoredHeight_)
    {
        const ScopedClipArea clipArea(getContentArea());
        drawContent();
    }
    drawFrame();
}

void CWindow::drawFrame() const
{
    const int title = moveOffset_ ? WINDOW_UPPER_FRAME_CLICKED :
                      isActive_   ? WINDOW_UPPER_FRAME_MARKED :
                                    WINDOW_UPPER_FRAME;
    getTexture(title).drawTiled(getTitleRect());
    const int titleY = (getPicture(WINDOW_UPPER_FRAME).size.y - getFontHeight(FontSize::Small)) / 2;
    CFont::draw(title_, pos_ + Position(size_.x / 2, titleY), FontSize::Small, FontColor::Yellow, FontAlign::Middle);

    const unsigned lowerHeight = getPicture(WINDOW_LOWER_FRAME).size.y;
    getTexture(WINDOW_LOWER_FRAME)
      .drawTiled(Rect(pos_ + Position(0, size_.y - lowerHeight), Extent(size_.x, lowerHeight)));
    getTexture(WINDOW_LEFT_FRAME).drawTiled(Rect(pos_, Extent(getPicture(WINDOW_LEFT_FRAME).size.x, size_.y)));
    const unsigned rightWidth = getPicture(WINDOW_RIGHT_FRAME).size.x;
    getTexture(WINDOW_RIGHT_FRAME)
      .drawTiled(Rect(pos_ + Position(size_.x - rightWidth, 0), Extent(rightWidth, size_.y)));

    getTexture(WINDOW_LEFT_UPPER_CORNER).draw(pos_);
    getTexture(WINDOW_RIGHT_UPPER_CORNER)
      .draw(pos_ + Position(size_.x - getPicture(WINDOW_RIGHT_UPPER_CORNER).size.x, 0));
    const Extent cornerSize = getPicture(WINDOW_CORNER_RECTANGLE).size;
    getTexture(WINDOW_CORNER_RECTANGLE).draw(pos_ + Position(0, size_.y - cornerSize.y));
    getTexture(WINDOW_CORNER_RECTANGLE).draw(pos_ + Position(size_ - cornerSize));

    struct ButtonPictures
    {
        FrameButton button;
        int normal, hovered, pressed;
    };
    for(const ButtonPictures& pictures : {ButtonPictures{FrameButton::Close, WINDOW_BUTTON_CLOSE,
                                                         WINDOW_BUTTON_CLOSE_MARKED, WINDOW_BUTTON_CLOSE_CLICKED},
                                          ButtonPictures{FrameButton::Minimize, WINDOW_BUTTON_MINIMIZE,
                                                         WINDOW_BUTTON_MINIMIZE_MARKED, WINDOW_BUTTON_MINIMIZE_CLICKED},
                                          ButtonPictures{FrameButton::Resize, WINDOW_BUTTON_RESIZE,
                                                         WINDOW_BUTTON_RESIZE_MARKED, WINDOW_BUTTON_RESIZE_CLICKED}})
    {
        if(!hasFrameButton(pictures.button))
            continue;
        const int picture = pressedButton_ == pictures.button ? pictures.pressed :
                            hoveredButton_ == pictures.button ? pictures.hovered :
                                                                pictures.normal;
        getTexture(picture).draw(getFrameButtonRect(pictures.button).getOrigin());
    }
}
