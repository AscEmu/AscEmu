/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "TlsProbe.hpp"

#include "Text.hpp"

#include <format>
#include <mutex>

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winternl.h>
#include <wincrypt.h>

#define SECURITY_WIN32
#define SCHANNEL_USE_BLACKLISTS
#include <schannel.h>
#include <security.h>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr DWORD TimeoutMs = 2500;
        // time the server gets to close its side after the goodbye
        constexpr DWORD CloseWaitMs = 300;
        constexpr size_t ReceiveChunk = 16 * 1024;
        constexpr size_t MaxHandshakeBytes = 256 * 1024;

        void startSockets()
        {
            static std::once_flag started;
            std::call_once(started, []
            {
                WSADATA data{};
                WSAStartup(MAKEWORD(2, 2), &data);
            });
        }

        class Socket
        {
        public:
            Socket() = default;
            ~Socket() { close(); }

            Socket(const Socket&) = delete;
            Socket& operator=(const Socket&) = delete;

            void close()
            {
                if (m_socket != INVALID_SOCKET)
                    closesocket(m_socket);
                m_socket = INVALID_SOCKET;
            }

            // connects within the time limit, a Winsock error code otherwise
            int connectTo(const addrinfo& target)
            {
                close();
                m_socket = socket(target.ai_family, target.ai_socktype, target.ai_protocol);
                if (m_socket == INVALID_SOCKET)
                    return WSAGetLastError();

                u_long nonBlocking = 1;
                ioctlsocket(m_socket, FIONBIO, &nonBlocking);

                if (connect(m_socket, target.ai_addr, static_cast<int>(target.ai_addrlen)) == SOCKET_ERROR)
                {
                    if (WSAGetLastError() != WSAEWOULDBLOCK)
                        return WSAGetLastError();

                    fd_set writable;
                    FD_ZERO(&writable);
                    FD_SET(m_socket, &writable);
                    fd_set failed = writable;

                    const timeval timeout{ static_cast<long>(TimeoutMs / 1000), static_cast<long>((TimeoutMs % 1000) * 1000) };
                    if (select(0, nullptr, &writable, &failed, &timeout) <= 0)
                        return WSAETIMEDOUT;

                    int error = 0;
                    int errorSize = sizeof(error);
                    getsockopt(m_socket, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &errorSize);
                    if (error != 0)
                        return error;
                }

                nonBlocking = 0;
                ioctlsocket(m_socket, FIONBIO, &nonBlocking);

                const DWORD timeout = TimeoutMs;
                setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
                setsockopt(m_socket, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
                return 0;
            }

            bool sendAll(const void* data, size_t size) const
            {
                const char* bytes = static_cast<const char*>(data);
                while (size > 0)
                {
                    const int sent = send(m_socket, bytes, static_cast<int>(size), 0);
                    if (sent <= 0)
                        return false;

                    bytes += sent;
                    size -= static_cast<size_t>(sent);
                }
                return true;
            }

            // appends what arrives, false when the server closed or the time ran out
            bool receiveMore(std::vector<uint8_t>& buffer) const
            {
                const size_t used = buffer.size();
                buffer.resize(used + ReceiveChunk);

                const int received = recv(m_socket, reinterpret_cast<char*>(buffer.data() + used), static_cast<int>(ReceiveChunk), 0);
                buffer.resize(used + (received > 0 ? static_cast<size_t>(received) : 0));
                return received > 0;
            }

            // ends the sending side and reads what the server still sends, so the connection closes without a reset
            void finish() const
            {
                shutdown(m_socket, SD_SEND);

                const DWORD timeout = CloseWaitMs;
                setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));

                char ignored[4096];
                for (int round = 0; round < 16; ++round)
                {
                    if (recv(m_socket, ignored, sizeof(ignored), 0) <= 0)
                        break;
                }
            }

        private:
            SOCKET m_socket = INVALID_SOCKET;
        };

        std::string describeSocketError(int code)
        {
            switch (code)
            {
                case WSAECONNREFUSED:
                    return "connection refused";
                case WSAENETUNREACH:
                case WSAEHOSTUNREACH:
                    return "server unreachable";
                default:
                    return describeSystemError(static_cast<uint32_t>(code));
            }
        }

        // credentials for a client that checks the server certificate itself
        bool acquireCredentials(CredHandle& credentials)
        {
            SCH_CREDENTIALS current{};
            current.dwVersion = SCH_CREDENTIALS_VERSION;
            current.dwFlags = SCH_CRED_MANUAL_CRED_VALIDATION | SCH_CRED_NO_DEFAULT_CREDS | SCH_USE_STRONG_CRYPTO;

            wchar_t package[] = UNISP_NAME_W;
            if (AcquireCredentialsHandleW(nullptr, package, SECPKG_CRED_OUTBOUND, nullptr, &current, nullptr, nullptr, &credentials, nullptr) == SEC_E_OK)
                return true;

            // systems without the current structure
            SCHANNEL_CRED legacy{};
            legacy.dwVersion = SCHANNEL_CRED_VERSION;
            legacy.dwFlags = SCH_CRED_MANUAL_CRED_VALIDATION | SCH_CRED_NO_DEFAULT_CREDS | SCH_USE_STRONG_CRYPTO;
            return AcquireCredentialsHandleW(nullptr, package, SECPKG_CRED_OUTBOUND, nullptr, &legacy, nullptr, nullptr, &credentials, nullptr) == SEC_E_OK;
        }

        constexpr DWORD ContextRequest = ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT | ISC_REQ_CONFIDENTIALITY | ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM;

        // runs the handshake, the status of the security package when it fails
        SECURITY_STATUS runHandshake(const Socket& connection, CredHandle& credentials, CtxtHandle& context, bool& hasContext, const std::wstring& serverName)
        {
            std::wstring target = serverName;
            std::vector<uint8_t> received;

            for (;;)
            {
                SecBuffer input[2] = {};
                input[0].BufferType = SECBUFFER_TOKEN;
                input[0].pvBuffer = received.data();
                input[0].cbBuffer = static_cast<unsigned long>(received.size());
                input[1].BufferType = SECBUFFER_EMPTY;
                SecBufferDesc inputDescription{ SECBUFFER_VERSION, 2, input };

                SecBuffer output{};
                output.BufferType = SECBUFFER_TOKEN;
                SecBufferDesc outputDescription{ SECBUFFER_VERSION, 1, &output };

                DWORD attributes = 0;
                const SECURITY_STATUS status = InitializeSecurityContextW(&credentials, hasContext ? &context : nullptr, target.empty() ? nullptr : target.data(),
                    ContextRequest, 0, 0, hasContext ? &inputDescription : nullptr, 0, &context, &outputDescription, &attributes, nullptr);

                if (status == SEC_E_OK || status == SEC_I_CONTINUE_NEEDED)
                    hasContext = true;

                if (output.pvBuffer != nullptr)
                {
                    const bool sent = output.cbBuffer == 0 || connection.sendAll(output.pvBuffer, output.cbBuffer);
                    FreeContextBuffer(output.pvBuffer);
                    if (!sent)
                        return SEC_E_INTERNAL_ERROR;
                }

                if (status == SEC_E_INCOMPLETE_MESSAGE)
                {
                    if (received.size() > MaxHandshakeBytes || !connection.receiveMore(received))
                        return SEC_E_INCOMPLETE_MESSAGE;
                    continue;
                }

                if (status != SEC_E_OK && status != SEC_I_CONTINUE_NEEDED)
                    return status;

                // bytes of the next message stay for the next round
                if (input[1].BufferType == SECBUFFER_EXTRA && input[1].cbBuffer > 0 && input[1].cbBuffer <= received.size())
                    received.erase(received.begin(), received.end() - input[1].cbBuffer);
                else
                    received.clear();

                if (status == SEC_E_OK)
                    return SEC_E_OK;

                if (received.empty() && !connection.receiveMore(received))
                    return SEC_E_INCOMPLETE_MESSAGE;
            }
        }

        // tells the server that the client is done
        void sendGoodbye(const Socket& connection, CredHandle& credentials, CtxtHandle& context)
        {
            DWORD shutdownToken = SCHANNEL_SHUTDOWN;
            SecBuffer control{ sizeof(shutdownToken), SECBUFFER_TOKEN, &shutdownToken };
            SecBufferDesc controlDescription{ SECBUFFER_VERSION, 1, &control };
            if (ApplyControlToken(&context, &controlDescription) != SEC_E_OK)
                return;

            SecBuffer output{};
            output.BufferType = SECBUFFER_TOKEN;
            SecBufferDesc outputDescription{ SECBUFFER_VERSION, 1, &output };

            DWORD attributes = 0;
            InitializeSecurityContextW(&credentials, &context, nullptr, ContextRequest, 0, 0, nullptr, 0, &context, &outputDescription, &attributes, nullptr);
            if (output.pvBuffer != nullptr)
            {
                connection.sendAll(output.pvBuffer, output.cbBuffer);
                FreeContextBuffer(output.pvBuffer);
            }
        }

        // last certificate of the chain built from what the server sent
        std::vector<uint8_t> readRootCertificate(CtxtHandle& context)
        {
            std::vector<uint8_t> root;

            PCCERT_CONTEXT serverCertificate = nullptr;
            if (QueryContextAttributesW(&context, SECPKG_ATTR_REMOTE_CERT_CONTEXT, &serverCertificate) != SEC_E_OK || serverCertificate == nullptr)
                return root;

            CERT_CHAIN_PARA parameters{};
            parameters.cbSize = sizeof(parameters);

            // issuers come from what the server sent and the local stores, nothing is downloaded
            PCCERT_CHAIN_CONTEXT chain = nullptr;
            if (CertGetCertificateChain(nullptr, serverCertificate, nullptr, serverCertificate->hCertStore, &parameters, CERT_CHAIN_CACHE_ONLY_URL_RETRIEVAL,
                nullptr, &chain) && chain != nullptr)
            {
                if (chain->cChain > 0 && chain->rgpChain[0]->cElement > 0)
                {
                    const CERT_SIMPLE_CHAIN* simpleChain = chain->rgpChain[0];
                    const PCCERT_CONTEXT last = simpleChain->rgpElement[simpleChain->cElement - 1]->pCertContext;
                    root.assign(last->pbCertEncoded, last->pbCertEncoded + last->cbCertEncoded);
                }
                CertFreeCertificateChain(chain);
            }

            CertFreeCertificateContext(serverCertificate);
            return root;
        }

        // the DNS name the server certificate is issued for, empty when it has none
        std::string readCertHostName(CtxtHandle& context)
        {
            std::string name;

            PCCERT_CONTEXT serverCertificate = nullptr;
            if (QueryContextAttributesW(&context, SECPKG_ATTR_REMOTE_CERT_CONTEXT, &serverCertificate) != SEC_E_OK || serverCertificate == nullptr)
                return name;

            wchar_t buffer[256] = {};
            const DWORD length = CertGetNameStringW(serverCertificate, CERT_NAME_DNS_TYPE, 0, nullptr, buffer, 256);
            if (length > 1)
                name = toUtf8(std::wstring(buffer, length - 1));

            CertFreeCertificateContext(serverCertificate);
            return name;
        }

        addrinfo* resolve(const std::string& host, uint16_t port)
        {
            startSockets();

            addrinfo hints{};
            hints.ai_family = AF_UNSPEC;
            hints.ai_socktype = SOCK_STREAM;
            hints.ai_protocol = IPPROTO_TCP;

            addrinfo* result = nullptr;
            if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &result) != 0)
                return nullptr;
            return result;
        }
    }

    bool resolvesHost(const std::string& host)
    {
        addrinfo* addresses = resolve(host, 0);
        if (addresses == nullptr)
            return false;

        freeaddrinfo(addresses);
        return true;
    }

    std::string resolveHostAddress(const std::string& host)
    {
        addrinfo* addresses = resolve(host, 0);
        if (addresses == nullptr)
            return {};

        char text[NI_MAXHOST] = {};
        const bool ok = getnameinfo(addresses->ai_addr, static_cast<socklen_t>(addresses->ai_addrlen), text, sizeof(text), nullptr, 0, NI_NUMERICHOST) == 0;
        freeaddrinfo(addresses);
        return ok ? std::string(text) : std::string();
    }

    bool isIpAddress(const std::string& text)
    {
        startSockets();

        in_addr address4{};
        in6_addr address6{};
        return inet_pton(AF_INET, text.c_str(), &address4) == 1 || inet_pton(AF_INET6, text.c_str(), &address6) == 1;
    }

    TlsProbeResult probeTls(const std::string& address, uint16_t port, const std::string& serverName, bool captureRoot)
    {
        TlsProbeResult result;

        addrinfo* addresses = resolve(address, port);
        if (addresses == nullptr)
        {
            result.error = "host not found";
            return result;
        }

        Socket connection;
        int connectError = WSAEHOSTUNREACH;
        for (const addrinfo* candidate = addresses; candidate != nullptr; candidate = candidate->ai_next)
        {
            connectError = connection.connectTo(*candidate);
            if (connectError == 0)
                break;
        }
        freeaddrinfo(addresses);

        if (connectError != 0)
        {
            result.timedOut = connectError == WSAETIMEDOUT;
            result.error = describeSocketError(connectError);
            return result;
        }

        CredHandle credentials{};
        if (!acquireCredentials(credentials))
        {
            result.error = "TLS is not available";
            return result;
        }

        CtxtHandle context{};
        bool hasContext = false;
        const SECURITY_STATUS status = runHandshake(connection, credentials, context, hasContext, toWide(serverName));
        if (status == SEC_E_OK)
        {
            result.online = true;
            if (captureRoot)
            {
                result.rootCertificate = readRootCertificate(context);
                result.certHostName = readCertHostName(context);
            }

            sendGoodbye(connection, credentials, context);
            connection.finish();
        }
        else
        {
            result.error = std::format("TLS handshake failed, 0x{:08X}", static_cast<uint32_t>(status));
        }

        if (hasContext)
            DeleteSecurityContext(&context);
        FreeCredentialsHandle(&credentials);
        return result;
    }
}
