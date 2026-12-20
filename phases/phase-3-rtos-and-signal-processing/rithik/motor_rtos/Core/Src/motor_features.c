#include <math.h>
#include "motor_features.h"

void Feat_Time(const float *x, uint32_t n, TimeFeatures *out)
{
    float sum = 0.0f, mn = x[0], mx = x[0];

    for (uint32_t i = 0; i < n; i++)
    {
        sum += x[i];
        if (x[i] < mn) mn = x[i];
        if (x[i] > mx) mx = x[i];
    }
    float mean = sum / (float)n;

    float sq = 0.0f, pk = 0.0f;
    for (uint32_t i = 0; i < n; i++)
    {
        float d = x[i] - mean;
        sq += d * d;
        float a = fabsf(d);
        if (a > pk) pk = a;
    }
    float rms = sqrtf(sq / (float)n);

    out->mean  = mean;
    out->rms   = rms;
    out->std   = rms;            /* population std equals AC RMS */
    out->peak  = pk;
    out->p2p   = mx - mn;
    out->crest = (rms > 0.0f) ? pk / rms : 0.0f;
}

/* In-place iterative radix-2 FFT on interleaved complex data (re, im). */
static void fft_radix2(float *d, uint32_t n)
{
    /* bit-reversal permutation */
    for (uint32_t i = 1, j = 0; i < n; i++)
    {
        uint32_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j)
        {
            float tr = d[2*i], ti = d[2*i+1];
            d[2*i] = d[2*j]; d[2*i+1] = d[2*j+1];
            d[2*j] = tr;     d[2*j+1] = ti;
        }
    }
    for (uint32_t len = 2; len <= n; len <<= 1)
    {
        float ang = -2.0f * 3.14159265358979f / (float)len;
        float wr = cosf(ang), wi = sinf(ang);
        for (uint32_t i = 0; i < n; i += len)
        {
            float cr = 1.0f, ci = 0.0f;
            for (uint32_t k = 0; k < len / 2; k++)
            {
                uint32_t a = i + k, b = i + k + len / 2;
                float xr = d[2*b] * cr - d[2*b+1] * ci;
                float xi = d[2*b] * ci + d[2*b+1] * cr;
                d[2*b]   = d[2*a] - xr;  d[2*b+1] = d[2*a+1] - xi;
                d[2*a]  += xr;           d[2*a+1] += xi;
                float t = cr * wr - ci * wi;
                ci = cr * wi + ci * wr;
                cr = t;
            }
        }
    }
}

void Feat_BandEnergy(const float *x, float fs, const float *edges,
                     float *energy_out, float *work)
{
    const uint32_t N = FEAT_FFT_N;
    float mean = 0.0f;
    for (uint32_t i = 0; i < N; i++) mean += x[i];
    mean /= (float)N;

    for (uint32_t i = 0; i < N; i++)
    {
        work[2*i]   = x[i] - mean;
        work[2*i+1] = 0.0f;
    }
    fft_radix2(work, N);

    for (uint32_t b = 0; b < FEAT_NUM_BANDS; b++) energy_out[b] = 0.0f;

    const float norm = 1.0f / ((float)N * (float)N);
    for (uint32_t k = 1; k <= N / 2; k++)
    {
        float f = (float)k * fs / (float)N;
        float p = (work[2*k] * work[2*k] + work[2*k+1] * work[2*k+1]) * norm;
        if (k < N / 2) p *= 2.0f;   /* add the mirrored negative-frequency bin */
        for (uint32_t b = 0; b < FEAT_NUM_BANDS; b++)
        {
            if (f >= edges[b] && f < edges[b + 1])
            {
                energy_out[b] += p;
                break;
            }
        }
    }
}
