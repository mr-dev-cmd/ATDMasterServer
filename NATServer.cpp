#include "NatPunchthroughClient.h"
#include "stdafx.h"
#include "NATServer.h"

#include <thread>
#include <cstdlib>

#include "RakPeerInterface.h"
#include "GetTime.h"
#include "NatPunchthroughServer.h"
#include "UDPProxyCoordinator.h"
#include "UDPProxyServer.h"

using namespace RakNet;


class UDPProxyHandler : public RakNet::UDPProxyServerResultHandler {
public:
	void OnLoginSuccess(RakNet::RakString usedPassword, RakNet::UDPProxyServer* proxyServerPlugin) override {
		V_LOG("OnLoginSuccess");
	}

	void OnAlreadyLoggedIn(RakNet::RakString usedPassword, RakNet::UDPProxyServer* proxyServerPlugin) override {
		V_LOG("OnAlreadyLoggedIn");
	}

	void OnNoPasswordSet(RakNet::RakString usedPassword, RakNet::UDPProxyServer* proxyServerPlugin) override {
		V_LOG("OnNoPasswordSet");
	}

	void OnWrongPassword(RakNet::RakString usedPassword, RakNet::UDPProxyServer* proxyServerPlugin) override {
		V_LOG("OnWrongPassword");
	}
};

class ExNatPunchthroughServer : public NatPunchthroughServer {
public:
	[[nodiscard]] unsigned int GetConnectedUserCount() const {
		return this->users.Size();
	}
};

NATServer::NATServer(RakNet::RakPeerInterface* rakPeer) : rakPeer(rakPeer), nat(new ExNatPunchthroughServer()), udpCoordinator(new UDPProxyCoordinator()), udpServer(new UDPProxyServer) {}

NATServer::~NATServer() {
	rakPeer->DetachPlugin(udpCoordinator);
	rakPeer->DetachPlugin(nat);
	NatPunchthroughServer::DestroyInstance(nat);
	UDPProxyCoordinator::DestroyInstance(udpCoordinator);

	if (rakPeerUDP != nullptr) {
		rakPeerUDP->DetachPlugin(udpServer);
		if (rakPeerUDP->IsActive()) {
			rakPeerUDP->Shutdown(100);
		}
		RakPeerInterface::DestroyInstance(rakPeerUDP);
	}
	UDPProxyServer::DestroyInstance(udpServer);
}

bool NATServer::StartServer() {

	V_LOG("- Starting NAT & UDP Server...\n");
	
	rakPeer->AttachPlugin(nat);
	NatPunchthroughServerDebugInterface_Printf* debug = new NatPunchthroughServerDebugInterface_Printf();
	nat->SetDebugInterface(debug);
	
	udpCoordinator->SetRemoteLoginPassword(COORDINATOR_PASSWORD);
	rakPeer->AttachPlugin(udpCoordinator);

	SocketDescriptor sd(SocketDescriptor(UDP_SERVER_PORT, nullptr));
	rakPeerUDP = RakPeerInterface::GetInstance();

	udpServer->udpForwarder.SetPortRange(UDP_FORWARDING_PORT_FIRST, UDP_FORWARDING_PORT_LAST);
	const char* publicIP = std::getenv("ATD_UDP_PROXY_PUBLIC_IP");
	if (publicIP != nullptr && publicIP[0] != '\0') {
		udpServer->SetServerPublicIP(publicIP);
		E_LOG("[NAT] UDP proxy will advertise %s with ports %u-%u.\n", publicIP,
			UDP_FORWARDING_PORT_FIRST, UDP_FORWARDING_PORT_LAST);
	} else {
		E_LOG("[NAT] ATD_UDP_PROXY_PUBLIC_IP is unset; proxy may advertise an unreachable address.\n");
	}
	udpServer->SetResultHandler(new UDPProxyHandler());
	rakPeerUDP->AttachPlugin(udpServer);
	const StartupResult hres = rakPeerUDP->Startup(8096, &sd, 1);
	if (hres != RAKNET_STARTED) {
		E_LOG("[NAT] Failed to start UDP proxy peer on port %d. RakNet error: %d\n", UDP_SERVER_PORT, hres);
		return false;
	}
	return true;
}

unsigned int NATServer::GetConnectedUser() const {
	return this->nat->GetConnectedUserCount();
}

void NATServer::ProcessMessages() {
	if (!hasUDPLoggedIn && !udpConnectStarted && RakNet::GetTimeMS() >= nextUDPConnectAttempt) {
		const unsigned short coordinatorPort = rakPeer->GetInternalID(UNASSIGNED_SYSTEM_ADDRESS).GetPort();
		const SystemAddress coordinatorAddress("127.0.0.1", coordinatorPort);
		const ConnectionAttemptResult result = rakPeerUDP->Connect(
			coordinatorAddress.ToString(false), coordinatorAddress.GetPort(), nullptr, 0);
		if (result == CONNECTION_ATTEMPT_STARTED) {
			udpConnectStarted = true;
		} else {
			E_LOG("[NAT] Could not start connection to UDP coordinator. RakNet result: %d\n", result);
			nextUDPConnectAttempt = RakNet::GetTimeMS() + 5000;
		}
	}

	Packet* packet = nullptr;
	while ((packet = rakPeerUDP->Receive()) != nullptr) {
		if (!hasUDPLoggedIn && packet->data[0] == ID_CONNECTION_REQUEST_ACCEPTED) {
			const unsigned short coordinatorPort = rakPeer->GetInternalID(UNASSIGNED_SYSTEM_ADDRESS).GetPort();
			const SystemAddress coordinatorAddress("127.0.0.1", coordinatorPort);
			if (udpServer->LoginToCoordinator(COORDINATOR_PASSWORD, coordinatorAddress)) {
				hasUDPLoggedIn = true;
			}
		} else if (packet->data[0] == ID_CONNECTION_ATTEMPT_FAILED) {
			E_LOG("[NAT] Connection to UDP coordinator failed; retrying in 5 seconds.\n");
			udpConnectStarted = false;
			nextUDPConnectAttempt = RakNet::GetTimeMS() + 5000;
		}
		rakPeerUDP->DeallocatePacket(packet);
	}
}
