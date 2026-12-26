#pragma once

namespace CspDiscordRpcGdCpp
{

// The operating system releases ownership if the application exits unexpectedly.
class SingleInstance final
{
public:
    enum class Result { Primary, Activated, Failed };
    SingleInstance() = default;
    ~SingleInstance() { Release(); }
    SingleInstance(const SingleInstance&) = delete;
    SingleInstance& operator=(const SingleInstance&) = delete;
    Result Acquire();
    bool ConsumeActivation() const;
    void Release();

private:
#ifdef _WIN32
    void* Event = nullptr;
#else
    int Descriptor = -1;
#endif
};

} // namespace CspDiscordRpcGdCpp
