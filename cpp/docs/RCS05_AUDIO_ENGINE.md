# RCS-05 — Event-Driven Polyphonic Reference Audio Engine

## Inputs and deterministic event history

AudioEventLog stores immutable, uniquely identified input events ordered by nondecreasing absolute sample index. Version 1 supports NoteOn, NoteOff, SetMasterGain and SetModulationIndex. The log can be serialized and restored. This is a deterministic event record for the reference engine; it is not a complete MIDI file parser or DAW automation implementation.

## Voice and envelope model

The reference engine supports configurable polyphony, deterministic oldest-voice stealing, MIDI-note-number to equal-tempered frequency conversion, velocity, and sample-count ADSR envelopes. Event order at the same sample index is append order. Voice allocation and release behavior are deterministic.

## Oscillation and anti-aliasing

The engine supports sine, PolyBLEP saw and PolyBLEP square carrier waveforms. The phase-modulated carrier uses an independent modulator phase. Four-times oversampling feeds a 33-tap Blackman-windowed low-pass FIR before decimation. Note frequencies at or above the base-rate Nyquist limit are rejected before voice allocation.

This is a bounded-cost research reference, not a claim of mathematically zero aliasing. Strong FM can generate sidebands beyond the oversampled Nyquist limit; the FIR attenuates out-of-band energy but cannot guarantee zero aliasing for every modulation index and input. The numerical research package may quantify residual aliasing later.

## Reproducibility

Given the same event-log bytes, sample rate, polyphony, ADSR configuration, waveform, compiler/runtime math behavior and initial engine state, rendering is deterministic within the same implementation/runtime. The event log records external control inputs; it does not make audio synthesis itself invertible. Mixing, envelope shaping and decimation are lossy transformations.

## Scope

This completes the RCS-05 pre-product reference architecture for state/control mapping, deterministic event capture, polyphonic voice management, envelope, basic band-limited waveforms and oversampled FM output. It does not include a plugin GUI, audio-device callback, lock-free real-time transport, complete MIDI/automation protocols, preset UI, or DAW integration.

See cpp/include/protagonist/audio_engine.hpp and cpp/tests/test_audio_engine.cpp.
