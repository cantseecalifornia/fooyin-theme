#pragma once

#include <core/plugins/coreplugin.h>
#include <core/plugins/plugin.h>
#include <gui/plugins/guiplugin.h>

namespace Fooyin {
class MusicLibrary;
class PlayerController;
class PlaylistHandler;
class SettingsManager;
} // namespace Fooyin

namespace Fooyin::Georgia {
class GeorgiaTheme;

class GeorgiaPlugin : public QObject,
                      public Plugin,
                      public CorePlugin,
                      public GuiPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID FOOYIN_PLUGIN_IID FILE "georgia.json")
    Q_INTERFACES(Fooyin::Plugin Fooyin::CorePlugin Fooyin::GuiPlugin)

public:
    void initialise(const CorePluginContext& context) override;
    void initialise(const GuiPluginContext& context) override;

private:
    PlayerController* m_playerController{nullptr};
    SettingsManager* m_settings{nullptr};
    PlaylistHandler* m_playlistHandler{nullptr};
    MusicLibrary* m_library{nullptr};
    GeorgiaTheme* m_theme{nullptr};
};
} // namespace Fooyin::Georgia
