#include <cassert>
#include <cstdio>
#include <filesystem>
#include "logic.h"

int main() {
    folderData = "data_uji";
    std::filesystem::remove_all(folderData);
    std::filesystem::create_directory(folderData);

    assert(tambahSiswa({"S001", "Aditya", "3B", "Rudi", "0812"}));
    assert(!tambahSiswa({"S001", "Ganda", "3B", "X", "1"}));
    assert(!tambahSiswa({"S002", "A,B", "3B", "X", "1"}));
    assert(ubahSiswa("S001", {"", "Aditya P", "3B", "Rudi", "0812"}) && cariSiswa("aditya p").size() == 1);
    assert(catatAbsensi("S001", "2026-12-01", "Hadir") && catatAbsensi("S001", "2026-12-01", "Sakit"));
    assert(hitungKehadiran("S001", "Hadir") == 0 && hitungKehadiran("S001", "Sakit") == 1);
    assert(ajukanIzin("S001", "2026-12-02", "Acara keluarga") && prosesPersetujuanIzin("I001", "Disetujui"));
    assert(!prosesPersetujuanIzin("I001", "Ditolak") && hitungKehadiran("S001", "Izin") == 1);
    assert(!tambahTugas("IPA", "lama", "2000-01-01") && tambahTugas("IPA", "Baca", "2999-01-01"));
    assert(buatPengumuman("Libur", "Mulai 21", "Biasa") && buatPengumuman("Rapat", "Jumat", "Penting"));
    assert(daftarPengumuman()[0].judul == "Rapat");
    assert(konfirmasiBaca("P001", "S001") && konfirmasiBaca("P001", "S001") && hitungStatusBaca("P001") == 1);
    assert(sudahMembaca("P001", "S001"));
    assert(hapusSiswa("S001") && !cekIdSiswa("S001") && hitungStatusBaca("P001") == 0);

    std::filesystem::remove_all(folderData);
    puts("Semua tes lulus");
}
