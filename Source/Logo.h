#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace sl
{
namespace col
{
    // sidebar (dark graphite, Kolektyw)
    const juce::Colour side      { 0xff171a21 };
    const juce::Colour side2     { 0xff21252e };
    const juce::Colour sideEdge  { 0xff2c313c };
    const juce::Colour sideText  { 0xffd8dde6 };
    const juce::Colour sideMuted { 0xff7f8898 };
    // main area (light)
    const juce::Colour bg      { 0xffeceef2 };
    const juce::Colour card    { 0xffffffff };
    const juce::Colour card2   { 0xfff4f5f8 };
    const juce::Colour edge    { 0xffd9dde4 };
    const juce::Colour grid    { 0xffe7eaef };
    const juce::Colour gridStrong { 0xffc5cbd5 };
    const juce::Colour text    { 0xff1d222b };
    const juce::Colour muted   { 0xff79818f };
    const juce::Colour dim     { 0xffb4bac4 };
    const juce::Colour ink     { 0xff262b35 };   // selected toggles
    const juce::Colour clean   { 0xff17a56c };   // clean signal: green
    const juce::Colour task    { 0xffec8a2b };   // EQ task / solution: orange
    const juce::Colour answer  { 0xff3b7ddd };   // my answer: blue
    const juce::Colour red     { 0xffff3b30 };   // Kolektyw dot, primary action
    const juce::Colour gold    { 0xffe9c54b };   // product line on dark
    const juce::Colour good    { 0xff17a56c };
    const juce::Colour bad     { 0xffe5484d };
}

// Soft glow stroke in the Kolektyw style (wide translucent layers + bright core).
inline void glowStroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float core = 2.0f, float strength = 1.0f)
{
    const float widths[] = { core * 7.0f, core * 4.0f, core * 2.2f };
    const float alphas[] = { 0.06f, 0.12f, 0.25f };
    for (int i = 0; i < 3; ++i)
    {
        g.setColour (c.withAlpha (alphas[i] * strength));
        g.strokePath (p, juce::PathStrokeType (widths[i], juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (c.brighter (0.2f));
    g.strokePath (p, juce::PathStrokeType (core, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

inline void glowDot (juce::Graphics& g, juce::Point<float> c, float rad, float intensity)
{
    g.setGradientFill (juce::ColourGradient (col::red.withAlpha (0.6f * intensity), c.x, c.y,
                                             col::red.withAlpha (0.0f), c.x + rad * 4.5f, c.y, true));
    g.fillEllipse (c.x - rad * 4.5f, c.y - rad * 4.5f, rad * 9.0f, rad * 9.0f);
    g.setColour (col::red);
    g.fillEllipse (c.x - rad * 1.05f, c.y - rad * 1.05f, rad * 2.1f, rad * 2.1f);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.fillEllipse (c.x - rad * 0.35f, c.y - rad * 0.55f, rad * 0.5f, rad * 0.5f);
}

// Audio((●))Kolektyw logo from the brand SVG, with a glowing red dot, plus the product line.
class LogoComponent : public juce::Component
{
public:
    LogoComponent()
    {
        logo = juce::Drawable::createFromImageData (BinaryData::logo_white_svg, BinaryData::logo_white_svgSize);
        setInterceptsMouseClicks (false, false);
    }
    float pulse = 0.0f; // 0..1, follows the signal

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto top = r.removeFromTop (r.getHeight() * 0.42f);
        if (logo != nullptr)
        {
            const float h = juce::jmin (top.getHeight(), top.getWidth() * 84.0f / 612.0f);
            const float w = h * 612.0f / 84.0f;
            auto area = juce::Rectangle<float> (top.getX(), top.getCentreY() - h * 0.5f, w, h);
            logo->drawWithin (g, area, juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid, 1.0f);
            const float sx = w / 612.0f, sy = h / 84.0f;
            glowDot (g, { area.getX() + 255.6f * sx, area.getY() + 38.2f * sy }, 9.6f * sx, 0.55f + 0.45f * pulse);
        }
        auto name = r.removeFromTop (r.getHeight() * 0.58f);
        g.setColour (col::gold);
        g.setFont (juce::FontOptions (name.getHeight() * 0.72f, juce::Font::bold).withKerningFactor (0.30f));
        g.drawText ("EAR TRAINER", name.translated (1.0f, 0.0f), juce::Justification::centredLeft);
        g.setColour (col::sideMuted);
        g.setFont (juce::FontOptions (r.getHeight() * 0.80f, juce::Font::bold).withKerningFactor (0.08f));
        g.drawText ("v" + juce::String (KET_VERSION), r.translated (1.0f, 0.0f), juce::Justification::centredLeft);
    }

    // App icon: graphite tile, ((●)) mark and a gold EQ bell.
    static void drawIcon (juce::Graphics& g, juce::Rectangle<float> b)
    {
        const float u = b.getWidth() / 100.0f;
        auto bg = b.reduced (9 * u);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c212b), bg.getX(), bg.getY(), juce::Colour (0xff07090c), bg.getRight(), bg.getBottom(), false));
        g.fillRoundedRectangle (bg, 18 * u);
        g.setColour (col::sideEdge.brighter (0.3f));
        g.drawRoundedRectangle (bg, 18 * u, 0.8f * u);

        const float cx = bg.getCentreX(), cy = bg.getY() + bg.getHeight() * 0.40f;
        for (int side : { -1, 1 })
            for (int k = 0; k < 2; ++k)
            {
                juce::Path a;
                const float rr = (11.0f + k * 8.0f) * u;
                const float a0 = side < 0 ? juce::MathConstants<float>::pi * 1.25f : juce::MathConstants<float>::pi * 0.25f;
                a.addCentredArc (cx, cy, rr, rr, 0.0f, a0, a0 + juce::MathConstants<float>::halfPi, true);
                g.setColour (juce::Colours::white.withAlpha (0.92f));
                g.strokePath (a, juce::PathStrokeType (2.6f * u, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        glowDot (g, { cx, cy }, 5.2f * u, 1.0f);

        juce::Path bell;
        const float x0 = bg.getX() + 14 * u, x1 = bg.getRight() - 14 * u, base = bg.getBottom() - 15 * u, h = 17 * u;
        for (int i = 0; i <= 80; ++i)
        {
            const float t = i / 80.0f, d = (t - 0.5f) * 4.2f;
            const float x = x0 + t * (x1 - x0), y = base - h * std::exp (-d * d);
            if (i == 0) bell.startNewSubPath (x, y); else bell.lineTo (x, y);
        }
        glowStroke (g, bell, col::gold, 2.4f * u, 1.2f);
    }

private:
    std::unique_ptr<juce::Drawable> logo;
};
} // namespace sl
