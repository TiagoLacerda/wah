#include "WahEngine.hpp"

#include <cmath>

void WahEngine::prepare(const double sampleRate, const int numChannels, const float initialPedal, const float initialQ, const float initialMix)
{
	filters.assign(numChannels, StateVariableFilter(static_cast<float>(sampleRate)));

	smoothedLogCutoff = std::log(cutoffForPedal(initialPedal));
	smoothedLogQ = std::log(initialQ);
	smoothedMix = initialMix;

	currentCutoffHz.store(cutoffForPedal(initialPedal), std::memory_order_relaxed);
	currentQ.store(initialQ, std::memory_order_relaxed);
	currentMix.store(initialMix, std::memory_order_relaxed);

	smoothingCoefficient = 1.0f - std::exp(-1.0f / (smoothingSeconds * static_cast<float>(sampleRate)));
}

void WahEngine::process(float *const *channels, const int numChannels, const int numSamples, const float targetPedal, const float targetQ, const float targetMix)
{
	const float targetLogCutoff = std::log(cutoffForPedal(targetPedal));
	const float targetLogQ = std::log(targetQ);

	for (int sample = 0; sample < numSamples; ++sample)
	{
		smoothedLogCutoff += smoothingCoefficient * (targetLogCutoff - smoothedLogCutoff);
		smoothedLogQ += smoothingCoefficient * (targetLogQ - smoothedLogQ);
		smoothedMix += smoothingCoefficient * (targetMix - smoothedMix);

		const float cutoffHz = std::exp(smoothedLogCutoff);
		const float q = std::exp(smoothedLogQ);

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

	currentCutoffHz.store(std::exp(smoothedLogCutoff), std::memory_order_relaxed);
	currentQ.store(std::exp(smoothedLogQ), std::memory_order_relaxed);
	currentMix.store(smoothedMix, std::memory_order_relaxed);
}

float WahEngine::getCurrentCutoffHz() const
{
	return currentCutoffHz.load(std::memory_order_relaxed);
}

float WahEngine::getCurrentQ() const
{
	return currentQ.load(std::memory_order_relaxed);
}

float WahEngine::getCurrentMix() const
{
	return currentMix.load(std::memory_order_relaxed);
}

float WahEngine::cutoffForPedal(const float pedal)
{
	return minimumFrequencyHz * std::pow(maximumFrequencyHz / minimumFrequencyHz, pedal);
}
