#include "ui/jendela.h"
#include "ui/seed.h"
#include "ui/responsif.h"
#include <algorithm>
#include <QUuid>
#include <QResizeEvent>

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
// Grid sederhana: kolom yang sama lebar, item terakhir boleh memenuhi sisa baris.
static QGridLayout* grid(const Isi& v, int kolom, int jarak = 8) {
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
static QBoxLayout* susun(const Isi& v, bool vertikal, int jarak = 8) {
    if (vertikal) return vbox(v, jarak);
    return hbox(v, jarak);
}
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
    l->setTextFormat(Qt::PlainText);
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
static QVBoxLayout* header(const QString& judul, const QString& ket = "") {
    Isi v;
    if (!judul.isEmpty()) v.push_back(lbl(judul, "subjudul", true));
    if (!ket.isEmpty()) v.push_back(lbl(ket, "redup", true));
    return vbox(v, 4);
}
// Judul + keterangan di kiri (melebar), lalu tombol aksi di kanan.
static QHBoxLayout* kepala(const QString& judul, const QString& ket, const Isi& aksi = {}, int jarak = -1) {
    Isi v;
    if (judul.isEmpty() && ket.isEmpty()) v.push_back(nullptr);
    else v.push_back({header(judul, ket), 1});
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
    t->setMinimumHeight(std::min(420, std::max(140, (int)baris.size() * 40 + 46)));
    for (int i = 0; i < (int)baris.size(); i++)
        for (int j = 0; j < baris[i].size(); j++) t->setItem(i, j, new QTableWidgetItem(baris[i][j]));
    return t;
}
static QFrame* barisInfo(const QString& judul, const QString& ket, const Isi& kanan = {}, bool mobile = false) {
    Isi teks = {lbl(judul, "tebal", true)};
    if (!ket.isEmpty()) teks.push_back(lbl(ket, "redup", true));
    Isi v = {{vbox(teks, 4), 1}};
    v.insert(v.end(), kanan.begin(), kanan.end());
    return kotak("baris", susun(v, mobile));
}
static QFrame* barisProfil(const QString& label, const QString& nilai, bool mobile) {
    QLabel* kiri = lbl(label, "redup");
    if (!mobile) kiri->setFixedWidth(170);
    return kotak("baris", susun({kiri, {lbl(nilai, "tebal", true), 1}}, mobile));
}
struct Angka { QString label, nilai, warna; int persen = -1; };
static QGridLayout* barisAngka(const vector<Angka>& data, int kolom) {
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
        if (!k.empty() && normalisasiKelas(k) == normalisasiKelas(kelas)) hasil.push_back(x);
    }
    return hasil;
}

// Data per kelas
vector<Siswa> Jendela::siswaDiKelas() {
    vector<Siswa> hasil;
    string target = normalisasiKelas(kelas);
    for (const Siswa& s : cariSiswa("")) if (normalisasiKelas(s.kelas) == target) hasil.push_back(s);
    return hasil;
}
Siswa Jendela::ambilSiswa(const string& id) { for (const Siswa& s : cariSiswa("")) if (s.idSiswa == id) return s; return Siswa{}; }
vector<Tugas> Jendela::tugasDiKelas() { return saringKelas(daftarTugas(), "tugas_kelas.csv", kelas, [](const Tugas& t) { return t.idTugas; }); }
vector<Pengumuman> Jendela::pengumumanDiKelas() {
    return saringKelas(daftarPengumuman(), "info_kelas.csv", kelas, [](const Pengumuman& p) { return p.idPengumuman; });
}
vector<vector<string>> Jendela::barisKelasIni(const string& namaBerkas) {
    vector<vector<string>> hasil;
    string target = normalisasiKelas(kelas);
    for (const auto& k : semuaBaris(namaBerkas)) if (normalisasiKelas(ambilSiswa(k[1]).kelas) == target) hasil.push_back(k);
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
void Jendela::gulirKeAtas() {
    if (!isi || !isi->layout()->count()) return;
    QScrollArea* area = qobject_cast<QScrollArea*>(isi->layout()->itemAt(0)->widget());
    if (area) area->verticalScrollBar()->setValue(0);
}
void Jendela::muatUlang() {
    QTimer::singleShot(0, this, [this] { if (nav && isi) tampilkanHalaman(nav->currentRow()); });
}
void Jendela::keluar() {
    if ((!tmpAbsen.empty() || !tmpKet.empty()) &&
        QMessageBox::question(this, "Keluar", "Buang absensi yang belum disimpan?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    QTimer::singleShot(0, this, [this] { tampilkanLogin(); });
}
void Jendela::cekSimpan(bool berhasil, const QString& pesanSukses) {
    if (!berhasil) {
        peringatan("Gagal menyimpan. Periksa isian dan akses folder data.");
        return;
    }
    statusBar()->showMessage(pesanSukses, 2500);
    muatUlang();
}

// Dialog isian
bool Jendela::dialogForm(const QString& judul, const vector<std::pair<QString, QWidget*>>& isian) {
    QDialog dialog(this);
    dialog.setWindowTitle(judul);
    dialog.setMinimumWidth(mobile ? 280 : 400);
    QFormLayout* form = new QFormLayout(&dialog);
    form->setSpacing(12); form->setContentsMargins(20, 20, 20, 20);
    if (mobile) form->setRowWrapPolicy(QFormLayout::WrapAllRows);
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
    if (!dialogForm(baru ? "Tambah Siswa" : "Ubah Siswa", {{"ID Siswa", inId}, {"Nama Siswa", inNama},
            {"Nama Wali Murid", inOrtu}, {"No. Telepon", inTelp}})) return;
    Siswa siswa{keStd(inId->text().toUpper()), keStd(inNama->text()), kelas,
                keStd(inOrtu->text()), keStd(inTelp->text())};
    bool ok = baru ? tambahSiswa(siswa) : ubahSiswa(idLama, siswa);
    cekSimpan(ok, baru ? "Siswa ditambahkan. Atur password melalui tombol Password." : "Data siswa diperbarui.");
}
void Jendela::dialogAturSandi(const string& id, const string& namaSiswa) {
    QLineEdit* inSandi = input("", "Minimal 6 karakter");
    inSandi->setEchoMode(QLineEdit::Password);
    QLineEdit* ulang = input();
    ulang->setEchoMode(QLineEdit::Password);
    if (!dialogForm("Password · " + keQt(namaSiswa), {{"Password Baru", inSandi}, {"Konfirmasi", ulang}})) return;
    if (inSandi->text().trimmed().length() < 6 || !teksValid(keStd(inSandi->text())))
        return peringatan("Password minimal 6 karakter, tanpa koma.");
    if (inSandi->text() != ulang->text()) return peringatan("Konfirmasi password tidak sama.");
    cekSimpan(simpanSandi(id, keStd(inSandi->text())), "Password diperbarui.");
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
        tbBukti->setText("Bukti dipilih");
        tbBukti->setToolTip(QFileInfo(jalur).fileName());
    });
    if (!dialogForm("Ajukan Izin", {{"Tanggal", inTgl}, {"Jenis", jenis}, {"Alasan", inAlasan}, {"Bukti (wajib)", tbBukti}})) return;
    QString jalur = tbBukti->property("jalur").toString();
    if (jalur.isEmpty()) return peringatan("Lampirkan foto atau PDF sebagai bukti izin.");
    if (!teksValid(keStd(inAlasan->text()))) return peringatan("Isi alasan tanpa tanda koma.");
    QString ekstensi = QFileInfo(jalur).suffix().toLower();
    if (!QStringList{"png", "jpg", "jpeg", "pdf"}.contains(ekstensi))
        return peringatan("Bukti harus berupa foto atau PDF.");
    string berkas = keStd(QUuid::createUuid().toString(QUuid::WithoutBraces) + "." + ekstensi);
    QDir dir;
    if (!dir.mkpath(keQt(folderData + "/bukti"))) return cekSimpan(false);
    QString tujuan = keQt(folderData + "/bukti/" + berkas);
    if (!QFile::copy(jalur, tujuan)) return peringatan("Bukti gagal disalin.");
    bool ok = ajukanIzin(idSiswa, keStd(inTgl->date().toString("yyyy-MM-dd")),
                        keStd(inAlasan->text()), keStd(jenis->currentText()), berkas);
    if (!ok) {
        QFile::remove(tujuan);
        return peringatan("Izin gagal dikirim. Periksa data atau pengajuan pada tanggal yang sama.");
    }
    cekSimpan(true, "Izin dikirim.");
}
void Jendela::dialogTambahTugas() {
    QComboBox* mapel = new QComboBox;
    mapel->setEditable(true); mapel->addItems({"Matematika", "B. Indonesia", "IPAS", "PJOK", "Seni Budaya"});
    QLineEdit* inDesk = input();
    QDateEdit* inTenggat = tglEdit(QDate::currentDate().addDays(2));
    if (!dialogForm("Tambah Tugas Harian", {{"Mata Pelajaran", mapel}, {"Deskripsi Tugas", inDesk}, {"Tenggat", inTenggat}})) return;
    bool ok = tambahTugas(keStd(mapel->currentText()), keStd(inDesk->text()), keStd(inTenggat->date().toString("yyyy-MM-dd")), kelas);
    cekSimpan(ok, "Tugas baru berhasil ditambahkan.");
}
void Jendela::dialogBuatPengumuman() {
    QLineEdit* inJudul = input(); QLineEdit* inIsi = input();
    QComboBox* prioritas = new QComboBox;
    prioritas->addItems({"Penting", "Sedang", "Biasa"});
    if (!dialogForm("Buat Pengumuman Kelas", {{"Judul", inJudul}, {"Isi Pengumuman", inIsi}, {"Prioritas", prioritas}})) return;
    bool ok = buatPengumuman(keStd(inJudul->text()), keStd(inIsi->text()), keStd(prioritas->currentText()), kelas);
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
                                  {"Persentase Hadir", QString("%1%").arg(persen), "", persen}}, kolomStat));
}
void Jendela::ringkasanSiswa(const string& id) {
    tambahKartuKehadiran(id);
    layout->addWidget(kartuDaftar("Tugas", "Belum ada tugas.", tugasDiKelas(), 3, [this](const Tugas& t) {
        return barisInfo(keQt(t.mataPelajaran), keQt(t.deskripsi), {lencana("Tenggat " + tanggalIndonesia(t.tenggatWaktu), "biru")}, mobile);
    }));
    layout->addWidget(kartuDaftar("Pengumuman terbaru", "Belum ada pengumuman.", pengumumanDiKelas(), 2, [this](const Pengumuman& p) {
        return barisInfo(keQt(p.judul), keQt(p.isiPengumuman), {lencana(keQt(p.prioritas), jenisStatus(p.prioritas))}, mobile);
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
        if (!bukti.empty() && QFileInfo(keQt(bukti)).fileName() == keQt(bukti))
            kanan.push_back(tombol("Lihat Bukti", [this, bukti] {
                QString path = keQt(folderData + "/bukti/" + bukti);
                if (!QFileInfo(path).isFile() || !QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
                    peringatan("Bukti tidak dapat dibuka.");
            }, "lembut"));
        kanan.push_back(lencana(keQt(status), jenisStatus(status)));
        if (guru && status == "Menunggu") {
            kanan.push_back(tombol("Setujui", [this, idIzin] {
                cekSimpan(prosesPersetujuanIzin(idIzin, "Disetujui"), "Izin disetujui.");
            }, "hijau"));
            kanan.push_back(tombol("Tolak", [this, idIzin] { cekSimpan(prosesPersetujuanIzin(idIzin, "Ditolak"), "Pengajuan izin ditolak."); }, "merah"));
        }
        v.push_back(barisInfo(judul, keQt(iz[3]), kanan, mobile));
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
    layout->addLayout(barisAngka({{"Jumlah Siswa", QString::number((int)siswaDiKelas().size()), warna.utama},
                                  {"Hadir · " + tanggalIndonesia(terakhir), QString::number(hadir), warna.hijau},
                                  {"Izin Menunggu", QString::number((int)menunggu.size()), warna.kuning},
                                  {"Pengumuman", QString::number((int)pengumumanDiKelas().size()), ""}}, kolomStat));
    layout->addWidget(kartu({lbl("Izin menunggu", "subjudul"),
                             buatDaftarIzin(menunggu)}));
    layout->addWidget(kartu({lbl("Aksi cepat", "subjudul"),
                             susun({tombol("Catat Absensi", [this] { nav->setCurrentRow(2); }),
                                   tombol("Buat Pengumuman", [this] { dialogBuatPengumuman(); }, "lembut"),
                                   tombol("Beri Tugas", [this] { dialogTambahTugas(); }, "lembut")}, mobile, 12)}));
}
void Jendela::halSiswa() {
    QLineEdit* cari = input(kataCari, "Cari siswa");
    vector<Siswa> daftar = siswaDiKelas();
    auto buatAksi = [this](const Siswa& s) {
        string id = s.idSiswa, nm = s.namaSiswa;
        return Isi{tombol("Ubah", [this, id] { dialogFormSiswa(id); }, "lembut"),
                   tombol("Password", [this, id, nm] { dialogAturSandi(id, nm); }, "lembut"),
                   tombol("Hapus", [this, id, nm] {
                       if (QMessageBox::question(this, "Hapus Siswa", "Hapus data " + keQt(nm) + " beserta riwayatnya?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
                           bool ok = hapusSiswa(id);
                           if (ok) { tmpAbsen.erase(id); tmpKet.erase(id); }
                           cekSimpan(ok, "Data siswa dihapus.");
                       }
                   }, "merah")};
    };
    QTableWidget* tbl = nullptr;
    vector<QFrame*> kartuSiswa;
    QWidget* daftarWidget = nullptr;
    if (mobile) {
        Isi baris;
        for (const Siswa& s : daftar) {
            QFrame* k = kotak("baris", vbox({
                lbl(keQt(s.namaSiswa), "tebal", true),
                lbl(keQt(s.idSiswa + " · " + s.namaOrangTua), "redup", true),
                lbl(keQt(s.noTelepon), "redup", true),
                grid(buatAksi(s), 2)}, 8));
            kartuSiswa.push_back(k);
            baris.push_back(k);
        }
        daftarWidget = wadah(vbox(baris, 8));
    } else {
        vector<QStringList> data;
        for (const Siswa& s : daftar)
            data.push_back({keQt(s.idSiswa), keQt(s.namaSiswa), keQt(s.namaOrangTua), keQt(s.noTelepon)});
        tbl = tabel({"ID", "Nama Siswa", "Orang Tua", "Telepon", "Aksi"}, data);
        tbl->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        tbl->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
        tbl->setMinimumHeight(std::min(440, std::max(180, (int)daftar.size() * 48 + 46)));
        for (int i = 0; i < (int)daftar.size(); i++) {
            QWidget* aksi = wadah(hbox(buatAksi(daftar[i]), 8));
            aksi->layout()->setContentsMargins(4, 4, 4, 4);
            tbl->setCellWidget(i, 4, aksi);
            tbl->setRowHeight(i, 48);
        }
        daftarWidget = tbl;
    }
    QLabel* jumlah = lbl("", "redup");
    auto saring = [this, tbl, kartuSiswa, daftar, jumlah](const QString& q) {
        kataCari = q;
        int terlihat = 0;
        for (int i = 0; i < (int)daftar.size(); i++) {
            const Siswa& s = daftar[i];
            bool cocok = keQt(s.idSiswa + " " + s.namaSiswa + " " + s.namaOrangTua).contains(q, Qt::CaseInsensitive);
            if (tbl) tbl->setRowHidden(i, !cocok);
            else kartuSiswa[i]->setVisible(cocok);
            if (cocok) terlihat++;
        }
        jumlah->setText(QString("%1 siswa").arg(terlihat));
    };
    connect(cari, &QLineEdit::textChanged, this, saring);
    layout->addWidget(kartu({susun({{cari, 1}, tombol("Tambah Siswa", [this] { dialogFormSiswa(""); })}, mobile, 12), jumlah, daftarWidget}));
    saring(kataCari);
}
void Jendela::simpanAbsensi(const string& tanggal) {
    std::map<string, string> tersimpan = statusTersimpanPada(tanggal);
    int berhasil = 0, gagal = 0;
    vector<Siswa> daftar = siswaDiKelas();
    // Cek semua keterangan lebih dulu agar input salah tidak tersimpan sebagian.
    for (const Siswa& s : daftar) {
        string status = statusAktif(s.idSiswa, tersimpan);
        string ket = keteranganAktif(s.idSiswa, tanggal);
        if (status != "Hadir" && !ket.empty() && !teksValid(ket))
            return peringatan("Keterangan tidak boleh mengandung tanda koma.");
    }
    for (const Siswa& s : daftar) {
        if (!tmpAbsen.count(s.idSiswa) && !tmpKet.count(s.idSiswa)) continue;
        string status = statusAktif(s.idSiswa, tersimpan);
        if (status.empty()) continue;
        string ket = status != "Hadir" ? keteranganAktif(s.idSiswa, tanggal) : "";
        if (catatAbsensi(s.idSiswa, tanggal, status, ket)) {
            berhasil++;
            tmpAbsen.erase(s.idSiswa);
            tmpKet.erase(s.idSiswa);
        } else {
            gagal++;
        }
    }
    if (gagal > 0) {
        peringatan(QString("%1 tersimpan, %2 gagal. Coba simpan kembali.").arg(berhasil).arg(gagal));
        muatUlang();
    } else if (berhasil > 0) {
        cekSimpan(true, QString("Absensi %1 siswa disimpan.").arg(berhasil));
    } else {
        statusBar()->showMessage("Tidak ada perubahan absensi.", 2500);
    }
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
                                  {"Persentase Hadir", QString("%1%").arg(persen), "", persen}}, kolomStat));
    bool ubah = !tmpAbsen.empty() || !tmpKet.empty();
    QString ket = QString("%1/%2 diisi").arg(total - belum).arg(total);
    if (ubah) ket += " · Belum disimpan";
    QDateEdit* pilihTgl = tglEdit(tanggalAbsensi);
    connect(pilihTgl, &QDateEdit::dateChanged, this, [this, pilihTgl](const QDate& d) {
        if ((!tmpAbsen.empty() || !tmpKet.empty()) &&
            QMessageBox::question(this, "Ganti tanggal", "Buang perubahan absensi?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            QSignalBlocker blocker(pilihTgl);
            pilihTgl->setDate(tanggalAbsensi);
            return;
        }
        tanggalAbsensi = d; tmpAbsen.clear(); tmpKet.clear(); muatUlang();
    });
    Isi aksi = {tombol("Semua Hadir", [this, daftar] {
        for (const Siswa& s : daftar) tmpAbsen[s.idSiswa] = "Hadir";
        muatUlang();
    }, "hijau")};
    if (ubah) aksi.push_back(tombol("Batalkan", [this] { tmpAbsen.clear(); tmpKet.clear(); muatUlang(); }, "lembut"));
    Isi v;
    if (mobile) {
        v.push_back(lbl(ket, "subjudul", true));
        v.push_back(pilihTgl);
        v.push_back(grid(aksi, 2));
    } else {
        aksi.push_back(pilihTgl);
        v.push_back(kepala(ket, "", aksi, 8));
    }
    for (const Siswa& s : daftar) {
        string st = statusAktif(s.idSiswa, tersimpan), id = s.idSiswa;
        Isi atas = {avatar(keQt(s.namaSiswa), 36, "avatarUtama"),
                    {vbox({lbl(keQt(s.namaSiswa), "tebal", true), lbl(keQt(s.idSiswa + " · Wali: " + s.namaOrangTua), "redup", true)}, 4), 1}};
        if (st.empty() && !mobile) atas.push_back(lencana("Belum diisi", "kuning"));
        Isi pilihanStatus;
        for (const char* pilihan : semuaStatus) {
            QPushButton* b = tombol(pilihan, [this, id, pilihan] { tmpAbsen[id] = pilihan; muatUlang(); },
                                    QString("seg") + (st == pilihan ? pilihan : ""));
            b->setMinimumHeight(32);
            pilihanStatus.push_back(b);
        }
        if (!mobile) atas.insert(atas.end(), pilihanStatus.begin(), pilihanStatus.end());
        Isi baris = {hbox(atas, 8)};
        if (mobile) {
            if (st.empty()) baris.push_back(lencana("Belum diisi", "kuning"));
            baris.push_back(grid(pilihanStatus, 2));
        }
        if (!st.empty() && st != "Hadir") {
            QLineEdit* inKet = input(keQt(keteranganAktif(id, tgl)), "Keterangan (opsional, tanpa koma)");
            connect(inKet, &QLineEdit::textChanged, this, [this, id](const QString& t) { tmpKet[id] = keStd(t); });
            baris.push_back(inKet);
        }
        v.push_back(kotak("baris", vbox(baris, 8)));
    }
    if (daftar.empty()) v.push_back(lbl("Belum ada siswa.", "redup"));
    QPushButton* simpan = tombol("Simpan Absensi", [this, tgl] { simpanAbsensi(tgl); });
    simpan->setEnabled(ubah || !daftar.empty());
    if (mobile) v.push_back(simpan);
    else v.push_back(hbox({simpan, nullptr}));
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
        if (ket.empty()) ket = "—";
        data.push_back({tanggalIndonesia(a[2]), keQt(a[3]), keQt(ket)});
    }
    Isi v = {lbl("Riwayat Kehadiran", "subjudul")};
    if (mobile) {
        for (const QStringList& a : data)
            v.push_back(barisInfo(a[0], a[2], {lencana(a[1], jenisStatus(keStd(a[1])))}, true));
        if (data.empty()) v.push_back(lbl("Belum ada riwayat.", "redup"));
    } else v.push_back(tabel({"Tanggal", "Status", "Keterangan"}, data));
    layout->addWidget(kartu(v));
}

// Halaman izin, tugas, pengumuman, ringkasan
void Jendela::halIzin() {
    if (guru) {
        layout->addWidget(kartu({buatDaftarIzin(barisKelasIni("izin.csv"))}));
        return;
    }
    layout->addLayout(hbox({nullptr, tombol("Ajukan Izin", [this] { dialogAjukanIzin(); }, "hijau")}));
    vector<vector<string>> izinSaya;
    for (const auto& k : semuaBaris("izin.csv")) if (k[1] == idSiswa) izinSaya.push_back(k);
    layout->addWidget(kartu({lbl("Riwayat Pengajuan", "subjudul"), buatDaftarIzin(izinSaya)}));
}
void Jendela::halTugas() {
    Isi v;
    if (guru) v.push_back(hbox({nullptr, tombol("Tambah Tugas", [this] { dialogTambahTugas(); })}));
    vector<Tugas> daftar = tugasDiKelas();
    if (daftar.empty()) v.push_back(lbl("Belum ada tugas untuk kelas " + keQt(kelas) + ".", "redup"));
    for (const Tugas& t : daftar) {
        Isi kanan = {lencana("Tenggat " + tanggalIndonesia(t.tenggatWaktu), "biru")};
        string id = t.idTugas;
        if (guru) kanan.push_back(tombol("Hapus", [this, id] {
            if (QMessageBox::question(this, "Hapus tugas", "Hapus tugas ini?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
                cekSimpan(hapusTugas(id), "Tugas dihapus.");
        }, "merah"));
        v.push_back(barisInfo(keQt(t.mataPelajaran), keQt(t.deskripsi), kanan, mobile));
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
        isiKartu->addWidget(lbl(QString("%1 dari %2 wali murid sudah membaca").arg(sudah).arg(total), "redup", true));
        isiKartu->addWidget(batang(total > 0 ? sudah * 100 / total : 0));
        if (!belum.isEmpty()) isiKartu->addWidget(lbl("Belum membaca: " + belum.join(", "), "redup", true));
    } else if (sudahMembaca(p.idPengumuman, idSiswa)) {
        isiKartu->addWidget(lencana("Sudah dibaca", "hijau"));
    } else {
        string id = p.idPengumuman;
        QPushButton* b = tombol("Tandai Dibaca", [this, id] {
            cekSimpan(konfirmasiBaca(id, idSiswa), "Konfirmasi tercatat.");
        }, "hijau");
        b->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        isiKartu->addWidget(b);
    }
}
void Jendela::halPengumuman() {
    Isi v;
    if (guru) v.push_back(hbox({nullptr, tombol("Buat Pengumuman", [this] { dialogBuatPengumuman(); })}));
    vector<Siswa> siswa = siswaDiKelas();
    vector<Pengumuman> daftar = pengumumanDiKelas();
    if (daftar.empty()) v.push_back(lbl("Belum ada pengumuman.", "redup"));
    for (const Pengumuman& p : daftar) {
        Isi kepalaBaris = {{lbl(keQt(p.judul), "tebal", true), 1}, lencana(keQt(p.prioritas), jenisStatus(p.prioritas))};
        string id = p.idPengumuman;
        if (guru) kepalaBaris.push_back(tombol("Hapus", [this, id] {
            if (QMessageBox::question(this, "Hapus pengumuman", "Hapus pengumuman ini?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
                cekSimpan(hapusPengumuman(id), "Pengumuman dihapus.");
        }, "merah"));
        QVBoxLayout* isiBaris = vbox({susun(kepalaBaris, mobile), lbl(keQt(p.isiPengumuman), "", true), lbl(tanggalIndonesia(p.tanggal), "redup")}, 8);
        tambahStatusBaca(isiBaris, p, siswa);
        v.push_back(kotak("baris", isiBaris));
    }
    layout->addWidget(kartu(v));
}
void Jendela::halRingkasan() {
    QComboBox* pilih = new QComboBox;
    if (mobile) {
        pilih->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        pilih->setMinimumContentsLength(12);
    }
    for (const Siswa& s : siswaDiKelas()) pilih->addItem(keQt(s.namaSiswa + " (" + s.idSiswa + ")"), keQt(s.idSiswa));
    int urutan = pilih->findData(keQt(idSiswa));
    if (urutan >= 0) pilih->setCurrentIndex(urutan);
    else if (pilih->count() > 0) idSiswa = keStd(pilih->currentData().toString());
    connect(pilih, QOverload<int>::of(&QComboBox::activated), this, [this, pilih](int) {
        idSiswa = keStd(pilih->currentData().toString());
        muatUlang();
    });
    if (pilih->count() == 0) {
        idSiswa.clear();
        delete pilih;
        layout->addWidget(kartu({lbl("Belum ada siswa.", "redup")}));
        return;
    }
    layout->addWidget(kartu({susun({lbl("Siswa", "tebal"), {pilih, 1}}, mobile)}));
    ringkasanSiswa(idSiswa);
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
    Isi v;
    if (mobile) {
        v = {lbl("Rekap Ketidakhadiran", "subjudul", true), filter};
        for (const QStringList& a : data)
            v.push_back(barisInfo(a[1] + " · " + a[0], a[3], {lencana(a[2], jenisStatus(keStd(a[2])))}, true));
        if (data.empty()) v.push_back(lbl("Belum ada data.", "redup"));
    } else {
        v = {kepala("Rekap Ketidakhadiran", "", {filter}),
             tabel({"Tanggal", "Siswa", "Status", "Alasan / Keterangan"}, data)};
    }
    layout->addWidget(kartu(v));
}

// Halaman pesan
QFrame* Jendela::buatDaftarKontak() {
    QLineEdit* cari = input(cariKontak, "Cari kontak");
    std::map<string, string> terakhir;
    for (const auto& k : semuaBaris("pesan.csv")) terakhir[k[0]] = k[3];
    vector<std::pair<QPushButton*, QString>> kontak;
    QVBoxLayout* daftar = vbox({}, 4);
    daftar->setContentsMargins(0, 0, 4, 0);
    for (const Siswa& s : siswaDiKelas()) {
        QString pratinjau = terakhir.count(s.idSiswa) ? keQt(terakhir[s.idSiswa]) : keQt(s.namaSiswa);
        if (pratinjau.length() > 28) pratinjau = pratinjau.left(28) + "…";
        string id = s.idSiswa;
        QPushButton* b = tombol((keQt(s.namaOrangTua).length() > 30 ? keQt(s.namaOrangTua).left(30) + "…" : keQt(s.namaOrangTua)) + "\n" + pratinjau,
                                [this, id] { idSiswa = id; obrolanTerbuka = true; if (mobile) gulirKeAtas(); muatUlang(); },
                                id == idSiswa ? "kontakAktif" : "kontak");
        b->setMinimumHeight(56);
        b->setToolTip(keQt(s.namaOrangTua + " · " + s.namaSiswa));
        daftar->addWidget(b);
        kontak.push_back({b, keQt(s.namaOrangTua + " " + s.namaSiswa + " " + s.idSiswa)});
    }
    QLabel* kosong = lbl("Tidak ada kontak.", "redup", true);
    daftar->addWidget(kosong);
    daftar->addStretch();
    auto saring = [this, kontak, kosong](const QString& q) {
        cariKontak = q;
        int jumlah = 0;
        for (const auto& k : kontak) {
            bool cocok = k.second.contains(q, Qt::CaseInsensitive);
            k.first->setVisible(cocok);
            if (cocok) jumlah++;
        }
        kosong->setVisible(jumlah == 0);
    };
    connect(cari, &QLineEdit::textChanged, this, saring);
    QWidget* daftarKontak = wadah(daftar);
    if (mobile) {
        QFrame* k = kartu({cari, daftarKontak});
        saring(cariKontak);
        return k;
    }
    QScrollArea* gulir = new QScrollArea;
    gulir->setWidgetResizable(true);
    gulir->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    gulir->setWidget(daftarKontak);
    QFrame* k = kartu({cari, {gulir, 1}});
    saring(cariKontak);
    k->setFixedWidth(265);
    k->setMinimumHeight(540);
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
        warnaTeks = guru ? warna.teksBtn : warna.teksHijauBtn;
        warnaMeta = warnaTeks;
    }
    QLabel* teks = lbl(keQt(pesan[3]), "", true);
    teks->setStyleSheet(QString("color: %1; background: transparent; border: none;").arg(warnaTeks));
    QLabel* meta = lbl(keQt(pesan[2]));
    meta->setStyleSheet(QString("color: %1; font-size: 11px; background: transparent; border: none;").arg(warnaMeta));
    meta->setAlignment(saya ? Qt::AlignRight : Qt::AlignLeft);
    QFrame* g = kotak(nama.toUtf8().constData(), vbox({teks, meta}, 4));
    g->setMaximumWidth(460); g->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    g->setAttribute(Qt::WA_StyledBackground, true); g->setStyleSheet(QString("QFrame#%1 { %2 }").arg(nama, gaya));
    return saya ? hbox({nullptr, g}) : hbox({g, nullptr});
}
void Jendela::kirimPesan(QLineEdit* inputPesan) {
    string isiPesan = keStd(inputPesan->text());
    if (isiPesan.empty()) return;
    if (!teksValid(isiPesan)) return peringatan("Pesan tidak boleh mengandung koma.");
    Siswa s = ambilSiswa(idSiswa);
    if (s.idSiswa.empty() || normalisasiKelas(s.kelas) != normalisasiKelas(kelas))
        return peringatan("Kontak tidak tersedia.");
    if (!guru && waliKelasDari(kelas).empty()) return peringatan("Belum ada wali kelas.");
    bool ok = tambahBaris("pesan.csv", idSiswa + "," + (guru ? "G" : "O") + "," +
                           keStd(QTime::currentTime().toString("HH:mm")) + "," + isiPesan);
    if (ok) drafPesan.erase(idSiswa);
    cekSimpan(ok, "Pesan terkirim.");
}
QFrame* Jendela::buatRuangObrolan() {
    if (idSiswa.empty()) {
        QLabel* kosong = lbl("Belum ada kontak.", "redup", true);
        kosong->setAlignment(Qt::AlignCenter);
        QFrame* k = kartu({nullptr, kosong, nullptr});
        k->setMinimumHeight(mobile ? 360 : 540);
        return k;
    }
    Siswa s = ambilSiswa(idSiswa);
    Guru wali = ambilGuru(waliKelasDari(kelas));
    QString namaLawan = guru ? keQt(s.namaOrangTua) : (wali.nama.empty() ? QString("Belum ada wali kelas") : keQt(wali.nama));
    QString ketLawan = guru ? keQt(s.namaSiswa + " · " + s.idSiswa) : "Wali Kelas " + keQt(kelas);
    QVBoxLayout* tataPesan = vbox({}, 12);
    tataPesan->setContentsMargins(16, 16, 16, 16);
    int jumlah = 0;
    for (const auto& pesan : semuaBaris("pesan.csv")) {
        if (pesan[0] != idSiswa) continue;
        tataPesan->addLayout(buatGelembung(pesan));
        jumlah++;
    }
    if (jumlah == 0) {
        QLabel* kosong = lbl("Belum ada pesan.", "redup");
        kosong->setAlignment(Qt::AlignCenter);
        tataPesan->addWidget(kosong);
    }
    tataPesan->addStretch();
    QWidget* isiGulir = new QWidget;
    isiGulir->setStyleSheet("background: transparent;"); isiGulir->setLayout(tataPesan);
    QScrollArea* gulir = new QScrollArea;
    gulir->setWidgetResizable(true); gulir->setMinimumHeight(mobile ? 220 : 360); gulir->setWidget(isiGulir);
    QTimer::singleShot(10, gulir, [gulir] { gulir->verticalScrollBar()->setValue(gulir->verticalScrollBar()->maximum()); });
    QLineEdit* inPesan = input(drafPesan[idSiswa], "Tulis pesan");
    string kontakId = idSiswa;
    connect(inPesan, &QLineEdit::textChanged, this, [this, kontakId](const QString& teks) { drafPesan[kontakId] = teks; });
    connect(inPesan, &QLineEdit::returnPressed, this, [this, inPesan] { kirimPesan(inPesan); });
    QPushButton* kirim = tombol("Kirim", [this, inPesan] { kirimPesan(inPesan); }, guru ? "" : "hijau");
    bool dapatKirim = guru || !wali.username.empty();
    inPesan->setEnabled(dapatKirim);
    kirim->setEnabled(dapatKirim);
    QFrame* k = kartu({hbox({avatar(namaLawan, 42, guru ? "avatarHijau" : "avatarUtama"),
                            {header(namaLawan, ketLawan), 1}}, 12),
                       {kotak("areaObrolan", vbox({{gulir, 1}}), 0, 0), 1},
                       hbox({{inPesan, 1}, kirim}, 12)});
    k->setMinimumHeight(mobile ? 360 : 540);
    return k;
}
void Jendela::halPesan() {
    if (guru) {
        vector<Siswa> daftar = siswaDiKelas();
        bool ada = false;
        for (const Siswa& s : daftar) if (s.idSiswa == idSiswa) ada = true;
        if (!ada) idSiswa = daftar.empty() ? "" : daftar[0].idSiswa;
    }
    if (mobile && guru) {
        if (!obrolanTerbuka || idSiswa.empty()) {
            layout->addWidget(buatDaftarKontak(), 1);
        } else {
            layout->addWidget(tombol("‹ Kontak", [this] {
                obrolanTerbuka = false;
                gulirKeAtas();
                muatUlang();
            }, "lembut"));
            layout->addWidget(buatRuangObrolan(), 1);
        }
        return;
    }
    Isi v;
    if (guru) v.push_back(buatDaftarKontak());
    v.push_back({buatRuangObrolan(), 1});
    layout->addLayout(hbox(v, 16), 1);
}

// Halaman profil
void Jendela::bersihkanDrafProfil() {
    drafProfil.clear();
    for (QString& teks : drafSandi) teks.clear();
}
void Jendela::profilAkun(QVBoxLayout* isi) {
    isi->addLayout(kepala("Akun", "",
                          editProfil ? Isi{} : Isi{tombol("Ubah Profil", [this] { bersihkanDrafProfil(); editProfil = true; muatUlang(); }, "lembut")}));
    Siswa s = ambilSiswa(idSiswa);
    if (!editProfil) {
        vector<std::pair<QString, QString>> baris = guru
            ? vector<std::pair<QString, QString>>{{"Nama Lengkap", keQt(nama)}, {"Username Login", keQt(user)}, {"Peran", "Wali Kelas"},
                {"Kelas Binaan", keQt(kelas)}, {"Total Siswa Binaan", QString("%1 siswa").arg((int)siswaDiKelas().size())}}
            : vector<std::pair<QString, QString>>{{"Nama Wali Murid", keQt(s.namaOrangTua)}, {"No. Telepon / WA", keQt(s.noTelepon)},
                {"Nama Peserta Didik", keQt(s.namaSiswa)}, {"ID Siswa", keQt(s.idSiswa)}, {"Kelas", "Kelas " + keQt(s.kelas)}};
        for (const auto& b : baris) isi->addWidget(barisProfil(b.first, b.second, mobile));
        return;
    }
    Isi aksi;
    auto isian = [this, isi](const char* label, QLineEdit* e) {
        QString kunci = QString::fromUtf8(label);
        if (drafProfil.count(kunci)) e->setText(drafProfil[kunci]);
        connect(e, &QLineEdit::textChanged, this, [this, kunci](const QString& t) { drafProfil[kunci] = t; });
        isi->addWidget(lbl(kunci, "tebal", true));
        isi->addWidget(e);
    };
    if (guru) {
        QLineEdit* inNama = input(keQt(nama));
        QLineEdit* inKelas = input(keQt(kelas), "Contoh: 3A, 3D, 4A");
        isian("Nama Wali Kelas", inNama);
        isian("Kelas Binaan", inKelas);
        isi->addWidget(lbl("Kelas harus belum memiliki wali kelas lain.", "redup", true));
        aksi.push_back(tombol("Simpan Perubahan", [this, inNama, inKelas] {
            string namaBaru = keStd(inNama->text());
            string kelasBaru = normalisasiKelas(keStd(inKelas->text()));
            if (!teksValid(namaBaru) || !teksValid(kelasBaru))
                return peringatan("Nama dan kelas tidak boleh kosong atau mengandung tanda koma (,).");
            string pemegang = waliKelasDari(kelasBaru);
            if (!pemegang.empty() && keQt(pemegang).compare(keQt(user), Qt::CaseInsensitive) != 0) {
                Guru gLain = ambilGuru(pemegang);
                return peringatan("Kelas " + keQt(kelasBaru) + " sudah memiliki wali kelas (" + keQt(gLain.nama) + ").");
            }
            if (kelasBaru != kelas && (!tmpAbsen.empty() || !tmpKet.empty())
                && QMessageBox::question(this, "Pindah kelas", "Buang absensi yang belum disimpan?",
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
            bool ok = ubahProfilGuru(user, namaBaru, kelasBaru);
            if (ok) {
                bool kelasBerubah = (kelasBaru != kelas);
                nama = namaBaru;
                kelas = kelasBaru;
                editProfil = false;
                bersihkanDrafProfil();
                if (kelasBerubah) {
                    tmpAbsen.clear(); tmpKet.clear(); kataCari.clear(); cariKontak.clear(); drafPesan.clear();
                    vector<Siswa> sekelas = siswaDiKelas();
                    idSiswa = sekelas.empty() ? "" : sekelas[0].idSiswa;
                }
                cekSimpan(true, kelasBerubah
                    ? ("Profil diperbarui. Anda sekarang wali kelas " + keQt(kelasBaru) + ".")
                    : QString("Profil wali kelas diperbarui."));
            } else {
                cekSimpan(false);
            }
        }));
    } else {
        QLineEdit* inOrtu = input(keQt(s.namaOrangTua)); QLineEdit* inTelp = input(keQt(s.noTelepon));
        isian("Nama Wali Murid", inOrtu); isian("No. Telepon / WhatsApp", inTelp);
        aksi.push_back(tombol("Simpan Perubahan", [this, s, inOrtu, inTelp] {
            Siswa baru = s;
            baru.namaOrangTua = keStd(inOrtu->text()); baru.noTelepon = keStd(inTelp->text());
            bool ok = ubahSiswa(s.idSiswa, baru);
            if (ok) { nama = baru.namaOrangTua; editProfil = false; bersihkanDrafProfil(); }
            cekSimpan(ok, "Data kontak wali murid berhasil diperbarui.");
        }, "hijau"));
    }
    aksi.push_back(tombol("Batal", [this] { editProfil = false; bersihkanDrafProfil(); muatUlang(); }, "lembut"));
    if (!mobile) aksi.push_back(nullptr);
    isi->addLayout(susun(aksi, mobile));
}
void Jendela::profilSandi(QVBoxLayout* isi) {
    isi->addLayout(header("Ubah Password", "Minimal 6 karakter, tanpa koma."));
    const char* label[] = {"Password Saat Ini", "Password Baru", "Konfirmasi Password Baru"};
    const char* petunjuk[] = {"", "", ""};
    vector<QLineEdit*> kolom;
    for (int i = 0; i < 3; i++) {
        kolom.push_back(input(drafSandi[i], petunjuk[i])); kolom.back()->setEchoMode(QLineEdit::Password);
        connect(kolom.back(), &QLineEdit::textChanged, this, [this, i](const QString& t) { drafSandi[i] = t; });
        isi->addWidget(lbl(label[i], "tebal")); isi->addWidget(kolom.back());
    }
    QCheckBox* tampil = new QCheckBox("Tampilkan password");
    connect(tampil, &QCheckBox::toggled, this, [kolom](bool t) { for (QLineEdit* e : kolom) e->setEchoMode(t ? QLineEdit::Normal : QLineEdit::Password); });
    isi->addWidget(tampil);
    isi->addLayout(hbox({tombol("Simpan Password Baru", [this, kolom] {
        string akun = guru ? user : idSiswa, baru = keStd(kolom[1]->text());
        string saatIni = ambilSandi(akun);
        if (saatIni.empty() || keStd(kolom[0]->text()).empty() || keStd(kolom[0]->text()) != saatIni)
            return peringatan("Password saat ini salah atau tidak dapat dibaca.");
        if (kolom[1]->text().trimmed().length() < 6 || !teksValid(baru)) return peringatan("Password baru minimal 6 karakter dan tanpa koma.");
        if (kolom[1]->text() != kolom[2]->text()) return peringatan("Konfirmasi password baru tidak sama.");
        bool ok = simpanSandi(akun, baru);
        if (ok) bersihkanDrafProfil();
        cekSimpan(ok, "Password berhasil diubah.");
    }, guru ? "" : "hijau"), nullptr}));
}
QFrame* Jendela::buatKartuTema(const QString& judul, bool untukGelap) {
    bool dipakai = (gelap == untukGelap);
    Warna contoh = pilihWarna(untukGelap);
    QFrame* sampel = new QFrame;
    sampel->setStyleSheet("background:" + contoh.latar + "; border:1px solid " + contoh.garis + "; border-radius:8px;");
    sampel->setFixedHeight(70);
    QFrame* warnaUtama = new QFrame;
    warnaUtama->setStyleSheet("background:" + contoh.utama + "; border:none; border-radius:4px;");
    warnaUtama->setFixedSize(34, 24);
    QFrame* warnaKartu = new QFrame;
    warnaKartu->setStyleSheet("background:" + contoh.kartu + "; border:1px solid " + contoh.garis + "; border-radius:4px;");
    warnaKartu->setFixedSize(44, 24);
    sampel->setLayout(hbox({warnaUtama, warnaKartu, nullptr}, 8));
    QPushButton* pilih = tombol(dipakai ? "Aktif" : "Gunakan", [this, untukGelap] {
        gelap = untukGelap; terapkanTema(); muatUlang();
    }, dipakai ? "lembut" : "");
    pilih->setEnabled(!dipakai);
    return kotak("baris", vbox({lbl(judul, "tebal"), sampel, pilih}, 8), 16, 16);
}
void Jendela::profilTema(QVBoxLayout* isi) {
    isi->addLayout(header("Tema"));
    isi->addLayout(susun({{buatKartuTema("Terang", false), 1}, {buatKartuTema("Gelap", true), 1}}, mobile, 12));
}
void Jendela::halProfil() {
    QLabel* labelNama = lbl(keQt(nama), "subjudul", true);
    labelNama->setAlignment(Qt::AlignCenter);
    Isi kiri = {hbox({nullptr, avatar(keQt(nama).trimmed(), 72, guru ? "avatarUtama" : "avatarHijau"), nullptr}), labelNama,
                hbox({nullptr, lencana((guru ? "Wali Kelas · Kelas " : "Wali Murid · Kelas ") + keQt(kelas), guru ? "biru" : "hijau"), nullptr}), jeda(8)};
    const vector<std::pair<string, QString>> submenu = {{"akun", "Informasi Akun"}, {"pw", "Keamanan & Password"},
                                                        {"tema", "Pengaturan Tampilan"}, {"tentang", "Tentang Aplikasi"}};
    for (const auto& sub : submenu) {
        string kode = sub.first;
        QPushButton* b = tombol(sub.second, [this, kode] { subProfil = kode; editProfil = false; bersihkanDrafProfil(); muatUlang(); },
                                subProfil == kode ? (guru ? "" : "hijau") : "lembut");
        b->setStyleSheet("text-align:left; padding:8px 12px;");
        kiri.push_back(b);
    }
    if (!mobile) kiri.push_back(nullptr);

    QFrame* kartuKiri = kartu(kiri);
    if (!mobile) kartuKiri->setFixedWidth(280);
    kartuKiri->layout()->setAlignment(Qt::AlignTop);
    QFrame* kartuKanan = kartu({});
    QVBoxLayout* isiKanan = static_cast<QVBoxLayout*>(kartuKanan->layout());
    if (subProfil == "akun") profilAkun(isiKanan);
    else if (subProfil == "pw") profilSandi(isiKanan);
    else if (subProfil == "tema") profilTema(isiKanan);
    else {
        isiKanan->addLayout(header("easyClass", "Versi 1.0 · Proyek UAS Dasar Pemrograman"));
        const QString info[][2] = {{"Mata Kuliah", "Dasar Pemrograman (2026)"},
                                   {"Teknologi", "C++17 · Qt Widgets · CSV"}};
        for (const auto& b : info) isiKanan->addWidget(barisProfil(b[0], b[1], mobile));
        isiKanan->addWidget(lbl("Tim Pengembang", "tebal"));
        const QString tim[][2] = {{"26032014051", "BRENDI IZZUL HAQ — UI/UX Designer & GUI"},
                                  {"26032014075", "ANANDA RIZKY PRATAMA — Programmer & Integrator"},
                                  {"26032014020", "PARASIKA PUTRI KALIMASAHADA — Dokumentator & QC"}};
        for (const auto& b : tim) isiKanan->addWidget(barisProfil(b[0], b[1], mobile));
    }
    isiKanan->addStretch();
    layout->addLayout(susun({kartuKiri, {kartuKanan, 1}}, mobile, 16));
}

// Navigasi dan login
QStringList Jendela::daftarMenu() {
    if (guru) return {"Beranda", "Data Siswa", "Absensi", "Izin", "Tugas", "Pengumuman", "Ringkasan", "Pesan", "Profil"};
    return {"Beranda", "Kehadiran", "Izin", "Tugas", "Pengumuman", "Pesan", "Profil"};
}
// Pilih mode hanya saat melewati batas ukuran, bukan pada setiap piksel.
void Jendela::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    if (resizeTerjadwal) return;
    resizeTerjadwal = true;
    QTimer::singleShot(0, this, [this] {
        resizeTerjadwal = false;
        sesuaikanUkuran();
    });
}
void Jendela::sesuaikanUkuran(bool paksa) {
    bool baru = layarMobile(width(), height());
    int kolom = kolomStatistik(width(), baru);
    if (!paksa && baru == mobile && kolom == kolomStat) return;
    // Jangan mengganti widget ketika dialog sedang membaca isian halaman.
    if (!paksa && QApplication::activeModalWidget()) {
        if (!resizeTerjadwal) {
            resizeTerjadwal = true;
            QTimer::singleShot(100, this, [this] {
                resizeTerjadwal = false;
                sesuaikanUkuran();
            });
        }
        return;
    }
    if (!mobile && baru && nav && daftarMenu().value(halamanAktif) == "Pesan")
        obrolanTerbuka = true;
    mobile = baru;
    kolomStat = kolom;
    if (susunLogin) {
        // Widget login tetap sama, hanya arah layout dan panel yang berubah.
        susunLogin->setDirection(mobile ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
        heroLogin->setVisible(!mobile);
        merekMobile->setVisible(mobile);
        tataFormLogin->setContentsMargins(mobile ? 12 : 32, 20, mobile ? 12 : 32, 20);
        kartuMasuk->layout()->setContentsMargins(mobile ? 16 : 32, 24, mobile ? 16 : 32, 24);
    }
    if (nav && isi) {
        samping->setVisible(!mobile);
        bawah->setVisible(mobile);
        tampilkanHalaman(nav->currentRow());
    }
}
QFrame* Jendela::buatNavigasiBawah() {
    Isi tab;
    QStringList menu = daftarMenu();
    for (const QString& namaTab : QStringList{"Beranda", guru ? "Absensi" : "Kehadiran", "Pesan"}) {
        int nomor = menu.indexOf(namaTab);
        QPushButton* b = tombol(namaTab, [this, nomor] { if (nav->currentRow() == nomor) tampilkanHalaman(nomor); else nav->setCurrentRow(nomor); }, "tabBawah");
        b->setCheckable(true);
        tabBawah.push_back({nomor, b});
        tab.push_back({b, 1});
    }
    QPushButton* lain = tombol("Lainnya", [] {}, "tabBawah");
    lain->setCheckable(true);
    QMenu* pilihan = new QMenu(lain);
    for (int i = 0; i < menu.size(); i++) {
        if (menu[i] == "Beranda" || menu[i] == "Absensi" || menu[i] == "Kehadiran" || menu[i] == "Pesan") continue;
        pilihan->addAction(menu[i], this, [this, i] { nav->setCurrentRow(i); });
    }
    pilihan->addSeparator();
    pilihan->addAction("Keluar", this, [this] { keluar(); });
    lain->setMenu(pilihan);
    tabBawah.push_back({-1, lain});
    tab.push_back({lain, 1});
    return kotak("navigasiBawah", hbox(tab, 2), 4, 6);
}
void Jendela::tampilkanHalaman(int nomorMenu) {
    if (nomorMenu < 0 || !isi || nomorMenu >= daftarMenu().size()) return;
    int posisi = 0;
    if (halamanAktif == nomorMenu && isi->layout()->count() > 0) {
        QScrollArea* lama = qobject_cast<QScrollArea*>(isi->layout()->itemAt(0)->widget());
        if (lama) posisi = lama->verticalScrollBar()->value();
    }
    QString menu = daftarMenu()[nomorMenu];
    if (halamanAktif != nomorMenu) {
        if (menu == "Pesan") obrolanTerbuka = false;
        if (daftarMenu().value(halamanAktif) == "Profil") {
            editProfil = false;
            bersihkanDrafProfil();
        }
    }
    halamanAktif = nomorMenu;
    bool tabUtama = false;
    for (const auto& tab : tabBawah) {
        if (tab.first == nomorMenu) tabUtama = true;
        tab.second->setChecked(tab.first == nomorMenu);
    }
    if (!tabBawah.empty()) tabBawah.back().second->setChecked(!tabUtama);
    QWidget* konten = new QWidget;
    konten->setObjectName("latarUtama");
    layout = new QVBoxLayout(konten);
    layout->setContentsMargins(mobile ? 12 : 28, mobile ? 16 : 24, mobile ? 12 : 28, 24);
    layout->setSpacing(mobile ? 12 : 16);
    Isi judul = {lbl(menu, "judul", true)};
    if (!guru && menu != "Profil") judul.push_back(lbl(keQt(ambilSiswa(idSiswa).namaSiswa), "redup", true));
    else if (menu == "Beranda")
        judul.push_back(lbl(QLocale(QLocale::Indonesian, QLocale::Indonesia).toString(QDate::currentDate(), "dddd, d MMMM yyyy"), "redup", true));
    layout->addLayout(hbox({{vbox(judul, 4), 1}, lencana("Kelas " + keQt(kelas), guru ? "biru" : "hijau")}));
    using Hal = void (Jendela::*)();
    static const std::map<QString, Hal> halaman = {
        {"Beranda", &Jendela::halBeranda}, {"Data Siswa", &Jendela::halSiswa}, {"Absensi", &Jendela::halAbsensi},
        {"Kehadiran", &Jendela::halKehadiran}, {"Izin", &Jendela::halIzin},
        {"Tugas", &Jendela::halTugas}, {"Pengumuman", &Jendela::halPengumuman},
        {"Ringkasan", &Jendela::halRingkasan}, {"Pesan", &Jendela::halPesan}, {"Profil", &Jendela::halProfil}};
    auto hal = halaman.find(menu);
    if (hal != halaman.end()) (this->*hal->second)();
    if (menu != "Pesan") layout->addStretch();
    QScrollArea* gulir = new QScrollArea;
    gulir->setWidgetResizable(true);
    if (mobile) {
        // Pada monitor potret lebar, konten tetap rapi di tengah.
        konten->setMaximumWidth(760);
        gulir->setWidget(wadah(hbox({{konten, 1}}, 0)));
    } else gulir->setWidget(konten);
    while (QLayoutItem* lama = isi->layout()->takeAt(0)) {
        if (lama->widget()) { lama->widget()->hide(); lama->widget()->deleteLater(); }
        delete lama;
    }
    isi->layout()->addWidget(gulir);
    if (posisi > 0) QTimer::singleShot(0, gulir, [gulir, posisi] { gulir->verticalScrollBar()->setValue(posisi); });
}
void Jendela::masukDashboard(bool sebagaiGuru, const string& id, const string& kls, const string& nm, const string& username) {
    guru = sebagaiGuru; idSiswa = id; kelas = kls; nama = nm; user = username;
    susunLogin = nullptr; heroLogin = nullptr; merekMobile = nullptr;
    kartuMasuk = nullptr; tataFormLogin = nullptr;
    drafPesan.clear(); bersihkanDrafProfil(); tabBawah.clear();
    statusBar()->show();
    kataCari.clear(); cariKontak.clear(); tmpAbsen.clear(); tmpKet.clear();
    subProfil = "akun"; editProfil = false; halamanAktif = -1;
    tanggalAbsensi = QDate::currentDate();
    vector<Siswa> sekelas = siswaDiKelas();
    if (guru && !sekelas.empty()) idSiswa = sekelas[0].idSiswa;
    nav = new QListWidget;
    nav->setObjectName("menu"); nav->setFocusPolicy(Qt::NoFocus); nav->setCursor(Qt::PointingHandCursor);
    nav->addItems(daftarMenu());
    samping = kotak("sidebar", vbox({logoAtauMerek(38), jeda(12), {nav, 1},
                                tombol("Keluar", [this] { keluar(); }, "merah")}, 8));
    samping->layout()->setContentsMargins(16, 24, 16, 16);
    samping->setFixedWidth(240);
    isi = new QWidget;
    isi->setObjectName("latarUtama");
    (new QVBoxLayout(isi))->setContentsMargins(0, 0, 0, 0);
    bawah = buatNavigasiBawah();
    setCentralWidget(wadah(vbox({{hbox({samping, {isi, 1}}, 0), 1}, bawah}, 0)));
    sesuaikanUkuran(true);
    connect(nav, &QListWidget::currentRowChanged, this, [this](int nomor) { tampilkanHalaman(nomor); });
    nav->setCurrentRow(0);
}
void Jendela::prosesLoginGuru(const string& username, const string& sandi) {
    Guru g = ambilGuru(username);
    if (g.username.empty()) return peringatan("Username wali kelas tidak ditemukan.");
    string sandiAkun = ambilSandi(g.username);
    if (sandi.empty() || sandiAkun.empty() || sandi != sandiAkun) return peringatan("Password salah atau tidak dapat dibaca.");
    QTimer::singleShot(0, this, [this, g] { masukDashboard(true, "", normalisasiKelas(g.kelas), g.nama, g.username); });
}
void Jendela::prosesLoginWali(const string& idInput, const string& sandi) {
    string id = keStd(keQt(idInput).toUpper());
    if (!cekIdSiswa(id)) return peringatan("ID siswa tidak ditemukan.");
    string sandiAkun = ambilSandi(id);
    if (sandi.empty() || sandiAkun.empty() || sandi != sandiAkun) return peringatan("Password salah atau tidak dapat dibaca.");
    Siswa s = ambilSiswa(id);
    QTimer::singleShot(0, this, [this, s] { masukDashboard(false, s.idSiswa, s.kelas, s.namaOrangTua); });
}
static QFrame* panelHero() {
    QLabel* merek = logoAtauMerek(54);
    merek->setStyleSheet("color:#F4F4F5; font-size:23px; font-weight:600;");
    return kotak("panelHero", vbox({merek, nullptr,
        lbl("Manajemen &\nkomunikasi kelas", "heroJudul", true),
        lbl("Kehadiran, izin, tugas, dan pengumuman dalam satu aplikasi.", "heroIsi", true),
        nullptr}, 18), 56, 48);
}
Jendela::Jendela() {
    setMinimumSize(320, 420);
    terapkanTema();
    if (!siapkanDataAwal()) peringatan("Data awal tidak dapat disiapkan. Periksa folder data.");
}
void Jendela::tampilkanLogin() {
    loginGuru = true;
    nav = nullptr; isi = nullptr; layout = nullptr; halamanAktif = -1;
    samping = nullptr; bawah = nullptr; tabBawah.clear();
    drafPesan.clear(); bersihkanDrafProfil();
    tmpAbsen.clear(); tmpKet.clear();
    statusBar()->clearMessage();
    statusBar()->hide();
    QPushButton* tbGuru = tombol("Wali Kelas", [] {}); QPushButton* tbWali = tombol("Wali Murid", [] {}, "lembut");
    QLabel* labelUser = lbl("Username Wali Kelas", "tebal");
    QLineEdit* inUser = input("", "Contoh: bu.sari"); QLineEdit* inSandi = input();
    inSandi->setEchoMode(QLineEdit::Password);
    QCheckBox* tampil = new QCheckBox("Tampilkan password");
    connect(tampil, &QCheckBox::toggled, this, [inSandi](bool t) { inSandi->setEchoMode(t ? QLineEdit::Normal : QLineEdit::Password); });
    auto proses = [this, inUser, inSandi] {
        string username = keStd(inUser->text()), sandi = keStd(inSandi->text());
        if (username.empty() || sandi.empty()) return peringatan("Isi akun dan password.");
        if (loginGuru) prosesLoginGuru(username, sandi);
        else prosesLoginWali(username, sandi);
    };
    QPushButton* masuk = tombol("Masuk", proses);
    masuk->setMinimumHeight(42);
    connect(inUser, &QLineEdit::returnPressed, this, proses);
    connect(inSandi, &QLineEdit::returnPressed, this, proses);
    auto pilihPeran = [this, tbGuru, tbWali, labelUser, inUser, inSandi, masuk](bool g) {
        if (loginGuru == g) return;
        loginGuru = g;
        tbGuru->setObjectName(g ? "" : "lembut");
        tbWali->setObjectName(g ? "lembut" : "hijau");
        masuk->setObjectName(g ? "" : "hijau");
        labelUser->setText(g ? "Username Wali Kelas" : "ID Siswa");
        inUser->clear();
        inSandi->clear();
        inUser->setPlaceholderText(g ? "Contoh: bu.sari" : "Contoh: S001");
        inUser->setFocus();
        for (QPushButton* b : {tbGuru, tbWali, masuk}) { b->style()->unpolish(b); b->style()->polish(b); }
    };
    connect(tbGuru, &QPushButton::clicked, this, [pilihPeran] { pilihPeran(true); });
    connect(tbWali, &QPushButton::clicked, this, [pilihPeran] { pilihPeran(false); });
    QLabel* judul = lbl("Masuk", "judul");
    kartuMasuk = kartu({judul, kotak("baris", hbox({{tbGuru, 1}, {tbWali, 1}}, 4), 4, 4),
        labelUser, inUser, lbl("Password", "tebal"), inSandi, tampil, jeda(4), masuk});
    kartuMasuk->setMaximumWidth(410);
    kartuMasuk->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tataFormLogin = vbox({kartuMasuk});
    tataFormLogin->setAlignment(Qt::AlignCenter);
    QWidget* kanan = new QWidget;
    kanan->setObjectName("latarUtama"); kanan->setLayout(tataFormLogin);
    heroLogin = panelHero();
    QLabel* merek = logoAtauMerek(38);
    merek->setAlignment(Qt::AlignCenter);
    merek->setStyleSheet("color:#F4F4F5; font-size:20px; font-weight:600;");
    merekMobile = kotak("panelHero", vbox({merek}, 0), 12, 18);
    merekMobile->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    susunLogin = hbox({{heroLogin, 11}, merekMobile, {kanan, 10}}, 0);
    QScrollArea* gulir = new QScrollArea;
    gulir->setWidgetResizable(true);
    gulir->setWidget(wadah(susunLogin));
    setCentralWidget(gulir);
    sesuaikanUkuran(true);
    inUser->setFocus();
}
