#ifndef SHA256_H
#define SHA256_H
#include <string>

class SHA256 {
public:
    std::string digest(const std::string& message);
};

// 사용하기 편하게 만든 도우미 함수
std::string sha256(std::string input);

#endif