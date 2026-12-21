// Pastikan assert tetap aktif meskipun tes dikompilasi dalam mode Release.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include "logic.h"
#include "ui/seed.h"
#include "ui/responsif.h"

int main() {
    // Batas perubahan layout, termasuk potret pada monitor beresolusi tinggi.
    assert(layarMobile(360, 800));
    assert(layarMobile(1080, 1920));
    assert(layarMobile(800, 600));
    assert(layarMobile(959, 600));
    assert(!layarMobile(960, 600));
    assert(!layarMobile(1200, 740));
    assert(!layarMobile(1920, 1080));
    assert(kolomStatistik(360, true) == 2);
    assert(kolomStatistik(1080, true) == 2);
    assert(kolomStatistik(960, false) == 3);
    assert(kolomStatistik(1199, false) == 3);
    assert(kolomStatistik(1200, false) == 5);

    // Gunakan folder sementara yang unik, bukan folder data aplikasi asli.
    auto nomor = std::chrono::steady_clock::now().time_since_epoch().count();
    folderData = (std::filesystem::temp_directory_path() /
                  ("easyclass_uji_" + std::to_string(nomor))).string();
    assert(std::filesystem::create_directory(folderData));

    // ---- Tes logika inti ----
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
    assert(hapusSiswa("S001") && !cekIdSiswa("S001") && hitungStatusBaca("P001") == 0);

    // ---- Tes edit profil & kelas wali kelas ----
    assert(simpanBerkas("guru.csv", {
        "bu.sari,Bu Sari,3B",
        "pak.budi,Pak Budi,3A",
        "bu.rina,Bu Rina,3C"
    }));
    assert(normalisasiKelas("3a") == "3A");
    assert(normalisasiKelas("  kelas 3a  ") == "3A");
    assert(normalisasiKelas("Kelas  4b ") == "4B");
    assert(waliKelasDari("3a") == "pak.budi");
    assert(waliKelasDari("3D") == "");

    // Ditolak: 3A sudah punya wali kelas (pak.budi)
    assert(!ubahProfilGuru("bu.sari", "Bu Sari", "3a"));
    assert(ambilGuru("bu.sari").kelas == "3B");
    assert(waliKelasDari("3A") == "pak.budi");

    // Ditolak: input kosong, mengandung koma, atau username tidak ada
    assert(!ubahProfilGuru("bu.sari", "", "3D"));
    assert(!ubahProfilGuru("bu.sari", "Bu Sari", ""));
    assert(!ubahProfilGuru("bu.sari", "   ", "3D"));
    assert(!ubahProfilGuru("bu.sari", "Bu Sari", "   "));
    assert(!ubahProfilGuru("bu.sari", "Bu,Sari", "3D"));
    assert(!ubahProfilGuru("bu.sari", "Bu Sari", "3D,3E"));
    assert(!ubahProfilGuru("tidak.ada", "Guru X", "3D"));

    // Berhasil: ubah nama tanpa pindah kelas (tetap 3B milik sendiri)
    assert(ubahProfilGuru("BU.SARI", "Bu Sari W.", "3b"));
    assert(ambilGuru("bu.sari").nama == "Bu Sari W." && ambilGuru("bu.sari").kelas == "3B");

    // Berhasil: pindah ke 3D yang belum punya wali kelas (3B menjadi kosong)
    assert(ubahProfilGuru("bu.sari", "Bu Sari W.", "kelas 3d"));
    assert(ambilGuru("bu.sari").kelas == "3D");
    assert(waliKelasDari("3D") == "bu.sari");
    assert(waliKelasDari("3B") == "");

    // Berhasil: bu.rina sekarang boleh mengambil 3B karena sudah kosong
    assert(ubahProfilGuru("bu.rina", "Bu Rina", "3b"));
    assert(waliKelasDari("3B") == "bu.rina");
    assert(waliKelasDari("3C") == "");

    // ---- Tes perbaikan bug: input dan data tidak valid ----
    assert(!tambahSiswa({" ", " ", " ", " ", " "}));
    assert(!tambahSiswa({"S002", "   ", "3A", "X", "1"}));
    assert(tambahSiswa({"S001", "Aditya", " kelas 3a ", "Rudi", "0812"}));
    assert(cariSiswa("S001")[0].kelas == "3A");
    assert(!tambahSiswa({"s001", "Ganda", "3A", "X", "1"}));
    assert(!tambahSiswa({" S001 ", "Ganda", "3A", "X", "1"}));
    assert(!ubahSiswa("S001", {"", "Aditya", "kelas ", "Rudi", "0812"}));
    assert(ubahSiswa("S001", {"", "Aditya", " kelas 3b ", "Rudi", "0812"}));
    assert(cariSiswa("S001")[0].kelas == "3B");

    assert(!catatAbsensi("S001", "bukan-tanggal", "Hadir"));
    assert(!catatAbsensi("S001", "2026-02-30", "Hadir"));
    assert(!catatAbsensi("S001", "2025-02-29", "Hadir"));
    assert(!catatAbsensi("S001", "2026-1-2", "Hadir"));
    assert(!catatAbsensi("S001", "2026-13-01", "Hadir"));
    assert(!catatAbsensi("S001", "2026-01-00", "Hadir"));
    assert(catatAbsensi("S001", "2024-02-29", "Hadir"));
    assert(!ajukanIzin("S001", "2026-02-30", "Keluarga"));
    assert(!tambahTugas("IPA", "Baca", "zzz"));
    assert(!tambahTugas("IPA", "Baca", "2999-02-30"));
    assert(!tambahTugas("IPA", "Baca", "2100-02-29"));
    assert(tambahTugas("IPA", "Baca", "2996-02-29"));

    assert(!konfirmasiBaca("P999", "S001"));
    assert(!konfirmasiBaca("P001,rusak", "S001"));
    assert(!konfirmasiBaca("", "S001"));
    assert(konfirmasiBaca("P001", "S001"));
    assert(konfirmasiBaca("P001", "S001"));
    assert(hitungStatusBaca("P001") == 1);

    // Kunci lebih panjang dari jumlah kolom tidak menyebabkan crash.
    assert(simpanBerkas("contoh.csv", {"a,b,c,d,e,f"}));
    vector<string> kunciPanjang = {"a", "b", "c", "d", "e", "f", "g"};
    assert(cariBaris("contoh.csv", kunciPanjang)[0].empty());
    assert(gantiBaris("contoh.csv", kunciPanjang, ""));
    assert(bacaBerkas("contoh.csv").size() == 1);
    assert(!gantiBaris("contoh.csv", {}, ""));

    // ---- Tes izin ganda dan penyimpanan gagal ----
    assert(ajukanIzin("S001", "2026-12-25", "Acara keluarga"));
    string idIzin = idBarisTerakhir("izin.csv");
    assert(!ajukanIzin("S001", "2026-12-25", "Pengajuan kedua"));

    // Simulasikan kegagalan menulis absensi: tempat cadangan dibuat folder.
    auto izinSebelum = bacaBerkas("izin.csv");
    auto absensiSebelum = bacaBerkas("absensi.csv");
    std::filesystem::remove(folderData + "/absensi.csv.bak");
    assert(std::filesystem::create_directory(folderData + "/absensi.csv.bak"));
    assert(!prosesPersetujuanIzin(idIzin, "Disetujui"));
    assert(bacaBerkas("izin.csv") == izinSebelum);
    assert(bacaBerkas("absensi.csv") == absensiSebelum);

    assert(std::filesystem::remove(folderData + "/absensi.csv.bak"));
    assert(prosesPersetujuanIzin(idIzin, "Disetujui"));
    assert(hitungKehadiran("S001", "Izin") == 1);
    assert(!ajukanIzin("S001", "2026-12-25", "Pengajuan ketiga"));
    assert(ajukanIzin("S001", "2026-12-26", "Keluarga"));
    assert(prosesPersetujuanIzin(idBarisTerakhir("izin.csv"), "Ditolak"));
    assert(ajukanIzin("S001", "2026-12-26", "Ajukan kembali"));

    // Jika penghapusan salah satu CSV gagal, siswa dan data lainnya tetap ada.
    auto siswaSebelum = bacaBerkas("siswa.csv");
    izinSebelum = bacaBerkas("izin.csv");
    absensiSebelum = bacaBerkas("absensi.csv");
    std::filesystem::remove(folderData + "/absensi.csv.bak");
    assert(std::filesystem::create_directory(folderData + "/absensi.csv.bak"));
    assert(!hapusSiswa("S001"));
    assert(bacaBerkas("siswa.csv") == siswaSebelum);
    assert(bacaBerkas("izin.csv") == izinSebelum);
    assert(bacaBerkas("absensi.csv") == absensiSebelum);
    assert(sudahMembaca("P001", "S001"));
    assert(std::filesystem::remove(folderData + "/absensi.csv.bak"));
    assert(hapusSiswa("S001"));
    assert(!cekIdSiswa("S001"));
    assert(bacaBerkas("izin.csv").empty());
    assert(bacaBerkas("absensi.csv").empty());
    assert(hitungStatusBaca("P001") == 0);

    // Akun masih kompatibel dengan format lama, tetapi kegagalan membaca
    // akun.csv tidak menyebabkan pemakaian sandi bawaan secara diam-diam.
    assert(simpanSandi("bu.sari", "sandi-uji"));
    assert(ambilSandi("bu.sari") == "sandi-uji");
    assert(!simpanSandi("bu.sari", "   "));
    assert(ambilSandi(" ").empty());
    std::filesystem::rename(folderData + "/akun.csv", folderData + "/akun_asli.csv");
    assert(std::filesystem::create_directory(folderData + "/akun.csv"));
    assert(ambilSandi("bu.sari").empty());
    assert(!simpanSandi("bu.sari", "baru"));
    assert(std::filesystem::remove(folderData + "/akun.csv"));
    std::filesystem::rename(folderData + "/akun_asli.csv", folderData + "/akun.csv");
    assert(ambilSandi("bu.sari") == "sandi-uji");

    // ID yang rusak atau terlalu besar tidak menyebabkan overflow.
    assert(simpanBerkas("id_uji.csv", {"Axyz,x", "A007,x", "P999,x"}));
    assert(buatIdBerikutnya("id_uji.csv", 'A') == "A008");
    assert(simpanBerkas("id_uji.csv", {"A99999999999999999999,x"}));
    assert(buatIdBerikutnya("id_uji.csv", 'A').empty());

    // ---- Tes data pendamping yang digunakan oleh GUI ----
    assert(tambahSiswa({"S003", "Raka", "3B", "Dedi", "0812"}));
    assert(catatAbsensi("S003", "2026-12-10", "Sakit", "Demam"));
    assert(cariBaris("ket.csv", {"S003", "2026-12-10"})[2] == "Demam");
    assert(catatAbsensi("S003", "2026-12-10", "Hadir", "Demam"));
    assert(cariBaris("ket.csv", {"S003", "2026-12-10"})[0].empty());

    // Pengajuan Sakit menghasilkan absensi Sakit, bukan Izin.
    assert(!ajukanIzin("S003", "2026-12-11", "Demam", "Sakit", "../bukti.pdf"));
    assert(ajukanIzin("S003", "2026-12-11", "Demam", "Sakit", "bukti.pdf"));
    string izinBaru = idBarisTerakhir("izin.csv");
    assert(cariBaris("izin_detail.csv", {izinBaru})[2] == "bukti.pdf");
    assert(prosesPersetujuanIzin(izinBaru, "Disetujui"));
    assert(hitungKehadiran("S003", "Sakit") == 1);
    assert(hitungKehadiran("S003", "Izin") == 0);
    assert(cariBaris("ket.csv", {"S003", "2026-12-11"})[2] == "Demam");

    // Jika penyimpanan detail izin gagal, izin baru juga tidak tersimpan.
    auto izinAwal = bacaBerkas("izin.csv");
    std::filesystem::remove(folderData + "/izin_detail.csv.bak");
    assert(std::filesystem::create_directory(folderData + "/izin_detail.csv.bak"));
    assert(!ajukanIzin("S003", "2026-12-12", "Keluarga", "Keperluan keluarga", "surat.pdf"));
    assert(bacaBerkas("izin.csv") == izinAwal);
    assert(std::filesystem::remove(folderData + "/izin_detail.csv.bak"));

    // Kelas dan data tugas disimpan bersama, tanpa tugas fiktif bila gagal.
    assert(tambahTugas("IPA", "Tugas kelas", "2999-01-01", " kelas 3b "));
    string tugasBaru = idBarisTerakhir("tugas.csv");
    assert(cariBaris("tugas_kelas.csv", {tugasBaru})[1] == "3B");
    auto tugasAwal = bacaBerkas("tugas.csv");
    std::filesystem::remove(folderData + "/tugas_kelas.csv.bak");
    assert(std::filesystem::create_directory(folderData + "/tugas_kelas.csv.bak"));
    assert(!tambahTugas("IPA", "Gagal", "2999-01-01", "3B"));
    assert(bacaBerkas("tugas.csv") == tugasAwal);
    assert(std::filesystem::remove(folderData + "/tugas_kelas.csv.bak"));
    assert(hapusTugas(tugasBaru));
    assert(cariBaris("tugas_kelas.csv", {tugasBaru})[0].empty());

    // Konfirmasi baca pengumuman ikut terhapus saat pengumuman dihapus.
    assert(buatPengumuman("Rapat", "Informasi", "Penting", "3B"));
    string infoBaru = idBarisTerakhir("pengumuman.csv");
    assert(cariBaris("info_kelas.csv", {infoBaru})[1] == "3B");
    assert(konfirmasiBaca(infoBaru, "S003"));
    assert(hapusPengumuman(infoBaru));
    assert(hitungStatusBaca(infoBaru) == 0);
    assert(cariBaris("info_kelas.csv", {infoBaru})[0].empty());

    // Penghapusan siswa juga membersihkan catatan dan detail izin.
    assert(hapusSiswa("S003"));
    assert(cariBaris("ket.csv", {"S003", "2026-12-11"})[0].empty());
    assert(cariBaris("izin_detail.csv", {izinBaru})[0].empty());

    // Seed hanya mengisi data yang belum ada, tidak menghidupkan kembali siswa.
    string folderUji = folderData;
    folderData += "/seed";
    assert(siapkanDataAwal());
    assert(cariSiswa("").size() == 10);
    assert(daftarGuru().size() == 3);
    assert(simpanBerkas("siswa.csv", {}));
    assert(simpanBerkas("tugas.csv", {"T090,IPA,Data sendiri,2026-12-20,2999-01-01"}));
    assert(siapkanDataAwal());
    assert(cariSiswa("").empty());
    assert(cariBaris("tugas.csv", {"T090"})[2] == "Data sendiri");
    folderData = folderUji;

    std::filesystem::remove_all(folderData);
    puts("Semua tes lulus (logika, integrasi data GUI, seed dan aturan responsif)");
}
