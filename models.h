// models.h - bentuk data easyClass.
// Satu struct = satu jenis baris di berkas CSV.
// Nama struct dan nama field SENGAJA tidak diubah supaya tetap sesuai proposal.
#pragma once
#include <string>
using std::string;

struct Siswa {              // siswa.csv
    string idSiswa;
    string namaSiswa;
    string kelas;
    string namaOrangTua;
    string noTelepon;
};

struct Absensi {            // absensi.csv
    string idAbsensi;
    string idSiswa;
    string tanggal;
    string status;          // Hadir, Sakit, Izin, atau Alpa
};

struct Izin {               // izin.csv
    string idIzin;
    string idSiswa;
    string tanggal;
    string alasan;
    string status;          // Menunggu, Disetujui, atau Ditolak
};

struct Tugas {              // tugas.csv
    string idTugas;
    string mataPelajaran;
    string deskripsi;
    string tanggalDibuat;
    string tenggatWaktu;
};

struct Pengumuman {         // pengumuman.csv
    string idPengumuman;
    string judul;
    string isiPengumuman;
    string tanggal;
    string prioritas;       // Penting, Sedang, atau Biasa
};

struct KonfirmasiBaca {     // konfirmasi.csv
    string idKonfirmasi;
    string idPengumuman;
    string idSiswa;
    bool statusBaca;
    string waktuBaca;
};

struct Guru {               // guru.csv
    string username;
    string nama;
    string kelas;
};
