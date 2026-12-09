#include "RemoteLicenseClient.h"

#include <juce_cryptography/juce_cryptography.h>
#include <cstring>

#if defined(_WIN32)
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <wincrypt.h>
#endif

namespace
{
// Public address of the already-deployed Mix Aura intermediary app.
// This is an endpoint, not a credential. Its TLS certificate is validated by
// the operating system/JUCE HTTP backend; redirects are disabled below.
constexpr const char* kActivateEndpoint = "https://dj9qhhmm8u.zite.so/api/licenseActivate";
constexpr const char* kValidateEndpoint = "https://dj9qhhmm8u.zite.so/api/licenseValidate";
constexpr int kConnectTimeoutMs = 12000;
constexpr uint32_t kRevalidationIntervalMs = 5u * 60u * 1000u;

juce::var makeInputs (const juce::String& email,
                      const juce::String& key,
                      const juce::String& deviceId,
                      bool includeDeviceName)
{
    auto* inputs = new juce::DynamicObject();
    inputs->setProperty ("email", email);
    inputs->setProperty ("key", key);
    inputs->setProperty ("deviceId", deviceId);
    if (includeDeviceName)
    {
        auto name = juce::SystemStats::getComputerName().trim();
        if (name.isEmpty()) name = "Windows PC";
        inputs->setProperty ("deviceName", name);
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("inputs", juce::var (inputs));
    return juce::var (root);
}

bool isDefinitiveLicenseDenial (const juce::String& code)
{
    return code == "invalid_key" || code == "email_mismatch" || code == "revoked"
        || code == "device_removed" || code == "device_limit";
}
}

RemoteLicenseClient::RemoteLicenseClient()
    : juce::Thread ("Mix Aura online license worker"),
      deviceId (getOrCreateDeviceId())
{
    startThread();
}

RemoteLicenseClient::~RemoteLicenseClient()
{
    signalThreadShouldExit();
    wakeEvent.signal();
    stopThread (20000);
}

void RemoteLicenseClient::activate (const juce::String& email, const juce::String& licenseKey)
{
    const auto cleanEmail = email.trim().toLowerCase();
    const auto cleanKey = licenseKey.trim();
    if (cleanEmail.isEmpty() || cleanKey.isEmpty())
    {
        setState (false, false, "Informe o e-mail da compra e a chave de licença.");
        return;
    }

    licensed.store (false, std::memory_order_release);
    setState (false, true, "Conectando ao servidor Mix Aura por HTTPS...");
    enqueue ({ RequestKind::activate, cleanEmail, cleanKey });
}

void RemoteLicenseClient::revalidateStored()
{
    setState (false, true, "Validando licença online...");
    enqueue ({ RequestKind::loadAndValidate, {}, {} });
}

juce::String RemoteLicenseClient::getStatus() const
{
    const juce::ScopedLock lock (statusLock);
    return statusMessage;
}

void RemoteLicenseClient::enqueue (Request request)
{
    {
        const juce::ScopedLock lock (queueLock);
        requests.push_back (std::move (request));
    }
    wakeEvent.signal();
}

void RemoteLicenseClient::setState (bool isValid, bool isWorking, const juce::String& message)
{
    licensed.store (isValid, std::memory_order_release);
    busy.store (isWorking, std::memory_order_release);
    {
        const juce::ScopedLock lock (statusLock);
        statusMessage = message;
    }
    sendChangeMessage();
}

void RemoteLicenseClient::run()
{
    nextRevalidationAtMs = juce::Time::getMillisecondCounter() + kRevalidationIntervalMs;

    while (! threadShouldExit())
    {
        wakeEvent.wait (1000);
        if (threadShouldExit())
            break;

        for (;;)
        {
            Request request;
            bool hasRequest = false;
            {
                const juce::ScopedLock lock (queueLock);
                if (! requests.empty())
                {
                    request = std::move (requests.front());
                    requests.pop_front();
                    hasRequest = true;
                }
            }
            if (! hasRequest)
                break;
            perform (std::move (request));
        }

        const auto now = juce::Time::getMillisecondCounter();
        if (static_cast<uint32_t> (now - nextRevalidationAtMs) < 0x80000000u)
        {
            auto saved = loadCredentialsSecurely();
            if (saved.valid)
            {
                nextRevalidationAtMs = now + (isLicensed() ? kRevalidationIntervalMs : 60000u);
                enqueue ({ RequestKind::validate, saved.email, saved.key });
            }
            else
            {
                nextRevalidationAtMs = now + kRevalidationIntervalMs;
                if (isLicensed())
                    setState (false, false, "A licença não está salva neste usuário do Windows. Ative novamente.");
            }
        }
    }
}

void RemoteLicenseClient::perform (Request request)
{
    if (request.kind == RequestKind::loadAndValidate)
    {
        auto saved = loadCredentialsSecurely();
        if (! saved.valid)
        {
            setState (false, false, "Digite o e-mail da compra e a chave para ativar este computador.");
            return;
        }
        request.kind = RequestKind::validate;
        request.email = std::move (saved.email);
        request.key = std::move (saved.key);
    }

    juce::String message, code;
    const auto endpoint = request.kind == RequestKind::activate ? kActivateEndpoint : kValidateEndpoint;
    const bool accepted = postJson (endpoint, request.email, request.key, message, code);

    if (accepted)
    {
        if (request.kind == RequestKind::activate && ! saveCredentialsSecurely (request.email, request.key))
        {
            setState (false, false, "Licença validada, mas não foi possível salvá-la com segurança no Windows. Verifique o perfil do usuário e tente novamente.");
            request.key.clear();
            return;
        }
        nextRevalidationAtMs = juce::Time::getMillisecondCounter() + kRevalidationIntervalMs;
        setState (true, false, message.isNotEmpty() ? message : "Licença confirmada pelo servidor Mix Aura.");
    }
    else
    {
        if (isDefinitiveLicenseDenial (code))
            clearStoredCredentials();
        nextRevalidationAtMs = juce::Time::getMillisecondCounter() + (request.kind == RequestKind::validate && ! isDefinitiveLicenseDenial (code) ? 60000u : kRevalidationIntervalMs);
        setState (false, false, message.isNotEmpty() ? message : "Não foi possível validar a licença no servidor Mix Aura.");
    }

    // Best-effort removal of the transient key from the request object.
    request.key.clear();
}

bool RemoteLicenseClient::postJson (const juce::String& endpoint,
                                    const juce::String& email,
                                    const juce::String& key,
                                    juce::String& responseMessage,
                                    juce::String& responseCode)
{
    // A valid device identifier is required by the intermediary API.
    if (deviceId.length() != 64 || ! deviceId.containsOnly ("0123456789abcdef"))
    {
        responseMessage = "Não foi possível criar o identificador deste computador. Verifique as permissões da pasta de dados do usuário.";
        responseCode = "device_id_error";
        return false;
    }

    // Do not accept a non-HTTPS endpoint or redirects to another host.
    if ((endpoint != kActivateEndpoint && endpoint != kValidateEndpoint)
        || ! endpoint.startsWith ("https://dj9qhhmm8u.zite.so/api/"))
    {
        responseMessage = "Endpoint de licenciamento HTTPS não configurado corretamente.";
        responseCode = "configuration_error";
        return false;
    }

    const auto body = juce::JSON::toString (makeInputs (email, key, deviceId, endpoint == kActivateEndpoint));
    juce::URL url (endpoint);
    url = url.withPOSTData (body);

    int httpStatus = 0;
    auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                       .withConnectionTimeoutMs (kConnectTimeoutMs)
                       .withNumRedirectsToFollow (0)
                       .withExtraHeaders ("Content-Type: application/json\r\nAccept: application/json\r\n")
                       .withStatusCode (&httpStatus);

    // createInputStream() is synchronous, but this function is only called by
    // the private licensing worker thread, never by the message/audio thread.
    auto stream = url.createInputStream (options);
    if (stream == nullptr)
    {
        responseMessage = "Servidor de licenças indisponível. Verifique sua conexão com a internet.";
        responseCode = "server_unavailable";
        return false;
    }

    const auto bodyText = stream->readEntireStreamAsString();
    if (httpStatus < 200 || httpStatus >= 300)
    {
        responseMessage = "O servidor Mix Aura respondeu com HTTP " + juce::String (httpStatus) + ".";
        responseCode = "http_error";
        return false;
    }

    return parseServerResponse (bodyText, responseMessage, responseCode);
}

bool RemoteLicenseClient::parseServerResponse (const juce::String& body,
                                               juce::String& responseMessage,
                                               juce::String& responseCode) const
{
    const auto parsed = juce::JSON::parse (body);
    if (! parsed.isObject())
    {
        responseMessage = "Resposta inválida do servidor de licenças.";
        responseCode = "invalid_response";
        return false;
    }

    responseCode = parsed.getProperty ("code", {}).toString();
    responseMessage = parsed.getProperty ("message", {}).toString();
    const bool ok = static_cast<bool> (parsed.getProperty ("ok", false));

    // The intermediary server is authoritative. Signed payload/signature fields
    // are intentionally ignored: this client requires online HTTPS confirmation
    // and embeds no Faaze or server signing key.
    if (! ok && responseMessage.isEmpty())
        responseMessage = "A licença não foi aceita pelo servidor Mix Aura.";
    return ok;
}

juce::String RemoteLicenseClient::getOrCreateDeviceId()
{
    const auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                         .getChildFile ("Mix Aura").getChildFile ("Auto Tune 007");
    if (! dir.createDirectory().wasOk() && ! dir.isDirectory())
        return {};
    const auto file = dir.getChildFile ("device.id");
    if (file.existsAsFile())
    {
        const auto existing = file.loadFileAsString().trim().toLowerCase();
        if (existing.length() == 64 && existing.containsOnly ("0123456789abcdef"))
            return existing;
    }

    juce::MemoryOutputStream seed;
    seed.writeString (juce::Uuid().toString() + juce::Uuid().toString());
    const juce::SHA256 digest (seed.getData(), seed.getDataSize());
    const auto id = digest.toHexString().toLowerCase();
    if (! file.replaceWithText (id) || file.loadFileAsString().trim().toLowerCase() != id)
        return {};
    return id;
}

juce::File RemoteLicenseClient::getCredentialFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Mix Aura").getChildFile ("Auto Tune 007").getChildFile ("license.dpapi");
}

bool RemoteLicenseClient::saveCredentialsSecurely (const juce::String& email, const juce::String& key)
{
#if defined(_WIN32)
    auto dir = getCredentialFile().getParentDirectory();
    dir.createDirectory();
    if (! dir.isDirectory())
        return false;

    const auto serialized = email + "\n" + key;
    const auto utf8 = serialized.toRawUTF8();
    DATA_BLOB input { static_cast<DWORD> (std::strlen (utf8)), reinterpret_cast<BYTE*> (const_cast<char*> (utf8)) };
    DATA_BLOB output {};
    if (! CryptProtectData (&input, L"Mix Aura Auto Tune license", nullptr, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &output))
        return false;

    const bool written = getCredentialFile().replaceWithData (output.pbData, output.cbData);
    if (output.pbData != nullptr)
    {
        SecureZeroMemory (output.pbData, output.cbData);
        LocalFree (output.pbData);
    }
    return written;
#else
    juce::ignoreUnused (email, key);
    return false;
#endif
}

RemoteLicenseClient::Credentials RemoteLicenseClient::loadCredentialsSecurely()
{
    Credentials result;
#if defined(_WIN32)
    const auto file = getCredentialFile();
    juce::MemoryBlock encrypted;
    if (! file.existsAsFile() || ! file.loadFileAsData (encrypted) || encrypted.getSize() == 0)
        return result;

    DATA_BLOB input { static_cast<DWORD> (encrypted.getSize()), static_cast<BYTE*> (encrypted.getData()) };
    DATA_BLOB output {};
    if (! CryptUnprotectData (&input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output))
        return result;

    const auto raw = juce::String::fromUTF8 (reinterpret_cast<const char*> (output.pbData), static_cast<int> (output.cbData));
    if (output.pbData != nullptr)
    {
        SecureZeroMemory (output.pbData, output.cbData);
        LocalFree (output.pbData);
    }

    const auto separator = raw.indexOfChar ('\n');
    if (separator > 0 && separator < raw.length() - 1)
    {
        result.email = raw.substring (0, separator).trim().toLowerCase();
        result.key = raw.substring (separator + 1).trim();
        result.valid = result.email.isNotEmpty() && result.key.isNotEmpty();
    }
#endif
    return result;
}

void RemoteLicenseClient::clearStoredCredentials()
{
    const auto file = getCredentialFile();
    if (file.existsAsFile())
        file.deleteFile();
}
