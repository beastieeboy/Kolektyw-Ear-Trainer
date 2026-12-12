#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace sl
{
// Kolektyw Ear Trainer mark: glowing EQ bell inside an "ear" ring.
inline void drawGlowPath (juce::Graphics& g, const juce::Path& p, float stroke, juce::Colour c, float glowRadius)
{
    // soft halo: wide translucent strokes, then a blurred shadow, then the core line
    for (int i = 10; i >= 1; --i)
    {
        const float w = stroke + glowRadius * 2.4f * i / 10.0f;
        g.setColour (c.withAlpha (0.035f));
        g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    juce::Path s;
    juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (s, p);
    juce::DropShadow (c.withAlpha (0.9f), juce::jmax (4, (int) glowRadius), {}).drawForPath (g, s);
    g.setColour (c.brighter (0.25f));
    g.fillPath (s);
}

inline void drawLogoMark (juce::Graphics& g, juce::Rectangle<float> r, bool withBackground)
{
    const float sz = juce::jmin (r.getWidth(), r.getHeight());
    auto b = r.withSizeKeepingCentre (sz, sz);
    const float u = sz / 100.0f;

    if (withBackground)
    {
        auto bg = b.reduced (6 * u);
        juce::ColourGradient grad (juce::Colour (0xff1b2735), bg.getX(), bg.getY(), juce::Colour (0xff0a0f15), bg.getRight(), bg.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bg, 20 * u);
        g.setColour (juce::Colour (0xff2ec4b6).withAlpha (0.35f));
        g.drawRoundedRectangle (bg, 20 * u, 1.2f * u);
    }

    const auto cx = b.getCentreX(), cy = b.getCentreY();
    const juce::Colour teal (0xff2ec4b6), orange (0xffff9f43);

    // "ear" ring: open arc like a stylised ear / headphone
    juce::Path ear;
    ear.addCentredArc (cx, cy - 2 * u, 30 * u, 33 * u, 0.0f, -2.35f, 2.35f, true);
    drawGlowPath (g, ear, 5.0f * u, teal, 10 * u);

    // inner EQ bell
    juce::Path bell;
    const float x0 = cx - 24 * u, x1 = cx + 24 * u, base = cy + 10 * u, h = 30 * u;
    for (int i = 0; i <= 60; ++i)
    {
        const float t = i / 60.0f;
        const float x = x0 + t * (x1 - x0);
        const float d = (t - 0.5f) * 4.2f;
        const float y = base - h * std::exp (-d * d);
        if (i == 0) bell.startNewSubPath (x, y); else bell.lineTo (x, y);
    }
    drawGlowPath (g, bell, 4.5f * u, orange, 9 * u);

    // peak dot
    juce::Path dot; dot.addEllipse (cx - 3.5f * u, base - h - 3.5f * u, 7 * u, 7 * u);
    juce::DropShadow (juce::Colours::white.withAlpha (0.9f), (int) (8 * u), {}).drawForPath (g, dot);
    g.setColour (juce::Colours::white);
    g.fillPath (dot);
}

class LogoComponent : public juce::Component
{
public:
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto mark = r.removeFromLeft (r.getHeight());
        drawLogoMark (g, mark.expanded (2), false);
        r.removeFromLeft (8);
        auto top = r.removeFromTop (r.getHeight() * 0.58f);

        juce::GlyphArrangement ga;
        const juce::Font f (juce::FontOptions (top.getHeight() * 0.9f, juce::Font::bold));
        ga.addFittedText (f, "KOLEKTYW", top.getX(), top.getY(), top.getWidth(), top.getHeight(), juce::Justification::bottomLeft, 1);
        juce::Path tp; ga.createPath (tp);
        juce::DropShadow (juce::Colour (0xff2ec4b6).withAlpha (0.85f), 12, {}).drawForPath (g, tp);
        g.setColour (juce::Colour (0xffeafffb));
        g.fillPath (tp);

        g.setColour (juce::Colour (0xffff9f43));
        g.setFont (juce::FontOptions (r.getHeight() * 0.72f, juce::Font::bold).withKerningFactor (0.28f));
        g.drawText ("EAR TRAINER", r, juce::Justification::topLeft);
    }
};
} // namespace sl
