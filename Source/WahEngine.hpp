#pragma once

#include <atomic>
#include <vector>

#include "StateVariableFilter.hpp"

class WahEngine
{
public:
	void prepare(const double sampleRate, const int numChannels, const float initialPedal, const float initialQ, const float initialMix);

	// targetMix: 0 = dry only, 1 = wah only.
	void process(float *const *channels, const int numChannels, const int numSamples, const float targetPedal, const float targetQ, const float targetMix);

	static constexpr float minimumFrequencyHz = 250.0f;
	static constexpr float maximumFrequencyHz = 2400.0f;

	static constexpr float minimumQ = 0.5f;
	static constexpr float maximumQ = 20.0f;

	// Worst-case ringing (highest Q at the lowest frequency) until it decays by 90 dB: t = (90/20)·ln(10)·Q/(π·f) ≈ 3.3·Q/f.
	static constexpr float tailSeconds = 3.3f * maximumQ / minimumFrequencyHz;

	float getCurrentCutoffHz() const;
	float getCurrentQ() const;
	float getCurrentMix() const;

private:
	static constexpr float smoothingSeconds = 0.02f;

	std::vector<StateVariableFilter> filters;

	float smoothedLogCutoff = 0.0f;
	float smoothedLogQ = 0.0f;
	float smoothedMix = 1.0f;
	float smoothingCoefficient = 1.0f;

	std::atomic<float> currentCutoffHz{minimumFrequencyHz};
	std::atomic<float> currentQ{minimumQ};
	std::atomic<float> currentMix{1.0f};

	static float cutoffForPedal(const float pedal);
};
