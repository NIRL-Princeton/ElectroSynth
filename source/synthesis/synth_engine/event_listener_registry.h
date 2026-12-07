#pragma once

#include <algorithm>
#include <array>
#include <vector>

#include <juce_core/juce_core.h>

#include "ModuleBase.h"

class EventListenerRegistry {
public:
    using VoiceHeaders = std::array<ModuleHeader*, MAX_NUM_VOICES>;

    void add(const VoiceHeaders* headers, bool enabled) {
        if (!enabled || headers == nullptr)
            return;

        const juce::ScopedLock lock(lock_);
        if (std::find(listeners_.begin(), listeners_.end(), headers) == listeners_.end())
            listeners_.push_back(headers);
    }

    void remove(const VoiceHeaders* headers) {
        if (headers == nullptr)
            return;

        const juce::ScopedLock lock(lock_);
        listeners_.erase(std::remove(listeners_.begin(), listeners_.end(), headers), listeners_.end());
    }

    template <typename Callback>
    void forEach(int voice, Callback&& callback) const {
        if (voice < 0 || voice >= MAX_NUM_VOICES)
            return;

        const juce::ScopedLock lock(lock_);
        for (const auto* headers : listeners_) {
            if (headers != nullptr) {
                if (auto* header = (*headers)[static_cast<std::size_t>(voice)])
                    callback(header);
            }
        }
    }

private:
    mutable juce::CriticalSection lock_;
    std::vector<const VoiceHeaders*> listeners_;
};