#include "ui/jendela.h"
#include "ui/seed.h"
#include <algorithm>

// =====================================================
// Alat bantu kecil
// =====================================================
static QString keQt(const string& teks) { return QString::fromStdString(teks); }
static string keStd(const QString& teks) { return teks.trimmed().toStdString(); }

static QString tanggalIndonesia(const string& iso) {
    if (iso.empty() || iso == "-") return "-";
    QDate tanggal = QDate::fromString(keQt(iso.substr(0, 10)), "yyyy-MM-dd");
    if (!tanggal.isValid()) return keQt(iso);
    static const char* namaBulan[] = {"", "Jan", "Feb", "Mar", "Apr", "Mei", "Jun",
                                      "Jul", "Agu", "Sep", "Okt", "Nov", "Des"};
    return QString("%1 %2 %3").arg(tanggal.day()).arg(namaBulan[tanggal.month()]).arg(tanggal.year());
}

static bool tanggalLebihBaru(const vector<string>& a, const vector<string>& b) {
    return a[2] > b[2];
}

// =====================================================
// 4a. Data per kelas
// =====================================================
vector<Siswa> Jendela::siswaDiKelas() {
    vector<Siswa> hasil;
    for (const Siswa& siswa : cariSiswa("")) {
        if (siswa.kelas == kelas) hasil.push_back(siswa);
    }
    return hasil;
}

Siswa Jendela::ambilSiswa(const string& id) {
    for (const Siswa& siswa : cariSiswa("")) {
        if (siswa.idSiswa == id) return siswa;
    }
    return Siswa{};
}

vector<Tugas> Jendela::tugasDiKelas() {
    vector<Tugas> hasil;
    for (const Tugas& tugas : daftarTugas()) {
        string kelasTugas = cariBaris("tugas_kelas.csv", {tugas.idTugas})[1];
        if (kelasTugas.empty() || kelasTugas == kelas) hasil.push_back(tugas);
    }
    return hasil;
}

vector<Pengumuman> Jendela::pengumumanDiKelas() {
    vector<Pengumuman> hasil;
    for (const Pengumuman& p : daftarPengumuman()) {
        string kelasPengumuman = cariBaris("info_kelas.csv", {p.idPengumuman})[1];
        if (kelasPengumuman.empty() || kelasPengumuman == kelas) hasil.push_back(p);
    }
    return hasil;
}

vector<vector<string>> Jendela::barisKelasIni(const string& namaBerkas) {
    vector<vector<string>> hasil;
    for (const string& baris : bacaBerkas(namaBerkas)) {
        vector<string> kolom = pecah(baris);
        if (ambilSiswa(kolom[1]).kelas == kelas) hasil.push_back(kolom);
    }
    return hasil;
}

std::map<string, string> Jendela::statusTersimpanPada(const string& tanggal) {
    std::map<string, string> hasil;
    for (const string& baris : bacaBerkas("absensi.csv")) {
        vector<string> kolom = pecah(baris);
        if (kolom[2] == tanggal) hasil[kolom[1]] = kolom[3];
    }
    return hasil;
}

string Jendela::statusAktif(const string& idSiswa, std::map<string, string>& tersimpan) {
    if (tmpAbsen.count(idSiswa)) return tmpAbsen[idSiswa];
    return tersimpan[idSiswa];
}

string Jendela::keteranganAktif(const string& idSiswa, const string& tanggal) {
    if (tmpKet.count(idSiswa)) return tmpKet[idSiswa];
    return cariBaris("ket.csv", {idSiswa, tanggal})[2];
}

// =====================================================
// 4b. Komponen tampilan
// =====================================================
void Jendela::terapkanTema() {
    warna = pilihWarna(gelap);
    QPalette palet(QColor(warna.latar));
    palet.setColor(QPalette::Window, QColor(warna.latar));
    palet.setColor(QPalette::Base, QColor(warna.kartu));
    palet.setColor(QPalette::Text, QColor(warna.teks));
    palet.setColor(QPalette::WindowText, QColor(warna.teks));
    palet.setColor(QPalette::ButtonText, QColor(warna.teks));
    qApp->setPalette(palet);
    qApp->setStyleSheet(tema(warna));
}

QPixmap Jendela::muatLogo(int tinggi) {
    QPixmap gambar(keQt(folderData + "/logo.png"));
    if (gambar.isNull()) return QPixmap();
    return gambar.scaledToHeight(tinggi, Qt::SmoothTransformation);
}

QLabel* Jendela::buatLabel(const QString& teks, const char* namaGaya) {
    QLabel* label = new QLabel(teks);
    if (namaGaya[0]) label->setObjectName(namaGaya);
    return label;
}

QVBoxLayout* Jendela::header(const QString& judul, const QString& keterangan) {
    QVBoxLayout* blok = new QVBoxLayout;
    blok->setSpacing(4);
    blok->addWidget(buatLabel(judul, "subjudul"));
    blok->addWidget(buatLabel(keterangan, "redup"));
    return blok;
}

QFrame* Jendela::buatKartu(QVBoxLayout** isi, const char* namaGaya) {
    QFrame* kartu = new QFrame;
    kartu->setObjectName(namaGaya);
    QVBoxLayout* tata = new QVBoxLayout(kartu);
    tata->setContentsMargins(20, 20, 20, 20);
    tata->setSpacing(12);
    *isi = tata;
    return kartu;
}

QLabel* Jendela::labelStatus(const QString& teks, const QString& jenis) {
    QString nama = "lencana" + jenis.left(1).toUpper() + jenis.mid(1);
    QLabel* lencana = new QLabel(teks);
    lencana->setObjectName(nama);
    lencana->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    return lencana;
}

QString Jendela::warnaStatus(const string& status) {
    if (status == "Hadir" || status == "Disetujui" || status == "Biasa") return "hijau";
    if (status == "Izin" || status == "Menunggu" || status == "Sedang") return "kuning";
    if (status == "Alpa" || status == "Ditolak" || status == "Penting") return "merah";
    return "biru";
}

QLabel* Jendela::buatAvatar(const QString& huruf, int ukuran, const char* namaGaya) {
    QLabel* avatar = new QLabel(huruf.isEmpty() ? "?" : huruf.left(1).toUpper());
    avatar->setObjectName(namaGaya);
    avatar->setFixedSize(ukuran, ukuran);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setStyleSheet(QString("border-radius:%1px; font-size:%2px;").arg(ukuran / 2).arg(ukuran * 2 / 5));
    return avatar;
}

QFrame* Jendela::kartuAngka(const QString& label, const QString& nilai, const QString& warnaAngka, int persen) {
    QVBoxLayout* isi;
    QFrame* kartu = buatKartu(&isi, "kartuStat");
    isi->setSpacing(4);
    isi->addWidget(buatLabel(label, "redup"));
    QLabel* angka = buatLabel(nilai, "angkaStatistik");
    if (!warnaAngka.isEmpty()) angka->setStyleSheet("color:" + warnaAngka + ";");
    isi->addWidget(angka);
    if (persen >= 0) {
        QProgressBar* batang = new QProgressBar;
        batang->setRange(0, 100);
        batang->setValue(persen);
        batang->setTextVisible(false);
        isi->addWidget(batang);
    }
    return kartu;
}

QFrame* Jendela::barisInfo(const QString& judul, const QString& keterangan, const vector<QWidget*>& sisiKanan) {
    QFrame* baris = new QFrame;
    baris->setObjectName("baris");
    QHBoxLayout* tata = new QHBoxLayout(baris);
    tata->setContentsMargins(16, 12, 16, 12);
    QVBoxLayout* teks = new QVBoxLayout;
    teks->setSpacing(4);
    teks->addWidget(buatLabel(judul, "tebal"));
    QLabel* labelKet = buatLabel(keterangan, "redup");
    labelKet->setWordWrap(true);
    teks->addWidget(labelKet);
    tata->addLayout(teks, 1);
    for (QWidget* komponen : sisiKanan) tata->addWidget(komponen);
    return baris;
}

QPushButton* Jendela::tombol(const QString& teks, std::function<void()> aksi, const char* namaGaya) {
    QPushButton* tombol = new QPushButton(teks);
    if (namaGaya[0]) tombol->setObjectName(namaGaya);
    tombol->setCursor(Qt::PointingHandCursor);
    connect(tombol, &QPushButton::clicked, this, aksi);
    return tombol;
}

QDateEdit* Jendela::tglEdit(const QDate& awal) {
    QDateEdit* input = new QDateEdit(awal);
    input->setCalendarPopup(true);
    input->setDisplayFormat("yyyy-MM-dd");
    return input;
}

QTableWidget* Jendela::tabel(const QStringList& judulKolom, int jumlahBaris) {
    QTableWidget* tabel = new QTableWidget(jumlahBaris, judulKolom.size());
    tabel->setHorizontalHeaderLabels(judulKolom);
    tabel->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tabel->verticalHeader()->hide();
    tabel->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabel->setSelectionMode(QAbstractItemView::NoSelection);
    tabel->setMinimumHeight(std::max(200, jumlahBaris * 40 + 46));
    return tabel;
}

void Jendela::muatUlang() {
    QTimer::singleShot(0, this, [this] { tampilkanHalaman(nav->currentRow()); });
}

void Jendela::cekSimpan(bool berhasil, const QString& pesanSukses) {
    if (!berhasil) {
        QMessageBox::warning(this, "easyClass",
            "Gagal memproses. Pastikan data lengkap, valid, dan tidak mengandung tanda koma (,).");
    } else {
        statusBar()->showMessage(pesanSukses, 2500);
    }
    muatUlang();
}

void Jendela::peringatan(const QString& pesan) { QMessageBox::warning(this, "easyClass", pesan); }

void Jendela::keluar() {
    QTimer::singleShot(0, this, [this] { tampilkanLogin(); });
}

// =====================================================
// 4c. Dialog isian
// =====================================================
bool Jendela::dialogForm(const QString& judul, const vector<std::pair<QString, QWidget*>>& isian) {
    QDialog dialog(this);
    dialog.setWindowTitle(judul);
    dialog.setMinimumWidth(400);
    QFormLayout* form = new QFormLayout(&dialog);
    form->setSpacing(12);
    form->setContentsMargins(20, 20, 20, 20);
    for (const auto& baris : isian) form->addRow(baris.first, baris.second);

    QDialogButtonBox* tombolDialog = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    tombolDialog->button(QDialogButtonBox::Ok)->setText("Simpan");
    tombolDialog->button(QDialogButtonBox::Cancel)->setText("Batal");
    form->addRow(tombolDialog);
    connect(tombolDialog, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(tombolDialog, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    bool disimpan = dialog.exec() == QDialog::Accepted;
    for (const auto& baris : isian) {
        baris.second->setParent(this);
        baris.second->hide();
        baris.second->deleteLater();
    }
    return disimpan;
}

void Jendela::dialogFormSiswa(const string& idYangDiubah) {
    bool tambahBaru = idYangDiubah.empty();
    Siswa lama = tambahBaru ? Siswa{} : ambilSiswa(idYangDiubah);
    string idTampil = tambahBaru ? buatIdBerikutnya("siswa.csv", 'S') : idYangDiubah;

    QLineEdit* inputId = new QLineEdit(keQt(idTampil));
    inputId->setReadOnly(!tambahBaru);
    QLineEdit* inputNama = new QLineEdit(keQt(lama.namaSiswa));
    QLineEdit* inputOrtu = new QLineEdit(keQt(lama.namaOrangTua));
    QLineEdit* inputTelepon = new QLineEdit(keQt(lama.noTelepon));
    QLineEdit* inputSandi = new QLineEdit(keQt(tambahBaru ? string(SANDI_BAWAAN) : ambilSandi(idYangDiubah)));

    QString judul = tambahBaru ? "Tambah Siswa" : "Ubah Data Siswa";
    if (!dialogForm(judul, {{"ID Siswa", inputId}, {"Nama Lengkap", inputNama},
                                 {"Nama Orang Tua", inputOrtu}, {"No. Telepon", inputTelepon},
                                 {"Password Wali Murid", inputSandi}})) return;

    if (inputSandi->text().trimmed().length() < 6) {
        peringatan("Password minimal 6 karakter.");
        return;
    }
    Siswa siswaBaru{keStd(inputId->text().toUpper()), keStd(inputNama->text()), kelas,
                    keStd(inputOrtu->text()), keStd(inputTelepon->text())};
    bool berhasil = tambahBaru ? tambahSiswa(siswaBaru) : ubahSiswa(idYangDiubah, siswaBaru);
    if (berhasil) simpanSandi(siswaBaru.idSiswa, keStd(inputSandi->text()));
    cekSimpan(berhasil, "Data siswa berhasil disimpan.");
}

void Jendela::dialogAturSandi(const string& idSiswa, const string& namaSiswa) {
    QLineEdit* inputSandi = new QLineEdit(SANDI_BAWAAN);
    if (!dialogForm("Atur Password · " + keQt(namaSiswa), {{"Password Baru", inputSandi}})) return;
    if (inputSandi->text().trimmed().length() < 6) {
        peringatan("Password minimal 6 karakter.");
        return;
    }
    cekSimpan(simpanSandi(idSiswa, keStd(inputSandi->text())), "Password wali murid diperbarui.");
}

void Jendela::dialogAjukanIzin() {
    QDateEdit* inputTanggal = tglEdit();
    QComboBox* pilihJenis = new QComboBox;
    pilihJenis->addItems({"Sakit", "Keperluan keluarga", "Lainnya"});
    QLineEdit* inputAlasan = new QLineEdit;
    inputAlasan->setPlaceholderText("Alasan tidak masuk");
    QPushButton* tombolBukti = new QPushButton("Pilih Foto atau PDF...");
    connect(tombolBukti, &QPushButton::clicked, tombolBukti, [tombolBukti] {
        QString jalur = QFileDialog::getOpenFileName(tombolBukti, "Pilih Bukti Izin", "", "Bukti (*.png *.jpg *.jpeg *.pdf)");
        if (jalur.isEmpty()) return;
        tombolBukti->setProperty("jalur", jalur);
        tombolBukti->setText(QFileInfo(jalur).fileName());
    });

    if (!dialogForm("Ajukan Izin Tidak Masuk", {{"Tanggal", inputTanggal}, {"Jenis Izin", pilihJenis},
                                                      {"Alasan", inputAlasan}, {"Bukti (wajib)", tombolBukti}})) return;

    QString jalurBukti = tombolBukti->property("jalur").toString();
    if (jalurBukti.isEmpty()) {
        peringatan("Bukti pendukung wajib dilampirkan (foto surat dokter/keterangan atau PDF).");
        return;
    }
    string tanggal = keStd(inputTanggal->date().toString("yyyy-MM-dd"));
    if (!ajukanIzin(idSiswa, tanggal, keStd(inputAlasan->text()))) {
        cekSimpan(false);
        return;
    }

    string idIzin = idBarisTerakhir("izin.csv");
    string namaBerkas = idIzin + "." + keStd(QFileInfo(jalurBukti).suffix());
    QDir().mkpath(keQt(folderData + "/bukti"));
    QString tujuan = keQt(folderData + "/bukti/" + namaBerkas);
    QFile::remove(tujuan);
    bool berhasil = QFile::copy(jalurBukti, tujuan);
    if (berhasil) berhasil = gantiBaris("izin_detail.csv", {idIzin}, idIzin + "," + keStd(pilihJenis->currentText()) + "," + namaBerkas);
    cekSimpan(berhasil, "Pengajuan izin berhasil dikirim beserta bukti.");
}

void Jendela::dialogTambahTugas() {
    QComboBox* pilihMapel = new QComboBox;
    pilihMapel->setEditable(true);
    pilihMapel->addItems({"Matematika", "B. Indonesia", "IPAS", "PJOK", "Seni Budaya"});
    QLineEdit* inputDeskripsi = new QLineEdit;
    inputDeskripsi->setPlaceholderText("Contoh: Soal perkalian hal. 24");
    QDateEdit* inputTenggat = tglEdit(QDate::currentDate().addDays(2));

    if (!dialogForm("Tambah Tugas Harian", {{"Mata Pelajaran", pilihMapel},
                                                  {"Deskripsi Tugas", inputDeskripsi}, {"Tenggat", inputTenggat}})) return;

    bool berhasil = tambahTugas(keStd(pilihMapel->currentText()), keStd(inputDeskripsi->text()),
                                keStd(inputTenggat->date().toString("yyyy-MM-dd")));
    if (berhasil) {
        string idTugas = idBarisTerakhir("tugas.csv");
        gantiBaris("tugas_kelas.csv", {idTugas}, idTugas + "," + kelas);
    }
    cekSimpan(berhasil, "Tugas baru berhasil ditambahkan.");
}

void Jendela::dialogBuatPengumuman() {
    QLineEdit* inputJudul = new QLineEdit;
    inputJudul->setPlaceholderText("Judul pengumuman");
    QLineEdit* inputIsi = new QLineEdit;
    inputIsi->setPlaceholderText("Tulis informasi untuk wali murid");
    QComboBox* pilihPrioritas = new QComboBox;
    pilihPrioritas->addItems({"Penting", "Sedang", "Biasa"});

    if (!dialogForm("Buat Pengumuman Kelas", {{"Judul", inputJudul}, {"Isi Pengumuman", inputIsi},
                                                    {"Prioritas", pilihPrioritas}})) return;

    bool berhasil = buatPengumuman(keStd(inputJudul->text()), keStd(inputIsi->text()), keStd(pilihPrioritas->currentText()));
    if (berhasil) {
        string idPengumuman = idBarisTerakhir("pengumuman.csv");
        gantiBaris("info_kelas.csv", {idPengumuman}, idPengumuman + "," + kelas);
    }
    cekSimpan(berhasil, "Pengumuman berhasil diterbitkan.");
}

// =====================================================
// 4d. Ringkasan siswa
// =====================================================
void Jendela::tambahKartuKehadiran(const string& idSiswa) {
    int hadir = hitungKehadiran(idSiswa, "Hadir");
    int izin = hitungKehadiran(idSiswa, "Izin");
    int sakit = hitungKehadiran(idSiswa, "Sakit");
    int alpa = hitungKehadiran(idSiswa, "Alpa");
    int total = hadir + izin + sakit + alpa;
    int persen = (total > 0) ? (hadir * 100 / total) : 0;

    QHBoxLayout* baris = new QHBoxLayout;
    baris->setSpacing(12);
    baris->addWidget(kartuAngka("Hadir", QString("%1 hari").arg(hadir), warna.hijau));
    baris->addWidget(kartuAngka("Izin", QString("%1 hari").arg(izin), warna.kuning));
    baris->addWidget(kartuAngka("Sakit", QString("%1 hari").arg(sakit), warna.utama));
    baris->addWidget(kartuAngka("Alpa", QString("%1 hari").arg(alpa), warna.merah));
    baris->addWidget(kartuAngka("Total Kehadiran", QString("%1%").arg(persen), "", persen));
    layout->addLayout(baris);
}

void Jendela::tambahTugasDanPengumumanTerbaru() {
    QVBoxLayout* isiTugas;
    QFrame* kartuTugas = buatKartu(&isiTugas);
    isiTugas->addWidget(buatLabel("Tugas yang perlu dikerjakan", "subjudul"));
    int jumlahTugas = 0;
    for (const Tugas& tugas : tugasDiKelas()) {
        if (jumlahTugas == 3) break;
        isiTugas->addWidget(barisInfo(keQt(tugas.mataPelajaran), keQt(tugas.deskripsi),
                                          {labelStatus("Tenggat " + tanggalIndonesia(tugas.tenggatWaktu), "biru")}));
        jumlahTugas++;
    }
    if (jumlahTugas == 0) isiTugas->addWidget(buatLabel("Belum ada tugas aktif.", "redup"));
    layout->addWidget(kartuTugas);

    QVBoxLayout* isiInfo;
    QFrame* kartuInfo = buatKartu(&isiInfo);
    isiInfo->addWidget(buatLabel("Pengumuman terbaru", "subjudul"));
    int jumlahInfo = 0;
    for (const Pengumuman& p : pengumumanDiKelas()) {
        if (jumlahInfo == 2) break;
        isiInfo->addWidget(barisInfo(keQt(p.judul), keQt(p.isiPengumuman),
                                         {labelStatus(keQt(p.prioritas), warnaStatus(p.prioritas))}));
        jumlahInfo++;
    }
    if (jumlahInfo == 0) isiInfo->addWidget(buatLabel("Belum ada pengumuman.", "redup"));
    layout->addWidget(kartuInfo);
}

void Jendela::tampilkanRingkasanSiswa(const string& idSiswa) {
    tambahKartuKehadiran(idSiswa);
    tambahTugasDanPengumumanTerbaru();
}

QWidget* Jendela::buatDaftarIzin(const vector<vector<string>>& daftar) {
    QWidget* wadah = new QWidget;
    QVBoxLayout* tata = new QVBoxLayout(wadah);
    tata->setContentsMargins(0, 0, 0, 0);
    tata->setSpacing(12);
    if (daftar.empty()) {
        QLabel* kosong = buatLabel("Belum ada pengajuan izin.", "redup");
        kosong->setAlignment(Qt::AlignCenter);
        tata->addWidget(kosong);
        return wadah;
    }
    for (const vector<string>& izin : daftar) {
        string idIzin = izin[0], idSiswa = izin[1], tanggal = izin[2], status = izin[4];
        vector<string> detail = cariBaris("izin_detail.csv", {idIzin});
        string jenis = detail[1].empty() ? "Izin" : detail[1];
        string berkasBukti = detail[2];

        QString judul = tanggalIndonesia(tanggal) + " · " + keQt(jenis);
        if (guru) judul = keQt(ambilSiswa(idSiswa).namaSiswa) + " · " + judul;

        vector<QWidget*> sisiKanan;
        if (!berkasBukti.empty()) {
            QPushButton* tombolBukti = tombol("Bukti (" + keQt(berkasBukti) + ")", [this, berkasBukti] {
                QDesktopServices::openUrl(QUrl::fromLocalFile(keQt(folderData + "/bukti/" + berkasBukti)));
            }, "lembut");
            sisiKanan.push_back(tombolBukti);
        }
        sisiKanan.push_back(labelStatus(keQt(status), warnaStatus(status)));
        if (guru && status == "Menunggu") {
            sisiKanan.push_back(tombol("Setujui", [this, idIzin, idSiswa, tanggal, jenis] {
                bool berhasil = prosesPersetujuanIzin(idIzin, "Disetujui");
                if (berhasil && jenis == "Sakit") catatAbsensi(idSiswa, tanggal, "Sakit");
                cekSimpan(berhasil, "Pengajuan izin disetujui.");
            }, "hijau"));
            sisiKanan.push_back(tombol("Tolak", [this, idIzin] {
                cekSimpan(prosesPersetujuanIzin(idIzin, "Ditolak"), "Pengajuan izin ditolak.");
            }, "merah"));
        }
        tata->addWidget(barisInfo(judul, keQt(izin[3]), sisiKanan));
    }
    return wadah;
}

// =====================================================
// 4e. Halaman beranda, siswa, dan absensi
// =====================================================
void Jendela::halBeranda() {
    if (!guru) {
        tampilkanRingkasanSiswa(idSiswa);
        return;
    }
    vector<vector<string>> izinMenunggu;
    for (const vector<string>& izin : barisKelasIni("izin.csv")) {
        if (izin[4] == "Menunggu") izinMenunggu.push_back(izin);
    }
    string tanggalTerakhir = "-";
    vector<vector<string>> semuaAbsensi = barisKelasIni("absensi.csv");
    for (const vector<string>& absen : semuaAbsensi) {
        if (absen[2] > tanggalTerakhir) tanggalTerakhir = absen[2];
    }
    int hadirTerakhir = 0;
    for (const vector<string>& absen : semuaAbsensi) {
        if (absen[2] == tanggalTerakhir && absen[3] == "Hadir") hadirTerakhir++;
    }

    QHBoxLayout* baris = new QHBoxLayout;
    baris->setSpacing(12);
    baris->addWidget(kartuAngka("Jumlah Siswa", QString::number(siswaDiKelas().size()), warna.utama));
    baris->addWidget(kartuAngka("Hadir · " + tanggalIndonesia(tanggalTerakhir), QString::number(hadirTerakhir), warna.hijau));
    baris->addWidget(kartuAngka("Izin Menunggu", QString::number(izinMenunggu.size()), warna.kuning));
    baris->addWidget(kartuAngka("Pengumuman", QString::number(pengumumanDiKelas().size()), ""));
    layout->addLayout(baris);

    QVBoxLayout* isiIzin;
    QFrame* kartuIzin = buatKartu(&isiIzin);
    isiIzin->addWidget(buatLabel("Izin menunggu keputusan", "subjudul"));
    isiIzin->addWidget(buatLabel("Periksa bukti lalu setujui atau tolak", "redup"));
    isiIzin->addWidget(buatDaftarIzin(izinMenunggu));
    layout->addWidget(kartuIzin);

    QVBoxLayout* isiAksi;
    QFrame* kartuAksi = buatKartu(&isiAksi);
    isiAksi->addWidget(buatLabel("Aksi cepat", "subjudul"));
    QHBoxLayout* barisAksi = new QHBoxLayout;
    barisAksi->setSpacing(12);
    barisAksi->addWidget(tombol("Catat Absensi", [this] { nav->setCurrentRow(2); }));
    barisAksi->addWidget(tombol("Buat Pengumuman", [this] { dialogBuatPengumuman(); }, "lembut"));
    barisAksi->addWidget(tombol("Beri Tugas", [this] { dialogTambahTugas(); }, "lembut"));
    barisAksi->addStretch();
    isiAksi->addLayout(barisAksi);
    layout->addWidget(kartuAksi);
}

void Jendela::halSiswa() {
    QVBoxLayout* isi;
    QFrame* kartu = buatKartu(&isi);
    QHBoxLayout* atas = new QHBoxLayout;
    atas->addLayout(header("Kelola Data Siswa", "Kelola data siswa kelas " + keQt(kelas)), 1);
    atas->addWidget(tombol("Tambah Siswa", [this] { dialogFormSiswa(""); }));
    isi->addLayout(atas);

    QLineEdit* inputCari = new QLineEdit(kataCari);
    inputCari->setPlaceholderText("Cari siswa");
    isi->addWidget(inputCari);
    connect(inputCari, &QLineEdit::textChanged, this, [this](const QString& teks) {
        kataCari = teks;
        muatUlang();
    });

    vector<Siswa> daftar;
    for (const Siswa& siswa : siswaDiKelas()) {
        QString idDanNama = keQt(siswa.idSiswa + " " + siswa.namaSiswa);
        if (kataCari.isEmpty() || idDanNama.contains(kataCari, Qt::CaseInsensitive)) daftar.push_back(siswa);
    }

    QTableWidget* tbl = this->tabel({"ID", "Nama Siswa", "Orang Tua", "Telepon", "Aksi"}, (int)daftar.size());
    tbl->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tbl->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    tbl->setMinimumHeight(std::max(220, (int)daftar.size() * 48 + 46));
    for (int baris = 0; baris < (int)daftar.size(); baris++) {
        const Siswa& siswa = daftar[baris];
        tbl->setItem(baris, 0, new QTableWidgetItem(keQt(siswa.idSiswa)));
        tbl->setItem(baris, 1, new QTableWidgetItem(keQt(siswa.namaSiswa)));
        tbl->setItem(baris, 2, new QTableWidgetItem(keQt(siswa.namaOrangTua)));
        tbl->setItem(baris, 3, new QTableWidgetItem(keQt(siswa.noTelepon)));

        string id = siswa.idSiswa, nama = siswa.namaSiswa;
        QWidget* kolomAksi = new QWidget;
        QHBoxLayout* tataAksi = new QHBoxLayout(kolomAksi);
        tataAksi->setContentsMargins(4, 4, 4, 4);
        tataAksi->setSpacing(8);
        tataAksi->addWidget(tombol("Ubah", [this, id] { dialogFormSiswa(id); }, "lembut"));
        tataAksi->addWidget(tombol("Password", [this, id, nama] { dialogAturSandi(id, nama); }, "lembut"));
        tataAksi->addWidget(tombol("Hapus", [this, id, nama] {
            auto jawaban = QMessageBox::question(this, "Hapus Siswa", "Hapus data " + keQt(nama) + " beserta riwayatnya?");
            if (jawaban == QMessageBox::Yes) cekSimpan(hapusSiswa(id), "Data siswa dihapus.");
        }, "merah"));
        tbl->setCellWidget(baris, 4, kolomAksi);
        tbl->setRowHeight(baris, 48);
    }
    isi->addWidget(tbl);
    layout->addWidget(kartu);
}

void Jendela::simpanAbsensi(const string& tanggal) {
    std::map<string, string> tersimpan = statusTersimpanPada(tanggal);
    bool semuaBerhasil = true;
    int jumlahDisimpan = 0;
    for (const Siswa& siswa : siswaDiKelas()) {
        string status = statusAktif(siswa.idSiswa, tersimpan);
        if (status.empty()) continue;

        string keterangan;
        if (status != "Hadir") keterangan = keteranganAktif(siswa.idSiswa, tanggal);
        if (!keterangan.empty() && !teksValid(keterangan)) {
            semuaBerhasil = false;
            continue;
        }
        if (!catatAbsensi(siswa.idSiswa, tanggal, status)) semuaBerhasil = false;
        string barisKeterangan;
        if (!keterangan.empty()) barisKeterangan = siswa.idSiswa + "," + tanggal + "," + keterangan;
        if (!gantiBaris("ket.csv", {siswa.idSiswa, tanggal}, barisKeterangan)) semuaBerhasil = false;
        jumlahDisimpan++;
    }
    if (jumlahDisimpan == 0) {
        QMessageBox::information(this, "easyClass", "Pilih minimal satu status kehadiran siswa terlebih dahulu.");
        return;
    }
    tmpAbsen.clear();
    tmpKet.clear();
    cekSimpan(semuaBerhasil, QString("Absensi %1 siswa berhasil disimpan.").arg(jumlahDisimpan));
}

void Jendela::halAbsensi() {
    string tanggal = keStd(tanggalAbsensi.toString("yyyy-MM-dd"));
    vector<Siswa> daftar = siswaDiKelas();
    std::map<string, string> tersimpan = statusTersimpanPada(tanggal);

    int hadir = 0, sakit = 0, izin = 0, alpa = 0, belumDiisi = 0;
    for (const Siswa& siswa : daftar) {
        string status = statusAktif(siswa.idSiswa, tersimpan);
        if (status == "Hadir") hadir++;
        else if (status == "Sakit") sakit++;
        else if (status == "Izin") izin++;
        else if (status == "Alpa") alpa++;
        else belumDiisi++;
    }
    int total = (int)daftar.size();
    int persenHadir = (total > 0) ? (hadir * 100 / total) : 0;

    QHBoxLayout* barisRingkasan = new QHBoxLayout;
    barisRingkasan->setSpacing(12);
    barisRingkasan->addWidget(kartuAngka("Hadir", QString("%1 siswa").arg(hadir), warna.hijau));
    barisRingkasan->addWidget(kartuAngka("Sakit", QString("%1 siswa").arg(sakit), warna.utama));
    barisRingkasan->addWidget(kartuAngka("Izin", QString("%1 siswa").arg(izin), warna.kuning));
    barisRingkasan->addWidget(kartuAngka("Alpa", QString("%1 siswa").arg(alpa), warna.merah));
    barisRingkasan->addWidget(kartuAngka("Persentase Hadir", QString("%1%").arg(persenHadir), "", persenHadir));
    layout->addLayout(barisRingkasan);

    QVBoxLayout* isi;
    QFrame* kartu = buatKartu(&isi);
    bool adaPerubahan = !tmpAbsen.empty() || !tmpKet.empty();
    QString keterangan = QString("Kelas %1 · %2 dari %3 siswa telah dipilih").arg(keQt(kelas)).arg(total - belumDiisi).arg(total);
    if (adaPerubahan) keterangan += " (belum disimpan)";

    QHBoxLayout* atas = new QHBoxLayout;
    atas->setSpacing(12);
    atas->addLayout(header("Absensi Harian · " + tanggalIndonesia(tanggal), keterangan), 1);
    atas->addWidget(tombol("Tandai semua hadir", [this, daftar] {
        for (const Siswa& siswa : daftar) tmpAbsen[siswa.idSiswa] = "Hadir";
        muatUlang();
    }, "hijau"));
    if (adaPerubahan) {
        atas->addWidget(tombol("Batal Perubahan", [this] {
            tmpAbsen.clear();
            tmpKet.clear();
            muatUlang();
        }, "lembut"));
    }
    QDateEdit* pilihTanggal = tglEdit(tanggalAbsensi);
    connect(pilihTanggal, &QDateEdit::dateChanged, this, [this](const QDate& tanggalBaru) {
        tanggalAbsensi = tanggalBaru;
        tmpAbsen.clear();
        tmpKet.clear();
        muatUlang();
    });
    atas->addWidget(pilihTanggal);
    isi->addLayout(atas);

    const char* semuaStatus[] = {"Hadir", "Sakit", "Izin", "Alpa"};
    for (const Siswa& siswa : daftar) {
        string status = statusAktif(siswa.idSiswa, tersimpan);
        string idSiswa = siswa.idSiswa;

        QFrame* barisSiswa = new QFrame;
        barisSiswa->setObjectName("baris");
        QVBoxLayout* tataSiswa = new QVBoxLayout(barisSiswa);
        tataSiswa->setContentsMargins(16, 12, 16, 12);
        tataSiswa->setSpacing(8);

        QHBoxLayout* tataAtas = new QHBoxLayout;
        tataAtas->setSpacing(8);
        tataAtas->addWidget(buatAvatar(keQt(siswa.namaSiswa), 36, "avatarUtama"));
        QVBoxLayout* identitas = new QVBoxLayout;
        identitas->setSpacing(4);
        identitas->addWidget(buatLabel(keQt(siswa.namaSiswa), "tebal"));
        identitas->addWidget(buatLabel(keQt(siswa.idSiswa + " · Wali: " + siswa.namaOrangTua), "redup"));
        tataAtas->addLayout(identitas, 1);
        if (status.empty()) tataAtas->addWidget(labelStatus("Belum diisi", "kuning"));

        for (const char* pilihan : semuaStatus) {
            QPushButton* tombolStatus = new QPushButton(pilihan);
            tombolStatus->setCursor(Qt::PointingHandCursor);
            tombolStatus->setMinimumHeight(32);
            bool terpilih = (status == pilihan);
            tombolStatus->setObjectName(terpilih ? QString("seg") + pilihan : QString("seg"));
            string statusBaru = pilihan;
            connect(tombolStatus, &QPushButton::clicked, this, [this, idSiswa, statusBaru] {
                tmpAbsen[idSiswa] = statusBaru;
                muatUlang();
            });
            tataAtas->addWidget(tombolStatus);
        }
        tataSiswa->addLayout(tataAtas);

        if (!status.empty() && status != "Hadir") {
            QLineEdit* inputKeterangan = new QLineEdit(keQt(keteranganAktif(idSiswa, tanggal)));
            inputKeterangan->setPlaceholderText("Keterangan (tanpa koma), misal: Demam tinggi atau Acara keluarga");
            connect(inputKeterangan, &QLineEdit::textChanged, this, [this, idSiswa](const QString& teks) {
                tmpKet[idSiswa] = keStd(teks);
            });
            tataSiswa->addWidget(inputKeterangan);
        }
        isi->addWidget(barisSiswa);
    }

    QHBoxLayout* barisSimpan = new QHBoxLayout;
    barisSimpan->addWidget(tombol("Simpan Absensi (" + tanggalIndonesia(tanggal) + ")", [this, tanggal] {
        simpanAbsensi(tanggal);
    }));
    barisSimpan->addStretch();
    isi->addLayout(barisSimpan);
    layout->addWidget(kartu);
}

void Jendela::halKehadiran() {
    tambahKartuKehadiran(idSiswa);

    QVBoxLayout* isi;
    QFrame* kartu = buatKartu(&isi);
    isi->addWidget(buatLabel("Riwayat Kehadiran", "subjudul"));

    vector<vector<string>> riwayat;
    for (const string& baris : bacaBerkas("absensi.csv")) {
        vector<string> kolom = pecah(baris);
        if (kolom[1] == idSiswa) riwayat.push_back(kolom);
    }
    std::sort(riwayat.begin(), riwayat.end(), tanggalLebihBaru);

    QTableWidget* tbl = this->tabel({"Tanggal", "Status", "Keterangan"}, (int)riwayat.size());
    for (int baris = 0; baris < (int)riwayat.size(); baris++) {
        const vector<string>& absen = riwayat[baris];
        string keterangan = cariBaris("ket.csv", {idSiswa, absen[2]})[2];
        if (keterangan.empty()) keterangan = (absen[3] == "Hadir") ? "Masuk sesuai jadwal" : "Tanpa keterangan";
        tbl->setItem(baris, 0, new QTableWidgetItem(tanggalIndonesia(absen[2])));
        tbl->setItem(baris, 1, new QTableWidgetItem(keQt(absen[3])));
        tbl->setItem(baris, 2, new QTableWidgetItem(keQt(keterangan)));
    }
    isi->addWidget(tbl);
    layout->addWidget(kartu);
}

// =====================================================
// 4f. Halaman izin, tugas, pengumuman, ringkasan
// =====================================================
void Jendela::halIzin() {
    if (guru) {
        QVBoxLayout* isi;
        QFrame* kartu = buatKartu(&isi);
        isi->addWidget(buatLabel("Persetujuan Izin", "subjudul"));
        isi->addWidget(buatLabel("Semua pengajuan wali murid kelas " + keQt(kelas) + ".", "redup"));
        isi->addWidget(buatDaftarIzin(barisKelasIni("izin.csv")));
        layout->addWidget(kartu);
        return;
    }
    QVBoxLayout* isiAtas;
    QFrame* kartuAtas = buatKartu(&isiAtas);
    QHBoxLayout* atas = new QHBoxLayout;
    atas->addLayout(header("Ajukan Izin Tidak Masuk",
        "Untuk " + keQt(ambilSiswa(idSiswa).namaSiswa) + ". Lampirkan bukti seperti surat dokter jika sakit."), 1);
    atas->addWidget(tombol("Buat Pengajuan", [this] { dialogAjukanIzin(); }, "hijau"));
    isiAtas->addLayout(atas);
    layout->addWidget(kartuAtas);

    QVBoxLayout* isiRiwayat;
    QFrame* kartuRiwayat = buatKartu(&isiRiwayat);
    isiRiwayat->addWidget(buatLabel("Riwayat Pengajuan", "subjudul"));
    vector<vector<string>> izinSaya;
    for (const string& baris : bacaBerkas("izin.csv")) {
        vector<string> kolom = pecah(baris);
        if (kolom[1] == idSiswa) izinSaya.push_back(kolom);
    }
    isiRiwayat->addWidget(buatDaftarIzin(izinSaya));
    layout->addWidget(kartuRiwayat);
}

void Jendela::halTugas() {
    QVBoxLayout* isi;
    QFrame* kartu = buatKartu(&isi);
    QHBoxLayout* atas = new QHBoxLayout;
    atas->addLayout(header("Daftar Tugas", "Urutan tenggat terdekat"), 1);
    if (guru) atas->addWidget(tombol("Tambah Tugas", [this] { dialogTambahTugas(); }));
    isi->addLayout(atas);

    vector<Tugas> daftar = tugasDiKelas();
    if (daftar.empty()) isi->addWidget(buatLabel("Belum ada tugas untuk kelas " + keQt(kelas) + ".", "redup"));
    for (const Tugas& tugas : daftar) {
        vector<QWidget*> sisiKanan = {labelStatus("Tenggat " + tanggalIndonesia(tugas.tenggatWaktu), "biru")};
        if (guru) {
            string idTugas = tugas.idTugas;
            sisiKanan.push_back(tombol("Hapus", [this, idTugas] {
                bool berhasil = gantiBaris("tugas.csv", {idTugas}, "") && gantiBaris("tugas_kelas.csv", {idTugas}, "");
                cekSimpan(berhasil, "Tugas dihapus.");
            }, "merah"));
        }
        isi->addWidget(barisInfo(keQt(tugas.mataPelajaran), keQt(tugas.deskripsi), sisiKanan));
    }
    layout->addWidget(kartu);
}

void Jendela::tambahStatusBaca(QVBoxLayout* isiKartu, const Pengumuman& p, const vector<Siswa>& daftarSiswa) {
    if (guru) {
        int sudah = 0;
        QStringList belum;
        for (const Siswa& siswa : daftarSiswa) {
            if (sudahMembaca(p.idPengumuman, siswa.idSiswa)) sudah++;
            else belum << keQt(siswa.namaSiswa);
        }
        int total = (int)daftarSiswa.size();
        QProgressBar* batang = new QProgressBar;
        batang->setRange(0, 100);
        batang->setValue(total > 0 ? sudah * 100 / total : 0);
        batang->setTextVisible(false);
        QLabel* labelBelum = buatLabel("Belum membaca: " + (belum.isEmpty() ? QString("tidak ada") : belum.join(", ")), "redup");
        labelBelum->setWordWrap(true);
        isiKartu->addWidget(buatLabel(QString("%1 dari %2 wali murid sudah membaca").arg(sudah).arg(total), "redup"));
        isiKartu->addWidget(batang);
        isiKartu->addWidget(labelBelum);
        return;
    }
    if (sudahMembaca(p.idPengumuman, idSiswa)) {
        isiKartu->addWidget(labelStatus("Sudah dikonfirmasi dibaca", "hijau"));
        return;
    }
    string idPengumuman = p.idPengumuman;
    QPushButton* btn = this->tombol("Konfirmasi Sudah Dibaca", [this, idPengumuman] {
        cekSimpan(konfirmasiBaca(idPengumuman, idSiswa), "Terima kasih, konfirmasi baca tercatat.");
    }, "hijau");
    btn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    isiKartu->addWidget(btn);
}

void Jendela::halPengumuman() {
    QVBoxLayout* isi;
    QFrame* kartu = buatKartu(&isi);
    QHBoxLayout* atas = new QHBoxLayout;
    atas->addLayout(header("Pengumuman Kelas " + keQt(kelas), "Prioritas penting di atas"), 1);
    if (guru) atas->addWidget(tombol("Buat Pengumuman", [this] { dialogBuatPengumuman(); }));
    isi->addLayout(atas);

    vector<Siswa> daftarSiswa = siswaDiKelas();
    vector<Pengumuman> daftar = pengumumanDiKelas();
    if (daftar.empty()) isi->addWidget(buatLabel("Belum ada pengumuman.", "redup"));

    for (const Pengumuman& p : daftar) {
        QFrame* baris = new QFrame;
        baris->setObjectName("baris");
        QVBoxLayout* isiBaris = new QVBoxLayout(baris);
        isiBaris->setContentsMargins(16, 12, 16, 12);
        isiBaris->setSpacing(8);

        QHBoxLayout* kepala = new QHBoxLayout;
        kepala->addWidget(buatLabel(keQt(p.judul), "tebal"), 1);
        kepala->addWidget(labelStatus(keQt(p.prioritas), warnaStatus(p.prioritas)));
        if (guru) {
            string idPengumuman = p.idPengumuman;
            kepala->addWidget(tombol("Hapus", [this, idPengumuman] {
                bool berhasil = gantiBaris("pengumuman.csv", {idPengumuman}, "") && gantiBaris("info_kelas.csv", {idPengumuman}, "");
                cekSimpan(berhasil, "Pengumuman dihapus.");
            }, "merah"));
        }
        isiBaris->addLayout(kepala);
        QLabel* isiTeks = new QLabel(keQt(p.isiPengumuman));
        isiTeks->setWordWrap(true);
        isiBaris->addWidget(isiTeks);
        isiBaris->addWidget(buatLabel(tanggalIndonesia(p.tanggal), "redup"));
        tambahStatusBaca(isiBaris, p, daftarSiswa);
        isi->addWidget(baris);
    }
    layout->addWidget(kartu);
}

void Jendela::halRingkasan() {
    QVBoxLayout* isiPilih;
    QFrame* kartuPilih = buatKartu(&isiPilih);
    QComboBox* pilihSiswa = new QComboBox;
    for (const Siswa& siswa : siswaDiKelas()) {
        pilihSiswa->addItem(keQt(siswa.namaSiswa + " (" + siswa.idSiswa + ")"), keQt(siswa.idSiswa));
    }
    int urutan = pilihSiswa->findData(keQt(idSiswa));
    if (urutan >= 0) pilihSiswa->setCurrentIndex(urutan);
    else if (pilihSiswa->count() > 0) idSiswa = keStd(pilihSiswa->currentData().toString());
    connect(pilihSiswa, QOverload<int>::of(&QComboBox::activated), this, [this, pilihSiswa](int) {
        idSiswa = keStd(pilihSiswa->currentData().toString());
        muatUlang();
    });
    isiPilih->addWidget(buatLabel("Pilih siswa untuk melihat ringkasan lengkap:", "redup"));
    isiPilih->addWidget(pilihSiswa);
    layout->addWidget(kartuPilih);

    if (!idSiswa.empty()) tampilkanRingkasanSiswa(idSiswa);

    QVBoxLayout* isiRekap;
    QFrame* kartuRekap = buatKartu(&isiRekap);
    QHBoxLayout* atas = new QHBoxLayout;
    atas->addLayout(header("Rekap Ketidakhadiran Kelas " + keQt(kelas), "Daftar ketidakhadiran kelas"), 1);
    QComboBox* pilihFilter = new QComboBox;
    pilihFilter->addItems({"Semua", "Sakit", "Izin", "Alpa"});
    pilihFilter->setCurrentText(keQt(filterRekap));
    connect(pilihFilter, &QComboBox::currentTextChanged, this, [this](const QString& teks) {
        filterRekap = keStd(teks);
        muatUlang();
    });
    atas->addWidget(pilihFilter);
    isiRekap->addLayout(atas);

    vector<vector<string>> rekap;
    for (const vector<string>& absen : barisKelasIni("absensi.csv")) {
        if (absen[3] != "Hadir" && (filterRekap == "Semua" || absen[3] == filterRekap)) rekap.push_back(absen);
    }
    std::sort(rekap.begin(), rekap.end(), tanggalLebihBaru);

    QTableWidget* tbl = this->tabel({"Tanggal", "Siswa", "Status", "Alasan / Keterangan"}, (int)rekap.size());
    for (int baris = 0; baris < (int)rekap.size(); baris++) {
        const vector<string>& absen = rekap[baris];
        string keterangan = cariBaris("ket.csv", {absen[1], absen[2]})[2];
        if (keterangan.empty()) keterangan = "Tanpa keterangan";
        tbl->setItem(baris, 0, new QTableWidgetItem(tanggalIndonesia(absen[2])));
        tbl->setItem(baris, 1, new QTableWidgetItem(keQt(ambilSiswa(absen[1]).namaSiswa)));
        tbl->setItem(baris, 2, new QTableWidgetItem(keQt(absen[3])));
        tbl->setItem(baris, 3, new QTableWidgetItem(keQt(keterangan)));
    }
    isiRekap->addWidget(tbl);
    layout->addWidget(kartuRekap);
}

// =====================================================
// 4g. Halaman pesan dan profil
// =====================================================
QFrame* Jendela::buatDaftarKontak() {
    QVBoxLayout* isi;
    QFrame* kartu = buatKartu(&isi);
    kartu->setFixedWidth(304);
    kartu->setFixedHeight(600);
    isi->setSpacing(12);
    isi->addWidget(buatLabel("Percakapan Wali Murid", "subjudul"));
    isi->addWidget(buatLabel("Pilih wali murid untuk memulai obrolan", "redup"));

    QLineEdit* inputCari = new QLineEdit(kataCari);
    inputCari->setPlaceholderText("Cari wali murid atau siswa");
    connect(inputCari, &QLineEdit::textChanged, this, [this](const QString& teks) {
        kataCari = teks;
        muatUlang();
    });
    isi->addWidget(inputCari);

    std::map<string, string> pesanTerakhir;
    for (const string& baris : bacaBerkas("pesan.csv")) {
        vector<string> kolom = pecah(baris);
        pesanTerakhir[kolom[0]] = kolom[3];
    }

    for (const Siswa& siswa : siswaDiKelas()) {
        QString semuaNama = keQt(siswa.namaOrangTua + " " + siswa.namaSiswa + " " + siswa.idSiswa);
        if (!kataCari.isEmpty() && !semuaNama.contains(kataCari, Qt::CaseInsensitive)) continue;

        QString pratinjau = "Wali dari " + keQt(siswa.namaSiswa) + " (" + keQt(siswa.idSiswa) + ")";
        if (pesanTerakhir.count(siswa.idSiswa)) pratinjau = keQt(pesanTerakhir[siswa.idSiswa]);
        if (pratinjau.length() > 34) pratinjau = pratinjau.left(34) + "...";

        QPushButton* tombolKontak = new QPushButton(keQt(siswa.namaOrangTua) + "\n" + pratinjau);
        tombolKontak->setObjectName(siswa.idSiswa == idSiswa ? "kontakAktif" : "kontak");
        tombolKontak->setCursor(Qt::PointingHandCursor);
        tombolKontak->setMinimumHeight(56);
        string id = siswa.idSiswa;
        connect(tombolKontak, &QPushButton::clicked, this, [this, id] {
            this->idSiswa = id;
            muatUlang();
        });
        isi->addWidget(tombolKontak);
    }
    isi->addStretch();
    return kartu;
}

QHBoxLayout* Jendela::buatGelembung(const vector<string>& pesan) {
    bool dariGuru = (pesan[1] == "G");
    bool dariSaya = (dariGuru == guru);

    QFrame* gelembung = new QFrame;
    gelembung->setMaximumWidth(460);
    gelembung->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    gelembung->setAttribute(Qt::WA_StyledBackground, true);

    QString bgStyle, textColor, metaColor;
    if (!dariSaya) {
        gelembung->setObjectName("gelembungLawan");
        bgStyle = QString("background: %1; border: 1px solid %2; border-radius: 12px; border-bottom-left-radius: 4px;").arg(warna.kartu, warna.garis);
        textColor = warna.teks;
        metaColor = warna.redup;
    } else if (guru) {
        gelembung->setObjectName("gelembungUtama");
        bgStyle = QString("background: %1; border: none; border-radius: 12px; border-bottom-right-radius: 4px;").arg(warna.utama);
        textColor = warna.teksBtn;
        metaColor = gelap ? "rgba(17,17,19,0.72)" : "rgba(255,255,255,0.82)";
    } else {
        gelembung->setObjectName("gelembungHijau");
        bgStyle = QString("background: %1; border: none; border-radius: 12px; border-bottom-right-radius: 4px;").arg(warna.hijau);
        textColor = "#FFFFFF";
        metaColor = "rgba(255,255,255,0.82)";
    }
    gelembung->setStyleSheet(QString("QFrame#%1 { %2 }").arg(gelembung->objectName(), bgStyle));

    QVBoxLayout* isi = new QVBoxLayout(gelembung);
    isi->setContentsMargins(16, 12, 16, 12);
    isi->setSpacing(4);
    QLabel* teks = buatLabel(keQt(pesan[3]), "");
    teks->setWordWrap(true);
    teks->setStyleSheet(QString("color: %1; background: transparent; border: none;").arg(textColor));
    QString pengirim = dariSaya ? "Anda" : (guru ? "Wali Murid" : "Wali Kelas");
    QLabel* meta = buatLabel(pengirim + " · " + keQt(pesan[2]), "");
    meta->setStyleSheet(QString("color: %1; font-size: 11px; background: transparent; border: none;").arg(metaColor));
    meta->setAlignment(dariSaya ? Qt::AlignRight : Qt::AlignLeft);
    isi->addWidget(teks);
    isi->addWidget(meta);

    QHBoxLayout* baris = new QHBoxLayout;
    if (dariSaya) baris->addStretch();
    baris->addWidget(gelembung);
    if (!dariSaya) baris->addStretch();
    return baris;
}

void Jendela::kirimPesan(QLineEdit* inputPesan) {
    string isi = keStd(inputPesan->text());
    if (!teksValid(isi) || idSiswa.empty()) {
        cekSimpan(false);
        return;
    }
    string pengirim = guru ? "G" : "O";
    string jam = keStd(QTime::currentTime().toString("HH:mm"));
    vector<string> semuaPesan = bacaBerkas("pesan.csv");
    semuaPesan.push_back(idSiswa + "," + pengirim + "," + jam + "," + isi);
    cekSimpan(simpanBerkas("pesan.csv", semuaPesan), "Pesan terkirim.");
}

QFrame* Jendela::buatRuangObrolan() {
    QVBoxLayout* isi;
    QFrame* kartu = buatKartu(&isi);
    kartu->setFixedHeight(600);
    Siswa siswa = ambilSiswa(idSiswa);
    QString namaLawan = guru ? keQt(siswa.namaOrangTua) : "Wali Kelas " + keQt(kelas);
    QString keteranganLawan = guru
        ? keQt("Wali dari " + siswa.namaSiswa + " (" + siswa.idSiswa + ") · Telp: " + siswa.noTelepon)
        : "Komunikasi langsung dengan Wali Kelas " + keQt(kelas);

    QHBoxLayout* kepala = new QHBoxLayout;
    kepala->setSpacing(12);
    kepala->addWidget(buatAvatar(namaLawan, 42, guru ? "avatarHijau" : "avatarUtama"));
    kepala->addLayout(header(namaLawan, keteranganLawan), 1);
    kepala->addWidget(labelStatus("Aktif", "hijau"));
    isi->addLayout(kepala);

    QFrame* areaObrolan = new QFrame;
    areaObrolan->setObjectName("areaObrolan");
    QVBoxLayout* tataArea = new QVBoxLayout(areaObrolan);
    tataArea->setContentsMargins(0, 0, 0, 0);
    QScrollArea* gulir = new QScrollArea;
    gulir->setWidgetResizable(true);
    gulir->setFixedHeight(420);
    QWidget* isiGulir = new QWidget;
    isiGulir->setStyleSheet("background: transparent;");
    QVBoxLayout* tataPesan = new QVBoxLayout(isiGulir);
    tataPesan->setContentsMargins(16, 16, 16, 16);
    tataPesan->setSpacing(12);

    int jumlahPesan = 0;
    for (const string& baris : bacaBerkas("pesan.csv")) {
        vector<string> pesan = pecah(baris);
        if (pesan[0] != idSiswa) continue;
        tataPesan->addLayout(buatGelembung(pesan));
        jumlahPesan++;
    }
    if (jumlahPesan == 0) {
        QLabel* kosong = buatLabel("Belum ada riwayat percakapan.\nKirim pesan pertama di bawah ini.", "redup");
        kosong->setAlignment(Qt::AlignCenter);
        tataPesan->addWidget(kosong);
    }
    tataPesan->addStretch();
    gulir->setWidget(isiGulir);
    QTimer::singleShot(10, gulir, [gulir] {
        gulir->verticalScrollBar()->setValue(gulir->verticalScrollBar()->maximum());
    });
    tataArea->addWidget(gulir);
    isi->addWidget(areaObrolan, 1);

    QLineEdit* inputPesan = new QLineEdit;
    inputPesan->setPlaceholderText("Tulis pesan");
    QStringList balasanCepat = guru
        ? QStringList{"Terima kasih atas informasinya.", "Baik akan segera kami tindak lanjuti.", "Mohon hadir tepat waktu besok."}
        : QStringList{"Terima kasih infonya Bu/Pak.", "Mohon izin ananda berhalangan hadir.", "Baik segera kami sampaikan ke ananda."};
    QHBoxLayout* barisCepat = new QHBoxLayout;
    barisCepat->setSpacing(8);
    barisCepat->addWidget(buatLabel("Cepat:", "redup"));
    for (const QString& kalimat : balasanCepat) {
        QPushButton* tombolCepat = new QPushButton(kalimat);
        tombolCepat->setObjectName("seg");
        tombolCepat->setCursor(Qt::PointingHandCursor);
        connect(tombolCepat, &QPushButton::clicked, this, [inputPesan, kalimat] {
            inputPesan->setText(kalimat);
            inputPesan->setFocus();
        });
        barisCepat->addWidget(tombolCepat);
    }
    barisCepat->addStretch();
    isi->addLayout(barisCepat);

    QHBoxLayout* barisKirim = new QHBoxLayout;
    barisKirim->setSpacing(12);
    connect(inputPesan, &QLineEdit::returnPressed, this, [this, inputPesan] { kirimPesan(inputPesan); });
    barisKirim->addWidget(inputPesan, 1);
    barisKirim->addWidget(tombol("Kirim Pesan", [this, inputPesan] { kirimPesan(inputPesan); }, guru ? "" : "hijau"));
    isi->addLayout(barisKirim);
    return kartu;
}

void Jendela::halPesan() {
    QHBoxLayout* susunan = new QHBoxLayout;
    susunan->setSpacing(16);
    if (guru) susunan->addWidget(buatDaftarKontak());
    susunan->addWidget(buatRuangObrolan(), 1);
    layout->addLayout(susunan);
}

QFrame* Jendela::buatBarisProfil(const QString& label, const QString& nilai) {
    QFrame* baris = new QFrame;
    baris->setObjectName("baris");
    QHBoxLayout* tata = new QHBoxLayout(baris);
    tata->setContentsMargins(16, 12, 16, 12);
    QLabel* labelKiri = buatLabel(label, "redup");
    labelKiri->setFixedWidth(170);
    tata->addWidget(labelKiri);
    tata->addWidget(buatLabel(nilai, "tebal"), 1);
    return baris;
}

void Jendela::profilAkun(QVBoxLayout* isi) {
    QHBoxLayout* atas = new QHBoxLayout;
    atas->addLayout(header("Informasi Akun", "Identitas akun aktif"), 1);
    if (!editProfil) {
        atas->addWidget(tombol("Ubah Profil", [this] { editProfil = true; muatUlang(); }, "lembut"));
    }
    isi->addLayout(atas);

    QPushButton* tombolBatal = tombol("Batal", [this] { editProfil = false; muatUlang(); }, "lembut");
    QHBoxLayout* barisTombol = new QHBoxLayout;

    if (guru && !editProfil) {
        isi->addWidget(buatBarisProfil("Nama Lengkap", keQt(nama)));
        isi->addWidget(buatBarisProfil("Username Login", keQt(user)));
        isi->addWidget(buatBarisProfil("Peran", "Wali Kelas"));
        isi->addWidget(buatBarisProfil("Kelas Binaan", "Kelas " + keQt(kelas)));
        isi->addWidget(buatBarisProfil("Total Siswa Binaan", QString("%1 siswa").arg(siswaDiKelas().size())));
    } else if (guru) {
        QLineEdit* inputNama = new QLineEdit(keQt(nama));
        isi->addWidget(buatLabel("Nama Tampilan Wali Kelas", "tebal"));
        isi->addWidget(inputNama);
        barisTombol->addWidget(tombol("Simpan Perubahan", [this, inputNama] {
            if (!teksValid(keStd(inputNama->text()))) { cekSimpan(false); return; }
            nama = keStd(inputNama->text());
            editProfil = false;
            cekSimpan(true, "Nama profil wali kelas diperbarui.");
        }));
    } else if (!editProfil) {
        Siswa siswa = ambilSiswa(idSiswa);
        isi->addWidget(buatBarisProfil("Nama Wali Murid", keQt(siswa.namaOrangTua)));
        isi->addWidget(buatBarisProfil("No. Telepon / WA", keQt(siswa.noTelepon)));
        isi->addWidget(buatBarisProfil("Nama Peserta Didik", keQt(siswa.namaSiswa)));
        isi->addWidget(buatBarisProfil("ID Siswa", keQt(siswa.idSiswa)));
        isi->addWidget(buatBarisProfil("Kelas", "Kelas " + keQt(siswa.kelas)));
    } else {
        Siswa siswa = ambilSiswa(idSiswa);
        QLineEdit* inputOrtu = new QLineEdit(keQt(siswa.namaOrangTua));
        QLineEdit* inputTelepon = new QLineEdit(keQt(siswa.noTelepon));
        isi->addWidget(buatLabel("Nama Wali Murid", "tebal"));
        isi->addWidget(inputOrtu);
        isi->addWidget(buatLabel("No. Telepon / WhatsApp", "tebal"));
        isi->addWidget(inputTelepon);
        barisTombol->addWidget(tombol("Simpan Perubahan", [this, siswa, inputOrtu, inputTelepon] {
            Siswa baru = siswa;
            baru.namaOrangTua = keStd(inputOrtu->text());
            baru.noTelepon = keStd(inputTelepon->text());
            bool berhasil = ubahSiswa(siswa.idSiswa, baru);
            if (berhasil) {
                nama = baru.namaOrangTua;
                editProfil = false;
            }
            cekSimpan(berhasil, "Data kontak wali murid berhasil diperbarui.");
        }, "hijau"));
    }
    if (editProfil) {
        barisTombol->addWidget(tombolBatal);
        barisTombol->addStretch();
        isi->addLayout(barisTombol);
    } else {
        tombolBatal->deleteLater();
    }
}

QLineEdit* Jendela::buatInputSandi(const QString& petunjuk) {
    QLineEdit* input = new QLineEdit;
    input->setEchoMode(QLineEdit::Password);
    input->setPlaceholderText(petunjuk);
    return input;
}

void Jendela::profilSandi(QVBoxLayout* isi) {
    isi->addLayout(header("Keamanan & Ganti Password", "Minimal 6 karakter dan tanpa tanda koma"));
    QLineEdit* sandiLama = buatInputSandi("Masukkan password saat ini");
    QLineEdit* sandiBaru = buatInputSandi("Minimal 6 karakter");
    QLineEdit* sandiUlang = buatInputSandi("Ketik ulang password baru");
    isi->addWidget(buatLabel("Password Saat Ini", "tebal"));
    isi->addWidget(sandiLama);
    isi->addWidget(buatLabel("Password Baru", "tebal"));
    isi->addWidget(sandiBaru);
    isi->addWidget(buatLabel("Konfirmasi Password Baru", "tebal"));
    isi->addWidget(sandiUlang);

    QCheckBox* tampilkanSandi = new QCheckBox("Tampilkan karakter password");
    connect(tampilkanSandi, &QCheckBox::toggled, this, [sandiLama, sandiBaru, sandiUlang](bool tampil) {
        QLineEdit::EchoMode mode = tampil ? QLineEdit::Normal : QLineEdit::Password;
        sandiLama->setEchoMode(mode);
        sandiBaru->setEchoMode(mode);
        sandiUlang->setEchoMode(mode);
    });
    isi->addWidget(tampilkanSandi);

    QHBoxLayout* barisTombol = new QHBoxLayout;
    barisTombol->addWidget(tombol("Simpan Password Baru", [this, sandiLama, sandiBaru, sandiUlang] {
        string akun = guru ? user : idSiswa;
        if (keStd(sandiLama->text()) != ambilSandi(akun)) { peringatan("Password saat ini salah."); return; }
        if (sandiBaru->text().trimmed().length() < 6 || !teksValid(keStd(sandiBaru->text()))) {
            peringatan("Password baru minimal 6 karakter dan tanpa koma.");
            return;
        }
        if (sandiBaru->text() != sandiUlang->text()) { peringatan("Konfirmasi password baru tidak sama."); return; }
        cekSimpan(simpanSandi(akun, keStd(sandiBaru->text())), "Password berhasil diubah.");
    }, guru ? "" : "hijau"));
    barisTombol->addStretch();
    isi->addLayout(barisTombol);
}

QFrame* Jendela::buatKartuTema(const QString& judul, const QString& keterangan, bool untukGelap) {
    bool dipakai = (gelap == untukGelap);
    QFrame* kartu = new QFrame;
    kartu->setObjectName("baris");
    QVBoxLayout* isi = new QVBoxLayout(kartu);
    isi->setContentsMargins(16, 16, 16, 16);
    isi->setSpacing(8);
    QHBoxLayout* atas = new QHBoxLayout;
    atas->addWidget(buatLabel(judul, "tebal"), 1);
    if (dipakai) atas->addWidget(labelStatus("Aktif", "hijau"));
    isi->addLayout(atas);
    QLabel* labelKet = buatLabel(keterangan, "redup");
    labelKet->setWordWrap(true);
    isi->addWidget(labelKet);
    isi->addWidget(tombol(dipakai ? "Sedang Digunakan" : "Gunakan Tema Ini", [this, untukGelap] {
        gelap = untukGelap;
        terapkanTema();
        muatUlang();
    }, dipakai ? "hijau" : "lembut"));
    return kartu;
}

void Jendela::profilTema(QVBoxLayout* isi) {
    isi->addLayout(header("Pengaturan Tampilan", "Pilih tema warna antarmuka"));
    QHBoxLayout* baris = new QHBoxLayout;
    baris->setSpacing(12);
    baris->addWidget(buatKartuTema("Mode Terang (Light)", "Latar cerah lembut dengan kontras tinggi untuk penggunaan siang hari.", false));
    baris->addWidget(buatKartuTema("Mode Gelap (Dark)", "Latar biru malam gelap untuk mengurangi silau pada ruangan minim cahaya.", true));
    isi->addLayout(baris);
}

void Jendela::profilTentang(QVBoxLayout* isi) {
    isi->addLayout(header("Tentang Aplikasi easyClass", "Sistem Informasi Manajemen & Komunikasi Wali Kelas – Wali Murid (Versi 1.0)"));
    isi->addWidget(buatBarisProfil("Mata Kuliah", "Dasar Pemrograman (2026)"));
    isi->addWidget(buatBarisProfil("Jenis Proyek", "Proyek Akhir / UAS Semester"));
    isi->addWidget(buatBarisProfil("Teknologi", "C++17 & Qt Widgets (Penyimpanan CSV Lokal)"));
    isi->addWidget(buatLabel("Tim Pengembang", "tebal"));
    isi->addWidget(buatBarisProfil("26032014051", "BRENDI IZZUL HAQ — UI/UX Designer & GUI"));
    isi->addWidget(buatBarisProfil("26032014075", "ANANDA RIZKY PRATAMA — Programmer & Integrator"));
    isi->addWidget(buatBarisProfil("26032014020", "PARASIKA PUTRI KALIMASAHADA — Dokumentator & QC"));
}

void Jendela::halProfil() {
    QHBoxLayout* susunan = new QHBoxLayout;
    susunan->setSpacing(16);

    QVBoxLayout* isiKiri;
    QFrame* kartuKiri = buatKartu(&isiKiri);
    kartuKiri->setFixedWidth(280);
    isiKiri->setAlignment(Qt::AlignTop);
    QHBoxLayout* barisAvatar = new QHBoxLayout;
    barisAvatar->addStretch();
    barisAvatar->addWidget(buatAvatar(keQt(nama).trimmed(), 72, guru ? "avatarUtama" : "avatarHijau"));
    barisAvatar->addStretch();
    isiKiri->addLayout(barisAvatar);
    QLabel* labelNama = buatLabel(keQt(nama), "subjudul");
    labelNama->setAlignment(Qt::AlignCenter);
    isiKiri->addWidget(labelNama);
    QHBoxLayout* barisPeran = new QHBoxLayout;
    barisPeran->addStretch();
    barisPeran->addWidget(labelStatus((guru ? "Wali Kelas · Kelas " : "Wali Murid · Kelas ") + keQt(kelas), guru ? "biru" : "hijau"));
    barisPeran->addStretch();
    isiKiri->addLayout(barisPeran);
    isiKiri->addSpacing(8);

    const vector<std::pair<string, QString>> daftarSub = {
        {"akun", "Informasi Akun"}, {"pw", "Keamanan & Password"},
        {"tema", "Pengaturan Tampilan"}, {"tentang", "Tentang Aplikasi"}};
    for (const auto& sub : daftarSub) {
        string kode = sub.first;
        bool aktif = (subProfil == kode);
        QPushButton* btn = this->tombol(sub.second, [this, kode] {
            subProfil = kode;
            editProfil = false;
            muatUlang();
        }, aktif ? (guru ? "" : "hijau") : "lembut");
        btn->setStyleSheet("text-align:left; padding:8px 12px;");
        isiKiri->addWidget(btn);
    }
    isiKiri->addStretch();
    isiKiri->addWidget(tombol("Keluar dari Akun", [this] { keluar(); }, "merah"));
    susunan->addWidget(kartuKiri);

    QVBoxLayout* isiKanan;
    QFrame* kartuKanan = buatKartu(&isiKanan);
    if (subProfil == "akun") profilAkun(isiKanan);
    else if (subProfil == "pw") profilSandi(isiKanan);
    else if (subProfil == "tema") profilTema(isiKanan);
    else profilTentang(isiKanan);
    isiKanan->addStretch();
    susunan->addWidget(kartuKanan, 1);
    layout->addLayout(susunan);
}

// =====================================================
// 4h. Navigasi dan login
// =====================================================
QStringList Jendela::daftarMenu() {
    if (guru) {
        return {"Beranda", "Data Siswa", "Absensi", "Izin", "Tugas Harian", "Pengumuman", "Ringkasan", "Pesan", "Profil"};
    }
    return {"Beranda", "Kehadiran", "Ajukan Izin", "Tugas", "Pengumuman", "Pesan", "Profil"};
}

void Jendela::tampilkanHalaman(int nomorMenu) {
    if (nomorMenu < 0 || !isi) return;
    QString menu = daftarMenu()[nomorMenu];

    QScrollArea* gulir = new QScrollArea;
    gulir->setWidgetResizable(true);
    QWidget* konten = new QWidget;
    konten->setObjectName("latarUtama");
    layout = new QVBoxLayout(konten);
    layout->setContentsMargins(28, 24, 28, 32);
    layout->setSpacing(16);

    QString judul = menu;
    QString subjudul = guru ? QDate::currentDate().toString("dddd, dd MMMM yyyy")
                                   : "Murid: " + keQt(ambilSiswa(idSiswa).namaSiswa);
    QVBoxLayout* teksAtas = new QVBoxLayout;
    teksAtas->setSpacing(4);
    teksAtas->addWidget(buatLabel(judul, "judul"));
    teksAtas->addWidget(buatLabel(subjudul, "redup"));
    QHBoxLayout* atas = new QHBoxLayout;
    atas->addLayout(teksAtas, 1);
    atas->addWidget(labelStatus("Kelas " + keQt(kelas), "biru"));
    atas->addWidget(tombol("Keluar", [this] { keluar(); }, "merah"));
    layout->addLayout(atas);

    if (menu == "Beranda") halBeranda();
    else if (menu == "Data Siswa") halSiswa();
    else if (menu == "Absensi") halAbsensi();
    else if (menu == "Kehadiran") halKehadiran();
    else if (menu == "Izin" || menu == "Ajukan Izin") halIzin();
    else if (menu == "Tugas Harian" || menu == "Tugas") halTugas();
    else if (menu == "Pengumuman") halPengumuman();
    else if (menu == "Ringkasan") halRingkasan();
    else if (menu == "Pesan") halPesan();
    else if (menu == "Profil") halProfil();

    layout->addStretch();
    gulir->setWidget(konten);

    while (QLayoutItem* lama = isi->layout()->takeAt(0)) {
        if (lama->widget()) lama->widget()->deleteLater();
        delete lama;
    }
    isi->layout()->addWidget(gulir);
}

void Jendela::masukDashboard(bool guru, const string& idSiswa, const string& kelas, const string& nama, const string& username) {
    this->guru = guru;
    this->idSiswa = idSiswa;
    this->kelas = kelas;
    this->nama = nama;
    user = username;
    kataCari.clear();
    tmpAbsen.clear();
    tmpKet.clear();
    subProfil = "akun";
    editProfil = false;
    if (this->guru && !siswaDiKelas().empty()) this->idSiswa = siswaDiKelas()[0].idSiswa;

    QWidget* akar = new QWidget;
    QHBoxLayout* tataAkar = new QHBoxLayout(akar);
    tataAkar->setContentsMargins(0, 0, 0, 0);
    tataAkar->setSpacing(0);

    QFrame* panelSamping = new QFrame;
    panelSamping->setObjectName("sidebar");
    panelSamping->setFixedWidth(240);
    QVBoxLayout* tataSamping = new QVBoxLayout(panelSamping);
    tataSamping->setContentsMargins(16, 24, 16, 16);
    tataSamping->setSpacing(8);
    QPixmap logo = muatLogo(38);
    if (!logo.isNull()) {
        QLabel* labelLogo = new QLabel;
        labelLogo->setPixmap(logo);
        tataSamping->addWidget(labelLogo);
    } else {
        tataSamping->addWidget(buatLabel("easyClass", "merek"));
    }
    tataSamping->addSpacing(12);
    tataSamping->addWidget(buatLabel("Menu utama", "keteranganSamping"));
    nav = new QListWidget;
    nav->setObjectName("menu");
    nav->setFocusPolicy(Qt::NoFocus);
    nav->setCursor(Qt::PointingHandCursor);
    nav->addItems(daftarMenu());
    tataSamping->addWidget(nav);

    isi = new QWidget;
    isi->setObjectName("latarUtama");
    new QVBoxLayout(isi);
    isi->layout()->setContentsMargins(0, 0, 0, 0);

    tataAkar->addWidget(panelSamping);
    tataAkar->addWidget(isi, 1);
    setCentralWidget(akar);

    connect(nav, &QListWidget::currentRowChanged, this, [this](int nomor) { tampilkanHalaman(nomor); });
    nav->setCurrentRow(0);
}

void Jendela::prosesLoginGuru(const string& username, const string& sandi) {
    string usernameKecil = keStd(keQt(username).toLower());
    for (const AkunGuru& guru : DAFTAR_GURU) {
        if (guru.username != usernameKecil) continue;
        if (sandi != ambilSandi(guru.username)) { peringatan("Password salah."); return; }
        QTimer::singleShot(0, this, [this, guru] { masukDashboard(true, "", guru.kelas, guru.nama, guru.username); });
        return;
    }
    peringatan("Username wali kelas tidak ditemukan.");
}

void Jendela::prosesLoginWali(const string& idSiswa, const string& sandi) {
    string id = keStd(keQt(idSiswa).toUpper());
    if (!cekIdSiswa(id)) { peringatan("ID siswa tidak ditemukan."); return; }
    if (sandi != ambilSandi(id)) { peringatan("Password salah."); return; }
    Siswa siswa = ambilSiswa(id);
    QTimer::singleShot(0, this, [this, siswa] { masukDashboard(false, siswa.idSiswa, siswa.kelas, siswa.namaOrangTua); });
}

QFrame* Jendela::buatPanelHero() {
    QFrame* panel = new QFrame;
    panel->setObjectName("panelHero");
    QVBoxLayout* isi = new QVBoxLayout(panel);
    isi->setContentsMargins(56, 48, 56, 48);
    isi->setSpacing(18);

    QPixmap logo = muatLogo(54);
    if (!logo.isNull()) {
        QLabel* labelLogo = new QLabel;
        labelLogo->setPixmap(logo);
        isi->addWidget(labelLogo);
    } else {
        isi->addWidget(buatLabel("easyClass", "merek"));
    }
    isi->addStretch();
    isi->addWidget(buatLabel("Portal sekolah dan wali murid", "heroTag"));
    isi->addWidget(buatLabel("Komunikasi kelas\nlebih rapi dan tenang", "heroJudul"));
    QLabel* deskripsi = buatLabel("Pantau kehadiran harian, pengajuan izin digital, tugas, serta pengumuman kelas dalam satu aplikasi.", "heroIsi");
    deskripsi->setWordWrap(true);
    isi->addWidget(deskripsi);
    isi->addSpacing(8);

    const vector<std::pair<QString, QString>> fitur = {
        {"Absensi & Rekap Otomatis", "Kehadiran tercatat harian tanpa rekap manual."},
        {"Izin Digital dengan Bukti", "Wali murid lampirkan surat izin langsung dari rumah."},
        {"Pengumuman Terpantau", "Status baca tiap wali murid terlihat jelas."}};
    for (const auto& satuFitur : fitur) {
        QFrame* kotak = new QFrame;
        kotak->setObjectName("heroFitur");
        QVBoxLayout* isiKotak = new QVBoxLayout(kotak);
        isiKotak->setContentsMargins(16, 12, 16, 12);
        isiKotak->setSpacing(4);
        isiKotak->addWidget(buatLabel(satuFitur.first, "heroFiturJudul"));
        isiKotak->addWidget(buatLabel(satuFitur.second, "heroFiturIsi"));
        isi->addWidget(kotak);
    }
    isi->addStretch();
    isi->addWidget(buatLabel("easyClass v1.0 · Mata Kuliah Dasar Pemrograman 2026", "heroKaki"));
    return panel;
}

Jendela::Jendela() {
    terapkanTema();
    siapkanDataAwal();
}

void Jendela::tampilkanLogin() {
    loginGuru = true;
    QWidget* akar = new QWidget;
    QHBoxLayout* tataAkar = new QHBoxLayout(akar);
    tataAkar->setContentsMargins(0, 0, 0, 0);
    tataAkar->setSpacing(0);

    QWidget* panelKanan = new QWidget;
    panelKanan->setObjectName("latarUtama");
    QVBoxLayout* tataKanan = new QVBoxLayout(panelKanan);
    tataKanan->setAlignment(Qt::AlignCenter);
    tataKanan->setContentsMargins(32, 32, 32, 32);

    QVBoxLayout* isi;
    QFrame* kartu = buatKartu(&isi);
    kartu->setFixedWidth(410);
    isi->setContentsMargins(32, 32, 32, 32);

    QLabel* judul = buatLabel("Masuk ke easyClass");
    judul->setStyleSheet("font-size:20px; font-weight:600;");
    isi->addWidget(judul);
    isi->addWidget(buatLabel("Masuk sesuai peran akun", "redup"));

    QFrame* wadahPeran = new QFrame;
    wadahPeran->setObjectName("baris");
    QHBoxLayout* barisPeran = new QHBoxLayout(wadahPeran);
    barisPeran->setContentsMargins(4, 4, 4, 4);
    barisPeran->setSpacing(4);
    QPushButton* tombolGuru = new QPushButton("Wali Kelas");
    QPushButton* tombolWali = new QPushButton("Wali Murid");
    tombolWali->setObjectName("lembut");
    for (QPushButton* tombol : {tombolGuru, tombolWali}) {
        tombol->setCursor(Qt::PointingHandCursor);
        barisPeran->addWidget(tombol, 1);
    }
    isi->addWidget(wadahPeran);

    QLabel* labelUser = buatLabel("Username Wali Kelas", "tebal");
    QLineEdit* inputUser = new QLineEdit("bu.sari");
    inputUser->setPlaceholderText("Contoh: bu.sari");
    QLineEdit* inputSandi = new QLineEdit(SANDI_BAWAAN);
    inputSandi->setEchoMode(QLineEdit::Password);
    inputSandi->setPlaceholderText("Masukkan password");
    QCheckBox* tampilkanSandi = new QCheckBox("Tampilkan password");
    connect(tampilkanSandi, &QCheckBox::toggled, this, [inputSandi](bool tampil) {
        inputSandi->setEchoMode(tampil ? QLineEdit::Normal : QLineEdit::Password);
    });
    QPushButton* tombolMasuk = tombol("Masuk ke Dashboard", [] {});
    tombolMasuk->setMinimumHeight(42);

    auto pilihPeran = [this, tombolGuru, tombolWali, labelUser, inputUser, tombolMasuk](bool guru) {
        loginGuru = guru;
        tombolGuru->setObjectName(guru ? "" : "lembut");
        tombolWali->setObjectName(guru ? "lembut" : "hijau");
        tombolMasuk->setObjectName(guru ? "" : "hijau");
        labelUser->setText(guru ? "Username Wali Kelas" : "ID Siswa");
        inputUser->setText(guru ? "bu.sari" : "S001");
        inputUser->setPlaceholderText(guru ? "Contoh: bu.sari" : "Contoh: S001");
        for (QPushButton* tombol : {tombolGuru, tombolWali, tombolMasuk}) {
            tombol->style()->unpolish(tombol);
            tombol->style()->polish(tombol);
        }
    };
    connect(tombolGuru, &QPushButton::clicked, this, [pilihPeran] { pilihPeran(true); });
    connect(tombolWali, &QPushButton::clicked, this, [pilihPeran] { pilihPeran(false); });

    auto prosesMasuk = [this, inputUser, inputSandi] {
        string username = keStd(inputUser->text());
        string sandi = keStd(inputSandi->text());
        if (username.empty()) { peringatan("Isi username atau ID siswa terlebih dahulu."); return; }
        if (loginGuru) prosesLoginGuru(username, sandi);
        else prosesLoginWali(username, sandi);
    };
    connect(tombolMasuk, &QPushButton::clicked, this, prosesMasuk);
    connect(inputUser, &QLineEdit::returnPressed, this, prosesMasuk);
    connect(inputSandi, &QLineEdit::returnPressed, this, prosesMasuk);

    QFrame* kotakBantuan = new QFrame;
    kotakBantuan->setObjectName("baris");
    QVBoxLayout* isiBantuan = new QVBoxLayout(kotakBantuan);
    isiBantuan->setContentsMargins(16, 12, 16, 12);
    isiBantuan->setSpacing(4);
    isiBantuan->addWidget(buatLabel("Akun Uji Coba (Password: 12345678)", "tebal"));
    isiBantuan->addWidget(buatLabel("• Wali Kelas: bu.sari (3B), pak.budi (3A), bu.rina (3C)\n• Wali Murid: S001 s.d. S010", "redup"));

    isi->addSpacing(4);
    isi->addWidget(labelUser);
    isi->addWidget(inputUser);
    isi->addWidget(buatLabel("Password", "tebal"));
    isi->addWidget(inputSandi);
    isi->addWidget(tampilkanSandi);
    isi->addSpacing(4);
    isi->addWidget(tombolMasuk);
    isi->addSpacing(6);
    isi->addWidget(kotakBantuan);
    tataKanan->addWidget(kartu);

    tataAkar->addWidget(buatPanelHero(), 11);
    tataAkar->addWidget(panelKanan, 10);
    setCentralWidget(akar);
}
