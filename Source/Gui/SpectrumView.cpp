#include "SpectrumView.hpp"

#include "../PluginProcessor.h"
#include "../WahEngine.hpp"
#include "Palette.hpp"

#include <algorithm>
#include <cmath>

SpectrumView::SpectrumView(WahAudioProcessor &processor)
	: processor(processor),
	  fft(fftOrder),
	  window(windowSize, juce::dsp::WindowingFunction<float>::hann, false),
	  incoming(windowSize * 2, 0.0f),
	  history(windowSize, 0.0f),
	  fftData(fftSize * 2, 0.0f),
	  levelsDecibels(numBins, minimumDecibels)
{
	lastFrameMilliseconds = juce::Time::getMillisecondCounterHiRes();

	startTimerHz(refreshRateHz);
}

void SpectrumView::timerCallback()
{
	const int numRead = processor.readAnalyserSamples(incoming.data(), static_cast<int>(incoming.size()));

	if (numRead >= windowSize)
	{
		std::copy(incoming.begin() + (numRead - windowSize), incoming.begin() + numRead, history.begin());
	}
	else if (numRead > 0)
	{
		std::move(history.begin() + numRead, history.end(), history.begin());
		std::copy(incoming.begin(), incoming.begin() + numRead, history.end() - numRead);
	}

	std::fill(fftData.begin(), fftData.end(), 0.0f);
	std::copy(history.begin(), history.end(), fftData.begin());

	window.multiplyWithWindowingTable(fftData.data(), windowSize);
	fft.performFrequencyOnlyForwardTransform(fftData.data(), true);

	const float amplitudeScale = 4.0f / static_cast<float>(windowSize);

	const double nowMilliseconds = juce::Time::getMillisecondCounterHiRes();
	const float elapsedSeconds = static_cast<float>((nowMilliseconds - lastFrameMilliseconds) * 0.001);
	lastFrameMilliseconds = nowMilliseconds;

	const float attackCoefficient = 1.0f - std::exp(-elapsedSeconds / attackSeconds);
	const float releaseCoefficient = 1.0f - std::exp(-elapsedSeconds / releaseSeconds);

	for (int bin = 0; bin < numBins; ++bin)
	{
		const float decibels = juce::Decibels::gainToDecibels(fftData[bin] * amplitudeScale, minimumDecibels);

		float &level = levelsDecibels[bin];

		level += (decibels > level ? attackCoefficient : releaseCoefficient) * (decibels - level);
	}

	repaint();
}

void SpectrumView::paint(juce::Graphics &g)
{
	g.fillAll(Palette::darkGrey);

	const auto plot = getLocalBounds().toFloat().reduced(8.0f).withTrimmedLeft(24.0f).withTrimmedBottom(16.0f);

	drawGrid(g, plot);

	juce::Graphics::ScopedSaveState state(g);
	g.reduceClipRegion(plot.toNearestInt());

	drawRange(g, plot);

	const double sampleRate = processor.getSampleRate();

	if (sampleRate > 0.0)
	{
		drawSpectrum(g, plot, sampleRate);
	}

	drawResponse(g, plot);
	drawCutoff(g, plot);
}

void SpectrumView::drawGrid(juce::Graphics &g, const juce::Rectangle<float> &plot) const
{
	const auto gridColour = Palette::lightGrey.withAlpha(0.1f);
	const auto labelColour = Palette::lightGrey.withAlpha(0.7f);

	g.setFont(juce::FontOptions(11.0f));

	for (float decade = 10.0f; decade <= maximumFrequencyHz; decade *= 10.0f)
	{
		for (int multiple = 1; multiple <= 9; ++multiple)
		{
			const float frequency = decade * static_cast<float>(multiple);

			if (frequency < minimumFrequencyHz || frequency > maximumFrequencyHz)
			{
				continue;
			}

			const float x = xForFrequency(frequency, plot);

			if (frequency > minimumFrequencyHz && frequency < maximumFrequencyHz)
			{
				g.setColour(gridColour);
				g.drawVerticalLine(juce::roundToInt(x), plot.getY(), plot.getBottom());
			}

			if (multiple == 1 && frequency >= 100.0f)
			{
				g.setColour(labelColour);
				g.drawText(formatFrequency(frequency), juce::Rectangle<float>(x - 20.0f, plot.getBottom() + 2.0f, 40.0f, 14.0f), juce::Justification::centred);
			}
		}
	}

	for (int row = 0; row <= numGridRows; ++row)
	{
		const float decibels = maximumDecibels - gridStepDecibels * static_cast<float>(row);
		const float y = yForDecibels(decibels, plot);

		if (decibels < maximumDecibels)
		{
			g.setColour(gridColour);
			g.drawHorizontalLine(juce::roundToInt(y), plot.getX(), plot.getRight());
		}

		g.setColour(labelColour);
		g.drawText(juce::String(juce::roundToInt(decibels)), juce::Rectangle<float>(plot.getX() - 26.0f, y - 7.0f, 22.0f, 14.0f), juce::Justification::centredRight);
	}
}

void SpectrumView::drawRange(juce::Graphics &g, const juce::Rectangle<float> &plot) const
{
	const float heelX = xForFrequency(WahEngine::minimumFrequencyHz, plot);
	const float toeX = xForFrequency(WahEngine::maximumFrequencyHz, plot);

	g.setColour(Palette::darkTeal.withAlpha(0.18f));
	g.fillRect(juce::Rectangle<float>(heelX, plot.getY(), toeX - heelX, plot.getHeight()));

	g.setColour(Palette::darkTeal);
	g.drawLine(heelX, plot.getY(), heelX, plot.getBottom(), 1.0f);
	g.drawLine(toeX, plot.getY(), toeX, plot.getBottom(), 1.0f);

	g.setFont(juce::FontOptions(11.0f));
	g.setColour(Palette::lightGrey.withAlpha(0.8f));
	g.drawText(formatFrequency(WahEngine::minimumFrequencyHz), juce::Rectangle<float>(heelX + 4.0f, plot.getY() + 2.0f, 40.0f, 14.0f), juce::Justification::centredLeft);
	g.drawText(formatFrequency(WahEngine::maximumFrequencyHz), juce::Rectangle<float>(toeX - 44.0f, plot.getY() + 2.0f, 40.0f, 14.0f), juce::Justification::centredRight);
}

void SpectrumView::drawSpectrum(juce::Graphics &g, const juce::Rectangle<float> &plot, const double sampleRate) const
{
	const float binsPerHz = static_cast<float>(fftSize) / static_cast<float>(sampleRate);
	const float nyquistHz = static_cast<float>(sampleRate) * 0.5f;

	juce::Path line;
	bool hasStarted = false;
	float lastX = plot.getX();

	for (float x = plot.getX(); x <= plot.getRight(); x += 0.5f)
	{
		const float lowHz = frequencyForX(x - 0.25f, plot);
		const float highHz = frequencyForX(x + 0.25f, plot);

		if (lowHz > nyquistHz)
		{
			break;
		}

		const float lowBin = lowHz * binsPerHz;
		const float highBin = highHz * binsPerHz;

		// Fewer bins than points: interpolate. More bins than points: average their energy.
		const float decibels = (highBin - lowBin < 1.0f)
								   ? levelAtBin(frequencyForX(x, plot) * binsPerHz)
								   : levelOverBins(lowBin, highBin);

		const float y = yForDecibels(decibels, plot);

		// Not line.isEmpty(): a path holding only a start point still counts as empty.
		if (!hasStarted)
		{
			line.startNewSubPath(x, y);
			hasStarted = true;
		}
		else
		{
			line.lineTo(x, y);
		}

		lastX = x;
	}

	if (!hasStarted)
	{
		return;
	}

	juce::Path area(line);
	area.lineTo(lastX, plot.getBottom());
	area.lineTo(plot.getX(), plot.getBottom());
	area.closeSubPath();

	g.setGradientFill(juce::ColourGradient(Palette::lightTeal.withAlpha(0.35f), 0.0f, plot.getY(), Palette::lightTeal.withAlpha(0.03f), 0.0f, plot.getBottom(), false));
	g.fillPath(area);

	g.setColour(Palette::lightTeal);
	g.strokePath(line, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void SpectrumView::drawCutoff(juce::Graphics &g, const juce::Rectangle<float> &plot) const
{
	const float cutoffHz = processor.getCurrentCutoffHz();
	const float x = xForFrequency(cutoffHz, plot);

	g.setColour(Palette::magenta);
	g.drawLine(x, plot.getY(), x, plot.getBottom(), 1.5f);

	constexpr float labelWidth = 44.0f;
	const bool fitsOnRight = x + 4.0f + labelWidth <= plot.getRight();

	const auto label = fitsOnRight
						   ? juce::Rectangle<float>(x + 4.0f, plot.getY() + 18.0f, labelWidth, 14.0f)
						   : juce::Rectangle<float>(x - 4.0f - labelWidth, plot.getY() + 18.0f, labelWidth, 14.0f);

	g.setFont(juce::FontOptions(11.0f));
	g.drawText(formatFrequency(cutoffHz), label, fitsOnRight ? juce::Justification::centredLeft : juce::Justification::centredRight);
}

void SpectrumView::drawResponse(juce::Graphics &g, const juce::Rectangle<float> &plot) const
{
	const float cutoffHz = processor.getCurrentCutoffHz();
	const float q = processor.getCurrentQ();
	const float mix = processor.getCurrentMix();

	juce::Path curve;

	for (float x = plot.getX(); x <= plot.getRight(); x += 1.0f)
	{
		const float frequency = frequencyForX(x, plot);

		// Analogue response of the normalised band-pass mixed with dry: H = (1 - mix) + mix / (1 + j·Q·(f/fc - fc/f)).
		const float detuning = q * (frequency / cutoffHz - cutoffHz / frequency);
		const float denominator = 1.0f + detuning * detuning;

		const float real = (1.0f - mix) + mix / denominator;
		const float imaginary = -mix * detuning / denominator;

		const float decibels = juce::Decibels::gainToDecibels(std::sqrt(real * real + imaginary * imaginary), minimumDecibels - gridStepDecibels);
		const float y = yForDecibels(decibels, plot);

		if (x == plot.getX())
		{
			curve.startNewSubPath(x, y);
		}
		else
		{
			curve.lineTo(x, y);
		}
	}

	g.setColour(Palette::magenta.withAlpha(0.85f));
	g.strokePath(curve, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

float SpectrumView::xForFrequency(const float frequencyHz, const juce::Rectangle<float> &plot) const
{
	const float proportion = std::log(frequencyHz / minimumFrequencyHz) / std::log(maximumFrequencyHz / minimumFrequencyHz);

	return plot.getX() + proportion * plot.getWidth();
}

float SpectrumView::frequencyForX(const float x, const juce::Rectangle<float> &plot) const
{
	const float proportion = (x - plot.getX()) / plot.getWidth();

	return minimumFrequencyHz * std::pow(maximumFrequencyHz / minimumFrequencyHz, proportion);
}

float SpectrumView::yForDecibels(const float decibels, const juce::Rectangle<float> &plot) const
{
	return juce::jmap(decibels, minimumDecibels, maximumDecibels, plot.getBottom(), plot.getY());
}

float SpectrumView::levelAtBin(const float bin) const
{
	const int index = juce::jlimit(1, numBins - 3, static_cast<int>(bin));
	const float t = juce::jlimit(0.0f, 1.0f, bin - static_cast<float>(index));

	const float p0 = levelsDecibels[index - 1];
	const float p1 = levelsDecibels[index];
	const float p2 = levelsDecibels[index + 1];
	const float p3 = levelsDecibels[index + 2];

	// Catmull-Rom spline through the neighbouring bins.
	const float value = 0.5f * (2.0f * p1 + (p2 - p0) * t + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t * t + (3.0f * p1 - p0 - 3.0f * p2 + p3) * t * t * t);

	return std::max(value, minimumDecibels);
}

float SpectrumView::levelOverBins(const float lowBin, const float highBin) const
{
	const int first = juce::jlimit(0, numBins - 1, static_cast<int>(std::ceil(lowBin)));
	const int last = juce::jlimit(first, numBins - 1, static_cast<int>(highBin));

	float power = 0.0f;

	for (int bin = first; bin <= last; ++bin)
	{
		power += std::pow(10.0f, levelsDecibels[bin] * 0.1f);
	}

	power /= static_cast<float>(last - first + 1);

	return std::max(10.0f * std::log10(power), minimumDecibels);
}

juce::String SpectrumView::formatFrequency(const float frequencyHz)
{
	if (frequencyHz < 1000.0f)
	{
		return juce::String(juce::roundToInt(frequencyHz));
	}

	const float kilohertz = frequencyHz / 1000.0f;

	return std::abs(kilohertz - std::round(kilohertz)) < 0.05f
			   ? juce::String(juce::roundToInt(kilohertz)) + "k"
			   : juce::String(kilohertz, 1) + "k";
}
