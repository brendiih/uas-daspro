// Komponen kecil yang dipakai bersama oleh semua halaman (dipindahkan dari jendela.cpp).
#pragma once
#include "ui/jendela.h"
#include <algorithm>

// Alat bantu: konversi, tata letak ringkas, komponen kecil
// Semua halaman: konversi teks antara logika (std::string) dan Qt, serta urutan tanggal terbaru.
inline QString keQt(const string& t) { return QString::fromStdString(t); }
inline string keStd(const QString& t) { return t.trimmed().toStdString(); }
inline bool lebihBaru(const vector<string>& a, const vector<string>& b) { return a[2] > b[2]; }
// Beranda, Kehadiran, Izin, Tugas, Pengumuman, Ringkasan: menampilkan tanggal, mis. "1 Des 2026".
inline QString tanggalIndonesia(const string& iso) {
    if (iso.empty() || iso == "-") return "-";
    QDate d = QDate::fromString(keQt(iso.substr(0, 10)), "yyyy-MM-dd");
    if (!d.isValid()) return keQt(iso);
    static const char* bulan[] = {"", "Jan", "Feb", "Mar", "Apr", "Mei", "Jun", "Jul", "Agu", "Sep", "Okt", "Nov", "Des"};
    return QString("%1 %2 %3").arg(d.day()).arg(bulan[d.month()]).arg(d.year());
}

// Satu elemen tata letak: widget, layout (+ bobot), pegas (nullptr), atau jeda(px).
// Semua halaman: alat penyusun tata letak (baris, kolom, grid).
struct Item {
    QWidget* w = nullptr; QLayout* l = nullptr;
    int s = 0, px = 0; bool pegas = false;
    Item(QWidget* w, int s = 0) : w(w), s(s) {}
    Item(QLayout* l, int s = 0) : l(l), s(s) {}
    Item(std::nullptr_t) : pegas(true) {}
};
using Isi = vector<Item>;
inline Item jeda(int px) { Item i(nullptr); i.pegas = false; i.px = px; return i; }
template <class T> static T* tata(const Isi& v, int jarak) {
    T* t = new T;
    if (jarak >= 0) t->setSpacing(jarak);
    for (const Item& i : v) {
        if (i.px) t->addSpacing(i.px);
        else if (i.pegas) t->addStretch();
        else if (i.w) t->addWidget(i.w, i.s);
        else t->addLayout(i.l, i.s);
    }
    return t;
}
inline QHBoxLayout* hbox(const Isi& v, int jarak = -1) { return tata<QHBoxLayout>(v, jarak); }
inline QVBoxLayout* vbox(const Isi& v, int jarak = -1) { return tata<QVBoxLayout>(v, jarak); }
// Grid sederhana: kolom yang sama lebar, item terakhir boleh memenuhi sisa baris.
inline QGridLayout* grid(const Isi& v, int kolom, int jarak = 8) {
    QGridLayout* t = new QGridLayout;
    t->setSpacing(jarak);
    for (int i = 0; i < kolom; i++) t->setColumnStretch(i, 1);
    for (int i = 0; i < (int)v.size(); i++) {
        int span = i == (int)v.size() - 1 ? kolom - i % kolom : 1;
        if (v[i].w) t->addWidget(v[i].w, i / kolom, i % kolom, 1, span);
        else if (v[i].l) t->addLayout(v[i].l, i / kolom, i % kolom, 1, span);
    }
    return t;
}
inline QBoxLayout* susun(const Isi& v, bool vertikal, int jarak = 8) {
    if (vertikal) return vbox(v, jarak);
    return hbox(v, jarak);
}
// Semua halaman: bingkai "kartu" dan "baris" sebagai wadah isi.
inline QFrame* kotak(const char* gaya, QBoxLayout* t, int mx = 16, int my = 12) {
    QFrame* f = new QFrame;
    f->setObjectName(gaya); f->setLayout(t);
    t->setContentsMargins(mx, my, mx, my);
    return f;
}
inline QFrame* kartu(const Isi& v, const char* gaya = "kartu") { return kotak(gaya, vbox(v, 12), 20, 20); }
inline QWidget* wadah(QBoxLayout* t) { QWidget* w = new QWidget; w->setLayout(t); t->setContentsMargins(0, 0, 0, 0); return w; }
// Semua halaman: label teks dan lencana berwarna.
inline QLabel* lbl(const QString& teks, const char* gaya = "", bool bungkus = false) {
    QLabel* l = new QLabel(teks);
    l->setTextFormat(Qt::PlainText);
    if (gaya[0]) l->setObjectName(gaya);
    l->setWordWrap(bungkus);
    return l;
}
inline QLabel* lencana(const QString& teks, const QString& jenis) {
    QLabel* l = lbl(teks, ("lencana" + jenis.left(1).toUpper() + jenis.mid(1)).toUtf8().constData());
    l->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    return l;
}
// Kehadiran, Izin, Pengumuman, Ringkasan: warna lencana menurut status atau prioritas.
inline QString jenisStatus(const string& s) {
    if (s == "Hadir" || s == "Disetujui" || s == "Biasa") return "hijau";
    if (s == "Izin" || s == "Menunggu" || s == "Sedang") return "kuning";
    if (s == "Alpa" || s == "Ditolak" || s == "Penting") return "merah";
    return "biru";
}
// Absensi, Pesan, Profil: lingkaran berisi huruf awal nama.
inline QLabel* avatar(const QString& huruf, int ukuran, const char* gaya) {
    QLabel* a = new QLabel(huruf.isEmpty() ? "?" : huruf.left(1).toUpper());
    a->setObjectName(gaya); a->setFixedSize(ukuran, ukuran); a->setAlignment(Qt::AlignCenter);
    a->setStyleSheet(QString("border-radius:%1px; font-size:%2px;").arg(ukuran / 2).arg(ukuran * 2 / 5));
    return a;
}
// Login dan sidebar: logo aplikasi, atau teks "easyClass" bila logo tidak ada.
inline QLabel* logoAtauMerek(int tinggi) {
    QPixmap g(keQt(folderData + "/logo.png"));
    if (g.isNull()) return lbl("easyClass", "merek");
    QLabel* l = new QLabel;
    l->setPixmap(g.scaledToHeight(tinggi, Qt::SmoothTransformation));
    return l;
}
// Kartu pada Pesan, Profil, dan halaman lain: judul beserta keterangan.
inline QVBoxLayout* header(const QString& judul, const QString& ket = "") {
    Isi v;
    if (!judul.isEmpty()) v.push_back(lbl(judul, "subjudul", true));
    if (!ket.isEmpty()) v.push_back(lbl(ket, "redup", true));
    return vbox(v, 4);
}
// Judul + keterangan di kiri (melebar), lalu tombol aksi di kanan.
inline QHBoxLayout* kepala(const QString& judul, const QString& ket, const Isi& aksi = {}, int jarak = -1) {
    Isi v;
    if (judul.isEmpty() && ket.isEmpty()) v.push_back(nullptr);
    else v.push_back({header(judul, ket), 1});
    v.insert(v.end(), aksi.begin(), aksi.end());
    return hbox(v, jarak);
}
// Semua halaman: tombol, kolom isian, pemilih tanggal, dan batang persentase.
inline QPushButton* tombol(const QString& teks, std::function<void()> aksi, const QString& gaya = "") {
    QPushButton* b = new QPushButton(teks);
    if (!gaya.isEmpty()) b->setObjectName(gaya);
    b->setCursor(Qt::PointingHandCursor);
    QObject::connect(b, &QPushButton::clicked, b, aksi);
    return b;
}
inline QLineEdit* input(const QString& teks = "", const QString& petunjuk = "") {
    QLineEdit* e = new QLineEdit(teks);
    e->setPlaceholderText(petunjuk);
    return e;
}
inline QDateEdit* tglEdit(const QDate& awal = QDate::currentDate()) {
    QDateEdit* e = new QDateEdit(awal);
    e->setCalendarPopup(true); e->setDisplayFormat("yyyy-MM-dd");
    return e;
}
inline QProgressBar* batang(int persen) {
    QProgressBar* b = new QProgressBar;
    b->setRange(0, 100); b->setValue(persen); b->setTextVisible(false);
    return b;
}
// Semua halaman berdata: membaca CSV per kolom.
inline vector<vector<string>> semuaBaris(const string& berkas) {  // isi CSV, sudah dipecah per kolom
    vector<vector<string>> hasil;
    for (const string& b : bacaBerkas(berkas)) hasil.push_back(pecah(b));
    return hasil;
}
// Data Siswa, Kehadiran, Ringkasan (layar lebar): tabel data.
inline QTableWidget* tabel(const QStringList& kolom, const vector<QStringList>& baris) {
    QTableWidget* t = new QTableWidget((int)baris.size(), kolom.size());
    t->setHorizontalHeaderLabels(kolom);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->hide();
    t->setEditTriggers(QAbstractItemView::NoEditTriggers); t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setMinimumHeight(std::min(420, std::max(140, (int)baris.size() * 40 + 46)));
    for (int i = 0; i < (int)baris.size(); i++)
        for (int j = 0; j < baris[i].size(); j++) t->setItem(i, j, new QTableWidgetItem(baris[i][j]));
    return t;
}
// Beranda, Kehadiran, Izin, Tugas, Ringkasan: satu baris informasi.
inline QFrame* barisInfo(const QString& judul, const QString& ket, const Isi& kanan = {}, bool mobile = false) {
    Isi teks = {lbl(judul, "tebal", true)};
    if (!ket.isEmpty()) teks.push_back(lbl(ket, "redup", true));
    Isi v = {{vbox(teks, 4), 1}};
    v.insert(v.end(), kanan.begin(), kanan.end());
    return kotak("baris", susun(v, mobile));
}
// Profil: baris "label : nilai".
inline QFrame* barisProfil(const QString& label, const QString& nilai, bool mobile) {
    QLabel* kiri = lbl(label, "redup");
    if (!mobile) kiri->setFixedWidth(170);
    return kotak("baris", susun({kiri, {lbl(nilai, "tebal", true), 1}}, mobile));
}
// Beranda, Absensi, Kehadiran, Ringkasan: kartu angka statistik.
struct Angka { QString label, nilai, warna; int persen = -1; };
inline QGridLayout* barisAngka(const vector<Angka>& data, int kolom) {
    Isi v;
    for (const Angka& a : data) {
        QLabel* n = lbl(a.nilai, "angkaStatistik");
        if (!a.warna.isEmpty()) n->setStyleSheet("color:" + a.warna + ";");
        Isi isi = {lbl(a.label, "redup", true), n};
        if (a.persen >= 0) isi.push_back(batang(a.persen));
        v.push_back(kotak("kartuStat", vbox(isi, 4), 12, 16));
    }
    return grid(v, std::min(kolom, (int)data.size()), 12);
}

// Beranda wali murid dan Ringkasan: daftar tugas dan pengumuman terbaru.
// Kartu berisi judul + daftar baris (maks. 'maks') atau teks kosong.
template <class T, class F>
inline QFrame* kartuDaftar(const QString& judul, const QString& kosong, const vector<T>& data, size_t maks, F buatBaris) {
    Isi v = {lbl(judul, "subjudul")};
    for (size_t i = 0; i < data.size() && i < maks; i++) v.push_back(buatBaris(data[i]));
    if (data.empty()) v.push_back(lbl(kosong, "redup"));
    return kartu(v);
}
// Tugas dan Pengumuman: hanya menampilkan data milik kelas yang aktif.
template <class T, class F>
inline vector<T> saringKelas(const vector<T>& data, const string& berkas, const string& kelas, F idDari) {
    vector<T> hasil;
    for (const T& x : data) {
        string k = cariBaris(berkas, {idDari(x)})[1];
        if (!k.empty() && normalisasiKelas(k) == normalisasiKelas(kelas)) hasil.push_back(x);
    }
    return hasil;
}

// Keluar, Data Siswa, Absensi, Tugas, Pengumuman, Profil: dialog konfirmasi Ya/Tidak (bawaan: Tidak).
inline bool tanya(QWidget* induk, const QString& judul, const QString& pesan) {
    return QMessageBox::question(induk, judul, pesan, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
}

// Absensi, Kehadiran, Ringkasan, Beranda wali murid: kartu jumlah tiap status dan persentase hadir.
// Urutan kartu mengikuti urutan "jumlah"; yang pertama harus Hadir.
inline QGridLayout* angkaKehadiran(const Warna& w, const vector<std::pair<QString, int>>& jumlah,
                                   const QString& satuan, int total, int kolom) {
    vector<Angka> data;
    for (const auto& j : jumlah) {
        QString warna = j.first == "Hadir" ? w.hijau : j.first == "Izin" ? w.kuning : j.first == "Sakit" ? w.utama : w.merah;
        data.push_back({j.first, QString("%1 %2").arg(j.second).arg(satuan), warna});
    }
    int persen = total > 0 ? jumlah[0].second * 100 / total : 0;
    data.push_back({"Persentase Hadir", QString("%1%").arg(persen), "", persen});
    return barisAngka(data, kolom);
}

// Izin dan Pesan: keterangan kosong di tengah.
inline QLabel* lblTengah(const QString& teks, bool bungkus = false) {
    QLabel* l = lbl(teks, "redup", bungkus);
    l->setAlignment(Qt::AlignCenter);
    return l;
}

// Login dan Profil > Keamanan: kotak centang "Tampilkan password".
inline QCheckBox* kotakTampilSandi(const vector<QLineEdit*>& kolom) {
    QCheckBox* tampil = new QCheckBox("Tampilkan password");
    QObject::connect(tampil, &QCheckBox::toggled, tampil, [kolom](bool t) {
        for (QLineEdit* e : kolom) e->setEchoMode(t ? QLineEdit::Normal : QLineEdit::Password);
    });
    return tampil;
}
