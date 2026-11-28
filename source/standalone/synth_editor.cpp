/* Copyright 2013-2019 Matt Tytel
 *
 * vital is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * vital is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with vital.  If not, see <http://www.gnu.org/licenses/>.
 */





#include "synth_editor.h"

#include "default_look_and_feel.h"
#include "FullInterface.h"
#include "../synthesis/synth_engine/sound_engine.h"

#include "startup.h"
#include "utils.h"
#include <memory>


#include "melatonin_audio_sparklines/melatonin_audio_sparklines.h"
SynthEditor::SynthEditor(bool use_gui) : SynthGuiInterface(this, use_gui) {
  static constexpr int kHeightBuffer = 50;
#if PERFETTO
  MelatoninPerfetto::get().beginSession();
#endif
  //computer_keyboard_ = std::make_unique<SynthComputerKeyboard>(engine_.get(), keyboard_state_.get());
  current_time_ = 0.0;

  setAudioChannels(0, electrosynth::kNumChannels);

    auto midiInputs = juce::MidiInput::getAvailableDevices();
    if (midiInputs.size() > 0 && !deviceManager.isMidiInputDeviceEnabled (midiInputs[0].identifier))
    {
        deviceManager.setMidiInputDeviceEnabled(midiInputs[0].identifier, true);
    }

  if (deviceManager.getCurrentAudioDevice() == nullptr) {
    const OwnedArray<AudioIODeviceType>& device_types = deviceManager.getAvailableDeviceTypes();

    for (AudioIODeviceType* device_type : device_types) {
      deviceManager.setCurrentAudioDeviceType(device_type->getTypeName(), true);
      if (deviceManager.getCurrentAudioDevice())
        break;
    }
  }



  deviceManager.addMidiInputDeviceCallback("", midi_manager_.get());

  if (use_gui) {

      gui_->setSmexoscope(smexoscope_);

      // callback retrieves current output every time a message is sent
      gui_->setSelectedMidiOutputProvider([this]() -> juce::MidiOutput* {
            return deviceManager.getDefaultMidiOutput();
        });

      setLookAndFeel(DefaultLookAndFeel::instance());
      addAndMakeVisible(gui_.get());
      gui_->reset();



    Rectangle<int> total_bounds = Desktop::getInstance().getDisplays().getTotalBounds(true);
    total_bounds.removeFromBottom(kHeightBuffer);

    float window_size = 1.0f;
    window_size = std::min(window_size, total_bounds.getWidth() / (1.0f * electrosynth::kDefaultWindowWidth));
    window_size = std::min(window_size, total_bounds.getHeight() / (1.0f * electrosynth::kDefaultWindowHeight));
    int width = std::round(window_size * electrosynth::kDefaultWindowWidth);
    int height = std::round(window_size * electrosynth::kDefaultWindowHeight);
    setSize(width, height);

    setWantsKeyboardFocus(true);
    //addKeyListener(computer_keyboard_.get());
    setOpaque(true);
  }
  // mainmenumodel on mac

    #if JUCE_MAC || DOXYGEN
  menuModel = std::make_unique<MainMenuModel>(commandManager);
    jassert(menuModel != nullptr);
  juce::MenuBarModel::setMacMainMenu(menuModel.get());
    #endif
}

SynthEditor::~SynthEditor() {
#if PERFETTO
  MelatoninPerfetto::get().endSession();
#endif

    juce::PopupMenu::dismissAllActiveMenus();
  shutdownAudio();

    #if JUCE_MAC || DOXYGEN
  juce::MenuBarModel::setMacMainMenu(nullptr);
    #endif
}
void SynthEditor::prepareToPlay(int buffer_size, double sample_rate) {
  //engine_->setSampleRate(sample_rate);
  engine_->prepareToPlay(sample_rate, buffer_size);
  smexoscope_.prepareToPlay(sample_rate);
  midi_manager_->setSampleRate(sample_rate);
}

void SynthEditor::getNextAudioBlock(const AudioSourceChannelInfo& buffer) {
  ScopedLock lock(getCriticalSection());

  int num_samples = buffer.buffer->getNumSamples();
  int synth_samples = std::min(num_samples, electrosynth::kMaxBufferSize);
  buffer.buffer->clear();
  //processModulationChanges();
  MidiBuffer midi_messages;
  midi_manager_->removeNextBlockOfMessages(midi_messages, num_samples);
  processKeyboardEvents(midi_messages, num_samples);

  double sample_time = 1.0 / getSampleRate();

    processMidi(midi_messages, 0, 0+num_samples);
    processAudio(buffer.buffer, electrosynth::kNumChannels, num_samples, 0);
    if (buffer.buffer->getNumChannels() > 0)
      smexoscope_.process(*buffer.buffer);

  AudioSampleBuffer& buff = *buffer.buffer;

    //I moved this here to avoid the possibility that mapping changes happen on that timer thread and mappings are deleted while they are being read. it was causing some "read after free" errors. -JS
//we still need to think about how to handle the other functions in SynthBase::timerCallback(), since I think modules can still be deleted there and cause issues
    processMappingChanges();

//  melatonin::printSparkline (buff,false);

    //processAudioAndMidi(*buffer.buffer, midi_messages);
}

void SynthEditor::releaseResources() {
    engine_->releaseResources();
}

void SynthEditor::resized() {
  if (gui_)
  {


                  // const auto scaleFactor = static_cast<float> (getWidth()) / electrosynth::kDefaultWindowWidth;
                  // gui_->setTransform (AffineTransform::scale (scaleFactor));
                  // gui_->setBounds(0, 0, electrosynth::kDefaultWindowWidth, electrosynth::kDefaultWindowHeight);

    gui_->setBounds (getBounds());
  }
}

void SynthEditor::animate(bool animate) {
  if (gui_)
    gui_->animate(animate);
}
