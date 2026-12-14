#include "emerald.hpp"

#include <algorithm>
#include <cfloat>
#include <imgui.h>
#include <modules/gui/imgui/touch-input.hpp>
#include <modules/gui/theming/manager.hpp>

namespace eclipse::gui::imgui::themes {
    namespace {
        bool drawToggleCard(
            std::string const& label,
            bool enabled,
            bool isSearchedFor,
            float width,
            FunctionRef<void()> postDraw
        ) {
            float const scale = ThemeManager::get()->getGlobalScale();
            float const height = std::max(38.f * scale, ImGui::GetTextLineHeight() + 16.f * scale);
            float const rounding = 8.f * scale;

            ImGui::PushID("emerald-toggle-card");
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.f, 0.f));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, rounding);
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.f, 0.f, 0.f, 0.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.f, 0.f, 0.f, 0.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.f, 0.f, 0.f, 0.f));

            bool const normalPressed = ImGui::Button("##hit-area", ImVec2(width, height));
            bool const hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
            bool const pressed = touchPressed(normalPressed);
            ImVec2 const min = ImGui::GetItemRectMin();
            ImVec2 const max = ImGui::GetItemRectMax();

            // Keep tooltip/keybind handling attached to the actual hit target.
            postDraw();

            ImDrawList* const draw = ImGui::GetWindowDrawList();
            ImU32 const background = enabled
                ? IM_COL32(19, 58, 53, 250)
                : (hovered ? IM_COL32(43, 57, 56, 250) : IM_COL32(31, 41, 41, 246));
            ImU32 const border = isSearchedFor
                ? IM_COL32(95, 230, 190, 255)
                : (enabled ? IM_COL32(67, 169, 143, 220) : IM_COL32(76, 98, 94, 180));
            draw->AddRectFilled(min, max, background, rounding);
            draw->AddRect(min, max, border, rounding, 0, hovered ? 1.6f * scale : 1.f * scale);

            float const boxSize = std::min(23.f * scale, height - 10.f * scale);
            ImVec2 const boxMin(min.x + 9.f * scale, min.y + (height - boxSize) * 0.5f);
            ImVec2 const boxMax(boxMin.x + boxSize, boxMin.y + boxSize);
            draw->AddRectFilled(boxMin, boxMax, IM_COL32(5, 10, 10, 255), 4.f * scale);
            draw->AddRect(boxMin, boxMax, IM_COL32(92, 135, 125, 220), 4.f * scale, 0, 1.f * scale);

            if (enabled) {
                ImVec2 const a(boxMin.x + boxSize * 0.19f, boxMin.y + boxSize * 0.54f);
                ImVec2 const b(boxMin.x + boxSize * 0.42f, boxMin.y + boxSize * 0.75f);
                ImVec2 const c(boxMin.x + boxSize * 0.83f, boxMin.y + boxSize * 0.25f);
                ImU32 const check = IM_COL32(91, 224, 184, 255);
                draw->AddLine(a, b, check, 2.6f * scale);
                draw->AddLine(b, c, check, 2.6f * scale);
            }

            ImVec2 const textMin(boxMax.x + 10.f * scale, min.y + (height - ImGui::GetTextLineHeight()) * 0.5f);
            ImVec2 const textMax(max.x - 8.f * scale, max.y);
            ImU32 const textColor = isSearchedFor
                ? IM_COL32(178, 255, 223, 255)
                : IM_COL32(235, 244, 241, 255);
            draw->PushClipRect(textMin, textMax, true);
            draw->AddText(textMin, textColor, label.c_str());
            draw->PopClipRect();

            ImGui::PopStyleColor(3);
            ImGui::PopStyleVar(2);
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
        bool const pressed = drawToggleCard(
            label, value, isSearchedFor, ImGui::GetContentRegionAvail().x, postDraw
        );
        if (pressed) value = !value;
        return pressed;
    }

    bool Emerald::checkboxWithSettings(
        std::string const& label, bool& value, bool isSearchedFor,
        FunctionRef<void()> callback, FunctionRef<void()> postDraw,
        std::string const& popupId
    ) const {
        float const scale = ThemeManager::get()->getGlobalScale();
        float const available = ImGui::GetContentRegionAvail().x;
        float const gap = std::min(5.f * scale, available * 0.04f);
        float const arrowWidth = std::min(36.f * scale, std::max(1.f, available * 0.22f));
        float const mainWidth = std::max(1.f, available - arrowWidth - gap);

        bool const pressed = drawToggleCard(label, value, isSearchedFor, mainWidth, postDraw);
        if (pressed) value = !value;

        ImGui::SameLine(0.f, gap);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.f * scale);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.25f, 0.23f, 0.98f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.14f, 0.46f, 0.38f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.08f, 0.58f, 0.47f, 1.f));
        bool const openPopup = touchActivated(
            ImGui::ArrowButton("##emerald-settings", ImGuiDir_Right)
        );
        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar();

        std::string const popupName = popupId.empty()
            ? std::string("##emerald-") + label
            : popupId;
        if (openPopup) ImGui::OpenPopup(popupName.c_str());

        ImGui::SetNextWindowSizeConstraints(ImVec2(240.f * scale, 0.f), ImVec2(FLT_MAX, FLT_MAX));
        if (ImGui::BeginPopup(popupName.c_str())) {
            ImGui::SetWindowFocus();
            callback();
            ImGui::EndPopup();
        }
        return pressed;
    }

    bool Emerald::button(std::string const& text, bool isSearchedFor) const {
        float const scale = ThemeManager::get()->getGlobalScale();
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.f * scale, 8.f * scale));
        ImGui::PushStyleColor(ImGuiCol_Text, isSearchedFor
            ? ImVec4(0.70f, 1.f, 0.88f, 1.f)
            : ImVec4(0.93f, 0.98f, 0.96f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.25f, 0.23f, 0.98f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.14f, 0.46f, 0.38f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.08f, 0.58f, 0.47f, 1.f));
        bool const pressed = touchPressed(
            ImGui::Button(text.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0.f))
        );
        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar(2);
        return pressed;
    }
}
