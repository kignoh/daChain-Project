#ifndef STRUCTURES_H
#define STRUCTURES_H

#include <vector>
#include <string>
#include <sstream>
#include <iostream>
#include <cmath>
#include "sha256.h"

using namespace std;

// === 1. 트랜잭션 관련 구조체 ===

struct TxOutput {
    string assetID;
    string pubKeyHash; // 받는 사람 주소
    int portion;       // 지분율 (%)

    string toString() { return assetID + ":" + pubKeyHash + ":" + to_string(portion); }
};

struct TxInput {
    string txIdReferred; // 참조하는 이전 트랜잭션 ID
    int outputIndex;     // 참조하는 Output 번호
    string pubKey;       // 송신자 공개키
    string signature;    // 서명

    string toString() { return txIdReferred + ":" + to_string(outputIndex) + ":" + pubKey + ":" + signature; }
};

// 문자열 분할 유틸리티
static vector<string> split(string input, char delimiter) {
    vector<string> result;
    stringstream ss(input);
    string temp;
    while (getline(ss, temp, delimiter)) result.push_back(temp);
    return result;
}

class Transaction {
public:
    string txID;
    vector<TxInput> inputs;
    vector<TxOutput> outputs;

    Transaction() {}

    // 역직렬화 생성자 (수신된 문자열 -> 객체)
    Transaction(string serialized) {
        vector<string> parts = split(serialized, ';');
        if (parts.size() < 4) return;

        int inCount = stoi(parts[0]);
        vector<string> inList = split(parts[1], '|');
        for (int i = 0; i < inCount; i++) {
            vector<string> f = split(inList[i], ':');
            if (f.size() >= 4) addInput(f[0], stoi(f[1]), f[2], f[3]);
        }

        int outCount = stoi(parts[2]);
        vector<string> outList = split(parts[3], '|');
        for (int i = 0; i < outCount; i++) {
            vector<string> f = split(outList[i], ':');
            if (f.size() >= 3) addOutput(f[0], f[1], stoi(f[2]));
        }
        generateID();
    }

    void addInput(string prevTx, int idx, string key, string sig) {
        inputs.push_back({ prevTx, idx, key, sig });
    }
    void addOutput(string asset, string addr, int portion) {
        outputs.push_back({ asset, addr, portion });
    }

    string serialize() {
        stringstream ss;
        ss << inputs.size() << ";";
        for (auto& in : inputs) ss << in.toString() << "|";
        ss << outputs.size() << ";";
        for (auto& out : outputs) ss << out.toString() << "|";
        return ss.str();
    }

    void generateID() {
        txID = sha256(serialize());
    }
};

// === 2. 블록 관련 구조체 ===

class Block {
public:
    int blockHeight;
    string prevHash;
    string merkleRoot;
    unsigned int nonce;
    string blockHash;
    vector<Transaction> txs; // 포함된 트랜잭션들

    Block(int height, string prev) : blockHeight(height), prevHash(prev), nonce(0) {}

    // Merkle Root 계산 (PDF 요구사항: 2^n 패딩)
    void computeMerkleRoot() {
        if (txs.empty()) { merkleRoot = ""; return; }

        vector<string> tree;
        for (auto& tx : txs) tree.push_back(tx.txID);

        // 2^n개가 될 때까지 더미("0") 추가
        while (true) {
            double logVal = log2(tree.size());
            if (floor(logVal) == logVal) break; // 정수면 2의 승수
            tree.push_back(string(64, '0')); // 0으로 된 해시값
        }

        while (tree.size() > 1) {
            vector<string> newLevel;
            for (size_t i = 0; i < tree.size(); i += 2) {
                newLevel.push_back(sha256(tree[i] + tree[i + 1]));
            }
            tree = newLevel;
        }
        merkleRoot = tree[0];
    }

    string getHeaderString() {
        return to_string(blockHeight) + prevHash + merkleRoot + to_string(nonce);
    }

    void computeHash() {
        blockHash = sha256(getHeaderString());
    }

    // 블록 전송을 위한 직렬화 (단순화: TX들은 제외하고 헤더 위주 혹은 전체)
    // 실제 구현에서는 전체 직렬화가 필요하지만, 데모에서는 헤더+TX개수 정도로 관리
};

#endif