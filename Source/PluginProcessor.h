#pragma once

#include <JuceHeader.h>
#include "WahEngine.hpp"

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

	bool hasEditor() const override { return false; }
	juce::AudioProcessorEditor *createEditor() override { return nullptr; }

	juce::AudioProcessorValueTreeState apvts;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

	WahEngine engine;
};
