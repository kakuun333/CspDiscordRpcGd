#include "SingleInstance.h"

#ifdef _WIN32
    #include <windows.h>
#else
    #include "godot_cpp/classes/os.hpp"
    #include <cerrno>
    #include <fcntl.h>
    #include <sys/file.h>
    #include <sys/stat.h>
    #include <unistd.h>
#endif

namespace CspDiscordRpcGdCpp
{

SingleInstance::Result SingleInstance::Acquire()
{
#ifdef _WIN32
    // Creation and ownership election are atomic even for simultaneous cold starts.
    static constexpr wchar_t ActivationEvent[] = L"Local\\CspDiscordRpcGd.Activate.1";
    Event = CreateEventW(nullptr, FALSE, FALSE, ActivationEvent);
    if (!Event) return Result::Failed;
    if (GetLastError() != ERROR_ALREADY_EXISTS) return Result::Primary;
    const bool Sent = SetEvent(Event) != FALSE;
    Release();
#else
    const auto Path = godot::OS::get_singleton()->get_user_data_dir().path_join("instance.lock").utf8();
    Descriptor = open(Path.get_data(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (Descriptor < 0) return Result::Failed;
    if (flock(Descriptor, LOCK_EX | LOCK_NB) == 0)
    {
        ftruncate(Descriptor, 0);
        return Result::Primary;
    }
    // The lock stays on the same inode. A nonzero length is a coalesced wake request.
    const bool Sent = errno == EWOULDBLOCK && ftruncate(Descriptor, 1) == 0;
    Release();
#endif
    return Sent ? Result::Activated : Result::Failed;
}

bool SingleInstance::ConsumeActivation() const
{
#ifdef _WIN32
    return Event && WaitForSingleObject(Event, 0) == WAIT_OBJECT_0;
#else
    struct stat Info{};
    return Descriptor >= 0 && fstat(Descriptor, &Info) == 0 && Info.st_size > 0 && ftruncate(Descriptor, 0) == 0;
#endif
}

void SingleInstance::Release()
{
#ifdef _WIN32
    if (Event) CloseHandle(Event);
    Event = nullptr;
#else
    if (Descriptor >= 0) close(Descriptor);
    Descriptor = -1;
#endif
}

} // namespace CspDiscordRpcGdCpp
