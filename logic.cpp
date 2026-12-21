#include "logic.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <sstream>

string folderData = "data";
namespace fs = std::filesystem;

static string waktu(const char* format) {
    char buffer[24] = {};
    time_t sekarang = time(nullptr);
    std::tm* waktuLokal = localtime(&sekarang);
    if (!waktuLokal || strftime(buffer, sizeof buffer, format, waktuLokal) == 0) return "";
    return buffer;
}

string hariIni() { return waktu("%Y-%m-%d"); }

static string rapikan(string s) {
    size_t awal = s.find_first_not_of(" \t\n\r\f\v");
    if (awal == string::npos) return "";
    size_t akhir = s.find_last_not_of(" \t\n\r\f\v");
    return s.substr(awal, akhir - awal + 1);
}

static string keHurufKecil(string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

vector<string> pecah(const string& baris) {
    vector<string> kolom;
    string bagian;
    std::stringstream ss(baris);
    while (std::getline(ss, bagian, ',')) kolom.push_back(bagian);
    kolom.resize(std::max<size_t>(kolom.size(), 6)); // cegah indeks di luar batas
    return kolom;
}

// Membaca CSV. Berkas yang belum dibuat dianggap kosong.
static bool bacaData(const string& nama, vector<string>& hasil) {
    hasil.clear();
    string path = folderData + "/" + nama;
    std::error_code ec;
    bool ada = fs::exists(path, ec);
    if (ec) return false;
    if (!ada) return true;
    if (!fs::is_regular_file(path, ec) || ec) return false;

    std::ifstream f(path);
    if (!f) return false;
    string baris;
    while (std::getline(f, baris)) {
        if (!baris.empty() && baris.back() == '\r') baris.pop_back();
        if (!baris.empty()) hasil.push_back(baris);
    }
    return f.eof() && !f.bad();
}

vector<string> bacaBerkas(const string& nama) {
    vector<string> hasil;
    if (!bacaData(nama, hasil)) hasil.clear();
    return hasil;
}

struct PerubahanBerkas {
    string nama;
    vector<string> baris;
};

// Tulis semua perubahan ke .tmp dan buat cadangan sebelum mengganti CSV asli.
// Jika salah satu penggantian gagal, kembalikan berkas yang sudah diganti.
static bool simpanSekaligus(const vector<PerubahanBerkas>& perubahan) {
    std::error_code ec;
    fs::create_directories(folderData, ec);
    if (ec) return false;

    vector<string> daftarPath;
    vector<bool> adaLama;

    auto bersihkan = [&]() {
        for (const string& path : daftarPath) {
            std::error_code abaikan;
            fs::remove(path + ".tmp", abaikan);
        }
    };

    // Tahap 1: siapkan seluruh berkas sementara dan cadangan.
    for (const auto& p : perubahan) {
        string path = folderData + "/" + p.nama;
        bool ada = fs::exists(path, ec);
        if (ec || (ada && !fs::is_regular_file(path, ec))) {
            bersihkan();
            return false;
        }
        bool adaTemp = fs::exists(path + ".tmp", ec);
        if (ec || adaTemp) {
            bersihkan();
            return false;
        }
        daftarPath.push_back(path);
        adaLama.push_back(ada);
        std::ofstream f(path + ".tmp");
        for (const string& b : p.baris) f << b << '\n';
        f.close();
        if (f.fail()) {
            bersihkan();
            return false;
        }
        if (ada) {
            fs::copy_file(path, path + ".bak", fs::copy_options::overwrite_existing, ec);
            if (ec) {
                bersihkan();
                return false;
            }
        }
    }

    // Tahap 2: ganti CSV asli setelah semua berkas siap.
    for (size_t i = 0; i < daftarPath.size(); i++) {
        fs::rename(daftarPath[i] + ".tmp", daftarPath[i], ec);
        if (ec) {
            for (size_t j = 0; j < i; j++) {
                std::error_code kesalahan;
                if (adaLama[j])
                    fs::copy_file(daftarPath[j] + ".bak", daftarPath[j],
                                  fs::copy_options::overwrite_existing, kesalahan);
                else
                    fs::remove(daftarPath[j], kesalahan);
                // Jika pemulihan pun gagal, cadangan .bak masih tersedia.
            }
            bersihkan();
            return false;
        }
    }
    return true;
}

bool simpanBerkas(const string& nama, const vector<string>& baris) {
    return simpanSekaligus({{nama, baris}});
}

// Teks tidak boleh kosong, hanya spasi, atau merusak format CSV.
bool teksValid(const string& teks) {
    return !rapikan(teks).empty() && teks.find_first_of(",\n\r") == string::npos;
}

// Memeriksa format YYYY-MM-DD beserta jumlah hari dan tahun kabisat.
static bool tanggalValid(const string& tgl) {
    if (tgl.size() != 10 || tgl[4] != '-' || tgl[7] != '-') return false;
    for (size_t i = 0; i < tgl.size(); i++) {
        if (i != 4 && i != 7 && (tgl[i] < '0' || tgl[i] > '9')) return false;
    }
    int tahun = std::stoi(tgl.substr(0, 4));
    int bulan = std::stoi(tgl.substr(5, 2));
    int hari = std::stoi(tgl.substr(8, 2));
    if (tahun < 1 || bulan < 1 || bulan > 12 || hari < 1) return false;
    int jumlahHari[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool kabisat = tahun % 400 == 0 || (tahun % 4 == 0 && tahun % 100 != 0);
    if (bulan == 2 && kabisat) jumlahHari[1] = 29;
    return hari <= jumlahHari[bulan - 1];
}

bool tambahBaris(const string& nama, const string& baris) {
    vector<string> v;
    if (!bacaData(nama, v)) return false;
    v.push_back(baris);
    return simpanBerkas(nama, v);
}

string buatIdBerikutnya(const string& namaBerkas, char hurufAwal) {
    vector<string> v;
    if (!bacaData(namaBerkas, v)) return "";
    int maks = 0;
    for (const auto& b : v) {
        string id = pecah(b)[0];
        if (id.size() < 2 || id[0] != hurufAwal) continue;
        string angka = id.substr(1);
        if (angka.find_first_not_of("0123456789") != string::npos) continue;
        try {
            maks = std::max(maks, std::stoi(angka));
        } catch (const std::out_of_range&) {
            return ""; // Angka ID terlalu besar.
        }
    }
    if (maks == std::numeric_limits<int>::max()) return "";
    char out[16];
    snprintf(out, sizeof out, "%c%03d", hurufAwal, maks + 1);
    return out;
}

vector<string> cariBaris(const string& namaBerkas, const vector<string>& kunci) {
    for (const auto& b : bacaBerkas(namaBerkas)) {
        auto k = pecah(b);
        if (!kunci.empty() && kunci.size() <= k.size() &&
            std::equal(kunci.begin(), kunci.end(), k.begin())) return k;
    }
    return vector<string>(6);
}

// Siapkan perubahan di memori agar dapat disimpan bersama CSV lain.
static bool siapkanGanti(const string& nama, const vector<string>& kunci,
                         const string& barisBaru, vector<string>& hasil) {
    vector<string> lama;
    if (kunci.empty() || !bacaData(nama, lama)) return false;
    hasil.clear();
    for (const auto& b : lama) {
        auto k = pecah(b);
        if (kunci.size() > k.size() || !std::equal(kunci.begin(), kunci.end(), k.begin()))
            hasil.push_back(b);
    }
    if (!barisBaru.empty()) hasil.push_back(barisBaru);
    return true;
}

bool gantiBaris(const string& nama, const vector<string>& kunci, const string& barisBaru) {
    vector<string> hasil;
    return siapkanGanti(nama, kunci, barisBaru, hasil) && simpanBerkas(nama, hasil);
}

string idBarisTerakhir(const string& namaBerkas) {
    auto v = bacaBerkas(namaBerkas);
    if (v.empty()) return "";
    return pecah(v.back())[0];
}

string ambilSandi(const string& akun) {
    // Jika CSV gagal dibaca, jangan gunakan sandi bawaan.
    vector<string> v;
    if (!teksValid(akun) || !bacaData("akun.csv", v)) return "";
    for (const string& b : v) {
        auto k = pecah(b);
        if (k[0] == akun) return k[1].empty() ? SANDI_BAWAAN : k[1];
    }
    // Keberadaan akun harus diperiksa oleh halaman login.
    return SANDI_BAWAAN;
}

bool simpanSandi(const string& akun, const string& sandi) {
    if (!teksValid(akun) || !teksValid(sandi)) return false;
    return gantiBaris("akun.csv", {akun}, akun + "," + sandi);
}

static string gabung(const Siswa& s) {
    return s.idSiswa + "," + s.namaSiswa + "," + s.kelas + "," + s.namaOrangTua + "," + s.noTelepon;
}

static bool sahSiswa(const Siswa& s) {
    return teksValid(s.idSiswa) && teksValid(s.namaSiswa) && teksValid(s.kelas)
        && teksValid(s.namaOrangTua) && teksValid(s.noTelepon);
}

vector<Siswa> cariSiswa(string kunci) {
    kunci = keHurufKecil(kunci);
    vector<Siswa> hasil;
    for (const auto& b : bacaBerkas("siswa.csv")) {
        auto k = pecah(b);
        if (keHurufKecil(k[0] + " " + k[1]).find(kunci) != string::npos)
            hasil.push_back({k[0], k[1], normalisasiKelas(k[2]), k[3], k[4]});
    }
    return hasil;
}

bool cekIdSiswa(string id) {
    for (const auto& b : bacaBerkas("siswa.csv"))
        if (pecah(b)[0] == id) return true;
    return false;
}

bool tambahSiswa(Siswa s) {
    if (!sahSiswa(s)) return false;
    s.idSiswa = rapikan(s.idSiswa);
    s.kelas = normalisasiKelas(s.kelas);
    if (!teksValid(s.kelas)) return false;

    vector<string> v;
    if (!bacaData("siswa.csv", v)) return false;
    for (const auto& b : v) {
        if (keHurufKecil(rapikan(pecah(b)[0])) == keHurufKecil(s.idSiswa)) return false;
    }
    v.push_back(gabung(s));
    return simpanBerkas("siswa.csv", v);
}

bool ubahSiswa(string id, Siswa baru) {
    baru.idSiswa = id;
    if (!sahSiswa(baru)) return false;
    baru.kelas = normalisasiKelas(baru.kelas);
    if (!teksValid(baru.kelas) || !cekIdSiswa(id)) return false;
    vector<string> v;
    if (!bacaData("siswa.csv", v)) return false;
    for (auto& b : v)
        if (pecah(b)[0] == id) b = gabung(baru);
    return simpanBerkas("siswa.csv", v);
}

// Siapkan penghapusan di memori dulu, tanpa langsung mengubah CSV.
static bool siapkanHapus(vector<PerubahanBerkas>& perubahan,
                         const string& nama, int kolomKe, const string& id) {
    vector<string> v;
    if (!bacaData(nama, v)) return false;
    v.erase(std::remove_if(v.begin(), v.end(), [&](const string& b) {
        return pecah(b)[kolomKe] == id;
    }), v.end());
    perubahan.push_back({nama, v});
    return true;
}

bool hapusSiswa(string id) {
    if (!cekIdSiswa(id)) return false;
    vector<string> izin, detail;
    if (!bacaData("izin.csv", izin) || !bacaData("izin_detail.csv", detail)) return false;
    // Hapus juga detail izin agar tidak tertaut ke ID lama yang dipakai ulang.
    for (const string& b : izin) {
        auto k = pecah(b);
        if (k[1] != id) continue;
        detail.erase(std::remove_if(detail.begin(), detail.end(), [&](const string& d) {
            return pecah(d)[0] == k[0];
        }), detail.end());
    }

    vector<PerubahanBerkas> perubahan = {{"izin_detail.csv", detail}};
    if (!siapkanHapus(perubahan, "siswa.csv", 0, id)
        || !siapkanHapus(perubahan, "absensi.csv", 1, id)
        || !siapkanHapus(perubahan, "izin.csv", 1, id)
        || !siapkanHapus(perubahan, "konfirmasi.csv", 2, id)
        || !siapkanHapus(perubahan, "akun.csv", 0, id)
        || !siapkanHapus(perubahan, "pesan.csv", 0, id)
        || !siapkanHapus(perubahan, "ket.csv", 0, id)) return false;
    return simpanSekaligus(perubahan);
}

// Siapkan absensi di memori supaya bisa disimpan bersama data izin.
static bool siapkanAbsensi(vector<string>& v, const string& id,
                           const string& tgl, const string& status) {
    if (!cekIdSiswa(id) || !tanggalValid(tgl)
        || (status != "Hadir" && status != "Sakit" && status != "Izin" && status != "Alpa"))
        return false;
    if (!bacaData("absensi.csv", v)) return false;
    for (auto& b : v) {
        auto k = pecah(b);
        if (k[1] == id && k[2] == tgl) {
            b = k[0] + "," + id + "," + tgl + "," + status;
            return true;
        }
    }
    string idBaru = buatIdBerikutnya("absensi.csv", 'A');
    if (idBaru.empty()) return false;
    v.push_back(idBaru + "," + id + "," + tgl + "," + status);
    return true;
}

bool catatAbsensi(string id, string tgl, string status) {
    vector<string> v;
    return siapkanAbsensi(v, id, tgl, status) && simpanBerkas("absensi.csv", v);
}

// Simpan status dan keterangan sekaligus dari halaman absensi.
bool catatAbsensi(string id, string tgl, string status, string keterangan) {
    if (status == "Hadir") keterangan.clear();
    if (!keterangan.empty() && !teksValid(keterangan)) return false;
    vector<string> absensi, ket;
    if (!siapkanAbsensi(absensi, id, tgl, status)) return false;
    string baris = keterangan.empty() ? "" : id + "," + tgl + "," + keterangan;
    if (!siapkanGanti("ket.csv", {id, tgl}, baris, ket)) return false;
    return simpanSekaligus({{"absensi.csv", absensi}, {"ket.csv", ket}});
}

int hitungKehadiran(string id, string status) {
    int jumlah = 0;
    for (const auto& b : bacaBerkas("absensi.csv")) {
        auto k = pecah(b);
        jumlah += (k[1] == id && k[3] == status);
    }
    return jumlah;
}

bool ajukanIzin(string id, string tgl, string alasan, string jenis, string bukti) {
    if (!cekIdSiswa(id) || !tanggalValid(tgl) || !teksValid(alasan)) return false;
    if (!jenis.empty() && jenis != "Sakit" && jenis != "Keperluan keluarga" && jenis != "Lainnya")
        return false;
    if (!bukti.empty() && (!teksValid(bukti) || bukti.find_first_of("/\\:") != string::npos
        || bukti == "." || bukti == ".." || jenis.empty())) return false;
    vector<string> v;
    if (!bacaData("izin.csv", v)) return false;
    for (const string& b : v) {
        auto k = pecah(b);
        // Izin yang ditolak boleh diajukan kembali.
        if (k[1] == id && k[2] == tgl && (k[4] == "Menunggu" || k[4] == "Disetujui"))
            return false;
    }
    string idBaru = buatIdBerikutnya("izin.csv", 'I');
    if (idBaru.empty()) return false;
    v.push_back(idBaru + "," + id + "," + tgl + "," + alasan + ",Menunggu");
    if (jenis.empty()) return simpanBerkas("izin.csv", v);
    vector<string> detail;
    if (!siapkanGanti("izin_detail.csv", {idBaru}, idBaru + "," + jenis + "," + bukti, detail))
        return false;
    return simpanSekaligus({{"izin.csv", v}, {"izin_detail.csv", detail}});
}

bool prosesPersetujuanIzin(string idIzin, string status) {
    if (status != "Disetujui" && status != "Ditolak") return false;
    vector<string> v;
    if (!bacaData("izin.csv", v)) return false;
    for (auto& b : v) {
        auto k = pecah(b);
        if (k[0] != idIzin || k[4] != "Menunggu") continue;
        b = k[0] + "," + k[1] + "," + k[2] + "," + k[3] + "," + status;
        if (status == "Ditolak") return simpanBerkas("izin.csv", v);

        vector<string> absensi, ket, detail;
        if (!bacaData("izin_detail.csv", detail)) return false;
        string statusAbsen = "Izin";
        for (const string& d : detail) {
            auto kolom = pecah(d);
            if (kolom[0] == idIzin && kolom[1] == "Sakit") statusAbsen = "Sakit";
        }
        if (!siapkanAbsensi(absensi, k[1], k[2], statusAbsen)) return false;
        if (!siapkanGanti("ket.csv", {k[1], k[2]}, k[1] + "," + k[2] + "," + k[3], ket))
            return false;
        return simpanSekaligus({{"izin.csv", v}, {"absensi.csv", absensi}, {"ket.csv", ket}});
    }
    return false;
}

// Tulis data utama dan kelas dalam satu proses penyimpanan.
static bool simpanDataKelas(const string& nama, const string& namaKelas,
                            const string& id, const string& baris, const string& kelas) {
    if (id.empty()) return false;
    if (kelas.empty()) return tambahBaris(nama, baris);
    string k = normalisasiKelas(kelas);
    if (!teksValid(k)) return false;
    vector<string> data, dataKelas;
    if (!bacaData(nama, data) || !siapkanGanti(namaKelas, {id}, id + "," + k, dataKelas))
        return false;
    data.push_back(baris);
    return simpanSekaligus({{nama, data}, {namaKelas, dataKelas}});
}

bool tambahTugas(string mp, string deskripsi, string tenggat, string kelas) {
    string tanggal = hariIni();
    if (!tanggalValid(tanggal) || !teksValid(mp) || !teksValid(deskripsi)
        || !tanggalValid(tenggat) || tenggat < tanggal)
        return false;
    string id = buatIdBerikutnya("tugas.csv", 'T');
    return simpanDataKelas("tugas.csv", "tugas_kelas.csv", id,
                          id + "," + mp + "," + deskripsi + "," + tanggal + "," + tenggat, kelas);
}

bool hapusTugas(string id) {
    if (!teksValid(id) || cariBaris("tugas.csv", {id})[0].empty()) return false;
    vector<PerubahanBerkas> perubahan;
    return siapkanHapus(perubahan, "tugas.csv", 0, id)
        && siapkanHapus(perubahan, "tugas_kelas.csv", 0, id)
        && simpanSekaligus(perubahan);
}

void urutkanTugas(vector<Tugas>& daftar) {
    std::sort(daftar.begin(), daftar.end(), [](const Tugas& a, const Tugas& b) {
        return a.tenggatWaktu != b.tenggatWaktu ? a.tenggatWaktu < b.tenggatWaktu : a.mataPelajaran < b.mataPelajaran;
    });
}

vector<Tugas> daftarTugas() {
    vector<Tugas> daftar;
    for (const auto& b : bacaBerkas("tugas.csv")) {
        auto k = pecah(b);
        daftar.push_back({k[0], k[1], k[2], k[3], k[4]});
    }
    urutkanTugas(daftar);
    return daftar;
}

bool buatPengumuman(string judul, string isi, string prioritas, string kelas) {
    if (!teksValid(judul) || !teksValid(isi)
        || (prioritas != "Penting" && prioritas != "Sedang" && prioritas != "Biasa")) return false;
    string id = buatIdBerikutnya("pengumuman.csv", 'P');
    string tanggal = hariIni();
    return tanggalValid(tanggal) &&
        simpanDataKelas("pengumuman.csv", "info_kelas.csv", id,
                       id + "," + judul + "," + isi + "," + tanggal + "," + prioritas, kelas);
}

bool hapusPengumuman(string id) {
    if (!teksValid(id) || cariBaris("pengumuman.csv", {id})[0].empty()) return false;
    vector<PerubahanBerkas> perubahan;
    return siapkanHapus(perubahan, "pengumuman.csv", 0, id)
        && siapkanHapus(perubahan, "info_kelas.csv", 0, id)
        && siapkanHapus(perubahan, "konfirmasi.csv", 1, id)
        && simpanSekaligus(perubahan);
}

void urutkanPengumuman(vector<Pengumuman>& daftar) {
    auto peringkat = [](const string& p) { return p == "Penting" ? 0 : p == "Sedang" ? 1 : 2; };
    std::sort(daftar.begin(), daftar.end(), [&](const Pengumuman& a, const Pengumuman& b) {
        return peringkat(a.prioritas) != peringkat(b.prioritas)
            ? peringkat(a.prioritas) < peringkat(b.prioritas)
            : a.tanggal > b.tanggal;
    });
}

vector<Pengumuman> daftarPengumuman() {
    vector<Pengumuman> daftar;
    for (const auto& b : bacaBerkas("pengumuman.csv")) {
        auto k = pecah(b);
        daftar.push_back({k[0], k[1], k[2], k[3], k[4]});
    }
    urutkanPengumuman(daftar);
    return daftar;
}

bool sudahMembaca(string idPengumuman, string idSiswa) {
    for (const auto& b : bacaBerkas("konfirmasi.csv")) {
        auto k = pecah(b);
        if (k[1] == idPengumuman && k[2] == idSiswa && k[3] == "1") return true;
    }
    return false;
}

bool konfirmasiBaca(string idPengumuman, string idSiswa) {
    if (!teksValid(idPengumuman) || !cekIdSiswa(idSiswa)
        || cariBaris("pengumuman.csv", {idPengumuman})[0].empty()) return false;
    if (sudahMembaca(idPengumuman, idSiswa)) return true;
    vector<string> v;
    if (!bacaData("konfirmasi.csv", v)) return false;
    string id = buatIdBerikutnya("konfirmasi.csv", 'K');
    if (id.empty()) return false;
    v.erase(std::remove_if(v.begin(), v.end(), [&](const string& b) {
        auto k = pecah(b);
        return k[1] == idPengumuman && k[2] == idSiswa;
    }), v.end());
    string waktuBaca = waktu("%Y-%m-%d %H:%M");
    if (waktuBaca.empty()) return false;
    v.push_back(id + "," + idPengumuman + "," + idSiswa + ",1," + waktuBaca);
    return simpanBerkas("konfirmasi.csv", v);
}

int hitungStatusBaca(string idPengumuman) {
    int jumlah = 0;
    for (const auto& b : bacaBerkas("konfirmasi.csv")) {
        auto k = pecah(b);
        jumlah += (k[1] == idPengumuman && k[3] == "1");
    }
    return jumlah;
}

string normalisasiKelas(string kelas) {
    kelas = rapikan(kelas);
    for (char& c : kelas) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    if (kelas == "KELAS") return "";
    if (kelas.size() > 5 && kelas.substr(0, 5) == "KELAS"
        && std::isspace(static_cast<unsigned char>(kelas[5])))
        kelas = rapikan(kelas.substr(6));
    return kelas;
}

vector<Guru> daftarGuru() {
    vector<Guru> daftar;
    for (const auto& b : bacaBerkas("guru.csv")) {
        auto k = pecah(b);
        if (!k[0].empty()) daftar.push_back({k[0], k[1], k[2]});
    }
    return daftar;
}

Guru ambilGuru(string username) {
    string target = keHurufKecil(rapikan(username));
    for (const Guru& g : daftarGuru())
        if (keHurufKecil(rapikan(g.username)) == target) return g;
    return Guru{};
}

string waliKelasDari(string kelas) {
    string target = normalisasiKelas(kelas);
    if (target.empty()) return "";
    for (const Guru& g : daftarGuru())
        if (normalisasiKelas(g.kelas) == target) return g.username;
    return "";
}

bool ubahProfilGuru(string username, string namaBaru, string kelasBaru) {
    string userKecil = keHurufKecil(rapikan(username));
    namaBaru = rapikan(namaBaru);
    kelasBaru = normalisasiKelas(kelasBaru);
    if (!teksValid(userKecil) || !teksValid(namaBaru) || !teksValid(kelasBaru)) return false;

    string pemegang = waliKelasDari(kelasBaru);
    if (!pemegang.empty() && keHurufKecil(rapikan(pemegang)) != userKecil) return false;

    vector<string> v;
    if (!bacaData("guru.csv", v)) return false;
    for (auto& b : v) {
        auto k = pecah(b);
        if (keHurufKecil(rapikan(k[0])) == userKecil) {
            b = k[0] + "," + namaBaru + "," + kelasBaru;
            return simpanBerkas("guru.csv", v);
        }
    }
    return false;
}
