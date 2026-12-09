#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <atomic>
#include <deque>

/**
    Online-only Mix Aura license client.

    The plugin communicates only with the public HTTPS API of the existing
    Mix Aura intermediary server. No Faaze SDK, Faaze key, API credential,
    signing seed, private key, or shared activation password is compiled here.

    Network and disk operations run on this worker thread, never in processBlock().
*/
class RemoteLicenseClient final : private juce::Thread,
                                  public juce::ChangeBroadcaster
{
public:
    RemoteLicenseClient();
    ~RemoteLicenseClient() override;

    void activate (const juce::String& email, const juce::String& licenseKey);
    void revalidateStored();

    bool isLicensed() const noexcept { return licensed.load (std::memory_order_acquire); }
    bool isBusy() const noexcept { return busy.load (std::memory_order_acquire); }
    juce::String getStatus() const;

private:
    enum class RequestKind { activate, validate, loadAndValidate };

    struct Request
    {
        RequestKind kind = RequestKind::loadAndValidate;
        juce::String email;
        juce::String key;
    };

    struct Credentials
    {
        juce::String email;
        juce::String key;
        bool valid = false;
    };

    void run() override;
    void enqueue (Request request);
    void perform (Request request);
    bool postJson (const juce::String& endpoint,
                   const juce::String& email,
                   const juce::String& key,
                   juce::String& responseMessage,
                   juce::String& responseCode);
    bool parseServerResponse (const juce::String& body,
                              juce::String& responseMessage,
                              juce::String& responseCode) const;
    void setState (bool isValid, bool isWorking, const juce::String& message);

    static juce::String getOrCreateDeviceId();
    static juce::File getCredentialFile();
    static bool saveCredentialsSecurely (const juce::String& email, const juce::String& key);
    static Credentials loadCredentialsSecurely();
    static void clearStoredCredentials();

    juce::WaitableEvent wakeEvent;
    juce::CriticalSection queueLock;
    std::deque<Request> requests;
    mutable juce::CriticalSection statusLock;
    juce::String statusMessage { "Aguardando ativação online." };
    std::atomic<bool> licensed { false };
    std::atomic<bool> busy { false };
    juce::String deviceId;
    uint32_t nextRevalidationAtMs = 0; // worker-thread-owned scheduler

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RemoteLicenseClient)
};
