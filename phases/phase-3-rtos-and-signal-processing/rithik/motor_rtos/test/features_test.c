/* PC test: reads floats from stdin (fs, then FEAT_FFT_N samples), prints features. */
#include <stdio.h>
#include "motor_features.h"

int main(void)
{
    static float x[FEAT_FFT_N], work[2 * FEAT_FFT_N];
    float fs, e[FEAT_NUM_BANDS];
    const float edges[FEAT_NUM_BANDS + 1] = {0.0f, 50.0f, 200.0f, 400.0f, 800.1f};
    TimeFeatures t;

    if (scanf("%f", &fs) != 1) return 1;
    for (unsigned i = 0; i < FEAT_FFT_N; i++)
        if (scanf("%f", &x[i]) != 1) return 1;

    Feat_Time(x, FEAT_FFT_N, &t);
    Feat_BandEnergy(x, fs, edges, e, work);
    printf("%.7g %.7g %.7g %.7g %.7g %.7g", t.mean, t.rms, t.peak, t.p2p, t.std, t.crest);
    for (unsigned b = 0; b < FEAT_NUM_BANDS; b++) printf(" %.7g", e[b]);
    printf("\n");
    return 0;
}
