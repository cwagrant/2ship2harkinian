#include "Network.h"
#include <chrono>
#include <thread>
#include <spdlog/spdlog.h>
#include <libultraship/libultraship.h>

// MARK: - Public

void Network::Enable(const char* host, uint16_t port) {
#ifdef ENABLE_NETWORKING
    if (isEnabled) {
        return;
    }

    if (SDLNet_ResolveHost(&networkAddress, host, port) == -1) {
        SPDLOG_ERROR("[Network] SDLNet_ResolveHost: {}", SDLNet_GetError());
    }

    isEnabled = true;

    // First check if there is a thread running, if so, join it
    if (receiveThread.joinable()) {
        receiveThread.join();
    }

    receiveThread = std::thread(&Network::ReceiveFromServer, this);
#endif
}

void Network::Disable() {
    if (!isEnabled) {
        return;
    }

    isEnabled = false;

    receiveThread.join();

    isConnected = false;
}

void Network::OnIncomingJson(nlohmann::json payload) {
}

void Network::OnConnected() {
}

void Network::OnDisconnected() {
}

void Network::ProcessIncomingPackets() {
    std::queue<nlohmann::json> packetsToProcess;
    {
        std::lock_guard<std::mutex> lock(incomingPacketQueueMutex);
        packetsToProcess.swap(incomingPacketQueue);
    }

    while (!packetsToProcess.empty()) {
        OnIncomingJson(packetsToProcess.front());
        packetsToProcess.pop();
    }
}

void Network::SendJsonToRemote(nlohmann::json packet) {
    std::lock_guard<std::mutex> lock(outgoingPacketQueueMutex);
    outgoingPacketQueue.push(packet);
}

// MARK: - Private

void Network::ReceiveFromServer() {
#ifdef ENABLE_NETWORKING
    while (isEnabled) {
        while (!isConnected && isEnabled) {
            SPDLOG_TRACE("[Network] Attempting to make connection to server...");
            networkSocket = SDLNet_TCP_Open(&networkAddress);

            if (networkSocket) {
                isConnected = true;
                receivedData.clear();
                SPDLOG_INFO("[Network] Connection to server established!");

                OnConnected();
                break;
            }

            // Avoid hammering the port with connection attempts in a tight loop while the
            // server is unreachable (e.g. mid-restart).
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }

        SDLNet_SocketSet socketSet = SDLNet_AllocSocketSet(1);
        if (networkSocket) {
            SDLNet_TCP_AddSocket(socketSet, networkSocket);
        }

        // Listen to socket messages
        while (isConnected && networkSocket && isEnabled) {
            // we check first if socket has data, to not block in the TCP_Recv
            int socketsReady = SDLNet_CheckSockets(socketSet, 10); // 10ms timeout

            if (socketsReady == -1) {
                SPDLOG_ERROR("[Network] SDLNet_CheckSockets: {}", SDLNet_GetError());
                break;
            }

            if (socketsReady > 0) {
                char remoteDataReceived[512];
                memset(remoteDataReceived, 0, sizeof(remoteDataReceived));
                int len = SDLNet_TCP_Recv(networkSocket, &remoteDataReceived, sizeof(remoteDataReceived));
                if (!len || !networkSocket || len == -1) {
                    SPDLOG_ERROR("[Network] SDLNet_TCP_Recv: {}", SDLNet_GetError());
                    break;
                }

                receivedData.append(remoteDataReceived, len);

                // Process all complete packets
                size_t delimiterPos = receivedData.find('\0');
                while (delimiterPos != std::string::npos) {
                    // Extract the complete packet until the delimiter
                    std::string packet = receivedData.substr(0, delimiterPos);
                    // Remove the packet (including the delimiter) from the received data
                    receivedData.erase(0, delimiterPos + 1);
                    HandleRemoteJson(packet);
                    // Find the next delimiter
                    delimiterPos = receivedData.find('\0');
                }
            }

            // Always send outgoing packets, not just when receiving data
            if (!ProcessOutgoingPackets()) {
                break;
            }
        }

        if (socketSet) {
            SDLNet_FreeSocketSet(socketSet);
        }

        if (networkSocket) {
            SDLNet_TCP_Close(networkSocket);
            networkSocket = nullptr;
            isConnected = false;
            receivedData.clear();
            OnDisconnected();
            SPDLOG_INFO("[Network] Ending receiving thread...");
        }
    }
#endif
}

void Network::HandleRemoteJson(std::string payload) {
    SPDLOG_TRACE("[Network] Received json:\n{}", payload);
    try {
        nlohmann::json jsonPayload = nlohmann::json::parse(payload);
        std::lock_guard<std::mutex> lock(incomingPacketQueueMutex);
        incomingPacketQueue.push(jsonPayload);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("[Network] Failed to parse json: \n{}\n{}\n", payload, e.what());
        return;
    }
}

bool Network::ProcessOutgoingPackets() {
    if (!isConnected || !networkSocket) {
        return true;
    }

    // Copy all queued packets while holding the lock, then send them after releasing
    std::queue<nlohmann::json> packetsToSend;
    {
        std::lock_guard<std::mutex> lock(outgoingPacketQueueMutex);
        packetsToSend.swap(outgoingPacketQueue);
    }

    while (!packetsToSend.empty()) {
        nlohmann::json payload = packetsToSend.front();
        packetsToSend.pop();

        std::string rawPayload = payload.dump();
        if (!payload.contains("quiet")) {
            SPDLOG_TRACE("[Network] Sending json:\n{}", rawPayload);
        }

#ifdef ENABLE_NETWORKING
        int sent = SDLNet_TCP_Send(networkSocket, rawPayload.c_str(), rawPayload.length() + 1);
        if (sent < (int)(rawPayload.length() + 1)) {
            // The connection is broken (peer closed/reset it); stop sending so the caller can
            // tear down the socket and reconnect instead of silently dropping packets forever.
            SPDLOG_ERROR("[Network] SDLNet_TCP_Send: {}", SDLNet_GetError());
            return false;
        }
#endif
    }

    return true;
}
