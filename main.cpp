#include "node.h"
#include <iostream>
#include <cstdlib>
#include <ctime>

using namespace std;

// 랜덤 트랜잭션 생성 도우미
Transaction createRandomTx(Blockchain& chain) {
    Transaction tx;
    // UTXO 중 하나를 랜덤으로 선택 (단순화: 첫번째 UTXO 사용)
    if (chain.utxoSet.empty()) return tx;

    auto it = chain.utxoSet.begin();
    string utxoKey = it->first; // "txid:index"
    TxOutput myAsset = it->second;

    // Parse key
    int delim = utxoKey.find(':');
    string prevTxID = utxoKey.substr(0, delim);
    int prevIdx = stoi(utxoKey.substr(delim + 1));

    // Input 생성 (소유자: myAsset.pubKeyHash라고 가정)
    // 서명은 "공개키_SIG" 규칙을 따름
    tx.addInput(prevTxID, prevIdx, "User_Genesis_0", "User_Genesis_0_SIG");

    // Output 생성 (랜덤하게 2명에게 분할)
    int share1 = myAsset.portion / 2;
    int share2 = myAsset.portion - share1;
    tx.addOutput(myAsset.assetID, "New_Buyer_A", share1);
    tx.addOutput(myAsset.assetID, "New_Buyer_B", share2);

    tx.generateID();
    return tx;
}

int main() {
    srand(time(0));
    int port;
    cout << "=== daChain Project ===" << endl;
    cout << "Port number for this Node: ";
    cin >> port;

    Node node(port);
    node.Start();

    // 명령 루프
    while (true) {
        string cmd;
        cout << "\nCommand (connect / tx / status / exit): ";
        cin >> cmd;

        if (cmd == "exit") break;
        else if (cmd == "connect") {
            int p;
            cout << "Peer Port: "; cin >> p;
            node.ConnectToPeer(p);
        }
        else if (cmd == "tx") {
            // User Process 역할: 랜덤 트랜잭션 생성 및 전송
            Transaction tx = createRandomTx(node.daChain);
            if (tx.inputs.empty()) {
                cout << "사용 가능한 자산(UTXO)이 없습니다." << endl;
            }
            else {
                cout << "Generated Tx: " << tx.txID << endl;
                node.BroadcastTx(tx);
            }
        }
        else if (cmd == "status") {
            // Master Process 역할: 상태 확인
            cout << "Current Chain Height: " << node.daChain.chain.size() << endl;
            cout << "UTXO Count: " << node.daChain.utxoSet.size() << endl;
        }
    }
    return 0;
}