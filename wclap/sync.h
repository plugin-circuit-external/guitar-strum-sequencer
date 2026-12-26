/*
    What the engine (module.wasm) tells the editor (ui.wasm) beside parameters and states. Both sides hold a complete
    GuitarStrumSequencerProcessor. The editor's never plays: it is what the editor edits and shows.

        status   module -> UI   Status, when it has changed

    Everything here runs on the main thread.
*/

#pragma once

#include "PluginProcessor.h"

#include <wclap_juce/protocol.h>

#include <cstring>

/** What the editor shows of the playing engine: the step, and the chord on the fretboard. */
struct Status
{
    int32_t step, hasVoicing;
    int32_t pitches[GuitarVoicer::NUM_STRINGS], frets[GuitarVoicer::NUM_STRINGS];
};

constexpr uint8_t kStatus = juce::webclap::protocol::firstPluginType;

/** A friend of the processor: it has no setters for the voicing. */
struct WebDisplay
{
    static Status read (const GuitarStrumSequencerProcessor& p)
    {
        Status s {};
        s.step = p.currentStepForUI.load();
        s.hasVoicing = p.isVoicingForUIValid() ? 1 : 0;
        const auto voicing = p.getVoicingForUI().voicing;
        for (size_t i = 0; i < voicing.size(); ++i)
        {
            s.pitches[i] = voicing[i].pitch;
            s.frets[i] = voicing[i].fret;
        }
        return s;
    }

    static void show (GuitarStrumSequencerProcessor& p, const Status& s)
    {
        p.currentStepForUI.store (juce::jlimit (-1, StepSequencer::STEP_COUNT - 1, (int) s.step));
        for (size_t i = 0; i < GuitarVoicer::NUM_STRINGS; ++i)
            p.currentVoicingForUI.voicing[i] = { s.pitches[i], juce::jlimit (-1, 24, (int) s.frets[i]) };
        p.voicingForUIValid.store (s.hasVoicing != 0);
    }
};
