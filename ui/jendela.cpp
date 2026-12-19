#include "ui/jendela.h"
#include "ui/seed.h"
#include <algorithm>

// Alat bantu: konversi, tata letak ringkas, komponen kecil
static QString keQt(const string& t) { return QString::fromStdString(t); }
static string keStd(const QString& t) { return t.trimmed().toStdString(); }
static bool lebihBaru(const vector<string>& a, const vector<string>& b) { return a[2] > b[2]; }
static QString tanggalIndonesia(const string& iso) {
    if (iso.empty() || iso == "-") return "-";
    QDate d = QDate::fromString(keQt(iso.substr(0, 10)), "yyyy-MM-dd");
    if (!d.isValid()) return keQt(iso);
    static const char* bulan[] = {"", "Jan", "Feb", "Mar", "Apr", "Mei", "Jun", "Jul", "Agu", "Sep", "Okt", "Nov", "Des"};
    return QString("%1 %2 %3").arg(d.day()).arg(bulan[d.month()]).arg(d.year());
}

// Satu elemen tata letak: widget, layout (+ bobot), pegas (nullptr), atau jeda(px).
struct Item {
    QWidget* w = nullptr; QLayout* l = nullptr;
    int s = 0, px = 0; bool pegas = false;
    Item(QWidget* w, int s = 0) : w(w), s(s) {}
    Item(QLayout* l, int s = 0) : l(l), s(s) {}
    Item(std::nullptr_t) : pegas(true) {}
};
using Isi = vector<Item>;
static Item jeda(int px) { Item i(nullptr); i.pegas = false; i.px = px; return i; }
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
static QHBoxLayout* hbox(const Isi& v, int jarak = -1) { return tata<QHBoxLayout>(v, jarak); }
static QVBoxLayout* vbox(const Isi& v, int jarak = -1) { return tata<QVBoxLayout>(v, jarak); }
static QFrame* kotak(const char* gaya, QBoxLayout* t, int mx = 16, int my = 12) {
    QFrame* f = new QFrame;
    f->setObjectName(gaya); f->setLayout(t);
    t->setContentsMargins(mx, my, mx, my);
    return f;
}
static QFrame* kartu(const Isi& v, const char* gaya = "kartu") { return kotak(gaya, vbox(v, 12), 20, 20); }
static QWidget* wadah(QBoxLayout* t) { QWidget* w = new QWidget; w->setLayout(t); t->setContentsMargins(0, 0, 0, 0); return w; }
static QLabel* lbl(const QString& teks, const char* gaya = "", bool bungkus = false) {
    QLabel* l = new QLabel(teks);
    if (gaya[0]) l->setObjectName(gaya);
    l->setWordWrap(bungkus);
    return l;
}
static QLabel* lencana(const QString& teks, const QString& jenis) {
    QLabel* l = lbl(teks, ("lencana" + jenis.left(1).toUpper() + jenis.mid(1)).toUtf8().constData());
    l->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    return l;
}
static QString jenisStatus(const string& s) {
    if (s == "Hadir" || s == "Disetujui" || s == "Biasa") return "hijau";
    if (s == "Izin" || s == "Menunggu" || s == "Sedang") return "kuning";
    if (s == "Alpa" || s == "Ditolak" || s == "Penting") return "merah";
    return "biru";
}
static QLabel* avatar(const QString& huruf, int ukuran, const char* gaya) {
    QLabel* a = new QLabel(huruf.isEmpty() ? "?" : huruf.left(1).toUpper());
    a->setObjectName(gaya); a->setFixedSize(ukuran, ukuran); a->setAlignment(Qt::AlignCenter);
    a->setStyleSheet(QString("border-radius:%1px; font-size:%2px;").arg(ukuran / 2).arg(ukuran * 2 / 5));
    return a;
}
static QLabel* logoAtauMerek(int tinggi) {
    QPixmap g(keQt(folderData + "/logo.png"));
    if (g.isNull()) return lbl("easyClass", "merek");
    QLabel* l = new QLabel;
    l->setPixmap(g.scaledToHeight(tinggi, Qt::SmoothTransformation));
    return l;
}
static QVBoxLayout* header(const QString& judul, const QString& ket) {
    return vbox({lbl(judul, "subjudul"), lbl(ket, "redup")}, 4);
}
// Judul + keterangan di kiri (melebar), lalu tombol aksi di kanan.
static QHBoxLayout* kepala(const QString& judul, const QString& ket, const Isi& aksi = {}, int jarak = -1) {
    Isi v = {{header(judul, ket), 1}};
    v.insert(v.end(), aksi.begin(), aksi.end());
    return hbox(v, jarak);
}
static QPushButton* tombol(const QString& teks, std::function<void()> aksi, const QString& gaya = "") {
    QPushButton* b = new QPushButton(teks);
    if (!gaya.isEmpty()) b->setObjectName(gaya);
    b->setCursor(Qt::PointingHandCursor);
    QObject::connect(b, &QPushButton::clicked, b, aksi);
    return b;
}
static QLineEdit* input(const QString& teks = "", const QString& petunjuk = "") {
    QLineEdit* e = new QLineEdit(teks);
    e->setPlaceholderText(petunjuk);
    return e;
}
static QDateEdit* tglEdit(const QDate& awal = QDate::currentDate()) {
    QDateEdit* e = new QDateEdit(awal);
    e->setCalendarPopup(true); e->setDisplayFormat("yyyy-MM-dd");
    return e;
}
static QProgressBar* batang(int persen) {
    QProgressBar* b = new QProgressBar;
    b->setRange(0, 100); b->setValue(persen); b->setTextVisible(false);
    return b;
}
static vector<vector<string>> semuaBaris(const string& berkas) {  // isi CSV, sudah dipecah per kolom
    vector<vector<string>> hasil;
    for (const string& b : bacaBerkas(berkas)) hasil.push_back(pecah(b));
    return hasil;
}
static QTableWidget* tabel(const QStringList& kolom, const vector<QStringList>& baris) {
    QTableWidget* t = new QTableWidget((int)baris.size(), kolom.size());
    t->setHorizontalHeaderLabels(kolom);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->hide();
    t->setEditTriggers(QAbstractItemView::NoEditTriggers); t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setMinimumHeight(std::max(200, (int)baris.size() * 40 + 46));
    for (int i = 0; i < (int)baris.size(); i++)
        for (int j = 0; j < baris[i].size(); j++) t->setItem(i, j, new QTableWidgetItem(baris[i][j]));
    return t;
}
static QFrame* barisInfo(const QString& judul, const QString& ket, const Isi& kanan = {}) {
    Isi v = {{vbox({lbl(judul, "tebal"), lbl(ket, "redup", true)}, 4), 1}};
    v.insert(v.end(), kanan.begin(), kanan.end());
    return kotak("baris", hbox(v));
}
static QFrame* barisProfil(const QString& label, const QString& nilai) {
    QLabel* kiri = lbl(label, "redup");
    kiri->setFixedWidth(170);
    return kotak("baris", hbox({kiri, {lbl(nilai, "tebal"), 1}}));
}
struct Angka { QString label, nilai, warna; int persen = -1; };
static QHBoxLayout* barisAngka(const vector<Angka>& data) {
    Isi v;
    for (const Angka& a : data) {
        QLabel* n = lbl(a.nilai, "angkaStatistik");
        if (!a.warna.isEmpty()) n->setStyleSheet("color:" + a.warna + ";");
        Isi isi = {lbl(a.label, "redup"), n};
        if (a.persen >= 0) isi.push_back(batang(a.persen));
        v.push_back(kotak("kartuStat", vbox(isi, 4), 20, 20));
    }
    return hbox(v, 12);
}

// Kartu berisi judul + daftar baris (maks. 'maks') atau teks kosong.
template <class T, class F>
static QFrame* kartuDaftar(const QString& judul, const QString& kosong, const vector<T>& data, size_t maks, F buatBaris) {
    Isi v = {lbl(judul, "subjudul")};
    for (size_t i = 0; i < data.size() && i < maks; i++) v.push_back(buatBaris(data[i]));
    if (data.empty()) v.push_back(lbl(kosong, "redup"));
    return kartu(v);
}
template <class T, class F>
static vector<T> saringKelas(const vector<T>& data, const string& berkas, const string& kelas, F idDari) {
    vector<T> hasil;
    for (const T& x : data) {
        string k = cariBaris(berkas, {idDari(x)})[1];
        if (k.empty() || k == kelas) hasil.push_back(x);
    }
    return hasil;
}

// Data per kelas
vector<Siswa> Jendela::siswaDiKelas() {
    vector<Siswa> hasil;
    for (const Siswa& s : cariSiswa("")) if (s.kelas == kelas) hasil.push_back(s);
    return hasil;
}
Siswa Jendela::ambilSiswa(const string& id) { for (const Siswa& s : cariSiswa("")) if (s.idSiswa == id) return s; return Siswa{}; }
vector<Tugas> Jendela::tugasDiKelas() { return saringKelas(daftarTugas(), "tugas_kelas.csv", kelas, [](const Tugas& t) { return t.idTugas; }); }
vector<Pengumuman> Jendela::pengumumanDiKelas() {
    return saringKelas(daftarPengumuman(), "info_kelas.csv", kelas, [](const Pengumuman& p) { return p.idPengumuman; });
}
vector<vector<string>> Jendela::barisKelasIni(const string& namaBerkas) {
    vector<vector<string>> hasil;
    for (const auto& k : semuaBaris(namaBerkas)) if (ambilSiswa(k[1]).kelas == kelas) hasil.push_back(k);
    return hasil;
}
std::map<string, string> Jendela::statusTersimpanPada(const string& tanggal) {
    std::map<string, string> hasil;
    for (const auto& k : semuaBaris("absensi.csv")) if (k[2] == tanggal) hasil[k[1]] = k[3];
    return hasil;
}
string Jendela::statusAktif(const string& id, std::map<string, string>& tersimpan) { return tmpAbsen.count(id) ? tmpAbsen[id] : tersimpan[id]; }
string Jendela::keteranganAktif(const string& id, const string& tgl) { return tmpKet.count(id) ? tmpKet[id] : cariBaris("ket.csv", {id, tgl})[2]; }

// Pembantu jendela
void Jendela::terapkanTema() {
    warna = pilihWarna(gelap);
    QPalette palet(QColor(warna.latar));
    palet.setColor(QPalette::Window, QColor(warna.latar)); palet.setColor(QPalette::Base, QColor(warna.kartu));
    for (auto peran : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText}) palet.setColor(peran, QColor(warna.teks));
    qApp->setPalette(palet); qApp->setStyleSheet(tema(warna));
}
void Jendela::muatUlang() { QTimer::singleShot(0, this, [this] { tampilkanHalaman(nav->currentRow()); }); }
void Jendela::keluar() { QTimer::singleShot(0, this, [this] { tampilkanLogin(); }); }
void Jendela::cekSimpan(bool berhasil, const QString& pesanSukses) {
    if (berhasil) statusBar()->showMessage(pesanSukses, 2500);
    else peringatan("Gagal memproses. Pastikan data lengkap, valid, dan tidak mengandung tanda koma (,).");
    muatUlang();
}

// Dialog isian
bool Jendela::dialogForm(const QString& judul, const vector<std::pair<QString, QWidget*>>& isian) {
    QDialog dialog(this);
    dialog.setWindowTitle(judul);
    dialog.setMinimumWidth(400);
    QFormLayout* form = new QFormLayout(&dialog);
    form->setSpacing(12); form->setContentsMargins(20, 20, 20, 20);
    for (const auto& b : isian) form->addRow(b.first, b.second);
    QDialogButtonBox* tb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    tb->button(QDialogButtonBox::Ok)->setText("Simpan"); tb->button(QDialogButtonBox::Cancel)->setText("Batal");
    form->addRow(tb);
    connect(tb, &QDialogButtonBox::accepted, &dialog, &QDialog::accept); connect(tb, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    bool disimpan = dialog.exec() == QDialog::Accepted;
    for (const auto& b : isian) {  // selamatkan isian dari penghancuran dialog agar nilainya masih bisa dibaca
        b.second->setParent(this);
        b.second->hide();
        b.second->deleteLater();
    }
    return disimpan;
}
void Jendela::dialogFormSiswa(const string& idLama) {
    bool baru = idLama.empty();
    Siswa lama = baru ? Siswa{} : ambilSiswa(idLama);
    QLineEdit* inId = input(keQt(baru ? buatIdBerikutnya("siswa.csv", 'S') : idLama));
    inId->setReadOnly(!baru);
    QLineEdit* inNama = input(keQt(lama.namaSiswa)); QLineEdit* inOrtu = input(keQt(lama.namaOrangTua));
    QLineEdit* inTelp = input(keQt(lama.noTelepon));
    QLineEdit* inSandi = input(keQt(baru ? string(SANDI_BAWAAN) : ambilSandi(idLama)));
    if (!dialogForm(baru ? "Tambah Siswa" : "Ubah Data Siswa", {{"ID Siswa", inId}, {"Nama Lengkap", inNama},
            {"Nama Orang Tua", inOrtu}, {"No. Telepon", inTelp}, {"Password Wali Murid", inSandi}})) return;
    if (inSandi->text().trimmed().length() < 6) return peringatan("Password minimal 6 karakter.");
    Siswa s{keStd(inId->text().toUpper()), keStd(inNama->text()), kelas, keStd(inOrtu->text()), keStd(inTelp->text())};
    bool ok = baru ? tambahSiswa(s) : ubahSiswa(idLama, s);
    if (ok) simpanSandi(s.idSiswa, keStd(inSandi->text()));
    cekSimpan(ok, "Data siswa berhasil disimpan.");
}
void Jendela::dialogAturSandi(const string& id, const string& namaSiswa) {
    QLineEdit* inSandi = input(SANDI_BAWAAN);
    if (!dialogForm("Atur Password · " + keQt(namaSiswa), {{"Password Baru", inSandi}})) return;
    if (inSandi->text().trimmed().length() < 6) return peringatan("Password minimal 6 karakter.");
    cekSimpan(simpanSandi(id, keStd(inSandi->text())), "Password wali murid diperbarui.");
}
void Jendela::dialogAjukanIzin() {
    QDateEdit* inTgl = tglEdit();
    QComboBox* jenis = new QComboBox;
    jenis->addItems({"Sakit", "Keperluan keluarga", "Lainnya"});
    QLineEdit* inAlasan = input("", "Alasan tidak masuk");
    QPushButton* tbBukti = new QPushButton("Pilih Foto atau PDF...");
    connect(tbBukti, &QPushButton::clicked, tbBukti, [tbBukti] {
        QString jalur = QFileDialog::getOpenFileName(tbBukti, "Pilih Bukti Izin", "", "Bukti (*.png *.jpg *.jpeg *.pdf)");
        if (jalur.isEmpty()) return;
        tbBukti->setProperty("jalur", jalur);
        tbBukti->setText(QFileInfo(jalur).fileName());
    });
    if (!dialogForm("Ajukan Izin Tidak Masuk", {{"Tanggal", inTgl}, {"Jenis Izin", jenis}, {"Alasan", inAlasan}, {"Bukti (wajib)", tbBukti}})) return;
    QString jalur = tbBukti->property("jalur").toString();
    if (jalur.isEmpty()) return peringatan("Bukti pendukung wajib dilampirkan (foto surat dokter/keterangan atau PDF).");
    if (!ajukanIzin(idSiswa, keStd(inTgl->date().toString("yyyy-MM-dd")), keStd(inAlasan->text()))) return cekSimpan(false);
    string idIzin = idBarisTerakhir("izin.csv");
    string berkas = idIzin + "." + keStd(QFileInfo(jalur).suffix());
    QDir().mkpath(keQt(folderData + "/bukti"));
    QString tujuan = keQt(folderData + "/bukti/" + berkas);
    QFile::remove(tujuan);
    bool ok = QFile::copy(jalur, tujuan) && gantiBaris("izin_detail.csv", {idIzin}, idIzin + "," + keStd(jenis->currentText()) + "," + berkas);
    cekSimpan(ok, "Pengajuan izin berhasil dikirim beserta bukti.");
}
void Jendela::dialogTambahTugas() {
    QComboBox* mapel = new QComboBox;
    mapel->setEditable(true); mapel->addItems({"Matematika", "B. Indonesia", "IPAS", "PJOK", "Seni Budaya"});
    QLineEdit* inDesk = input("", "Contoh: Soal perkalian hal. 24");
    QDateEdit* inTenggat = tglEdit(QDate::currentDate().addDays(2));
    if (!dialogForm("Tambah Tugas Harian", {{"Mata Pelajaran", mapel}, {"Deskripsi Tugas", inDesk}, {"Tenggat", inTenggat}})) return;
    bool ok = tambahTugas(keStd(mapel->currentText()), keStd(inDesk->text()), keStd(inTenggat->date().toString("yyyy-MM-dd")));
    if (ok) gantiBaris("tugas_kelas.csv", {idBarisTerakhir("tugas.csv")}, idBarisTerakhir("tugas.csv") + "," + kelas);
    cekSimpan(ok, "Tugas baru berhasil ditambahkan.");
}
void Jendela::dialogBuatPengumuman() {
    QLineEdit* inJudul = input("", "Judul pengumuman"); QLineEdit* inIsi = input("", "Tulis informasi untuk wali murid");
    QComboBox* prioritas = new QComboBox;
    prioritas->addItems({"Penting", "Sedang", "Biasa"});
    if (!dialogForm("Buat Pengumuman Kelas", {{"Judul", inJudul}, {"Isi Pengumuman", inIsi}, {"Prioritas", prioritas}})) return;
    bool ok = buatPengumuman(keStd(inJudul->text()), keStd(inIsi->text()), keStd(prioritas->currentText()));
    if (ok) gantiBaris("info_kelas.csv", {idBarisTerakhir("pengumuman.csv")}, idBarisTerakhir("pengumuman.csv") + "," + kelas);
    cekSimpan(ok, "Pengumuman berhasil diterbitkan.");
}

// Ringkasan siswa dan daftar izin
void Jendela::tambahKartuKehadiran(const string& id) {
    int hadir = hitungKehadiran(id, "Hadir"), izin = hitungKehadiran(id, "Izin");
    int sakit = hitungKehadiran(id, "Sakit"), alpa = hitungKehadiran(id, "Alpa");
    int total = hadir + izin + sakit + alpa, persen = total > 0 ? hadir * 100 / total : 0;
    layout->addLayout(barisAngka({{"Hadir", QString("%1 hari").arg(hadir), warna.hijau},
                                  {"Izin", QString("%1 hari").arg(izin), warna.kuning},
                                  {"Sakit", QString("%1 hari").arg(sakit), warna.utama},
                                  {"Alpa", QString("%1 hari").arg(alpa), warna.merah},
                                  {"Total Kehadiran", QString("%1%").arg(persen), "", persen}}));
}
void Jendela::ringkasanSiswa(const string& id) {
    tambahKartuKehadiran(id);
    layout->addWidget(kartuDaftar("Tugas yang perlu dikerjakan", "Belum ada tugas aktif.", tugasDiKelas(), 3, [](const Tugas& t) {
        return barisInfo(keQt(t.mataPelajaran), keQt(t.deskripsi), {lencana("Tenggat " + tanggalIndonesia(t.tenggatWaktu), "biru")});
    }));
    layout->addWidget(kartuDaftar("Pengumuman terbaru", "Belum ada pengumuman.", pengumumanDiKelas(), 2, [](const Pengumuman& p) {
        return barisInfo(keQt(p.judul), keQt(p.isiPengumuman), {lencana(keQt(p.prioritas), jenisStatus(p.prioritas))});
    }));
}
QWidget* Jendela::buatDaftarIzin(const vector<vector<string>>& daftar) {
    Isi v;
    for (const vector<string>& iz : daftar) {
        string idIzin = iz[0], idS = iz[1], tgl = iz[2], status = iz[4];
        vector<string> det = cariBaris("izin_detail.csv", {idIzin});
        string jenis = det[1].empty() ? "Izin" : det[1], bukti = det[2];
        QString judul = tanggalIndonesia(tgl) + " · " + keQt(jenis);
        if (guru) judul = keQt(ambilSiswa(idS).namaSiswa) + " · " + judul;
        Isi kanan;
        if (!bukti.empty())
            kanan.push_back(tombol("Bukti (" + keQt(bukti) + ")", [bukti] {
                QDesktopServices::openUrl(QUrl::fromLocalFile(keQt(folderData + "/bukti/" + bukti)));
            }, "lembut"));
        kanan.push_back(lencana(keQt(status), jenisStatus(status)));
        if (guru && status == "Menunggu") {
            kanan.push_back(tombol("Setujui", [this, idIzin, idS, tgl, jenis] {
                bool ok = prosesPersetujuanIzin(idIzin, "Disetujui");
                if (ok && jenis == "Sakit") catatAbsensi(idS, tgl, "Sakit");
                cekSimpan(ok, "Pengajuan izin disetujui.");
            }, "hijau"));
            kanan.push_back(tombol("Tolak", [this, idIzin] { cekSimpan(prosesPersetujuanIzin(idIzin, "Ditolak"), "Pengajuan izin ditolak."); }, "merah"));
        }
        v.push_back(barisInfo(judul, keQt(iz[3]), kanan));
    }
    if (v.empty()) {
        QLabel* kosong = lbl("Belum ada pengajuan izin.", "redup");
        kosong->setAlignment(Qt::AlignCenter);
        v.push_back(kosong);
    }
    return wadah(vbox(v, 12));
}

// Halaman beranda, siswa, absensi
void Jendela::halBeranda() {
    if (!guru) return ringkasanSiswa(idSiswa);
    vector<vector<string>> menunggu, absensi = barisKelasIni("absensi.csv");
    for (const auto& iz : barisKelasIni("izin.csv")) if (iz[4] == "Menunggu") menunggu.push_back(iz);
    string terakhir = "-";
    for (const auto& a : absensi) terakhir = std::max(terakhir, a[2]);
    int hadir = 0;
    for (const auto& a : absensi) hadir += (a[2] == terakhir && a[3] == "Hadir");
    layout->addLayout(barisAngka({{"Jumlah Siswa", QString::number(siswaDiKelas().size()), warna.utama},
                                  {"Hadir · " + tanggalIndonesia(terakhir), QString::number(hadir), warna.hijau},
                                  {"Izin Menunggu", QString::number(menunggu.size()), warna.kuning},
                                  {"Pengumuman", QString::number(pengumumanDiKelas().size()), ""}}));
    layout->addWidget(kartu({lbl("Izin menunggu keputusan", "subjudul"), lbl("Periksa bukti lalu setujui atau tolak", "redup"),
                             buatDaftarIzin(menunggu)}));
    layout->addWidget(kartu({lbl("Aksi cepat", "subjudul"),
                             hbox({tombol("Catat Absensi", [this] { nav->setCurrentRow(2); }),
                                   tombol("Buat Pengumuman", [this] { dialogBuatPengumuman(); }, "lembut"),
                                   tombol("Beri Tugas", [this] { dialogTambahTugas(); }, "lembut"), nullptr}, 12)}));
}
void Jendela::halSiswa() {
    QLineEdit* cari = input(kataCari, "Cari siswa");
    connect(cari, &QLineEdit::textChanged, this, [this](const QString& t) { kataCari = t; muatUlang(); });
    vector<Siswa> daftar;
    vector<QStringList> data;
    for (const Siswa& s : siswaDiKelas()) {
        if (!kataCari.isEmpty() && !keQt(s.idSiswa + " " + s.namaSiswa).contains(kataCari, Qt::CaseInsensitive)) continue;
        daftar.push_back(s);
        data.push_back({keQt(s.idSiswa), keQt(s.namaSiswa), keQt(s.namaOrangTua), keQt(s.noTelepon)});
    }
    QTableWidget* tbl = tabel({"ID", "Nama Siswa", "Orang Tua", "Telepon", "Aksi"}, data);
    tbl->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tbl->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    tbl->setMinimumHeight(std::max(220, (int)daftar.size() * 48 + 46));
    for (int i = 0; i < (int)daftar.size(); i++) {
        string id = daftar[i].idSiswa, nm = daftar[i].namaSiswa;
        QHBoxLayout* aksi = hbox({tombol("Ubah", [this, id] { dialogFormSiswa(id); }, "lembut"),
                                  tombol("Password", [this, id, nm] { dialogAturSandi(id, nm); }, "lembut"),
                                  tombol("Hapus", [this, id, nm] {
                                      if (QMessageBox::question(this, "Hapus Siswa", "Hapus data " + keQt(nm) + " beserta riwayatnya?") == QMessageBox::Yes)
                                          cekSimpan(hapusSiswa(id), "Data siswa dihapus.");
                                  }, "merah")}, 8);
        QWidget* kolomAksi = new QWidget;
        kolomAksi->setLayout(aksi);
        aksi->setContentsMargins(4, 4, 4, 4);
        tbl->setCellWidget(i, 4, kolomAksi);
        tbl->setRowHeight(i, 48);
    }
    layout->addWidget(kartu({kepala("Kelola Data Siswa", "Kelola data siswa kelas " + keQt(kelas),
                                    {tombol("Tambah Siswa", [this] { dialogFormSiswa(""); })}), cari, tbl}));
}
void Jendela::simpanAbsensi(const string& tanggal) {
    std::map<string, string> tersimpan = statusTersimpanPada(tanggal);
    bool semuaOk = true;
    int jumlah = 0;
    for (const Siswa& s : siswaDiKelas()) {
        string status = statusAktif(s.idSiswa, tersimpan);
        if (status.empty()) continue;
        string ket = status != "Hadir" ? keteranganAktif(s.idSiswa, tanggal) : "";
        if (!ket.empty() && !teksValid(ket)) { semuaOk = false; continue; }
        if (!catatAbsensi(s.idSiswa, tanggal, status)) semuaOk = false;
        if (!gantiBaris("ket.csv", {s.idSiswa, tanggal}, ket.empty() ? "" : s.idSiswa + "," + tanggal + "," + ket)) semuaOk = false;
        jumlah++;
    }
    if (jumlah == 0) { QMessageBox::information(this, "easyClass", "Pilih minimal satu status kehadiran siswa terlebih dahulu."); return; }
    tmpAbsen.clear();
    tmpKet.clear();
    cekSimpan(semuaOk, QString("Absensi %1 siswa berhasil disimpan.").arg(jumlah));
}
void Jendela::halAbsensi() {
    string tgl = keStd(tanggalAbsensi.toString("yyyy-MM-dd"));
    vector<Siswa> daftar = siswaDiKelas();
    std::map<string, string> tersimpan = statusTersimpanPada(tgl);
    const char* semuaStatus[] = {"Hadir", "Sakit", "Izin", "Alpa"};
    int n[4] = {0, 0, 0, 0}, belum = 0, total = (int)daftar.size();
    for (const Siswa& s : daftar) {
        string st = statusAktif(s.idSiswa, tersimpan);
        int k = 0;
        while (k < 4 && st != semuaStatus[k]) k++;
        if (k < 4) n[k]++; else belum++;
    }
    int persen = total > 0 ? n[0] * 100 / total : 0;
    layout->addLayout(barisAngka({{"Hadir", QString("%1 siswa").arg(n[0]), warna.hijau},
                                  {"Sakit", QString("%1 siswa").arg(n[1]), warna.utama},
                                  {"Izin", QString("%1 siswa").arg(n[2]), warna.kuning},
                                  {"Alpa", QString("%1 siswa").arg(n[3]), warna.merah},
                                  {"Persentase Hadir", QString("%1%").arg(persen), "", persen}}));
    bool ubah = !tmpAbsen.empty() || !tmpKet.empty();
    QString ket = QString("Kelas %1 · %2 dari %3 siswa telah dipilih").arg(keQt(kelas)).arg(total - belum).arg(total);
    if (ubah) ket += " (belum disimpan)";
    QDateEdit* pilihTgl = tglEdit(tanggalAbsensi);
    connect(pilihTgl, &QDateEdit::dateChanged, this, [this](const QDate& d) { tanggalAbsensi = d; tmpAbsen.clear(); tmpKet.clear(); muatUlang(); });
    Isi aksi = {tombol("Tandai semua hadir", [this, daftar] {
        for (const Siswa& s : daftar) tmpAbsen[s.idSiswa] = "Hadir";
        muatUlang();
    }, "hijau")};
    if (ubah) aksi.push_back(tombol("Batal Perubahan", [this] { tmpAbsen.clear(); tmpKet.clear(); muatUlang(); }, "lembut"));
    aksi.push_back(pilihTgl);
    Isi v = {kepala("Absensi Harian · " + tanggalIndonesia(tgl), ket, aksi, 12)};
    for (const Siswa& s : daftar) {
        string st = statusAktif(s.idSiswa, tersimpan), id = s.idSiswa;
        Isi atas = {avatar(keQt(s.namaSiswa), 36, "avatarUtama"),
                    {vbox({lbl(keQt(s.namaSiswa), "tebal"), lbl(keQt(s.idSiswa + " · Wali: " + s.namaOrangTua), "redup")}, 4), 1}};
        if (st.empty()) atas.push_back(lencana("Belum diisi", "kuning"));
        for (const char* pilihan : semuaStatus) {
            QPushButton* b = tombol(pilihan, [this, id, pilihan] { tmpAbsen[id] = pilihan; muatUlang(); },
                                    QString("seg") + (st == pilihan ? pilihan : ""));
            b->setMinimumHeight(32);
            atas.push_back(b);
        }
        Isi baris = {hbox(atas, 8)};
        if (!st.empty() && st != "Hadir") {
            QLineEdit* inKet = input(keQt(keteranganAktif(id, tgl)), "Keterangan (tanpa koma), misal: Demam tinggi atau Acara keluarga");
            connect(inKet, &QLineEdit::textChanged, this, [this, id](const QString& t) { tmpKet[id] = keStd(t); });
            baris.push_back(inKet);
        }
        v.push_back(kotak("baris", vbox(baris, 8)));
    }
    v.push_back(hbox({tombol("Simpan Absensi (" + tanggalIndonesia(tgl) + ")", [this, tgl] { simpanAbsensi(tgl); }), nullptr}));
    layout->addWidget(kartu(v));
}
void Jendela::halKehadiran() {
    tambahKartuKehadiran(idSiswa);
    vector<vector<string>> riwayat;
    for (const auto& k : semuaBaris("absensi.csv")) if (k[1] == idSiswa) riwayat.push_back(k);
    std::sort(riwayat.begin(), riwayat.end(), lebihBaru);
    vector<QStringList> data;
    for (const auto& a : riwayat) {
        string ket = cariBaris("ket.csv", {idSiswa, a[2]})[2];
        if (ket.empty()) ket = (a[3] == "Hadir") ? "Masuk sesuai jadwal" : "Tanpa keterangan";
        data.push_back({tanggalIndonesia(a[2]), keQt(a[3]), keQt(ket)});
    }
    layout->addWidget(kartu({lbl("Riwayat Kehadiran", "subjudul"), tabel({"Tanggal", "Status", "Keterangan"}, data)}));
}

// Halaman izin, tugas, pengumuman, ringkasan
void Jendela::halIzin() {
    if (guru) {
        layout->addWidget(kartu({lbl("Persetujuan Izin", "subjudul"),
                                 lbl("Semua pengajuan wali murid kelas " + keQt(kelas) + ".", "redup"),
                                 buatDaftarIzin(barisKelasIni("izin.csv"))}));
        return;
    }
    layout->addWidget(kartu({kepala("Ajukan Izin Tidak Masuk",
        "Untuk " + keQt(ambilSiswa(idSiswa).namaSiswa) + ". Lampirkan bukti seperti surat dokter jika sakit.",
        {tombol("Buat Pengajuan", [this] { dialogAjukanIzin(); }, "hijau")})}));
    vector<vector<string>> izinSaya;
    for (const auto& k : semuaBaris("izin.csv")) if (k[1] == idSiswa) izinSaya.push_back(k);
    layout->addWidget(kartu({lbl("Riwayat Pengajuan", "subjudul"), buatDaftarIzin(izinSaya)}));
}
void Jendela::halTugas() {
    Isi v = {kepala("Daftar Tugas", "Urutan tenggat terdekat", guru ? Isi{tombol("Tambah Tugas", [this] { dialogTambahTugas(); })} : Isi{})};
    vector<Tugas> daftar = tugasDiKelas();
    if (daftar.empty()) v.push_back(lbl("Belum ada tugas untuk kelas " + keQt(kelas) + ".", "redup"));
    for (const Tugas& t : daftar) {
        Isi kanan = {lencana("Tenggat " + tanggalIndonesia(t.tenggatWaktu), "biru")};
        string id = t.idTugas;
        if (guru) kanan.push_back(tombol("Hapus", [this, id] {
            cekSimpan(gantiBaris("tugas.csv", {id}, "") && gantiBaris("tugas_kelas.csv", {id}, ""), "Tugas dihapus.");
        }, "merah"));
        v.push_back(barisInfo(keQt(t.mataPelajaran), keQt(t.deskripsi), kanan));
    }
    layout->addWidget(kartu(v));
}
void Jendela::tambahStatusBaca(QVBoxLayout* isiKartu, const Pengumuman& p, const vector<Siswa>& daftarSiswa) {
    if (guru) {
        int sudah = 0, total = (int)daftarSiswa.size();
        QStringList belum;
        for (const Siswa& s : daftarSiswa) {
            if (sudahMembaca(p.idPengumuman, s.idSiswa)) sudah++;
            else belum << keQt(s.namaSiswa);
        }
        isiKartu->addWidget(lbl(QString("%1 dari %2 wali murid sudah membaca").arg(sudah).arg(total), "redup"));
        isiKartu->addWidget(batang(total > 0 ? sudah * 100 / total : 0));
        isiKartu->addWidget(lbl("Belum membaca: " + (belum.isEmpty() ? QString("tidak ada") : belum.join(", ")), "redup", true));
    } else if (sudahMembaca(p.idPengumuman, idSiswa)) {
        isiKartu->addWidget(lencana("Sudah dikonfirmasi dibaca", "hijau"));
    } else {
        string id = p.idPengumuman;
        QPushButton* b = tombol("Konfirmasi Sudah Dibaca", [this, id] {
            cekSimpan(konfirmasiBaca(id, idSiswa), "Terima kasih, konfirmasi baca tercatat.");
        }, "hijau");
        b->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        isiKartu->addWidget(b);
    }
}
void Jendela::halPengumuman() {
    Isi v = {kepala("Pengumuman Kelas " + keQt(kelas), "Prioritas penting di atas",
                    guru ? Isi{tombol("Buat Pengumuman", [this] { dialogBuatPengumuman(); })} : Isi{})};
    vector<Siswa> siswa = siswaDiKelas();
    vector<Pengumuman> daftar = pengumumanDiKelas();
    if (daftar.empty()) v.push_back(lbl("Belum ada pengumuman.", "redup"));
    for (const Pengumuman& p : daftar) {
        Isi kepalaBaris = {{lbl(keQt(p.judul), "tebal"), 1}, lencana(keQt(p.prioritas), jenisStatus(p.prioritas))};
        string id = p.idPengumuman;
        if (guru) kepalaBaris.push_back(tombol("Hapus", [this, id] {
            cekSimpan(gantiBaris("pengumuman.csv", {id}, "") && gantiBaris("info_kelas.csv", {id}, ""), "Pengumuman dihapus.");
        }, "merah"));
        QVBoxLayout* isiBaris = vbox({hbox(kepalaBaris), lbl(keQt(p.isiPengumuman), "", true), lbl(tanggalIndonesia(p.tanggal), "redup")}, 8);
        tambahStatusBaca(isiBaris, p, siswa);
        v.push_back(kotak("baris", isiBaris));
    }
    layout->addWidget(kartu(v));
}
void Jendela::halRingkasan() {
    QComboBox* pilih = new QComboBox;
    for (const Siswa& s : siswaDiKelas()) pilih->addItem(keQt(s.namaSiswa + " (" + s.idSiswa + ")"), keQt(s.idSiswa));
    int urutan = pilih->findData(keQt(idSiswa));
    if (urutan >= 0) pilih->setCurrentIndex(urutan);
    else if (pilih->count() > 0) idSiswa = keStd(pilih->currentData().toString());
    connect(pilih, QOverload<int>::of(&QComboBox::activated), this, [this, pilih](int) {
        idSiswa = keStd(pilih->currentData().toString());
        muatUlang();
    });
    layout->addWidget(kartu({lbl("Pilih siswa untuk melihat ringkasan lengkap:", "redup"), pilih}));
    if (!idSiswa.empty()) ringkasanSiswa(idSiswa);
    QComboBox* filter = new QComboBox;
    filter->addItems({"Semua", "Sakit", "Izin", "Alpa"}); filter->setCurrentText(keQt(filterRekap));
    connect(filter, &QComboBox::currentTextChanged, this, [this](const QString& t) { filterRekap = keStd(t); muatUlang(); });
    vector<vector<string>> rekap;
    for (const auto& a : barisKelasIni("absensi.csv"))
        if (a[3] != "Hadir" && (filterRekap == "Semua" || a[3] == filterRekap)) rekap.push_back(a);
    std::sort(rekap.begin(), rekap.end(), lebihBaru);
    vector<QStringList> data;
    for (const auto& a : rekap) {
        string ket = cariBaris("ket.csv", {a[1], a[2]})[2];
        data.push_back({tanggalIndonesia(a[2]), keQt(ambilSiswa(a[1]).namaSiswa), keQt(a[3]), keQt(ket.empty() ? "Tanpa keterangan" : ket)});
    }
    layout->addWidget(kartu({kepala("Rekap Ketidakhadiran Kelas " + keQt(kelas), "Daftar ketidakhadiran kelas", {filter}),
                             tabel({"Tanggal", "Siswa", "Status", "Alasan / Keterangan"}, data)}));
}

// Halaman pesan
QFrame* Jendela::buatDaftarKontak() {
    QLineEdit* cari = input(kataCari, "Cari wali murid atau siswa");
    connect(cari, &QLineEdit::textChanged, this, [this](const QString& t) { kataCari = t; muatUlang(); });
    std::map<string, string> terakhir;
    for (const auto& k : semuaBaris("pesan.csv")) terakhir[k[0]] = k[3];
    Isi v = {lbl("Percakapan Wali Murid", "subjudul"), lbl("Pilih wali murid untuk memulai obrolan", "redup"), cari};
    for (const Siswa& s : siswaDiKelas()) {
        if (!kataCari.isEmpty() && !keQt(s.namaOrangTua + " " + s.namaSiswa + " " + s.idSiswa).contains(kataCari, Qt::CaseInsensitive)) continue;
        QString pratinjau = terakhir.count(s.idSiswa) ? keQt(terakhir[s.idSiswa]) : "Wali dari " + keQt(s.namaSiswa) + " (" + keQt(s.idSiswa) + ")";
        if (pratinjau.length() > 34) pratinjau = pratinjau.left(34) + "...";
        string id = s.idSiswa;
        QPushButton* b = tombol(keQt(s.namaOrangTua) + "\n" + pratinjau, [this, id] { idSiswa = id; muatUlang(); },
                                s.idSiswa == idSiswa ? "kontakAktif" : "kontak");
        b->setMinimumHeight(56);
        v.push_back(b);
    }
    v.push_back(nullptr);
    QFrame* k = kartu(v);
    k->setFixedSize(304, 600);
    return k;
}
QHBoxLayout* Jendela::buatGelembung(const vector<string>& pesan) {
    bool saya = (pesan[1] == "G") == guru;
    QString nama = !saya ? "gelembungLawan" : guru ? "gelembungUtama" : "gelembungHijau", gaya, warnaTeks, warnaMeta;
    if (!saya) {
        gaya = QString("background: %1; border: 1px solid %2; border-radius: 12px; border-bottom-left-radius: 4px;").arg(warna.kartu, warna.garis);
        warnaTeks = warna.teks;
        warnaMeta = warna.redup;
    } else {
        gaya = QString("background: %1; border: none; border-radius: 12px; border-bottom-right-radius: 4px;").arg(guru ? warna.utama : warna.hijau);
        warnaTeks = guru ? warna.teksBtn : QString("#FFFFFF");
        warnaMeta = (guru && gelap) ? "rgba(17,17,19,0.72)" : "rgba(255,255,255,0.82)";
    }
    QLabel* teks = lbl(keQt(pesan[3]), "", true);
    teks->setStyleSheet(QString("color: %1; background: transparent; border: none;").arg(warnaTeks));
    QLabel* meta = lbl(QString(saya ? "Anda" : guru ? "Wali Murid" : "Wali Kelas") + " · " + keQt(pesan[2]));
    meta->setStyleSheet(QString("color: %1; font-size: 11px; background: transparent; border: none;").arg(warnaMeta));
    meta->setAlignment(saya ? Qt::AlignRight : Qt::AlignLeft);
    QFrame* g = kotak(nama.toUtf8().constData(), vbox({teks, meta}, 4));
    g->setMaximumWidth(460); g->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    g->setAttribute(Qt::WA_StyledBackground, true); g->setStyleSheet(QString("QFrame#%1 { %2 }").arg(nama, gaya));
    return saya ? hbox({nullptr, g}) : hbox({g, nullptr});
}
void Jendela::kirimPesan(QLineEdit* inputPesan) {
    string isiPesan = keStd(inputPesan->text());
    if (!teksValid(isiPesan) || idSiswa.empty()) return cekSimpan(false);
    vector<string> semua = bacaBerkas("pesan.csv");
    semua.push_back(idSiswa + "," + (guru ? "G" : "O") + "," + keStd(QTime::currentTime().toString("HH:mm")) + "," + isiPesan);
    cekSimpan(simpanBerkas("pesan.csv", semua), "Pesan terkirim.");
}
QFrame* Jendela::buatRuangObrolan() {
    Siswa s = ambilSiswa(idSiswa);
    QString namaLawan = guru ? keQt(s.namaOrangTua) : "Wali Kelas " + keQt(kelas);
    QString ketLawan = guru ? keQt("Wali dari " + s.namaSiswa + " (" + s.idSiswa + ") · Telp: " + s.noTelepon)
                            : "Komunikasi langsung dengan Wali Kelas " + keQt(kelas);
    QVBoxLayout* tataPesan = vbox({}, 12);
    tataPesan->setContentsMargins(16, 16, 16, 16);
    int jumlah = 0;
    for (const auto& pesan : semuaBaris("pesan.csv")) {
        if (pesan[0] != idSiswa) continue;
        tataPesan->addLayout(buatGelembung(pesan));
        jumlah++;
    }
    if (jumlah == 0) {
        QLabel* kosong = lbl("Belum ada riwayat percakapan.\nKirim pesan pertama di bawah ini.", "redup");
        kosong->setAlignment(Qt::AlignCenter);
        tataPesan->addWidget(kosong);
    }
    tataPesan->addStretch();
    QWidget* isiGulir = new QWidget;
    isiGulir->setStyleSheet("background: transparent;"); isiGulir->setLayout(tataPesan);
    QScrollArea* gulir = new QScrollArea;
    gulir->setWidgetResizable(true); gulir->setFixedHeight(420); gulir->setWidget(isiGulir);
    QTimer::singleShot(10, gulir, [gulir] { gulir->verticalScrollBar()->setValue(gulir->verticalScrollBar()->maximum()); });
    QLineEdit* inPesan = input("", "Tulis pesan");
    connect(inPesan, &QLineEdit::returnPressed, this, [this, inPesan] { kirimPesan(inPesan); });
    Isi cepat = {lbl("Cepat:", "redup")};
    for (const QString& kalimat : guru
             ? QStringList{"Terima kasih atas informasinya.", "Baik akan segera kami tindak lanjuti.", "Mohon hadir tepat waktu besok."}
             : QStringList{"Terima kasih infonya Bu/Pak.", "Mohon izin ananda berhalangan hadir.", "Baik segera kami sampaikan ke ananda."})
        cepat.push_back(tombol(kalimat, [inPesan, kalimat] { inPesan->setText(kalimat); inPesan->setFocus(); }, "seg"));
    cepat.push_back(nullptr);
    QFrame* k = kartu({hbox({avatar(namaLawan, 42, guru ? "avatarHijau" : "avatarUtama"), {header(namaLawan, ketLawan), 1}, lencana("Aktif", "hijau")}, 12),
                       {kotak("areaObrolan", vbox({gulir}), 0, 0), 1}, hbox(cepat, 8),
                       hbox({{inPesan, 1}, tombol("Kirim Pesan", [this, inPesan] { kirimPesan(inPesan); }, guru ? "" : "hijau")}, 12)});
    k->setFixedHeight(600);
    return k;
}
void Jendela::halPesan() {
    Isi v;
    if (guru) v.push_back(buatDaftarKontak());
    v.push_back({buatRuangObrolan(), 1});
    layout->addLayout(hbox(v, 16));
}

// Halaman profil
void Jendela::profilAkun(QVBoxLayout* isi) {
    isi->addLayout(kepala("Informasi Akun", "Identitas akun aktif",
                          editProfil ? Isi{} : Isi{tombol("Ubah Profil", [this] { editProfil = true; muatUlang(); }, "lembut")}));
    Siswa s = ambilSiswa(idSiswa);
    if (!editProfil) {
        vector<std::pair<QString, QString>> baris = guru
            ? vector<std::pair<QString, QString>>{{"Nama Lengkap", keQt(nama)}, {"Username Login", keQt(user)}, {"Peran", "Wali Kelas"},
                {"Kelas Binaan", "Kelas " + keQt(kelas)}, {"Total Siswa Binaan", QString("%1 siswa").arg(siswaDiKelas().size())}}
            : vector<std::pair<QString, QString>>{{"Nama Wali Murid", keQt(s.namaOrangTua)}, {"No. Telepon / WA", keQt(s.noTelepon)},
                {"Nama Peserta Didik", keQt(s.namaSiswa)}, {"ID Siswa", keQt(s.idSiswa)}, {"Kelas", "Kelas " + keQt(s.kelas)}};
        for (const auto& b : baris) isi->addWidget(barisProfil(b.first, b.second));
        return;
    }
    Isi aksi;
    auto isian = [isi](const char* label, QLineEdit* e) { isi->addWidget(lbl(label, "tebal")); isi->addWidget(e); };
    if (guru) {
        QLineEdit* inNama = input(keQt(nama));
        isian("Nama Tampilan Wali Kelas", inNama);
        aksi.push_back(tombol("Simpan Perubahan", [this, inNama] {
            if (!teksValid(keStd(inNama->text()))) return cekSimpan(false);
            nama = keStd(inNama->text()); editProfil = false;
            cekSimpan(true, "Nama profil wali kelas diperbarui.");
        }));
    } else {
        QLineEdit* inOrtu = input(keQt(s.namaOrangTua)); QLineEdit* inTelp = input(keQt(s.noTelepon));
        isian("Nama Wali Murid", inOrtu); isian("No. Telepon / WhatsApp", inTelp);
        aksi.push_back(tombol("Simpan Perubahan", [this, s, inOrtu, inTelp] {
            Siswa baru = s;
            baru.namaOrangTua = keStd(inOrtu->text()); baru.noTelepon = keStd(inTelp->text());
            bool ok = ubahSiswa(s.idSiswa, baru);
            if (ok) { nama = baru.namaOrangTua; editProfil = false; }
            cekSimpan(ok, "Data kontak wali murid berhasil diperbarui.");
        }, "hijau"));
    }
    aksi.push_back(tombol("Batal", [this] { editProfil = false; muatUlang(); }, "lembut"));
    aksi.push_back(nullptr);
    isi->addLayout(hbox(aksi));
}
void Jendela::profilSandi(QVBoxLayout* isi) {
    isi->addLayout(header("Keamanan & Ganti Password", "Minimal 6 karakter dan tanpa tanda koma"));
    const char* label[] = {"Password Saat Ini", "Password Baru", "Konfirmasi Password Baru"};
    const char* petunjuk[] = {"Masukkan password saat ini", "Minimal 6 karakter", "Ketik ulang password baru"};
    vector<QLineEdit*> kolom;
    for (int i = 0; i < 3; i++) {
        kolom.push_back(input("", petunjuk[i])); kolom.back()->setEchoMode(QLineEdit::Password);
        isi->addWidget(lbl(label[i], "tebal")); isi->addWidget(kolom.back());
    }
    QCheckBox* tampil = new QCheckBox("Tampilkan karakter password");
    connect(tampil, &QCheckBox::toggled, this, [kolom](bool t) { for (QLineEdit* e : kolom) e->setEchoMode(t ? QLineEdit::Normal : QLineEdit::Password); });
    isi->addWidget(tampil);
    isi->addLayout(hbox({tombol("Simpan Password Baru", [this, kolom] {
        string akun = guru ? user : idSiswa, baru = keStd(kolom[1]->text());
        if (keStd(kolom[0]->text()) != ambilSandi(akun)) return peringatan("Password saat ini salah.");
        if (kolom[1]->text().trimmed().length() < 6 || !teksValid(baru)) return peringatan("Password baru minimal 6 karakter dan tanpa koma.");
        if (kolom[1]->text() != kolom[2]->text()) return peringatan("Konfirmasi password baru tidak sama.");
        cekSimpan(simpanSandi(akun, baru), "Password berhasil diubah.");
    }, guru ? "" : "hijau"), nullptr}));
}
QFrame* Jendela::buatKartuTema(const QString& judul, const QString& ket, bool untukGelap) {
    bool dipakai = (gelap == untukGelap);
    Isi atas = {{lbl(judul, "tebal"), 1}};
    if (dipakai) atas.push_back(lencana("Aktif", "hijau"));
    return kotak("baris", vbox({hbox(atas), lbl(ket, "redup", true),
        tombol(dipakai ? "Sedang Digunakan" : "Gunakan Tema Ini", [this, untukGelap] { gelap = untukGelap; terapkanTema(); muatUlang(); }, dipakai ? "hijau" : "lembut")}, 8), 16, 16);
}
void Jendela::profilTema(QVBoxLayout* isi) {
    isi->addLayout(header("Pengaturan Tampilan", "Pilih tema warna antarmuka"));
    isi->addLayout(hbox({buatKartuTema("Mode Terang (Light)", "Latar cerah lembut dengan kontras tinggi untuk penggunaan siang hari.", false),
                         buatKartuTema("Mode Gelap (Dark)", "Latar biru malam gelap untuk mengurangi silau pada ruangan minim cahaya.", true)}, 12));
}
void Jendela::halProfil() {
    QLabel* labelNama = lbl(keQt(nama), "subjudul");
    labelNama->setAlignment(Qt::AlignCenter);
    Isi kiri = {hbox({nullptr, avatar(keQt(nama).trimmed(), 72, guru ? "avatarUtama" : "avatarHijau"), nullptr}), labelNama,
                hbox({nullptr, lencana((guru ? "Wali Kelas · Kelas " : "Wali Murid · Kelas ") + keQt(kelas), guru ? "biru" : "hijau"), nullptr}), jeda(8)};
    const vector<std::pair<string, QString>> submenu = {{"akun", "Informasi Akun"}, {"pw", "Keamanan & Password"},
                                                        {"tema", "Pengaturan Tampilan"}, {"tentang", "Tentang Aplikasi"}};
    for (const auto& sub : submenu) {
        string kode = sub.first;
        QPushButton* b = tombol(sub.second, [this, kode] { subProfil = kode; editProfil = false; muatUlang(); },
                                subProfil == kode ? (guru ? "" : "hijau") : "lembut");
        b->setStyleSheet("text-align:left; padding:8px 12px;");
        kiri.push_back(b);
    }
    kiri.push_back(nullptr);
    kiri.push_back(tombol("Keluar dari Akun", [this] { keluar(); }, "merah"));
    QFrame* kartuKiri = kartu(kiri);
    kartuKiri->setFixedWidth(280);
    kartuKiri->layout()->setAlignment(Qt::AlignTop);
    QFrame* kartuKanan = kartu({});
    QVBoxLayout* isiKanan = static_cast<QVBoxLayout*>(kartuKanan->layout());
    if (subProfil == "akun") profilAkun(isiKanan);
    else if (subProfil == "pw") profilSandi(isiKanan);
    else if (subProfil == "tema") profilTema(isiKanan);
    else {
        isiKanan->addLayout(header("Tentang Aplikasi easyClass", "Sistem Informasi Manajemen & Komunikasi Wali Kelas – Wali Murid (Versi 1.0)"));
        const QString info[][2] = {{"Mata Kuliah", "Dasar Pemrograman (2026)"}, {"Jenis Proyek", "Proyek Akhir / UAS Semester"},
                                   {"Teknologi", "C++17 & Qt Widgets (Penyimpanan CSV Lokal)"}};
        for (const auto& b : info) isiKanan->addWidget(barisProfil(b[0], b[1]));
        isiKanan->addWidget(lbl("Tim Pengembang", "tebal"));
        const QString tim[][2] = {{"26032014051", "BRENDI IZZUL HAQ — UI/UX Designer & GUI"},
                                  {"26032014075", "ANANDA RIZKY PRATAMA — Programmer & Integrator"},
                                  {"26032014020", "PARASIKA PUTRI KALIMASAHADA — Dokumentator & QC"}};
        for (const auto& b : tim) isiKanan->addWidget(barisProfil(b[0], b[1]));
    }
    isiKanan->addStretch();
    layout->addLayout(hbox({kartuKiri, {kartuKanan, 1}}, 16));
}

// Navigasi dan login
QStringList Jendela::daftarMenu() {
    if (guru) return {"Beranda", "Data Siswa", "Absensi", "Izin", "Tugas Harian", "Pengumuman", "Ringkasan", "Pesan", "Profil"};
    return {"Beranda", "Kehadiran", "Ajukan Izin", "Tugas", "Pengumuman", "Pesan", "Profil"};
}
void Jendela::tampilkanHalaman(int nomorMenu) {
    if (nomorMenu < 0 || !isi) return;
    QString menu = daftarMenu()[nomorMenu];
    QWidget* konten = new QWidget;
    konten->setObjectName("latarUtama");
    layout = new QVBoxLayout(konten);
    layout->setContentsMargins(28, 24, 28, 32); layout->setSpacing(16);
    QString sub = guru ? QDate::currentDate().toString("dddd, dd MMMM yyyy") : "Murid: " + keQt(ambilSiswa(idSiswa).namaSiswa);
    layout->addLayout(hbox({{vbox({lbl(menu, "judul"), lbl(sub, "redup")}, 4), 1}, lencana("Kelas " + keQt(kelas), "biru"),
                            tombol("Keluar", [this] { keluar(); }, "merah")}));
    using Hal = void (Jendela::*)();
    static const std::map<QString, Hal> halaman = {
        {"Beranda", &Jendela::halBeranda}, {"Data Siswa", &Jendela::halSiswa}, {"Absensi", &Jendela::halAbsensi},
        {"Kehadiran", &Jendela::halKehadiran}, {"Izin", &Jendela::halIzin}, {"Ajukan Izin", &Jendela::halIzin},
        {"Tugas Harian", &Jendela::halTugas}, {"Tugas", &Jendela::halTugas}, {"Pengumuman", &Jendela::halPengumuman},
        {"Ringkasan", &Jendela::halRingkasan}, {"Pesan", &Jendela::halPesan}, {"Profil", &Jendela::halProfil}};
    auto hal = halaman.find(menu);
    if (hal != halaman.end()) (this->*hal->second)();
    layout->addStretch();
    QScrollArea* gulir = new QScrollArea;
    gulir->setWidgetResizable(true); gulir->setWidget(konten);
    while (QLayoutItem* lama = isi->layout()->takeAt(0)) { if (lama->widget()) lama->widget()->deleteLater(); delete lama; }
    isi->layout()->addWidget(gulir);
}
void Jendela::masukDashboard(bool sebagaiGuru, const string& id, const string& kls, const string& nm, const string& username) {
    guru = sebagaiGuru; idSiswa = id; kelas = kls; nama = nm; user = username;
    kataCari.clear(); tmpAbsen.clear(); tmpKet.clear();
    subProfil = "akun"; editProfil = false;
    vector<Siswa> sekelas = siswaDiKelas();
    if (guru && !sekelas.empty()) idSiswa = sekelas[0].idSiswa;
    nav = new QListWidget;
    nav->setObjectName("menu"); nav->setFocusPolicy(Qt::NoFocus); nav->setCursor(Qt::PointingHandCursor);
    nav->addItems(daftarMenu());
    QFrame* samping = kotak("sidebar", vbox({logoAtauMerek(38), jeda(12), lbl("Menu utama", "keteranganSamping"), nav}, 8));
    samping->layout()->setContentsMargins(16, 24, 16, 16);
    samping->setFixedWidth(240);
    isi = new QWidget;
    isi->setObjectName("latarUtama");
    (new QVBoxLayout(isi))->setContentsMargins(0, 0, 0, 0);
    setCentralWidget(wadah(hbox({samping, {isi, 1}}, 0)));
    connect(nav, &QListWidget::currentRowChanged, this, [this](int nomor) { tampilkanHalaman(nomor); });
    nav->setCurrentRow(0);
}
void Jendela::prosesLoginGuru(const string& username, const string& sandi) {
    string kecil = keStd(keQt(username).toLower());
    for (const AkunGuru& g : DAFTAR_GURU) {
        if (g.username != kecil) continue;
        if (sandi != ambilSandi(g.username)) return peringatan("Password salah.");
        QTimer::singleShot(0, this, [this, g] { masukDashboard(true, "", g.kelas, g.nama, g.username); });
        return;
    }
    peringatan("Username wali kelas tidak ditemukan.");
}
void Jendela::prosesLoginWali(const string& idInput, const string& sandi) {
    string id = keStd(keQt(idInput).toUpper());
    if (!cekIdSiswa(id)) return peringatan("ID siswa tidak ditemukan.");
    if (sandi != ambilSandi(id)) return peringatan("Password salah.");
    Siswa s = ambilSiswa(id);
    QTimer::singleShot(0, this, [this, s] { masukDashboard(false, s.idSiswa, s.kelas, s.namaOrangTua); });
}
static QFrame* panelHero() {
    Isi v = {logoAtauMerek(54), nullptr, lbl("Portal sekolah dan wali murid", "heroTag"), lbl("Komunikasi kelas\nlebih rapi dan tenang", "heroJudul"),
             lbl("Pantau kehadiran harian, pengajuan izin digital, tugas, serta pengumuman kelas dalam satu aplikasi.", "heroIsi", true), jeda(8)};
    const QString fitur[][2] = {{"Absensi & Rekap Otomatis", "Kehadiran tercatat harian tanpa rekap manual."},
                                {"Izin Digital dengan Bukti", "Wali murid lampirkan surat izin langsung dari rumah."},
                                {"Pengumuman Terpantau", "Status baca tiap wali murid terlihat jelas."}};
    for (const auto& f : fitur) v.push_back(kotak("heroFitur", vbox({lbl(f[0], "heroFiturJudul"), lbl(f[1], "heroFiturIsi")}, 4)));
    v.push_back(nullptr);
    v.push_back(lbl("easyClass v1.0 · Mata Kuliah Dasar Pemrograman 2026", "heroKaki"));
    return kotak("panelHero", vbox(v, 18), 56, 48);
}
Jendela::Jendela() {
    terapkanTema();
    siapkanDataAwal();
}
void Jendela::tampilkanLogin() {
    loginGuru = true;
    QPushButton* tbGuru = tombol("Wali Kelas", [] {}); QPushButton* tbWali = tombol("Wali Murid", [] {}, "lembut");
    QLabel* labelUser = lbl("Username Wali Kelas", "tebal");
    QLineEdit* inUser = input("bu.sari", "Contoh: bu.sari"); QLineEdit* inSandi = input(SANDI_BAWAAN, "Masukkan password");
    inSandi->setEchoMode(QLineEdit::Password);
    QCheckBox* tampil = new QCheckBox("Tampilkan password");
    connect(tampil, &QCheckBox::toggled, this, [inSandi](bool t) { inSandi->setEchoMode(t ? QLineEdit::Normal : QLineEdit::Password); });
    auto proses = [this, inUser, inSandi] {
        string username = keStd(inUser->text()), sandi = keStd(inSandi->text());
        if (username.empty()) return peringatan("Isi username atau ID siswa terlebih dahulu.");
        if (loginGuru) prosesLoginGuru(username, sandi);
        else prosesLoginWali(username, sandi);
    };
    QPushButton* masuk = tombol("Masuk ke Dashboard", proses);
    masuk->setMinimumHeight(42);
    connect(inUser, &QLineEdit::returnPressed, this, proses);
    connect(inSandi, &QLineEdit::returnPressed, this, proses);
    auto pilihPeran = [this, tbGuru, tbWali, labelUser, inUser, masuk](bool g) {
        loginGuru = g;
        tbGuru->setObjectName(g ? "" : "lembut");
        tbWali->setObjectName(g ? "lembut" : "hijau");
        masuk->setObjectName(g ? "" : "hijau");
        labelUser->setText(g ? "Username Wali Kelas" : "ID Siswa");
        inUser->setText(g ? "bu.sari" : "S001");
        inUser->setPlaceholderText(g ? "Contoh: bu.sari" : "Contoh: S001");
        for (QPushButton* b : {tbGuru, tbWali, masuk}) { b->style()->unpolish(b); b->style()->polish(b); }
    };
    connect(tbGuru, &QPushButton::clicked, this, [pilihPeran] { pilihPeran(true); });
    connect(tbWali, &QPushButton::clicked, this, [pilihPeran] { pilihPeran(false); });
    QLabel* judul = lbl("Masuk ke easyClass");
    judul->setStyleSheet("font-size:20px; font-weight:600;");
    QFrame* bantuan = kotak("baris", vbox({lbl("Akun Uji Coba (Password: 12345678)", "tebal"),
        lbl("• Wali Kelas: bu.sari (3B), pak.budi (3A), bu.rina (3C)\n• Wali Murid: S001 s.d. S010", "redup")}, 4));
    QFrame* kartuLogin = kartu({judul, lbl("Masuk sesuai peran akun", "redup"), kotak("baris", hbox({{tbGuru, 1}, {tbWali, 1}}, 4), 4, 4),
        jeda(4), labelUser, inUser, lbl("Password", "tebal"), inSandi, tampil, jeda(4), masuk, jeda(6), bantuan});
    kartuLogin->setFixedWidth(410);
    kartuLogin->layout()->setContentsMargins(32, 32, 32, 32);
    QVBoxLayout* tataKanan = vbox({kartuLogin});
    tataKanan->setAlignment(Qt::AlignCenter);
    QWidget* kanan = new QWidget;
    kanan->setObjectName("latarUtama"); kanan->setLayout(tataKanan);
    tataKanan->setContentsMargins(32, 32, 32, 32);
    setCentralWidget(wadah(hbox({{panelHero(), 11}, {kanan, 10}}, 0)));
}
