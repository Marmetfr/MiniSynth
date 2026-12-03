#include "PluginEditor.h"

MiniSynthEditor::MiniSynthEditor(MiniSynthProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(500, 340);

    const char* names[4] = { "Sinus", "Carre", "Dent de scie", "Triangle" };
    for (int i = 0; i < 4; ++i)
    {
        waveButtons[i].setButtonText(names[i]);
        waveButtons[i].onClick = [this, i] { selectWave(i); };
        addAndMakeVisible(waveButtons[i]);
    }

    auto setupSlider = [this](juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
        addAndMakeVisible(s);
        l.setText(text, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(l);
    };

    setupSlider(volumeSlider, volumeLabel, "Volume");
    setupSlider(attackSlider, attackLabel, "Attaque");
    setupSlider(releaseSlider, releaseLabel, "Relachement");

    volumeAtt  = std::make_unique<SliderAttachment>(processor.apvts, "volume", volumeSlider);
    attackAtt  = std::make_unique<SliderAttachment>(processor.apvts, "attack", attackSlider);
    releaseAtt = std::make_unique<SliderAttachment>(processor.apvts, "release", releaseSlider);

    startTimerHz(15);
}

MiniSynthEditor::~MiniSynthEditor()
{
    stopTimer();
}

void MiniSynthEditor::selectWave(int index)
{
    if (auto* param = processor.apvts.getParameter("wave"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1((float) index));
        param->endChangeGesture();
    }
    repaint();
}

void MiniSynthEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff202428));

    g.setColour(juce::Colours::white);
    g.setFont(20.0f);
    g.drawText("MiniSynth", 0, 8, getWidth(), 28, juce::Justification::centred);

    // Zone d'affichage de l'onde
    auto area = juce::Rectangle<float>(20.0f, 100.0f, (float) getWidth() - 40.0f, 80.0f);
    g.setColour(juce::Colour(0xff101214));
    g.fillRoundedRectangle(area, 6.0f);
    g.setColour(juce::Colours::grey);
    g.drawRoundedRectangle(area, 6.0f, 1.0f);

    const int wave = (int) processor.getWaveShape();

    juce::Path path;
    const int steps = 200;
    for (int i = 0; i <= steps; ++i)
    {
        const float t = (float) i / (float) steps;
        const float ph = std::fmod(t * 2.0f, 1.0f);   // 2 cycles affichés
        float v = 0.0f;
        switch (wave)
        {
            case 0: v = std::sin(ph * juce::MathConstants<float>::twoPi); break;
            case 1: v = ph < 0.5f ? 1.0f : -1.0f; break;
            case 2: v = 2.0f * ph - 1.0f; break;
            case 3: v = 4.0f * std::abs(ph - 0.5f) - 1.0f; break;
        }
        const float x = area.getX() + t * area.getWidth();
        const float y = area.getCentreY() - v * (area.getHeight() * 0.4f);
        if (i == 0) path.startNewSubPath(x, y); else path.lineTo(x, y);
    }
    g.setColour(juce::Colour(0xff4fc3f7));
    g.strokePath(path, juce::PathStrokeType(2.0f));

    // Met en évidence le bouton actif
    for (int i = 0; i < 4; ++i)
    {
        waveButtons[i].setColour(juce::TextButton::buttonColourId,
            i == wave ? juce::Colour(0xff4fc3f7) : juce::Colour(0xff3a3f45));
        waveButtons[i].setColour(juce::TextButton::textColourOffId,
            i == wave ? juce::Colours::black : juce::Colours::white);
    }
}

void MiniSynthEditor::resized()
{
    auto area = getLocalBounds().reduced(20);
    area.removeFromTop(40);

    // Rangée de boutons
    auto buttonRow = area.removeFromTop(40);
    // (la zone d'onde est dessinée entre y=100 et y=180)
    const int bw = buttonRow.getWidth() / 4;
    for (int i = 0; i < 4; ++i)
        waveButtons[i].setBounds(buttonRow.removeFromLeft(bw).reduced(4));

    // Rotatifs en bas
    auto knobs = getLocalBounds().withTrimmedTop(195).reduced(20);
    const int kw = knobs.getWidth() / 3;

    auto place = [&](juce::Slider& s, juce::Label& l)
    {
        auto col = knobs.removeFromLeft(kw);
        l.setBounds(col.removeFromTop(20));
        s.setBounds(col.reduced(10));
    };
    place(volumeSlider, volumeLabel);
    place(attackSlider, attackLabel);
    place(releaseSlider, releaseLabel);
}
