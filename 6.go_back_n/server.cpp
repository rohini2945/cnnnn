
/*
EXPERIMENT 6:
Go-Back-N

6. Go-Back-N Sliding Window Protocol
Aim: Simulate Go-Back-N ARQ protocol.

Logic: The sender can send multiple frames within a window without waiting for individual acknowledgements. If a frame is lost, that frame and all following unacknowledged frames are retransmitted.

Solution:
1. Set the sender window size.
2. Send multiple frames.
3. Receiver checks the frames in order.
4. Receiver sends acknowledgements.
5. If a frame is lost, retransmit that frame and all subsequent unacknowledged frames.

COMPILE COMMAND:
g++ server.cpp -o server.exe -lws2_32
g++ client.cpp -o client.exe -lws2_32

RUN COMMAND:
.\server.exe
.\client.exe

IMPORTANT:
Start server before running client.

WIRESHARK:
1. Open Wireshark.
2. Select Npcap Loopback Adapter.
3. Start packet capture.
4. Run the server and client.
5. Stop capturing after transmission.
6. Apply this filter:
udp.port == 8080
*/
client.cpp
/*

#include <iostream>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#define PORT 8080

struct Packet {
    int type;       // 1 = DATA, 2 = ACK, 0 = END
    int frameNo;
    int seqNo;
};

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in server = {};

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    // Create UDP socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    // Server address
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr("127.0.0.1");
    server.sin_port = htons(PORT);

    int n, bits, windowSize, lostFrame;

    cout << "Go-Back-N Client Started!" << endl;

    cout << "Enter number of frames (1-255): ";
    cin >> n;

    cout << "Enter sequence number bits (1-10): ";
    cin >> bits;

    if (n < 1 || n > 255 || bits < 1 || bits > 10) {
        cout << "Invalid input." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    int sequenceSpace = 1 << bits;

    cout << "Enter window size (maximum "
         << sequenceSpace - 1 << "): ";
    cin >> windowSize;

    if (windowSize < 1 || windowSize >= sequenceSpace) {
        cout << "Invalid window size for Go-Back-N." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Enter frame number to lose (0 for none): ";
    cin >> lostFrame;

    if (lostFrame < 0 || lostFrame > n) {
        cout << "Invalid frame number." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Set receive timeout to 3 seconds
    int timeout = 3000;

    if (setsockopt(
        clientSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char*)&timeout,
        sizeof(timeout)
    ) == SOCKET_ERROR) {
        cout << "Could not set timeout." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    int base = 1;
    int nextFrame = 1;

    bool lossDone = false;
    bool transmissionFailed = false;

    int retries = 0;
    const int MAX_RETRIES = 10;

    // Go-Back-N transmission
    while (base <= n) {

        cout << "\nCurrent Window: ";

        for (int i = base;
             i < base + windowSize && i <= n; i++) {
            cout << i << " ";
        }

        cout << endl;

        // Send frames within the current window
        while (nextFrame < base + windowSize &&
               nextFrame <= n) {

            Packet packet;

            packet.type = 1;
            packet.frameNo = nextFrame;
            packet.seqNo = (nextFrame - 1) % sequenceSpace;

            cout << "Sending Frame " << nextFrame
                 << " (Sequence Number " << packet.seqNo << ")";

            // Simulate loss of one data frame
            if (nextFrame == lostFrame && !lossDone) {

                cout << " -> LOST!" << endl;

                lossDone = true;
                nextFrame++;
                continue;
            }

            int sent = sendto(
                clientSocket,
                (char*)&packet,
                sizeof(packet),
                0,
                (sockaddr*)&server,
                sizeof(server)
            );

            if (sent == SOCKET_ERROR) {
                cout << "Error sending frame." << endl;
                transmissionFailed = true;
                break;
            }

            cout << " -> Sent" << endl;

            nextFrame++;
        }

        if (transmissionFailed) {
            break;
        }

        // Receive cumulative ACK
        Packet ack = {};

        int bytesReceived = recvfrom(
            clientSocket,
            (char*)&ack,
            sizeof(ack),
            0,
            NULL,
            NULL
        );

        // Handle timeout
        if (bytesReceived == SOCKET_ERROR) {

            int error = WSAGetLastError();

            if (error == WSAETIMEDOUT ||
                error == WSAEWOULDBLOCK) {

                retries++;

                cout << "\nTIMEOUT!" << endl;

                if (retries > MAX_RETRIES) {
                    cout << "Maximum retries reached." << endl;
                    transmissionFailed = true;
                    break;
                }

                cout << "Go-Back-N: Retransmitting all "
                     << "unacknowledged frames." << endl;

                // Retransmit every outstanding frame
                for (int frame = base;
                     frame < nextFrame;
                     frame++) {

                    Packet packet;

                    packet.type = 1;
                    packet.frameNo = frame;
                    packet.seqNo = (frame - 1) % sequenceSpace;

                    cout << "Retransmitting Frame "
                         << frame
                         << " (Sequence Number "
                         << packet.seqNo << ")" << endl;

                    int sent = sendto(
                        clientSocket,
                        (char*)&packet,
                        sizeof(packet),
                        0,
                        (sockaddr*)&server,
                        sizeof(server)
                    );

                    if (sent == SOCKET_ERROR) {
                        cout << "Retransmission failed." << endl;
                        transmissionFailed = true;
                        break;
                    }
                }

                if (transmissionFailed) {
                    break;
                }

                continue;
            }

            cout << "Socket receive error." << endl;
            transmissionFailed = true;
            break;
        }

        if (bytesReceived != sizeof(ack) || ack.type != 2) {
            cout << "Invalid ACK received." << endl;
            continue;
        }

        // Validate cumulative ACK
        if (ack.frameNo >= base &&
            ack.frameNo < nextFrame &&
            ack.frameNo <= n &&
            ack.seqNo == (ack.frameNo - 1) % sequenceSpace) {

            cout << "Cumulative ACK received: "
                 << ack.frameNo << endl;

            // Slide the sender window
            base = ack.frameNo + 1;

            retries = 0;

            cout << "Window slides. New base = "
                 << base << endl;
        }
        else {
            cout << "Duplicate or invalid ACK received: "
                 << ack.frameNo << endl;
        }
    }

    // Send transmission completion signal
    Packet endPacket;

    endPacket.type = 0;
    endPacket.frameNo = -1;
    endPacket.seqNo = -1;

    sendto(
        clientSocket,
        (char*)&endPacket,
        sizeof(endPacket),
        0,
        (sockaddr*)&server,
        sizeof(server)
    );

    if (!transmissionFailed && base > n) {
        cout << "\nAll frames acknowledged successfully!" << endl;
    }
    else {
        cout << "\nTransmission stopped due to an error." << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
*/
server.cpp
/*

#include <iostream>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#define PORT 8080

struct Packet {
    int type;       // 1 = DATA, 2 = ACK, 0 = END
    int frameNo;
    int seqNo;
};

int main() {

    WSADATA wsa;
    SOCKET serverSocket;

    sockaddr_in server = {}, client = {};
    int clientSize = sizeof(client);

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    // Create UDP socket
    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    // Server address
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    // Bind socket
    if (bind(
        serverSocket,
        (sockaddr*)&server,
        sizeof(server)
    ) == SOCKET_ERROR) {

        cout << "Bind failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int bits;
    int lostACK;

    cout << "Go-Back-N Server Started!" << endl;

    cout << "Enter sequence number bits (same as client): ";
    cin >> bits;

    if (bits < 1 || bits > 10) {
        cout << "Invalid sequence number bits." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int sequenceSpace = 1 << bits;

    cout << "Enter ACK number to lose (0 for none): ";
    cin >> lostACK;

    if (lostACK < 0 || lostACK > 255) {
        cout << "Invalid ACK number." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int expectedFrame = 1;
    bool ackLossDone = false;

    cout << "\nWaiting for frames..." << endl;

    while (true) {

        Packet packet = {};

        int bytesReceived = recvfrom(
            serverSocket,
            (char*)&packet,
            sizeof(packet),
            0,
            (sockaddr*)&client,
            &clientSize
        );

        if (bytesReceived == SOCKET_ERROR) {
            cout << "Receive error." << endl;
            break;
        }

        if (bytesReceived != sizeof(packet)) {
            cout << "Invalid packet received." << endl;
            continue;
        }

        // End transmission
        if (packet.type == 0) {
            cout << "\nTransmission completed." << endl;
            break;
        }

        if (packet.type != 1) {
            continue;
        }

        cout << "\nReceived Frame "
             << packet.frameNo
             << " (Sequence Number "
             << packet.seqNo << ")" << endl;

        int expectedSeq =
            (expectedFrame - 1) % sequenceSpace;

        // Accept only the next expected frame
        if (packet.frameNo == expectedFrame &&
            packet.seqNo == expectedSeq) {

            cout << "Frame accepted successfully." << endl;

            cout << "Delivering Frame "
                 << packet.frameNo
                 << " to application." << endl;

            int ackNumber = packet.frameNo;

            // Move receiver to the next expected frame
            expectedFrame++;

            // Simulate loss of one ACK
            if (ackNumber == lostACK && !ackLossDone) {

                cout << "ACK " << ackNumber
                     << " -> LOST!" << endl;

                ackLossDone = true;
                continue;
            }

            // Send cumulative ACK
            Packet ackPacket;

            ackPacket.type = 2;
            ackPacket.frameNo = ackNumber;
            ackPacket.seqNo =
                (ackNumber - 1) % sequenceSpace;

            int sent = sendto(
                serverSocket,
                (char*)&ackPacket,
                sizeof(ackPacket),
                0,
                (sockaddr*)&client,
                clientSize
            );

            if (sent == SOCKET_ERROR) {
                cout << "Error sending ACK." << endl;
                break;
            }

            cout << "Cumulative ACK "
                 << ackNumber
                 << " sent." << endl;
        }

        // Out-of-order or duplicate frame
        else {

            if (packet.frameNo > expectedFrame) {
                cout << "Out-of-order frame received." << endl;
            }
            else {
                cout << "Duplicate or old frame received." << endl;
            }

            cout << "Expected Frame "
                 << expectedFrame << endl;

            cout << "Frame discarded." << endl;

            // Send ACK for the last correctly received frame
            int duplicateACK = expectedFrame - 1;

            Packet ackPacket;

            ackPacket.type = 2;
            ackPacket.frameNo = duplicateACK;

            if (duplicateACK == 0) {
                ackPacket.seqNo = 0;
            }
            else {
                ackPacket.seqNo =
                    (duplicateACK - 1) % sequenceSpace;
            }

            sendto(
                serverSocket,
                (char*)&ackPacket,
                sizeof(ackPacket),
                0,
                (sockaddr*)&client,
                clientSize
            );

            cout << "Duplicate/Cumulative ACK "
                 << duplicateACK
                 << " sent." << endl;
        }
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
*/
