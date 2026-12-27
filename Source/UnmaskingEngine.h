#pragma once
#include <JuceHeader.h>
#include "SharedMixBus.h"
#include <array>
#include <atomic>
#include <cmath>

namespace CyberLens
{
    // Filtro Biquad sin asignaciones dinamicas en memoria (100% real-time safe)
    struct RealtimeBiquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void reset() noexcept
        {
            z1 = 0.0f;
            z2 = 0.0f;
        }

        void setBandPass(double sampleRate, float freq, float q) noexcept
        {
            const double w0 = 2.0 * juce::MathConstants<double>::pi * juce::jlimit(20.0, sampleRate * 0.45, static_cast<double>(freq)) / sampleRate;
            const double cosw0 = std::cos(w0);
            const double sinw0 = std::sin(w0);
            const double alpha = sinw0 / (2.0 * static_cast<double>(q));

            const double a0 = 1.0 + alpha;
            b0 = static_cast<float>(alpha / a0);
            b1 = 0.0f;
            b2 = static_cast<float>(-alpha / a0);
            a1 = static_cast<float>((-2.0 * cosw0) / a0);
            a2 = static_cast<float>((1.0 - alpha) / a0);
        }

        void setPeakEQ(double sampleRate, float freq, float q, float gainDb) noexcept
        {
            if (std::abs(gainDb) < 0.02f)
            {
                b0 = 1.0f; b1 = 0.0f; b2 = 0.0f;
                a1 = 0.0f; a2 = 0.0f;
                return;
            }

            const double A = std::pow(10.0, static_cast<double>(gainDb) / 40.0);
            const double w0 = 2.0 * juce::MathConstants<double>::pi * juce::jlimit(20.0, sampleRate * 0.45, static_cast<double>(freq)) / sampleRate;
            const double cosw0 = std::cos(w0);
            const double sinw0 = std::sin(w0);
            const double alpha = sinw0 / (2.0 * static_cast<double>(q));

            const double a0 = 1.0 + alpha / A;
            b0 = static_cast<float>((1.0 + alpha * A) / a0);
            b1 = static_cast<float>((-2.0 * cosw0) / a0);
            b2 = static_cast<float>((1.0 - alpha * A) / a0);
            a1 = static_cast<float>((-2.0 * cosw0) / a0);
            a2 = static_cast<float>((1.0 - alpha / A) / a0);
        }

        inline float processSample(float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    struct EngineParams
    {
        float amount = 0.5f;         // 0..1 (profundidad max de recorte)
        float sensitivity = 0.5f;    // 0..1
        float attackMs = 15.0f;      // 1..100 ms
        float releaseMs = 120.0f;    // 20..500 ms
        float outputGainDb = 0.0f;   // -12..+12 dB
        int mode = 0;                // OperatingMode
        int role = 0;                // InstrumentRole
        bool deltaSolo = false;      // Escuchar solo frecuencias removidas
        bool bypass = false;
    };

    class UnmaskingEngine
    {
    public:
        UnmaskingEngine() = default;

        void prepare(double sampleRate, int samplesPerBlock);
        void reset();

        void processBlock(juce::AudioBuffer<float>& buffer,
                          const EngineParams& params,
                          const std::array<float, kNumBands>& externalMaskEnergy,
                          bool isTransportPlaying);

        // Lecturas atomicas para la UI (30 Hz)
        float getInputPeakL() const noexcept  { return inPeakL.load(std::memory_order_relaxed); }
        float getInputPeakR() const noexcept  { return inPeakR.load(std::memory_order_relaxed); }
        float getOutputPeakL() const noexcept { return outPeakL.load(std::memory_order_relaxed); }
        float getOutputPeakR() const noexcept { return outPeakR.load(std::memory_order_relaxed); }
        float getOverallRms() const noexcept  { return currentRms.load(std::memory_order_relaxed); }

        std::array<float, kNumBands> getMyBandEnergy() const noexcept;
        std::array<float, kNumBands> getMaskBandEnergy() const noexcept;
        std::array<float, kNumBands> getBandCutDb() const noexcept;

        // Recomendacion global de EQ al detener reproduccion
        juce::String getEqRecommendationSummary() const;
        void resetAnalysisSession();

    private:
        void finalizeEqReport();

        double sr = 44100.0;
        int maxBlockSize = 512;

        // 8 bandas de analisis (mono sum) y 8 filtros peak stereo
        std::array<RealtimeBiquad, kNumBands> analyzerFilters;
        std::array<RealtimeBiquad, kNumBands> eqFiltersL;
        std::array<RealtimeBiquad, kNumBands> eqFiltersR;

        std::array<float, kNumBands> bandEnvelope {};
        std::array<float, kNumBands> smoothedCutDb {};

        juce::SmoothedValue<float> smoothedOutGain;
        juce::SmoothedValue<float> smoothedBypassMix;
        juce::SmoothedValue<float> smoothedDeltaMix;

        juce::AudioBuffer<float> dryBuffer;

        // Atomics para la interfaz
        std::atomic<float> inPeakL { 0.0f }, inPeakR { 0.0f };
        std::atomic<float> outPeakL { 0.0f }, outPeakR { 0.0f };
        std::atomic<float> currentRms { 0.0f };

        std::array<std::atomic<float>, kNumBands> uiMyBands;
        std::array<std::atomic<float>, kNumBands> uiMaskBands;
        std::array<std::atomic<float>, kNumBands> uiCutDb;

        // Acumulador de sesion para reporte al finalizar la pista (se reinicia en cada nueva pasada)
        bool wasPlaying = false;
        uint64_t analyzedBlocks = 0;
        std::array<double, kNumBands> sessionEnergySum {};
        std::array<double, kNumBands> sessionCutSum {};

        mutable juce::SpinLock reportLock;
        juce::String eqReport { "Reproduce tu pista y detenla para generar la recomendacion global de EQ." };
    };
}
