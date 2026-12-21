#pragma once
#include <string>
#include <vector>

struct AkunGuru {
    std::string username, nama, kelas;
};

extern const std::vector<AkunGuru> DAFTAR_GURU;
bool siapkanDataAwal();
