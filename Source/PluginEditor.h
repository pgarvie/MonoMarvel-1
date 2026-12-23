#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace ui
{
// Faceplate palette: dark blue-grey textured panel, white line art / lettering, black knobs, cream switch caps, wooden cheeks.
inline const juce::Colour panel   { 0xff2b323c };
inline const juce::Colour panelHi { 0xff343c48 };
inline const juce::Colour line    { 0xffe9edf0 };
inline const juce::Colour text    { 0xfff2f4f5 };
inline const juce::Colour dim     { 0xffaab2bb };
inline const juce::Colour cream   { 0xffe6dfc8 };
inline const juce::Colour bg      { 0xff14171b };
}

class MMLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MMLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
};

// Sliding-cap panel switch (2 or 3 positions) bound to a choice / bool parameter.
class SwitchControl : public juce::Component
{
public:
    SwitchControl (juce::AudioProcessorValueTreeState&, const juce::String& paramId, int numPositions);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { pick (slotAt (e.position.x), true); }
    void mouseDrag (const juce::MouseEvent& e) override { pick (slotAt (e.position.x), false); }
    void mouseUp (const juce::MouseEvent&) override { attachment.endGesture(); }
private:
    int slotAt (float x) const { return juce::jlimit (0, n - 1, (int) (x / (float) getWidth() * (float) n)); }
    void pick (int idx, bool begin);
    juce::ParameterAttachment attachment;
    int n, index = 0;
};

class MonoMarvelEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MonoMarvelEditor (MonoMarvelProcessor&);
    ~MonoMarvelEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override {}
    static constexpr int kWidth = 1260, kBaseHeight = 540, kDrawerHeight = 214;
    void setDrawer (bool options, bool service);   // used by the screenshot tool too

private:
    struct Mark { float cx, cy, r, p; juce::String text; };
    struct Caption { juce::String s; float cx, y; float size; bool bold; };
    struct Icon { juce::Rectangle<float> r; int type; };
    struct Frame { juce::Rectangle<int> r; juce::String top, bottom; };

    void timerCallback() override;
    void layoutDrawer();
    void refreshPresetMenu();
    void applyPreset (int menuId);
    void stepPreset (int delta);
    void promptSave();

    juce::Slider& knob (const juce::String& id, float cx, float cy, const juce::String& caption, const std::vector<std::pair<float, juce::String>>& marks);
    juce::Slider& wheel (const juce::String& id, juce::Rectangle<int> r);
    SwitchControl& sw (const juce::String& id, float cx, float cy, int n, const juce::String& caption,
                       std::vector<juce::String> labels, std::vector<int> icons = {});
    void cap (const juce::String& s, float cx, float y, float size = 9.5f, bool bold = true) { captions.push_back ({ s, cx, y, size, bold }); }

    MonoMarvelProcessor& proc;
    MMLookAndFeel lnf;
    std::vector<Mark> marks; std::vector<Caption> captions; std::vector<Icon> icons; std::vector<Frame> frames;
    std::vector<juce::Line<float>> rules;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<SwitchControl> switches;
    juce::OwnedArray<juce::Label> drawerLabels;
    juce::OwnedArray<juce::Component> drawerControls;
    juce::OwnedArray<juce::ComboBox> drawerCombos;
    // attachments must be destroyed BEFORE the components they observe: declared last
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAtt;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAtt;

    juce::Rectangle<int> panelRect, wheelBox, optionsArea, serviceArea;
    juce::ComboBox presetBox; juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "Save" }, initBtn { "Init" },
                   optionsBtn { "OPTIONS" }, serviceBtn { "SERVICE" }, resetBtn { "Reset to nominal" };
    juce::MidiKeyboardComponent keyboard;
    bool showOptions = false, showService = false;
    int lastPresetId = 1;
};
