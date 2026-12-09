//
// Created by Davis Polito on 11/19/24.
//

#ifndef ELECTROSYNTH_ModulationMODULESECTION_H
#define ELECTROSYNTH_ModulationMODULESECTION_H
#include "modules_interface.h"
#include "ModuleList.h"
class ModulatorBase;
class ModulationSection;
class MappingManager;
class ModulationModuleSection : public ModulesInterface<ModulatorBase>
{
public:
    static constexpr int kTabStripHeight = 34;

    ModulationModuleSection( MappingManager*,ModuleList<ModulatorBase>&, juce::UndoManager& um);
    virtual ~ModulationModuleSection();

     void effectsScrolled(int position) override {
        juce::ignoreUnused(position);
        for (Listener* listener : listeners_)
            listener->effectsMoved();
     }

    void redoBackgroundImage() override;
    void renderOpenGlComponents(OpenGlWrapper& open_gl, bool animate) override;
    void paintBackground(juce::Graphics& g) override;
    void setSkinValues(const Skin& skin, bool top_level) override;
    void setEffectPositions() override;
    void resized() override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    PopupItems createPopupMenu() override;
    void handlePopupResult(int result) override;

    void mouseEnter(const MouseEvent& event) override;
    void mouseExit(const MouseEvent& event) override;
    std::unique_ptr<OpenGlShapeButton> add_modulator_button_;
    std::shared_ptr<OpenGlQuad> add_mod_button_background_;


    void scrollBarMoved(ScrollBar *scrollBarThatHasMoved, double newRangeStart) override;
    void setScrollBarRange() override;
    void buttonClicked(juce::Button* button) override;
    std::map<std::string, SynthSlider*> getAllSliders() override;
    std::map<std::string, ConnectionButton*> getAllModulationButtons() override;
    std::vector<ConnectionButton*> getSourceButtons() const;
    void setVCAModulationSection(SynthSection* section, std::shared_ptr<ConnectionButton> mod_button);
    std::function<void()> onSourceButtonsChanged;

     MappingManager* modulation_manager;
     std::shared_ptr<OpenGlQuad> header_body_;
     std::shared_ptr<PlainTextComponent> header_title_;
     std::vector<std::unique_ptr<ModulationSection>> module_sections;
     std::vector<std::unique_ptr<OpenGlToggleButton>> tab_buttons_;
     std::vector<std::shared_ptr<OpenGlQuad>> tab_borders_;
     std::vector<std::shared_ptr<OpenGlQuad>> selected_tab_bottoms_;
     std::vector<std::shared_ptr<OpenGlQuad>> selected_tab_lefts_;
     std::vector<std::shared_ptr<OpenGlQuad>> selected_tab_rights_;
     std::vector<std::shared_ptr<OpenGlQuad>> selected_tab_line_masks_;
 void moduleAdded(ModulatorBase* newModule) override;


 void removeModule(ModulatorBase* newModule)   override;
 void moduleListChanged() ;
 EffectsViewport viewport;
    juce::UndoManager& undo;
private:
    void updateTabs();
    void ensureTabComponents(int count);
    void layoutTabs();
    void setTabScrollOffset(int offset);
    int getTabWidth() const;
    int getTabContentWidth() const;
    static constexpr int kDefaultTab = -1;
    int getVisibleTabCount() const;
    int tab_scroll_offset_ = 0;
    bool hasVCATab() const { return master_env_section_ != nullptr; }
    int selected_tab_ = kDefaultTab;
    SynthSection* master_env_section_ = nullptr;
    std::shared_ptr<ConnectionButton> master_env_button_;
};

#endif //ELECTROSYNTH_ModulationMODULESECTION_H
