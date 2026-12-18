//
// Created by Davis Polito on 11/19/24.
//

#include "ModulationModuleSection.h"
#include "ModulationSection.h"
#include "Modulators/EnvModuleProcessor.h"
#include "Modulators/LFOModuleProcessor.h"
#include "Modulators/SimpleEnvModuleProcessor.h"
#include "Modulators/ADEnvModuleProcessor.h"
#include "mapping_manager.h"
#include "synth_base.h"
#include "synth_gui_interface.h"
#include <cmath>

namespace electrosynth {
    class SoundEngine;

    juce::String getModulationSourceLabel(const juce::String& source_name) {
        juce::String prefix;
        if (source_name.startsWithIgnoreCase("env"))
            prefix = "Env ";
        else if (source_name.startsWithIgnoreCase("simpleEnv"))
            prefix = "Simple Env ";
        else if (source_name.startsWithIgnoreCase("ADEnv"))
            prefix = "AD Env ";
        else if (source_name.startsWithIgnoreCase("lfo"))
            prefix = "LFO ";
        else if (source_name.startsWithIgnoreCase("midiPitchControl"))
            prefix = "MIDI Pitch Control ";
        else if (source_name.startsWithIgnoreCase("vca") || source_name.containsIgnoreCase("master"))
            prefix = "Master ";
        else if (source_name.startsWithIgnoreCase("control"))
            prefix = "Control ";
        else
            return prefix = "Noise ";

        juce::String digits;
        for (auto character : source_name) {
            if (juce::CharacterFunctions::isDigit(character))
                digits += character;
        }

        return prefix + (digits.isNotEmpty() ? digits : "#");
    }

    juce::Colour getModulationSourceColor(const juce::String& source_name) {
        if (source_name.startsWithIgnoreCase("env") || source_name.startsWithIgnoreCase("simpleEnv") || source_name.startsWithIgnoreCase("ADEnv"))
            return ShaderColors::kEnvelopeTextColor;
        if (source_name.startsWithIgnoreCase("lfo"))
            return ShaderColors::kLfoTextColor;
        if (source_name.startsWithIgnoreCase("vca") || source_name.containsIgnoreCase("master"))
            return ShaderColors::kMasterEnvelopeTextColor;
        if (source_name.startsWithIgnoreCase("control") || source_name.startsWithIgnoreCase("midiPitchControl"))
            return ShaderColors::kEnvelopeTextColor;
        return ShaderColors::kNoise;
    }
}

ModulationModuleSection::ModulationModuleSection(MappingManager *modulation_manager, ModuleList<ModulatorBase>& module_list,
    juce::UndoManager& um) : ModulesInterface(module_list), modulation_manager(modulation_manager), undo(um)
{
    setName("Modulation");
    toggle_button_->setVisible(false);

    header_body_ = std::make_shared<OpenGlQuad>(Shaders::kColorFragment, "modulation_header");
    header_body_->setInterceptsMouseClicks(false, false);
    addOpenGlComponent(header_body_, true);

    header_title_ = std::make_shared<PlainTextComponent>("modulation_title", getName());
    header_title_->setFontType(PlainTextComponent::kLight);
    header_title_->setJustification(juce::Justification::centred);
    header_title_->setInterceptsMouseClicks(false, false);
    addOpenGlComponent(header_title_);

    // Add modulator plus sign
    add_mod_button_background_ = std::make_shared<OpenGlQuad>(Shaders::kRoundedRectangleFragment, "modulation_button_background_");
    add_mod_button_background_->setInterceptsMouseClicks(false, false);
    add_mod_button_background_->setRounding(5.0f);
    addOpenGlComponent (add_mod_button_background_);

    add_modulator_button_ = std::make_unique<OpenGlShapeButton>("Add Modulator");
    addAndMakeVisible (add_modulator_button_.get());
    addOpenGlComponent (add_modulator_button_->getGlComponent());
    add_modulator_button_->addListener (this);
    add_modulator_button_->setShape(Paths::plus (150));
    add_modulator_button_->addMouseListener (this, false);


    scroll_bar_ = std::make_unique<OpenGlScrollBar>(false);
//    scroll_bar_->setShrinkLeft(true)
    addAndMakeVisible(scroll_bar_.get());
    addOpenGlComponent(scroll_bar_->getGlComponent());
    scroll_bar_->addListener(this);

    setSkinOverride(Skin::kModulation);
    viewport_.setScrollBarPosition(false,true);
    viewport_.setScrollBarsShown(false, false, false, true);

    addListener(modulation_manager);

    //setInterceptsMouseClicks(false, true);
}

ModulationModuleSection::~ModulationModuleSection() {
    module_sections.clear();
}

int ModulationModuleSection::getVisibleTabCount() const {
    return static_cast<int>(module_sections.size()) + (hasVCATab() ? 1 : 0);
}

int ModulationModuleSection::getTabWidth() const {
    return std::max(78, static_cast<int>(std::round(98.0f * size_ratio_)));
}

int ModulationModuleSection::getTabContentWidth() const {
    static constexpr int kAddButtonSize = 24;
    static constexpr int kAddButtonGap = 6;
    return getVisibleTabCount() * getTabWidth() + kAddButtonGap + kAddButtonSize;
}

void ModulationModuleSection::ensureTabComponents(int count) {
    while (static_cast<int>(tab_buttons_.size()) < count) {
        const auto index = static_cast<int>(tab_buttons_.size());
        auto button = std::make_unique<OpenGlToggleButton>("modulation_tab_ " + juce::String(index));
        button->setClickingTogglesState(false);
        button->setJustification(juce::Justification::centredLeft);
        addButton(button.get(), true);
        tab_buttons_.push_back(std::move(button));

        auto border = std::make_shared<OpenGlQuad>(Shaders::kRoundedRectangleBorderFragment,
                                                   "modulation_tab_border_" + juce::String(index));
        border->setInterceptsMouseClicks(false, false);
        border->setThickness(1.3f, true);
        addOpenGlComponent(border);
        tab_borders_.push_back(std::move(border));

        auto bottom = std::make_shared<OpenGlQuad>(Shaders::kColorFragment,
                                                   "selected_modulation_tab_bottom_" + juce::String(index));
        auto left = std::make_shared<OpenGlQuad>(Shaders::kColorFragment,
                                                 "selected_modulation_tab_left_" + juce::String(index));
        auto right = std::make_shared<OpenGlQuad>(Shaders::kColorFragment,
                                                  "selected_modulation_tab_right_" + juce::String(index));
        auto line_mask = std::make_shared<OpenGlQuad>(Shaders::kColorFragment,
                                                      "selected_modulation_tab_line_mask_" + juce::String(index));
        line_mask->setInterceptsMouseClicks(false, false);
        addOpenGlComponent(line_mask);

        for (auto edge : { bottom, left, right }) {
            edge->setInterceptsMouseClicks(false, false);
            edge->setColor(juce::Colours::white);
            addOpenGlComponent(edge);
        }

        selected_tab_bottoms_.push_back(std::move(bottom));
        selected_tab_lefts_.push_back(std::move(left));
        selected_tab_rights_.push_back(std::move(right));
        selected_tab_line_masks_.push_back(std::move(line_mask));
    }
}

void ModulationModuleSection::layoutTabs() {
    static constexpr int kAddButtonSize = 24;
    static constexpr int kAddButtonGap = 6;
    static constexpr int kTabTopPadding = 0;
    static constexpr int kTabSidePadding = 2;
    static constexpr int kTabTextRightGap = 12;
    static constexpr int kModButtonSize = 25;
    static constexpr int kSelectedTabLineThickness = 1;
    static constexpr int kSelectedTabSideExtension = 4;

    const int tab_count = getVisibleTabCount();
    ensureTabComponents(tab_count);
    const int tab_width = getTabWidth();
    const int tab_height = kTabStripHeight - 8;
    const int tab_y = getHeight() - kTabStripHeight + kTabTopPadding;
    const int max_scroll = std::max(0, getTabContentWidth() - getWidth());
    tab_scroll_offset_ = juce::jlimit(0, max_scroll, tab_scroll_offset_);

    for (int i = 0; i < static_cast<int>(tab_buttons_.size()); ++i) {
        if (i >= tab_count)
            continue;

        const int x = i * tab_width - tab_scroll_offset_;
        const juce::Rectangle<int> outline_bounds(
            x + kTabSidePadding, tab_y, tab_width - 2 * kTabSidePadding, tab_height);
        tab_borders_[i]->setBounds(outline_bounds);
        tab_buttons_[i]->setBounds(outline_bounds.getX() + 4, outline_bounds.getY(),
                                   std::max(0, outline_bounds.getWidth() - kModButtonSize - kTabTextRightGap),
                                   outline_bounds.getHeight());

        const bool is_default_tab = hasVCATab() && i == 0;
        const int module_index = hasVCATab() ? i - 1 : i;
        auto* mod_button = is_default_tab ? master_env_button_.get()
                                          : module_sections[module_index]->getModulationButton();
        if (mod_button != nullptr) {
            static constexpr int kIconRightPadding = 6;
            const int icon_x = outline_bounds.getRight() - kModButtonSize - kIconRightPadding;
            mod_button->setBounds(icon_x, outline_bounds.getCentreY() - kModButtonSize / 2,
                                  kModButtonSize, kModButtonSize);
        }

        selected_tab_bottoms_[i]->setBounds(
            outline_bounds.getX(), outline_bounds.getBottom() - kSelectedTabLineThickness,
            outline_bounds.getWidth(), kSelectedTabLineThickness);
        selected_tab_lefts_[i]->setBounds(
            outline_bounds.getX(), outline_bounds.getY() - kSelectedTabSideExtension,
            kSelectedTabLineThickness, outline_bounds.getHeight() + kSelectedTabSideExtension);
        selected_tab_rights_[i]->setBounds(
            outline_bounds.getRight() - kSelectedTabLineThickness,
            outline_bounds.getY() - kSelectedTabSideExtension,
            kSelectedTabLineThickness, outline_bounds.getHeight() + kSelectedTabSideExtension);
        selected_tab_line_masks_[i]->setBounds(
            outline_bounds.getX() + kSelectedTabLineThickness,
            outline_bounds.getY() - kSelectedTabSideExtension - 1,
            std::max(0, outline_bounds.getWidth() - 2 * kSelectedTabLineThickness),
            kSelectedTabSideExtension + 2);
    }

    const int add_button_x = tab_count * tab_width + kAddButtonGap - tab_scroll_offset_;
    const int add_button_y = tab_y + (tab_height - kAddButtonSize) / 2;
    add_modulator_button_->setVisible(true);
    add_modulator_button_->setBounds(add_button_x, add_button_y, kAddButtonSize, kAddButtonSize);
    add_modulator_button_->setColour(Skin::kIconButtonOff, findColour(Skin::kIconButtonOff, true));
    add_modulator_button_->setColour(Skin::kIconButtonOffHover, findColour(Skin::kIconButtonOffHover, true));
    add_modulator_button_->setColour(Skin::kIconButtonOffPressed, findColour(Skin::kIconButtonOffPressed, true));
    add_mod_button_background_->setVisible(true);
    add_mod_button_background_->setBounds(add_modulator_button_->getBounds().reduced(4));
    add_mod_button_background_->setColor(findColour(Skin::kBorder, true));

    setScrollBarRange();
}

void ModulationModuleSection::setTabScrollOffset(int offset) {
    ScopedLock lock(open_gl_critical_section_);
    const int max_scroll = std::max(0, getTabContentWidth() - getWidth());
    tab_scroll_offset_ = juce::jlimit(0, max_scroll, offset);
    layoutTabs();
}

void ModulationModuleSection::setVCAModulationSection(SynthSection* section, std::shared_ptr<ConnectionButton> mod_button) {
    master_env_section_ = section;
    master_env_button_ = std::move(mod_button);

    if (master_env_section_ != nullptr) {
        container_->addSubSection(master_env_section_);
        if (master_env_button_ != nullptr)
            addOpenGlComponent(std::static_pointer_cast<OpenGlImageComponent>(master_env_button_));
        master_env_section_->setVisible(true);
        selected_tab_ = kDefaultTab;
    }

    updateTabs();

    resized();
}

void ModulationModuleSection::setSkinValues(const Skin& skin, bool top_level) {
    SynthSection::setSkinValues(skin, top_level);

    ScopedLock lock(open_gl_critical_section_);
    const float text_size = findValue(Skin::kButtonFontSize);
    for (auto& tab_button : tab_buttons_)
        tab_button->getGlComponent()->text().setTextSize(text_size);
}

void ModulationModuleSection::resized() {

    static constexpr int kTabScrollBarHeight = 8;

    ScopedLock lock(open_gl_critical_section_);

    const int title_width = static_cast<int>(getTitleWidth());
    viewport_.setBounds(0, title_width, getWidth(),
                        std::max(0, getHeight() - title_width - kTabStripHeight));
    scroll_bar_->setBounds(6, getHeight() - kTabScrollBarHeight,
                           std::max(0, getWidth() - 12), kTabScrollBarHeight);
    scroll_bar_->setColor(findColour(Skin::kLightenScreen, true));
    setEffectPositions();

    SynthSection::resized();

    header_body_->setBounds(0, 0, getWidth(), title_width);
    header_body_->setColor(findColour(Skin::kBodyHeading, true));
    header_title_->setBounds(0, 0, getWidth(), title_width);
    header_title_->setText(getName());
    header_title_->setTextSize(size_ratio_ * 14.0f);
    header_title_->setColor(findColour(Skin::kHeadingText, true));
    updateTabs();
}

void ModulationModuleSection::mouseWheelMove(const juce::MouseEvent& event,
                                              const juce::MouseWheelDetails& wheel) {
    const auto local_event = event.getEventRelativeTo(this);
    if (local_event.y >= getHeight() - kTabStripHeight) {
        const float delta = wheel.deltaX != 0.0f ? wheel.deltaX : -wheel.deltaY;
        if (delta != 0.0f) {
            const int scroll_amount = static_cast<int>(std::round(delta * 400.0f));
            setTabScrollOffset(tab_scroll_offset_ + scroll_amount);
            return;
        }
    }

    SynthSection::mouseWheelMove(event, wheel);
}

void ModulationModuleSection::paintBackground(juce::Graphics& g) {
    paintBody(g);
    redoBackgroundImage();
}

void ModulationModuleSection::mouseEnter(const MouseEvent& event) {
    if (event.eventComponent == add_modulator_button_.get()) {
        showPopupDisplay(
            add_modulator_button_.get(),
            "Click to add modulator",
            juce::BubbleComponent::right,
            true);
    }
}

 void ModulationModuleSection::mouseExit(const MouseEvent& event) {
    if (event.eventComponent == add_modulator_button_.get())
        hidePopupDisplay(true);
}

void ModulationModuleSection::handlePopupResult(int result) {

    //std::vector<vital::ModulationConnection*> connections = getConnections();
    if (result == 1 )
    {
        juce::ValueTree t(IDs::MODULATOR);
        t.setProperty(IDs::type, "env", nullptr);
        undo.beginNewTransaction();
        list.appendChild(t,&undo);
    }
    else if (result == 8 )
    {
        juce::ValueTree t(IDs::MODULATOR);
        t.setProperty(IDs::type, "midiPitchControl", nullptr);
        undo.beginNewTransaction();
        list.appendChild(t,&undo);
    }
    else if (result == 2 )
    {
        juce::ValueTree t(IDs::MODULATOR);
        t.setProperty(IDs::type, "lfo", nullptr);
        undo.beginNewTransaction();
        list.appendChild(t,&undo);
    }
    else if (result == 3 )
    {
        juce::ValueTree t(IDs::MODULATOR);
        t.setProperty(IDs::type, "simpNos", nullptr);
        undo.beginNewTransaction();
        list.appendChild(t,&undo);
    }
    else if (result == 4 )
    {
        juce::ValueTree t(IDs::MODULATOR);
        t.setProperty(IDs::type, "perlNos", nullptr);
        undo.beginNewTransaction();
        list.appendChild(t,&undo);
    }
    else if (result == 5 )
    {
        juce::ValueTree t(IDs::MODULATOR);
        t.setProperty(IDs::type, "simpleEnv", nullptr);
        undo.beginNewTransaction();
        list.appendChild(t,&undo);
    }
    else if (result == 6 )
    {
        juce::ValueTree t(IDs::MODULATOR);
        t.setProperty(IDs::type, "ADEnv", nullptr);
        undo.beginNewTransaction();
        list.appendChild(t,&undo);
    }
    else if (result == 7 )
    {
        juce::ValueTree t(IDs::MODULATOR);
        t.setProperty(IDs::type, "control", nullptr);
        undo.beginNewTransaction();
        list.appendChild(t,&undo);
    }
    // else if (result == 5)
    // {
    //     juce::ValueTree t(IDs::MODULATOR);
    //     t.setProperty(IDs::type, "sampHold", nullptr);
    //     undo.beginNewTransaction();
    //     list.appendChild(t,&undo);
    // }

}


void ModulationModuleSection::setEffectPositions() {
    if (getWidth() <= 0 || getHeight() <= 0) return;

    const int effect_height = viewport_.getHeight();

    if (selected_tab_ != kDefaultTab || !hasVCATab())
        selected_tab_ = juce::jlimit(0, std::max(0, static_cast<int>(module_sections.size()) - 1), selected_tab_);

    if (master_env_section_ != nullptr) {
        const bool selected = selected_tab_ == kDefaultTab;
        master_env_section_->setVisible(selected);
        if (selected)
            master_env_section_->setBounds(0, 0, viewport_.getWidth(), effect_height);
    }

    for (int i = 0; i < static_cast<int>(module_sections.size()); ++i) {
        const bool selected = (i == selected_tab_);
        module_sections[i]->setVisible(selected);
        if (selected)
            module_sections[i]->setBounds(0, 0, viewport_.getWidth(), effect_height);
    }

    container_->setBounds(0, 0, viewport_.getWidth(), viewport_.getHeight());
    viewport_.setViewPosition(0, 0);

    for (Listener* listener : listeners_)
        listener->effectsMoved();

    container_->setScrollWheelEnabled(true);
    repaintBackground();
}

void ModulationModuleSection::buttonClicked(juce::Button* button) {
    if (button == add_modulator_button_.get()) {
        hidePopupDisplay(true);
        showPopupSelector (add_modulator_button_.get(), add_modulator_button_->getLocalBounds().getCentre(),
            createPopupMenu(), [this] (int selection) {handlePopupResult (selection);});
    }


    for (int i = 0; i < static_cast<int>(tab_buttons_.size()); ++i) {
        if (button == tab_buttons_[i].get() && i < getVisibleTabCount()) {
            selected_tab_ = hasVCATab() ? i - 1 : i;
            setEffectPositions();
            updateTabs();
            return;
        }
    }
    ModulesInterface<ModulatorBase>::buttonClicked(button);
}

void ModulationModuleSection::updateTabs() {
    ScopedLock lock(open_gl_critical_section_);
    int env_number = 0;
    int lfo_number = 0;
    const int tab_count = getVisibleTabCount();
    ensureTabComponents(tab_count);
    layoutTabs();

    for (int i = 0; i < static_cast<int>(tab_buttons_.size()); ++i) {
        const bool occupied = i < tab_count;
        tab_buttons_[i]->setVisible(occupied);
        if (!occupied) {
            tab_borders_[i]->setVisible(false);
            selected_tab_bottoms_[i]->setVisible(false);
            selected_tab_lefts_[i]->setVisible(false);
            selected_tab_rights_[i]->setVisible(false);
            selected_tab_line_masks_[i]->setVisible(false);
            continue;
        }

        // add master env
        const bool is_default_tab = hasVCATab() && i == 0;
        const int module_index = hasVCATab() ? i - 1 : i;
        const bool is_envelope = !is_default_tab && module_sections[module_index]->getModulatorType().equalsIgnoreCase("env");
        const bool is_simpEnv = !is_default_tab && module_sections[module_index]->getModulatorType().equalsIgnoreCase("simpleEnv");
        const bool is_ADEnv = !is_default_tab && module_sections[module_index]->getModulatorType().equalsIgnoreCase("ADEnv");
        const bool is_lfo = !is_default_tab && module_sections[module_index]->getModulatorType().equalsIgnoreCase("lfo");
        const bool is_perlNos = !is_default_tab && module_sections[module_index]->getModulatorType().equalsIgnoreCase("perlNos");
        const bool is_simpNos = !is_default_tab && module_sections[module_index]->getModulatorType().equalsIgnoreCase("simpNos");
        const auto modulator_type = is_default_tab ? juce::String{} : module_sections[module_index]->getModulatorType();
        const bool is_control = !is_default_tab && modulator_type.equalsIgnoreCase("control");
        const bool is_midi_pitch_control = !is_default_tab && modulator_type.equalsIgnoreCase("midiPitchControl");
        //const bool is_sampHold = !is_default_tab && module_sections[module_index]->getModulatorType().equalsIgnoreCase("sampHold");
        const bool selected = is_default_tab ? selected_tab_ == kDefaultTab : module_index == selected_tab_;
        auto color = (Skin::kEnvelopeAccent);
        const auto accent = is_default_tab
                        ? ShaderColors::kMasterEnvelopeTextColor
                        : electrosynth::getModulationSourceColor(
                              module_sections[module_index]->getModulatorType());

        const int number = is_default_tab ? 0 : (is_envelope ? ++env_number : ++lfo_number);
        // const auto label = is_default_tab ? juce::String("Master")
        //                                   : (is_envelope ? juce::String("Env ")
        //                                   : (is_lfo ? juce::String("LFO") : juce::String("Noise") )) + juce::String(number);
        String label;
        if (is_default_tab)
        {
            label = "Master";
        }
        else if (is_envelope)
        {
            label = juce::String("Env ") + juce::String(number);
        }
        else if (is_lfo)
        {
            label = juce::String("LFO ") + juce::String(number);
        }
        else if (is_perlNos)
        {
            label = juce::String("PerlNos ") + juce::String(number);
        }
        else if (is_simpNos)
        {
            label = juce::String("Noise ") + juce::String(number);
        }
        else if (is_simpEnv)
        {
            label = juce::String("Simple Env ") + juce::String(number);
        }
        else if (is_ADEnv)
        {
            label = juce::String("AD Env ") + juce::String(number);
        }
        else if (is_midi_pitch_control)
        {
            label = juce::String("MIDI Pitch Control ") + juce::String(number);
        }
        else if (is_control)
        {
            label = juce::String("Control ") + juce::String(number);
        }
        // else if (is_sampHold)
        // {
        //     label = juce::String("SampHold ") + juce::String(number);
        // }
        tab_buttons_[i]->setText(" " + label);
        tab_buttons_[i]->setToggleState(selected, juce::dontSendNotification);
        tab_buttons_[i]->setColour(Skin::kBody, findColour(Skin::kBody, true));
        tab_buttons_[i]->setColour(Skin::kTextComponentBackground, selected ? juce::Colours::transparentBlack : juce::Colours::black);
        tab_buttons_[i]->setColour(Skin::kIconButtonOn, accent);
        tab_buttons_[i]->setColour(Skin::kIconButtonOnPressed, accent);
        tab_buttons_[i]->setColour(Skin::kIconButtonOnHover, accent.brighter(0.15f));
        tab_buttons_[i]->setColour(Skin::kIconButtonOff, accent);
        tab_buttons_[i]->setColour(Skin::kIconButtonOffPressed, accent);
        tab_buttons_[i]->setColour(Skin::kIconButtonOffHover, accent.brighter(0.15f));
        tab_buttons_[i]->getGlComponent()->setColors();


        ConnectionButton* mod_button = nullptr;
        if (is_default_tab)
            mod_button = master_env_button_.get();
        else
            mod_button = module_sections[module_index]->getModulationButton();

        if (mod_button != nullptr) {
            mod_button->setSourceColor(accent);
            mod_button->setVisible(occupied);
            mod_button->toFront(false);
            mod_button->setDisplayLabel(label);
        }

        tab_borders_[i]->setVisible(!selected);
        tab_borders_[i]->setColor(accent);
        selected_tab_bottoms_[i]->setVisible(selected);
        selected_tab_bottoms_[i]->setColor(accent);
        selected_tab_lefts_[i]->setVisible(selected);
        selected_tab_lefts_[i]->setColor(accent);
        selected_tab_rights_[i]->setVisible(selected);
        selected_tab_rights_[i]->setColor(accent);
        selected_tab_line_masks_[i]->setColor(findColour(Skin::kBody, true));
        selected_tab_line_masks_[i]->setVisible(selected);
    }

    if (onSourceButtonsChanged)
        onSourceButtonsChanged();

}
PopupItems ModulationModuleSection::createPopupMenu() {
    PopupItems options;
    options.addItem(1, "add Env" );
    options.addItem(2, "add LFO" );
    options.addItem(3, "add White Noise");
    options.addItem(4, "add Perlin Noise");
    options.addItem(5, "add Simple Env");
    options.addItem(6, "add AD Env");
    options.addItem(7, "add Control");
    options.addItem(8, "add MIDI Pitch Control");
    //options.addItem(5, "add Sample and Hold");

    return options;
}
void ModulationModuleSection::scrollBarMoved(ScrollBar* scroll_bar, double range_start) {
    if (scroll_bar != scroll_bar_.get())
        return;

    setTabScrollOffset(static_cast<int>(std::round(range_start)));
}

void ModulationModuleSection::setScrollBarRange() {
    if (scroll_bar_ == nullptr)
        return;

    const int content_width = getTabContentWidth();
    const int visible_width = getWidth();
    tab_scroll_offset_ = juce::jlimit(0, std::max(0, content_width - visible_width), tab_scroll_offset_);
    scroll_bar_->setRangeLimits(0.0, content_width);
    scroll_bar_->setCurrentRange(tab_scroll_offset_, visible_width, dontSendNotification);
    scroll_bar_->setVisible(content_width > visible_width);
}
void ModulationModuleSection::renderOpenGlComponents(OpenGlWrapper& open_gl, bool animate) {
    ScopedLock lock(open_gl_critical_section_);
    //    Component* top_level = getTopLevelComponent();
    //    Rectangle<int> global_bounds = top_level->getLocalArea(this, getLocalBounds());
    //    double display_scale = Desktop::getInstance().getDisplays().getDisplayForRect(top_level->getScreenBounds())->scale;
    //    return 1;//
    // display_scale;// * (1.0f * global_bounds.getWidth()) / getWidth();
    OpenGlComponent::setViewPort(&viewport_, open_gl);

    float image_width = background_.getImageWidth(); //electrosynth::utils::nextPowerOfTwo(background_.getImageWidth());
    float image_height =background_.getImageHeight(); // electrosynth::utils::nextPowerOfTwo(background_.getImageHeight());
    int mult = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())->scale;// getPixelMultiple();
    float width_ratio = image_width / (viewport_.getWidth() * mult);
    float height_ratio = image_height / (container_->getHeight() * mult);
    float x_offset = (-2.0f * viewport_.getViewPositionX()) / getWidth();

    background_.setTopLeft(-1.0f  + x_offset, 1.0f);
    background_.setTopRight(-1.0 + 2.0f * width_ratio +  x_offset, 1.0f);
    background_.setBottomLeft(-1.0f  + x_offset, 1.0f - 2.0f * height_ratio);
    background_.setBottomRight(-1.0 + 2.0f * width_ratio + x_offset, 1.0f - 2.0f * height_ratio);

    background_.setColor(Colours::white);
    background_.drawImage(open_gl);

//    DBG("x_offset" + juce::String(x_offset));
    SynthSection::renderOpenGlComponents(open_gl, animate);
}

void ModulationModuleSection::redoBackgroundImage() {

    Colour background = findColour(Skin::kBackground, true);

    int width = std::max(container_->getWidth(), getWidth());
    const int height = container_->getHeight();
    if (width <= 0 || height <= 0)
        return;

    const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds());
    const float mult = display != nullptr ? display->scale : 1.0f;
    const int image_width = std::max(1, static_cast<int>(std::round(width * mult)));
    const int image_height = std::max(1, static_cast<int>(std::round(height * mult)));
    Image background_image = Image(Image::ARGB, image_width, image_height, true);

    Graphics background_graphics(background_image);
    background_graphics.addTransform(AffineTransform::scale(mult));
    background_graphics.fillAll(background);
    container_->paintBackground(background_graphics);
    background_.setOwnImage(background_image);
}


std::map<std::string, ConnectionButton*> ModulationModuleSection::getAllModulationButtons() {
    //test_->getAllSliders();
    return container_->getAllModulationButtons();
}

std::vector<ConnectionButton*> ModulationModuleSection::getSourceButtons() const {
    std::vector<ConnectionButton*> buttons;
    if (master_env_button_ != nullptr)
        buttons.push_back(master_env_button_.get());

    for (const auto& section : module_sections)
        if (section != nullptr && section->getModulationButton() != nullptr)
            buttons.push_back(section->getModulationButton());

    return buttons;
}

std::map<std::string, SynthSlider*> ModulationModuleSection::getAllSliders() {
    return container_->getAllSliders();
}

void ModulationModuleSection::moduleAdded(ModulatorBase *newModule) {
    juce::Component::SafePointer<ModulationModuleSection> safeThis(this);
    newModule->onCpuCycleCountChanged = [safeThis] {
        if (safeThis != nullptr && safeThis->onModuleSetChanged)
            safeThis->onModuleSetChanged();
    };
    auto module_section = std::make_unique<ModulationSection>( newModule->state,std::move((newModule->createEditor())), undo);

    const auto modulator_type = module_section->getModulatorType();
    Skin::SectionOverride skin_override = Skin::kNoise;
    if (modulator_type.equalsIgnoreCase("env") || modulator_type.equalsIgnoreCase("simpleEnv")
        || modulator_type.equalsIgnoreCase("ADEnv") || modulator_type.equalsIgnoreCase("control")
        || modulator_type.equalsIgnoreCase("midiPitchControl")) skin_override = Skin::kEnvelope;
    else if (modulator_type.equalsIgnoreCase("lfo")) skin_override = Skin::kLfo;
    //else if (modulator_type.equalsIgnoreCase("perlNos")) skin_override = Skin::kPerlNos;

    module_section->setAreaSkinOverride(skin_override);

    {
        juce::ScopedLock lock(open_gl_critical_section_);
        container_->addSubSection(module_section.get());
    }

    module_section->applySkinFromTopLevel();
    module_section->setInterceptsMouseClicks(false,true);
    parentHierarchyChanged();
    module_sections.emplace_back(std::move(module_section));

    auto mod_button = module_sections.back()->getModulationButtonPtr();
    // register modulation buttons as endpoints
    if (modulation_manager != nullptr && mod_button->hasEndpoint())
        modulation_manager->registerEndpoint(*mod_button);

    {
        juce::ScopedLock lock(open_gl_critical_section_);
        addOpenGlComponent(std::static_pointer_cast<OpenGlImageComponent>(mod_button));
    }
    selected_tab_ = static_cast<int>(module_sections.size()) - 1;
    setTabScrollOffset(std::max(0, getTabContentWidth() - getWidth()));
    updateTabs();

    for(auto listener : listeners_) {
        listener->added();
    }

    resized();
    if (mod_button != nullptr)
        mod_button->redrawImage(true);
    if (onModuleSetChanged)
        onModuleSetChanged();
}

void ModulationModuleSection::moduleListChanged() {

}

void ModulationModuleSection::removeModule(ModulatorBase *newModule) {
    ModulationSection* section = nullptr;
    {
        juce::ScopedLock lock(open_gl_critical_section_);
        const auto it = std::find_if(module_sections.begin(), module_sections.end(),
                                     [newModule](const auto& candidate) {
                                         return candidate->state == newModule->state;
                                     });
        if (it == module_sections.end())
            return;
        section = it->get();
    }

    for (auto* listener : listeners_)
        listener->willRemove();

    std::shared_ptr<ModulationSection> keep_alive;
    std::shared_ptr<ConnectionButton> modulation_button;
    {
        juce::ScopedLock lock(open_gl_critical_section_);
        const auto it = std::find_if(module_sections.begin(), module_sections.end(),
                                     [section](const auto& candidate) {
                                         return candidate.get() == section;
                                     });
        if (it == module_sections.end())
            return;

        newModule->onCpuCycleCountChanged = nullptr;

        section->setVisible(false);
        keep_alive = std::shared_ptr<ModulationSection>(std::move(*it));
        modulation_button = keep_alive->getModulationButtonPtr();
        module_sections.erase(it);
        container_->removeSubSection(section);
    }

    if (modulation_manager != nullptr && modulation_button != nullptr
        && modulation_button->hasEndpoint())
        modulation_manager->unregisterEndpoint(*modulation_button);

    if (selected_tab_ != kDefaultTab || !hasVCATab()) {
        if (module_sections.empty() && hasVCATab())
            selected_tab_ = kDefaultTab;
        else
            selected_tab_ = juce::jlimit(0, std::max(0, static_cast<int>(module_sections.size()) - 1), selected_tab_);
    }
    resized();

    for (auto* listener : listeners_)
        listener->removed();

    auto* parent = findParentComponentOfClass<SynthGuiInterface>();
    if (parent != nullptr) {
        juce::Component::SafePointer<ModulationModuleSection> safe_this(this);
        parent->getOpenGlWrapper()->context.executeOnGLThread(
            [safe_this, keep_alive, modulation_button](juce::OpenGLContext& open_gl) {
                if (safe_this != nullptr && modulation_button != nullptr)
                    safe_this->destroyOpenGlComponent(*modulation_button, open_gl);
                keep_alive->destroyOpenGlComponents(open_gl);
                juce::MessageManager::callAsync([keep_alive, modulation_button]() mutable {
                    keep_alive.reset();
                    modulation_button.reset();
                });
            }, false);
    } else {
        juce::MessageManager::callAsync([keep_alive, modulation_button] {});
    }
    if (onModuleSetChanged)
        onModuleSetChanged();
}
