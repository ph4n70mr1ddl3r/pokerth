/*****************************************************************************
 * PokerTH - The open source texas holdem engine                             *
 * Copyright (C) 2006-2012 Felix Hammer, Florian Thauer, Lothar May          *
 *                                                                           *
 * This program is free software: you can redistribute it and/or modify      *
 * it under the terms of the GNU Affero General Public License as            *
 * published by the Free Software Foundation, either version 3 of the        *
 * License, or (at your option) any later version.                           *
 *                                                                           *
 * This program is distributed in the hope that it will be useful,           *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the             *
 * GNU Affero General Public License for more details.                       *
 *                                                                           *
 * You should have received a copy of the GNU Affero General Public License  *
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.     *
 *                                                                           *
 *                                                                           *
 * Additional permission under GNU AGPL version 3 section 7                  *
 *                                                                           *
 * If you modify this program, or any covered work, by linking or            *
 * combining it with the OpenSSL project's OpenSSL library (or a             *
 * modified version of that library), containing parts covered by the        *
 * terms of the OpenSSL or SSLeay licenses, the authors of PokerTH           *
 * (Felix Hammer, Florian Thauer, Lothar May) grant you additional           *
 * permission to convey the resulting work.                                  *
 * Corresponding Source for a non-source form of such a combination          *
 * shall include the source code for the parts of OpenSSL used as well       *
 * as that of the covered work.                                              *
 *****************************************************************************/
/* Network server helper to accept connections. */

#ifndef _SERVERACCEPTHELPER_H_
#define _SERVERACCEPTHELPER_H_

#include <net/serveracceptinterface.h>
#include <net/serverlobbythread.h>
#include <net/serverexception.h>
#include <net/socket_msg.h>
#include <core/loghelper.h>
#include <game_defs.h>
#include <gui/guiinterface.h>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <string>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <sstream>

template <typename P>
class ServerAcceptHelper : public ServerAcceptInterface
{
public:
    using P_acceptor = typename P::acceptor;
    using P_endpoint = typename P::endpoint;
    using P_socket = typename P::socket;

    ServerAcceptHelper(ServerCallback &serverCallback, boost::shared_ptr<boost::asio::io_context> ioService, bool tls)
        : m_ioService(ioService), m_serverCallback(serverCallback)
    {
        m_tls = tls;
        m_acceptor = boost::make_shared<P_acceptor>(*m_ioService);
        if (m_tls) {
            try{
                m_sslContext = boost::make_shared<boost::asio::ssl::context>(boost::asio::ssl::context::sslv23);
                m_sslContext->set_options(
                    boost::asio::ssl::context::default_workarounds
                    | boost::asio::ssl::context::no_sslv2
                    | boost::asio::ssl::context::no_sslv3
                );

                // TLS certificate and key paths can be configured via environment variables
                // POKERTH_TLS_CERT and POKERTH_TLS_KEY, otherwise defaults to tls/server.crt and tls/server.key
                const char* certPath = std::getenv("POKERTH_TLS_CERT");
                const char* keyPath = std::getenv("POKERTH_TLS_KEY");
                std::string certFile = certPath ? certPath : "tls/server.crt";
                std::string keyFile = keyPath ? keyPath : "tls/server.key";
                m_sslContext->use_certificate_chain_file(certFile);
                m_sslContext->use_private_key_file(keyFile, boost::asio::ssl::context::pem);

                std::string ciphers = "ECDHE-RSA-AES128-GCM-SHA256:ECDHE-ECDSA-AES128-GCM-SHA256:ECDHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-AES256-GCM-SHA384:DHE-RSA-AES128-GCM-SHA256:DHE-DSS-AES128-GCM-SHA256:kEDH+AESGCM:ECDHE-RSA-AES128-SHA256:ECDHE-ECDSA-AES128-SHA256:ECDHE-RSA-AES128-SHA:ECDHE-ECDSA-AES128-SHA:ECDHE-RSA-AES256-SHA384:ECDHE-ECDSA-AES256-SHA384:ECDHE-RSA-AES256-SHA:ECDHE-ECDSA-AES256-SHA:DHE-RSA-AES128-SHA256:DHE-RSA-AES128-SHA:DHE-DSS-AES128-SHA256:DHE-RSA-AES256-SHA256:DHE-DSS-AES256-SHA:DHE-RSA-AES256-SHA:AES128-GCM-SHA256:AES256-GCM-SHA384:AES128-SHA256:AES256-SHA256:AES128-SHA:AES256-SHA:AES:CAMELLIA:DES-CBC3-SHA:!aNULL:!eNULL:!EXPORT:!DES:!RC4:!MD5:!PSK:!aECDH:!EDH-DSS-DES-CBC3-SHA:!EDH-RSA-DES-CBC3-SHA:!KRB5-DES-CBC3-SHA";
                if (SSL_CTX_set_cipher_list(m_sslContext->native_handle(), ciphers.c_str()) != 1) {
                    LOG_ERROR("Error setting cipher list: " << ERR_error_string(ERR_get_error(), nullptr));
                }
                const char *c13 = "TLS_AES_128_GCM_SHA256:TLS_AES_256_GCM_SHA384:TLS_CHACHA20_POLY1305_SHA256";
                if (SSL_CTX_set_ciphersuites(m_sslContext->native_handle(), c13) != 1) {
                    LOG_MSG("Could not set TLS1.3 ciphersuites (maybe older OpenSSL).");
                }
                // SSL_CTX_set_info_callback(m_sslContext->native_handle(), &SslServerInfoCallback);
                LOG_MSG("TLS context configured.");
             } catch (std::exception& e) {
                 LOG_ERROR(e.what());
             }
         }
     }

    virtual ~ServerAcceptHelper() noexcept override
    {
    }

    // Set the parameters.
    bool Listen(unsigned serverPort, bool ipv6, const std::string &/*logDir*/,
                        boost::shared_ptr<ServerLobbyThread> lobbyThread) override
    {
        m_lobbyThread = lobbyThread;

        try {
            InternalListen(serverPort, ipv6);
        } catch (const PokerTHException &e) {
            LOG_ERROR(e.what());
            GetCallback().SignalNetServerError(e.GetErrorId(), e.GetOsErrorCode());
            return false;
        } catch (const std::exception &e) {
            LOG_ERROR("Cannot bind/listen on port: " << e.what());
            GetCallback().SignalNetServerError(ERR_SOCK_BIND_FAILED, 0);
            return false;
        }
        return true;
    }

    void Close() noexcept override
    {
        boost::system::error_code ec;
        m_acceptor->close(ec);
        // Ignore any error, because we are terminating.
    }
protected:

    void InternalListen(unsigned serverPort, bool ipv6)
    {
        if (serverPort < 1024 || serverPort > 65535)
            throw ServerException(__FILE__, __LINE__, ERR_SOCK_INVALID_PORT, 0);

        /// Prepare Listen.
        // Note: SCTP (Stream Control Transmission Protocol) could be considered
        // for future improvements for multi-homing and failover support,
        // but the current TCP implementation is functional.
        if (ipv6) {
            m_endpoint = boost::make_shared<P_endpoint>(P::v6(), serverPort);
        } else {
            m_endpoint = boost::make_shared<P_endpoint>(P::v4(), serverPort);
        }

        m_acceptor->open(m_endpoint->protocol());
        m_acceptor->set_option(typename P::acceptor::reuse_address(true));
        if (ipv6) { // In IPv6 mode: Be compatible with IPv4.
            m_acceptor->set_option(boost::asio::ip::v6_only(false));
        }
        m_acceptor->bind(*m_endpoint);
        m_acceptor->listen();

        // Start first asynchronous Accept.
        auto newSocket = boost::make_shared<P_socket>(*m_ioService);
        m_acceptor->async_accept(
            *newSocket,
            [this, newSocket](const boost::system::error_code& error) {
                HandleAccept(newSocket, error);
            }
        );
    }

    void HandleAccept(boost::shared_ptr<P_socket> acceptedSocket,
                      const boost::system::error_code &error)
    {
        if (!error) {
            acceptedSocket->non_blocking(true);
            acceptedSocket->set_option(typename P::no_delay(true));
            acceptedSocket->set_option(boost::asio::socket_base::keep_alive(true));

            if (m_tls) {
                using ssl_stream_t = boost::asio::ssl::stream<P_socket>;
                auto sslStream = boost::make_shared<ssl_stream_t>(*m_ioService, *m_sslContext);
                sslStream->next_layer() = std::move(*acceptedSocket);

                sslStream->async_handshake(
                    boost::asio::ssl::stream_base::server,
                    [this, sslStream](const boost::system::error_code& error) {
                        HandleHandshake(sslStream, error);
                    }
                );
            } else {
                auto sessionData = boost::make_shared<SessionData>(acceptedSocket, m_lobbyThread->GetNextSessionId(), m_lobbyThread->GetSessionDataCallback(), *m_ioService);
                GetLobbyThread().AddConnection(sessionData);

                auto newSocket = boost::make_shared<P_socket>(*m_ioService);
                m_acceptor->async_accept(
                    *newSocket,
                    [this, newSocket](const boost::system::error_code& error) {
                        HandleAccept(newSocket, error);
                    }
                );
            }
        } else {
            if (error == boost::asio::error::operation_aborted) {
                // Acceptor was closed during shutdown - do not restart.
                return;
            }
            LOG_ERROR("In boost::asio handler: Accept failed: " << error.message());
            GetCallback().SignalNetServerError(ERR_SOCK_ACCEPT_FAILED, 0);
            // Restart accept on transient errors so server continues accepting connections.
            auto newSocket = boost::make_shared<P_socket>(*m_ioService);
            m_acceptor->async_accept(
                *newSocket,
                [this, newSocket](const boost::system::error_code& error) {
                    HandleAccept(newSocket, error);
                });
        }
    }

    void HandleHandshake(boost::shared_ptr<boost::asio::ssl::stream<P_socket>> sslStream,
                         const boost::system::error_code &error)
    {
        if (!error) {
            LOG_MSG("TLS handshake succeeded.");
            auto sessionData = boost::make_shared<SessionData>(sslStream, m_lobbyThread->GetNextSessionId(), m_lobbyThread->GetSessionDataCallback(), *m_ioService, 0);
            GetLobbyThread().AddConnection(sessionData);
        } else {
            LOG_ERROR("TLS handshake failed: " << error.message());
        }

        auto newSocket = boost::make_shared<P_socket>(*m_ioService);
        m_acceptor->async_accept(
            *newSocket,
            [this, newSocket](const boost::system::error_code& error) {
                HandleAccept(newSocket, error);
            }
        );
    }

    static inline void SslServerInfoCallback(const SSL *ssl, int where, int ret)
    {
        const char *state = SSL_state_string_long(const_cast<SSL*>(ssl));
        std::ostringstream ss;
        ss << "SSL handshake info: state=" << (state ? state : "unknown")
           << " where=" << where << " ret=" << ret;
#if defined(SSL_ST_INIT)
        if (where & SSL_ST_INIT) ss << " [ST_INIT]";
#endif
#if defined(SSL_ST_BEFORE)
        if (where & SSL_ST_BEFORE) ss << " [ST_BEFORE]";
#elif defined(TLS_ST_BEFORE)
        if (where & TLS_ST_BEFORE) ss << " [TLS_ST_BEFORE]";
#endif
#if defined(SSL_CB_LOOP)
        if (where & SSL_CB_LOOP) ss << " [LOOP]";
#endif
#if defined(SSL_CB_EXIT)
        if (where & SSL_CB_EXIT) ss << " [EXIT]";
#endif
#if defined(SSL_CB_READ)
        if (where & SSL_CB_READ) ss << " [READ]";
#endif
#if defined(SSL_CB_WRITE)
        if (where & SSL_CB_WRITE) ss << " [WRITE]";
#endif
#if defined(SSL_CB_ALERT)
        if (where & SSL_CB_ALERT) {
            ss << " [ALERT]";
            ss << " type=" << (ret >> 8) << " desc=" << (ret & 0xff);
#   ifdef SSL_alert_type_string_long
            ss << " (" << SSL_alert_type_string_long(ret) << ":" << SSL_alert_desc_string_long(ret) << ")";
#   endif
        }
#endif
        if (ssl) {
            const char *ver = SSL_get_version(const_cast<SSL*>(ssl));
            const char *cipher = SSL_get_cipher(const_cast<SSL*>(ssl));
            ss << " ver=" << (ver ? ver : "n/a") << " cipher=" << (cipher ? cipher : "n/a");
            if (const SSL_CIPHER *c = SSL_get_current_cipher(const_cast<SSL*>(ssl))) {
                ss << " cipher_name=" << SSL_CIPHER_get_name(c);
            }
        }
        LOG_MSG(ss.str());
    }

    ServerCallback &GetCallback()
    {
        return m_serverCallback;
    }

    ServerLobbyThread &GetLobbyThread()
    {
        return *m_lobbyThread;
    }

private:
    boost::shared_ptr<boost::asio::io_context> m_ioService;
    boost::shared_ptr<P_acceptor> m_acceptor;
    boost::shared_ptr<P_endpoint> m_endpoint;
    boost::shared_ptr<boost::asio::ssl::context> m_sslContext;
    ServerCallback &m_serverCallback;
    bool m_tls;

    boost::shared_ptr<ServerLobbyThread> m_lobbyThread;
};

#endif
