#pragma once

#include <modules/gui/imgui/components/theme.hpp>

namespace eclipse::gui::imgui::themes {
    /// Emerald Lite component skin: rounded, touch-friendly feature cards.
    class Emerald final : public Theme {
    public:
        bool checkbox(
            std::string const& label, bool& value, bool isSearchedFor,
            FunctionRef<void()> postDraw
        ) const override;

        bool checkboxWithSettings(
            std::string const& label, bool& value, bool isSearchedFor,
            FunctionRef<void()> callback,
            FunctionRef<void()> postDraw = [] {},
            std::string const& popupId = ""
        ) const override;

        bool button(std::string const& text, bool isSearchedFor) const override;
        void init() const override;
        ComponentTheme getTheme() const override { return ComponentTheme::Emerald; }
    };

    inline static constexpr Emerald EMERALD_THEME;
}
