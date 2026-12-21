#pragma once

#include "protagonist/rcs01.hpp"
#include <cmath>

namespace protagonist {
// Independent canonical symplectic map. Storage: (x,y,z,w); canonical order: (x,z,y,w).
inline State rcs02_forward(const State& state, const Params& params) {
    validate(state); validate(params);
    const double x=state[0], y=state[1], z=state[2], w=state[3];
    const double u=x+params.alpha*z;
    const double kick_a=params.K*std::sin(u);
    const double y_a=y+kick_a, w_a=w+params.alpha*kick_a;
    const double x_b=x+y_a;
    const double v=z+params.beta*x_b;
    const double kick_c=params.L*std::sin(v);
    const double y_c=y_a+params.beta*kick_c, w_c=w_a+kick_c;
    const double z_d=z+w_c;
    const State result{x_b,y_c,z_d,w_c}; validate(result); return result;
}
inline State rcs02_inverse(const State& state, const Params& params) {
    validate(state); validate(params);
    const double x_b=state[0], y_c=state[1], z_d=state[2], w_c=state[3];
    const double z=z_d-w_c, v=z+params.beta*x_b;
    const double kick_c=params.L*std::sin(v);
    const double y_a=y_c-params.beta*kick_c, w_a=w_c-kick_c;
    const double x=x_b-y_a, u=x+params.alpha*z;
    const double kick_a=params.K*std::sin(u);
    const double y=y_a-kick_a, w=w_a-params.alpha*kick_a;
    const State result{x,y,z,w}; validate(result); return result;
}
} // namespace protagonist
