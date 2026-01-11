#ifndef NODE_H
#define NODE_H

#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include "blockchain.h"

#pragma comment(lib, "ws2_32.lib")

class Node {
private:
    int myPort;
    SOCKET serverSocket;
    bool isRunning;
    vector<Transaction> mempool; // 대기 중인 트랜잭션

    void runServerLoop();
    void handleConnection(SOCKET clientSocket);

public:
    Blockchain daChain; // 이 노드가 관리하는 블록체인
    vector<int> peers;  // 연결된 다른 노드들의 포트 번호

    Node(int port);
    ~Node();
    void Start();
    void ConnectToPeer(int port);
    void BroadcastTx(Transaction& tx);
    void BroadcastBlock(Block& block);
    void SendMessage(int port, string msg);

    // 채굴 프로세스 (백그라운드 실행)
    void StartMining();
};

#endif