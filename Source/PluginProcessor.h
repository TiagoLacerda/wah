#pragma once

#include <JuceHeader.h>
#include "WahEngine.hpp"

#include <array>

class WahAudioProcessor : public juce::AudioProcessor
{
public:
	WahAudioProcessor();

	void prepareToPlay(double, int) override;

	void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

	bool isBusesLayoutSupported(const BusesLayout &) const override;

	void getStateInformation(juce::MemoryBlock &) override;
	void setStateInformation(const void *, int) override;

	const juce::String getName() const override { return "Wah"; }

	bool acceptsMidi() const override { return false; }
	bool producesMidi() const override { return false; }
	bool isMidiEffect() const override { return false; }

	double getTailLengthSeconds() const override { return WahEngine::tailSeconds; }

	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String &) override {}

	void releaseResources() override {}

	bool hasEditor() const override { return true; }
	juce::AudioProcessorEditor *createEditor() override;

	int readAnalyserSamples(float *destination, const int maxSamples);

	float getCurrentCutoffHz() const { return engine.getCurrentCutoffHz(); }
	float getCurrentQ() const { return engine.getCurrentQ(); }
	float getCurrentMix() const { return engine.getCurrentMix(); }

	juce::AudioProcessorValueTreeState apvts;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

	WahEngine engine;

	static constexpr int analyserFifoSize = 16384;
	juce::AbstractFifo analyserFifo{analyserFifoSize};
	std::array<float, analyserFifoSize> analyserBuffer{};

	void writeAnalyserSamples(const juce::AudioBuffer<float> &buffer, const int numChannels, const int numSamples);
};
