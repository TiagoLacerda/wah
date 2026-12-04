#pragma once

class StateVariableFilter
{
public:
	float lp = 0.0f;
	float bp = 0.0f;
	float hp = 0.0f;

	explicit StateVariableFilter(const float sampleRate);

	void setParameters(const float cutoffHz, const float q);

	void process(const float sample);

private:
	float sampleRate;

	float g = 0.0f;
	float k = 1.0f;

	float s1 = 0.0f;
	float s2 = 0.0f;
};
