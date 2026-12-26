#ifndef UGV_BUTTERWORTH_FILTER_H
#define UGV_BUTTERWORTH_FILTER_H

#ifdef __cplusplus
extern "C" {
#endif

/* 2nd-Order Digital Butterworth Low-Pass Biquad Filter (Zero-GC, C11) */
typedef struct {
    double b0, b1, b2;
    double a1, a2;
    double x1, x2;
    double y1, y2;
    int initialized;
} Butterworth2ndOrder;

typedef struct {
    Butterworth2ndOrder axis[3];
    double sample_rate_hz;
    double cutoff_hz;
} Butterworth3Axis;

void butterworth_design(Butterworth2ndOrder* f, double sample_rate_hz, double cutoff_hz);
double butterworth_process(Butterworth2ndOrder* f, double input);
void butterworth_reset(Butterworth2ndOrder* f);

void butterworth3_init(Butterworth3Axis* f3, double sample_rate_hz, double cutoff_hz);
void butterworth3_reconfigure(Butterworth3Axis* f3, double sample_rate_hz, double cutoff_hz);
void butterworth3_process(Butterworth3Axis* f3, double ix, double iy, double iz,
                          double* ox, double* oy, double* oz);

#ifdef __cplusplus
}
#endif

#endif /* UGV_BUTTERWORTH_FILTER_H */
