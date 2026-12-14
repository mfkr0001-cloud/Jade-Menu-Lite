#include "panel.hpp"

#include <algorithm>
#include <cctype>
#include <string>

#include <misc/cpp/imgui_stdlib.h>
#include <modules/gui/imgui/touch-input.hpp>
#include <modules/gui/gui.hpp>
#include <modules/gui/components/base-component.hpp>
#include <modules/gui/imgui/imgui.hpp>
#include <modules/gui/theming/manager.hpp>
#include <modules/i18n/translations.hpp>

namespace eclipse::gui::imgui {
    namespace {
        std::string lowerCopy(std::string value) {
            std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return value;
        }

        bool matchesSearch(std::string const& title, std::string const& query) {
            if (query.empty()) return true;
            return lowerCopy(title).find(lowerCopy(query)) != std::string::npos;
        }
    }

    void PanelLayout::init() {
        // Keep Tab objects only as lightweight category labels. The panel draws
        // components directly: Tab::draw() starts a one-column layout and would
        // otherwise cancel the responsive two-column feature grid below.
        m_tabs.clear();
        auto& tabs = Engine::get().getTabs();
        m_tabs.reserve(tabs.size());
        for (auto& tab : tabs) {
            m_tabs.emplace_back(tab.getTitle(), [] {});
        }
        if (m_selectedTab >= tabs.size()) m_selectedTab = 0;
    }

    void PanelLayout::recalculateSize() {
        auto const screen = ImGui::GetIO().DisplaySize;
        auto const scale = ThemeManager::get()->getGlobalScale();
        if (screen.x <= 0.f || screen.y <= 0.f) return;

        // Use almost the whole phone viewport, while keeping a centered overlay
        // on tablets and desktop-sized screens.
        float const width = std::min(screen.x - 16.f * scale, 1040.f * scale);
        float const height = std::min(screen.y - 16.f * scale, 780.f * scale);
        auto const safeWidth = std::max(220.f * scale, width);
        auto const safeHeight = std::max(220.f * scale, height);
        ImVec2 const size(safeWidth, safeHeight);

        ImGui::SetWindowSize(size);
        ImGui::SetWindowPos(ImVec2(
            std::max(8.f * scale, (screen.x - size.x) * 0.5f),
            std::max(8.f * scale, (screen.y - size.y) * 0.5f)
        ));
    }

    void PanelLayout::draw() {
        auto& tabs = Engine::get().getTabs();
        if (!Engine::get().isToggled() || tabs.empty()) return;
        if (m_selectedTab >= tabs.size()) m_selectedTab = 0;

        auto* tm = ThemeManager::get();
        auto* renderer = ImGuiRenderer::get();
        if (!tm || !renderer) return;

        float const scale = tm->getGlobalScale();
        auto& style = ImGui::GetStyle();
        style.WindowShadowSize = 34.f * scale;
        style.Colors[ImGuiCol_WindowShadow] = ImVec4(0.0f, 0.035f, 0.03f, 0.72f);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 18.f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 3.f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.f * scale, 12.f * scale));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.075f, 0.09f, 0.09f, 0.985f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.30f, 0.78f, 0.65f, 1.0f));

        constexpr ImGuiWindowFlags windowFlags =
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoNav;

        ImGui::Begin("##emerald-lite-mobile-menu", nullptr, windowFlags);
        recalculateSize();

        // Header: brand, search and a large touch-friendly close control.
        ImGui::BeginChild("##emerald-mobile-header", ImVec2(0.f, 76.f * scale), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::TextColored(ImVec4(0.35f, 0.91f, 0.73f, 1.f), "EMERALD LITE");
        ImGui::SameLine();
        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), ImGui::GetWindowWidth() - 48.f * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.f * scale);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.42f, 0.12f, 0.15f, 0.95f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.72f, 0.18f, 0.22f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.56f, 0.10f, 0.14f, 1.f));
        bool const closeRequested = touchPressed(ImGui::Button("X", ImVec2(36.f * scale, 30.f * scale)));
        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar();

        ImGui::SetNextItemWidth(-1.f);
        bool const searchChanged = ImGui::InputTextWithHint(
            "##emerald-search", "Search features...", &m_searchQuery
        );
        ImGui::EndChild();

        // Searching also switches to the first category that contains a match.
        if (searchChanged && !m_searchQuery.empty()) {
            for (size_t i = 0; i < tabs.size(); ++i) {
                bool found = false;
                for (auto const& component : tabs[i].getComponents()) {
                    if (component->getFlags() & ComponentFlags::DisablePanel) continue;
                    if (matchesSearch(i18n::get_(component->getTitle()), m_searchQuery)) {
                        found = true;
                        break;
                    }
                }
                if (found) {
                    m_selectedTab = static_cast<unsigned int>(i);
                    break;
                }
            }
        }

        ImGui::Spacing();
        ImGui::BeginChild("##emerald-mobile-body", ImVec2(0.f, 0.f), false);

        float const availableWidth = ImGui::GetContentRegionAvail().x;
        float const sidebarWidth = std::clamp(availableWidth * 0.27f, 92.f * scale, 174.f * scale);

        // Category rail.
        ImGui::BeginChild("##emerald-category-list", ImVec2(sidebarWidth, 0.f), true);
        ImGui::TextDisabled("CATEGORIES");
        ImGui::Spacing();
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.f * scale, 9.f * scale));

        for (int i = 0; i < static_cast<int>(tabs.size()); ++i) {
            std::string const label = i18n::get_(tabs[static_cast<size_t>(i)].getTitle());
            bool const selected = m_selectedTab == static_cast<unsigned int>(i);
            ImGui::PushID(i);
            ImGui::PushStyleColor(ImGuiCol_Button, selected
                ? ImVec4(0.08f, 0.48f, 0.40f, 1.f)
                : ImVec4(0.13f, 0.17f, 0.17f, 0.9f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.16f, 0.38f, 0.33f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.08f, 0.58f, 0.47f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_Text, selected
                ? ImVec4(0.96f, 1.f, 0.98f, 1.f)
                : ImVec4(0.78f, 0.85f, 0.83f, 1.f));
            if (touchPressed(ImGui::Button(label.c_str(), ImVec2(-1.f, 0.f)))) {
                m_selectedTab = static_cast<unsigned int>(i);
            }
            ImGui::PopStyleColor(4);
            ImGui::PopID();
        }

        ImGui::PopStyleVar(2);
        ImGui::EndChild();

        ImGui::SameLine(0.f, 10.f * scale);

        // Component area. A single column is used in portrait/narrow layouts;
        // landscape and tablet layouts get the two-column feature grid.
        ImGui::BeginChild("##emerald-modules-content", ImVec2(0.f, 0.f), true);
        std::string const categoryTitle = i18n::get_(tabs[m_selectedTab].getTitle());
        ImGui::TextColored(ImVec4(0.42f, 0.91f, 0.75f, 1.f), "%s", categoryTitle.c_str());
        ImGui::Separator();
        ImGui::Spacing();

        auto& components = tabs[m_selectedTab].getComponents();
        float const componentWidth = ImGui::GetContentRegionAvail().x;
        int const columnCount = componentWidth >= 520.f * scale ? 2 : 1;
        ImGui::Columns(columnCount, "##emerald-feature-grid", false);

        unsigned int visibleCount = 0;
        for (auto& component : components) {
            if (component->getFlags() & ComponentFlags::DisablePanel) continue;
            std::string const title = i18n::get_(component->getTitle());
            if (!matchesSearch(title, m_searchQuery)) continue;

            ImGui::PushID(component->getId().c_str());
            renderer->visitComponent(component.get());
            ImGui::PopID();
            ++visibleCount;
            if (columnCount == 2) ImGui::NextColumn();
        }

        ImGui::Columns(1, nullptr, false);
        if (visibleCount == 0) {
            ImGui::Spacing();
            ImGui::TextDisabled(m_searchQuery.empty() ? "No features in this category" : "No matching features");
        }
        ImGui::EndChild();
        ImGui::EndChild();
        ImGui::End();

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);

        if (closeRequested) {
            renderer->queueAfterDrawing([] {
                if (auto* current = ImGuiRenderer::get(); current && current->isToggled()) {
                    current->toggle();
                }
            });
        }
    }

    void PanelLayout::toggle(bool state) {
        m_canForceKeyboardFocus = state;
    }
}
