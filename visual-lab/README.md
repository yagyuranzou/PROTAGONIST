# PROTAGONIST RCS-01 Visual Lab

## Purpose

The standalone browser tool in `visual-lab/index.html` visualizes the RCS-01 map without changing the C++ math core. It is an observation and experimentation surface, not a DAW instrument or effect.

## Run

Open `index.html` in a modern browser, or publish the `visual-lab/` directory using GitHub Pages. No external libraries or network calls are required.

## Controls

- Parameter sliders set K, L, alpha, beta. Changing a parameter resets the current trajectory so the run cannot silently mix parameter regimes.
- `STEP +` executes exactly one shear operator, in A → B → C → D order.
- `STEP −` reverses the most recently executed operator using that operator's recorded parameter snapshot.
- `PLAY` runs operator-by-operator; `PAUSE` stops playback.
- `FULL INVERSE` reverses all currently recorded operations.
- `RESET` restores the configured origin and clears operation history.
- Export / Import checkpoint saves or restores a JSON session.

## Checkpoint format (browser session, version 1)

The JSON checkpoint has a format marker and schema version, initial state (origin), current parameters, current state, ordered operation records, and timestamp. Each operation record contains its operator index, parameter snapshot, before-state, and after-state.

Import is guarded by schema checks, finite-number checks, a maximum of 480 operations, operator-order checks, and replay validation of each before/after state and final state. A malformed or inconsistent checkpoint is rejected rather than partially loaded.

This browser checkpoint is distinct from the C++ History Engine persistence format. It is a visual-lab session file, not yet a cross-product serialization contract.

## Visualization limits

The plot is only an x/y projection of the four-dimensional state. It is not a 3D phase-space renderer. The determinant readout displays the theoretical RCS-01 value (1); it is not a runtime numerical Jacobian measurement. Distance from origin is a state displacement metric, not the reversibility error. Reversibility is demonstrated by running the operator stack backward and observing return to the origin, subject to floating-point precision.
