# Guitar Strum Sequencer

A WCLAP port of [Guitar Strum Sequencer](https://github.com/allenloves/GuitarStrumSequencer) by Allen SC Wu (MIT, release v1.1.1).
It is not an official build.

Build: `scripts/build-port.sh ../guitar-strum-sequencer` in `circuit-forge`. No submodules are needed.

## What was changed

- The editor is left out with `GUITAR_STRUM_HEADLESS`: `module.wasm` plays and has no editor, `ui.wasm` holds a second processor
  that is only edited and shown. `struct WebDisplay` is a friend of the processor to copy the voicing.
- Every note is ended: `releaseLostNotes()` sends the note-offs that the original drops after a jump, a new start, CC 120 or 123,
  or when the host stops telling its position.
- It plays on in loops shorter than its 16 steps, after a jump back and from a position below 0 (count-in), where the original stayed
  silent until the song got past the point it had left.
- The window is 84 px higher: the last rows, Search Range and Multi Channel, were cut off and couldn't be reached.
- The audio thread allocates nothing: buffers and the table of voicings are preallocated, the chords are the same.
- A host's loop shorter than a thousandth of a beat no longer blocks the audio thread.

## Licences in the source tree

The editor draws everything itself. `screenshot.png` is not part of the build.
