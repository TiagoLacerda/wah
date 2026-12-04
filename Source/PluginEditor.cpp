#include "PluginEditor.h"

#include "Gui/Palette.hpp"

WahAudioProcessorEditor::WahAudioProcessorEditor(WahAudioProcessor &p) : AudioProcessorEditor(&p), spectrum(p)
{
	addAndMakeVisible(spectrum);

	setResizable(true, true);
	setResizeLimits(320, 160, 1600, 800);
	setSize(560, 240);
}

void WahAudioProcessorEditor::paint(juce::Graphics &g)
{
	g.fillAll(Palette::darkGrey);
}

void WahAudioProcessorEditor::resized()
{
	spectrum.setBounds(getLocalBounds().reduced(6));
}
