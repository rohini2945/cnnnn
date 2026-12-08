
/*
EXPERIMENT 5:
one bit ARQ

5. One Bit ARQ – Sliding Window Protocol
Aim: Simulate One Bit ARQ protocol in peer-to-peer communication.

Logic: It uses sequence numbers 0 and 1 to send frames and acknowledgements. If an acknowledgement is not received, the frame is retransmitted.

Solution:
1. Sender sends one frame.
2. Receiver checks the frame.
3. Receiver sends an acknowledgement (ACK).
4. Sender receives ACK and sends the next frame.
5. If ACK is not received, resend the frame.

COMPILE COMMAND:
g++ server.cpp -o server.exe -lws2_32
g++ client.cpp -o client.exe -lws2_32

RUN COMMAND:
.\server.exe
.\client.exe

IMPORTANT:
Start server before running client.
Server listens on TCP port 8081.

WIRESHARK:
1. Select Npcap Loopback Adapter.
2. Start capturing packets.
3. Apply filter: udp.port == 8080
4. Run server first, then client.
*/
server.cpp
/*

#include <iostream>
#include <winsock2.h>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080

int main() {

    WSADATA wsa;
    SOCKET serverSocket;
    sockaddr_in server, client;

    int clientSize = sizeof(client);

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!" << endl;
        return 1;
    }

    // Create UDP socket
    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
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

        cout << "Bind failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int lostAckFrame;

    cout << "One-Bit ARQ Server Started." << endl;

    cout << "Enter frame number whose first ACK should be lost";
    cout << " (0 for none): ";
    cin >> lostAckFrame;

    bool ackLossDone = false;

    // Expected sequence number
    int expectedSeq = 0;
    int expectedFrame = 1;

    cout << "\nWaiting for frames..." << endl;

    while (true) {

        int frame;

        int bytesReceived = recvfrom(
            serverSocket,
            (char*)&frame,
            sizeof(frame),
            0,
            (sockaddr*)&client,
            &clientSize
        );

        if (bytesReceived == SOCKET_ERROR) {
            cout << "Error receiving frame!" << endl;
            break;
        }

        // -1 means transmission completed
        if (frame == -1) {
            cout << "\nClient completed transmission." << endl;
            break;
        }

        cout << "\nReceived Frame " << frame << endl;

        // Calculate sequence number for this frame
        int receivedSeq = (frame - 1) % 2;

        // Check whether this is the expected frame
        if (frame == expectedFrame &&
            receivedSeq == expectedSeq) {

            cout << "Frame accepted successfully!" << endl;

            cout << "Delivering Frame " << frame
                 << " to application." << endl;

            // Simulate first ACK loss
            if (frame == lostAckFrame && !ackLossDone) {

                cout << "Simulating ACK loss!" << endl;
                cout << "ACK " << receivedSeq
                     << " not sent." << endl;

                ackLossDone = true;
            }

            else {

                int ack = receivedSeq;

                sendto(
                    serverSocket,
                    (char*)&ack,
                    sizeof(ack),
                    0,
                    (sockaddr*)&client,
                    clientSize
                );

                cout << "ACK " << ack
                     << " sent." << endl;
            }

            // Move to next frame
            expectedFrame++;
            expectedSeq = expectedSeq ^ 1;
        }

        // Check for duplicate frame
        else if (frame == expectedFrame - 1) {

            cout << "Duplicate Frame " << frame
                 << " received!" << endl;

            cout << "Not delivering duplicate frame again."
                 << endl;

            // Resend previous ACK
            int ack = (expectedSeq ^ 1);

            sendto(
                serverSocket,
                (char*)&ack,
                sizeof(ack),
                0,
                (sockaddr*)&client,
                clientSize
            );

            cout << "Previous ACK " << ack
                 << " sent again." << endl;
        }

        else {
            cout << "Unexpected frame. Discarding it." << endl;
        }
    }

    cout << "\nTransmission completed." << endl;

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}

*/
client.cpp
/*


#include <iostream>
#include <winsock2.h>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in server;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!" << endl;
        return 1;
    }

    // Create UDP socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // Server details
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr("127.0.0.1");
    server.sin_port = htons(PORT);

    int n, lostFrame;

    cout << "One-Bit ARQ Client Started." << endl;

    cout << "Enter number of frames (1-255): ";
    cin >> n;

    if (n < 1 || n > 255) {
        cout << "Invalid number of frames!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Enter frame number to be lost (0 for none): ";
    cin >> lostFrame;

    if (lostFrame < 0 || lostFrame > n) {
        cout << "Invalid frame number!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Set receive timeout to 3 seconds
    int timeout = 3000;

    setsockopt(
        clientSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char*)&timeout,
        sizeof(timeout)
    );

    // Send frames one by one
    for (int frame = 1; frame <= n; frame++) {

        // Alternating sequence number: 0, 1, 0, 1...
        int seqNo = (frame - 1) % 2;

        bool ackReceived = false;
        bool firstAttempt = true;
        int attempts = 0;

        while (!ackReceived && attempts < 10) {

            attempts++;

            cout << "\nSending Frame " << frame
                 << " with Sequence Number " << seqNo
                 << endl;

            // Simulate loss of first transmission
            if (frame == lostFrame && firstAttempt) {

                cout << "Frame " << frame
                     << " is lost!" << endl;

                firstAttempt = false;
            }
            else {

                sendto(
                    clientSocket,
                    (char*)&frame,
                    sizeof(frame),
                    0,
                    (sockaddr*)&server,
                    sizeof(server)
                );

                firstAttempt = false;
            }

            int ack = -1;

            // Wait for ACK
            int result = recvfrom(
                clientSocket,
                (char*)&ack,
                sizeof(ack),
                0,
                NULL,
                NULL
            );

            if (result == SOCKET_ERROR) {

                int error = WSAGetLastError();

                if (error == WSAETIMEDOUT ||
                    error == WSAEWOULDBLOCK) {

                    cout << "Timeout occurred!" << endl;
                    cout << "Retransmitting Frame "
                         << frame << endl;
                }
                else {
                    cout << "Error receiving ACK!" << endl;
                    break;
                }
            }

            else if (result == sizeof(ack) && ack == seqNo) {

                cout << "ACK " << ack
                     << " received successfully." << endl;

                ackReceived = true;
            }

            else {
                cout << "Incorrect ACK received. Waiting again."
                     << endl;
            }
        }

        if (!ackReceived) {
            cout << "\nMaximum retries reached. Transmission stopped."
                 << endl;
            break;
        }
    }

    // Send termination signal
    int endSignal = -1;

    sendto(
        clientSocket,
        (char*)&endSignal,
        sizeof(endSignal),
        0,
        (sockaddr*)&server,
        sizeof(server)
    );

    cout << "\nTransmission process completed." << endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}

*/
