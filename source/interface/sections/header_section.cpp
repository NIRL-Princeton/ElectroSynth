#include "header_section.h"
#include "fonts.h"
#include "../components/open_gl_image_component.h"
#include "../../smexoscope/Smexoscope.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <algorithm>
#include <array>
#include "text_look_and_feel.h"
#include <memory>

class OscilloscopeRenderer : public OpenGlComponent {
public:
    explicit OscilloscopeRenderer(Smexoscope& scope)
        : OpenGlComponent("oscilloscope"), scope_(scope) {
        setInterceptsMouseClicks(false, false);
    }

    void init(OpenGlWrapper& open_gl) override {
        open_gl.context.extensions.glGenBuffers(1, &vertex_buffer_);

        shader_ = std::make_unique<juce::OpenGLShaderProgram>(open_gl.context);
        const juce::String vertex_shader =
            "attribute vec2 position;\n"
            "void main() { gl_Position = vec4(position, 0.0, 1.0); }\n";
        const juce::String fragment_shader =
            "uniform vec4 color;\n"
            "void main() { gl_FragColor = color; }\n";

        if (!shader_->addVertexShader(OpenGlComponent::translateVertexShader(vertex_shader))
            || !shader_->addFragmentShader(OpenGlComponent::translateFragmentShader(fragment_shader))
            || !shader_->link()) {
            DBG("Oscilloscope OpenGL shader failed: " + shader_->getLastError());
            shader_.reset();
            initialization_failed_ = true;
            return;
        }

        position_ = OpenGlComponent::getAttribute(open_gl, *shader_, "position");
        color_ = OpenGlComponent::getUniform(open_gl, *shader_, "color");
        if (position_ == nullptr || color_ == nullptr) {
            DBG("Oscilloscope OpenGL shader is missing a required attribute or uniform.");
            shader_.reset();
            initialization_failed_ = true;
        }
    }

    bool isInit() override {
        return shader_ != nullptr && vertex_buffer_ != 0;
    }

    void render(OpenGlWrapper& open_gl, bool) override {
        if (getWidth() <= 0 || getHeight() <= 0 || initialization_failed_ || !setViewPort(open_gl))
            return;

        if (!isInit())
            init(open_gl);
        if (!isInit())
            return;

        std::array<float, OSC_WIDTH * 2> vertices{};
        const bool synced_copy = scope_.getParameter(Smexoscope::kSyncDraw) > 0.5f;
        for (int i = 0; i < OSC_WIDTH; ++i) {
            const auto peak_pair = scope_.getPeakPair(size_t(i), synced_copy);
            const float x = -1.0f + 2.0f * float(i) / float(OSC_WIDTH - 1);
            const int upper = std::min(peak_pair[0], peak_pair[1]);
            vertices[size_t(i) * 2] = x;
            vertices[size_t(i) * 2 + 1] =
                1.0f - 2.0f * (float(upper) + 0.5f) / float(OSC_HEIGHT);
        }

        shader_->use();
        color_->set(64.0f / 255.0f, 190.0f / 255.0f, 210.0f / 255.0f, 1.0f);
        open_gl.context.extensions.glBindBuffer(juce::gl::GL_ARRAY_BUFFER, vertex_buffer_);
        const auto vertex_bytes = static_cast<GLsizeiptr>(vertices.size() * sizeof(float));
        open_gl.context.extensions.glBufferData(juce::gl::GL_ARRAY_BUFFER, vertex_bytes,
                                                 vertices.data(), juce::gl::GL_DYNAMIC_DRAW);
        open_gl.context.extensions.glVertexAttribPointer(position_->attributeID, 2, juce::gl::GL_FLOAT,
                                                          juce::gl::GL_FALSE, 2 * sizeof(float), nullptr);
        open_gl.context.extensions.glEnableVertexAttribArray(position_->attributeID);
        juce::gl::glEnable(juce::gl::GL_BLEND);
        juce::gl::glEnable(juce::gl::GL_SCISSOR_TEST);
        juce::gl::glBlendFunc(juce::gl::GL_SRC_ALPHA, juce::gl::GL_ONE_MINUS_SRC_ALPHA);
        juce::gl::glDrawArrays(juce::gl::GL_LINE_STRIP, 0, OSC_WIDTH);
        open_gl.context.extensions.glDisableVertexAttribArray(position_->attributeID);
        open_gl.context.extensions.glBindBuffer(juce::gl::GL_ARRAY_BUFFER, 0);
        juce::gl::glDisable(juce::gl::GL_BLEND);
        juce::gl::glDisable(juce::gl::GL_SCISSOR_TEST);
    }

    void destroy(juce::OpenGLContext& open_gl) override {
        shader_.reset();
        position_.reset();
        color_.reset();
        if (vertex_buffer_ != 0)
            open_gl.extensions.glDeleteBuffers(1, &vertex_buffer_);
        vertex_buffer_ = 0;
        initialization_failed_ = false;
    }

private:
    Smexoscope& scope_;
    GLuint vertex_buffer_{};
    bool initialization_failed_{};
    std::unique_ptr<juce::OpenGLShaderProgram> shader_;
    std::unique_ptr<juce::OpenGLShaderProgram::Attribute> position_;
    std::unique_ptr<juce::OpenGLShaderProgram::Uniform> color_;
};

namespace {
class MasterVolumeSlider : public SynthSlider {
public:
    using SynthSlider::SynthSlider;

    juce::Colour getSelectedColor() const override {
        return findColour(Skin::kWidgetPrimary1, true);
    }

    juce::Colour getUnselectedColor() const override {
        return findColour(Skin::kWidgetBackground, true);
    }

    juce::Colour getThumbColor() const override {
        return findColour(Skin::kBodyText, true);
    }
};

}

HeaderSection::HeaderSection() : SynthSection("header_section"), tab_offset_(0), body_(new OpenGlQuad(Shaders::kRoundedRectangleFragment)) {

    addOpenGlComponent(body_);

    audioSettingsButton = std::make_unique<OpenGlTextButton>("header_audio");
    addOpenGlComponent(audioSettingsButton->getGlComponent());
    addAndMakeVisible(audioSettingsButton.get());
    audioSettingsButton->addListener(this);
    audioSettingsButton->setLookAndFeel(TextLookAndFeel::instance());
    audioSettingsButton->setButtonText("Audio/MIDI Settings");

    master_volume_slider_ = std::make_unique<MasterVolumeSlider>("master_volume");
    master_volume_slider_->setSliderStyle(juce::Slider::LinearBar);
    master_volume_slider_->setRange(0.0, 1.0, 0.01);
    master_volume_slider_->setDoubleClickReturnValue(true, 0.6);
    master_volume_slider_->setScrollWheelEnabled(false);
    master_volume_slider_->setTooltip("Master volume");
    addSlider(master_volume_slider_.get(), true, true);

    sendToDeviceButton = std::make_unique<OpenGlTextButton>("header_send");
    addOpenGlComponent(sendToDeviceButton->getGlComponent());
    addAndMakeVisible(sendToDeviceButton.get());
    sendToDeviceButton->addListener(this);
    sendToDeviceButton->setLookAndFeel(TextLookAndFeel::instance());
    sendToDeviceButton->setButtonText("Send to Device");

    sendToDeviceTextEditor  = std::make_unique<OpenGlTextEditor>("header_text_send");
    addOpenGlComponent (sendToDeviceTextEditor->getImageComponent());
    addAndMakeVisible(sendToDeviceTextEditor.get());
    sendToDeviceTextEditor->addListener (this);

    sendToDevicePresetNumberEditor = std::make_unique<OpenGlTextEditor>("header_preset_number_send");
    addOpenGlComponent (sendToDevicePresetNumberEditor->getImageComponent());
    addAndMakeVisible (sendToDevicePresetNumberEditor.get());
    sendToDevicePresetNumberEditor->addListener (this);

    cpu_usage_text_box_ = std::make_unique<OpenGlTextEditor>("header_cpu_usage");
    addOpenGlComponent(cpu_usage_text_box_->getImageComponent());
    addAndMakeVisible(cpu_usage_text_box_.get());
    cpu_usage_text_box_->setReadOnly(true);
    cpu_usage_text_box_->setCaretVisible(false);
    cpu_usage_text_box_->setPopupMenuEnabled(false);
    cpu_usage_text_box_->setJustification(juce::Justification::centred);
    cpu_usage_text_box_->setText("0%", juce::dontSendNotification);
    cpu_usage_text_box_->setTooltip("CPU usage");

    const auto editors = {sendToDeviceTextEditor.get(), sendToDevicePresetNumberEditor.get(),
                          cpu_usage_text_box_.get()};

    const auto buttonTextColourOff = findColour(Skin::kIconButtonOff);
    const auto buttonTextColourOn = findColour(Skin::kIconButtonOffHover);
    const auto buttonTextBackgroundColour = findColour(Skin::kTextComponentBackground);

    for (const auto editor : editors)
    {
        editor->setColour (Skin::kTextEditorBackground, buttonTextBackgroundColour);
        editor->setColour (juce::TextEditor::textColourId, buttonTextColourOn);
        editor->setColour (juce::TextEditor::highlightColourId, buttonTextColourOff);
        editor->setLookAndFeel(TextLookAndFeel::instance());
        editor->redoImage();
    }


    sendToDeviceTextEditor->setTextToShowWhenEmpty ("Device name...", juce::Colours::darkgrey);
    sendToDevicePresetNumberEditor->setTextToShowWhenEmpty ("0...255", juce::Colours::darkgrey);

    setAlwaysOnTop(true);
    setSkinOverride(Skin::kHeader);
}

void HeaderSection::paintBackground(Graphics& g) {
  paintContainer(g);
  g.setColour(findColour(Skin::kBody, true));
  g.setColour(findColour(Skin::kBodyText, true));
  g.drawText("MASTER", master_volume_label_bounds_, juce::Justification::centred, false);
  // paintChildrenBackgrounds(g);
  g.saveState();
  g.restoreState();
}

void HeaderSection::resized() {
    float ratio = getSizeRatio();
    auto bounds = getLocalBounds();
    body_->setBounds(bounds);
    body_->setRounding(findValue(Skin::kBodyRounding));
    body_->setColor(findColour(Skin::kBody, true));

    bounds.removeFromLeft (Skin::kLargePadding);
    audioSettingsButton->setBounds(bounds.removeFromLeft (150 * ratio).withHeight (30 * ratio).withY(getLocalBounds().getHeight()/4));

    bounds.removeFromLeft(Skin::kLargePadding);
    auto volume_bounds = bounds.removeFromLeft(210 * ratio);
    master_volume_label_bounds_ = volume_bounds.removeFromLeft(50 * ratio)
                                      .withHeight(30 * ratio)
                                      .withY(getLocalBounds().getHeight() / 4);
    master_volume_slider_->setBounds(volume_bounds.withHeight(30 * ratio)
                                                 .withY((getLocalBounds().getHeight() - 30 * ratio) / 2));

    bounds.removeFromRight (Skin::kLargePadding);
    sendToDeviceButton->setBounds(bounds.removeFromRight (120 * ratio).withHeight (30 * ratio).withY(getLocalBounds().getHeight()/4));

    bounds.removeFromRight (Skin::kLargePadding);
    sendToDevicePresetNumberEditor->setBounds(bounds.removeFromRight (60 * ratio).withHeight (30 * ratio).withY(getLocalBounds().getHeight()/4));

    bounds.removeFromRight (Skin::kLargePadding);
    sendToDeviceTextEditor->setBounds(bounds.removeFromRight (150 * ratio).withHeight (30 * ratio).withY(getLocalBounds().getHeight()/4));

    const int display_height = std::min(getHeight() - 8 * ratio, 40 * ratio);
    const int display_x = master_volume_slider_->getRight() + Skin::kLargePadding;
    const int display_right = sendToDeviceTextEditor->getX() - Skin::kLargePadding;
    const int cpu_box_width = 104 * ratio;
    const bool cpu_box_visible = display_right - display_x >= cpu_box_width;
    const int cpu_box_x = display_right - cpu_box_width;
    const int cpu_box_y = (getHeight() - display_height) / 2;
    cpu_usage_text_box_->setVisible(cpu_box_visible);
    cpu_usage_text_box_->setBounds(cpu_box_x, cpu_box_y, cpu_box_width, display_height);

    if (oscilloscope_renderer_ != nullptr) {
        const int scope_right = cpu_box_visible ? cpu_box_x - Skin::kLargePadding : display_right;
        const int display_width = std::max(0, scope_right - display_x);
        const bool display_visible = display_width >= 100 * ratio && display_height > 0;
        oscilloscope_renderer_->setVisible(display_visible);
        oscilloscope_renderer_->setBounds(display_x, (getHeight() - display_height) / 2,
                                          display_width, display_height);
    }

    SynthSection::resized();
}

void HeaderSection::setSmexoscope(Smexoscope& scope) {
    oscilloscope_renderer_ = std::make_shared<OscilloscopeRenderer>(scope);
    addOpenGlComponent(oscilloscope_renderer_);
    resized();
}

void HeaderSection::reset() {
}

void HeaderSection::setMasterVolume(float volume) {
    master_volume_slider_->setValue(volume, juce::dontSendNotification);
}

void HeaderSection::setCpuUsagePercentage(float percentage) {
    const float clamped_percentage = juce::jlimit(0.0f, 100.0f, percentage);
    cpu_usage_text_box_->setText(juce::String(juce::roundToInt(clamped_percentage)) + "%",
                                 juce::dontSendNotification);
    cpu_usage_text_box_->redoImage();
}

static juce::String ensureASCIIOnly(juce::String name)
{
    juce::String asciiOnlyString = "";

    for (auto p = name.getCharPointer(); !p.isEmpty(); ++p)
    {
        juce::juce_wchar c = *p; // Get the character

        // Example: Print or inspect 'c'
        if (c >= 0 && c <= 127)
        {
            asciiOnlyString += static_cast<juce::juce_wchar>(c);
        }
    }
    return asciiOnlyString;
}

static juce::String ensureASCIINumbersOnly(juce::String name)
{
    juce::String asciiOnlyString;
    for (auto c : name)
    {
        if (c >= '0' && c <= '9')
        {
            asciiOnlyString += static_cast<juce::juce_wchar>(c);
        }
    }
    return asciiOnlyString;
}

static juce::String processDeviceText(juce::String name) {
    name = ensureASCIIOnly(name);
    if (name.length() > 14) name = name.substring (0, 14);
    return name;
}

static juce::String processPresetNumberText(juce::String number)
{
    number = ensureASCIINumbersOnly (ensureASCIIOnly (number));
    if (number.length() > 3) number = number.substring (0, 3);
    number = (number.getIntValue() < 256) ? number : juce::String(255);
    return number;
}

void HeaderSection::textEditorTextChanged(juce::TextEditor& editor) {

    if (&editor == sendToDeviceTextEditor.get()) {
        const auto name = processDeviceText(editor.getText());

        for (Listener* listener : listeners_)
            listener->sendToDeviceStringChanged(name);
    }
    else if (&editor == sendToDevicePresetNumberEditor.get())
    {
        const auto number = processPresetNumberText(editor.getText()).getIntValue();
        for (Listener* listener : listeners_)
            listener->sendToDevicePresetNumberChanged(number);
    }
}

void HeaderSection::textEditorReturnKeyPressed(juce::TextEditor& editor) {

    if (&editor == sendToDeviceTextEditor.get()) {
        const auto name = processDeviceText(editor.getText());
        editor.setText(name);
    }
    else if (&editor == sendToDevicePresetNumberEditor.get())
    {
        const auto number = processPresetNumberText (editor.getText());
        editor.setText(number);
    }
}

void HeaderSection::textEditorFocusLost(juce::TextEditor& editor) {
    if (&editor == sendToDeviceTextEditor.get()) {
        const auto name = processDeviceText(editor.getText());
        editor.setText(name);
    }
    else if (&editor == sendToDevicePresetNumberEditor.get()) {
        const auto number = processPresetNumberText(editor.getText());
        editor.setText(number);
    }
}

void HeaderSection::buttonClicked(Button* clicked_button) {
  if (clicked_button == exit_temporary_button_.get()) {
  }
  else if (clicked_button == audioSettingsButton.get()) {
      for (Listener* listener : listeners_)
          listener->showAboutSection();
  }
  else if (clicked_button == sendToDeviceButton.get()) {
      for (Listener* listener : listeners_)
          listener->sendToDeviceRequested();
  }
  else
    SynthSection::buttonClicked(clicked_button);
}

void HeaderSection::sliderValueChanged(Slider* slider) {
    if (slider == master_volume_slider_.get()) {
        for (Listener* listener : listeners_)
            listener->masterVolumeChanged(static_cast<float>(slider->getValue()));
    }
    SynthSection::sliderValueChanged(slider);
}
