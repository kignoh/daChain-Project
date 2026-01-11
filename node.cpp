#include "node.h"

Node::Node(int port) : myPort(port), isRunning(false) {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
}

Node::~Node() { closesocket(serverSocket); WSACleanup(); }

void Node::Start() {
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr = { AF_INET, htons(myPort) };
    addr.sin_addr.s_addr = INADDR_ANY;
    bind(serverSocket, (sockaddr*)&addr, sizeof(addr));
    listen(serverSocket, SOMAXCONN);
    isRunning = true;

    cout << "==> Node Started at Port " << myPort << endl;
    thread(&Node::runServerLoop, this).detach();

    // 자동 채굴 시작 (간단한 데모를 위해 바로 시작)
    thread(&Node::StartMining, this).detach();
}

void Node::ConnectToPeer(int port) {
    peers.push_back(port);
    cout << "[P2P] Peer added: " << port << endl;
}

void Node::runServerLoop() {
    while (isRunning) {
        sockaddr_in cli; int len = sizeof(cli);
        SOCKET s = accept(serverSocket, (sockaddr*)&cli, &len);
        if (s != INVALID_SOCKET) handleConnection(s);
    }
}

void Node::handleConnection(SOCKET s) {
    char buf[4096] = { 0 };
    if (recv(s, buf, 4096, 0) > 0) {
        string msg(buf);
        if (msg.find("TX:") == 0) {
            Transaction tx(msg.substr(3));
            if (daChain.verifyTransaction(tx)) {
                mempool.push_back(tx);
                cout << "[RX] New Valid Tx: " << tx.txID << endl;
            }
        }
        else if (msg.find("BLOCK:") == 0) {
            // 블록 수신 시 검증 로직 구현 (생략 - 채굴된 블록이라 가정)
            cout << "[RX] New Block Received!" << endl;
        }
    }
    closesocket(s);
}

void Node::SendMessage(int port, string msg) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr = { AF_INET, htons(port) };
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != SOCKET_ERROR) {
        send(s, msg.c_str(), msg.length(), 0);
    }
    closesocket(s);
}

void Node::BroadcastTx(Transaction& tx) {
    for (int p : peers) SendMessage(p, "TX:" + tx.serialize());
}

void Node::BroadcastBlock(Block& block) {
    // 실제로는 블록 전체를 직렬화해서 보내야 함
    for (int p : peers) SendMessage(p, "BLOCK:" + block.blockHash);
}

void Node::StartMining() {
    while (isRunning) {
        Sleep(5000); // 5초마다 채굴 시도 (CPU 과부하 방지)

        if (mempool.empty()) continue;

        Block newBlock(daChain.chain.size(), daChain.getLastBlock()->blockHash);

        // Mempool에 있는거 최대 5개 담기
        int count = 0;
        for (auto it = mempool.begin(); it != mempool.end(); ) {
            newBlock.txs.push_back(*it);
            it = mempool.erase(it);
            if (++count >= 5) break;
        }

        if (daChain.mineBlock(newBlock)) {
            daChain.addBlock(newBlock);
            BroadcastBlock(newBlock);
        }
    }
}