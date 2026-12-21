// Data contoh untuk instalasi pertama (tidak menimpa data yang sudah ada).
#include "seed.h"
#include "logic.h"
#include <filesystem>
#include <cstdio>
#include <initializer_list>
#include <map>

// Login wali kelas dan Profil: tiga akun guru contoh.
const std::vector<AkunGuru> DAFTAR_GURU = {
    {"bu.sari", "Bu Sari", "3B"},
    {"pak.budi", "Pak Budi", "3A"},
    {"bu.rina", "Bu Rina", "3C"}
};

// Data awal: cek keberadaan berkas sebelum menulis.
// Berkas kosong tetap dianggap data pengguna. Jangan isi ulang saat siswa habis.
static bool berkasAda(const std::string& nama, bool& ada) {
    std::error_code ec;
    auto path = std::filesystem::path(folderData) / nama;
    ada = std::filesystem::exists(path, ec);
    if (ec) return false;
    return !ada || std::filesystem::is_regular_file(path, ec);
}
static bool simpanJikaBelumAda(const std::string& nama, const std::vector<std::string>& v) {
    bool ada = false;
    return berkasAda(nama, ada) && (ada || simpanBerkas(nama, v));
}

// Dipanggil saat aplikasi dibuka.
bool siapkanDataAwal() {
    std::vector<std::string> barisGuru;
    for (const AkunGuru& g : DAFTAR_GURU)
        barisGuru.push_back(g.username + "," + g.nama + "," + g.kelas);
    if (!simpanJikaBelumAda("guru.csv", barisGuru)) return false;
    bool siswaAda = false;
    if (!berkasAda("siswa.csv", siswaAda)) return false;
    if (siswaAda) return true;

    // Data contoh dibuat hanya untuk instalasi awal, tanpa menimpa CSV yang ada.
    bool ok = true;


    // Absensi, Kehadiran, Ringkasan: absensi contoh.
    std::vector<std::string> barisAbsensi;
    int nomorAbsensi = 1;
    const std::map<std::string, std::string> tidakHadir = {
        {"S002,2026-12-02", "Sakit"}, {"S003,2026-12-03", "Izin"}, {"S004,2026-12-02", "Alpa"}};
    for (int nomorSiswa = 1; nomorSiswa <= 10; nomorSiswa++) {
        for (const char* tanggal : {"2026-11-30", "2026-12-01", "2026-12-02", "2026-12-03", "2026-12-04"}) {
            char kunci[32], idAbsensi[16];
            snprintf(kunci, sizeof kunci, "S%03d,%s", nomorSiswa, tanggal);
            snprintf(idAbsensi, sizeof idAbsensi, "A%03d", nomorAbsensi++);
            auto khusus = tidakHadir.find(kunci);
            barisAbsensi.push_back(std::string(idAbsensi) + "," + kunci + "," +
                                   (khusus == tidakHadir.end() ? "Hadir" : khusus->second));
        }
    }
    ok = simpanJikaBelumAda("absensi.csv", barisAbsensi) && ok;
    // Kehadiran dan Ringkasan: keterangan ketidakhadiran.
    ok = simpanJikaBelumAda("ket.csv", {
        "S002,2026-12-02,Demam dan perlu istirahat",
        "S003,2026-12-03,Acara keluarga",
        "S004,2026-12-02,Tanpa keterangan"
    }) && ok;
    // Halaman Izin: pengajuan contoh.
    ok = simpanJikaBelumAda("izin.csv", {
        "I001,S002,2026-12-02,Demam dan perlu istirahat,Disetujui",
        "I002,S003,2026-12-03,Acara keluarga,Menunggu"
    }) && ok;
    ok = simpanJikaBelumAda("izin_detail.csv", {"I001,Sakit,", "I002,Keperluan keluarga,"}) && ok;
    // Halaman Tugas: tugas contoh dan pembagian kelasnya.
    ok = simpanJikaBelumAda("tugas.csv", {
        "T001,Matematika,Soal perkalian hal. 24,2026-12-01,2026-12-09",
        "T002,B. Indonesia,Cerita tentang liburan,2026-12-01,2026-12-11",
        "T003,IPAS,Gambar siklus air,2026-12-01,2026-12-10",
        "T004,Matematika,Latihan pembagian hal. 30,2026-12-01,2026-12-08"
    }) && ok;
    ok = simpanJikaBelumAda("tugas_kelas.csv", {"T001,3B", "T002,3B", "T003,3A", "T004,3C"}) && ok;
    // Halaman Pengumuman: pengumuman, kelas, dan status dibaca.
    ok = simpanJikaBelumAda("pengumuman.csv", {
        "P001,Libur Semester,Sekolah libur mulai 21 Desember 2026,2026-12-01,Penting",
        "P002,Kegiatan Pramuka,Pramuka hari Jumat pukul 14.00,2026-12-01,Sedang",
        "P003,Rapat Wali Murid,Rapat kelas hari Sabtu pukul 09.00,2026-12-02,Penting",
        "P004,Pemeriksaan Kesehatan,Pemeriksaan gigi hari Rabu,2026-12-02,Biasa"
    }) && ok;
    ok = simpanJikaBelumAda("info_kelas.csv", {"P001,3B", "P002,3B", "P003,3A", "P004,3C"}) && ok;
    ok = simpanJikaBelumAda("konfirmasi.csv", {"K001,P001,S001,1,2026-12-01 19:30"}) && ok;
    // Halaman Pesan: percakapan contoh.
    ok = simpanJikaBelumAda("pesan.csv", {
        "S001,O,19:30,Terima kasih Bu Sari.",
        "S001,G,19:42,Sama-sama Pak. Semoga murid-murid selalu sehat.",
        "S002,O,06:45,Selamat pagi Bu Nabila demam hari ini.",
        "S002,G,07:05,Baik Bu semoga lekas sembuh."
    }) && ok;
    if (!ok) return false;
    // Data Siswa: sepuluh siswa contoh (ditulis paling akhir).
    return simpanJikaBelumAda("siswa.csv", {
        "S001,Aditya Pratama,3B,Bpk. Rudi,081234567890",
        "S002,Nabila Putri,3B,Ibu Sari,081298765432",
        "S003,Raka Mahendra,3B,Bpk. Dedi,085712345678",
        "S004,Alya Ramadhan,3B,Ibu Ani,081355500123",
        "S005,Bima Saputra,3A,Bpk. Hadi,081211110005",
        "S006,Citra Lestari,3A,Ibu Rina,081211110006",
        "S007,Dewi Anggraini,3A,Ibu Maya,081211110007",
        "S008,Eko Prasetyo,3C,Bpk. Joko,081211110008",
        "S009,Fitri Handayani,3C,Ibu Lilis,081211110009",
        "S010,Gilang Ramadhan,3C,Bpk. Andi,081211110010"
    });
}
