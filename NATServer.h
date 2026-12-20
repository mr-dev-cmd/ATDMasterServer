#pragma once


namespace RakNet {
    class RakPeerInterface;
    class NatPunchthroughServer;
    class UDPProxyCoordinator;
    class UDPProxyServer;
}

class ExNatPunchthroughServer;


class NATServer {
private:
    // Borrowed from the application; NATServer only attaches plugins to it.
    RakNet::RakPeerInterface* rakPeer = nullptr;
    
    ExNatPunchthroughServer* nat = nullptr;

    RakNet::UDPProxyCoordinator *udpCoordinator = nullptr;

    RakNet::UDPProxyServer *udpServer = nullptr;
    // Owned by NATServer and used only for the UDP proxy service.
    RakNet::RakPeerInterface* rakPeerUDP = nullptr;

    bool hasUDPLoggedIn = false;
    bool udpConnectStarted = false;
    RakNet::TimeMS nextUDPConnectAttempt = 0;
public:
    NATServer(RakNet::RakPeerInterface* rakPeer);
    ~NATServer();
    bool StartServer();
    
    [[nodiscard]] unsigned int GetConnectedUser() const;
    void                       ProcessMessages();
};
