#include "PluginProcessor.h"
#include "PluginEditor.h"

static const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

AngelicProcessor::AngelicProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pSpeed   = apvts.getRawParameterValue ("speed");
    pAmount  = apvts.getRawParameterValue ("amount");
    pStab    = apvts.getRawParameterValue ("stab");
    pDW      = apvts.getRawParameterValue ("dwidth");
    pDM      = apvts.getRawParameterValue ("dmix");
    pRef     = apvts.getRawParameterValue ("refA");
    pMode    = apvts.getRawParameterValue ("mode");
    pReverb  = apvts.getRawParameterValue ("reverb");
    pShimmer = apvts.getRawParameterValue ("shimmer");
    pAir     = apvts.getRawParameterValue ("air");
    pWarp    = apvts.getRawParameterValue ("warp");
    pCrush   = apvts.getRawParameterValue ("crush");
    pRobot   = apvts.getRawParameterValue ("robot");
    pHarm    = apvts.getRawParameterValue ("harm");
    pSpread  = apvts.getRawParameterValue ("spread");
    pDrift   = apvts.getRawParameterValue ("drift");
    pPitch   = apvts.getRawParameterValue ("pitch");
    pFormant = apvts.getRawParameterValue ("formant");
    pFormLock = apvts.getRawParameterValue ("formlock");
    pTilt    = apvts.getRawParameterValue ("tilt");
    for (int i = 0; i < 12; ++i)
        pNote[i] = apvts.getRawParameterValue ("note" + juce::String (i));
}

juce::AudioProcessorValueTreeState::ParameterLayout AngelicProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto pct = [&layout] (const char* id, const char* name, float def)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
            NormalisableRange<float> (0.0f, 100.0f, 0.1f), def,
            AudioParameterFloatAttributes().withLabel ("%")));
    };

    // Tabs + colour preset
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode",
        StringArray { "Heaven", "Experimental", "Melodic" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "theme", 1 }, "Colour",
        StringArray { "Heaven", "Melodic", "Experimental", "Midnight" }, 0));

    // Core tuner
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "speed", 1 }, "Speed",
        NormalisableRange<float> (0.0f, 200.0f, 0.1f, 0.4f), 15.0f,
        AudioParameterFloatAttributes().withLabel ("ms")));
    pct ("amount", "Amount", 100.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "pitch", 1 }, "Pitch",
        NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("st")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "formant", 1 }, "Formant",
        NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("st")));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "formlock", 1 }, "Formant Lock", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "tilt", 1 }, "Tilt",
        NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "stab", 1 }, "Stabilizer", true));
    pct ("dwidth", "Doubler Width", 60.0f);
    pct ("dmix",   "Doubler Mix",   0.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "refA", 1 }, "Reference A",
        NormalisableRange<float> (430.0f, 450.0f, 0.1f), 440.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")));

    // Heaven tab
    pct ("reverb",  "Heaven Reverb",  30.0f);
    pct ("shimmer", "Heaven Shimmer", 40.0f);
    pct ("air",     "Heaven Air",     30.0f);
    // Experimental tab
    pct ("warp",  "Experimental Warp",  35.0f);
    pct ("crush", "Experimental Crush", 20.0f);
    pct ("robot", "Experimental Robot", 25.0f);
    // Melodic tab
    pct ("harm",   "Melodic 4X Tune", 55.0f);
    pct ("spread", "Melodic Spread",  70.0f);
    pct ("drift",  "Melodic Drift",   25.0f);

    const bool cMajor[12] = { true, false, true, false, true, true, false, true, false, true, false, true };
    for (int i = 0; i < 12; ++i)
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { "note" + String (i), 1 },
                                                          String ("Note ") + noteNames[i], cMajor[i]));
    return layout;
}

void AngelicProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    det.sr = sampleRate;
    det.reset();
    shMain[0].reset(); shMain[1].reset();
    shV1.reset (0.25f);
    shV2.reset (0.75f);
    shShim.reset();
    psola.reset();
    periodTarget = periodSm = psolaGain = 0.0f;
    lastLock = false;
    for (int v = 0; v < 4; ++v) { shH[v].reset ((float) v * 0.25f); hRatio[v] = hTarget[v] = 1.0f; }
    hGain = hGainTarget = 0.0f;
    airF[0].reset(); airF[1].reset();
    for (int ch = 0; ch < 2; ++ch) { tiltLo[ch].reset(); tiltHi[ch].reset(); }
    lfoPhase = ringPhase = 0.0f;
    held[0] = held[1] = 0.0f;
    crushCnt = 0;
    lastMode = -1;

    reverb.setSampleRate (sampleRate);
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.88f; rp.damping = 0.25f; rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;  rp.width = 1.0f;    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.reset();
    revBuf.setSize (2, samplesPerBlock);

    ratio = targetRatio = 1.0f;
    currentNote = -1;
    hop = unvoiced = 0;
    setLatencySamples ((int) (PitchShifter::grain * 0.5f));
}

bool AngelicProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

// Move `steps` allowed scale notes up (or down) from `start`.
int AngelicProcessor::stepNote (int start, int steps) const
{
    const int dir = steps >= 0 ? 1 : -1;
    int n = start, count = 0;
    while (count < std::abs (steps) && std::abs (n - start) < 24)
    {
        n += dir;
        if (pNote[((n % 12) + 12) % 12]->load() > 0.5f)
            ++count;
    }
    return n;
}

void AngelicProcessor::analyse()
{
    const float f = det.detect();

    if (f > 0.0f)
    {
        unvoiced = 0;
        const float midi = 69.0f + 12.0f * std::log2 (f / pRef->load());
        detectedMidi.store (midi);
        periodTarget = (float) (sr / f);

        auto enabled = [this] (int note) {
            return pNote[((note % 12) + 12) % 12]->load() > 0.5f;
        };

        const int base = (int) std::round (midi);
        int best = -1;
        float bestDist = 1.0e9f;
        for (int cand = base - 6; cand <= base + 6; ++cand)
        {
            if (! enabled (cand)) continue;
            const float dist = std::abs (midi - (float) cand);
            if (dist < bestDist) { bestDist = dist; best = cand; }
        }

        if (best < 0)
        {
            currentNote = -1;
            targetRatio = 1.0f;
            hGainTarget = 0.0f;
            targetMidi.store (-1.0f);
            return;
        }

        const bool stab = pStab->load() > 0.5f;
        if (! (stab && currentNote >= 0 && enabled (currentNote)
               && std::abs (midi - (float) currentNote) < 0.75f))
            currentNote = best;

        const float amount = pAmount->load() * 0.01f;
        const float corrected = midi + amount * ((float) currentNote - midi);
        targetRatio = std::pow (2.0f, (corrected - midi) / 12.0f);
        targetMidi.store ((float) currentNote);

        // Melodic harmonies: scale-aware steps above/below + an octave up
        const int notes[4] = { stepNote (currentNote, 2), stepNote (currentNote, 4),
                               stepNote (currentNote, -3), currentNote + 12 };
        for (int v = 0; v < 4; ++v)
            hTarget[v] = std::pow (2.0f, ((float) notes[v] - midi) / 12.0f);
        hGainTarget = 1.0f;
    }
    else if (++unvoiced > 4)
    {
        periodTarget = 0.0f;
        targetRatio = 1.0f;
        currentNote = -1;
        hGainTarget = 0.0f;
        detectedMidi.store (-1.0f);
        targetMidi.store (-1.0f);
    }
}

void AngelicProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    if (numCh == 0) return;

    const int mode = juce::jlimit (0, 2, (int) (pMode->load() + 0.5f));
    if (mode != lastMode)
    {
        lastMode = mode;
        airF[0].reset(); airF[1].reset();
        reverb.reset();
        shShim.reset();
        for (auto& s : shH) s.reset();
        held[0] = held[1] = 0.0f;
    }

    const float pitchMul = std::exp2 (pPitch->load() / 12.0f);
    const bool lock = pFormLock->load() > 0.5f;
    const float formantRatio = std::min (2.0f, std::max (0.5f, std::exp2 (pFormant->load() / 12.0f)));
    if (lock != lastLock)
    {
        lastLock = lock;
        psola.reset();
        psolaGain = 0.0f;
        periodSm = 0.0f;
    }
    const float twoPi = juce::MathConstants<float>::twoPi;
    const float invSr = 1.0f / (float) sr;

    const float speedMs = pSpeed->load();
    const float alpha = speedMs <= 0.5f ? 1.0f
                                        : 1.0f - std::exp (-1.0f / (0.001f * speedMs * (float) sr));
    const float dw = pDW->load() * 0.01f;
    const float dm = pDM->load() * 0.01f * 0.8f;
    const float up = 1.00813f, down = 0.99194f; // +/- 14 cents

    // Experimental
    const float warp  = pWarp->load()  * 0.01f;
    const float robot = pRobot->load() * 0.01f;
    const float crush = pCrush->load() * 0.01f;
    const bool crushOn = crush > 0.01f;
    const int crushN = 1 + (int) (crush * crush * 24.0f);
    const float levels = std::pow (2.0f, 15.0f - 11.0f * crush);

    // Melodic
    const float harm = pHarm->load() * 0.01f;
    const float spread = pSpread->load() * 0.01f;
    const float driftCents = pDrift->load() * 0.01f * 30.0f;
    const float dmul[4] = { 1.0f, -1.0f, 0.6f, -0.6f };
    float detuneMul[4], gl[4], gr[4];
    for (int v = 0; v < 4; ++v)
    {
        detuneMul[v] = std::exp2 (dmul[v] * driftCents / 1200.0f);
        const float pan = (((float) v - 1.5f) / 1.5f) * spread;
        const float ang = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        gl[v] = std::cos (ang);
        gr[v] = std::sin (ang);
    }
    const bool harmOn = mode == 2 && harm > 0.001f;

    for (int i = 0; i < n; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
            mono += buffer.getReadPointer (ch)[i];
        mono /= (float) numCh;

        det.push (mono);
        if (++hop >= 512) { hop = 0; analyse(); }

        ratio += alpha * (targetRatio - ratio);
        float r = ratio * pitchMul;

        float ringVal = 0.0f;
        bool crushTick = false;
        if (mode == 1)
        {
            lfoPhase += twoPi * (1.5f + 6.0f * warp) * invSr;
            if (lfoPhase > twoPi) lfoPhase -= twoPi;
            r *= std::exp2 (0.15f * warp * std::sin (lfoPhase));

            ringPhase += twoPi * (100.0f + 500.0f * robot) * invSr;
            if (ringPhase > twoPi) ringPhase -= twoPi;
            ringVal = std::sin (ringPhase);

            if (++crushCnt >= crushN) { crushCnt = 0; crushTick = true; }
        }

        // Formant Lock: PSOLA voice with independent formants (voiced only)
        float ps = 0.0f;
        if (lock)
        {
            const bool voicedNow = periodTarget > 0.0f;
            if (periodSm <= 0.0f || std::abs (periodTarget - periodSm) > 0.1f * periodSm)
                periodSm = periodTarget;
            else
                periodSm += 0.002f * (periodTarget - periodSm);
            ps = psola.process (mono, voicedNow ? periodSm : 0.0f, r, formantRatio);
            psolaGain += 0.005f * ((voicedNow ? 1.0f : 0.0f) - psolaGain);
        }

        // Doubler (all modes)
        float v1 = 0.0f, v2 = 0.0f;
        if (dm > 0.0001f)
        {
            v1 = shV1.process (mono, r * up);
            v2 = shV2.process (mono, r * down);
        }
        const float vl = v1 * (0.5f + 0.5f * dw) + v2 * (0.5f - 0.5f * dw);
        const float vr = v2 * (0.5f + 0.5f * dw) + v1 * (0.5f - 0.5f * dw);

        // Melodic harmony stack
        float hl = 0.0f, hrr = 0.0f;
        if (harmOn)
        {
            hGain += 0.0015f * (hGainTarget - hGain);
            for (int v = 0; v < 4; ++v)
            {
                hRatio[v] += alpha * (hTarget[v] * detuneMul[v] - hRatio[v]);
                const float hv = shH[v].process (mono, hRatio[v] * pitchMul);
                hl  += gl[v] * hv;
                hrr += gr[v] * hv;
            }
            const float sc = harm * hGain * 0.35f;
            hl *= sc; hrr *= sc;
        }

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            float m = shMain[ch].process (data[i], r);
            if (lock) m = psolaGain * ps + (1.0f - psolaGain) * m;
            const float v = numCh == 1 ? 0.5f * (vl + vr) : (ch == 0 ? vl : vr);
            float out = m + dm * v;

            if (harmOn)
                out += numCh == 1 ? 0.5f * (hl + hrr) : (ch == 0 ? hl : hrr);

            if (mode == 1)
            {
                if (robot > 0.001f)
                    out = out * (1.0f - robot) + out * ringVal * robot;
                if (crushOn)
                {
                    if (crushTick)
                        held[ch] = std::floor (out * levels + 0.5f) / levels;
                    out = held[ch];
                }
            }
            data[i] = out;
        }
    }

    // Heaven: air + reverb with an octave-up shimmer fed into it
    if (mode == 0)
    {
        const float air = pAir->load() * 0.01f;
        const auto airCoeffs = juce::IIRCoefficients::makeHighShelf (sr, 8000.0, 0.7, 1.0f + 2.5f * air);
        for (int ch = 0; ch < numCh; ++ch)
        {
            airF[ch].setCoefficients (airCoeffs);
            airF[ch].processSamples (buffer.getWritePointer (ch), n);
        }

        const float rev = pReverb->load() * 0.01f;
        if (rev > 0.001f)
        {
            const float shim = pShimmer->load() * 0.01f * 0.5f;
            revBuf.setSize (2, n, false, false, true);

            for (int i = 0; i < n; ++i)
            {
                float mono = 0.0f;
                for (int ch = 0; ch < numCh; ++ch)
                    mono += buffer.getReadPointer (ch)[i];
                mono /= (float) numCh;

                const float s = shShim.process (mono, 2.0f) * shim;
                for (int ch = 0; ch < 2; ++ch)
                    revBuf.setSample (ch, i, buffer.getSample (juce::jmin (ch, numCh - 1), i) + s);
            }

            reverb.processStereo (revBuf.getWritePointer (0), revBuf.getWritePointer (1), n);

            for (int ch = 0; ch < numCh; ++ch)
                buffer.addFrom (ch, 0, revBuf, ch, 0, n, rev * 0.35f);
        }
    }
    // Tilt (Formant Pad): dark <-> bright, pivot around 800 Hz
    if (lock)
    {
        const float t = pTilt->load() * 0.01f;
        if (std::abs (t) > 0.001f)
        {
            const double gH = std::pow (10.0, 9.0 * (double) t / 20.0);
            const auto lo = juce::IIRCoefficients::makeLowShelf  (sr, 800.0, 0.7, (float) (1.0 / gH));
            const auto hi = juce::IIRCoefficients::makeHighShelf (sr, 800.0, 0.7, (float) gH);
            for (int ch = 0; ch < numCh; ++ch)
            {
                tiltLo[ch].setCoefficients (lo);
                tiltHi[ch].setCoefficients (hi);
                tiltLo[ch].processSamples (buffer.getWritePointer (ch), n);
                tiltHi[ch].processSamples (buffer.getWritePointer (ch), n);
            }
        }
    }
}

juce::AudioProcessorEditor* AngelicProcessor::createEditor()
{
    return new AngelicEditor (*this);
}

void AngelicProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AngelicProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AngelicProcessor();
}
