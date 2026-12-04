#pragma once

#include <vector>

#include "StateVariableFilter.hpp"

class WahEngine
{
public:
	void prepare(const double sampleRate, const int numChannels, const float initialPedal, const float initialMix);

	// targetMix: 0 = dry only, 1 = wah only.
	void process(float *const *channels, const int numChannels, const int numSamples, const float targetPedal, const float targetMix);

private:
	static constexpr float minimumFrequencyHz = 400.0f;
	static constexpr float maximumFrequencyHz = 2000.0f;
	static constexpr float q = 5.0f;

	static constexpr float smoothingSeconds = 0.02f;

public:
	static constexpr float tailSeconds = 3.3f * q / minimumFrequencyHz;

private:
	std::vector<StateVariableFilter> filters;

	float smoothedLogCutoff = 0.0f;
	float smoothedMix = 1.0f;
	float smoothingCoefficient = 1.0f;

	static float cutoffForPedal(const float pedal);
};
