#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"
#include "Gui/SpectrumView.hpp"

class WahAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
	explicit WahAudioProcessorEditor(WahAudioProcessor &);

	void paint(juce::Graphics &) override;
	void resized() override;

private:
	SpectrumView spectrum;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WahAudioProcessorEditor)
};
