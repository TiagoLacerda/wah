#include "StateVariableFilter.hpp"

#include <cmath>

StateVariableFilter::StateVariableFilter(const float sampleRate) : sampleRate(sampleRate)
{
}

void StateVariableFilter::setParameters(const float cutoffHz, const float q)
{
	constexpr float pi = 3.14159265358979323846f;

	g = std::tan(pi * cutoffHz / sampleRate);
	k = 1.0f / q;
}

void StateVariableFilter::process(const float sample)
{
	hp = (sample - (k + g) * s1 - s2) / (1.0f + k * g + g * g);
	bp = g * hp + s1;
	lp = g * bp + s2;

	s1 = g * hp + bp;
	s2 = g * bp + lp;
}
