#pragma once

#include <godot_cpp/classes/texture2d.hpp>

struct sd_bus;

namespace CspDiscordRpcGdCpp
{

class LinuxTray final
{
public:
    enum class Action { Idle, Restore, Quit };

    LinuxTray() = default;
    ~LinuxTray();
    LinuxTray(const LinuxTray&) = delete;
    LinuxTray& operator=(const LinuxTray&) = delete;

    bool HideWindow(const godot::Ref<godot::Texture2D>& Icon);
    bool IsHidden() const { return Bus != nullptr; }
    Action Poll();
    void RestoreWindow();
    void Close();
    void Request(Action Value) { Pending = Value; }
    const godot::PackedByteArray& GetPixels() const { return Pixels; }

private:
    sd_bus* Bus = nullptr;
    godot::PackedByteArray Pixels;
    Action Pending = Action::Idle;
};

} // namespace CspDiscordRpcGdCpp
