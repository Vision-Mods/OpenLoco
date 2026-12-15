#pragma once

#include "Graphics/Colour.h"
#include <OpenLoco/Engine/Ui/Point.hpp>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace OpenLoco::Gfx
{
    struct RenderTarget;
}

namespace OpenLoco::Paint
{
    struct PaintRecordedColumn;
}

namespace OpenLoco::Ui
{
    struct Viewport;
}

// Renderer plugins (RendererPluginApi.h) draw the main view, chosen in Options › Rendering (Config::rendererPlugin).
// While one wants the view, the whole screen repaints each frame and the main view is painted whole, once, its images
// recorded for the plugin (Viewport::paint).
namespace OpenLoco::Ui::RendererPlugins
{
    // OpenLocoRendererOption
    struct Option
    {
        std::string id;
        std::string name;
        std::string tooltip; // may be empty
        std::vector<std::string> choices;
        uint32_t defaultChoice;
    };

    struct Description
    {
        std::string id; // for Config::rendererPlugin
        std::string name;
        std::vector<Option> options;
    };

    // Looked for the first time this is asked
    const std::vector<Description>& getPlugins();

    // The plugin Config::rendererPlugin names, or nullptr
    const Description* getSelectedPlugin();

    // The player's choice, else the option's default
    uint32_t getOptionChoice(const Description& plugin, const Option& option);

    // Kept in Config (not written)
    void setOptionChoice(const Description& plugin, const Option& option, uint32_t choice);

    // "renderers" in the user directory
    std::filesystem::path getDirectory();

    // Once a frame, before input: follows the setting and makes rotations a plugin held
    void update();

    // Destroys the plugin's renderer, at exit
    void shutdown();

    // The player rotates the main view: false to make it at once
    bool beginRotation(int32_t direction);

    // Whether a plugin draws viewport (the main one), or any for nullptr
    bool drawsViewport(const Viewport* viewport);

    // How far past the viewport's edges to paint, in pixels
    Ui::Point getOverscan(const Viewport& viewport);

    // Has the plugin draw the recorded columns into rt (the viewport's pixels): false to draw them as usual
    bool drawViewport(const Viewport& viewport, const Paint::PaintRecordedColumn* columns, size_t columnCount, const Gfx::RenderTarget& rt, PaletteIndex_t backing);

    // Images were reloaded: those a plugin drew are stale
    void invalidateImages();
}
