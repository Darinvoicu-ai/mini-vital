#include "PluginEditor.h"

MiniVitalAudioProcessorEditor::MiniVitalAudioProcessorEditor(MiniVitalAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 620);
    logo.setText("mini vital", juce::dontSendNotification); logo.setFont(juce::Font(juce::FontOptions(34.0f, juce::Font::bold))); logo.setColour(juce::Label::textColourId, juce::Colour(0xff53f4ff)); addAndMakeVisible(logo);
    subtitle.setText("NEON WAVETABLE SYNTH  /  SIMPLE SOUND DESIGN", juce::dontSendNotification); subtitle.setFont(juce::Font(juce::FontOptions(11.0f))); subtitle.setColour(juce::Label::textColourId, juce::Colour(0xff9babc9)); addAndMakeVisible(subtitle);
    presetLabel.setText("PRESET", juce::dontSendNotification); presetLabel.setColour(juce::Label::textColourId, juce::Colour(0xffaab8d2)); presetLabel.setFont(juce::Font(juce::FontOptions(11.0f,juce::Font::bold))); addAndMakeVisible(presetLabel);
    presetBox.addItemList(MiniVitalAudioProcessor::getPresetNames(),1); presetBox.setSelectedId(1); presetBox.onChange=[this]{ processor.loadPreset(presetBox.getSelectedItemIndex()); }; addAndMakeVisible(presetBox);
    wave1Box.addItemList({"Sine","Saw","Square","Triangle"},1); wave2Box.addItemList({"Sine","Saw","Square","Triangle"},1); addAndMakeVisible(wave1Box); addAndMakeVisible(wave2Box);
    wave1Attachment=std::make_unique<ComboAttachment>(processor.parameters,"wave1",wave1Box); wave2Attachment=std::make_unique<ComboAttachment>(processor.parameters,"wave2",wave2Box);
    auto add = [this](juce::Slider& s,juce::Label& l,const char* id,const char* name,const char* suffix="") { setupSlider(s,l,name,suffix); sliderAttachments.push_back(std::make_unique<SliderAttachment>(processor.parameters,id,s)); };
    add(mix,mixL,"mix","OSC MIX"); add(detune,detuneL,"detune","DETUNE"," ct"); add(sub,subL,"sub","SUB"); add(cutoff,cutoffL,"cutoff","CUTOFF"," Hz"); add(resonance,resonanceL,"res","RESONANCE");
    add(attack,attackL,"attack","ATTACK"," s"); add(decay,decayL,"decay","DECAY"," s"); add(sustain,sustainL,"sustain","SUSTAIN"); add(release,releaseL,"release","RELEASE"," s");
    add(drive,driveL,"drive","DRIVE"); add(chorus,chorusL,"chorus","CHORUS"); add(delay,delayL,"delay","DELAY"); add(reverb,reverbL,"reverb","REVERB"); add(master,masterL,"master","MASTER");
}
void MiniVitalAudioProcessorEditor::setupSlider(juce::Slider& s,juce::Label& l,const juce::String& name,const juce::String& suffix)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,72,18); s.setTextValueSuffix(suffix);
    s.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff46eaff)); s.setColour(juce::Slider::rotarySliderOutlineColourId,juce::Colour(0xff27364e)); s.setColour(juce::Slider::thumbColourId,juce::Colour(0xffc66bff)); s.setColour(juce::Slider::textBoxTextColourId,juce::Colour(0xffe6f4ff)); s.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff101a2b)); s.setColour(juce::Slider::textBoxOutlineColourId,juce::Colour(0xff263954)); addAndMakeVisible(s);
    l.setText(name,juce::dontSendNotification); l.setJustificationType(juce::Justification::centred); l.setFont(juce::Font(juce::FontOptions(10.0f,juce::Font::bold))); l.setColour(juce::Label::textColourId,juce::Colour(0xffa9bdd9)); addAndMakeVisible(l);
}
void MiniVitalAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff080d18));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff111c32),0,0,juce::Colour(0xff090e1b),(float)getWidth(),(float)getHeight(),false)); g.fillAll();
    g.setColour(juce::Colour(0xff1a2a43)); g.drawRoundedRectangle(18,92,getWidth()-36,getHeight()-112,14,1.0f); g.drawRoundedRectangle(18,92,getWidth()-36,160,14,1.0f); g.drawRoundedRectangle(18,265,getWidth()-36,155,14,1.0f); g.drawRoundedRectangle(18,432,getWidth()-36,170,14,1.0f);
    g.setColour(juce::Colour(0xff55eaff)); g.setFont(juce::Font(juce::FontOptions(10.0f,juce::Font::bold))); g.drawText("SOUND ENGINE",32,101,130,16,juce::Justification::left); g.drawText("FILTER + ENVELOPE",32,274,180,16,juce::Justification::left); g.drawText("BUILT-IN FX",32,441,120,16,juce::Justification::left);
    g.setColour(juce::Colour(0x2246eaff)); for(int i=0;i<36;++i){ float h=4.0f+(float)((i*17)%19); g.fillRoundedRectangle(530.0f+i*8.0f,58.0f-h,3.0f,h,1.5f); }
}
void MiniVitalAudioProcessorEditor::resized()
{
    logo.setBounds(28,14,250,48); subtitle.setBounds(31,59,360,18); presetLabel.setBounds(600,24,70,18); presetBox.setBounds(660,20,210,28);
    wave1Box.setBounds(42,128,120,26); wave2Box.setBounds(178,128,120,26);
    auto knob=[this](juce::Slider& s,juce::Label& l,int x,int y,int w=100){ l.setBounds(x,y,w,18); s.setBounds(x,y+17,w,105); };
    knob(mix,mixL,330,113); knob(detune,detuneL,445,113); knob(sub,subL,560,113); knob(master,masterL,690,113);
    knob(cutoff,cutoffL,45,290,110); knob(resonance,resonanceL,175,290,110); knob(attack,attackL,330,290,100); knob(decay,decayL,440,290,100); knob(sustain,sustainL,550,290,100); knob(release,releaseL,660,290,100);
    knob(drive,driveL,100,448,110); knob(chorus,chorusL,260,448,110); knob(delay,delayL,420,448,110); knob(reverb,reverbL,580,448,110);
}
