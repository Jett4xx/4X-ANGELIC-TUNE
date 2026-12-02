#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace Angel
{
    inline juce::Colour gold     { 0xffffe29a };
    inline juce::Colour pearl    { 0xfffdf6ff };
    inline juce::Colour lavender { 0xffb9a4ff };
    inline juce::Colour pink     { 0xffff9fd0 };
    inline juce::Colour deep     { 0xff2a1b5e };

    // Colour presets (index matches the "theme" parameter)
    struct Palette { const char* name; juce::uint32 top, mid1, mid2, bottom, accent, gold, lav; };

    inline const Palette palettes[4] = {
        { "Heaven",       0xff1b2f6b, 0xff4f86d8, 0xffa9d3ff, 0xffeaf5ff, 0xffbfe3ff, 0xffffeeb0, 0xff9cc4ff },
        { "Melodic",      0xff2a1b5e, 0xff7a5cd0, 0xffd9a5f0, 0xffffb3d9, 0xffff9fd0, 0xffffe29a, 0xffb9a4ff },
        { "Experimental", 0xff0a0a1f, 0xff3b0f6e, 0xff0f8f9e, 0xff12c2a8, 0xffff3df2, 0xff39ffd0, 0xff7a5cff },
        { "Midnight",     0xff0b1020, 0xff25305e, 0xff5a6aa8, 0xffb8c0e8, 0xffc8d0ff, 0xffe8ecff, 0xff8e9bdc }
    };

    inline int currentTheme = 0;

    inline void applyTheme (int i)
    {
        currentTheme = juce::jlimit (0, 3, i);
        const auto& p = palettes[currentTheme];
        pink = juce::Colour (p.accent);
        gold = juce::Colour (p.gold);
        lavender = juce::Colour (p.lav);
        deep = juce::Colour (p.top);
    }
}

class AngelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

class PianoKeys : public juce::Component
{
public:
    explicit PianoKeys (AngelicProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    int pcAt (juce::Point<float>) const;
    void drawKey (juce::Graphics&, juce::Rectangle<float>, int pc, bool black);
    AngelicProcessor& proc;
};

class DoublerOrb : public juce::Component
{
public:
    explicit DoublerOrb (AngelicProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override;
    float time = 0.0f;
private:
    void setFrom (juce::Point<float>);
    AngelicProcessor& proc;
};

// XY pad: left-right = Tilt (dark <-> bright), up-down = Formant shift (semitones).
class FormantPad : public juce::Component
{
public:
    explicit FormantPad (AngelicProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    float time = 0.0f;
private:
    juce::Rectangle<float> padArea() const;
    void setFrom (juce::Point<float>);
    void setBoth (float tiltNorm, float formantNorm);
    AngelicProcessor& proc;
};

class AngelicEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AngelicEditor (AngelicProcessor&);
    ~AngelicEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyScale();
    void selectMode (int newMode);
    void applyPreset (int presetId);
    void updateModeUI();
    int currentMode() const;
    int themeIndex() const;
    void drawLogo (juce::Graphics&, juce::Rectangle<float> area);

    AngelicProcessor& proc;
    AngelLookAndFeel lnf;

    PianoKeys piano;
    DoublerOrb orb;
    FormantPad formantPad;

    juce::Slider pitchSlider, speedSlider, amountSlider, refSlider;
    // Heaven tab
    juce::Slider reverbSlider, shimmerSlider, airSlider;
    // Experimental tab
    juce::Slider warpSlider, crushSlider, robotSlider;
    // Melodic tab
    juce::Slider harmSlider, spreadSlider, driftSlider;
    juce::Slider* fx[3][3] {};   // [mode][knob]

    juce::TextButton tabs[3];
    juce::ToggleButton stabButton { "Note Stabilizer" }, formantLock { "Formant Lock" };
    juce::ComboBox keyBox, scaleBox, themeBox, presetBox;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    SA speedAtt, amountAtt, refAtt, reverbAtt, shimmerAtt, airAtt,
       warpAtt, crushAtt, robotAtt, harmAtt, spreadAtt, driftAtt, pitchAtt;
    juce::AudioProcessorValueTreeState::ButtonAttachment stabAtt, lockAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> themeAtt;

    int shownMode = -1;

    struct Sparkle { float x, y, phase, size; };
    std::vector<Sparkle> sparkles;
    float t = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AngelicEditor)
};
