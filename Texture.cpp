// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Texture.h"
#include "Pictures.h"
#include <glad/glad.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

Texture::~Texture()
{
    // The texture only lives as long as the GL context. If the context is gone, it already freed
    // the texture, and calling GL then would segfault.
    if(texture_ && SDL_GL_GetCurrentContext())
        glDeleteTextures(1, &texture_);
}

Texture::Texture(Texture&& other) noexcept
    : texture_(std::exchange(other.texture_, 0)), size_(std::exchange(other.size_, {0, 0}))
{}

Texture& Texture::operator=(Texture&& other) noexcept
{
    if(this != &other)
    {
        if(texture_ && SDL_GL_GetCurrentContext())
            glDeleteTextures(1, &texture_);
        texture_ = std::exchange(other.texture_, 0);
        size_ = std::exchange(other.size_, {0, 0});
    }
    return *this;
}

void Texture::load(const void* bgraPixels, Extent size, bool filterLinear)
{
    if(texture_)
        glDeleteTextures(1, &texture_);
    texture_ = 0;
    size_ = {0, 0};

    glGenTextures(1, &texture_);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filterLinear ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filterLinear ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size.x, size.y, 0, GL_BGRA, GL_UNSIGNED_BYTE, bgraPixels);
    size_ = size;
}

void Texture::createEmpty(Extent size, bool filterLinear)
{
    load(nullptr, size, filterLinear);
}

void Texture::upload(const void* bgraPixels) // NOLINT(readability-make-member-function-const)
{
    if(!texture_)
        return;
    glBindTexture(GL_TEXTURE_2D, texture_);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, size_.x, size_.y, GL_BGRA, GL_UNSIGNED_BYTE, bgraPixels);
}

void Texture::draw(const Rect& destRect) const
{
    if(!texture_)
        return;

    glBindTexture(GL_TEXTURE_2D, texture_);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);
    glVertex2i(destRect.left, destRect.top);
    glTexCoord2f(1, 0);
    glVertex2i(destRect.right, destRect.top);
    glTexCoord2f(1, 1);
    glVertex2i(destRect.right, destRect.bottom);
    glTexCoord2f(0, 1);
    glVertex2i(destRect.left, destRect.bottom);
    glEnd();
}

void Texture::drawSmooth(const Rect& destRect) const
{
    if(!texture_)
        return;

    glBindTexture(GL_TEXTURE_2D, texture_);
    GLint oldFilter;
    glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, &oldFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    draw(destRect);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, oldFilter);
}

void Texture::draw(Position pos) const
{
    if(!texture_)
        return;

    glBindTexture(GL_TEXTURE_2D, texture_);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);
    glVertex2i(pos.x, pos.y);
    glTexCoord2f(1, 0);
    glVertex2i(pos.x + size_.x, pos.y);
    glTexCoord2f(1, 1);
    glVertex2i(pos.x + size_.x, pos.y + size_.y);
    glTexCoord2f(0, 1);
    glVertex2i(pos.x, pos.y + size_.y);
    glEnd();
}

void Texture::draw(Position pos, const Rect& part) const
{
    if(!texture_)
        return;

    const PointF size(size_);
    const Position end = pos + Position(part.getSize());
    glBindTexture(GL_TEXTURE_2D, texture_);
    glBegin(GL_QUADS);
    glTexCoord2f(part.left / size.x, part.top / size.y);
    glVertex2i(pos.x, pos.y);
    glTexCoord2f(part.right / size.x, part.top / size.y);
    glVertex2i(end.x, pos.y);
    glTexCoord2f(part.right / size.x, part.bottom / size.y);
    glVertex2i(end.x, end.y);
    glTexCoord2f(part.left / size.x, part.bottom / size.y);
    glVertex2i(pos.x, end.y);
    glEnd();
}

void Texture::drawTurnedLeft(Position pos) const
{
    if(!texture_)
        return;

    const Position end = pos + Position(size_.y, size_.x);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glBegin(GL_QUADS);
    glTexCoord2f(1, 0);
    glVertex2i(pos.x, pos.y);
    glTexCoord2f(1, 1);
    glVertex2i(end.x, pos.y);
    glTexCoord2f(0, 1);
    glVertex2i(end.x, end.y);
    glTexCoord2f(0, 0);
    glVertex2i(pos.x, end.y);
    glEnd();
}

void Texture::drawTiled(const Rect& destRect) const
{
    if(!texture_)
        return;

    const Extent tileSize = getSize();
    if(tileSize.x == 0 || tileSize.y == 0)
        return;

    glBindTexture(GL_TEXTURE_2D, texture_);
    glBegin(GL_QUADS);
    for(int y = destRect.top; y < destRect.bottom; y += static_cast<int>(tileSize.y))
    {
        const int rowH = std::min(static_cast<int>(tileSize.y), destRect.bottom - y);
        const float v1 = float(rowH) / float(tileSize.y);
        for(int x = destRect.left; x < destRect.right; x += static_cast<int>(tileSize.x))
        {
            const int colW = std::min(static_cast<int>(tileSize.x), destRect.right - x);
            const float u1 = float(colW) / float(tileSize.x);

            glTexCoord2f(0, 0);
            glVertex2i(x, y);
            glTexCoord2f(u1, 0);
            glVertex2i(x + colW, y);
            glTexCoord2f(u1, v1);
            glVertex2i(x + colW, y + rowH);
            glTexCoord2f(0, v1);
            glVertex2i(x, y + rowH);
        }
    }
    glEnd();
}

namespace {
/// Convert an area to the coordinates of OpenGL, which start at the bottom of the window and may have another scale
Rect toWindowArea(const Rect& area)
{
    std::array<float, 16> modelView, projection;
    std::array<GLint, 4> viewport;
    glGetFloatv(GL_MODELVIEW_MATRIX, modelView.data());
    glGetFloatv(GL_PROJECTION_MATRIX, projection.data());
    glGetIntegerv(GL_VIEWPORT, viewport.data());
    const auto convert = [&](int value, unsigned axis) {
        const float pos = value * modelView[axis * 5] + modelView[12 + axis];
        const float normalized = pos * projection[axis * 5] + projection[12 + axis];
        return viewport[axis] + static_cast<int>(std::lround((normalized + 1) / 2 * viewport[2 + axis]));
    };
    const Position start(convert(area.left, 0), convert(area.bottom, 1));
    const Position end(convert(area.right, 0), convert(area.top, 1));
    return Rect(start, Extent(elMax(end - start, Position(0, 0))));
}

void setScissor(const Rect& area)
{
    const Extent size = area.getSize();
    glScissor(area.left, area.top, size.x, size.y);
}
} // namespace

ScopedClipArea::ScopedClipArea(const Rect& area)
{
    Rect newArea = toWindowArea(area);
    if(glIsEnabled(GL_SCISSOR_TEST))
    {
        std::array<GLint, 4> outer;
        glGetIntegerv(GL_SCISSOR_BOX, outer.data());
        outerArea_ = Rect(Position(outer[0], outer[1]), Extent(outer[2], outer[3]));
        const Position start = elMax(newArea.getOrigin(), outerArea_->getOrigin());
        const Position end = elMin(newArea.getEndPt(), outerArea_->getEndPt());
        newArea = Rect(start, Extent(elMax(end - start, Position(0, 0))));
    }
    glEnable(GL_SCISSOR_TEST);
    setScissor(newArea);
}

ScopedClipArea::~ScopedClipArea()
{
    if(outerArea_)
        setScissor(*outerArea_);
    else
        glDisable(GL_SCISSOR_TEST);
}

void drawRect(const Rect& rect, unsigned color)
{
    glDisable(GL_TEXTURE_2D);
    glColor4ub((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF, (color >> 24) & 0xFF);
    glBegin(GL_QUADS);
    glVertex2i(rect.left, rect.top);
    glVertex2i(rect.right, rect.top);
    glVertex2i(rect.right, rect.bottom);
    glVertex2i(rect.left, rect.bottom);
    glEnd();
    glEnable(GL_TEXTURE_2D);
    glColor4f(1, 1, 1, 1);
}

void drawButtonBox(const Rect& area, bool pressed, int basePicture, int facePicture)
{
    getTexture(basePicture).drawTiled(area);

    const auto sz = area.getSize();

    // 2px black frame: left+top if pressed, right+bottom otherwise
    if(pressed)
    {
        drawRect(Rect(area.getOrigin(), 2, sz.y), 0xFF000000);
        drawRect(Rect(area.getOrigin(), sz.x, 2), 0xFF000000);
    } else
    {
        drawRect(Rect(area.right - 2, area.top, 2, sz.y), 0xFF000000);
        drawRect(Rect(area.left, area.bottom - 2, sz.x, 2), 0xFF000000);
    }

    // Foreground inset by 2px
    const Rect fgRect(area.getOrigin() + Position(2, 2), sz - Extent(4, 4));
    getTexture(facePicture).drawTiled(fgRect);
}
