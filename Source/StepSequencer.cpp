#include "StepSequencer.h"
#include <cmath>

StepSequencer::StepSequencer()
{
    events.reserve (MAX_STEPS_PER_BLOCK);
    reset();
}

void StepSequencer::setStepVelocity (int step, float velocity)
{
    if (step >= 0 && step < STEP_COUNT)
        stepVelocities[static_cast<size_t> (step)] = velocity;
}

float StepSequencer::getStepVelocity (int step) const
{
    if (step >= 0 && step < STEP_COUNT)
        return stepVelocities[static_cast<size_t> (step)];
    return 0.0f;
}

double StepSequencer::getStepDuration (int subdivisionIndex)
{
    return (subdivisionIndex == 0) ? SUBDIV_8TH : SUBDIV_16TH;
}

double StepSequencer::quantizeToStep (double beat, double stepDuration)
{
    // Use floor to land on the step boundary at-or-just-before the beat.
    // Small epsilon handles floating-point imprecision at exact boundaries
    // (e.g. beat -0.0000001 should resolve to 0.0, not -stepDuration).
    double result = std::floor ((beat + 1e-6) / stepDuration) * stepDuration;

    // If we're past the midpoint of a step, the current step was already
    // handled — target the next boundary instead.
    if (beat - result > stepDuration * 0.5)
        result += stepDuration;

    return result;
}

int StepSequencer::calculateStepIndex (double beat, double stepDuration)
{
    double patternLength = STEP_COUNT * stepDuration;
    double pos = std::fmod (beat, patternLength);
    if (pos < 0.0) pos += patternLength;
    return static_cast<int> (std::floor (pos / stepDuration)) % STEP_COUNT;
}

const std::vector<StepSequencer::StepEvent>& StepSequencer::processBlock (
    double blockStartBeat,
    double blockEndBeat,
    bool isPlaying,
    bool isCycling,
    double cycleStart,
    double cycleEnd,
    int subdivisionIndex)
{
    events.clear();

    if (! isPlaying)
    {
        previousBlockEnd = noBeat;
        return events;
    }

    double stepDuration = getStepDuration (subdivisionIndex);

    // Detect transport jump (user seek, etc.) and reinitialize if needed.
    bool needsReinit = (nextStepBeat <= noBeat);

    // Backward jump, also the wrap of a cycle: the next step would only come
    // when the song gets past the point it has left.
    if (! needsReinit && previousBlockEnd > noBeat
        && blockStartBeat < previousBlockEnd - 0.05
        && blockStartBeat < previousBlockStart) // not for a host without a position: it stays at 0
        needsReinit = true;

    // Forward jump: nextStepBeat is far behind the current position
    if (! needsReinit && nextStepBeat < blockStartBeat - stepDuration)
        needsReinit = true;

    // nextStepBeat way ahead (shouldn't happen, but guard)
    if (! needsReinit && nextStepBeat > blockEndBeat + stepDuration * STEP_COUNT)
        needsReinit = true;

    previousBlockStart = blockStartBeat;
    previousBlockEnd = blockEndBeat;

    if (needsReinit)
    {
        nextStepBeat = quantizeToStep (blockStartBeat, stepDuration);
        currentStep = calculateStepIndex (nextStepBeat, stepDuration);
    }

    // Validate cycle parameters — only use cycling if the range is sensible
    bool validCycle = isCycling && (cycleEnd > cycleStart + stepDuration * 0.5);

    // The step at the cycle's end is the one at its start: it comes after the wrap.
    const double scanEnd = validCycle && blockStartBeat < cycleEnd ? std::min (blockEndBeat, cycleEnd - 1e-6) : blockEndBeat;

    // Scan for step boundaries within this block (with safety limit).
    // No ">= blockStartBeat" check: after floor-based quantization or cycle
    // wrap, nextStepBeat may be up to 1 step before blockStartBeat, and we
    // still want to emit that event (it gets placed at sample 0 by the caller).
    int iterations = 0;
    while (nextStepBeat < scanEnd && iterations < MAX_STEPS_PER_BLOCK)
    {
        ++iterations;

        // Use the unwrapped beat position for scheduling.  The block's beat
        // range is in absolute (unwrapped) space, so the event must match.
        // processBlock handles cycle normalisation for any pending events that
        // end up past cycleEnd (e.g. strum notes that spread across the boundary).
        float vel = stepVelocities[static_cast<size_t> (currentStep)];

        events.push_back ({ nextStepBeat, currentStep, vel });

        // Advance
        nextStepBeat += stepDuration;
        currentStep = (currentStep + 1) % STEP_COUNT;

        // Stop scanning once we've passed the cycle end.  Don't wrap
        // nextStepBeat here — the transport will handle the actual position
        // change, and reinit will pick up the new position.
        if (validCycle && nextStepBeat >= cycleEnd)
            break;
    }

    return events;
}

void StepSequencer::reset()
{
    currentStep = -1;
    nextStepBeat = noBeat;
    previousBlockEnd = noBeat;
}
