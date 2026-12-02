#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PitchEngine.h"

// Modes (tabs): 0 = Heaven, 1 = Experimental, 2 = Melodic
class AngelicProcessor : public juce::AudioProcessor
{
public:
    AngelicProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "4X ANGELIC TUNE"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // For the UI (MIDI note numbers, -1 = none)
    std::atomic<float> detectedMidi { -1.0f };
    std::atomic<float> targetMidi   { -1.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void analyse();
    int stepNote (int start, int steps) const;

    PitchDetector det;
    PitchShifter shMain[2], shV1, shV2, shShim, shH[4];
    PsolaVoice psola;
    juce::Reverb reverb;
    juce::IIRFilter airF[2], tiltLo[2], tiltHi[2];
    juce::AudioBuffer<float> revBuf;

    float ratio = 1.0f, targetRatio = 1.0f;
    float hRatio[4] { 1, 1, 1, 1 }, hTarget[4] { 1, 1, 1, 1 };
    float hGain = 0.0f, hGainTarget = 0.0f;
    float lfoPhase = 0.0f, ringPhase = 0.0f, held[2] { 0.0f, 0.0f };
    float periodTarget = 0.0f, periodSm = 0.0f, psolaGain = 0.0f;
    bool lastLock = false;
    int crushCnt = 0, lastMode = -1;
    int hop = 0, unvoiced = 0, currentNote = -1;
    double sr = 44100.0;

    std::atomic<float> *pSpeed = nullptr, *pAmount = nullptr, *pStab = nullptr,
                       *pDW = nullptr, *pDM = nullptr, *pRef = nullptr, *pMode = nullptr,
                       *pReverb = nullptr, *pShimmer = nullptr, *pAir = nullptr,
                       *pWarp = nullptr, *pCrush = nullptr, *pRobot = nullptr,
                       *pHarm = nullptr, *pSpread = nullptr, *pDrift = nullptr, *pPitch = nullptr,
                       *pFormant = nullptr, *pFormLock = nullptr, *pTilt = nullptr;
    std::atomic<float>* pNote[12] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AngelicProcessor)
};
