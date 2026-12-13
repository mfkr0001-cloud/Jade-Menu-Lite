#include "emerald.hpp"

#include <imgui.h>
#include <algorithm>
#include <cfloat>
#include <modules/gui/imgui/touch-input.hpp>
#include <modules/gui/theming/manager.hpp>

namespace eclipse::gui::imgui::themes {
    namespace {
        ImVec4 cardColor(bool enabled, bool hovered) {
            if (enabled) {
                return hovered
                    ? ImVec4(0.12f, 0.73f, 0.59f, 0.98f)
                    : ImVec4(0.08f, 0.57f, 0.46f, 0.94f);
            }
            return hovered
                ? ImVec4(0.17f, 0.30f, 0.30f, 0.98f)
                : ImVec4(0.12f, 0.21f, 0.22f, 0.91f);
        }

        bool drawCard(
            std::string const& label, bool enabled, bool isSearchedFor,
            float width, FunctionRef<void()> postDraw
        ) {
            auto const scale = ThemeManager::get()->getGlobalScale();
            auto const rounding = 9.f * scale;
            auto const padding = ImVec2(10.f * scale, 7.f * scale);

            ImGui::PushID(label.c_str());
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, padding);
            ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.f, 0.5f));
            ImGui::PushStyleColor(ImGuiCol_Text,
                isSearchedFor ? ImVec4(0.78f, 1.f, 0.92f, 1.f)
                              : (enabled ? ImVec4(0.97f, 1.f, 0.99f, 1.f)
                                         : ImVec4(0.79f, 0.88f, 0.86f, 1.f)));
            ImGui::PushStyleColor(ImGuiCol_Button, cardColor(enabled, false));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, cardColor(enabled, true));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.05f, 0.46f, 0.39f, 1.f));

            bool const pressed = touchPressed(ImGui::Button(label.c_str(), ImVec2(width, 0.f)));
            postDraw();

            ImGui::PopStyleColor(4);
            ImGui::PopStyleVar(3);
            ImGui::PopID();
            return pressed;
        }
    }

    void Emerald::init() const {
        Theme::init();
        auto& style = ImGui::GetStyle();
        style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
        style.WindowMenuButtonPosition = ImGuiDir_Left;
    }

    bool Emerald::checkbox(
        std::string const& label, bool& value, bool isSearchedFor,
        FunctionRef<void()> postDraw
    ) const {
        auto const width = ImGui::GetContentRegionAvail().x;
        bool const pressed = drawCard(label, value, isSearchedFor, width, postDraw);
        if (pressed) value = !value;
        return pressed;
    }

    bool Emerald::checkboxWithSettings(
        std::string const& label, bool& value, bool isSearchedFor,
        FunctionRef<void()> callback, FunctionRef<void()> postDraw,
        std::string const& popupId
    ) const {
        auto const available = ImGui::GetContentRegionAvail().x;
        auto const gap = 3.f * ThemeManager::get()->getGlobalScale();
        auto const arrowWidth = std::max(28.f, available * 0.16f);
        auto const mainWidth = std::max(1.f, available - arrowWidth - gap);

        bool const pressed = drawCard(label, value, isSearchedFor, mainWidth, postDraw);
        if (pressed) value = !value;

        ImGui::SameLine(0.f, gap);
        auto const scale = ThemeManager::get()->getGlobalScale();
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.f * scale);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.28f, 0.27f, 0.95f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.17f, 0.48f, 0.40f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.08f, 0.57f, 0.46f, 1.f));
        bool const openPopup = touchActivated(
            ImGui::ArrowButton("##emerald-settings", ImGuiDir_Right)
        );
        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar();

        std::string const popupName = popupId.empty()
            ? std::string("##emerald-") + label
            : popupId;
        if (openPopup) ImGui::OpenPopup(popupName.c_str());

        ImGui::SetNextWindowSizeConstraints(
            ImVec2(240.f * scale, 0.f), ImVec2(FLT_MAX, FLT_MAX)
        );
        if (ImGui::BeginPopup(popupName.c_str())) {
            ImGui::SetWindowFocus();
            callback();
            ImGui::EndPopup();
        }
        return pressed;
    }

    bool Emerald::button(std::string const& text, bool isSearchedFor) const {
        auto const scale = ThemeManager::get()->getGlobalScale();
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.f * scale, 7.f * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.f, 0.5f));
        ImGui::PushStyleColor(ImGuiCol_Text, isSearchedFor
            ? ImVec4(0.78f, 1.f, 0.92f, 1.f)
            : ImVec4(0.93f, 0.98f, 0.96f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.21f, 0.22f, 0.91f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.17f, 0.38f, 0.34f, 0.98f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.08f, 0.57f, 0.46f, 1.f));
        bool const pressed = touchPressed(
            ImGui::Button(text.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0.f))
        );
        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar(3);
        return pressed;
    }
}
