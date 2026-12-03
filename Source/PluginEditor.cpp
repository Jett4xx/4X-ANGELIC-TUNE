#include "PluginEditor.h"

using namespace Angel;
using MC = juce::MathConstants<float>;

//==============================================================================
void AngelLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider& sl)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (10.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float now = (float) (juce::Time::getMillisecondCounterHiRes() * 0.001);
    const auto id = sl.getComponentID();
    if (! sl.isEnabled()) g.beginTransparencyLayer (0.4f);

    // soft glow
    for (int k = 4; k >= 1; --k)
    {
        g.setColour (gold.withAlpha (0.05f + 0.05f * pos));
        g.fillEllipse (c.x - r - k * 3.0f, c.y - r - k * 3.0f, (r + k * 3.0f) * 2.0f, (r + k * 3.0f) * 2.0f);
    }

    // body (colours follow the current colour preset)
    const float br = r * 0.72f;
    g.setGradientFill (juce::ColourGradient (pearl, c.x, c.y - br, lavender.darker (0.3f), c.x, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.5f);

    // track + value arc
    juce::Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.strokePath (track, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, angle, true);
    g.setGradientFill (juce::ColourGradient (pink, c.x - r, c.y, gold, c.x + r, c.y, false));
    g.strokePath (val, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // "cloud": drifting puffs inside the knob (Heaven reverb)
    if (id == "cloud")
    {
        for (int i = 0; i < 3; ++i)
        {
            const float a = now * (0.4f + 0.15f * (float) i) + (float) i * 2.1f;
            const float cx = c.x + std::cos (a) * br * 0.35f;
            const float cy = c.y + std::sin (a * 1.3f) * br * 0.25f;
            g.setColour (juce::Colours::white.withAlpha (0.25f + 0.35f * pos));
            g.fillEllipse (cx - 7.0f, cy - 5.0f, 14.0f, 10.0f);
        }
    }

    // "sparkle": stars orbiting the knob, more as it turns up (Heaven shimmer, Melodic 4X Tune)
    if (id == "sparkle")
    {
        const int count = 2 + (int) (pos * 6.0f);
        for (int i = 0; i < count; ++i)
        {
            const float a = now * 1.2f + (float) i * (MC::twoPi / (float) count);
            const float sx = c.x + std::cos (a) * (r + 6.0f);
            const float sy = c.y + std::sin (a) * (r + 6.0f);
            const float sz = 3.0f + 2.0f * std::sin (now * 4.0f + (float) i);
            g.setColour (gold.withAlpha (0.4f));
            g.fillEllipse (sx - sz, sy - sz, sz * 2.0f, sz * 2.0f);
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.fillEllipse (sx - sz * 0.5f, sy - sz * 0.5f, sz, sz);
        }
    }

    // "ring": glowing halo above the knob (Heaven air)
    if (id == "ring")
    {
        const float rw = r * 0.8f, rh = r * 0.22f;
        const float hy = c.y - r - 2.0f;
        for (int k = 3; k >= 1; --k)
        {
            g.setColour (gold.withAlpha ((0.05f + 0.15f * pos) * 0.5f));
            g.drawEllipse (c.x - rw, hy - rh, rw * 2.0f, rh * 2.0f, 1.0f + (float) k * 2.0f);
        }
        g.setColour (gold.withAlpha (0.3f + 0.7f * pos));
        g.drawEllipse (c.x - rw, hy - rh, rw * 2.0f, rh * 2.0f, 2.0f);
    }

    // "warp": wobbling ring (Experimental warp)
    if (id == "warp")
    {
        juce::Path wob;
        for (int i = 0; i <= 60; ++i)
        {
            const float a = (float) i / 60.0f * MC::twoPi;
            const float rr = r + 7.0f + 3.5f * pos * std::sin (a * 6.0f + now * 7.0f);
            const float px = c.x + std::cos (a) * rr, py = c.y + std::sin (a) * rr;
            if (i == 0) wob.startNewSubPath (px, py); else wob.lineTo (px, py);
        }
        wob.closeSubPath();
        g.setColour (gold.withAlpha (0.35f + 0.5f * pos));
        g.strokePath (wob, juce::PathStrokeType (1.6f));
    }

    // "crush": jittering pixel squares (Experimental crush)
    if (id == "crush")
    {
        for (int i = 0; i < 4; ++i)
        {
            const float a = MC::pi * 0.25f + (float) i * MC::halfPi;
            const float jit = (float) (((int) (now * 12.0f) + i) % 3 - 1) * 2.0f * pos;
            const float sx = c.x + std::cos (a) * (r + 8.0f) + jit;
            const float sy = c.y + std::sin (a) * (r + 8.0f) - jit;
            g.setColour (pink.withAlpha (0.9f));
            g.fillRect (sx - 3.0f, sy - 3.0f, 6.0f, 6.0f);
        }
    }

    // pointer
    const float px = c.x + std::sin (angle) * br * 0.85f;
    const float py = c.y - std::cos (angle) * br * 0.85f;
    g.setColour (deep);
    g.drawLine (c.x + std::sin (angle) * br * 0.3f, c.y - std::cos (angle) * br * 0.3f, px, py, 3.0f);
    if (! sl.isEnabled()) g.endTransparencyLayer();
}

void AngelLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? gold.withAlpha (0.9f) : juce::Colours::white.withAlpha (0.15f));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.5f);
    g.setColour (on ? deep : pearl);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

void AngelLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                             bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    if (on)
        g.setGradientFill (juce::ColourGradient (gold.brighter (0.3f), r.getX(), r.getY(),
                                                 pink, r.getX(), r.getBottom(), false));
    else
        g.setColour (juce::Colours::black.withAlpha (highlighted ? 0.30f : 0.20f));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.9f : 0.45f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.4f);
}

void AngelLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    auto f = juce::Font (juce::FontOptions (14.0f, juce::Font::bold));
    f.setExtraKerningFactor (0.1f);
    g.setFont (f);
    g.setColour (b.getToggleState() ? deep : pearl);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

//==============================================================================
static const int whitePcs[7] = { 0, 2, 4, 5, 7, 9, 11 };
static const int blackAfter[5] = { 0, 1, 3, 4, 5 };
static const int blackPcs[5] = { 1, 3, 6, 8, 10 };

void PianoKeys::drawKey (juce::Graphics& g, juce::Rectangle<float> r, int pc, bool black)
{
    const bool on = proc.apvts.getRawParameterValue ("note" + juce::String (pc))->load() > 0.5f;
    const float det = proc.detectedMidi.load();
    const bool live = det >= 0.0f && (((int) std::round (det) % 12) + 12) % 12 == pc;

    if (black)
        g.setGradientFill (juce::ColourGradient (on ? lavender : deep, r.getX(), r.getY(),
                                                 on ? pink : deep.darker(), r.getX(), r.getBottom(), false));
    else
        g.setGradientFill (juce::ColourGradient (on ? gold.brighter (0.3f) : pearl.withAlpha (0.55f), r.getX(), r.getY(),
                                                 on ? pink.brighter (0.4f) : pearl.withAlpha (0.25f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 5.0f);

    if (live)
    {
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillRoundedRectangle (r, 5.0f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

void PianoKeys::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const float ww = b.getWidth() / 7.0f;

    for (int i = 0; i < 7; ++i)
        drawKey (g, { b.getX() + i * ww + 1.0f, b.getY(), ww - 2.0f, b.getHeight() }, whitePcs[i], false);

    const float bw = ww * 0.58f;
    for (int i = 0; i < 5; ++i)
        drawKey (g, { b.getX() + (blackAfter[i] + 1) * ww - bw * 0.5f, b.getY(), bw, b.getHeight() * 0.6f },
                 blackPcs[i], true);
}

int PianoKeys::pcAt (juce::Point<float> p) const
{
    auto b = getLocalBounds().toFloat();
    const float ww = b.getWidth() / 7.0f;
    const float bw = ww * 0.58f;

    for (int i = 0; i < 5; ++i)
    {
        juce::Rectangle<float> r (b.getX() + (blackAfter[i] + 1) * ww - bw * 0.5f, b.getY(), bw, b.getHeight() * 0.6f);
        if (r.contains (p)) return blackPcs[i];
    }
    const int idx = juce::jlimit (0, 6, (int) (p.x / ww));
    return whitePcs[idx];
}

void PianoKeys::mouseDown (const juce::MouseEvent& e)
{
    const int pc = pcAt (e.position);
    if (auto* p = proc.apvts.getParameter ("note" + juce::String (pc)))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
        p->endChangeGesture();
    }
    repaint();
}

//==============================================================================
void DoublerOrb::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillRoundedRectangle (b, 20.0f);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawRoundedRectangle (b.reduced (0.5f), 20.0f, 1.2f);

    const float w = proc.apvts.getRawParameterValue ("dwidth")->load() * 0.01f;
    const float m = proc.apvts.getRawParameterValue ("dmix")->load() * 0.01f;
    const float cx = b.getX() + 30.0f + w * (b.getWidth() - 60.0f);
    const float cy = b.getBottom() - 30.0f - m * (b.getHeight() - 60.0f);

    const float det = proc.detectedMidi.load(), tgt = proc.targetMidi.load();
    const float act = (det >= 0.0f && tgt >= 0.0f) ? juce::jlimit (0.0f, 1.0f, std::abs (tgt - det)) : 0.0f;
    const float rad = 28.0f + 5.0f * std::sin (time * 2.0f) + act * 14.0f;

    for (int k = 3; k >= 1; --k)
    {
        g.setColour (pink.withAlpha (0.10f));
        g.fillEllipse (cx - rad * (1.0f + k * 0.45f), cy - rad * (1.0f + k * 0.45f),
                       rad * 2.0f * (1.0f + k * 0.45f), rad * 2.0f * (1.0f + k * 0.45f));
    }
    juce::ColourGradient grad (juce::Colours::white, cx - rad * 0.3f, cy - rad * 0.3f,
                               lavender.withAlpha (0.9f), cx + rad, cy + rad, true);
    grad.addColour (0.55, pink);
    g.setGradientFill (grad);
    g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);

    g.setColour (pearl.withAlpha (0.85f));
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText ("DOUBLER", getLocalBounds().removeFromTop (22), juce::Justification::centred);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("drag: width / mix", getLocalBounds().removeFromBottom (20), juce::Justification::centred);
}

void DoublerOrb::setFrom (juce::Point<float> p)
{
    auto b = getLocalBounds().toFloat();
    const float w = juce::jlimit (0.0f, 1.0f, (p.x - 30.0f) / (b.getWidth() - 60.0f));
    const float m = juce::jlimit (0.0f, 1.0f, (b.getBottom() - 30.0f - p.y) / (b.getHeight() - 60.0f));
    if (auto* pw = proc.apvts.getParameter ("dwidth")) pw->setValueNotifyingHost (w);
    if (auto* pm = proc.apvts.getParameter ("dmix"))   pm->setValueNotifyingHost (m);
}

void DoublerOrb::mouseDown (const juce::MouseEvent& e)
{
    if (auto* pw = proc.apvts.getParameter ("dwidth")) pw->beginChangeGesture();
    if (auto* pm = proc.apvts.getParameter ("dmix"))   pm->beginChangeGesture();
    setFrom (e.position);
}

void DoublerOrb::mouseDrag (const juce::MouseEvent& e) { setFrom (e.position); }

void DoublerOrb::mouseUp (const juce::MouseEvent&)
{
    if (auto* pw = proc.apvts.getParameter ("dwidth")) pw->endChangeGesture();
    if (auto* pm = proc.apvts.getParameter ("dmix"))   pm->endChangeGesture();
}

//==============================================================================
static void setChoice (juce::AudioProcessorValueTreeState& apvts, const char* id, int index)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
        p->endChangeGesture();
    }
}

static const int kDefaultTheme[3] = { 0, 2, 1 }; // Heaven, Experimental, Melodic

static void setParam (juce::AudioProcessorValueTreeState& apvts, const char* id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

AngelicEditor::AngelicEditor (AngelicProcessor& p)
    : AudioProcessorEditor (&p), proc (p), piano (p), orb (p),
      speedAtt   (p.apvts, "speed",   speedSlider),
      amountAtt  (p.apvts, "amount",  amountSlider),
      refAtt     (p.apvts, "refA",    refSlider),
      reverbAtt  (p.apvts, "reverb",  reverbSlider),
      shimmerAtt (p.apvts, "shimmer", shimmerSlider),
      airAtt     (p.apvts, "air",     airSlider),
      warpAtt    (p.apvts, "warp",    warpSlider),
      crushAtt   (p.apvts, "crush",   crushSlider),
      robotAtt   (p.apvts, "robot",   robotSlider),
      harmAtt    (p.apvts, "harm",    harmSlider),
      spreadAtt  (p.apvts, "spread",  spreadSlider),
      driftAtt   (p.apvts, "drift",   driftSlider),
      pitchAtt   (p.apvts, "pitch",   pitchSlider),
      formantAtt (p.apvts, "formant", formantSlider),
      stabAtt    (p.apvts, "stab",    stabButton),
      lockAtt    (p.apvts, "formlock", formantLock)
{
    setLookAndFeel (&lnf);

    fx[0][0] = &reverbSlider; fx[0][1] = &shimmerSlider; fx[0][2] = &airSlider;   // Heaven
    fx[1][0] = &warpSlider;   fx[1][1] = &crushSlider;   fx[1][2] = &robotSlider; // Experimental
    fx[2][0] = &harmSlider;   fx[2][1] = &spreadSlider;  fx[2][2] = &driftSlider; // Melodic

    for (auto* s : { &pitchSlider, &formantSlider, &speedSlider, &amountSlider, &reverbSlider, &shimmerSlider, &airSlider,
                     &warpSlider, &crushSlider, &robotSlider, &harmSlider, &spreadSlider, &driftSlider })
    {
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setRotaryParameters (MC::pi * 1.25f, MC::pi * 2.75f, true);
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 22);
        s->setTextValueSuffix (" %");
        s->setColour (juce::Slider::textBoxTextColourId, pearl);
        s->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (*s);
    }
    speedSlider.setTextValueSuffix (" ms");
    pitchSlider.setTextValueSuffix (" st");
    pitchSlider.setNumDecimalPlacesToDisplay (2);
    pitchSlider.setDoubleClickReturnValue (true, 0.0);
    formantSlider.setTextValueSuffix (" st");
    formantSlider.setNumDecimalPlacesToDisplay (1);
    formantSlider.setDoubleClickReturnValue (true, 0.0);
    formantSlider.setEnabled (formantLock.getToggleState());

    // per-knob extras (see AngelLookAndFeel::drawRotarySlider)
    reverbSlider.setComponentID  ("cloud");
    shimmerSlider.setComponentID ("sparkle");
    airSlider.setComponentID     ("ring");
    warpSlider.setComponentID    ("warp");
    crushSlider.setComponentID   ("crush");
    harmSlider.setComponentID    ("sparkle");

    refSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    refSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 22);
    refSlider.setTextValueSuffix (" Hz");
    refSlider.setColour (juce::Slider::textBoxTextColourId, pearl);
    refSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    refSlider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    refSlider.setColour (juce::Slider::trackColourId, juce::Colours::white.withAlpha (0.5f));
    addAndMakeVisible (refSlider);

    addAndMakeVisible (stabButton);
    addAndMakeVisible (formantLock);
    addAndMakeVisible (piano);
    addAndMakeVisible (orb);

    // tabs
    const char* tabNames[3] = { "HEAVEN", "EXPERIMENTAL", "MELODIC" };
    for (int i = 0; i < 3; ++i)
    {
        tabs[i].setButtonText (tabNames[i]);
        tabs[i].onClick = [this, i] { selectMode (i); };
        addAndMakeVisible (tabs[i]);
    }

    // key / scale presets
    const char* keys[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i) keyBox.addItem (keys[i], i + 1);
    keyBox.setSelectedId (1, juce::dontSendNotification);
    scaleBox.addItem ("Major", 1);
    scaleBox.addItem ("Minor", 2);
    scaleBox.addItem ("Chromatic", 3);
    scaleBox.addItem ("Pent. Major", 4);
    scaleBox.addItem ("Pent. Minor", 5);
    scaleBox.setSelectedId (1, juce::dontSendNotification);
    keyBox.onChange = scaleBox.onChange = [this] { applyScale(); };

    // sound presets for the current tab
    presetBox.addItem ("Default", 1);
    presetBox.addItem ("Midnight", 2);
    presetBox.setTextWhenNothingSelected ("Presets...");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0)
        {
            applyPreset (id);
            presetBox.setSelectedId (0, juce::dontSendNotification);
        }
    };

    // colour preset picker (populate first, then attach)
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("theme")))
        themeBox.addItemList (choice->choices, 1);
    themeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "theme", themeBox);

    for (auto* cb : { &keyBox, &scaleBox, &themeBox, &presetBox })
    {
        cb->setColour (juce::ComboBox::backgroundColourId, juce::Colours::black.withAlpha (0.25f));
        cb->setColour (juce::ComboBox::textColourId, pearl);
        cb->setColour (juce::ComboBox::outlineColourId, juce::Colours::white.withAlpha (0.4f));
        cb->setColour (juce::ComboBox::arrowColourId, pearl);
        addAndMakeVisible (*cb);
    }

    juce::Random rng (7);
    for (int i = 0; i < 70; ++i)
        sparkles.push_back ({ rng.nextFloat() * 780.0f, rng.nextFloat() * 520.0f,
                              rng.nextFloat() * 6.28f, 1.0f + rng.nextFloat() * 2.2f });

    setSize (780, 520);
    shownMode = currentMode();
    updateModeUI();
    startTimerHz (30);
}

AngelicEditor::~AngelicEditor()
{
    setLookAndFeel (nullptr);
}

int AngelicEditor::currentMode() const
{
    return juce::jlimit (0, 2, (int) (proc.apvts.getRawParameterValue ("mode")->load() + 0.5f));
}

int AngelicEditor::themeIndex() const
{
    return juce::jlimit (0, 3, (int) (proc.apvts.getRawParameterValue ("theme")->load() + 0.5f));
}

void AngelicEditor::selectMode (int newMode)
{
    // each tab has a default colour preset; keep a custom one if the user picked it
    const int* defaultTheme = kDefaultTheme;
    const int old = currentMode();
    if (themeIndex() == defaultTheme[old])
        setChoice (proc.apvts, "theme", defaultTheme[newMode]);
    setChoice (proc.apvts, "mode", newMode);
    shownMode = newMode;
    updateModeUI();
}

// 1 = Default, 2 = Midnight (dark, moody sound + Midnight colours) for the current tab
void AngelicEditor::applyPreset (int presetId)
{
    struct P { const char* id; float def, midnight; };
    static const P heaven[]   = { { "reverb", 30, 55 }, { "shimmer", 40, 15 }, { "air",   30, 10 } };
    static const P exper[]    = { { "warp",   35, 20 }, { "crush",   20, 30 }, { "robot", 25, 40 } };
    static const P melodic[]  = { { "harm",   55, 45 }, { "spread",  70, 85 }, { "drift", 25, 40 } };

    const int mode = currentMode();
    const P* set = mode == 0 ? heaven : (mode == 1 ? exper : melodic);
    const bool midnight = presetId == 2;

    for (int k = 0; k < 3; ++k)
        setParam (proc.apvts, set[k].id, midnight ? set[k].midnight : set[k].def);

    setParam  (proc.apvts, "speed",  midnight ? 35.0f : 15.0f);
    setParam  (proc.apvts, "amount", midnight ? 90.0f : 100.0f);
    setChoice (proc.apvts, "theme",  midnight ? 3 : kDefaultTheme[mode]);
}

void AngelicEditor::updateModeUI()
{
    for (int m = 0; m < 3; ++m)
    {
        for (int k = 0; k < 3; ++k)
            fx[m][k]->setVisible (m == shownMode);
        tabs[m].setToggleState (m == shownMode, juce::dontSendNotification);
    }
    repaint();
}

void AngelicEditor::applyScale()
{
    static const int maj[] = { 0, 2, 4, 5, 7, 9, 11, -1 };
    static const int min[] = { 0, 2, 3, 5, 7, 8, 10, -1 };
    static const int chr[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -1 };
    static const int pmj[] = { 0, 2, 4, 7, 9, -1 };
    static const int pmn[] = { 0, 3, 5, 7, 10, -1 };
    const int* sets[] = { maj, min, chr, pmj, pmn };

    const int key = keyBox.getSelectedId() - 1;
    const int* s = sets[juce::jlimit (0, 4, scaleBox.getSelectedId() - 1)];

    bool on[12] {};
    for (int i = 0; s[i] >= 0; ++i)
        on[(s[i] + key) % 12] = true;

    for (int pc = 0; pc < 12; ++pc)
        if (auto* p = proc.apvts.getParameter ("note" + juce::String (pc)))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (on[pc] ? 1.0f : 0.0f);
            p->endChangeGesture();
        }
}

void AngelicEditor::timerCallback()
{
    t += 0.04f;
    orb.time = t;
    formantSlider.setEnabled (formantLock.getToggleState());
    const int m = currentMode();      // follows host automation / preset loads
    if (m != shownMode) { shownMode = m; updateModeUI(); }
    repaint();
}

//==============================================================================
void AngelicEditor::drawLogo (juce::Graphics& g, juce::Rectangle<float> a)
{
    const float cx = a.getX() + 52.0f;
    const float rootY = a.getY() + 48.0f;
    const float pulse = 0.5f + 0.5f * std::sin (t * 4.0f);
    const float lift = std::sin (t * 3.0f) * 6.0f;   // whole-wing swing

    // 4X wings: four pairs, fanned out and flapping out of phase
    for (int wp = 0; wp < 4; ++wp)
    {
        const float scale = 1.0f - 0.13f * (float) wp;
        const float baseAng = -0.30f + 0.30f * (float) wp;
        const float ang = baseAng + std::sin (t * (3.0f + 0.5f * (float) wp) + (float) wp * 1.3f) * 0.18f;

        for (int side = 0; side < 2; ++side)
        {
            const float s = side == 0 ? -1.0f : 1.0f;
            g.saveState();
            g.addTransform (juce::AffineTransform::rotation (-s * ang, cx, rootY));

            for (int i = 0; i < 5; ++i)
            {
                const float len = (46.0f - i * 6.0f) * scale;
                const float flap = std::sin (t * 4.5f + i * 0.5f + (float) wp) * 8.0f * scale;
                juce::Path p;
                p.startNewSubPath (cx + s * 6.0f, rootY);
                p.quadraticTo (cx + s * len * 0.55f, rootY - 30.0f * scale + i * 7.0f * scale + flap,
                               cx + s * len, rootY + i * 5.0f * scale + 2.0f + lift);
                p.quadraticTo (cx + s * len * 0.5f, rootY + 9.0f + i * 5.0f * scale,
                               cx + s * 6.0f, rootY + 6.0f);
                p.closeSubPath();
                g.setColour (juce::Colours::white.withAlpha (0.08f + 0.04f * (float) (4 - i)));
                g.fillPath (p);
                g.setColour (gold.withAlpha (0.55f - 0.08f * (float) wp));
                g.strokePath (p, juce::PathStrokeType (1.0f));
            }
            g.restoreState();
        }
    }

    // glowing heart-star core
    for (int k = 3; k >= 1; --k)
    {
        g.setColour (pink.withAlpha (0.10f + 0.05f * pulse));
        g.fillEllipse (cx - 8.0f - k * 4.0f, rootY - 6.0f - k * 4.0f, 16.0f + k * 8.0f, 16.0f + k * 8.0f);
    }
    g.setColour (pearl);
    g.fillEllipse (cx - 6.0f, rootY - 4.0f, 12.0f, 12.0f);

    // 4X halos: four rings circling and tilting around each other
    for (int k = 0; k < 4; ++k)
    {
        const float ph = t * (1.6f + 0.5f * (float) k) + (float) k * 1.5708f;
        const float hw = 46.0f - 7.0f * (float) k;
        const float hx = cx + std::cos (ph) * 12.0f;
        const float hy = a.getY() + 12.0f + std::sin (ph * 1.3f) * 7.0f + (float) k * 2.0f;
        const float tilt = std::sin (t * 2.6f + (float) k) * 0.25f;
        juce::Rectangle<float> halo (hx - hw * 0.5f, hy - hw * 0.14f, hw, hw * 0.28f);

        g.saveState();
        g.addTransform (juce::AffineTransform::rotation (tilt, halo.getCentreX(), halo.getCentreY()));
        for (int j = 3; j >= 1; --j)
        {
            g.setColour (gold.withAlpha (0.07f + 0.05f * pulse));
            g.drawEllipse (halo.expanded ((float) j * 1.2f, (float) j * 0.6f), 1.2f + j * 1.6f);
        }
        g.setColour (gold.withAlpha (1.0f - 0.15f * (float) k));
        g.drawEllipse (halo, 2.5f);
        g.restoreState();
    }

    // title
    auto titleArea = juce::Rectangle<int> ((int) a.getX() + 112, (int) a.getY() + 4, 420, 44);
    auto title = juce::Font (juce::FontOptions (30.0f, juce::Font::bold));
    title.setExtraKerningFactor (0.12f);
    g.setFont (title);
    g.setColour (pink.withAlpha (0.35f));
    g.drawText ("4X ANGELIC TUNE", titleArea.translated (0, 2), juce::Justification::centredLeft);
    g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white, (float) titleArea.getY(),
                                                       gold, (float) titleArea.getBottom()));
    g.drawText ("4X ANGELIC TUNE", titleArea, juce::Justification::centredLeft);

    auto sub = juce::Font (juce::FontOptions (13.0f, juce::Font::italic));
    sub.setExtraKerningFactor (0.25f);
    g.setFont (sub);
    g.setColour (pearl.withAlpha (0.85f));
    g.drawText ("angelic euphoric pitch", titleArea.withY (titleArea.getBottom() - 2).withHeight (20),
                juce::Justification::centredLeft);
}

void AngelicEditor::paint (juce::Graphics& g)
{
    applyTheme (themeIndex());
    const auto b = getLocalBounds().toFloat();
    const auto& pal = palettes[currentTheme];

    juce::ColourGradient bg (juce::Colour (pal.top), 0.0f, 0.0f,
                             juce::Colour (pal.bottom), 0.0f, b.getBottom(), false);
    bg.addColour (0.45, juce::Colour (pal.mid1));
    bg.addColour (0.75, juce::Colour (pal.mid2));
    g.setGradientFill (bg);
    g.fillAll();

    // heavenly glow from above
    juce::ColourGradient glow (juce::Colours::white.withAlpha (0.30f), b.getWidth() * 0.3f, 0.0f,
                               juce::Colours::transparentWhite, b.getWidth() * 0.3f, 330.0f, true);
    g.setGradientFill (glow);
    g.fillAll();

    // sparkles
    for (auto& s : sparkles)
    {
        const float a = 0.25f + 0.55f * (0.5f + 0.5f * std::sin (t * 1.4f + s.phase));
        g.setColour (juce::Colours::white.withAlpha (a));
        g.fillEllipse (s.x, s.y, s.size, s.size);
    }

    drawLogo (g, { 24.0f, 10.0f, 440.0f, 80.0f });

    // knob labels
    const int mode = shownMode < 0 ? currentMode() : shownMode;
    static const char* labels[3][3] = { { "REVERB", "SHIMMER", "AIR" },
                                        { "WARP",   "CRUSH",   "ROBOT" },
                                        { "4X TUNE", "SPREAD", "DRIFT" } };
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.setColour (pearl);
    g.drawText ("PITCH",  pitchSlider.getX(),  110, pitchSlider.getWidth(),  18, juce::Justification::centred);
    g.drawText ("SPEED",  speedSlider.getX(),  110, speedSlider.getWidth(),  18, juce::Justification::centred);
    g.drawText ("AMOUNT", amountSlider.getX(), 110, amountSlider.getWidth(), 18, juce::Justification::centred);
    g.setColour (gold);
    for (int k = 0; k < 3; ++k)
        g.drawText (labels[mode][k], fx[mode][k]->getX(), 110, fx[mode][k]->getWidth(), 18,
                    juce::Justification::centred);

    g.setColour (pearl);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText ("COLOUR",      546, 16, 80, 14, juce::Justification::centredLeft);
    g.drawText ("TAB PRESET",  24, 283, 120, 14, juce::Justification::centredLeft);
    g.drawText ("KEY / SCALE", keyBox.getX(), keyBox.getY() - 16, 190, 14, juce::Justification::centredLeft);
    g.drawText ("TUNING (A)",  refSlider.getX(), refSlider.getY() - 14, 120, 14, juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.setColour (gold);
    g.drawText ("FORMANT", formantSlider.getX(), formantSlider.getY() - 18, formantSlider.getWidth(), 16, juce::Justification::centred);
}

void AngelicEditor::resized()
{
    themeBox.setBounds (634, 12, 122, 24);
    keyBox.setBounds   (546, 60, 80, 24);
    scaleBox.setBounds (634, 60, 122, 24);

    for (int i = 0; i < 3; ++i)
        tabs[i].setBounds (248 + i * 169, 84, 164, 24);

    const int kx = 248, kw = 84, kh = 140, ky = 128;
    pitchSlider.setBounds  (kx,           ky, kw, kh);
    speedSlider.setBounds  (kx + kw,      ky, kw, kh);
    amountSlider.setBounds (kx + 2 * kw,  ky, kw, kh);
    for (int m = 0; m < 3; ++m)
        for (int k = 0; k < 3; ++k)
            fx[m][k]->setBounds (kx + (3 + k) * kw, ky, kw, kh);

    orb.setBounds        (24, 122, 210, 156);
    presetBox.setBounds  (24, 298, 210, 26);
    formantSlider.setBounds (kx, 290, kw, 106);
    formantLock.setBounds   (kx + 100, 300, 140, 28);
    stabButton.setBounds    (kx + 100, 336, 140, 28);
    refSlider.setBounds     (kx + 262, 322, 246, 26);
    piano.setBounds         (24, 408, 732, 100);
}
static const int kDefaultTheme[3] = { 0, 2, 1 }; // Heaven, Experimental, Melodic

static void setParam (juce::AudioProcessorValueTreeState& apvts, const char* id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

AngelicEditor::AngelicEditor (AngelicProcessor& p)
    : AudioProcessorEditor (&p), proc (p), piano (p), orb (p), formantPad (p),
      speedAtt   (p.apvts, "speed",   speedSlider),
      amountAtt  (p.apvts, "amount",  amountSlider),
      refAtt     (p.apvts, "refA",    refSlider),
      reverbAtt  (p.apvts, "reverb",  reverbSlider),
      shimmerAtt (p.apvts, "shimmer", shimmerSlider),
      airAtt     (p.apvts, "air",     airSlider),
      warpAtt    (p.apvts, "warp",    warpSlider),
      crushAtt   (p.apvts, "crush",   crushSlider),
      robotAtt   (p.apvts, "robot",   robotSlider),
      harmAtt    (p.apvts, "harm",    harmSlider),
      spreadAtt  (p.apvts, "spread",  spreadSlider),
      driftAtt   (p.apvts, "drift",   driftSlider),
      pitchAtt   (p.apvts, "pitch",   pitchSlider),
      stabAtt    (p.apvts, "stab",    stabButton),
      lockAtt    (p.apvts, "formlock", formantLock)
{
    setLookAndFeel (&lnf);

    fx[0][0] = &reverbSlider; fx[0][1] = &shimmerSlider; fx[0][2] = &airSlider;   // Heaven
    fx[1][0] = &warpSlider;   fx[1][1] = &crushSlider;   fx[1][2] = &robotSlider; // Experimental
    fx[2][0] = &harmSlider;   fx[2][1] = &spreadSlider;  fx[2][2] = &driftSlider; // Melodic

    for (auto* s : { &pitchSlider, &speedSlider, &amountSlider, &reverbSlider, &shimmerSlider, &airSlider,
                     &warpSlider, &crushSlider, &robotSlider, &harmSlider, &spreadSlider, &driftSlider })
    {
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setRotaryParameters (MC::pi * 1.25f, MC::pi * 2.75f, true);
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 22);
        s->setTextValueSuffix (" %");
        s->setColour (juce::Slider::textBoxTextColourId, pearl);
        s->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (*s);
    }
    speedSlider.setTextValueSuffix (" ms");
    pitchSlider.setTextValueSuffix (" st");
    pitchSlider.setNumDecimalPlacesToDisplay (2);
    pitchSlider.setDoubleClickReturnValue (true, 0.0);
    formantPad.setEnabled (formantLock.getToggleState());

    // per-knob extras (see AngelLookAndFeel::drawRotarySlider)
    reverbSlider.setComponentID  ("cloud");
    shimmerSlider.setComponentID ("sparkle");
    airSlider.setComponentID     ("ring");
    warpSlider.setComponentID    ("warp");
    crushSlider.setComponentID   ("crush");
    harmSlider.setComponentID    ("sparkle");

    refSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    refSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 22);
    refSlider.setTextValueSuffix (" Hz");
    refSlider.setColour (juce::Slider::textBoxTextColourId, pearl);
    refSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    refSlider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    refSlider.setColour (juce::Slider::trackColourId, juce::Colours::white.withAlpha (0.5f));
    addAndMakeVisible (refSlider);

    addAndMakeVisible (stabButton);
    addAndMakeVisible (formantLock);
    addAndMakeVisible (formantPad);
    addAndMakeVisible (piano);
    addAndMakeVisible (orb);

    // tabs
    const char* tabNames[3] = { "HEAVEN", "EXPERIMENTAL", "MELODIC" };
    for (int i = 0; i < 3; ++i)
    {
        tabs[i].setButtonText (tabNames[i]);
        tabs[i].onClick = [this, i] { selectMode (i); };
        addAndMakeVisible (tabs[i]);
    }

    // key / scale presets
    const char* keys[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i) keyBox.addItem (keys[i], i + 1);
    keyBox.setSelectedId (1, juce::dontSendNotification);
    scaleBox.addItem ("Major", 1);
    scaleBox.addItem ("Minor", 2);
    scaleBox.addItem ("Chromatic", 3);
    scaleBox.addItem ("Pent. Major", 4);
    scaleBox.addItem ("Pent. Minor", 5);
    scaleBox.setSelectedId (1, juce::dontSendNotification);
    keyBox.onChange = scaleBox.onChange = [this] { applyScale(); };

    // sound presets for the current tab
    presetBox.addItem ("Default", 1);
    presetBox.addItem ("Midnight", 2);
    presetBox.setTextWhenNothingSelected ("Presets...");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0)
        {
            applyPreset (id);
            presetBox.setSelectedId (0, juce::dontSendNotification);
        }
    };

    // colour preset picker (populate first, then attach)
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("theme")))
        themeBox.addItemList (choice->choices, 1);
    themeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "theme", themeBox);

    for (auto* cb : { &keyBox, &scaleBox, &themeBox, &presetBox })
    {
        cb->setColour (juce::ComboBox::backgroundColourId, juce::Colours::black.withAlpha (0.25f));
        cb->setColour (juce::ComboBox::textColourId, pearl);
        cb->setColour (juce::ComboBox::outlineColourId, juce::Colours::white.withAlpha (0.4f));
        cb->setColour (juce::ComboBox::arrowColourId, pearl);
        addAndMakeVisible (*cb);
    }

    juce::Random rng (7);
    for (int i = 0; i < 70; ++i)
        sparkles.push_back ({ rng.nextFloat() * 780.0f, rng.nextFloat() * 520.0f,
                              rng.nextFloat() * 6.28f, 1.0f + rng.nextFloat() * 2.2f });

    setSize (780, 520);
    shownMode = currentMode();
    updateModeUI();
    startTimerHz (30);
}

AngelicEditor::~AngelicEditor()
{
    setLookAndFeel (nullptr);
}

int AngelicEditor::currentMode() const
{
    return juce::jlimit (0, 2, (int) (proc.apvts.getRawParameterValue ("mode")->load() + 0.5f));
}

int AngelicEditor::themeIndex() const
{
    return juce::jlimit (0, 3, (int) (proc.apvts.getRawParameterValue ("theme")->load() + 0.5f));
}

void AngelicEditor::selectMode (int newMode)
{
    // each tab has a default colour preset; keep a custom one if the user picked it
    const int* defaultTheme = kDefaultTheme;
    const int old = currentMode();
    if (themeIndex() == defaultTheme[old])
        setChoice (proc.apvts, "theme", defaultTheme[newMode]);
    setChoice (proc.apvts, "mode", newMode);
    shownMode = newMode;
    updateModeUI();
}

// 1 = Default, 2 = Midnight (dark, moody sound + Midnight colours) for the current tab
void AngelicEditor::applyPreset (int presetId)
{
    struct P { const char* id; float def, midnight; };
    static const P heaven[]   = { { "reverb", 30, 55 }, { "shimmer", 40, 15 }, { "air",   30, 10 } };
    static const P exper[]    = { { "warp",   35, 20 }, { "crush",   20, 30 }, { "robot", 25, 40 } };
    static const P melodic[]  = { { "harm",   55, 45 }, { "spread",  70, 85 }, { "drift", 25, 40 } };

    const int mode = currentMode();
    const P* set = mode == 0 ? heaven : (mode == 1 ? exper : melodic);
    const bool midnight = presetId == 2;

    for (int k = 0; k < 3; ++k)
        setParam (proc.apvts, set[k].id, midnight ? set[k].midnight : set[k].def);

    setParam  (proc.apvts, "speed",  midnight ? 35.0f : 15.0f);
    setParam  (proc.apvts, "amount", midnight ? 90.0f : 100.0f);
    setChoice (proc.apvts, "theme",  midnight ? 3 : kDefaultTheme[mode]);
}

void AngelicEditor::updateModeUI()
{
    for (int m = 0; m < 3; ++m)
    {
        for (int k = 0; k < 3; ++k)
            fx[m][k]->setVisible (m == shownMode);
        tabs[m].setToggleState (m == shownMode, juce::dontSendNotification);
    }
    repaint();
}

void AngelicEditor::applyScale()
{
    static const int maj[] = { 0, 2, 4, 5, 7, 9, 11, -1 };
    static const int min[] = { 0, 2, 3, 5, 7, 8, 10, -1 };
    static const int chr[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -1 };
    static const int pmj[] = { 0, 2, 4, 7, 9, -1 };
    static const int pmn[] = { 0, 3, 5, 7, 10, -1 };
    const int* sets[] = { maj, min, chr, pmj, pmn };

    const int key = keyBox.getSelectedId() - 1;
    const int* s = sets[juce::jlimit (0, 4, scaleBox.getSelectedId() - 1)];

    bool on[12] {};
    for (int i = 0; s[i] >= 0; ++i)
        on[(s[i] + key) % 12] = true;

    for (int pc = 0; pc < 12; ++pc)
        if (auto* p = proc.apvts.getParameter ("note" + juce::String (pc)))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (on[pc] ? 1.0f : 0.0f);
            p->endChangeGesture();
        }
}

void AngelicEditor::timerCallback()
{
    t += 0.04f;
    orb.time = t;
    formantPad.setEnabled (formantLock.getToggleState());
    formantPad.time = t;
    const int m = currentMode();      // follows host automation / preset loads
    if (m != shownMode) { shownMode = m; updateModeUI(); }
    repaint();
}

//==============================================================================
void AngelicEditor::drawLogo (juce::Graphics& g, juce::Rectangle<float> a)
{
    const float cx = a.getX() + 52.0f;
    const float rootY = a.getY() + 48.0f;
    const float pulse = 0.5f + 0.5f * std::sin (t * 4.0f);
    const float lift = std::sin (t * 3.0f) * 6.0f;   // whole-wing swing

    // 4X wings: four pairs, fanned out and flapping out of phase
    for (int wp = 0; wp < 4; ++wp)
    {
        const float scale = 1.0f - 0.13f * (float) wp;
        const float baseAng = -0.30f + 0.30f * (float) wp;
        const float ang = baseAng + std::sin (t * (3.0f + 0.5f * (float) wp) + (float) wp * 1.3f) * 0.18f;

        for (int side = 0; side < 2; ++side)
        {
            const float s = side == 0 ? -1.0f : 1.0f;
            g.saveState();
            g.addTransform (juce::AffineTransform::rotation (-s * ang, cx, rootY));

            for (int i = 0; i < 5; ++i)
            {
                const float len = (46.0f - i * 6.0f) * scale;
                const float flap = std::sin (t * 4.5f + i * 0.5f + (float) wp) * 8.0f * scale;
                juce::Path p;
                p.startNewSubPath (cx + s * 6.0f, rootY);
                p.quadraticTo (cx + s * len * 0.55f, rootY - 30.0f * scale + i * 7.0f * scale + flap,
                               cx + s * len, rootY + i * 5.0f * scale + 2.0f + lift);
                p.quadraticTo (cx + s * len * 0.5f, rootY + 9.0f + i * 5.0f * scale,
                               cx + s * 6.0f, rootY + 6.0f);
                p.closeSubPath();
                g.setColour (juce::Colours::white.withAlpha (0.08f + 0.04f * (float) (4 - i)));
                g.fillPath (p);
                g.setColour (gold.withAlpha (0.55f - 0.08f * (float) wp));
                g.strokePath (p, juce::PathStrokeType (1.0f));
            }
            g.restoreState();
        }
    }

    // glowing heart-star core
    for (int k = 3; k >= 1; --k)
    {
        g.setColour (pink.withAlpha (0.10f + 0.05f * pulse));
        g.fillEllipse (cx - 8.0f - k * 4.0f, rootY - 6.0f - k * 4.0f, 16.0f + k * 8.0f, 16.0f + k * 8.0f);
    }
    g.setColour (pearl);
    g.fillEllipse (cx - 6.0f, rootY - 4.0f, 12.0f, 12.0f);

    // 4X halos: four rings circling and tilting around each other
    for (int k = 0; k < 4; ++k)
    {
        const float ph = t * (1.6f + 0.5f * (float) k) + (float) k * 1.5708f;
        const float hw = 46.0f - 7.0f * (float) k;
        const float hx = cx + std::cos (ph) * 12.0f;
        const float hy = a.getY() + 12.0f + std::sin (ph * 1.3f) * 7.0f + (float) k * 2.0f;
        const float tilt = std::sin (t * 2.6f + (float) k) * 0.25f;
        juce::Rectangle<float> halo (hx - hw * 0.5f, hy - hw * 0.14f, hw, hw * 0.28f);

        g.saveState();
        g.addTransform (juce::AffineTransform::rotation (tilt, halo.getCentreX(), halo.getCentreY()));
        for (int j = 3; j >= 1; --j)
        {
            g.setColour (gold.withAlpha (0.07f + 0.05f * pulse));
            g.drawEllipse (halo.expanded ((float) j * 1.2f, (float) j * 0.6f), 1.2f + j * 1.6f);
        }
        g.setColour (gold.withAlpha (1.0f - 0.15f * (float) k));
        g.drawEllipse (halo, 2.5f);
        g.restoreState();
    }

    // title
    auto titleArea = juce::Rectangle<int> ((int) a.getX() + 112, (int) a.getY() + 4, 420, 44);
    auto title = juce::Font (juce::FontOptions (30.0f, juce::Font::bold));
    title.setExtraKerningFactor (0.12f);
    g.setFont (title);
    g.setColour (pink.withAlpha (0.35f));
    g.drawText ("4X ANGELIC TUNE", titleArea.translated (0, 2), juce::Justification::centredLeft);
    g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white, (float) titleArea.getY(),
                                                       gold, (float) titleArea.getBottom()));
    g.drawText ("4X ANGELIC TUNE", titleArea, juce::Justification::centredLeft);

    auto sub = juce::Font (juce::FontOptions (13.0f, juce::Font::italic));
    sub.setExtraKerningFactor (0.25f);
    g.setFont (sub);
    g.setColour (pearl.withAlpha (0.85f));
    g.drawText ("angelic euphoric pitch", titleArea.withY (titleArea.getBottom() - 2).withHeight (20),
                juce::Justification::centredLeft);
}

void AngelicEditor::paint (juce::Graphics& g)
{
    applyTheme (themeIndex());
    const auto b = getLocalBounds().toFloat();
    const auto& pal = palettes[currentTheme];

    juce::ColourGradient bg (juce::Colour (pal.top), 0.0f, 0.0f,
                             juce::Colour (pal.bottom), 0.0f, b.getBottom(), false);
    bg.addColour (0.45, juce::Colour (pal.mid1));
    bg.addColour (0.75, juce::Colour (pal.mid2));
    g.setGradientFill (bg);
    g.fillAll();

    // heavenly glow from above
    juce::ColourGradient glow (juce::Colours::white.withAlpha (0.30f), b.getWidth() * 0.3f, 0.0f,
                               juce::Colours::transparentWhite, b.getWidth() * 0.3f, 330.0f, true);
    g.setGradientFill (glow);
    g.fillAll();

    // sparkles
    for (auto& s : sparkles)
    {
        const float a = 0.25f + 0.55f * (0.5f + 0.5f * std::sin (t * 1.4f + s.phase));
        g.setColour (juce::Colours::white.withAlpha (a));
        g.fillEllipse (s.x, s.y, s.size, s.size);
    }

    drawLogo (g, { 24.0f, 10.0f, 440.0f, 80.0f });

    // knob labels
    const int mode = shownMode < 0 ? currentMode() : shownMode;
    static const char* labels[3][3] = { { "REVERB", "SHIMMER", "AIR" },
                                        { "WARP",   "CRUSH",   "ROBOT" },
                                        { "4X TUNE", "SPREAD", "DRIFT" } };
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.setColour (pearl);
    g.drawText ("PITCH",  pitchSlider.getX(),  110, pitchSlider.getWidth(),  18, juce::Justification::centred);
    g.drawText ("SPEED",  speedSlider.getX(),  110, speedSlider.getWidth(),  18, juce::Justification::centred);
    g.drawText ("AMOUNT", amountSlider.getX(), 110, amountSlider.getWidth(), 18, juce::Justification::centred);
    g.setColour (gold);
    for (int k = 0; k < 3; ++k)
        g.drawText (labels[mode][k], fx[mode][k]->getX(), 110, fx[mode][k]->getWidth(), 18,
                    juce::Justification::centred);

    g.setColour (pearl);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText ("COLOUR",      546, 16, 80, 14, juce::Justification::centredLeft);
    g.drawText ("TAB PRESET",  24, 283, 120, 14, juce::Justification::centredLeft);
    g.drawText ("KEY / SCALE", keyBox.getX(), keyBox.getY() - 16, 190, 14, juce::Justification::centredLeft);
    g.drawText ("TUNING (A)",  refSlider.getX(), refSlider.getY() - 14, 120, 14, juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.setColour (gold);
    g.drawText ("FORMANT PAD", formantPad.getX(), formantPad.getY() - 18, formantPad.getWidth(), 16, juce::Justification::centred);
}

void AngelicEditor::resized()
{
    themeBox.setBounds (634, 12, 122, 24);
    keyBox.setBounds   (546, 60, 80, 24);
    scaleBox.setBounds (634, 60, 122, 24);

    for (int i = 0; i < 3; ++i)
        tabs[i].setBounds (248 + i * 169, 84, 164, 24);

    const int kx = 248, kw = 84, kh = 140, ky = 128;
    pitchSlider.setBounds  (kx,           ky, kw, kh);
    speedSlider.setBounds  (kx + kw,      ky, kw, kh);
    amountSlider.setBounds (kx + 2 * kw,  ky, kw, kh);
    for (int m = 0; m < 3; ++m)
        for (int k = 0; k < 3; ++k)
            fx[m][k]->setBounds (kx + (3 + k) * kw, ky, kw, kh);

    orb.setBounds        (24, 122, 210, 156);
    presetBox.setBounds  (24, 298, 210, 26);
    formantPad.setBounds    (kx, 292, 150, 108);
    formantLock.setBounds   (kx + 166, 300, 130, 28);
    stabButton.setBounds    (kx + 166, 336, 130, 28);
    refSlider.setBounds     (kx + 308, 322, 200, 26);
    piano.setBounds         (24, 408, 732, 100);
}
