#pragma once
#include <QtWidgets>
#include <functional>
#include <map>
#include "logic.h"
#include "ui/theme.h"

class Jendela : public QMainWindow {
    bool guru = true;
    string idSiswa = "S001";
    string kelas = "3B";
    string nama = "Bu Sari";
    string user = "bu.sari";

    Warna warna = pilihWarna(false);
    bool gelap = false;
    bool loginGuru = true;
    string subProfil = "akun";
    bool editProfil = false;
    string filterRekap = "Semua";
    QDate tanggalAbsensi = QDate(2026, 12, 4);
    QString kataCari;
    std::map<string, string> tmpAbsen;
    std::map<string, string> tmpKet;

    QListWidget* nav = nullptr;
    QWidget* isi = nullptr;
    QVBoxLayout* layout = nullptr;

    vector<Siswa> siswaDiKelas();
    Siswa ambilSiswa(const string& id);
    vector<Tugas> tugasDiKelas();
    vector<Pengumuman> pengumumanDiKelas();
    vector<vector<string>> barisKelasIni(const string& namaBerkas);
    std::map<string, string> statusTersimpanPada(const string& tanggal);
    string statusAktif(const string& idSiswa, std::map<string, string>& tersimpan);
    string keteranganAktif(const string& idSiswa, const string& tanggal);

    void terapkanTema();
    QPixmap muatLogo(int tinggi);
    QLabel* buatLabel(const QString& teks, const char* namaGaya = "");
    QVBoxLayout* header(const QString& judul, const QString& keterangan);
    QFrame* buatKartu(QVBoxLayout** isi, const char* namaGaya = "kartu");
    QLabel* labelStatus(const QString& teks, const QString& jenis);
    QString warnaStatus(const string& status);
    QLabel* buatAvatar(const QString& huruf, int ukuran, const char* namaGaya);
    QFrame* kartuAngka(const QString& label, const QString& nilai, const QString& warnaAngka, int persen = -1);
    QFrame* barisInfo(const QString& judul, const QString& keterangan, const vector<QWidget*>& sisiKanan);
    QPushButton* tombol(const QString& teks, std::function<void()> aksi, const char* namaGaya = "");
    QDateEdit* tglEdit(const QDate& awal = QDate::currentDate());
    QTableWidget* tabel(const QStringList& judulKolom, int jumlahBaris);
    void muatUlang();
    void cekSimpan(bool berhasil, const QString& pesanSukses = "Perubahan berhasil disimpan.");
    void peringatan(const QString& pesan);
    void keluar();

    bool dialogForm(const QString& judul, const vector<std::pair<QString, QWidget*>>& isian);
    void dialogFormSiswa(const string& idYangDiubah);
    void dialogAturSandi(const string& idSiswa, const string& namaSiswa);
    void dialogAjukanIzin();
    void dialogTambahTugas();
    void dialogBuatPengumuman();

    void tambahKartuKehadiran(const string& idSiswa);
    void tambahTugasDanPengumumanTerbaru();
    void tampilkanRingkasanSiswa(const string& idSiswa);
    QWidget* buatDaftarIzin(const vector<vector<string>>& daftar);

    void halBeranda();
    void halSiswa();
    void simpanAbsensi(const string& tanggal);
    void halAbsensi();
    void halKehadiran();
    void halIzin();
    void halTugas();
    void tambahStatusBaca(QVBoxLayout* isiKartu, const Pengumuman& p, const vector<Siswa>& daftarSiswa);
    void halPengumuman();
    void halRingkasan();

    QFrame* buatDaftarKontak();
    QHBoxLayout* buatGelembung(const vector<string>& pesan);
    void kirimPesan(QLineEdit* inputPesan);
    QFrame* buatRuangObrolan();
    void halPesan();

    QFrame* buatBarisProfil(const QString& label, const QString& nilai);
    void profilAkun(QVBoxLayout* isi);
    QLineEdit* buatInputSandi(const QString& petunjuk);
    void profilSandi(QVBoxLayout* isi);
    QFrame* buatKartuTema(const QString& judul, const QString& keterangan, bool untukGelap);
    void profilTema(QVBoxLayout* isi);
    void profilTentang(QVBoxLayout* isi);
    void halProfil();

    QStringList daftarMenu();
    void tampilkanHalaman(int nomorMenu);
    void masukDashboard(bool guru, const string& idSiswa, const string& kelas, const string& nama, const string& username = "");
    void prosesLoginGuru(const string& username, const string& sandi);
    void prosesLoginWali(const string& idSiswa, const string& sandi);
    QFrame* buatPanelHero();

public:
    Jendela();
    void tampilkanLogin();
};
