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
            auto const haystack = lowerCopy(title);
            auto const needle = lowerCopy(query);
            return haystack.find(needle) != std::string::npos;
        }
    }

    void PanelLayout::init() {
        m_tabs.clear();

        auto& tabs = Engine::get().getTabs();
        m_tabs.reserve(tabs.size());
        for (auto& tab : tabs) {
            m_tabs.emplace_back(tab.getTitle(), [this, tab = &tab] {
                auto& components = tab->getComponents();
                ImGui::Columns(2, "emerald-mobile-feature-grid", false);
                unsigned int visibleCount = 0;

                for (auto& component : components) {
                    if (component->getFlags() & ComponentFlags::DisablePanel) continue;
                    auto const& title = i18n::get_(component->getTitle());
                    if (!matchesSearch(title, m_searchQuery)) continue;

                    ImGui::PushID(component->getId().c_str());
                    ImGuiRenderer::get()->visitComponent(component.get());
                    ImGui::PopID();

                    ++visibleCount;
                    ImGui::NextColumn();
                }

                ImGui::Columns(1, nullptr, false);
                if (visibleCount == 0) {
                    ImGui::Spacing();
                    ImGui::TextDisabled("No matching modules");
                }
            });
        }

        if (m_selectedTab >= m_tabs.size()) m_selectedTab = 0;
    }

    void PanelLayout::recalculateSize() {
        auto const screen = ImGui::GetIO().DisplaySize;
        auto const scale = ThemeManager::get()->getGlobalScale();

        // Keep the mobile panel centered and fully visible in both portrait and
        // landscape. On wide screens it grows, but remains a compact overlay.
        float const width = std::min(screen.x * 0.84f, 1020.f * scale);
        float const height = std::min(screen.y * 0.84f, 760.f * scale);
        auto const safeWidth = std::max(320.f, std::min(width, screen.x - 16.f));
        auto const safeHeight = std::max(260.f, std::min(height, screen.y - 16.f));
        auto const size = ImVec2(safeWidth, safeHeight);

        ImGui::SetWindowSize(size);
        ImGui::SetWindowPos(ImVec2(
            std::max(8.f, (screen.x - size.x) * 0.5f),
            std::max(8.f, (screen.y - size.y) * 0.5f)
        ));
    }

    void PanelLayout::draw() {
        if (!Engine::get().isToggled() || m_tabs.empty()) return;

        auto* tm = ThemeManager::get();
        auto const scale = tm->getGlobalScale();
        auto& style = ImGui::GetStyle();
        style.WindowRounding = 15.f * scale;
        style.WindowShadowSize = 36.f * scale;
        style.Colors[ImGuiCol_WindowShadow] = ImVec4(0.f, 0.04f, 0.03f, 0.75f);

        constexpr ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoNav;

        ImGui::Begin("##emerald-lite-mobile-menu", nullptr, flags);
        recalculateSize();

        // Header and working search field.
        bool closeRequested = false;
        ImGui::BeginChild("##emerald-header", ImVec2(0.f, 48.f * scale), false,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        auto const accent = static_cast<ImVec4>(tm->getButtonBackgroundColor());
        ImGui::TextColored(accent, "◆");
        ImGui::SameLine(0.f, 8.f * scale);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.f * scale);
        ImGui::TextUnformatted("Emerald Lite");
        ImGui::SameLine();
        auto const searchWidth = std::max(
            80.f * scale,
            std::min(280.f * scale, ImGui::GetContentRegionAvail().x - 40.f * scale)
        );
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2.f * scale);
        ImGui::SetNextItemWidth(searchWidth);
        bool const searchChanged = ImGui::InputTextWithHint(
            "##emerald-search", "Search modules...", &m_searchQuery
        );
        ImGui::SameLine(0.f, 6.f * scale);
        closeRequested = touchPressed(ImGui::Button("X", ImVec2(32.f * scale, 30.f * scale)));
        ImGui::EndChild();

        // When a query changes, jump to the first category containing a match.
        // The user can still switch categories while keeping the query active.
        if (searchChanged && !m_searchQuery.empty()) {
            auto& tabs = Engine::get().getTabs();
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

        // Sidebar with categories.
        float const sidebarWidth = std::clamp(ImGui::GetWindowWidth() * 0.25f, 132.f * scale, 190.f * scale);
        ImGui::Columns(2, "##emerald-main-columns", false);
        ImGui::SetColumnWidth(0, sidebarWidth);

        ImGui::BeginChild("##emerald-category-list", ImVec2(0.f, 0.f), false);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.f * scale, 8.f * scale));
        auto& currentTabs = Engine::get().getTabs();

        for (int i = 0; i < static_cast<int>(currentTabs.size()); ++i) {
            auto const label = i18n::get_(currentTabs[i].getTitle());
            bool const selected = m_selectedTab == static_cast<unsigned int>(i);
            ImGui::PushStyleColor(ImGuiCol_Button, selected
                ? ImVec4(0.08f, 0.58f, 0.47f, 0.96f)
                : ImVec4(0.f, 0.f, 0.f, 0.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.13f, 0.36f, 0.32f, 0.95f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.08f, 0.58f, 0.47f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_Text, currentTabs[i].isSearchedFor()
                ? ImVec4(0.70f, 1.f, 0.88f, 1.f)
                : ImVec4(0.88f, 0.94f, 0.92f, 1.f));
            if (touchPressed(ImGui::Button(label.c_str(), ImVec2(-1.f, 0.f)))) {
                m_selectedTab = static_cast<unsigned int>(i);
            }
            ImGui::PopStyleColor(4);
        }

        ImGui::PopStyleVar(2);
        ImGui::EndChild();

        // Feature cards, rendered in two columns for the mobile view.
        ImGui::NextColumn();
        ImGui::BeginChild("##emerald-modules-content", ImVec2(0.f, 0.f), false);
        if (m_selectedTab >= m_tabs.size()) m_selectedTab = 0;
        m_tabs[m_selectedTab].draw();
        ImGui::EndChild();

        ImGui::Columns(1, nullptr, false);
        ImGui::End();

        if (closeRequested) {
            if (auto* renderer = ImGuiRenderer::get()) {
                renderer->queueAfterDrawing([] {
                    if (auto* current = ImGuiRenderer::get(); current && current->isToggled()) {
                        current->toggle();
                    }
                });
            }
        }
    }

    void PanelLayout::toggle(bool state) {
        m_canForceKeyboardFocus = state;
    }
}
