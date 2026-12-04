#include "WahEngine.hpp"

#include <cmath>

void WahEngine::prepare(const double sampleRate, const int numChannels, const float initialPedal, const float initialMix)
{
	filters.assign(numChannels, StateVariableFilter(static_cast<float>(sampleRate)));

	smoothedPedal = initialPedal;
	smoothedMix = initialMix;

	smoothingCoefficient = 1.0f - std::exp(-1.0f / (pedalSmoothingSeconds * static_cast<float>(sampleRate)));
}

void WahEngine::process(float *const *channels, const int numChannels, const int numSamples, const float targetPedal, const float targetMix)
{
	for (int sample = 0; sample < numSamples; ++sample)
	{
		smoothedPedal += smoothingCoefficient * (targetPedal - smoothedPedal);
		smoothedMix += smoothingCoefficient * (targetMix - smoothedMix);

		const float cutoffHz = minimumFrequencyHz * std::pow(maximumFrequencyHz / minimumFrequencyHz, smoothedPedal);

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
