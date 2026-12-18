//
// Created by Davis Polito on 2/1/24.
//
#include "main_section.h"
#include "EffectList.h"
#include "FullInterface.h"
#include "ModulationModuleSection.h"
#include "ModulationSection.h"
#include "Modulators/EnvModuleProcessor.h"
#include "SoundModuleSection.h"
#include "connection_button.h"
#include "mapping_manager.h"
#include "sound_engine.h"
#include "synth_base.h"
#include "synth_gui_interface.h"
#include "synth_slider.h"
#include <algorithm>
#include <iterator>
#include <string>

namespace {
struct FooterSource {
    electrosynth::EndpointDescriptor endpoint;
    juce::String component_id;
    juce::String label;
    juce::Colour color;
};
}

class ModulationSourceFooter : public SynthSection {
public:
    explicit ModulationSourceFooter(MappingManager* manager)
        : SynthSection("modulation_source_footer"), mapping_manager_(manager) {
        title_ = std::make_shared<PlainTextComponent>("source_footer_title", "Sources");
        title_->setFontType(PlainTextComponent::kLight);
        title_->setJustification(juce::Justification::centredLeft);
        title_->setInterceptsMouseClicks(false, false);
        addOpenGlComponent(title_);
    }

    ~ModulationSourceFooter() override {
        for (const auto& icon : icons_)
            detachButton(icon);
    }

    void updateSources(const std::vector<FooterSource>& sources) {
        std::vector<std::string> active_keys;
        active_keys.reserve(sources.size());

        for (const auto& source : sources) {
            if (!source.endpoint.address.isValid()
                || source.endpoint.address.direction != electrosynth::EndpointType::Source)
                continue;

            const auto key = getSourceKey(source.endpoint.address);
            active_keys.push_back(key);
            auto icon = std::find_if(icons_.begin(), icons_.end(), [&key](const auto& candidate) {
                return candidate.key == key;
            });

            if (icon == icons_.end()) {
                auto button = std::make_shared<ConnectionButton>("footer_source", source.endpoint);
                auto label = std::make_shared<PlainTextComponent>("footer_source_label", source.label);
                label->setFontType(PlainTextComponent::kLight);
                label->setJustification(juce::Justification::centred);
                label->setAlwaysOnTop(true);
                addOpenGlComponent(label);
                const bool modulation_source = source.endpoint.address.type == electrosynth::ConnectionType::Modulation;
                if (modulation_source)
                    button->addListener(mapping_manager_);
                else
                    mapping_manager_->registerEndpointAlias(*button);
                button->setAlwaysOnTop(true);
                addOpenGlComponent(std::static_pointer_cast<OpenGlImageComponent>(button));
                icons_.push_back({ key, modulation_source, std::move(button), std::move(label) });
                icon = std::prev(icons_.end());
            }

            icon->button->setComponentID(source.component_id);
            icon->button->setSourceColor(source.color);
            icon->button->setDisplayLabel(source.label);
            icon->button->setVisible(true);
            icon->label->setText(source.label);
            icon->label->setTextSize(size_ratio_ * 9.0f);
            icon->label->setColor(findColour(Skin::kHeadingText, true));
            icon->label->setVisible(true);
        }

        for (auto icon = icons_.begin(); icon != icons_.end();) {
            if (std::find(active_keys.begin(), active_keys.end(), icon->key) != active_keys.end()) {
                ++icon;
                continue;
            }

            retireIcon(*icon);
            icon = icons_.erase(icon);
        }

        resized();
    }

    void paintBackground(juce::Graphics& g) override {
        paintBody(g);
        paintChildrenBackgrounds(g);
    }

    void resized() override {
        const int title_width = std::min(getWidth() / 3, static_cast<int>(90 * size_ratio_));
        const int title_height = getHeight();
        title_->setBounds(8, 0, std::max(0, title_width - 8), title_height);
        title_->setTextSize(size_ratio_ * 13.0f);
        title_->setColor(findColour(Skin::kHeadingText, true));

        const int left = title_width + static_cast<int>(8 * size_ratio_);
        const int available_width = std::max(0, getWidth() - left - static_cast<int>(8 * size_ratio_));
        const int count = static_cast<int>(icons_.size());
        const int cell_width = count == 0 ? 0 : std::max(1, available_width / count);
        const int label_height = std::max(1, static_cast<int>(12 * size_ratio_));
        const int button_y = label_height + static_cast<int>(2 * size_ratio_);
        const int icon_size = count == 0 ? 0
            : std::max(1, std::min({ static_cast<int>(26 * size_ratio_), cell_width,
                                     getHeight() - button_y - static_cast<int>(2 * size_ratio_) }));

        for (int i = 0; i < count; ++i) {
            const int cell_x = left + i * cell_width;
            icons_[i].label->setBounds(cell_x, 0, cell_width, label_height);
            icons_[i].label->setTextSize(size_ratio_ * 9.0f);
            icons_[i].button->setBounds(cell_x + (cell_width - icon_size) / 2, button_y,
                                        icon_size, icon_size);
        }

        SynthSection::resized();
    }

private:
    struct SourceIcon {
        std::string key;
        bool modulation_source;
        std::shared_ptr<ConnectionButton> button;
        std::shared_ptr<PlainTextComponent> label;
    };

    static std::string getSourceKey(const electrosynth::EndpointAddress& address) {
        return "endpoint:" + std::to_string(static_cast<int>(address.type)) + ":"
            + address.nodeId.toStdString() + ":" + address.endpointId.toStdString() + ":"
            + std::to_string(static_cast<int>(address.direction));
    }

    void detachButton(const SourceIcon& icon) {
        if (icon.modulation_source)
            icon.button->removeListener(mapping_manager_);
        else
            mapping_manager_->unregisterEndpointAlias(*icon.button);
    }

    void retireIcon(const SourceIcon& icon) {
        detachButton(icon);
        icon.button->setVisible(false);
        icon.label->setVisible(false);

        auto* gui = findParentComponentOfClass<SynthGuiInterface>();
        if (gui == nullptr || !gui->getOpenGlWrapper()->context.isAttached()) {
            retired_buttons_.push_back(icon.button);
            retired_labels_.push_back(icon.label);
            return;
        }

        juce::Component::SafePointer<ModulationSourceFooter> safe_this(this);
        const auto button = icon.button;
        const auto label = icon.label;
        gui->getOpenGlWrapper()->context.executeOnGLThread(
            [safe_this, button, label](juce::OpenGLContext& open_gl) {
                if (safe_this != nullptr) {
                    safe_this->destroyOpenGlComponent(*button, open_gl);
                    safe_this->destroyOpenGlComponent(*label, open_gl);
                }
                juce::MessageManager::callAsync([button, label] {});
            }, false);
    }

    MappingManager* mapping_manager_;
    std::shared_ptr<PlainTextComponent> title_;
    std::vector<SourceIcon> icons_;
    std::vector<std::shared_ptr<ConnectionButton>> retired_buttons_;
    std::vector<std::shared_ptr<PlainTextComponent>> retired_labels_;
};

MainSection::MainSection(const juce::ValueTree& v, juce::UndoManager &um, OpenGlWrapper & open_gl, SynthGuiData* data,
    MappingManager* modulation_manager) : SynthSection("main_section"),
    v(v), um(um), synth_(data->synth) {

    sound_interface = std::make_unique<AudioChainSection>( *data->synth->processors_,modulation_manager, um);
    addSubSection(sound_interface.get());

    modulation_interface = std::make_unique<ModulationModuleSection>(modulation_manager,*data->synth->modulators_, um);
    addSubSection(modulation_interface.get());

    source_footer_ = std::make_unique<ModulationSourceFooter>(modulation_manager);
    addSubSection(source_footer_.get());
    modulation_interface->onSourceButtonsChanged = [this] {
        updateSourceFooter();
    };

    effects_section_0 = std::make_unique<EffectModuleSection>(modulation_manager,  *data->synth->effects_0,data->synth->effects_0->state,um);
    addSubSection(effects_section_0.get());
    effects_section_1 = std::make_unique<EffectModuleSection>(modulation_manager, *data->synth->effects_1,data->synth->effects_1->state,um);
    addSubSection(effects_section_1.get());
    effects_section_2 = std::make_unique<EffectModuleSection>(modulation_manager, *data->synth->effects_2,data->synth->effects_2->state,um);
    addSubSection(effects_section_2.get());
    sound_interface->onAudioSourcesChanged = [this] { updateSourceFooter(); };
    sound_interface->onModuleSetChanged = [this] {
        scheduleCpuUsageRefresh();
    };
    modulation_interface->onModuleSetChanged = [this] {
        scheduleCpuUsageRefresh();
    };
    effects_section_0->onModuleSetChanged = [this] {
        scheduleCpuUsageRefresh();
    };
    effects_section_1->onModuleSetChanged = [this] {
        scheduleCpuUsageRefresh();
    };
    effects_section_2->onModuleSetChanged = [this] {
        scheduleCpuUsageRefresh();
    };
    effects_section_0->onAudioSourcesChanged = [this] { updateSourceFooter(); };
    effects_section_1->onAudioSourcesChanged = [this] { updateSourceFooter(); };
    effects_section_2->onAudioSourcesChanged = [this] { updateSourceFooter(); };

    // Shared, mouse-transparent visual layer above the sibling lanes. The clip
    // component is sized to the union of their content viewports in resized().
    fx_drag_clip_ = std::make_unique<juce::Component>("fx_drag_content_clip");
    fx_drag_clip_->setInterceptsMouseClicks(false, false);
    addAndMakeVisible(fx_drag_clip_.get());

    fx_drag_coordinator_ = std::make_unique<FxDragCoordinator>(*fx_drag_clip_);
    const auto laneIdentifier = [](const EffectModuleSection& lane, int fallbackIndex) {
        const auto persisted = lane.state.getProperty(IDs::audioNodeId).toString();
        return LaneIdentifier { persisted.isNotEmpty()
                                    ? persisted
                                    : "fx-lane-" + juce::String(fallbackIndex) };
    };
    const auto lane0Id = laneIdentifier(*effects_section_0, 0);
    const auto lane1Id = laneIdentifier(*effects_section_1, 1);
    const auto lane2Id = laneIdentifier(*effects_section_2, 2);
    fx_drag_coordinator_->registerLane(*effects_section_0, lane0Id);
    fx_drag_coordinator_->registerLane(*effects_section_1, lane1Id);
    fx_drag_coordinator_->registerLane(*effects_section_2, lane2Id);

    auto* list0 = data->synth->effects_0.get();
    auto* list1 = data->synth->effects_1.get();
    auto* list2 = data->synth->effects_2.get();
    effect_lists_ = { list0, list1, list2 };
    list0->onUiTransferRequested = [this, list1](ProcessorBase* processor, EffectList& target, int index) {
        auto* targetSection = &target == list1 ? effects_section_1.get()
                            : &target == effect_lists_[2] ? effects_section_2.get() : nullptr;
        if (targetSection == nullptr)
            return false;
        return effects_section_0->transferModuleTo(*targetSection, processor, index);
    };
    list1->onUiTransferRequested = [this, list0](ProcessorBase* processor, EffectList& target, int index) {
        auto* targetSection = &target == list0 ? effects_section_0.get()
                            : &target == effect_lists_[2] ? effects_section_2.get() : nullptr;
        if (targetSection == nullptr)
            return false;
        return effects_section_1->transferModuleTo(*targetSection, processor, index);
    };
    list2->onUiTransferRequested = [this, list0](ProcessorBase* processor, EffectList& target, int index) {
        auto* targetSection = &target == list0 ? effects_section_0.get()
                            : &target == effect_lists_[1] ? effects_section_1.get() : nullptr;
        if (targetSection == nullptr)
            return false;
        return effects_section_2->transferModuleTo(*targetSection, processor, index);
    };

    fx_drag_coordinator_->onMoveRequested = [this, list0, list1, list2,
                                              lane0Id, lane1Id, lane2Id](const FxMoveIntent& intent) {
        EffectList* source = intent.sourceLane == lane0Id ? list0
                           : intent.sourceLane == lane1Id ? list1
                           : intent.sourceLane == lane2Id ? list2 : nullptr;
        EffectList* target = intent.targetLane == lane0Id ? list0
                           : intent.targetLane == lane1Id ? list1
                           : intent.targetLane == lane2Id ? list2 : nullptr;
        if (source == nullptr || target == nullptr)
            return false;
        this->um.beginNewTransaction("Move effect between lanes");
        return source->moveEffectTo(*target, intent.moduleAudioNodeId,
                                    intent.targetEffectIndex, this->um);
    };

    master_voice_envelope_section = std::make_unique<MasterVoiceEnvelopeSection>(v, um, open_gl, data,std::move(data->synth->getEngine()->MasterVoiceEnvelopeProcessor->createEditor()));
    master_voice_envelope_section->mod_button->addListener(modulation_manager);
    modulation_interface->setVCAModulationSection(master_voice_envelope_section.get(),
                                                      master_voice_envelope_section->mod_button);

    modulation_interface->onExpandChanged = [this]{resized();};
    //addAndMakeVisible(constructionPort);
//    ValueTree t(IDs::PREPARATION);
//    t.setProperty(IDs::type,electrosynth::BKPreparationType::PreparationTypeDirect, nullptr);
//    t.setProperty(IDs::x,255, nullptr);
//    t.setProperty(IDs::y,255, nullptr);
//    v.addChild(t,-1, nullptr);
    //s->setAlwaysOnTop(true);
//    test_ = std::make_unique<TestSection>();
//    addSubSection(test_.get());
    setSkinOverride(Skin::kNone);
    updateSourceFooter();
}

void MainSection::refreshCpuUsage() {
    std::uint64_t cpu_cycle_count = 0;

    const auto countModule = [&cpu_cycle_count](ModuleBase* module) {
        if (module != nullptr)
            cpu_cycle_count += module->getCpuCycleCount();
    };

    if (synth_ != nullptr) {
        if (auto* engine = synth_->getEngine())
            countModule(engine->MasterVoiceEnvelopeProcessor.get());

        if (synth_->processors_ != nullptr) {
            for (auto* chain : synth_->processors_->objects) {
                if (chain == nullptr)
                    continue;
                for (auto* module : chain->objects)
                    countModule(module);
            }
        }

        if (synth_->modulators_ != nullptr)
            for (auto* module : synth_->modulators_->objects)
                countModule(module);

        const std::array<EffectList*, 3> effectLists{
            synth_->effects_0.get(), synth_->effects_1.get(), synth_->effects_2.get()
        };
        for (auto* effectList : effectLists)
            if (effectList != nullptr)
                for (auto* module : effectList->objects)
                    countModule(module);
    }

    if (onCpuUsageChanged)
        onCpuUsageChanged(100.0f * (static_cast<float>(cpu_cycle_count)+100.0f) //add 100 for basic function overhead
                          / static_cast<float>(ModuleBase::kCpuCycleCountBudget));
}

void MainSection::scheduleCpuUsageRefresh() {
    juce::Component::SafePointer<MainSection> safeThis(this);
    juce::MessageManager::callAsync([safeThis] {
        if (safeThis != nullptr)
            safeThis->refreshCpuUsage();
    });
}

MainSection::~MainSection() {
    modulation_interface->onSourceButtonsChanged = nullptr;
    sound_interface->onAudioSourcesChanged = nullptr;
    sound_interface->onModuleSetChanged = nullptr;
    modulation_interface->onModuleSetChanged = nullptr;
    effects_section_0->onAudioSourcesChanged = nullptr;
    effects_section_1->onAudioSourcesChanged = nullptr;
    effects_section_2->onAudioSourcesChanged = nullptr;
    effects_section_0->onModuleSetChanged = nullptr;
    effects_section_1->onModuleSetChanged = nullptr;
    effects_section_2->onModuleSetChanged = nullptr;
    onCpuUsageChanged = nullptr;
    for (auto* list : effect_lists_)
        if (list != nullptr)
            list->onUiTransferRequested = nullptr;
}

void MainSection::renderOpenGlComponents(OpenGlWrapper& open_gl, bool animate) {
    SynthSection::renderOpenGlComponents(open_gl, animate);

    // The source lane suppresses its normal render while externally hosted. Its
    // visual wrapper is temporarily parented to fx_drag_clip_, then this renders
    // that same subtree once after all lanes. Model/processor ownership never moves.
    if (fx_drag_coordinator_ != nullptr)
        if (auto* hosted = fx_drag_coordinator_->getExternallyHostedModule())
            hosted->renderAsExternalVisual(open_gl, animate);
}

void MainSection::paintBackground(juce::Graphics& g) {
    paintBody(g);
    paintChildrenBackgrounds(g);
}

void MainSection::resized() {

    const int height = getHeight();
    const int width = getWidth();
    const int padding = static_cast<int>(getPadding() * size_ratio_);
    const int bottom_row_height = static_cast<int>(size_ratio_ * 200);
    const int footer_height = static_cast<int>(size_ratio_ * 48);
    const int content_x = padding;
    const int content_y = padding;
    const int content_width = std::max(0, width - 2 * padding);
    const int content_height = std::max(0, height - padding - footer_height);
    const int modulation_y = content_y + content_height - bottom_row_height;
    const int top_left_height = std::max(0, modulation_y - content_y - padding);

    const int left_column_width = std::max(0, (content_width - 2 * padding) / 2 - 100);
    const int fx_x = content_x + left_column_width + padding;
    const int fx_total_width = std::max(0, content_width - left_column_width - padding);
    const int fx_width = std::max(0, (fx_total_width - 2 * padding) / 3);

    sound_interface->setBounds(content_x, content_y, left_column_width, top_left_height);
    modulation_interface->setBounds(content_x, modulation_y, left_column_width, bottom_row_height);
    source_footer_->setBounds(0, height - footer_height, width, footer_height);

    effects_section_0->setBounds(fx_x, content_y, fx_width, content_height);
    effects_section_1->setBounds(effects_section_0->getRight() + padding, content_y, fx_width, content_height);
    effects_section_2->setBounds(effects_section_1->getRight() + padding, content_y,
                                 std::max(0, content_x + content_width - effects_section_1->getRight() - padding),
                                 content_height);

    const int fx_header_height = static_cast<int>(effects_section_0->getTitleWidth());
    fx_drag_clip_->setBounds(fx_x, content_y + fx_header_height, fx_total_width,
                             std::max(0, content_height - fx_header_height - 2));

}


std::map<std::string, SynthSlider*> MainSection::getAllSliders() {

    std::map<std::string, SynthSlider*> result = sound_interface->getAllSliders();
    const auto& modulationSliders = modulation_interface->getAllSliders();
    const auto& masterSliders = master_voice_envelope_section->getAllSliders();
    const auto& fx_1 = effects_section_0->getAllSliders();
    const auto& fx_2 = effects_section_1->getAllSliders();
    const auto& fx_3 = effects_section_2->getAllSliders();

    result.insert(modulationSliders.begin(), modulationSliders.end());
    result.insert(masterSliders.begin(), masterSliders.end());
    result.insert(fx_1.begin(), fx_1.end());
    result.insert(fx_2.begin(), fx_2.end());
    result.insert(fx_3.begin(), fx_3.end());

    return result;
}
std::map<std::string, ConnectionButton*> MainSection::getAllModulationButtons()
{
    std::map<std::string, ConnectionButton*> result = modulation_interface->getAllModulationButtons();

    const auto& extraButtons = master_voice_envelope_section->getAllModulationButtons();
    result.insert(extraButtons.begin(), extraButtons.end());
    return result;
}

void MainSection::updateSourceFooter() {
    std::vector<FooterSource> sources;

    for (auto* source : modulation_interface->getSourceButtons()) {
        if (source == nullptr || !source->hasEndpoint())
            continue;

        sources.push_back({ source->getEndpoint(), source->getComponentID(),
                            source->getDisplayLabel(), source->getSourceColor() });
    }

    const auto appendAudioSources = [&sources](const std::vector<EndpointArrowComponent*>& endpoints) {
        for (auto* endpoint : endpoints) {
            if (endpoint == nullptr || !endpoint->hasEndpoint())
                continue;

            const auto& address = endpoint->getEndpoint().address;
            auto* owner = endpoint->getParentComponent();
            const auto label = owner != nullptr && owner->getName().isNotEmpty()
                ? owner->getName() : juce::String("Audio Source");
            sources.push_back({ endpoint->getEndpoint(), address.nodeId, label,
                                endpoint->getArrowColor() });
        }
    };

    appendAudioSources(sound_interface->getAudioSourceEndpoints());
    appendAudioSources(effects_section_0->getAudioSourceEndpoints());
    appendAudioSources(effects_section_1->getAudioSourceEndpoints());
    appendAudioSources(effects_section_2->getAudioSourceEndpoints());
    source_footer_->updateSources(sources);
}
