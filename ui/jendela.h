#pragma once
#include <QtWidgets>
#include <functional>
#include <map>
#include "logic.h"
#include "ui/theme.h"

class Jendela : public QMainWindow {
    bool guru = true, gelap = false, loginGuru = true, editProfil = false;
    string idSiswa = "S001", kelas = "3B", nama = "Bu Sari", user = "bu.sari";
    string subProfil = "akun", filterRekap = "Semua";
    Warna warna = pilihWarna(false);
    QDate tanggalAbsensi = QDate(2026, 12, 4);
    QString kataCari;
    std::map<string, string> tmpAbsen, tmpKet;  // pilihan absensi yang belum disimpan
    QListWidget* nav = nullptr;
    QWidget* isi = nullptr;
    QVBoxLayout* layout = nullptr;

    // data per kelas
    vector<Siswa> siswaDiKelas();
    Siswa ambilSiswa(const string& id);
    vector<Tugas> tugasDiKelas(); vector<Pengumuman> pengumumanDiKelas();
    vector<vector<string>> barisKelasIni(const string& namaBerkas);
    std::map<string, string> statusTersimpanPada(const string& tanggal);
    string statusAktif(const string& idSiswa, std::map<string, string>& tersimpan);
    string keteranganAktif(const string& idSiswa, const string& tanggal);

    // pembantu
    void terapkanTema();
    void muatUlang();
    void cekSimpan(bool berhasil, const QString& pesanSukses = "Perubahan berhasil disimpan.");
    void peringatan(const QString& pesan) { QMessageBox::warning(this, "easyClass", pesan); }
    void keluar();
    bool dialogForm(const QString& judul, const vector<std::pair<QString, QWidget*>>& isian);
    void dialogFormSiswa(const string& idYangDiubah);
    void dialogAturSandi(const string& idSiswa, const string& namaSiswa);
    void dialogAjukanIzin(); void dialogTambahTugas(); void dialogBuatPengumuman();
    void tambahKartuKehadiran(const string& idSiswa);
    void ringkasanSiswa(const string& idSiswa);
    QWidget* buatDaftarIzin(const vector<vector<string>>& daftar);
    void tambahStatusBaca(QVBoxLayout* isiKartu, const Pengumuman& p, const vector<Siswa>& daftarSiswa);
    void simpanAbsensi(const string& tanggal);
    void kirimPesan(QLineEdit* inputPesan);
    QFrame* buatDaftarKontak();
    QHBoxLayout* buatGelembung(const vector<string>& pesan);
    QFrame* buatRuangObrolan();
    QFrame* buatKartuTema(const QString& judul, const QString& keterangan, bool untukGelap);

    // halaman
    void halBeranda(); void halSiswa(); void halAbsensi(); void halKehadiran(); void halIzin();
    void halTugas(); void halPengumuman(); void halRingkasan(); void halPesan(); void halProfil();
    void profilAkun(QVBoxLayout* isi); void profilSandi(QVBoxLayout* isi); void profilTema(QVBoxLayout* isi);

    // navigasi dan login
    QStringList daftarMenu();
    void tampilkanHalaman(int nomorMenu);
    void masukDashboard(bool guru, const string& idSiswa, const string& kelas, const string& nama, const string& username = "");
    void prosesLoginGuru(const string& username, const string& sandi);
    void prosesLoginWali(const string& idSiswa, const string& sandi);

public:
    Jendela();
    void tampilkanLogin();
};
