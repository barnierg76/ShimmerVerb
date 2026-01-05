#pragma once

#include <JuceHeader.h>
#include <cmath>

/**
 * UIHelpers - Premium UI utilities for ShimmerVerb
 * Universal Audio / Hardware-inspired design system
 */
namespace UIHelpers {

//==============================================================================
// Premium Color Palette - Light Metal (Universal Audio Style)
//==============================================================================
namespace Colors {
    // Light metal panel colors (like UA Pure Plate / EMT 140)
    static const juce::Colour bgDark{0xffa8a8ae};       // Medium gray
    static const juce::Colour bgMid{0xffbcbcc2};        // Light gray metal
    static const juce::Colour bgLight{0xffd0d0d5};     // Lighter gray
    static const juce::Colour panelDark{0xff2a2a30};   // Dark inset panels
    static const juce::Colour panelLight{0xffc5c5cb};  // Raised panels

    // Metal textures (brushed aluminum look)
    static const juce::Colour metalDark{0xff858590};
    static const juce::Colour metalMid{0xffb5b5bc};
    static const juce::Colour metalLight{0xffd8d8de};
    static const juce::Colour metalHighlight{0xffe8e8ee};

    // Accent colors - classic hardware style
    static const juce::Colour accentGold{0xffd4a44c};
    static const juce::Colour accentAmber{0xffcc8833};
    static const juce::Colour accentCopper{0xffb87333};
    static const juce::Colour accentRed{0xff8b2020};   // Deep red for branding

    // Cool accent - ethereal blue for shimmer visualizer
    static const juce::Colour accentBlue{0xff4a90d9};
    static const juce::Colour accentCyan{0xff5bc0de};
    static const juce::Colour accentTeal{0xff20c997};
    static const juce::Colour accentPink{0xfff472b6};

    // Status colors
    static const juce::Colour ledOn{0xff44dd44};
    static const juce::Colour ledOff{0xff2a3a2a};
    static const juce::Colour meterGreen{0xff22cc55};
    static const juce::Colour meterYellow{0xffddcc22};
    static const juce::Colour meterRed{0xffdd4422};

    // VU meter colors (cream/beige like vintage meters)
    static const juce::Colour vuBackground{0xfff5f0e0};
    static const juce::Colour vuNeedle{0xff1a1a1a};
    static const juce::Colour vuRed{0xffcc3333};

    // Text colors (dark on light background)
    static const juce::Colour textBright{0xff1a1a1a};  // Black text
    static const juce::Colour textNormal{0xff3a3a3a};  // Dark gray text
    static const juce::Colour textDim{0xff6a6a6a};     // Medium gray text
    static const juce::Colour textGold{0xffd4a44c};    // Gold accent text
    static const juce::Colour textWhite{0xfff0f0f0};   // White for dark backgrounds

    // Shadows and highlights
    static const juce::Colour shadowDark{0xff000000};
    static const juce::Colour shadowMid{0x60000000};
    static const juce::Colour highlightWhite{0x50ffffff};

    // Legacy aliases for compatibility
    static const juce::Colour glowBlue{0x404a90d9};
    static const juce::Colour glowCyan{0x405bc0de};
}

//==============================================================================
// Easing Functions for smooth animations
//==============================================================================

inline float easeOutQuart(float t)
{
    t = juce::jlimit(0.0f, 1.0f, t);
    float t1 = t - 1.0f;
    return 1.0f - t1 * t1 * t1 * t1;
}

inline float easeInOutCubic(float t)
{
    t = juce::jlimit(0.0f, 1.0f, t);
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) / 2.0f;
}

inline float easeOutElastic(float t)
{
    t = juce::jlimit(0.0f, 1.0f, t);
    if (t == 0.0f || t == 1.0f) return t;
    const float c4 = (2.0f * juce::MathConstants<float>::pi) / 3.0f;
    return std::pow(2.0f, -10.0f * t) * std::sin((t * 10.0f - 0.75f) * c4) + 1.0f;
}

inline float breathe(float phase, float speed = 1.0f)
{
    return 0.5f + 0.5f * std::sin(phase * speed);
}

inline float lerp(float a, float b, float t) { return a + (b - a) * juce::jlimit(0.0f, 1.0f, t); }

inline float smoothstep(float edge0, float edge1, float x)
{
    float t = juce::jlimit(0.0f, 1.0f, (x - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
}

//==============================================================================
// Premium Drawing Utilities
//==============================================================================

/**
 * Draw a light brushed metal background texture (UA style)
 */
inline void drawBrushedMetal(juce::Graphics& g, juce::Rectangle<float> bounds,
                              bool horizontal = true, float intensity = 0.15f)
{
    // Light metal base gradient (silver/aluminum look)
    juce::ColourGradient metalGradient(
        Colors::metalLight,
        bounds.getX(), bounds.getY(),
        Colors::bgMid,
        bounds.getX(), bounds.getBottom(),
        false
    );
    metalGradient.addColour(0.15, Colors::metalHighlight);
    metalGradient.addColour(0.5, Colors::bgMid);
    metalGradient.addColour(0.85, Colors::metalMid);
    g.setGradientFill(metalGradient);
    g.fillRect(bounds);

    // Subtle brushed lines (horizontal scratches on metal)
    juce::Random rng(12345);
    int numLines = static_cast<int>(bounds.getHeight() / 2.0f);

    for (int i = 0; i < numLines; ++i)
    {
        float alpha = rng.nextFloat() * intensity * 0.25f;
        bool isDark = rng.nextFloat() > 0.5f;
        g.setColour(isDark ? Colors::metalDark.withAlpha(alpha * 0.5f)
                          : Colors::metalHighlight.withAlpha(alpha));

        float y = bounds.getY() + rng.nextFloat() * bounds.getHeight();
        float lineWidth = rng.nextFloat() * bounds.getWidth() * 0.6f + bounds.getWidth() * 0.2f;
        float x = bounds.getX() + rng.nextFloat() * (bounds.getWidth() - lineWidth);
        g.drawHorizontalLine(static_cast<int>(y), x, x + lineWidth);
    }

    // Add subtle noise/grain for realism
    for (int i = 0; i < 200; ++i)
    {
        float alpha = rng.nextFloat() * 0.03f;
        g.setColour(rng.nextFloat() > 0.5f
                    ? juce::Colours::white.withAlpha(alpha)
                    : juce::Colours::black.withAlpha(alpha * 0.5f));
        float x = bounds.getX() + rng.nextFloat() * bounds.getWidth();
        float y = bounds.getY() + rng.nextFloat() * bounds.getHeight();
        g.fillRect(x, y, 1.0f, 1.0f);
    }
}

/**
 * Draw a VU meter (vintage style like UA plugins)
 */
inline void drawVUMeter(juce::Graphics& g, juce::Rectangle<float> bounds, float level)
{
    // VU meter frame
    g.setColour(Colors::panelDark);
    g.fillRoundedRectangle(bounds, 4.0f);

    auto meterBounds = bounds.reduced(4.0f);

    // Cream/beige background (vintage VU look)
    juce::ColourGradient bgGradient(
        Colors::vuBackground.brighter(0.1f),
        meterBounds.getX(), meterBounds.getY(),
        Colors::vuBackground.darker(0.1f),
        meterBounds.getX(), meterBounds.getBottom(),
        false
    );
    g.setGradientFill(bgGradient);
    g.fillRoundedRectangle(meterBounds, 3.0f);

    // Scale markings
    const float centerX = meterBounds.getCentreX();
    const float pivotY = meterBounds.getBottom() + meterBounds.getHeight() * 0.3f;
    const float arcRadius = meterBounds.getHeight() * 0.85f;

    // Draw scale arc and numbers
    g.setColour(Colors::textNormal);
    juce::Font scaleFont(9.0f);
    g.setFont(scaleFont);

    // Scale positions: -20, -10, -7, -5, -3, -1, 0, +1, +2, +3
    const float startAngle = -0.85f;  // Left side
    const float endAngle = 0.85f;     // Right side
    const float redZoneStart = 0.3f;  // Where red zone begins (around 0 dB)

    // Draw background arc
    juce::Path arcPath;
    arcPath.addCentredArc(centerX, pivotY, arcRadius, arcRadius, 0,
                          startAngle, endAngle, true);
    g.setColour(Colors::textDim);
    g.strokePath(arcPath, juce::PathStrokeType(1.5f));

    // Draw red zone
    juce::Path redPath;
    redPath.addCentredArc(centerX, pivotY, arcRadius - 8, arcRadius - 8, 0,
                          redZoneStart, endAngle, true);
    g.setColour(Colors::vuRed.withAlpha(0.3f));
    g.strokePath(redPath, juce::PathStrokeType(12.0f));

    // Scale tick marks
    for (int i = 0; i <= 10; ++i)
    {
        float t = float(i) / 10.0f;
        float tickAngle = startAngle + (endAngle - startAngle) * t;
        float tickInner = arcRadius - (i % 2 == 0 ? 12.0f : 8.0f);
        float tickOuter = arcRadius;

        float tx1 = centerX + tickInner * std::sin(tickAngle);
        float ty1 = pivotY - tickInner * std::cos(tickAngle);
        float tx2 = centerX + tickOuter * std::sin(tickAngle);
        float ty2 = pivotY - tickOuter * std::cos(tickAngle);

        g.setColour(t > 0.65f ? Colors::vuRed : Colors::textNormal);
        g.drawLine(tx1, ty1, tx2, ty2, i % 2 == 0 ? 1.5f : 1.0f);
    }

    // VU text
    g.setColour(Colors::textNormal);
    g.setFont(juce::Font(11.0f).boldened());
    g.drawText("VU", meterBounds.removeFromBottom(14), juce::Justification::centred);

    // Needle
    float needleAngle = startAngle + (endAngle - startAngle) * juce::jlimit(0.0f, 1.0f, level);
    float needleLength = arcRadius - 5.0f;

    float nx = centerX + needleLength * std::sin(needleAngle);
    float ny = pivotY - needleLength * std::cos(needleAngle);

    // Needle shadow
    g.setColour(Colors::shadowDark.withAlpha(0.3f));
    g.drawLine(centerX + 1, pivotY + 1, nx + 1, ny + 1, 2.5f);

    // Needle
    g.setColour(Colors::vuNeedle);
    g.drawLine(centerX, pivotY, nx, ny, 2.0f);

    // Needle pivot
    g.setColour(Colors::vuNeedle);
    g.fillEllipse(centerX - 4, pivotY - 4, 8, 8);

    // Glass reflection
    juce::ColourGradient glassGradient(
        juce::Colours::white.withAlpha(0.15f),
        meterBounds.getX(), meterBounds.getY(),
        juce::Colours::transparentWhite,
        meterBounds.getX(), meterBounds.getCentreY(),
        false
    );
    g.setGradientFill(glassGradient);
    g.fillRoundedRectangle(meterBounds.withHeight(meterBounds.getHeight() * 0.4f), 3.0f);
}

/**
 * Draw an inset/recessed panel
 */
inline void drawInsetPanel(juce::Graphics& g, juce::Rectangle<float> bounds,
                           float cornerRadius = 6.0f, float depth = 2.0f)
{
    // Dark fill
    g.setColour(Colors::panelDark);
    g.fillRoundedRectangle(bounds, cornerRadius);

    // Inner shadow (top-left darker)
    juce::ColourGradient shadowGradient(
        Colors::shadowDark.withAlpha(0.6f),
        bounds.getX(), bounds.getY(),
        juce::Colours::transparentBlack,
        bounds.getX() + depth * 5, bounds.getY() + depth * 5,
        false
    );
    g.setGradientFill(shadowGradient);
    g.fillRoundedRectangle(bounds, cornerRadius);

    // Bottom-right highlight
    juce::ColourGradient highlightGradient(
        juce::Colours::transparentWhite,
        bounds.getRight() - depth * 5, bounds.getBottom() - depth * 5,
        Colors::highlightWhite.withAlpha(0.08f),
        bounds.getRight(), bounds.getBottom(),
        false
    );
    g.setGradientFill(highlightGradient);
    g.fillRoundedRectangle(bounds, cornerRadius);

    // Inset border
    g.setColour(Colors::shadowDark.withAlpha(0.7f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), cornerRadius, 1.0f);
}

/**
 * Draw a raised/beveled panel
 */
inline void drawRaisedPanel(juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius = 6.0f)
{
    // Base fill with gradient
    juce::ColourGradient panelGradient(
        Colors::panelLight.brighter(0.1f),
        bounds.getX(), bounds.getY(),
        Colors::panelLight.darker(0.1f),
        bounds.getX(), bounds.getBottom(),
        false
    );
    g.setGradientFill(panelGradient);
    g.fillRoundedRectangle(bounds, cornerRadius);

    // Top highlight
    g.setColour(Colors::highlightWhite.withAlpha(0.15f));
    g.drawLine(bounds.getX() + cornerRadius, bounds.getY() + 1,
               bounds.getRight() - cornerRadius, bounds.getY() + 1, 1.0f);

    // Bottom shadow
    g.setColour(Colors::shadowDark.withAlpha(0.5f));
    g.drawLine(bounds.getX() + cornerRadius, bounds.getBottom() - 1,
               bounds.getRight() - cornerRadius, bounds.getBottom() - 1, 1.0f);

    // Border
    g.setColour(Colors::metalDark);
    g.drawRoundedRectangle(bounds, cornerRadius, 1.0f);
}

/**
 * Draw a 3D knob cap (UA style - silver metal with white pointer)
 */
inline void drawKnobCap(juce::Graphics& g, juce::Rectangle<float> bounds,
                        float rotationAngle, bool isHovered = false, bool isDragging = false)
{
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float radius = bounds.getWidth() * 0.5f;

    // Drop shadow
    g.setColour(Colors::shadowDark.withAlpha(0.5f));
    g.fillEllipse(bounds.translated(2, 2));

    // Outer knurled ring (darker edge)
    g.setColour(Colors::metalDark);
    g.fillEllipse(bounds);

    // Main knob body
    auto bodyBounds = bounds.reduced(radius * 0.08f);
    juce::ColourGradient bodyGradient(
        juce::Colour(0xff606068),
        cx - radius * 0.5f, cy - radius * 0.5f,
        juce::Colour(0xff404048),
        cx + radius * 0.5f, cy + radius * 0.5f,
        false
    );
    g.setGradientFill(bodyGradient);
    g.fillEllipse(bodyBounds);

    // Knurled texture (radial lines)
    g.setColour(juce::Colour(0xff353540));
    const int numKnurls = 24;
    for (int i = 0; i < numKnurls; ++i)
    {
        float angle = float(i) / float(numKnurls) * juce::MathConstants<float>::twoPi;
        float innerR = radius * 0.85f;
        float outerR = radius * 0.95f;
        float x1 = cx + innerR * std::cos(angle);
        float y1 = cy + innerR * std::sin(angle);
        float x2 = cx + outerR * std::cos(angle);
        float y2 = cy + outerR * std::sin(angle);
        g.drawLine(x1, y1, x2, y2, 1.0f);
    }

    // Inner cap (dome effect)
    auto innerBounds = bounds.reduced(radius * 0.25f);
    juce::ColourGradient capGradient(
        juce::Colour(isDragging ? 0xff707078 : (isHovered ? 0xff656570 : 0xff5a5a62)),
        cx - innerBounds.getWidth() * 0.4f,
        cy - innerBounds.getHeight() * 0.4f,
        juce::Colour(0xff35353d),
        cx + innerBounds.getWidth() * 0.4f,
        cy + innerBounds.getHeight() * 0.4f,
        true
    );
    g.setGradientFill(capGradient);
    g.fillEllipse(innerBounds);

    // Inner ring
    g.setColour(juce::Colour(0xff2a2a32));
    g.drawEllipse(innerBounds, 1.5f);

    // Top highlight reflection
    float highlightSize = radius * 0.35f;
    juce::ColourGradient highlightGradient(
        juce::Colours::white.withAlpha(isDragging ? 0.35f : 0.25f),
        cx - radius * 0.25f, cy - radius * 0.35f,
        juce::Colours::transparentWhite,
        cx - radius * 0.25f + highlightSize, cy - radius * 0.35f + highlightSize,
        true
    );
    g.setGradientFill(highlightGradient);
    g.fillEllipse(cx - radius * 0.4f, cy - radius * 0.5f, highlightSize, highlightSize * 0.7f);

    // WHITE pointer line (like UA knobs)
    const float pointerInner = radius * 0.15f;
    const float pointerOuter = radius * 0.65f;

    float px1 = cx + pointerInner * std::sin(rotationAngle);
    float py1 = cy - pointerInner * std::cos(rotationAngle);
    float px2 = cx + pointerOuter * std::sin(rotationAngle);
    float py2 = cy - pointerOuter * std::cos(rotationAngle);

    // Pointer shadow
    g.setColour(Colors::shadowDark.withAlpha(0.5f));
    g.drawLine(px1 + 1, py1 + 1, px2 + 1, py2 + 1, 3.0f);

    // Main white pointer
    g.setColour(juce::Colour(0xfff0f0f0));
    g.drawLine(px1, py1, px2, py2, 2.5f);
}

/**
 * Draw a value arc around a knob
 */
inline void drawValueArc(juce::Graphics& g, juce::Rectangle<float> bounds,
                         float normalizedValue, float startAngle, float endAngle,
                         juce::Colour colour, float thickness = 3.0f)
{
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float radius = bounds.getWidth() * 0.5f - thickness;

    // Background arc (track)
    juce::Path trackPath;
    trackPath.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour(Colors::panelDark.darker(0.3f));
    g.strokePath(trackPath, juce::PathStrokeType(thickness, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    // Tick marks
    g.setColour(Colors::metalMid);
    for (int i = 0; i <= 10; ++i)
    {
        float tickAngle = startAngle + (endAngle - startAngle) * (float(i) / 10.0f);
        float tickInner = radius - thickness - 2.0f;
        float tickOuter = radius - thickness + 4.0f;
        float tx1 = cx + tickInner * std::sin(tickAngle);
        float ty1 = cy - tickInner * std::cos(tickAngle);
        float tx2 = cx + tickOuter * std::sin(tickAngle);
        float ty2 = cy - tickOuter * std::cos(tickAngle);
        g.drawLine(tx1, ty1, tx2, ty2, (i % 5 == 0) ? 1.5f : 0.8f);
    }

    if (normalizedValue <= 0.001f) return;

    // Value arc
    float valueAngle = startAngle + (endAngle - startAngle) * normalizedValue;
    juce::Path valuePath;
    valuePath.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, valueAngle, true);

    // Gradient along the arc
    juce::ColourGradient arcGradient(
        colour.darker(0.2f), cx - radius, cy,
        colour.brighter(0.3f), cx + radius, cy,
        false
    );
    g.setGradientFill(arcGradient);
    g.strokePath(valuePath, juce::PathStrokeType(thickness, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    // Glow at arc end
    float endX = cx + radius * std::sin(valueAngle);
    float endY = cy - radius * std::cos(valueAngle);

    juce::ColourGradient glowGradient(
        colour.withAlpha(0.6f), endX, endY,
        colour.withAlpha(0.0f), endX, endY - thickness * 4,
        true
    );
    g.setGradientFill(glowGradient);
    g.fillEllipse(endX - thickness * 2, endY - thickness * 2, thickness * 4, thickness * 4);
}

// Overload for legacy compatibility
inline void drawValueArc(juce::Graphics& g, juce::Rectangle<float> bounds,
                         float startAngle, float endAngle, float lineWidth,
                         juce::Colour startColour, juce::Colour endColour)
{
    if (std::abs(endAngle - startAngle) < 0.001f) return;

    juce::Path arc;
    arc.addCentredArc(bounds.getCentreX(), bounds.getCentreY(),
                      bounds.getWidth() * 0.5f - lineWidth * 0.5f,
                      bounds.getHeight() * 0.5f - lineWidth * 0.5f,
                      0.0f, startAngle, endAngle, true);

    juce::ColourGradient gradient(startColour, bounds.getCentreX() - bounds.getWidth() * 0.4f, bounds.getCentreY(),
                                   endColour, bounds.getCentreX() + bounds.getWidth() * 0.4f, bounds.getCentreY(), false);

    g.setGradientFill(gradient);
    g.strokePath(arc, juce::PathStrokeType(lineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

/**
 * Draw an LED indicator
 */
inline void drawLED(juce::Graphics& g, juce::Rectangle<float> bounds,
                    bool isOn, juce::Colour onColour = Colors::ledOn)
{
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;

    // Bezel/housing
    g.setColour(Colors::metalDark);
    g.fillEllipse(bounds.expanded(2));

    juce::Colour ledColour = isOn ? onColour : Colors::ledOff;

    juce::ColourGradient ledGradient(
        ledColour.brighter(isOn ? 0.4f : 0.0f),
        cx, cy - radius * 0.5f,
        ledColour.darker(0.3f),
        cx, cy + radius * 0.5f,
        false
    );
    g.setGradientFill(ledGradient);
    g.fillEllipse(bounds);

    // Glass highlight
    g.setColour(juce::Colours::white.withAlpha(isOn ? 0.45f : 0.15f));
    g.fillEllipse(cx - radius * 0.4f, cy - radius * 0.5f, radius * 0.5f, radius * 0.35f);

    if (isOn)
    {
        juce::ColourGradient glowGradient(
            onColour.withAlpha(0.5f), cx, cy,
            onColour.withAlpha(0.0f), cx, cy - radius * 3,
            true
        );
        g.setGradientFill(glowGradient);
        g.fillEllipse(bounds.expanded(radius * 1.5f));
    }
}

/**
 * Draw a screw head (decorative element)
 */
inline void drawScrew(juce::Graphics& g, juce::Point<float> center, float size)
{
    g.setColour(Colors::metalDark.darker(0.3f));
    g.fillEllipse(center.x - size * 0.5f + 1, center.y - size * 0.5f + 1, size, size);

    juce::ColourGradient screwGradient(
        Colors::metalLight,
        center.x - size * 0.3f, center.y - size * 0.3f,
        Colors::metalDark,
        center.x + size * 0.3f, center.y + size * 0.3f,
        true
    );
    g.setGradientFill(screwGradient);
    g.fillEllipse(center.x - size * 0.45f, center.y - size * 0.45f, size * 0.9f, size * 0.9f);

    g.setColour(Colors::shadowDark.withAlpha(0.7f));
    g.drawLine(center.x - size * 0.25f, center.y, center.x + size * 0.25f, center.y, 1.5f);
    g.drawLine(center.x, center.y - size * 0.25f, center.x, center.y + size * 0.25f, 1.5f);
}

/**
 * Draw premium text label
 */
inline void drawLabel(juce::Graphics& g, juce::Rectangle<float> bounds,
                      const juce::String& text, float fontSize = 11.0f,
                      juce::Justification justification = juce::Justification::centred,
                      bool isHighlighted = false)
{
    g.setColour(Colors::shadowDark.withAlpha(0.6f));
    g.setFont(juce::Font(fontSize).withStyle(juce::Font::bold));
    g.drawText(text, bounds.translated(1, 1), justification);

    g.setColour(isHighlighted ? Colors::textGold : Colors::textNormal);
    g.drawText(text, bounds, justification);
}

/**
 * Draw glow effect
 */
inline void drawGlow(juce::Graphics& g, const juce::Path& path, juce::Colour colour,
                     float radius, float intensity = 1.0f)
{
    if (radius <= 0.0f || intensity <= 0.0f) return;

    const int numPasses = juce::jmax(3, int(radius / 3.0f));

    for (int i = numPasses; i > 0; --i)
    {
        float t = float(i) / float(numPasses);
        float currentRadius = radius * t;
        float alpha = (1.0f - t) * 0.3f * intensity;

        g.setColour(colour.withAlpha(alpha));
        juce::Path expandedPath = path;
        juce::PathStrokeType stroke(currentRadius * 2.0f);
        stroke.createStrokedPath(expandedPath, path);
        g.fillPath(expandedPath);
    }
}

/**
 * Draw radial glow
 */
inline void drawRadialGlow(juce::Graphics& g, juce::Point<float> center, float radius,
                           juce::Colour colour, float intensity = 1.0f)
{
    if (radius <= 0.0f || intensity <= 0.0f) return;

    juce::ColourGradient gradient(
        colour.withAlpha(0.4f * intensity), center,
        colour.withAlpha(0.0f), center.translated(radius, 0.0f), true
    );
    g.setGradientFill(gradient);
    g.fillEllipse(center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f);
}

// Keep legacy blob function for visualizer
inline juce::Path createBlobPath(juce::Rectangle<float> bounds, float irregularity = 0.1f,
                                  float phaseOffset = 0.0f, int numPoints = 32)
{
    juce::Path path;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float rx = bounds.getWidth() * 0.5f;
    const float ry = bounds.getHeight() * 0.5f;

    irregularity = juce::jlimit(0.0f, 0.3f, irregularity);

    std::vector<juce::Point<float>> points;
    points.reserve(numPoints);

    for (int i = 0; i < numPoints; ++i)
    {
        float angle = (float(i) / float(numPoints)) * juce::MathConstants<float>::twoPi;
        float perturbation = 1.0f
            + irregularity * std::sin(angle * 3.0f + phaseOffset)
            + irregularity * 0.5f * std::sin(angle * 5.0f + phaseOffset * 1.3f)
            + irregularity * 0.3f * std::sin(angle * 7.0f + phaseOffset * 0.7f);

        float x = cx + rx * perturbation * std::cos(angle);
        float y = cy + ry * perturbation * std::sin(angle);
        points.push_back({x, y});
    }

    if (points.empty()) return path;

    path.startNewSubPath(points[0]);

    for (size_t i = 0; i < points.size(); ++i)
    {
        size_t i0 = (i + points.size() - 1) % points.size();
        size_t i1 = i;
        size_t i2 = (i + 1) % points.size();
        size_t i3 = (i + 2) % points.size();

        auto p0 = points[i0];
        auto p1 = points[i1];
        auto p2 = points[i2];
        auto p3 = points[i3];

        float tension = 0.5f;
        juce::Point<float> cp1(p1.x + (p2.x - p0.x) * tension / 3.0f, p1.y + (p2.y - p0.y) * tension / 3.0f);
        juce::Point<float> cp2(p2.x - (p3.x - p1.x) * tension / 3.0f, p2.y - (p3.y - p1.y) * tension / 3.0f);
        path.cubicTo(cp1, cp2, p2);
    }

    path.closeSubPath();
    return path;
}

} // namespace UIHelpers
