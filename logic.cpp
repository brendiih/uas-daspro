#include "logic.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>

string folderData = "data";

static string waktu(const char* format) {
    char buffer[24];
    time_t sekarang = time(nullptr);
    strftime(buffer, sizeof buffer, format, localtime(&sekarang));
    return buffer;
}

string hariIni() { return waktu("%Y-%m-%d"); }

vector<string> pecah(const string& baris) {
    vector<string> kolom;
    string bagian;
    std::stringstream ss(baris);
    while (std::getline(ss, bagian, ',')) kolom.push_back(bagian);
    kolom.resize(std::max<size_t>(kolom.size(), 6)); // cegah indeks di luar batas
    return kolom;
}

vector<string> bacaBerkas(const string& nama) {
    std::ifstream f(folderData + "/" + nama);
    vector<string> barisList;
    string baris;
    while (std::getline(f, baris)) {
        if (!baris.empty() && baris.back() == '\r') baris.pop_back();
        if (!baris.empty()) barisList.push_back(baris);
    }
    return barisList;
}

bool simpanBerkas(const string& nama, const vector<string>& baris) {
    string path = folderData + "/" + nama;
    std::ifstream lama(path, std::ios::binary);
    if (lama) {
        std::ofstream cadangan(path + ".bak", std::ios::binary);
        cadangan << lama.rdbuf();
    }
    lama.close();
    std::ofstream f(path);
    for (const auto& b : baris) f << b << '\n';
    f.close();
    return !f.fail();
}

// teks bebas tidak boleh kosong atau mengandung koma/baris baru
bool teksValid(const string& teks) {
    return !teks.empty() && teks.find_first_of(",\n\r") == string::npos;
}

static bool tambahBaris(const string& nama, const string& baris) {
    auto v = bacaBerkas(nama);
    v.push_back(baris);
    return simpanBerkas(nama, v);
}

string buatIdBerikutnya(const string& namaBerkas, char hurufAwal) {
    int maks = 0;
    for (const auto& b : bacaBerkas(namaBerkas)) {
        string id = pecah(b)[0];
        if (id.size() > 1) maks = std::max(maks, atoi(id.c_str() + 1));
    }
    char out[16];
    snprintf(out, sizeof out, "%c%03d", hurufAwal, maks + 1);
    return out;
}

vector<string> cariBaris(const string& namaBerkas, const vector<string>& kunci) {
    for (const auto& b : bacaBerkas(namaBerkas)) {
        auto k = pecah(b);
        if (std::equal(kunci.begin(), kunci.end(), k.begin())) return k;
    }
    return vector<string>(6);
}

bool gantiBaris(const string& namaBerkas, const vector<string>& kunci, const string& barisBaru) {
    vector<string> hasil;
    for (const auto& b : bacaBerkas(namaBerkas)) {
        auto k = pecah(b);
        if (!std::equal(kunci.begin(), kunci.end(), k.begin())) hasil.push_back(b);
    }
    if (!barisBaru.empty()) hasil.push_back(barisBaru);
    return simpanBerkas(namaBerkas, hasil);
}

string idBarisTerakhir(const string& namaBerkas) {
    auto v = bacaBerkas(namaBerkas);
    if (v.empty()) return "";
    return pecah(v.back())[0];
}

string ambilSandi(const string& akun) {
    auto p = cariBaris("akun.csv", {akun})[1];
    return p.empty() ? SANDI_BAWAAN : p;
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
    auto kecil = [](string s) {
        for (auto& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        return s;
    };
    vector<Siswa> hasil;
    for (const auto& b : bacaBerkas("siswa.csv")) {
        auto k = pecah(b);
        if (kecil(k[0] + " " + k[1]).find(kecil(kunci)) != string::npos)
            hasil.push_back({k[0], k[1], k[2], k[3], k[4]});
    }
    return hasil;
}

bool cekIdSiswa(string id) {
    for (const auto& b : bacaBerkas("siswa.csv"))
        if (pecah(b)[0] == id) return true;
    return false;
}

bool tambahSiswa(Siswa s) {
    return sahSiswa(s) && !cekIdSiswa(s.idSiswa) && tambahBaris("siswa.csv", gabung(s));
}

bool ubahSiswa(string id, Siswa baru) {
    baru.idSiswa = id;
    if (!sahSiswa(baru) || !cekIdSiswa(id)) return false;
    auto v = bacaBerkas("siswa.csv");
    for (auto& b : v)
        if (pecah(b)[0] == id) b = gabung(baru);
    return simpanBerkas("siswa.csv", v);
}

static bool buang(const string& nama, int kolomKe, const string& id) {
    auto v = bacaBerkas(nama);
    v.erase(std::remove_if(v.begin(), v.end(), [&](const string& b) {
        return pecah(b)[kolomKe] == id;
    }), v.end());
    return simpanBerkas(nama, v);
}

bool hapusSiswa(string id) {
    return cekIdSiswa(id)
        && buang("siswa.csv", 0, id)
        && buang("absensi.csv", 1, id)
        && buang("izin.csv", 1, id)
        && buang("konfirmasi.csv", 2, id)
        && buang("akun.csv", 0, id)
        && buang("pesan.csv", 0, id);
}

bool catatAbsensi(string id, string tgl, string status) {
    if (!cekIdSiswa(id) || !teksValid(tgl) || (status != "Hadir" && status != "Sakit" && status != "Izin" && status != "Alpa"))
        return false;
    auto v = bacaBerkas("absensi.csv");
    for (auto& b : v) {
        auto k = pecah(b);
        if (k[1] == id && k[2] == tgl) {
            b = k[0] + "," + id + "," + tgl + "," + status;
            return simpanBerkas("absensi.csv", v);
        }
    }
    return tambahBaris("absensi.csv", buatIdBerikutnya("absensi.csv", 'A') + "," + id + "," + tgl + "," + status);
}

int hitungKehadiran(string id, string status) {
    int jumlah = 0;
    for (const auto& b : bacaBerkas("absensi.csv")) {
        auto k = pecah(b);
        jumlah += (k[1] == id && k[3] == status);
    }
    return jumlah;
}

bool ajukanIzin(string id, string tgl, string alasan) {
    return cekIdSiswa(id) && teksValid(tgl) && teksValid(alasan)
        && tambahBaris("izin.csv", buatIdBerikutnya("izin.csv", 'I') + "," + id + "," + tgl + "," + alasan + ",Menunggu");
}

bool prosesPersetujuanIzin(string idIzin, string status) {
    if (status != "Disetujui" && status != "Ditolak") return false;
    auto v = bacaBerkas("izin.csv");
    for (auto& b : v) {
        auto k = pecah(b);
        if (k[0] != idIzin || k[4] != "Menunggu") continue;
        b = k[0] + "," + k[1] + "," + k[2] + "," + k[3] + "," + status;
        if (!simpanBerkas("izin.csv", v)) return false;
        if (status == "Disetujui") catatAbsensi(k[1], k[2], "Izin");
        return true;
    }
    return false;
}

bool tambahTugas(string mp, string deskripsi, string tenggat) {
    return teksValid(mp) && teksValid(deskripsi) && teksValid(tenggat) && tenggat >= hariIni()
        && tambahBaris("tugas.csv", buatIdBerikutnya("tugas.csv", 'T') + "," + mp + "," + deskripsi + "," + hariIni() + "," + tenggat);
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

bool buatPengumuman(string judul, string isi, string prioritas) {
    return teksValid(judul) && teksValid(isi) && (prioritas == "Penting" || prioritas == "Sedang" || prioritas == "Biasa")
        && tambahBaris("pengumuman.csv", buatIdBerikutnya("pengumuman.csv", 'P') + "," + judul + "," + isi + "," + hariIni() + "," + prioritas);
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
    if (!cekIdSiswa(idSiswa)) return false;
    if (sudahMembaca(idPengumuman, idSiswa)) return true;
    auto v = bacaBerkas("konfirmasi.csv");
    string id = buatIdBerikutnya("konfirmasi.csv", 'K');
    v.erase(std::remove_if(v.begin(), v.end(), [&](const string& b) {
        auto k = pecah(b);
        return k[1] == idPengumuman && k[2] == idSiswa;
    }), v.end());
    v.push_back(id + "," + idPengumuman + "," + idSiswa + ",1," + waktu("%Y-%m-%d %H:%M"));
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
