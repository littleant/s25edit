// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Rect.h"
#include <Point.h>
#include <SDL.h>
#include <optional>

/// Wraps a texture with RAII and provides draw methods.
class Texture
{
public:
    Texture() = default;
    ~Texture();

    Texture(Texture&&) noexcept;
    Texture& operator=(Texture&&) noexcept;

    // No copy
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    /// Load from pixels in the format BGRA.
    void load(const void* bgraPixels, Extent size, bool filterLinear = false);

    /// Create an empty texture of the given size (for use as a render-target).
    void createEmpty(Extent size, bool filterLinear = false);

    /// Upload new pixel data to an existing texture (glTexSubImage2D).
    void upload(const void* bgraPixels);

    /// Draw the texture stretched to fill the given rect.
    void draw(const Rect& destRect) const;

    /// Draw the texture stretched to fill the given rect, smoothly scaled even if it was created without filter
    void drawSmooth(const Rect& destRect) const;

    /// Draw the texture at native size at the given position.
    void draw(Position pos) const;

    /// Draw a part of the texture at native size at the given position.
    void draw(Position pos, const Rect& part) const;

    /// Draw the texture at native size, turned by 90 degrees to the left.
    void drawTurnedLeft(Position pos) const;

    /// Tile the texture to fill the given rectangle.
    void drawTiled(const Rect& destRect) const;

    /// Returns the raw GL texture name (for use with glBindTexture).
    unsigned getHandle() const { return texture_; }

    /// Size in pixels.
    Extent getSize() const { return size_; }

    /// Returns true if the texture has been created.
    bool isValid() const { return texture_ != 0; }

private:
    unsigned int texture_ = 0;
    Extent size_;
};

/// While it exists, only the part of the screen inside this area and those of all outer ones is drawn
class DrawingArea
{
public:
    explicit DrawingArea(const Rect& area);
    ~DrawingArea();
    DrawingArea(const DrawingArea&) = delete;
    DrawingArea& operator=(const DrawingArea&) = delete;

private:
    /// Area of OpenGL that was used before, if there was one
    std::optional<Rect> outerArea_;
};

/// Draw a filled rectangle with a 32-bit ARGB colour.
void drawRect(const Rect& rect, unsigned color);

/// Draw a 3D-style button box: tiled background, 2px black frame (sunken if pressed, raised otherwise),
/// and tiled foreground inset by 2px.
void drawButtonBox(const Rect& area, bool pressed, unsigned baseTex, unsigned faceTex);
