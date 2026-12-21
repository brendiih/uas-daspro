// logic.h - daftar fungsi lapisan logika easyClass.
// Lapisan ini tidak tahu apa-apa tentang Qt; hanya membaca dan menulis berkas CSV.
#pragma once
#include <vector>
#include "models.h"
using std::vector;

// Sandi awal untuk akun yang belum punya sandi sendiri.
// GUI harus memeriksa bahwa akun terdaftar sebelum memeriksa sandi.
const char* const SANDI_BAWAAN = "12345678";

// Folder tempat semua berkas CSV disimpan (diisi oleh main atau oleh tes).
extern string folderData;

// ---- Waktu, berkas, dan alat bantu umum ----
string hariIni();                                                  // "2026-12-19"
vector<string> pecah(const string& baris);                         // "a,b,c" -> {"a","b","c",...}
vector<string> bacaBerkas(const string& nama);
bool simpanBerkas(const string& nama, const vector<string>& baris);
bool tambahBaris(const string& nama, const string& baris);
bool teksValid(const string& teks);                                // tidak kosong/spasi saja, tanpa koma/baris baru
string buatIdBerikutnya(const string& namaBerkas, char hurufAwal); // S003, I002, dst.

// ---- Siswa ----
bool tambahSiswa(Siswa s);
bool ubahSiswa(string id, Siswa baru);
bool hapusSiswa(string id);
vector<Siswa> cariSiswa(string kunci);
bool cekIdSiswa(string id);

// ---- Absensi dan izin ----
bool catatAbsensi(string id, string tanggal, string status);
bool catatAbsensi(string id, string tanggal, string status, string keterangan);
int hitungKehadiran(string id, string status);
bool ajukanIzin(string id, string tanggal, string alasan, string jenis = "", string bukti = "");
bool prosesPersetujuanIzin(string idIzin, string status);

// ---- Tugas ----
bool tambahTugas(string mapel, string deskripsi, string tenggat, string kelas = "");
bool hapusTugas(string id);
void urutkanTugas(vector<Tugas>& daftar);
vector<Tugas> daftarTugas();

// ---- Pengumuman ----
bool buatPengumuman(string judul, string isi, string prioritas, string kelas = "");
bool hapusPengumuman(string id);
void urutkanPengumuman(vector<Pengumuman>& daftar);
vector<Pengumuman> daftarPengumuman();
bool konfirmasiBaca(string idPengumuman, string idSiswa);
bool sudahMembaca(string idPengumuman, string idSiswa);
int hitungStatusBaca(string idPengumuman);

// ---- Berkas pendamping (data tambahan di luar CSV inti) ----
// Mencari satu baris yang kolom-kolom awalnya sama dengan "kunci". Tidak ketemu = 6 kolom kosong.
vector<string> cariBaris(const string& namaBerkas, const vector<string>& kunci);
// Membuang baris yang cocok dengan "kunci", lalu menambah barisBaru (jika tidak kosong).
bool gantiBaris(const string& namaBerkas, const vector<string>& kunci, const string& barisBaru);
// ID (kolom pertama) dari baris paling akhir; kosong jika berkas kosong.
string idBarisTerakhir(const string& namaBerkas);

// ---- Akun (akun.csv: akun,sandi) ----
string ambilSandi(const string& akun);
bool simpanSandi(const string& akun, const string& sandi);

// ---- Guru / Wali Kelas (guru.csv: username,nama,kelas) ----
string normalisasiKelas(string kelas);              // rapikan spasi & huruf besar ("3a" -> "3A")
vector<Guru> daftarGuru();
Guru ambilGuru(string username);
string waliKelasDari(string kelas);                 // username pemegang kelas, "" jika belum ada
bool ubahProfilGuru(string username, string namaBaru, string kelasBaru);
