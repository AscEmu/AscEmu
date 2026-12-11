/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "SystemTrust.hpp"

#include "BattleNetStatus.hpp"
#include "LauncherLog.hpp"
#include "Paths.hpp"
#include "Text.hpp"
#include "TlsProbe.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>
#include <vector>

#include <windows.h>
#include <shellapi.h>
#include <wincrypt.h>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr DWORD ElevationWaitMs = 30000;
        constexpr DWORD ElevationPollMs = 100;

        using Thumbprint = std::array<uint8_t, 20>;

        std::vector<uint8_t> readFile(const std::filesystem::path& path)
        {
            std::ifstream file(path, std::ios::binary);
            return std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        }

        // SHA-1 of an encoded certificate, nothing when the bytes are no certificate
        std::optional<Thumbprint> thumbprintOf(const std::vector<uint8_t>& encoded)
        {
            const PCCERT_CONTEXT certificate = CertCreateCertificateContext(X509_ASN_ENCODING, encoded.data(), static_cast<DWORD>(encoded.size()));
            if (certificate == nullptr)
                return std::nullopt;

            Thumbprint thumbprint{};
            DWORD size = static_cast<DWORD>(thumbprint.size());
            const bool read = CertGetCertificateContextProperty(certificate, CERT_SHA1_HASH_PROP_ID, thumbprint.data(), &size) && size == thumbprint.size();
            CertFreeCertificateContext(certificate);

            if (!read)
                return std::nullopt;
            return thumbprint;
        }

        // thumbprint of a certificate file, PEM text or binary
        std::optional<Thumbprint> thumbprintOfFile(const std::filesystem::path& path)
        {
            const std::vector<uint8_t> content = readFile(path);
            if (content.empty())
                return std::nullopt;

            DWORD size = 0;
            const char* text = reinterpret_cast<const char*>(content.data());
            if (CryptStringToBinaryA(text, static_cast<DWORD>(content.size()), CRYPT_STRING_BASE64HEADER, nullptr, &size, nullptr, nullptr))
            {
                std::vector<uint8_t> decoded(size);
                if (CryptStringToBinaryA(text, static_cast<DWORD>(content.size()), CRYPT_STRING_BASE64HEADER, decoded.data(), &size, nullptr, nullptr))
                {
                    decoded.resize(size);
                    return thumbprintOf(decoded);
                }
            }

            return thumbprintOf(content);
        }

        bool isTrusted(const Thumbprint& thumbprint)
        {
            const HCERTSTORE store = CertOpenStore(CERT_STORE_PROV_SYSTEM_W, 0, 0,
                CERT_SYSTEM_STORE_LOCAL_MACHINE | CERT_STORE_READONLY_FLAG | CERT_STORE_OPEN_EXISTING_FLAG, L"Root");
            if (store == nullptr)
                return false;

            CRYPT_HASH_BLOB hash{ static_cast<DWORD>(thumbprint.size()), const_cast<BYTE*>(thumbprint.data()) };
            const PCCERT_CONTEXT found = CertFindCertificateInStore(store, X509_ASN_ENCODING, 0, CERT_FIND_SHA1_HASH, &hash, nullptr);
            if (found != nullptr)
                CertFreeCertificateContext(found);

            CertCloseStore(store, 0);
            return found != nullptr;
        }

        // host names go into a script that runs elevated, nothing but name characters may pass
        bool isPlainHostName(const std::string& host)
        {
            return !host.empty() && std::ranges::all_of(host, [](char value)
            {
                return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') || (value >= '0' && value <= '9') || value == '.' || value == '-' || value == '_';
            });
        }

        std::string quoteForScript(const std::filesystem::path& path)
        {
            std::string quoted = "'";
            for (const char value : toUtf8(path.native()))
            {
                quoted.push_back(value);
                if (value == '\'')
                    quoted.push_back('\'');
            }
            quoted.push_back('\'');
            return quoted;
        }

        std::string buildScript(const std::string& host, const std::string& serverAddress, const std::filesystem::path& caFile, bool addHost)
        {
            std::ostringstream script;
            // byte order mark, the path of the certificate may hold characters outside ASCII
            script << "\xEF\xBB\xBF" << "$ErrorActionPreference = 'Stop'\r\n";

            if (addHost)
            {
                script << "$hosts = \"$env:windir\\System32\\drivers\\etc\\hosts\"\r\n";
                script << "$name = '" << host << "'\r\n";
                script << "$kept = @(Get-Content $hosts | Where-Object { $t = ($_ -replace '#.*','').Trim() -split '\\s+'; -not ($t.Count -ge 2 -and ($t[1..($t.Count-1)] -contains $name)) })\r\n";
                script << "Set-Content -Path $hosts -Encoding ascii -Value ($kept + ('" << serverAddress << " ' + $name))\r\n";
                script << "ipconfig /flushdns | Out-Null\r\n";
            }

            if (!caFile.empty())
                script << "certutil -addstore -f Root " << quoteForScript(caFile) << " | Out-Null\r\n";

            return script.str();
        }

        enum class ElevationResult
        {
            Finished,
            Declined,
            Failed
        };

        // runs the script elevated and waits for it, the wait ends early when the launcher closes
        ElevationResult runElevated(const std::filesystem::path& scriptPath, const std::stop_token& stopToken)
        {
            const std::wstring arguments = std::format(L"-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"{}\"", scriptPath.native());

            SHELLEXECUTEINFOW execution{};
            execution.cbSize = sizeof(execution);
            execution.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
            execution.lpVerb = L"runas";
            execution.lpFile = L"powershell.exe";
            execution.lpParameters = arguments.c_str();
            execution.nShow = SW_HIDE;

            if (!ShellExecuteExW(&execution))
                return GetLastError() == ERROR_CANCELLED ? ElevationResult::Declined : ElevationResult::Failed;

            if (execution.hProcess != nullptr)
            {
                for (DWORD waited = 0; waited < ElevationWaitMs && !stopToken.stop_requested(); waited += ElevationPollMs)
                {
                    if (WaitForSingleObject(execution.hProcess, ElevationPollMs) != WAIT_TIMEOUT)
                        break;
                }
                CloseHandle(execution.hProcess);
            }

            return ElevationResult::Finished;
        }
    }

    ResolvedServer resolveServer(const std::string& input)
    {
        ResolvedServer result;

        const PortalAddress portal = parsePortal(input);
        const std::string host{ trim(portal.host) };
        if (host.empty())
        {
            result.error = "no server set";
            return result;
        }
        result.port = portal.port;

        const bool hostIsIp = isIpAddress(host);

        // read the host name from the certificate the server presents
        const TlsProbeResult probe = probeTls(host, portal.port, hostIsIp ? std::string() : host, true);

        std::string portalHost = probe.certHostName;

        // a wildcard or empty certificate name is no portal host
        if (portalHost.find('*') != std::string::npos)
            portalHost.clear();

        if (portalHost.empty())
        {
            if (!hostIsIp)
            {
                portalHost = host;
            }
            else if (!probe.online)
            {
                result.error = std::format("{}:{} not reachable ({})", host, portal.port,
                    probe.timedOut ? "timed out" : (probe.error.empty() ? "no connection" : probe.error));
                writeLog(std::format("resolveServer('{}'): {}", input, result.error));
                return result;
            }
            else
            {
                result.error = probe.certHostName.empty()
                    ? "the server certificate has no host name; reissue it with a DNS name (SAN)"
                    : std::format("the certificate name '{}' is no host name; reissue it with a DNS name (SAN)", probe.certHostName);
                writeLog(std::format("resolveServer('{}'): {}", input, result.error));
                return result;
            }
        }

        // the address the portal host maps to in the hosts file
        std::string serverAddress = hostIsIp ? host : resolveHostAddress(host);
        if (serverAddress.empty())
            serverAddress = host;

        result.ok = true;
        result.portalHost = portalHost;
        result.serverAddress = serverAddress;
        writeLog(std::format("resolveServer('{}'): portal host '{}', address '{}', port {}", input, portalHost, serverAddress, portal.port));
        return result;
    }

    void ensureSystemTrust(const std::string& host, std::string serverAddress, uint16_t port, const std::string& caPath,
        const StatusCallback& status, const std::stop_token& stopToken)
    {
        if (trim(serverAddress).empty())
            serverAddress = "127.0.0.1";

        // a host entry is only written for a name that has no address yet
        const std::string mappedAddress = resolveHostAddress(host);
        bool needHost = !host.empty() && !isIpAddress(host) && mappedAddress != serverAddress;
        if (needHost && (!isPlainHostName(host) || !isIpAddress(serverAddress)))
        {
            writeLog(std::format("No hosts entry for '{}' -> '{}': the host is no plain name or the server address is no IP address", host, serverAddress));
            needHost = false;
        }

        const std::filesystem::path directory = getUserDataDirectory();

        // the certificate to trust: a configured file, otherwise the root the server presents in its TLS handshake
        std::filesystem::path caFile;
        std::error_code error;
        if (const std::filesystem::path configured = toWide(caPath); !caPath.empty() && std::filesystem::is_regular_file(configured, error))
        {
            const std::optional<Thumbprint> thumbprint = thumbprintOfFile(configured);
            if (!thumbprint)
                writeLog(std::format("'{}' holds no certificate", caPath));
            else if (!isTrusted(*thumbprint))
                caFile = configured;
        }
        else
        {
            const TlsProbeResult probe = probeTls(serverAddress, port, isIpAddress(host) ? std::string() : host, true);
            const std::optional<Thumbprint> thumbprint = probe.rootCertificate.empty() ? std::nullopt : thumbprintOf(probe.rootCertificate);
            if (thumbprint && !isTrusted(*thumbprint))
            {
                caFile = directory / L"server-root.cer";
                std::ofstream output(caFile, std::ios::binary | std::ios::trunc);
                output.write(reinterpret_cast<const char*>(probe.rootCertificate.data()), static_cast<std::streamsize>(probe.rootCertificate.size()));
            }
        }

        if (!needHost && caFile.empty())
            return;

        if (stopToken.stop_requested())
            return;

        const std::filesystem::path scriptPath = directory / L"setup-trust.ps1";
        {
            const std::string script = buildScript(host, serverAddress, caFile, needHost);
            std::ofstream output(scriptPath, std::ios::binary | std::ios::trunc);
            output.write(script.data(), static_cast<std::streamsize>(script.size()));
        }

        writeLog(std::format("Asking for elevation: hosts entry {}, certificate {}", needHost ? "yes" : "no", caFile.empty() ? "no" : "yes"));

        switch (runElevated(scriptPath, stopToken))
        {
            case ElevationResult::Declined:
                status("Host/certificate setup skipped (elevation declined)");
                return;
            case ElevationResult::Failed:
                status("Host/certificate setup incomplete");
                return;
            case ElevationResult::Finished:
                break;
        }

        const bool hostDone = !needHost || resolveHostAddress(host) == serverAddress;
        const std::optional<Thumbprint> added = caFile.empty() ? std::nullopt : thumbprintOfFile(caFile);
        const bool certificateDone = caFile.empty() || (added && isTrusted(*added));
        status(hostDone && certificateDone ? "Host and certificate prepared" : "Host/certificate setup incomplete");
    }
}
