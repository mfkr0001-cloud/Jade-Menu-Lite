#include "tabbed.hpp"
#include <utils.hpp>
#include <modules/config/config.hpp>
#include <modules/gui/gui.hpp>
#include <modules/gui/components/base-component.hpp>
#include <modules/gui/imgui/imgui.hpp>
#include <modules/gui/theming/manager.hpp>

namespace eclipse::gui::imgui {

    void TabbedLayout::init() {
        m_windows.clear();

        auto& tabs = Engine::get().getTabs();
        m_windows.reserve(tabs.size());
        for (auto& tab : tabs) {
            m_windows.emplace_back(tab.getTitle(), [tab = &tab] {
                for (auto& component : tab->getComponents()) {
                    if (component->getFlags() & ComponentFlags::DisableTabbed) continue;
                    ImGuiRenderer::get()->visitComponent(component.get());
                }
            });
        }

        auto windowStates = config::get("windows", std::vector<matjson::Value>());
        for (auto& windowState : windowStates) {
            auto title = windowState["title"].as<std::string>().unwrapOrDefault();
            auto window = std::ranges::find_if(m_windows, [&title](Window const& item) {
                return item.getTitle() == title;
            });
            if (window != m_windows.end()) {
                window->applyJson(windowState);
                window->setDrawPosition(window->getPosition());
            }
        }

        m_preloadStep = config::get("menu.animateWindows", true) ? 0 : 2;
    }

    bool TabbedLayout::shouldRender() const {
        return Engine::get().isToggled() || wantStayVisible();
    }

    bool TabbedLayout::wantStayVisible() const {
        return !m_actions.empty() || m_preloadStep < 2;
    }

    void TabbedLayout::draw() {
        switch (m_preloadStep) {
            case 0:
                ImGui::GetStyle().Alpha = 0.f;
                ImGui::GetStyle().WindowShadowSize = 0.f;
                for (auto& window : m_windows) window.draw();
                {
                    auto windowStates = config::get("windows", std::vector<matjson::Value>());
                    for (auto& windowState : windowStates) {
                        auto title = windowState["title"].as<std::string>().unwrapOrDefault();
                        auto window = std::ranges::find_if(m_windows, [&title](Window const& item) {
                            return item.getTitle() == title;
                        });
                        if (window != m_windows.end()) window->applyJson(windowState);
                    }
                }
                m_preloadStep = 1;
                return;

            case 1:
                for (auto& window : m_windows) {
                    window.draw();
                    window.setDrawPosition(randomWindowPosition(window));
                }
                ImGui::GetStyle().Alpha = 1.f;
                m_preloadStep = 2;
                return;

            default:
                break;
        }

        float const deltaTime = ImGui::GetIO().DeltaTime;
        for (auto const& action : m_actions) action->update(deltaTime);
        std::erase_if(m_actions, [](auto& action) { return action->isFinished(); });

        if (!shouldRender()) return;
        for (auto& window : m_windows) window.draw();

        bool const isDragging = config::getTemp<"draggingWindow">(false);
        bool const stackEnabled = config::get<"menu.stackWindows", bool>(true);
        if (m_actions.empty() && !isDragging && stackEnabled) stackWindows();

        config::setTemp("draggingWindow", false);
        if (m_actions.empty()) m_canForceKeyboardFocus = false;
    }

    void TabbedLayout::toggle(bool state) {
        m_canForceKeyboardFocus = state;
        if (!state) {
            std::vector<matjson::Value> windowStates;
            for (auto& window : m_windows) windowStates.push_back(window);
            config::set("windows", windowStates);
        }

        if (config::get<bool>("menu.animateWindows", true)) {
            double const duration = config::get("menu.animationDuration", 0.3);
            auto const easingType = config::get("menu.animationEasingType", animation::Easing::Quadratic);
            auto const easingMode = config::get("menu.animationEasingMode", animation::EasingMode::EaseInOut);
            auto easing = animation::getEasingFunction(easingType, easingMode);
            for (auto& window : m_windows) {
                auto target = state ? window.getPosition() : randomWindowPosition(window);
                m_actions.push_back(window.animateTo(target, duration, easing));
            }
        }
    }

    ImVec2 TabbedLayout::randomWindowPosition(Window const& window) {
        ImVec2 const screenSize = ImGui::GetIO().DisplaySize;
        ImVec2 const windowSize = window.getSize();
        float const maxX = std::max(0.f, screenSize.x - windowSize.x);
        float const maxY = std::max(0.f, screenSize.y - windowSize.y);
        switch (utils::random(3)) {
            case 0: return ImVec2(utils::random(maxX), -windowSize.y);
            case 1: return ImVec2(utils::random(maxX), screenSize.y);
            case 2: return ImVec2(-windowSize.x, utils::random(maxY));
            default: return ImVec2(screenSize.x, utils::random(maxY));
        }
    }

    std::vector<std::pair<Window*, ImVec2>> TabbedLayout::getStackedPositions() {
        constexpr std::array<std::string_view, 2> BuiltInWindows = {"Interface", "Keybinds"};
        auto* tm = ThemeManager::get();
        float const scale = tm->getGlobalScale();
        float const margin = tm->getWindowMargin() * scale;
        ImVec2 const screenSize = ImGui::GetIO().DisplaySize;
        float const windowWidth = Window::getLayoutWindowWidth(scale);

        int const columns = std::max(1, static_cast<int>(
            (screenSize.x - margin) / std::max(1.f, windowWidth + margin)
        ));
        // A locked first column consumes one full column. On a narrow phone
        // there is only one column, so disable the lock instead of creating a
        // zero-length height vector and dereferencing min_element(end).
        bool const firstColumnLock =
            config::get<"menu.lockFirstColumn", bool>(false) && columns > 1;

        float freeSpace = margin;
        if (config::get<"menu.horizontallyCenter", bool>(true)) {
            float const usedWidth = columns * (windowWidth + margin);
            freeSpace += std::max(0.f, (screenSize.x - margin - usedWidth) * 0.5f);
        }

        std::vector<std::pair<Window*, ImVec2>> positions;
        positions.reserve(m_windows.size());

        float x = freeSpace;
        float y = margin;
        if (firstColumnLock) {
            for (auto const title : BuiltInWindows) {
                auto it = std::ranges::find_if(m_windows, [&title](Window const& window) {
                    return window.getTitle() == title;
                });
                if (it != m_windows.end()) {
                    positions.emplace_back(&(*it), ImVec2(x, y));
                    y += it->getSize().y + margin;
                }
            }
        }

        int const columnCount = std::max(1, firstColumnLock ? columns - 1 : columns);
        std::vector<float> heights(static_cast<size_t>(columnCount), margin);
        for (auto& window : m_windows) {
            if (firstColumnLock &&
                std::ranges::find(BuiltInWindows, window.getTitle()) != BuiltInWindows.end()) {
                continue;
            }

            auto minIt = std::ranges::min_element(heights);
            auto const index = static_cast<size_t>(std::distance(heights.begin(), minIt));
            int const windowColumn = firstColumnLock ? static_cast<int>(index) + 1 : static_cast<int>(index);
            positions.emplace_back(
                &window,
                ImVec2(static_cast<float>(windowColumn) * (windowWidth + margin) + freeSpace, *minIt)
            );
            *minIt += window.getSize().y + margin;
        }

        return positions;
    }

    void TabbedLayout::stackWindows() {
        double const duration = config::get<"menu.animationDuration", double>(0.3);
        auto const easingType = config::get<"menu.animationEasingType", animation::Easing>(animation::Easing::Quadratic);
        auto const easingMode = config::get<"menu.animationEasingMode", animation::EasingMode>(animation::EasingMode::EaseInOut);
        auto easing = animation::getEasingFunction(easingType, easingMode);

        for (auto& [window, target] : getStackedPositions()) {
            if (window->getPosition().x == target.x && window->getPosition().y == target.y) continue;
            m_actions.push_back(window->animateTo(target, duration, easing, true));
        }
    }
}
