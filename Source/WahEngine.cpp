#include "WahEngine.hpp"

#include <cmath>

void WahEngine::prepare(const double sampleRate, const int numChannels, const float initialPedal, const float initialMix)
{
	filters.assign(numChannels, StateVariableFilter(static_cast<float>(sampleRate)));

	smoothedLogCutoff = std::log(cutoffForPedal(initialPedal));
	smoothedMix = initialMix;

	smoothingCoefficient = 1.0f - std::exp(-1.0f / (smoothingSeconds * static_cast<float>(sampleRate)));
}

void WahEngine::process(float *const *channels, const int numChannels, const int numSamples, const float targetPedal, const float targetMix)
{
	const float targetLogCutoff = std::log(cutoffForPedal(targetPedal));

	for (int sample = 0; sample < numSamples; ++sample)
	{
		smoothedLogCutoff += smoothingCoefficient * (targetLogCutoff - smoothedLogCutoff);
		smoothedMix += smoothingCoefficient * (targetMix - smoothedMix);

		const float cutoffHz = std::exp(smoothedLogCutoff);

		for (int channel = 0; channel < numChannels; ++channel)
		{
			float *data = channels[channel];

			auto &filter = filters[channel];

			filter.setParameters(cutoffHz, q);

			const float dry = data[sample];

			filter.process(dry);

			const float wet = filter.bp / q;

			// Linear, not equal-power: wet is a filtered copy of dry and in phase with it at the cutoff.
			data[sample] = smoothedMix * wet + (1.0f - smoothedMix) * dry;
		}
	}
}

float WahEngine::cutoffForPedal(const float pedal)
{
	return minimumFrequencyHz * std::pow(maximumFrequencyHz / minimumFrequencyHz, pedal);
}
