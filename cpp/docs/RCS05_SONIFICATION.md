# RCS-05 — State-to-Control Mapping and Reference Sound Engine

## Layer separation

RCS-05 separates mathematical core state, control mapping, and sound generation. Audio output is not automatically reversible even when the core state map is bijective. Mixing, clipping, quantization, lossy encoding, unrecorded external input, and many-to-one mappings destroy information.

## Mappings

Sigmoid mapping sends a real state coordinate to an open bounded interval. Its logit inverse exists only strictly inside the interval; endpoints are rejected. Tanh mapping similarly maps to an open bounded interval and uses atanh on its interior. Four independent sigmoid channels map (x,y,z,w) to carrier frequency, modulator frequency, modulation index, and amplitude. Because each channel is one-to-one on its mathematical domain, the control mapping can be inverted while controls remain strictly inside their configured ranges.

## Reference FM oscillator

The reference oscillator uses independent carrier and modulator phase accumulators and outputs A sin(phi_c + I sin(phi_m)). It stores phase as explicit state and can be reproduced when sample rate, controls, initial phases, and evaluation order are identical.

## Explicit limits

This is a deterministic reference sound engine, not a product-ready audio engine. The oscillator rejects carrier/modulator frequencies at or above Nyquist, but this alone does not prevent FM sideband aliasing. It does not yet implement band-limited oscillators, oversampling, interpolation, polyphony, envelopes, MIDI, automation, audio-thread scheduling, or DAW integration. Those are not silently claimed as complete. This implementation is sufficient to formalize and test the RCS-05 mapping boundary and a minimal sound-generation reference.

See cpp/include/protagonist/sonification.hpp and cpp/tests/test_sonification.cpp.
