#include "window.hpp"

#include <algorithm>
#include <array>
#include <functional>

#include <modules/config/config.hpp>
#include <modules/gui/imgui/imgui.hpp>
#include <modules/gui/theming/manager.hpp>

namespace eclipse::gui::imgui {
    namespace {
        ImVec4 accentForWindow(std::string const& title) {
            // Each category gets its own header tint in PC View, similar to the
            // separate colored category strips in the reference screenshots.
            static const std::array<ImVec4, 6> accents = {
                ImVec4(0.16f, 0.67f, 0.55f, 1.f),
                ImVec4(0.20f, 0.56f, 0.78f, 1.f),
                ImVec4(0.59f, 0.38f, 0.75f, 1.f),
                ImVec4(0.76f, 0.43f, 0.23f, 1.f),
                ImVec4(0.70f, 0.56f, 0.20f, 1.f),
                ImVec4(0.22f, 0.65f, 0.39f, 1.f)
            };
            return accents[std::hash<std::string>{}(title) % accents.size()];
        }
    }

    float Window::getLayoutWindowWidth(float scale) {
        ImVec2 const screen = ImGui::GetIO().DisplaySize;
        float const margin = ThemeManager::get()->getWindowMargin() * scale;
        float const desktopWidth = MIN_SIZE.x * scale;

        // A portrait phone cannot fit several 220px desktop columns. Give each
        // PC View window the usable width so categories remain readable and
        // stack vertically instead of becoming clipped slivers.
        if (screen.x <= desktopWidth * 2.f + margin * 3.f) {
            return std::max(160.f * scale, screen.x - margin * 2.f);
        }
        return desktopWidth;
    }

    Window::Window(std::string title, Function<void()>&& onDraw) {
        m_title = std::move(title);
        m_drawCallback = std::move(onDraw);
        m_position = ImVec2(0, 0);
        m_drawPosition = m_position;
        m_size = ImVec2(MIN_SIZE);
        m_isOpen = true;
    }

    void Window::draw() {
        if (!isOnScreen()) return;

        auto* tm = ThemeManager::get();
        auto* renderer = ImGuiRenderer::get();
        if (!tm || !renderer) return;

        float const scale = tm->getGlobalScale();
        ImVec2 const screenSize = ImGui::GetIO().DisplaySize;
        float const bottomMargin = tm->getWindowMargin() * scale;
        float const layoutWidth = getLayoutWindowWidth(scale);
        float const minHeight = MIN_SIZE.y * scale;
        float const maxSizeH = std::max(
            minHeight,
            std::min(MAX_SIZE.y * scale, screenSize.y - m_position.y - bottomMargin)
        );
        ImVec4 const accent = accentForWindow(m_title);

        ImGui::SetNextWindowSizeConstraints(ImVec2(layoutWidth, minHeight), ImVec2(layoutWidth, maxSizeH));
        ImGui::SetNextWindowCollapsed(!m_isOpen, ImGuiCond_Always);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 9.f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.2f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(9.f * scale, 8.f * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5.f * scale);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.075f, 0.082f, 0.09f, 0.97f));
        ImGui::PushStyleColor(ImGuiCol_Border, accent);
        ImGui::PushStyleColor(ImGuiCol_TitleBg, ImVec4(accent.x * 0.64f, accent.y * 0.64f, accent.z * 0.64f, 0.96f));
        ImGui::PushStyleColor(ImGuiCol_TitleBgActive, accent);
        ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, ImVec4(accent.x * 0.48f, accent.y * 0.48f, accent.z * 0.48f, 0.94f));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.13f, 0.16f, 0.17f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.18f, 0.27f, 0.26f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.13f, 0.34f, 0.30f, 1.f));

        if (renderer->beginWindow(m_title)) {
            ImVec2 const windowPos = ImGui::GetWindowPos();
            ImVec2 const windowSize = ImGui::GetWindowSize();
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImVec2(windowPos.x + 1.f * scale, windowPos.y + 1.f * scale),
                ImVec2(windowPos.x + windowSize.x - 1.f * scale, windowPos.y + 4.f * scale),
                ImGui::ColorConvertFloat4ToU32(accent), 4.f * scale
            );
            m_drawCallback();
        }

        // Allow moving the window and preserve its location between frames.
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left) && ImGui::IsWindowHovered()) {
            m_position = ImGui::GetWindowPos();
            m_drawPosition = m_position;
            config::setTemp("draggingWindow", true);
        }

        m_size = ImGui::GetWindowSize();
        m_isOpen = !ImGui::IsWindowCollapsed();
        ImGui::SetWindowPos(m_drawPosition);
        renderer->endWindow();

        ImGui::PopStyleColor(8);
        ImGui::PopStyleVar(4);
    }

    bool Window::isOpen() const { return m_isOpen; }
    void Window::setOpen(bool open) { m_isOpen = open; }

    bool Window::isOnScreen() const {
        ImVec2 const screenSize = ImGui::GetIO().DisplaySize;
        return m_position.x + m_size.x >= 0 &&
               m_position.y + m_size.y >= 0 &&
               m_position.x < screenSize.x &&
               m_position.y < screenSize.y;
    }

    std::string const& Window::getTitle() const { return m_title; }
    void Window::setTitle(std::string title) { m_title = std::move(title); }
    ImVec2 const& Window::getPosition() const { return m_position; }
    void Window::setPosition(ImVec2 const& position) { m_position = position; }
    ImVec2 const& Window::getDrawPosition() const { return m_drawPosition; }
    void Window::setDrawPosition(ImVec2 const& position) { m_drawPosition = position; }
    ImVec2 const& Window::getSize() const { return m_size; }
    void Window::setSize(ImVec2 const& size) { m_size = size; }

    void Window::applyJson(matjson::Value const& json) {
        if (json.contains("pos")) {
            auto& pos = json["pos"];
            setPosition({
                pos["x"].as<float>().unwrapOrDefault(),
                pos["y"].as<float>().unwrapOrDefault()
            });
        }
        if (json.contains("open")) setOpen(json["open"].as<bool>().unwrapOrDefault());
        if (json.contains("title")) setTitle(json["title"].as<std::string>().unwrapOrDefault());
    }

    std::unique_ptr<animation::MoveAction> Window::animateTo(
        ImVec2 const& target,
        double duration,
        animation::EasingFunction easing,
        bool useRealPosition
    ) {
        auto action = animation::MoveAction::create(duration, &m_drawPosition, target, easing);
        if (useRealPosition) m_position = target;
        return std::move(action);
    }
}

matjson::Value matjson::Serialize<eclipse::gui::imgui::Window>::toJson(
    eclipse::gui::imgui::Window const& window
) {
    return makeObject({
        {"pos", makeObject({
            {"x", window.getPosition().x},
            {"y", window.getPosition().y}
        })},
        {"open", window.isOpen()},
        {"title", window.getTitle()}
    });
}

geode::Result<eclipse::gui::imgui::Window> matjson::Serialize<eclipse::gui::imgui::Window>::fromJson(Value const& value) {
    return geode::Err("Use Window::applyJson() instead of deserializing directly");
}
