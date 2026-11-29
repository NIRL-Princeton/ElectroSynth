#include "Smexoscope.h"
#include <cmath>
#include <limits>

Smexoscope::Smexoscope()
{
    // Zero out the readings.
    for (size_t j = 0; j < peaks.size(); ++j) {
        juce::Point<int> tmp;
        tmp.x = int(j / 2);  // store every x-position twice
        tmp.y = OSC_CENTER;
        peaks[j] = tmp;
        copy[j] = tmp;
        if (j % 2 == 1) {
            const size_t pixel = j / 2;
            const auto packed = packPeakPair(OSC_CENTER, OSC_CENTER);
            publishedPeaks[pixel].store(packed, std::memory_order_relaxed);
            publishedCopy[pixel].store(packed, std::memory_order_relaxed);
        }
    }

    // Default parameter values.
    setParameter(kTriggerSpeed, 0.5f);
    setParameter(kTriggerType, 0.26f);
    setParameter(kTriggerLevel, 0.5f);
    setParameter(kTriggerLimit, 0.9f);
    setParameter(kTimeWindow, 0.4f);
    setParameter(kAmpWindow, 0.5f);
    setParameter(kSyncDraw, 0.0f);
    setParameter(kChannel, 0.0f);
    setParameter(kFreeze, 0.0f);
    setParameter(kDCKill, 0.0f);
}

void Smexoscope::setParameter(int paramIndex, float value)
{
    SAVE[paramIndex] = value;
}

float Smexoscope::getParameter(int paramIndex) const
{
    return SAVE[paramIndex];
}

void Smexoscope::prepareToPlay(double newSampleRate)
{
    sampleRate = newSampleRate;

    // Filter coefficient for the DC killer.
    R = 1.0 - 250.0 / sampleRate;

    reset();
}

void Smexoscope::reset()
{
    index = 0;
    counter = 1.0;
    max = -std::numeric_limits<float>::max();
    min = std::numeric_limits<float>::max();
    previousSample = 0.0f;
    triggerPhase = 0.0f;
    triggerLimitPhase = 0;
    dcKill = dcFilterTemp = 0.0;
}

void Smexoscope::process(juce::AudioBuffer<float>& buffer)
{
    // In freeze mode, don't process any incoming data.
    if (SAVE[kFreeze] > 0.5) {
        reset();
        return;
    }

    // Read from left or right channel?
    float* samples;
    if (buffer.getNumChannels() > 1) {
        samples = (SAVE[kChannel] > 0.5) ? buffer.getWritePointer(1) : buffer.getWritePointer(0);
    } else {
        samples = buffer.getWritePointer(0);
    }

    const int sampleFrames = buffer.getNumSamples();

    // Linear amplification factor between 0.001 (= -60 dB) and 1000 (+60 dB).
    // Default value is 1.0 = 0 dB gain. Same formula as for the AMP knob text
    // in the editor window.
    const float gain = 1.0f;

    // Linear level value between -1.0f and 1.0f.
    const float triggerLevel = SAVE[kTriggerLevel] * 2.0f - 1.0f;

    // Convert the 0-1 float into one of the kTriggerXXX enum values.
    const int triggerType = int(SAVE[kTriggerType] * float(kNumTriggerTypes) + 0.0001f);

    // This is a number of samples between 1 and 10000.
    const int triggerLimit = int(std::pow(10.0, SAVE[kTriggerLimit] * 4.0));

    // Increment for the phase of the oscillator for the Internal trigger mode.
    // Normally the increment is freq/sample rate. This is why the TRIG SPEED
    // knob multiplies this same value by the sample rate to show the frequency.
    // Might have been easier to make the parameter the frequency and divide by
    // the sample rate here instead, making the knob independent of sample rate.
    const double triggerSpeed = std::pow(10.0, SAVE[kTriggerSpeed] * 2.5 - 5.0);

    // Number of pixels per sample. Same formula as for the TIME knob text.
    // If the TIME knob is at 30% or higher, `counterSpeed` will be less than
    // 1.0 and a single pixel describes multiple samples. In that case, we do
    // not store individual sample readings but the max/min over that range.
    const double counterSpeed = std::pow(10.0, 1.5 - SAVE[kTimeWindow] * 5.0);

    const bool dcOn = SAVE[kDCKill] > 0.5f;

    for (int i = 0; i < sampleFrames; i++) {
        // DC filter. This is a simple high pass filter.
        dcKill = samples[i] - dcFilterTemp + R * dcKill;
        dcFilterTemp = samples[i];

        // Handle denormals. We don't actually need to do this manually here
        // because juce::ScopedNoDenormals will do it automatically.
        if (std::abs(dcKill) < 1e-10f) {
            dcKill = 0.0f;
        }

        // Use the raw input sample if DC killer is turned off.
        float sample = dcOn ? float(dcKill) : samples[i];

        // Apply gain from the AMP knob. Clip to [-1, 1].
        sample = juce::jlimit(-1.0f, 1.0f, sample * gain);

        // Was the trigger hit?
        bool trigger = false;
        switch (triggerType) {
            case kTriggerFree:
                // Trigger when we've run out of the screen area :-)
                if (index >= OSC_WIDTH) {
                    trigger = true;
                }
                break;
            case kTriggerRising:
                // Trigger on a rising edge.
                if ((sample >= triggerLevel) && (previousSample < triggerLevel)) {
                    trigger = true;
                }
                break;
            case kTriggerFalling:
                // Trigger on a falling edge.
                if ((sample <= triggerLevel) && (previousSample > triggerLevel)) {
                    trigger = true;
                }
                break;
            case kTriggerInternal:
                // Internal oscillator, nothing fancy.
                triggerPhase += triggerSpeed;
                if (triggerPhase >= 1.0) {
                    triggerPhase -= 1.0;
                    trigger = true;
                }
                break;
        }
        
        // If there's a retrigger, but too fast, kill it. The trigger limit
        // value is determined by the RETRIGGER THRES knob and is expressed
        // as a number of samples. Only in Rising/Falling modes.
        triggerLimitPhase++;
        if (trigger && triggerLimitPhase < triggerLimit && triggerType != kTriggerFree && triggerType != kTriggerInternal) {
            trigger = false;
        }

        // trying to make it so that if the trigger limit is reached, it will trigger (even if no zero crossing was detected)
        //intended to avoid the case where silence doesn't trigger and it leaves it stale data showing
        //5000 is pretty arbitrary, but it works, at least at 48000k sample rate.

        if (triggerLimitPhase >= 5000) {
            trigger = true;
        }

        if (trigger) {
            // Zero out the remainder of the peaks array.
            for (size_t j = index * 2; j < peaks.size(); j += 2) {
                peaks[j].y = peaks[j + 1].y = OSC_CENTER;
                publishedPeaks[j / 2].store(packPeakPair(OSC_CENTER, OSC_CENTER),
                                             std::memory_order_relaxed);
            }

            // Copy to a buffer for synced drawing.
            for (size_t j = 0; j < peaks.size(); ++j) {
                copy[j].y = peaks[j].y;
            }
            for (size_t pixel = 0; pixel < OSC_WIDTH; ++pixel) {
                publishedCopy[pixel].store(packPeakPair(copy[pixel * 2].y, copy[pixel * 2 + 1].y),
                                            std::memory_order_relaxed);
            }

            // Reset everything.
            index = 0;
            counter = 1.0;
            max = -std::numeric_limits<float>::max();
            min = std::numeric_limits<float>::max();
            triggerLimitPhase = 0;
        }

        // Keep track of the largest and smallest sample seen since last
        // writing to the peaks array. Note that `max` and `min` are always
        // in the range [-1, 1] because we clipped the sample value earlier.
        if (sample > max) {
            max = sample;
            lastIsMax = true;
        }
        if (sample < min) {
            min = sample;
            lastIsMax = false;
        }

        // The counter is used to sample the signal at a lower rate. Every X
        // samples we'll write a new value into the peaks array. This speed is
        // determined by the TIME knob.
        counter += counterSpeed;

        // Need to store a new reading?
        if (counter >= 1.0) {
            // For certain trigger modes, there may be more readings between
            // two successive triggers than fit on the screen, so don't store
            // more peaks than can fit.
            if (index < OSC_WIDTH) {
                // Scale to the height of the oscilloscope. A larger sample
                // value has a smaller y-coordinate. Negative sample values
                // have the largest y-position. The original comment said,
                // "scale here, better than in the graphics thread :-)" but
                // to me doing it in the graphics thread makes more sense...
                int max_Y = int(OSC_CENTER - max * OSC_CENTER);
                int min_Y = int(OSC_CENTER - min * OSC_CENTER);

                // Store both the min and max sample value that we've seen over
                // the last N samples. We will draw a vertical line between
                // these two values. That's why we store 2 points per sample.
                // Thanks to David @ Plogue for this interesting hint!
                // Might have been easier to create a struct with an y1 & y2
                // value instead of using a juce::Point.
                peaks[index*2    ].y = lastIsMax ? min_Y : max_Y;
                peaks[index*2 + 1].y = lastIsMax ? max_Y : min_Y;
                publishedPeaks[index].store(
                    packPeakPair(peaks[index * 2].y, peaks[index * 2 + 1].y),
                    std::memory_order_relaxed);

                index++;
            }
            
            max = -std::numeric_limits<float>::max();
            min = std::numeric_limits<float>::max();
            counter -= 1.0;
        }

        // Store the previous sample for edge triggers.
        previousSample = sample;
    }
}
