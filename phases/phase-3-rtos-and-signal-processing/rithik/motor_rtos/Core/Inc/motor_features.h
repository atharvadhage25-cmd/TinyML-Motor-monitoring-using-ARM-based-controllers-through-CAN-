#ifndef MOTOR_FEATURES_H
#define MOTOR_FEATURES_H

/*
 * Feature extraction for one window of samples.
 * Pure C with no HAL or RTOS calls, so it can be tested on a PC.
 */
#include <stdint.h>

#define FEAT_FFT_N      1024u   /* must be a power of two */
#define FEAT_NUM_BANDS  4u

typedef struct
{
    float mean;
    float rms;     /* RMS after removing the mean (AC RMS) */
    float peak;    /* largest |x - mean| */
    float p2p;     /* max - min */
    float std;     /* population standard deviation */
    float crest;   /* peak / rms (0 if rms is 0) */
} TimeFeatures;

/* Time-domain features of n samples. */
void Feat_Time(const float *x, uint32_t n, TimeFeatures *out);

/*
 * Energy in frequency bands of x (exactly FEAT_FFT_N samples, mean removed
 * inside). fs is the sample rate in Hz; band_edges_hz has FEAT_NUM_BANDS + 1
 * ascending edges. A bin k (frequency k*fs/N) belongs to band b when
 * edge[b] <= f < edge[b+1]. Energy = sum of |X[k]|^2 / N^2 over the bins,
 * counting both halves of the spectrum (single-sided bins are doubled), so the
 * sum over all bands of a full 0..fs/2 split equals the signal's AC power.
 * work must hold 2 * FEAT_FFT_N floats.
 */
void Feat_BandEnergy(const float *x, float fs, const float *band_edges_hz,
                     float *energy_out, float *work);

#endif
