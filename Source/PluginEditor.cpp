#include "PluginEditor.h"
using namespace juce;

// ------------------------------------------------------------------ look and feel
MMLookAndFeel::MMLookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, ui::bg);
    setColour (Label::textColourId, ui::text);
    setColour (ComboBox::backgroundColourId, Colour (0xff1c2128));
    setColour (ComboBox::textColourId, ui::text);
    setColour (ComboBox::outlineColourId, Colour (0xff59636f));
    setColour (ComboBox::arrowColourId, ui::text);
    setColour (PopupMenu::backgroundColourId, Colour (0xff1c2128));
    setColour (PopupMenu::textColourId, ui::text);
    setColour (PopupMenu::headerTextColourId, ui::dim);
    setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff4a5868));
    setColour (TextButton::buttonColourId, Colour (0xff222932));
    setColour (TextButton::buttonOnColourId, Colour (0xff566679));
    setColour (TextButton::textColourOffId, ui::text);
    setColour (TextButton::textColourOnId, ui::text);
    setColour (Slider::trackColourId, Colour (0xff8d99a6));
    setColour (Slider::backgroundColourId, Colour (0xff12161a));
    setColour (Slider::thumbColourId, ui::cream);
    setColour (Slider::textBoxTextColourId, ui::text);
    setColour (Slider::textBoxOutlineColourId, Colour (0xff59636f));
    setColour (TooltipWindow::backgroundColourId, Colour (0xff1c2128));
    setColour (TooltipWindow::textColourId, ui::text);
    setColour (MidiKeyboardComponent::keySeparatorLineColourId, Colour (0xff3a3a3a));
}

void MMLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    const auto c = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = (float) jmin (w, h) * 0.5f - 1.0f;
    g.setColour (Colour (0x66000000)); g.fillEllipse (c.x - r + 1.5f, c.y - r + 2.5f, 2 * r, 2 * r);
    g.setGradientFill (ColourGradient (Colour (0xff4a4d52), c.x - r * 0.5f, c.y - r * 0.6f, Colour (0xff060607), c.x + r * 0.7f, c.y + r * 0.8f, true));
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (Colour (0xff6c7077)); g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.0f);
    g.setColour (Colour (0xff0b0b0c)); g.fillEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f);   // recessed top
    g.setColour (Colour (0xff2a2c30)); g.drawEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f, 0.8f);
    const float a = start + pos * (end - start);
    const Point<float> d (std::sin (a), -std::cos (a));
    g.setColour (Colours::white);
    g.drawLine (c.x + d.x * r * 0.28f, c.y + d.y * r * 0.28f, c.x + d.x * r * 0.94f, c.y + d.y * r * 0.94f, 2.6f);
}

void MMLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                                      Slider::SliderStyle st, Slider& s)
{
    if (st != Slider::LinearVertical) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, minPos, maxPos, st, s); return; }
    // cream ribbed wheel seen edge-on, in a slot
    auto slot = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    g.setColour (Colour (0xff0a0c0e)); g.fillRoundedRectangle (slot, 4.0f);
    g.setColour (Colour (0xff59636f)); g.drawRoundedRectangle (slot, 4.0f, 1.0f);
    const float capH = 26.0f;
    const float cy = jlimit (slot.getY() + capH * 0.5f, slot.getBottom() - capH * 0.5f, pos);
    auto capR = Rectangle<float> (slot.getX() + 2.0f, cy - capH * 0.5f, slot.getWidth() - 4.0f, capH);
    g.setGradientFill (ColourGradient (ui::cream.brighter (0.2f), capR.getX(), 0, ui::cream.darker (0.35f), capR.getRight(), 0, false));
    g.fillRoundedRectangle (capR, 3.0f);
    g.setColour (Colour (0x55000000));
    for (float yy = capR.getY() + 3.0f; yy < capR.getBottom() - 1.0f; yy += 3.0f) g.drawHorizontalLine ((int) yy, capR.getX() + 1.0f, capR.getRight() - 1.0f);
    g.setColour (Colour (0xff3a3630)); g.drawRoundedRectangle (capR, 3.0f, 1.0f);
}

// ------------------------------------------------------------------ switch
SwitchControl::SwitchControl (AudioProcessorValueTreeState& apvts, const String& id, int num)
    : attachment (*apvts.getParameter (id), [this] (float v) { index = (int) std::lround (v); repaint(); }), n (num)
{
    attachment.sendInitialUpdate();
}
void SwitchControl::pick (int idx, bool begin)
{
    if (begin) attachment.beginGesture();
    attachment.setValueAsPartOfGesture ((float) idx);
}
void SwitchControl::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1.5f);
    g.setColour (Colour (0xff0a0c0e)); g.fillRoundedRectangle (b, 3.0f);
    g.setColour (ui::line.withAlpha (0.75f)); g.drawRoundedRectangle (b, 3.0f, 1.0f);
    const float sw = b.getWidth() / (float) n;
    auto cap = Rectangle<float> (b.getX() + sw * (float) index + 1.5f, b.getY() + 1.5f, sw - 3.0f, b.getHeight() - 3.0f);
    g.setGradientFill (ColourGradient (ui::cream.brighter (0.25f), cap.getX(), cap.getY(), ui::cream.darker (0.3f), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 2.5f);
    g.setColour (Colour (0x66000000));
    for (int i = -1; i <= 1; ++i) g.drawVerticalLine ((int) (cap.getCentreX() + (float) i * 4.0f), cap.getY() + 3.0f, cap.getBottom() - 3.0f);
    g.setColour (Colour (0xff3a3630)); g.drawRoundedRectangle (cap, 2.5f, 1.0f);
}

// ------------------------------------------------------------------ helpers
static const pid::Spec* specOf (const String& id)
{
    for (auto& s : pid::all()) if (id == s.id) return &s;
    return nullptr;
}

static void drawWave (Graphics& g, Rectangle<float> r, int type)
{
    Path p;
    const float x0 = r.getX(), x1 = r.getRight(), y0 = r.getY(), y1 = r.getBottom(), xm = r.getCentreX();
    if (type == 0)      { p.startNewSubPath (x0, y0); p.lineTo (x1 - 1.5f, y1); p.lineTo (x1 - 1.5f, y0); }          // sawtooth (ramp down)
    else if (type == 1) { p.startNewSubPath (x0, y1); p.lineTo (xm, y0); p.lineTo (x1, y1); }                         // triangle
    else if (type == 2) { p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (xm, y0); p.lineTo (xm, y1); p.lineTo (x1, y1); p.lineTo (x1, y0); } // square
    g.setColour (ui::line); g.strokePath (p, PathStrokeType (1.4f));
}

Slider& MonoMarvelEditor::knob (const String& id, float cx, float cy, const String& caption, const std::vector<std::pair<float, String>>& mk)
{
    const float r = 27.0f;
    auto* s = sliders.add (new Slider (Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox));
    s->setBounds (Rectangle<float> (cx - r, cy - r, 2 * r, 2 * r).toNearestInt());
    s->setLookAndFeel (&lnf);
    s->setRotaryParameters (1.25f * MathConstants<float>::pi, 2.75f * MathConstants<float>::pi, true);
    s->setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (s);
    auto* att = new AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id, *s);
    sliderAtt.add (att);
    if (auto* sp = specOf (id)) s->setDoubleClickReturnValue (true, sp->def);
    for (auto& m : mk) marks.push_back ({ cx, cy, r, m.first, m.second });
    if (caption.isNotEmpty()) cap (caption, cx, cy - r - 28.0f);
    return *s;
}

Slider& MonoMarvelEditor::wheel (const String& id, Rectangle<int> r)
{
    auto* s = sliders.add (new Slider (Slider::LinearVertical, Slider::NoTextBox));
    s->setBounds (r); s->setLookAndFeel (&lnf);
    s->setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (s);
    sliderAtt.add (new AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id, *s));
    if (auto* sp = specOf (id)) s->setDoubleClickReturnValue (true, sp->def);
    return *s;
}

SwitchControl& MonoMarvelEditor::sw (const String& id, float cx, float cy, int n, const String& caption,
                                     std::vector<String> labels, std::vector<int> ic)
{
    const float w = n == 3 ? 66.0f : 46.0f, h = 20.0f;
    auto* s = switches.add (new SwitchControl (proc.apvts, id, n));
    s->setBounds (Rectangle<float> (cx - w * 0.5f, cy - h * 0.5f, w, h).toNearestInt());
    addAndMakeVisible (s);
    if (caption.isNotEmpty()) cap (caption, cx, cy - 25.0f);
    const float sw = w / (float) n;
    for (size_t i = 0; i < labels.size(); ++i)
        captions.push_back ({ labels[i], cx - w * 0.5f + sw * ((float) i + 0.5f), cy + 12.0f, 8.0f, true });
    for (size_t i = 0; i < ic.size(); ++i)
        icons.push_back ({ Rectangle<float> (cx - w * 0.5f + sw * ((float) i + 0.5f) - 6.0f, cy + 24.0f, 12.0f, 8.0f), ic[i] });
    return *s;
}

// ------------------------------------------------------------------ editor
MonoMarvelEditor::MonoMarvelEditor (MonoMarvelProcessor& p)
    : AudioProcessorEditor (&p), proc (p), keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    setSize (kWidth, kBaseHeight);

    const int T = 46;                       // panel top
    panelRect = { 44, T, 1172, 340 };
    const int cy1 = T + 90, cyM = T + 168, cy2 = T + 246;
    const int xs[7] = { 44, 150, 246, 544, 735, 919, 1216 };
    for (int i = 0; i < 6; ++i) frames.push_back ({ { xs[i] + 3, T + 5, xs[i + 1] - xs[i] - 6, 330 }, "", "" });
    frames[1].top = "MOD"; frames[2].top = "OSCILLATOR 1"; frames[2].bottom = "OSCILLATOR 2";
    frames[3].top = "MIXER"; frames[4].top = "FILTER"; frames[5].top = "FILTER CONTOUR"; frames[5].bottom = "LOUDNESS CONTOUR";

    using M = std::vector<std::pair<float, String>>;
    auto lvl = [] { M m; for (int v : { 0, 2, 4, 6, 8, 10 }) m.push_back ({ v / 10.0f, String (v) }); return m; };
    const M tuneM { { 1 / 6.0f, "-2" }, { 2 / 6.0f, "-1" }, { 0.5f, "0" }, { 4 / 6.0f, "1" }, { 5 / 6.0f, "2" } };
    const M glideM { { 0.0f, "0" }, { 0.2f, "2" }, { 0.5f, "5" }, { 0.8f, "8" }, { 1.0f, "10" } };
    auto rp = [] (float hz) { return std::log (hz / 0.26f) / std::log (31.0f / 0.26f); };
    const M rateM { { rp (0.3f), ".3" }, { rp (1.0f), "1" }, { rp (3.0f), "3" }, { rp (6.0f), "6" }, { rp (10.0f), "10" }, { rp (30.0f), "30" } };
    const M cutM { { 0.0f, "-5" }, { 0.2f, "-3" }, { 0.5f, "0" }, { 0.8f, "3" }, { 1.0f, "5" } };
    const M intM { { 0.0f, "P5" }, { 0.5f - 3.0f / 14.0f, "m3" }, { 0.5f, "UNISON" }, { 0.5f + 3.0f / 14.0f, "m3" }, { 1.0f, "P5" } };
    M timeM;
    for (auto [s, t] : std::vector<std::pair<float, const char*>> { { 0.001f, "1" }, { 0.01f, "10" }, { 0.1f, "100" }, { 0.4f, "400" }, { 0.7f, "700" },
                                                                    { 1.0f, "1" }, { 1.5f, "1.5" }, { 3.0f, "3" }, { 10.0f, "10" } })
        timeM.push_back ({ mm::TimeScale::position (s), t });

    // --- TUNE / GLIDE
    knob ("tune", 97, (float) cy1, "TUNE", tuneM);
    knob ("glide", 97, (float) cy2, "GLIDE", glideM);
    // --- MOD
    knob ("lfoRate", 198, (float) cy1, "RATE", rateM);
    sw ("lfoShape", 198, (float) cy2, 2, "SHAPE", {}, { 1, 2 });
    // --- oscillator mod switch straddling the MOD / OSC frame, with its line across the oscillator section
    sw ("modOsc", 246, (float) cyM, 2, "OSCILLATOR MOD", { "OFF", "ON" });
    rules.push_back ({ 272.0f, (float) cyM, 540.0f, (float) cyM });
    // --- OSCILLATOR 1 (top row) and 2 (bottom row)
    sw ("oct1", 306, (float) cy1 + 6, 3, "OCTAVE", { "32'", "16'", "8'" });
    sw ("sync", 395, (float) cy1 + 6, 2, "", { "OFF", "ON" });
    cap ("SYNC", 395, (float) cy1 - 32.0f);
    cap ("OSC 2 TO OSC 1", 395, (float) cy1 - 21.0f, 7.5f);
    sw ("wave1", 484, (float) cy1 + 6, 3, "WAVEFORM", {}, { 0, 1, 2 });
    sw ("oct2", 306, (float) cy2, 3, "OCTAVE", { "16'", "8'", "4'" });
    knob ("interval", 395, (float) cy2, "", intM);
    cap ("INTERVAL", 395, (float) cy2 - 66.0f);
    sw ("wave2", 484, (float) cy2, 3, "WAVEFORM", {}, { 0, 1, 2 });
    // --- MIXER
    knob ("mixOsc1", 594, (float) cy1, "OSCILLATOR 1", lvl());
    knob ("mixOsc2", 594, (float) cy2, "OSCILLATOR 2", lvl());
    knob ("volume", 668, (float) cyM, "MASTER VOLUME", lvl());
    sw ("modVcf", 704, (float) cy1 - 18, 2, "FILTER MOD", { "OFF", "ON" });
    sw ("kbdTrack", 686, (float) T + 296, 3, "FILTER KBD TRACKING", { "OFF", "HALF", "FULL" });
    // --- FILTER
    knob ("contourAmt", 868, (float) cy1, "CONTOUR AMOUNT", lvl());
    knob ("cutoff", 800, (float) cyM, "CUTOFF FREQUENCY", cutM);
    knob ("emphasis", 868, (float) cy2, "EMPHASIS", lvl());
    cap ("SELF OSCILLATE", 868, (float) cy2 + 40.0f, 7.5f);
    // --- CONTOURS
    const float cxs[3] = { 969, 1068, 1167 };
    const char* nm[3] = { "ATTACK", "DECAY/RELEASE", "SUSTAIN" };
    const char* fid[3] = { "fAttack", "fDecay", "fSustain" };
    const char* lid[3] = { "lAttack", "lDecay", "lSustain" };
    for (int i = 0; i < 3; ++i)
    {
        knob (fid[i], cxs[i], (float) cy1, nm[i], i == 2 ? lvl() : timeM);
        knob (lid[i], cxs[i], (float) cy2, nm[i], i == 2 ? lvl() : timeM);
    }
    sw ("release", 1068, (float) cyM, 2, "RELEASE", { "OFF", "ON" });
    rules.push_back ({ 925.0f, (float) cyM, 1043.0f, (float) cyM });
    rules.push_back ({ 1093.0f, (float) cyM, 1210.0f, (float) cyM });

    // --- performance controls (wheels), below the panel
    wheelBox = { 44, 396, 120, 132 };
    wheel ("pitchWheel", { 68, 424, 34, 96 }).onDragEnd = [this]
    {
        if (auto* q = proc.apvts.getParameter ("pitchWheel")) q->setValueNotifyingHost (q->convertTo0to1 (0.0f));
    };
    wheel ("modWheel", { 112, 424, 34, 96 });

    // --- preset bar
    for (auto* c : { (Component*) &prevBtn, (Component*) &nextBtn, (Component*) &saveBtn, (Component*) &initBtn, (Component*) &optionsBtn, (Component*) &serviceBtn, (Component*) &presetBox })
    { c->setLookAndFeel (&lnf); addAndMakeVisible (c); }
    optionsBtn.setClickingTogglesState (false); serviceBtn.setClickingTogglesState (false);
    prevBtn.setBounds (360, 9, 28, 26); presetBox.setBounds (392, 9, 300, 26); nextBtn.setBounds (696, 9, 28, 26);
    saveBtn.setBounds (732, 9, 60, 26); initBtn.setBounds (796, 9, 60, 26);
    optionsBtn.setBounds (1010, 9, 100, 26); serviceBtn.setBounds (1114, 9, 100, 26);
    presetBox.setTextWhenNothingSelected ("Init");
    refreshPresetMenu();
    presetBox.onChange = [this] { applyPreset (presetBox.getSelectedId()); };
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    initBtn.onClick = [this] { proc.resetAllToDefault (false); proc.setCurrentPresetName ("Init"); presetBox.setText ("Init", dontSendNotification); lastPresetId = 1; };
    saveBtn.onClick = [this] { promptSave(); };
    optionsBtn.onClick = [this] { setDrawer (! showOptions, showService); };
    serviceBtn.onClick = [this] { setDrawer (showOptions, ! showService); };

    // --- keyboard F2..C5 (32 keys)
    keyboard.setLookAndFeel (&lnf);
    keyboard.setAvailableRange (mm::kLowNote, mm::kHighNote);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setKeyWidth (1040.0f / 19.0f);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setLowestVisibleKey (mm::kLowNote);
    keyboard.setBounds (176, 396, 1040, 132);
    addAndMakeVisible (keyboard);

    layoutDrawer();
    startTimerHz (20);
}

MonoMarvelEditor::~MonoMarvelEditor()
{
    setLookAndFeel (nullptr);
    for (auto* s : sliders) s->setLookAndFeel (nullptr);
    for (auto* c : { (Component*) &prevBtn, (Component*) &nextBtn, (Component*) &saveBtn, (Component*) &initBtn, (Component*) &optionsBtn, (Component*) &serviceBtn, (Component*) &presetBox, (Component*) &keyboard, (Component*) &resetBtn })
        c->setLookAndFeel (nullptr);
    for (auto* c : drawerControls) c->setLookAndFeel (nullptr);
    for (auto* c : drawerCombos) c->setLookAndFeel (nullptr);
}

void MonoMarvelEditor::timerCallback()
{
    if (proc.currentPresetName() != presetBox.getText() && presetBox.getSelectedId() == 0) presetBox.setText (proc.currentPresetName(), dontSendNotification);
}

// ------------------------------------------------------------------ presets
void MonoMarvelEditor::refreshPresetMenu()
{
    presetBox.clear (dontSendNotification);
    presetBox.addSectionHeading ("Factory");
    for (int i = 0; i < proc.numFactoryPresets(); ++i) presetBox.addItem (proc.factoryName (i), i + 1);
    const auto users = proc.userPresetNames();
    if (users.size() > 0) { presetBox.addSectionHeading ("User"); for (int i = 0; i < users.size(); ++i) presetBox.addItem (users[i], 1000 + i); }
    const auto cur = proc.currentPresetName();
    int id = 0;
    for (int i = 0; i < proc.numFactoryPresets(); ++i) if (proc.factoryName (i) == cur) id = i + 1;
    for (int i = 0; i < users.size(); ++i) if (users[i] == cur) id = 1000 + i;
    if (id != 0) presetBox.setSelectedId (id, dontSendNotification); else presetBox.setText (cur, dontSendNotification);
    lastPresetId = id;
}

void MonoMarvelEditor::applyPreset (int id)
{
    if (id <= 0) return;
    if (id < 1000) proc.loadFactoryPreset (id - 1);
    else { const auto users = proc.userPresetNames(); if (id - 1000 < users.size()) proc.loadUserPreset (users[id - 1000]); }
    lastPresetId = id;
}

void MonoMarvelEditor::stepPreset (int delta)
{
    const int n = proc.numFactoryPresets();
    int cur = (lastPresetId >= 1 && lastPresetId <= n) ? lastPresetId - 1 : -1;
    cur = (cur + delta + n) % n;
    presetBox.setSelectedId (cur + 1, sendNotification);
}

void MonoMarvelEditor::promptSave()
{
    auto* aw = new AlertWindow ("Save preset", "Preset name:", MessageBoxIconType::NoIcon, this);
    aw->addTextEditor ("name", proc.currentPresetName() == "Init" ? String() : proc.currentPresetName());
    aw->addButton ("Save", 1, KeyPress (KeyPress::returnKey)); aw->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    aw->enterModalState (true, ModalCallbackFunction::create ([this, aw] (int r)
    {
        if (r == 1) { proc.saveUserPreset (aw->getTextEditorContents ("name")); refreshPresetMenu(); }
        delete aw;
    }), false);
}

// ------------------------------------------------------------------ drawer (options + service)
void MonoMarvelEditor::setDrawer (bool options, bool service)
{
    showOptions = options; showService = service;
    optionsBtn.setToggleState (options, dontSendNotification); serviceBtn.setToggleState (service, dontSendNotification);
    setSize (kWidth, kBaseHeight + ((options || service) ? kDrawerHeight : 0));
    resetBtn.setVisible (service);
    for (auto* c : drawerControls) c->setVisible ((c->getProperties()["area"] == "options" && options) || (c->getProperties()["area"] == "service" && service));
    for (auto* l : drawerLabels)   l->setVisible ((l->getProperties()["area"] == "options" && options) || (l->getProperties()["area"] == "service" && service));
    for (auto* c : drawerCombos)   c->setVisible (options);
    repaint();
}

void MonoMarvelEditor::layoutDrawer()
{
    const int y0 = kBaseHeight + 34;
    optionsArea = { 16, kBaseHeight + 4, 396, kDrawerHeight - 8 };
    serviceArea = { 424, kBaseHeight + 4, 820, kDrawerHeight - 8 };
    auto add = [&] (const char* id, int col, int row, int colW, int x0, const char* area)
    {
        const pid::Spec* spec = specOf (id);
        auto* lab = drawerLabels.add (new Label ({}, spec->name));
        lab->setFont (FontOptions (11.0f)); lab->setColour (Label::textColourId, ui::text); lab->getProperties().set ("area", area);
        lab->setBounds (x0 + col * colW, y0 + row * 28, 172, 22); addAndMakeVisible (lab);
        if (spec->kind == pid::Kind::Choice)
        {
            auto* cb = drawerCombos.add (new ComboBox()); cb->setLookAndFeel (&lnf);
            int i = 1; for (auto& c : StringArray::fromTokens (spec->choices, "|", "")) cb->addItem (c, i++);
            cb->setBounds (x0 + col * colW + 176, y0 + row * 28, 150, 22); addAndMakeVisible (cb);
            comboAtt.add (new AudioProcessorValueTreeState::ComboBoxAttachment (proc.apvts, id, *cb));
            return;
        }
        auto* s = new Slider (Slider::LinearHorizontal, Slider::TextBoxRight);
        s->setLookAndFeel (&lnf); s->setTextBoxStyle (Slider::TextBoxRight, false, 64, 20);
        s->getProperties().set ("area", area);
        s->setBounds (x0 + col * colW + 176, y0 + row * 28, colW - 186, 22); addAndMakeVisible (s);
        drawerControls.add (s);
        sliderAtt.add (new AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id, *s));
        s->setDoubleClickReturnValue (true, spec->def);
        s->setNumDecimalPlacesToDisplay (spec->step < 0.01f ? 4 : (spec->step < 1.0f ? 2 : 0));
    };
    int r = 0;
    for (const char* id : { "ageYear", "masterTune", "velocity", "outOfRange" }) add (id, 0, r++, 396, 16, "options");
    const char* sv[] = { "svRange1", "svScale1", "svHiEnd1", "svRange2", "svScale2", "svHiEnd2", "svKbdScale", "svFilterScale", "svFilterFreq", "svEmphasis", "svVca" };
    for (int i = 0; i < 11; ++i) add (sv[i], i / 6, i % 6, 400, 424, "service");
    addAndMakeVisible (resetBtn); resetBtn.setLookAndFeel (&lnf);
    resetBtn.setBounds (serviceArea.getRight() - 160, kBaseHeight + 8, 150, 22);
    resetBtn.onClick = [this]
    {
        for (const auto& s : pid::all()) if (pid::isService (s.id))
            if (auto* p = proc.apvts.getParameter (s.id)) p->setValueNotifyingHost (p->convertTo0to1 (s.def));
    };
    setDrawer (false, false);
}

// ------------------------------------------------------------------ painting
void MonoMarvelEditor::paint (Graphics& g)
{
    g.fillAll (ui::bg);
    // top bar
    g.setColour (ui::text); g.setFont (FontOptions (24.0f, Font::bold));
    g.drawText ("MonoMarvel-1", 48, 4, 220, 30, Justification::centredLeft);
    g.setColour (ui::dim); g.setFont (FontOptions (11.0f));
    g.drawText ("PLEXIS Labs", 50, 28, 160, 14, Justification::centredLeft);

    // wooden cheeks
    for (int side = 0; side < 2; ++side)
    {
        auto w = Rectangle<float> (side ? 1218.0f : 0.0f, 46.0f, side ? 42.0f : 42.0f, (float) kBaseHeight - 46.0f);
        g.setGradientFill (ColourGradient (Colour (0xffb07a46), w.getX(), 0, Colour (0xff7a4a26), w.getRight(), 0, false));
        g.fillRect (w);
        g.setColour (Colour (0x22000000));
        for (float y = w.getY() + 3.0f; y < w.getBottom(); y += 5.0f + std::fmod (y * 0.37f, 3.0f)) g.drawHorizontalLine ((int) y, w.getX(), w.getRight());
    }
    // panel
    auto pr = panelRect.toFloat();
    g.setGradientFill (ColourGradient (ui::panelHi, pr.getX(), pr.getY(), ui::panel, pr.getX(), pr.getBottom(), false));
    g.fillRect (pr);
    { Random rnd (7); g.setColour (Colour (0x0cffffff)); for (int i = 0; i < 2500; ++i) g.fillRect (pr.getX() + rnd.nextFloat() * pr.getWidth(), pr.getY() + rnd.nextFloat() * pr.getHeight(), 1.0f, 1.0f); }
    g.setColour (ui::line); g.drawRect (pr, 1.5f);

    for (auto& f : frames)
    {
        g.setColour (ui::line); g.drawRoundedRectangle (f.r.toFloat(), 7.0f, 1.2f);
        g.setFont (FontOptions (11.5f, Font::bold));
        if (f.top.isNotEmpty())    g.drawText (f.top, f.r.getX(), f.r.getY() + 5, f.r.getWidth(), 14, Justification::centred);
        if (f.bottom.isNotEmpty()) g.drawText (f.bottom, f.r.getX(), f.r.getBottom() - 20, f.r.getWidth(), 14, Justification::centred);
    }
    g.setColour (ui::line);
    for (auto& l : rules) g.drawLine (l, 1.2f);

    for (auto& c : captions)
    {
        g.setColour (ui::text); g.setFont (FontOptions (c.size, c.bold ? Font::bold : Font::plain));
        g.drawText (c.s, Rectangle<float> (c.cx - 70.0f, c.y, 140.0f, 12.0f).toNearestInt(), Justification::centred);
    }
    for (auto& ic : icons) drawWave (g, ic.r, ic.type);

    // knob legends
    for (auto& m : marks)
    {
        const float a = 1.25f * MathConstants<float>::pi + m.p * 1.5f * MathConstants<float>::pi;
        const Point<float> d (std::sin (a), -std::cos (a));
        g.setColour (ui::line); g.fillEllipse (m.cx + d.x * (m.r + 4.0f) - 1.0f, m.cy + d.y * (m.r + 4.0f) - 1.0f, 2.0f, 2.0f);
        const bool wide = m.text.length() > 3;
        g.setFont (FontOptions (wide ? 7.5f : 9.0f, Font::bold));
        const float rr = m.r + (wide ? 14.0f : 11.0f);
        g.drawText (m.text, Rectangle<float> (m.cx + d.x * rr - 15.0f, m.cy + d.y * rr - 6.0f, 30.0f, 12.0f).toNearestInt(), Justification::centred);
    }

    // performance controls box
    g.setColour (ui::panel); g.fillRoundedRectangle (wheelBox.toFloat(), 6.0f);
    g.setColour (ui::line); g.drawRoundedRectangle (wheelBox.toFloat(), 6.0f, 1.2f);
    g.setFont (FontOptions (8.5f, Font::bold));
    g.drawText ("PERFORMANCE", wheelBox.getX() + 18, wheelBox.getY() + 4, wheelBox.getWidth() - 20, 11, Justification::centred);
    g.drawText ("CONTROLS", wheelBox.getX() + 18, wheelBox.getY() + 14, wheelBox.getWidth() - 20, 11, Justification::centred);
    g.setColour (Colour (0xffe0302a)); g.fillEllipse ((float) wheelBox.getX() + 8.0f, (float) wheelBox.getY() + 8.0f, 7.0f, 7.0f);
    g.setColour (Colour (0x55ff6a50)); g.fillEllipse ((float) wheelBox.getX() + 5.0f, (float) wheelBox.getY() + 5.0f, 13.0f, 13.0f);
    g.setColour (ui::text); g.setFont (FontOptions (7.5f, Font::bold));
    g.drawText ("PITCH", 62, 520, 46, 10, Justification::centred);
    g.drawText ("MODULATION", 94, 520, 70, 10, Justification::centred);

    if (showOptions || showService)
    {
        g.setColour (Colour (0xff1a1f26)); g.fillRect (0, kBaseHeight, kWidth, kDrawerHeight);
        g.setFont (FontOptions (12.0f, Font::bold));
        if (showOptions) { g.setColour (ui::line); g.drawRoundedRectangle (optionsArea.toFloat(), 6.0f, 1.0f); g.setColour (ui::text); g.drawText ("OPTIONS (off the faceplate)", optionsArea.getX() + 10, optionsArea.getY() + 6, 300, 18, Justification::centredLeft); }
        if (showService) { g.setColour (ui::line); g.drawRoundedRectangle (serviceArea.toFloat(), 6.0f, 1.0f); g.setColour (ui::text); g.drawText ("SERVICE (trimmers; defaults = nominal values)", serviceArea.getX() + 10, serviceArea.getY() + 6, 400, 18, Justification::centredLeft); }
    }
}
