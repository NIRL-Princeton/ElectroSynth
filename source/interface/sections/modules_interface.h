//
// Created by Davis Polito on 10/22/24.
//

#ifndef ELECTROSYNTH_SOUND_GENERATOR_SECTION_H
#define ELECTROSYNTH_SOUND_GENERATOR_SECTION_H
#include "synth_section.h"
#include "Identifiers.h"
#include "tracktion_ValueTreeUtilities.h"
#include <string>
#include "ModuleSection.h"
#include "border_bounds_constrainer.h"
#include "ModuleList.h"
#include "public.sdk/source/vst/hosting/module.h"


class ModulesContainer : public SynthSection {
    public:
        ModulesContainer(String name) : SynthSection(name) {
            setInterceptsMouseClicks(false,true);
        }
    void resized() override {
            SynthSection::resized();
        }

    // A live-dragged module is excluded from the baked scroll image: its CPU-painted
    // body/shadows would otherwise be stamped at a stale position while its live GL
    // content moves with the pointer.
    void setBakeExcludedChild(SynthSection* child) { bake_excluded_child_ = child; }

    void paintBackground(Graphics& g) override {
            for (auto& sub_section : sub_sections_) {
                if (sub_section->isVisible() && sub_section != bake_excluded_child_)
                    paintChildShadow(g, sub_section);
            }
            for (auto& sub_section : sub_sections_) {
                if (sub_section->isVisible() && sub_section != bake_excluded_child_)
                    paintChildBackground(g, sub_section);
            }
            paintOpenGlChildrenBackgrounds(g);
        }

    private:
        SynthSection* bake_excluded_child_ = nullptr;
};

class EffectsViewport : public juce::Viewport {
    public:
    class Listener {
        public:
        virtual ~Listener() { }
        virtual void effectsScrolled(int position) = 0;
        virtual void startScroll() = 0;
        virtual void endScroll() = 0;
    };

    void addListener(Listener* listener) { listeners_.push_back(listener); }

    void mouseWheelMove(const MouseEvent &e, const MouseWheelDetails &wheel) override {
        for (Listener* listener : listeners_)
            listener->startScroll();

        auto axis_locked_wheel = wheel;
        const bool vertical_viewport = isVerticalScrollbarOnTheRight();

        if (vertical_viewport)
            axis_locked_wheel.deltaX = 0.0f;
        else
            axis_locked_wheel.deltaY = 0.0f;

        const bool scrolled = useMouseWheelMoveIfNeeded(e, axis_locked_wheel);

        auto position = getViewPosition();
        if (vertical_viewport && position.getX() != 0)
            setViewPosition(0, position.getY());
        else if (!vertical_viewport && position.getY() != 0)
            setViewPosition(position.getX(), 0);

        if (!scrolled) // send mouse wheel to parent, if this component doesn't accept scroll
            Component::mouseWheelMove(e, wheel);

        for (Listener* listener : listeners_)
            listener->endScroll();
    }
    void visibleAreaChanged(const juce::Rectangle<int>& visible_area) override {
        Viewport::visibleAreaChanged(visible_area);
        for (Listener* listener : listeners_) {
            if (isVerticalScrollbarOnTheRight())
                listener->effectsScrolled(visible_area.getY());
            else
                listener->effectsScrolled(visible_area.getX());
        }
    }

    private:
        std::vector<Listener*> listeners_;
};


template<typename T>
class ModulesInterface : public SynthSection, public juce::ScrollBar::Listener, EffectsViewport::Listener,
                        public ModuleList<T>::Listener {

    public:
    class Listener {
        public:
        virtual ~Listener() { }
        virtual void effectsMoved() = 0;
        virtual void added() =0;
        virtual void removed() = 0;
        virtual void willRemove() {}
    };
//    T* createNewObject(const juce::ValueTree& v) override;
//    void deleteObject (ModuleSection* at) override;
    // void reset() override;

    ModulesInterface(ModuleList<T> &);
    virtual ~ModulesInterface();

    void paintBackground(juce::Graphics& g) override;
    void paintChildrenShadows(juce::Graphics& g) override { }
    void resized() override;
    virtual void redoBackgroundImage();
    void mouseDown (const juce::MouseEvent& e) override;

    void setFocus() { grabKeyboardFocus(); }
    virtual void setEffectPositions() = 0;

    void initOpenGlComponents(OpenGlWrapper& open_gl) override;
    void renderOpenGlComponents(OpenGlWrapper& open_gl, bool animate) override;
    void destroyOpenGlComponents(juce::OpenGLContext& open_gl) override;

    void scrollBarMoved(ScrollBar* scroll_bar, double range_start) override;
    virtual void setScrollBarRange();

    void addListener(Listener* listener) { listeners_.push_back(listener); }
    std::function<void()> onModuleSetChanged;
    void effectsScrolled(int position) override {
        setScrollBarRange();
        if (scroll_bar_ != nullptr)
            scroll_bar_->setCurrentRange(position, viewport_.getHeight());
        // DBG("position: " + String(position));
        for (Listener* listener : listeners_)
            listener->effectsMoved();
    }
    void startScroll() override {

    }
    void endScroll() override {

    }

    virtual PopupItems createPopupMenu() = 0;
    virtual void handlePopupResult(int result) = 0;
    bool isExpanded() const { return toggle_button_->getToggleState(); }
    void detachFromModuleList() {
        if (list_listener_registered_) {
            list.removeListener(this);
            list_listener_registered_ = false;
        }
    }
    std::function<void()> onExpandChanged;
    void buttonClicked(juce::Button* b) override
    {
        if (b == toggle_button_.get())
        {

            toggle_button_->setShape(toggle_button_->getToggleState() ? Paths::downTriangle() : Paths::upTriangle());

            resized();
            if (onExpandChanged)
                onExpandChanged();
        }
    }

protected:
    ModuleList<T>& list;
    std::vector<Listener*> listeners_;
    EffectsViewport viewport_;
    std::unique_ptr<ModulesContainer> container_;
    OpenGlImage background_;
    CriticalSection open_gl_critical_section_;

    std::unique_ptr<OpenGlScrollBar> scroll_bar_;
//
//    std::vector<std::unique_ptr<SynthSection>> modules;
    std::unique_ptr<OpenGlShapeButton> toggle_button_;
    bool list_listener_registered_ = false;


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulesInterface)
};
template<typename T>
ModulesInterface<T>::ModulesInterface( ModuleList<T>& list_) : SynthSection("modules") ,list(list_) {
    setSidewaysHeading(false);
    toggle_button_ = std::make_unique<OpenGlShapeButton>("-");
    addAndMakeVisible(toggle_button_.get());
    addOpenGlComponent(toggle_button_->getGlComponent());
    toggle_button_->addListener(this);
    toggle_button_->setShape(Paths::downTriangle());
    toggle_button_->setClickingTogglesState(true);
    toggle_button_->setToggleState(true,juce::dontSendNotification);

    addToggleButton(toggle_button_.get(),true);

    toggle_button_->setClickingTogglesState(true);
    toggle_button_->setToggleState(true, juce::dontSendNotification);

    container_ = std::make_unique<ModulesContainer>("container");

    addAndMakeVisible(viewport_);
    viewport_.setViewedComponent(container_.get());
    viewport_.addListener(this);
    viewport_.setInterceptsMouseClicks(false,true);
    viewport_.setScrollBarsShown(false, false, false, false);
    //breaks sacling if true
    addSubSection(container_.get(), false);

    // container_->toFront(true);
    // container_->setInterceptsMouseClicks(false,true);

    setOpaque(false);
    list.addListener(this);
    list_listener_registered_ = true;



}
template<typename T>
ModulesInterface<T>::~ModulesInterface() {
    detachFromModuleList();
    //freeObjects(;

}
template<typename T>
void ModulesInterface<T>::paintBackground(Graphics& g) {

    g.setColour(findColour(Skin::kBody, true));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), findValue(Skin::kBodyRounding));
    paintBody(g);
    paintHeadingText(g);

    g.setColour(findColour(Skin::kBorder, true));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced(0.5f), findValue(Skin::kBodyRounding), 1.0f);
    paintBorder(g);

    redoBackgroundImage();
}
template<typename T>
void ModulesInterface<T>::redoBackgroundImage() {
    Colour background = findColour(Skin::kBackground, true);

    int height = std::max(container_->getHeight(),static_cast<int> (viewport_.getHeight()));
    if (height == 0)
        height = getHeight();
    int width = std::max(container_->getWidth(), getWidth());
    int mult = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())->scale;// getPixelMultiple();
    Image background_image = Image(Image::ARGB, width * mult, height * mult, true);

    Graphics background_graphics(background_image);
    background_graphics.addTransform(AffineTransform::scale(mult));
    background_graphics.fillAll(background);
    container_->paintBackground(background_graphics);
    background_.setOwnImage(background_image);
}
template<typename T>
void ModulesInterface<T>::resized() {
    static constexpr float kEffectOrderWidthPercent = 0.2f;

    ScopedLock lock(open_gl_critical_section_);

    int order_width = getWidth() * kEffectOrderWidthPercent;
    //    effect_order_->setBounds(0, 0, order_width, getHeight());
    //    effect_order_->setSizeRatio(size_ratio_);
    int large_padding = findValue(Skin::kLargePadding);
    int shadow_width = getComponentShadowWidth();
    int viewport_x = 0 + large_padding - shadow_width;
    int viewport_width = getWidth() - viewport_x - large_padding + 2 * shadow_width;
    auto area = getLocalBounds();
    auto header = area.removeFromTop(30);
    toggle_button_->setBounds(0,0,getTitleWidth(),getTitleWidth());
    if (isExpanded()) {
        viewport_.setBounds(0,getTitleWidth(),getWidth(),getHeight()-getTitleWidth()*2); //getHeight()-getTitleWidth() - (large_padding + 20 * shadow_width));
        setEffectPositions();
        scroll_bar_->setBounds(getWidth() - large_padding + 1, getTitleWidth() + large_padding, large_padding - 2, getHeight() -getTitleWidth()-(large_padding + 2 * shadow_width));
        scroll_bar_->setColor(findColour(Skin::kLightenScreen, true));


    }
    else
    {
        viewport_.setBounds(0,0,0,0);
        container_->setBounds(0,0,0,0);
    }

    SynthSection::resized();
}



template<typename T>
void ModulesInterface<T>::mouseDown (const juce::MouseEvent& e) {
    /*
    if(e.mods.isPopupMenu())
    {
        PopupItems options = createPopupMenu();
        showPopupSelector(this, e.getPosition(), options, [=](int selection) { handlePopupResult(selection); });
    }
    juce::Component::mouseDown(e);
    */
}



template<typename T>
void ModulesInterface<T>::initOpenGlComponents(OpenGlWrapper& open_gl) {
    background_.init(open_gl);
    SynthSection::initOpenGlComponents(open_gl);
}
#include "synth_slider.h"

// #include "open_gl_component.h"
template<typename T>
void ModulesInterface<T>::renderOpenGlComponents(OpenGlWrapper& open_gl, bool animate) {
    ScopedLock lock(open_gl_critical_section_);

    if (background_.shader() == nullptr)
        background_.init(open_gl);

    OpenGlComponent::setViewPort(&viewport_, open_gl);

    // Reference dims match how redoBackgroundImage bakes the image (max(container, view)).
    // Using them as denominators avoids divide-by-zero when the container is empty/
    // collapsed, which produced NaN quad geometry that drew the background image
    // (including its baked side borders) far outside the panel. background_ (with
    // borders) is still always drawn, so borders are preserved.
    const int ref_width  = std::max(std::max(container_->getWidth(), getWidth()), 1);
    const int ref_view_h = std::max(static_cast<int>(viewport_.getHeight()), 1);

    float image_width  = background_.getImageWidth();
    float image_height = background_.getImageHeight();
    int mult = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())->scale;
    float width_ratio  = image_width  / (ref_width  * mult);
    float height_ratio = image_height / (ref_view_h * mult);
    float y_offset = (2.0f * viewport_.getViewPositionY()) / ref_view_h;

    background_.setTopLeft(-1.0f, 1.0f + y_offset);
    background_.setTopRight(-1.0f + 2.0f * width_ratio, 1.0f + y_offset);
    background_.setBottomLeft(-1.0f, 1.0f - 2.0f * height_ratio + y_offset);
    background_.setBottomRight(-1.0f + 2.0f * width_ratio, 1.0f - 2.0f * height_ratio + y_offset);
    background_.setColor(Colours::white);
    background_.setScissor(true);
    OpenGlComponent::setScissor(&viewport_, open_gl);
    background_.drawImage(open_gl);

    OpenGlComponent::setScissor(&viewport_, open_gl);
    //TODO: clean up. this is to check here becuase I can do this creationlazy do better
    // for (auto sub : sub_sections_) {
    //     OpenGlComponent::setScissorBounds(sub, viewport_.getLocalBounds(), open_gl);
    //     for (auto slider : sub->all_sliders_) {
    //         //slider.second->setScissor(this, open_gl);
    //         slider.second->setScissorComponent(&viewport_);
    //     }
    //     for (auto component : sub->open_gl_components_) {
    //         component->setScissorComponent(&viewport_);
    //     }
    // }
    // container_->setScissorComponent(&viewport_);
    // for (auto component : container_->open_gl_components_) {
    //     component->setScissorComponent(&viewport_);
    // }
    // for (auto sub : container_->sub_sections_) {
    //     for (auto view : sub->sub_sections_) {
    //         for (auto component : view->open_gl_components_) {
    //             component->setScissorComponent(&viewport_);
    //         }
    //     }
    //     for (auto component : sub->open_gl_components_) {
    //         component->setScissorComponent(&viewport_);
    //     }
    // }


    SynthSection::renderOpenGlComponents(open_gl, animate);
    // DBG("TopLeft: (" + juce::String(-1.0f) + ", " + juce::String(1.0f + y_offset) + ")");
    // DBG("TopRight: (" + juce::String(-1.0f + 2.0f * width_ratio) + ", " + juce::String(1.0f + y_offset) + ")");
    // DBG("BottomLeft: (" + juce::String(-1.0f) + ", " + juce::String(1.0f - 2.0f * height_ratio + y_offset) + ")");
    // DBG("BottomRight: (" + juce::String(-1.0f + 2.0f * width_ratio) + ", " + juce::String(1.0f - 2.0f * height_ratio + y_offset) + ")");

}
template<typename T>
void ModulesInterface<T>::destroyOpenGlComponents(juce::OpenGLContext& open_gl) {
    background_.destroy(open_gl);
    SynthSection::destroyOpenGlComponents(open_gl);
}
template<typename T>
void ModulesInterface<T>::scrollBarMoved(ScrollBar* scroll_bar, double range_start) {
    viewport_.setViewPosition(juce::Point<int>(0, std::ceil(range_start)));
    // DBG(range_start);
}
template<typename T>
void ModulesInterface<T>::setScrollBarRange() {
    if (scroll_bar_ != nullptr) {
        scroll_bar_->setRangeLimits(0.0, container_->getHeight());
        scroll_bar_->setCurrentRange(scroll_bar_->getCurrentRangeStart(), viewport_.getHeight(), dontSendNotification);
    }

 //   DBG("container height: " + String(container_->getHeight()));
  //  DBG("viewport height: " + String(viewport_.getHeight()));
   // DBG("scrollbar range: " + String(scroll_bar_->getCurrentRangeStart()) );
}
// #include "synth_gui_interface.h"
// #include "synth_base.h"
// template<typename T>
// void ModulesInterface<T>:: reset() {
//     SynthGuiInterface *_parent = findParentComponentOfClass<SynthGuiInterface>();
//     if (_parent != nullptr)
//         list.setValueTree( _parent->getSynth()->tree.getChildWithName(IDs::CHAINS));
//     SynthSection::reset();
// }
#endif //ELECTROSYNTH_SOUND_GENERATOR_SECTION_H
