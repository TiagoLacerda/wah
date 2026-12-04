#pragma once

#include <JuceHeader.h>

#include <vector>

class WahAudioProcessor;

class SpectrumView : public juce::Component, private juce::Timer
{
public:
	explicit SpectrumView(WahAudioProcessor &processor);

	void paint(juce::Graphics &g) override;

private:
	// 4096 samples zero-padded to 16384: same time resolution, 4x denser bins for smooth peaks.
	static constexpr int windowOrder = 12;
	static constexpr int windowSize = 1 << windowOrder;
	static constexpr int fftOrder = windowOrder + 2;
	static constexpr int fftSize = 1 << fftOrder;
	static constexpr int numBins = fftSize / 2;

	static constexpr int refreshRateHz = 60;

	static constexpr float minimumFrequencyHz = 20.0f;
	static constexpr float maximumFrequencyHz = 20000.0f;

	static constexpr float gridStepDecibels = 12.0f;
	static constexpr int numGridRows = 6;

	static constexpr float maximumDecibels = 0.0f;
	static constexpr float minimumDecibels = maximumDecibels - gridStepDecibels * numGridRows;

	// Displayed level rises quickly and falls slowly.
	static constexpr float attackSeconds = 0.018f;
	static constexpr float releaseSeconds = 0.13f;

	WahAudioProcessor &processor;

	juce::dsp::FFT fft;
	juce::dsp::WindowingFunction<float> window;

	std::vector<float> incoming;
	std::vector<float> history;
	std::vector<float> fftData;
	std::vector<float> levelsDecibels;

	double lastFrameMilliseconds = 0.0;

	void timerCallback() override;

	void drawGrid(juce::Graphics &g, const juce::Rectangle<float> &plot) const;
	void drawRange(juce::Graphics &g, const juce::Rectangle<float> &plot) const;
	void drawSpectrum(juce::Graphics &g, const juce::Rectangle<float> &plot, const double sampleRate) const;
	void drawResponse(juce::Graphics &g, const juce::Rectangle<float> &plot) const;
	void drawCutoff(juce::Graphics &g, const juce::Rectangle<float> &plot) const;

	float xForFrequency(const float frequencyHz, const juce::Rectangle<float> &plot) const;
	float frequencyForX(const float x, const juce::Rectangle<float> &plot) const;
	float yForDecibels(const float decibels, const juce::Rectangle<float> &plot) const;

	float levelAtBin(const float bin) const;
	float levelOverBins(const float lowBin, const float highBin) const;

	static juce::String formatFrequency(const float frequencyHz);
};
