#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>

WahAudioProcessor::WahAudioProcessor() : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Parameters", createParameters())
{
}

void WahAudioProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
	engine.prepare(sampleRate, getTotalNumInputChannels(), apvts.getRawParameterValue("pedal")->load(), apvts.getRawParameterValue("q")->load(), apvts.getRawParameterValue("mix")->load());

	setLatencySamples(0);
}

void WahAudioProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &)
{
	juce::ScopedNoDenormals noDenormals;

	const float targetPedal = apvts.getRawParameterValue("pedal")->load();
	const float targetQ = apvts.getRawParameterValue("q")->load();
	const float targetMix = apvts.getRawParameterValue("mix")->load();

	const int numInputChannels = getTotalNumInputChannels();
	const int numSamples = buffer.getNumSamples();

	engine.process(buffer.getArrayOfWritePointers(), numInputChannels, numSamples, targetPedal, targetQ, targetMix);

	writeAnalyserSamples(buffer, numInputChannels, numSamples);

	for (int channel = numInputChannels; channel < getTotalNumOutputChannels(); ++channel)
	{
		buffer.copyFrom(channel, 0, buffer, 0, 0, numSamples);
	}
}

void WahAudioProcessor::writeAnalyserSamples(const juce::AudioBuffer<float> &buffer, const int numChannels, const int numSamples)
{
	const float channelScale = 1.0f / static_cast<float>(numChannels);

	auto scope = analyserFifo.write(numSamples);

	int sample = 0;

	scope.forEach([&](const int index)
		{
			float sum = 0.0f;

			for (int channel = 0; channel < numChannels; ++channel)
			{
				sum += buffer.getSample(channel, sample);
			}

			analyserBuffer[static_cast<size_t>(index)] = sum * channelScale;

			++sample;
		});
}

int WahAudioProcessor::readAnalyserSamples(float *destination, const int maxSamples)
{
	auto scope = analyserFifo.read(std::min(maxSamples, analyserFifo.getNumReady()));

	int count = 0;

	scope.forEach([&](const int index)
		{
			destination[count++] = analyserBuffer[static_cast<size_t>(index)];
		});

	return count;
}

juce::AudioProcessorEditor *WahAudioProcessor::createEditor()
{
	return new WahAudioProcessorEditor(*this);
}

bool WahAudioProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
	const auto mono = juce::AudioChannelSet::mono();
	const auto stereo = juce::AudioChannelSet::stereo();

	const auto input = layouts.getMainInputChannelSet();
	const auto output = layouts.getMainOutputChannelSet();

	return (input == mono && output == mono) || (input == mono && output == stereo) || (input == stereo && output == stereo);
}

void WahAudioProcessor::getStateInformation(juce::MemoryBlock &destData)
{
	const auto state = apvts.copyState();

	if (const auto xml = state.createXml())
	{
		copyXmlToBinary(*xml, destData);
	}
}

void WahAudioProcessor::setStateInformation(const void *data, int sizeInBytes)
{
	const auto xml = getXmlFromBinary(data, sizeInBytes);

	if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
	{
		apvts.replaceState(juce::ValueTree::fromXml(*xml));
	}
}

juce::AudioProcessorValueTreeState::ParameterLayout WahAudioProcessor::createParameters()
{
	std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

	const auto percentAttributes = juce::AudioParameterFloatAttributes()
		.withStringFromValueFunction([](float value, int)
			{ return juce::String(juce::roundToInt(value * 100.0f)) + " %"; })
		.withValueFromStringFunction([](const juce::String &text)
			{ return text.getFloatValue() / 100.0f; });

	params.push_back(
		std::make_unique<juce::AudioParameterFloat>(
			"pedal",
			"Pedal",
			juce::NormalisableRange<float>(0.0f, 1.0f),
			0.5f,
			percentAttributes));

	// Q is heard in ratios like frequency, so the skew puts 5 (classic wah) at the slider's centre.
	auto qRange = juce::NormalisableRange<float>(WahEngine::minimumQ, WahEngine::maximumQ, 0.01f);
	qRange.setSkewForCentre(5.0f);

	params.push_back(
		std::make_unique<juce::AudioParameterFloat>(
			"q",
			"Q",
			qRange,
			5.0f,
			juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float value, int)
				{ return juce::String(value, 1); })));

	params.push_back(
		std::make_unique<juce::AudioParameterFloat>(
			"mix",
			"Dry/Wet",
			juce::NormalisableRange<float>(0.0f, 1.0f),
			1.0f,
			percentAttributes));

	return {params.begin(), params.end()};
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
	return new WahAudioProcessor();
}
