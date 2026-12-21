// Data awal aplikasi.
#pragma once
#include <string>
#include <vector>

// Login wali kelas: bentuk data akun guru.
struct AkunGuru {
    std::string username, nama, kelas;
};

// Akun guru contoh dan pembuatan data awal saat aplikasi dibuka.
extern const std::vector<AkunGuru> DAFTAR_GURU;
bool siapkanDataAwal();
