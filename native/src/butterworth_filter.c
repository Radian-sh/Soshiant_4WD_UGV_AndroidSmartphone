#include "butterworth_filter.h"
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void butterworth_design(Butterworth2ndOrder* f, double sample_rate_hz, double cutoff_hz) {
    if (!f) return;
    if (sample_rate_hz < 1.0) sample_rate_hz = 20.0;
    double nyq_limit = 0.45 * sample_rate_hz;
    if (cutoff_hz <= 0.05) cutoff_hz = 0.05;
    if (cutoff_hz > nyq_limit) cutoff_hz = nyq_limit;

    double omega = tan(M_PI * cutoff_hz / sample_rate_hz);
    double omega2 = omega * omega;
    double sqrt2_omega = 1.4142135623730951 * omega;
    double norm = 1.0 / (1.0 + sqrt2_omega + omega2);

    f->b0 = omega2 * norm;
    f->b1 = 2.0 * f->b0;
    f->b2 = f->b0;
    f->a1 = 2.0 * (omega2 - 1.0) * norm;
    f->a2 = (1.0 - sqrt2_omega + omega2) * norm;
}

void butterworth_reset(Butterworth2ndOrder* f) {
    if (!f) return;
    f->x1 = f->x2 = 0.0;
    f->y1 = f->y2 = 0.0;
    f->initialized = 0;
}

double butterworth_process(Butterworth2ndOrder* f, double input) {
    if (!f) return input;
    if (!f->initialized) {
        f->x1 = f->x2 = input;
        f->y1 = f->y2 = input;
        f->initialized = 1;
        return input;
    }
    double y = f->b0 * input + f->b1 * f->x1 + f->b2 * f->x2
             - f->a1 * f->y1 - f->a2 * f->y2;
    f->x2 = f->x1;
    f->x1 = input;
    f->y2 = f->y1;
    f->y1 = y;
    return y;
}

void butterworth3_init(Butterworth3Axis* f3, double sample_rate_hz, double cutoff_hz) {
    if (!f3) return;
    memset(f3, 0, sizeof(*f3));
    f3->sample_rate_hz = sample_rate_hz;
    f3->cutoff_hz = cutoff_hz;
    for (int i = 0; i < 3; ++i) {
        butterworth_design(&f3->axis[i], sample_rate_hz, cutoff_hz);
        butterworth_reset(&f3->axis[i]);
    }
}

void butterworth3_reconfigure(Butterworth3Axis* f3, double sample_rate_hz, double cutoff_hz) {
    if (!f3) return;
    f3->sample_rate_hz = sample_rate_hz;
    f3->cutoff_hz = cutoff_hz;
    for (int i = 0; i < 3; ++i) {
        butterworth_design(&f3->axis[i], sample_rate_hz, cutoff_hz);
    }
}

void butterworth3_process(Butterworth3Axis* f3, double ix, double iy, double iz,
                          double* ox, double* oy, double* oz) {
    *ox = butterworth_process(&f3->axis[0], ix);
    *oy = butterworth_process(&f3->axis[1], iy);
    *oz = butterworth_process(&f3->axis[2], iz);
}
