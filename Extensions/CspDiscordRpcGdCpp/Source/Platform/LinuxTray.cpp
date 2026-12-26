#include "LinuxTray.h"

#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/image.hpp>
#include <algorithm>
#include <string_view>
#include <systemd/sd-bus.h>
#include <X11/Xlib.h>

namespace CspDiscordRpcGdCpp
{
namespace
{

using Action = LinuxTray::Action;
constexpr char Watcher[] = "org.kde.StatusNotifierWatcher";
constexpr char WatcherPath[] = "/StatusNotifierWatcher";
constexpr char ItemPath[] = "/StatusNotifierItem";
constexpr char MenuPath[] = "/Menu";
constexpr int IconSize = 32;

int ReadProperty(sd_bus*, const char*, const char*, const char* Name, sd_bus_message* Reply, void* Data, sd_bus_error*)
{
    const std::string_view Key(Name);
    if (Key == "Category") return sd_bus_message_append(Reply, "s", "ApplicationStatus");
    if (Key == "Status") return sd_bus_message_append(Reply, "s", "Active");
    if (Key == "IconName") return sd_bus_message_append(Reply, "s", "");
    if (Key == "ItemIsMenu") return sd_bus_message_append(Reply, "b", 0);
    if (Key == "Menu") return sd_bus_message_append(Reply, "o", MenuPath);
    if (Key == "IconPixmap")
    {
        const auto& Pixels = static_cast<LinuxTray*>(Data)->GetPixels();
        int Result = sd_bus_message_open_container(Reply, 'a', "(iiay)");
        if (Result >= 0) Result = sd_bus_message_open_container(Reply, 'r', "iiay");
        if (Result >= 0) Result = sd_bus_message_append(Reply, "ii", IconSize, IconSize);
        if (Result >= 0) Result = sd_bus_message_append_array(Reply, 'y', Pixels.ptr(), Pixels.size());
        if (Result >= 0) Result = sd_bus_message_close_container(Reply);
        if (Result >= 0) Result = sd_bus_message_close_container(Reply);
        return Result;
    }
    return sd_bus_message_append(Reply, "s", "CspDiscordRpcGd");
}

int Activate(sd_bus_message* Message, void* Data, sd_bus_error*)
{
    static_cast<LinuxTray*>(Data)->Request(Action::Restore);
    return sd_bus_reply_method_return(Message, "");
}

int GetLayout(sd_bus_message* Message, void*, sd_bus_error*)
{
    // DBusMenu represents each child as a variant containing (id, properties, children).
    return sd_bus_reply_method_return(Message, "u(ia{sv}av)", 1u,
        0, 1, "children-display", "s", "submenu", 2,
        "(ia{sv}av)", 1, 1, "label", "s", "Show", 0,
        "(ia{sv}av)", 2, 1, "label", "s", "Exit", 0);
}

int MenuEvent(sd_bus_message* Message, void* Data, sd_bus_error*)
{
    int32_t Id;
    const char* Event;
    const int Result = sd_bus_message_read(Message, "is", &Id, &Event);
    if (Result <= 0) return Result;
    if (std::string_view(Event) == "clicked" && (Id == 1 || Id == 2))
        static_cast<LinuxTray*>(Data)->Request(Id == 1 ? Action::Restore : Action::Quit);
    return sd_bus_reply_method_return(Message, "");
}

int AboutToShow(sd_bus_message* Message, void*, sd_bus_error*)
{
    return sd_bus_reply_method_return(Message, "b", 0);
}

constexpr auto Method = SD_BUS_VTABLE_UNPRIVILEGED;
constexpr auto Constant = SD_BUS_VTABLE_PROPERTY_CONST;
const sd_bus_vtable Item[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("Activate", "ii", "", Activate, Method),
    SD_BUS_METHOD("SecondaryActivate", "ii", "", Activate, Method),
    SD_BUS_METHOD("ContextMenu", "ii", "", Activate, Method),
    SD_BUS_PROPERTY("Category", "s", ReadProperty, 0, Constant),
    SD_BUS_PROPERTY("Id", "s", ReadProperty, 0, Constant),
    SD_BUS_PROPERTY("Title", "s", ReadProperty, 0, Constant),
    SD_BUS_PROPERTY("Status", "s", ReadProperty, 0, Constant),
    SD_BUS_PROPERTY("IconName", "s", ReadProperty, 0, Constant),
    SD_BUS_PROPERTY("IconPixmap", "a(iiay)", ReadProperty, 0, Constant),
    SD_BUS_PROPERTY("ItemIsMenu", "b", ReadProperty, 0, Constant),
    SD_BUS_PROPERTY("Menu", "o", ReadProperty, 0, Constant),
    SD_BUS_VTABLE_END
};

const sd_bus_vtable Menu[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("GetLayout", "iias", "u(ia{sv}av)", GetLayout, Method),
    SD_BUS_METHOD("Event", "isvu", "", MenuEvent, Method),
    SD_BUS_METHOD("AboutToShow", "i", "b", AboutToShow, Method),
    SD_BUS_VTABLE_END
};

} // namespace

LinuxTray::~LinuxTray()
{
    Close();
}

bool LinuxTray::HideWindow(const godot::Ref<godot::Texture2D>& Icon)
{
    if (Bus) return true;
    auto* Server = godot::DisplayServer::get_singleton();
    if (!Server || Server->get_name() != "X11" || Icon.is_null()) return false;
    auto* DisplayHandle = reinterpret_cast<Display*>(Server->window_get_native_handle(godot::DisplayServer::DISPLAY_HANDLE));
    const auto WindowHandle = Server->window_get_native_handle(godot::DisplayServer::WINDOW_HANDLE);
    if (!DisplayHandle || !WindowHandle) return false;

    auto Image = Icon->get_image();
    if (Image.is_null() || Image->is_empty()) return false;
    Image->clear_mipmaps();
    Image->resize(IconSize, IconSize);
    Image->convert(godot::Image::FORMAT_RGBA8);
    Pixels = Image->get_data();
    if (Pixels.size() != IconSize * IconSize * 4) return false;
    // StatusNotifierItem uses ARGB in network byte order.
    auto* Bytes = Pixels.ptrw();
    for (int I = 0; I < IconSize * IconSize * 4; I += 4)
        std::rotate(Bytes + I, Bytes + I + 3, Bytes + I + 4);

    // The watcher unregisters the icon when this private connection closes.
    if (sd_bus_open_user(&Bus) < 0) return false;
    sd_bus_set_method_call_timeout(Bus, 1000000);
    int Host = 0;
    if (sd_bus_get_property_trivial(Bus, Watcher, WatcherPath, Watcher, "IsStatusNotifierHostRegistered", nullptr, 'b', &Host) < 0 ||
        !Host ||
        sd_bus_add_object_vtable(Bus, nullptr, ItemPath, "org.kde.StatusNotifierItem", Item, this) < 0 ||
        sd_bus_add_object_vtable(Bus, nullptr, MenuPath, "com.canonical.dbusmenu", Menu, this) < 0 ||
        sd_bus_add_match(Bus, nullptr, "type='signal',sender='org.freedesktop.DBus',interface='org.freedesktop.DBus',"
                         "member='NameOwnerChanged',arg0='org.kde.StatusNotifierWatcher'",
                         [](sd_bus_message*, void* Data, sd_bus_error*) {
                             static_cast<LinuxTray*>(Data)->Request(Action::Restore);
                             return 0;
                         }, this) < 0 ||
        sd_bus_call_method(Bus, Watcher, WatcherPath, Watcher, "RegisterStatusNotifierItem", nullptr, nullptr, "s", ItemPath) < 0 ||
        !XWithdrawWindow(DisplayHandle, WindowHandle, DefaultScreen(DisplayHandle)))
    {
        Close();
        return false;
    }
    XFlush(DisplayHandle);
    return true;
}

LinuxTray::Action LinuxTray::Poll()
{
    if (!Bus) return Action::Idle;
    // Dispatch on Godot's main thread, then finish the action outside the callback.
    for (int I = 0; I < 32 && Pending == Action::Idle; ++I)
    {
        const int Result = sd_bus_process(Bus, nullptr);
        if (Result < 0) return Action::Restore;
        if (Result == 0) break;
    }
    return Pending;
}

void LinuxTray::RestoreWindow()
{
    if (!Bus) return;
    auto* Server = godot::DisplayServer::get_singleton();
    auto* DisplayHandle = reinterpret_cast<Display*>(Server->window_get_native_handle(godot::DisplayServer::DISPLAY_HANDLE));
    XMapRaised(DisplayHandle, Server->window_get_native_handle(godot::DisplayServer::WINDOW_HANDLE));
    XFlush(DisplayHandle);
    Close();
}

void LinuxTray::Close()
{
    Bus = sd_bus_flush_close_unref(Bus);
    Pending = Action::Idle;
}

} // namespace CspDiscordRpcGdCpp
