#include "ActivationPanel.h"

using namespace juce;

ActivationPanel::ActivationPanel (RemoteLicenseClient& licenseToUse)
    : license (licenseToUse)
{
    setOpaque (true);
    setInterceptsMouseClicks (true, true);

    heading.setText ("MIX AURA", dontSendNotification);
    heading.setJustificationType (Justification::centred);
    heading.setFont (Font (FontOptions (34.0f, Font::bold)));
    heading.setColour (Label::textColourId, Colour (0xffffd36a));
    addAndMakeVisible (heading);

    subheading.setText ("AUTO TUNE 007  |  ATIVAÇÃO", dontSendNotification);
    subheading.setJustificationType (Justification::centred);
    subheading.setFont (Font (FontOptions (17.0f, Font::bold)));
    subheading.setColour (Label::textColourId, Colours::white);
    addAndMakeVisible (subheading);

    identityLabel.setText ("ATIVAÇÃO REMOTA SEGURA · HTTPS", dontSendNotification);
    identityLabel.setJustificationType (Justification::centred);
    identityLabel.setColour (Label::textColourId, Colour (0xffe4c47b));
    addAndMakeVisible (identityLabel);

    instructions.setText ("Informe o e-mail utilizado na compra e sua chave individual.\n"
                          "A licença é validada online pelo servidor Mix Aura.",
                          dontSendNotification);
    instructions.setJustificationType (Justification::centred);
    instructions.setColour (Label::textColourId, Colour (0xffd0d0d0));
    addAndMakeVisible (instructions);

    emailField.setMultiLine (false);
    emailField.setReturnKeyStartsNewLine (false);
    emailField.setTextToShowWhenEmpty ("E-mail utilizado na compra", Colour (0xff858585));
    emailField.setSelectAllWhenFocused (true);
    emailField.setJustification (Justification::centred);
    addAndMakeVisible (emailField);

    keyField.setMultiLine (false);
    keyField.setReturnKeyStartsNewLine (false);
    keyField.setTextToShowWhenEmpty ("MXAU-XXXXX-XXXXX-XXXXX-XXXXX", Colour (0xff858585));
    keyField.setSelectAllWhenFocused (true);
    keyField.setJustification (Justification::centred);
    addAndMakeVisible (keyField);

    activateButton.onClick = [this]
    {
        const auto email = emailField.getText().trim();
        const auto key = keyField.getText().trim();
        if (email.isEmpty() || key.isEmpty())
        {
            setStatus ("Informe o e-mail da compra e a chave de licença.", Colour (0xffffb45c));
            return;
        }

        activateButton.setEnabled (false);
        license.activate (email, key);
    };
    addAndMakeVisible (activateButton);

    status.setJustificationType (Justification::centred);
    status.setColour (Label::textColourId, Colour (0xffffb45c));
    status.setFont (Font (FontOptions (13.0f, Font::bold)));
    addAndMakeVisible (status);

    license.addChangeListener (this);
    changeListenerCallback (nullptr);
}

ActivationPanel::~ActivationPanel()
{
    license.removeChangeListener (this);
}

void ActivationPanel::setStatus (const String& message, Colour colour)
{
    status.setText (message, dontSendNotification);
    status.setColour (Label::textColourId, colour);
}

void ActivationPanel::changeListenerCallback (ChangeBroadcaster*)
{
    activateButton.setEnabled (! license.isBusy());
    if (license.isLicensed())
        keyField.clear();
    setStatus (license.getStatus(), license.isLicensed() ? Colour (0xff8de0a1) : Colour (0xffffb45c));
}

void ActivationPanel::paint (Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.fillAll (Colour (0xff100d16));

    g.setGradientFill (ColourGradient (Colour (0xff302013), bounds.getCentreX(), 0.0f,
                                       Colour (0xff100d16), bounds.getCentreX(), bounds.getBottom(), false));
    g.fillRoundedRectangle (bounds.reduced (24.0f), 18.0f);

    auto card = bounds.reduced (juce::jmax (26.0f, bounds.getWidth() * 0.13f),
                                juce::jmax (26.0f, bounds.getHeight() * 0.12f));
    g.setColour (Colour (0xff211a25));
    g.fillRoundedRectangle (card, 16.0f);
    g.setColour (Colour (0xffb88c38).withAlpha (0.75f));
    g.drawRoundedRectangle (card, 16.0f, 1.5f);
}

void ActivationPanel::resized()
{
    auto area = getLocalBounds();
    const int cardW = jmin (620, area.getWidth() - 48);
    const int x = (area.getWidth() - cardW) / 2;
    const int top = jmax (50, (area.getHeight() - 390) / 2);
    auto row = [&] (int y, int h) { return Rectangle<int> (x + 36, top + y, cardW - 72, h); };

    heading.setBounds (row (32, 46));
    subheading.setBounds (row (82, 28));
    identityLabel.setBounds (row (122, 24));
    instructions.setBounds (row (151, 48));
    emailField.setBounds (row (207, 38));
    keyField.setBounds (row (252, 38));
    activateButton.setBounds (row (300, 42));
    status.setBounds (row (350, 44));
}
