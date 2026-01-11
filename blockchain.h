#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H

#include "structures.h"
#include <map>

// 채굴 난이도 (Target: 앞자리가 "00"으로 시작하면 성공이라고 가정 - 시연용)
const string TARGET_PREFIX = "000";

class Blockchain {
public:
    vector<Block> chain;

    // UTXO 풀: TxID:Index -> Output
    map<string, TxOutput> utxoSet;

    Blockchain() {
        // 1. Genesis Block 생성 (Asset 8개 초기화)
        Block genesis(0, "0");
        for (int i = 0; i < 8; i++) {
            Transaction tx;
            // Input: NULL (최초 생성)
            tx.addInput("NULL", -1, "GENESIS", "SIG");
            // Output: Asset_i, 초기 소유자, 100%
            tx.addOutput("Asset_" + to_string(i), "User_Genesis_" + to_string(i), 100);
            tx.generateID();
            genesis.txs.push_back(tx);

            // UTXO에 등록
            utxoSet[tx.txID + ":0"] = tx.outputs[0];
        }
        genesis.computeMerkleRoot();
        genesis.computeHash();
        chain.push_back(genesis);
    }

    Block* getLastBlock() {
        return &chain.back();
    }

    // 채굴 함수
    bool mineBlock(Block& block) {
        block.computeMerkleRoot();
        cout << "[채굴 시작] Height: " << block.blockHeight << ", Txs: " << block.txs.size() << endl;

        while (true) {
            block.computeHash();
            // 해시 퍼즐 (PoW) 체크
            if (block.blockHash.substr(0, TARGET_PREFIX.length()) == TARGET_PREFIX) {
                cout << "[채굴 성공] Nonce: " << block.nonce << ", Hash: " << block.blockHash << endl;
                return true;
            }
            block.nonce++;

            // 너무 오래 걸리면 중단 (데모용 안전장치)
            if (block.nonce > 10000000) return false;
        }
    }

    // 블록 추가 및 UTXO 업데이트
    void addBlock(Block block) {
        chain.push_back(block);

        // UTXO 세트 갱신
        for (auto& tx : block.txs) {
            // 사용된 Input 제거
            for (auto& in : tx.inputs) {
                if (in.txIdReferred != "NULL") {
                    string key = in.txIdReferred + ":" + to_string(in.outputIndex);
                    utxoSet.erase(key);
                }
            }
            // 새로운 Output 추가
            for (int i = 0; i < tx.outputs.size(); i++) {
                string key = tx.txID + ":" + to_string(i);
                utxoSet[key] = tx.outputs[i];
            }
        }
    }

    // 트랜잭션 유효성 검증
    bool verifyTransaction(Transaction& tx) {
        int inputSum = 0;
        int outputSum = 0;
        string assetType = "";

        // 1. Input 검증
        for (auto& in : tx.inputs) {
            string key = in.txIdReferred + ":" + to_string(in.outputIndex);

            // 미사용 UTXO인지 확인
            if (utxoSet.find(key) == utxoSet.end()) {
                cout << "[검증 실패] 이미 사용되었거나 없는 UTXO 참조: " << key << endl;
                return false;
            }

            TxOutput& refOut = utxoSet[key];

            // 자산 종류 일치 여부 (첫 Input 기준)
            if (assetType == "") assetType = refOut.assetID;
            else if (assetType != refOut.assetID) {
                cout << "[검증 실패] 서로 다른 자산 혼합" << endl;
                return false;
            }

            // 서명 검증 (간소화: 서명이 공개키 + "_SIG" 형태여야 한다고 가정)
            if (in.signature != in.pubKey + "_SIG") {
                cout << "[검증 실패] 서명 불일치" << endl;
                return false;
            }

            inputSum += refOut.portion;
        }

        // 2. Output 검증
        for (auto& out : tx.outputs) {
            if (out.assetID != assetType) return false;
            outputSum += out.portion;
        }

        // 3. 지분율 합 일치 여부 (Input Sum == Output Sum)
        if (inputSum != outputSum) {
            cout << "[검증 실패] 지분율 불일치 (In:" << inputSum << " vs Out:" << outputSum << ")" << endl;
            return false;
        }

        return true;
    }
};

#endif