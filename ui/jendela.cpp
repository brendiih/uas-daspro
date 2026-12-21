// Jendela utama: data kelas, dialog, halaman (kecuali Pesan dan Profil), navigasi, dan login.
#include "ui/jendela.h"
#include "ui/seed.h"
#include "ui/responsif.h"
#include "ui/komponen.h"
#include <algorithm>
#include <QUuid>
#include <QResizeEvent>

// Dipakai semua halaman: mengambil siswa, tugas, dan pengumuman kelas aktif.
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
// Halaman Absensi: status tersimpan dan pilihan yang belum disimpan.
std::map<string, string> Jendela::statusTersimpanPada(const string& tanggal) {
    std::map<string, string> hasil;
    for (const auto& k : semuaBaris("absensi.csv")) if (k[2] == tanggal) hasil[k[1]] = k[3];
    return hasil;
}
string Jendela::statusAktif(const string& id, std::map<string, string>& tersimpan) { return tmpAbsen.count(id) ? tmpAbsen[id] : tersimpan[id]; }
string Jendela::keteranganAktif(const string& id, const string& tgl) { return tmpKet.count(id) ? tmpKet[id] : cariBaris("ket.csv", {id, tgl})[2]; }

// Pembantu jendela
// Seluruh aplikasi: menerapkan tema Terang/Gelap (dipilih di Profil).
void Jendela::terapkanTema() {
    warna = pilihWarna(gelap);
    QPalette palet(QColor(warna.latar));
    palet.setColor(QPalette::Window, QColor(warna.latar)); palet.setColor(QPalette::Base, QColor(warna.kartu));
    for (auto peran : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText}) palet.setColor(peran, QColor(warna.teks));
    qApp->setPalette(palet); qApp->setStyleSheet(tema(warna));
}
// Semua halaman: gulir ke atas, muat ulang, keluar akun, dan pesan hasil simpan.
void Jendela::gulirKeAtas() {
    if (!isi || !isi->layout()->count()) return;
    QScrollArea* area = qobject_cast<QScrollArea*>(isi->layout()->itemAt(0)->widget());
    if (area) area->verticalScrollBar()->setValue(0);
}
void Jendela::muatUlang() {
    QTimer::singleShot(0, this, [this] { if (nav && isi) tampilkanHalaman(nav->currentRow()); });
}
void Jendela::keluar() {
    if ((!tmpAbsen.empty() || !tmpKet.empty()) && !tanya(this, "Keluar", "Buang absensi yang belum disimpan?"))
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
// Kerangka dialog isian untuk Data Siswa, Izin, Tugas, dan Pengumuman.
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
// Halaman Data Siswa: tambah atau ubah siswa.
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
// Halaman Data Siswa: atur password wali murid.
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
// Halaman Izin (wali murid): ajukan izin beserta bukti foto/PDF.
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
// Halaman Tugas dan Beranda (guru): tambah tugas harian.
void Jendela::dialogTambahTugas() {
    QComboBox* mapel = new QComboBox;
    mapel->setEditable(true); mapel->addItems({"Matematika", "B. Indonesia", "IPAS", "PJOK", "Seni Budaya"});
    QLineEdit* inDesk = input();
    QDateEdit* inTenggat = tglEdit(QDate::currentDate().addDays(2));
    if (!dialogForm("Tambah Tugas Harian", {{"Mata Pelajaran", mapel}, {"Deskripsi Tugas", inDesk}, {"Tenggat", inTenggat}})) return;
    bool ok = tambahTugas(keStd(mapel->currentText()), keStd(inDesk->text()), keStd(inTenggat->date().toString("yyyy-MM-dd")), kelas);
    cekSimpan(ok, "Tugas baru berhasil ditambahkan.");
}
// Halaman Pengumuman dan Beranda (guru): buat pengumuman.
void Jendela::dialogBuatPengumuman() {
    QLineEdit* inJudul = input(); QLineEdit* inIsi = input();
    QComboBox* prioritas = new QComboBox;
    prioritas->addItems({"Penting", "Sedang", "Biasa"});
    if (!dialogForm("Buat Pengumuman Kelas", {{"Judul", inJudul}, {"Isi Pengumuman", inIsi}, {"Prioritas", prioritas}})) return;
    bool ok = buatPengumuman(keStd(inJudul->text()), keStd(inIsi->text()), keStd(prioritas->currentText()), kelas);
    cekSimpan(ok, "Pengumuman berhasil diterbitkan.");
}

// Ringkasan siswa dan daftar izin
// Kehadiran, Ringkasan, Beranda wali murid: statistik kehadiran seorang siswa.
void Jendela::tambahKartuKehadiran(const string& id) {
    int hadir = hitungKehadiran(id, "Hadir"), izin = hitungKehadiran(id, "Izin");
    int sakit = hitungKehadiran(id, "Sakit"), alpa = hitungKehadiran(id, "Alpa");
    int total = hadir + izin + sakit + alpa;
    layout->addLayout(angkaKehadiran(warna, {{"Hadir", hadir}, {"Izin", izin}, {"Sakit", sakit}, {"Alpa", alpa}}, "hari", total, kolomStat));
}
// Beranda wali murid dan Ringkasan: kehadiran, tugas, dan pengumuman terbaru.
void Jendela::ringkasanSiswa(const string& id) {
    tambahKartuKehadiran(id);
    layout->addWidget(kartuDaftar("Tugas", "Belum ada tugas.", tugasDiKelas(), 3, [this](const Tugas& t) {
        return barisInfo(keQt(t.mataPelajaran), keQt(t.deskripsi), {lencana("Tenggat " + tanggalIndonesia(t.tenggatWaktu), "biru")}, mobile);
    }));
    layout->addWidget(kartuDaftar("Pengumuman terbaru", "Belum ada pengumuman.", pengumumanDiKelas(), 2, [this](const Pengumuman& p) {
        return barisInfo(keQt(p.judul), keQt(p.isiPengumuman), {lencana(keQt(p.prioritas), jenisStatus(p.prioritas))}, mobile);
    }));
}
// Halaman Izin dan Beranda guru: daftar izin, lihat bukti, setujui/tolak.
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
        v.push_back(lblTengah("Belum ada pengajuan izin."));
    }
    return wadah(vbox(v, 12));
}

// Halaman beranda, siswa, absensi
// Halaman Beranda: statistik kelas, izin menunggu, dan aksi cepat (guru).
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
// Halaman Data Siswa: cari, daftar, ubah, atur password, dan hapus siswa.
void Jendela::halSiswa() {
    QLineEdit* cari = input(kataCari, "Cari siswa");
    vector<Siswa> daftar = siswaDiKelas();
    auto buatAksi = [this](const Siswa& s) {
        string id = s.idSiswa, nm = s.namaSiswa;
        return Isi{tombol("Ubah", [this, id] { dialogFormSiswa(id); }, "lembut"),
                   tombol("Password", [this, id, nm] { dialogAturSandi(id, nm); }, "lembut"),
                   tombol("Hapus", [this, id, nm] {
                       if (tanya(this, "Hapus Siswa", "Hapus data " + keQt(nm) + " beserta riwayatnya?")) {
                           bool ok = hapusSiswa(id);
                           if (ok) { tmpAbsen.erase(id); tmpKet.erase(id); }
                           cekSimpan(ok, "Data siswa dihapus.");
                       }
                   }, "merah")};
    };
    QTableWidget* tbl = nullptr;
    vector<QFrame*> kartuSiswa;
    QWidget* daftarWidget = nullptr;
    // Data Siswa, mobile: tiap siswa berupa kartu.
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
    // Data Siswa: kotak pencarian.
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
// Halaman Absensi: tombol "Simpan Absensi".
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
// Halaman Absensi: statistik, pilih tanggal, dan isi status tiap siswa.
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
    layout->addLayout(angkaKehadiran(warna, {{"Hadir", n[0]}, {"Sakit", n[1]}, {"Izin", n[2]}, {"Alpa", n[3]}}, "siswa", total, kolomStat));
    bool ubah = !tmpAbsen.empty() || !tmpKet.empty();
    QString ket = QString("%1/%2 diisi").arg(total - belum).arg(total);
    if (ubah) ket += " · Belum disimpan";
    // Absensi: pemilih tanggal.
    QDateEdit* pilihTgl = tglEdit(tanggalAbsensi);
    connect(pilihTgl, &QDateEdit::dateChanged, this, [this, pilihTgl](const QDate& d) {
        if ((!tmpAbsen.empty() || !tmpKet.empty()) && !tanya(this, "Ganti tanggal", "Buang perubahan absensi?")) {
            QSignalBlocker blocker(pilihTgl);
            pilihTgl->setDate(tanggalAbsensi);
            return;
        }
        tanggalAbsensi = d; tmpAbsen.clear(); tmpKet.clear(); muatUlang();
    });
    // Absensi: tombol "Semua Hadir" dan "Batalkan".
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
    // Absensi: satu baris per siswa dengan tombol Hadir/Sakit/Izin/Alpa.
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
// Halaman Kehadiran (wali murid): statistik dan riwayat kehadiran.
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
// Halaman Izin: persetujuan (guru) atau pengajuan dan riwayat (wali murid).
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
// Halaman Tugas: daftar tugas; guru dapat menambah dan menghapus.
void Jendela::halTugas() {
    Isi v;
    if (guru) v.push_back(hbox({nullptr, tombol("Tambah Tugas", [this] { dialogTambahTugas(); })}));
    vector<Tugas> daftar = tugasDiKelas();
    if (daftar.empty()) v.push_back(lbl("Belum ada tugas untuk kelas " + keQt(kelas) + ".", "redup"));
    for (const Tugas& t : daftar) {
        Isi kanan = {lencana("Tenggat " + tanggalIndonesia(t.tenggatWaktu), "biru")};
        string id = t.idTugas;
        if (guru) kanan.push_back(tombol("Hapus", [this, id] {
            if (tanya(this, "Hapus tugas", "Hapus tugas ini?"))
                cekSimpan(hapusTugas(id), "Tugas dihapus.");
        }, "merah"));
        v.push_back(barisInfo(keQt(t.mataPelajaran), keQt(t.deskripsi), kanan, mobile));
    }
    layout->addWidget(kartu(v));
}
// Halaman Pengumuman: rekap sudah dibaca (guru) atau tombol Tandai Dibaca (wali).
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
// Halaman Pengumuman: daftar; guru dapat membuat dan menghapus.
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
            if (tanya(this, "Hapus pengumuman", "Hapus pengumuman ini?"))
                cekSimpan(hapusPengumuman(id), "Pengumuman dihapus.");
        }, "merah"));
        QVBoxLayout* isiBaris = vbox({susun(kepalaBaris, mobile), lbl(keQt(p.isiPengumuman), "", true), lbl(tanggalIndonesia(p.tanggal), "redup")}, 8);
        tambahStatusBaca(isiBaris, p, siswa);
        v.push_back(kotak("baris", isiBaris));
    }
    layout->addWidget(kartu(v));
}
// Halaman Ringkasan (guru): ringkasan per siswa dan rekap ketidakhadiran.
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
    // Ringkasan: rekap ketidakhadiran dengan filter status.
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

// Navigasi dan login
// Navigasi: daftar menu untuk guru dan wali murid.
QStringList Jendela::daftarMenu() {
    if (guru) return {"Beranda", "Data Siswa", "Absensi", "Izin", "Tugas", "Pengumuman", "Ringkasan", "Pesan", "Profil"};
    return {"Beranda", "Kehadiran", "Izin", "Tugas", "Pengumuman", "Pesan", "Profil"};
}
// Semua halaman dan login: menyesuaikan tampilan lebar/mobile saat ukuran jendela berubah.
// Pilih mode hanya saat melewati batas ukuran, bukan pada setiap piksel.
void Jendela::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    jadwalkanUkuran(0);
}
// Menjadwalkan satu kali penyesuaian ukuran; permintaan beruntun diabaikan.
void Jendela::jadwalkanUkuran(int tundaMs) {
    if (resizeTerjadwal) return;
    resizeTerjadwal = true;
    QTimer::singleShot(tundaMs, this, [this] {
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
        jadwalkanUkuran(100);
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
// Tampilan mobile: navigasi bawah dan menu "Lainnya".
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
// Navigasi: membangun judul halaman, memanggil halaman terpilih, dan menjaga posisi gulir.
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
// Setelah login: menyiapkan sidebar, isi halaman, dan navigasi bawah.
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
// Halaman Login: pemeriksaan akun wali kelas.
void Jendela::prosesLoginGuru(const string& username, const string& sandi) {
    Guru g = ambilGuru(username);
    if (g.username.empty()) return peringatan("Username wali kelas tidak ditemukan.");
    string sandiAkun = ambilSandi(g.username);
    if (sandi.empty() || sandiAkun.empty() || sandi != sandiAkun) return peringatan("Password salah atau tidak dapat dibaca.");
    QTimer::singleShot(0, this, [this, g] { masukDashboard(true, "", normalisasiKelas(g.kelas), g.nama, g.username); });
}
// Halaman Login: pemeriksaan akun wali murid.
void Jendela::prosesLoginWali(const string& idInput, const string& sandi) {
    string id = keStd(keQt(idInput).toUpper());
    if (!cekIdSiswa(id)) return peringatan("ID siswa tidak ditemukan.");
    string sandiAkun = ambilSandi(id);
    if (sandi.empty() || sandiAkun.empty() || sandi != sandiAkun) return peringatan("Password salah atau tidak dapat dibaca.");
    Siswa s = ambilSiswa(id);
    QTimer::singleShot(0, this, [this, s] { masukDashboard(false, s.idSiswa, s.kelas, s.namaOrangTua); });
}
// Halaman Login (layar lebar): panel gelap di sisi kiri.
static QFrame* panelHero() {
    QLabel* merek = logoAtauMerek(54);
    merek->setStyleSheet("color:#F4F4F5; font-size:23px; font-weight:600;");
    return kotak("panelHero", vbox({merek, nullptr,
        lbl("Manajemen &\nkomunikasi kelas", "heroJudul", true),
        lbl("Kehadiran, izin, tugas, dan pengumuman dalam satu aplikasi.", "heroIsi", true),
        nullptr}, 18), 56, 48);
}
// Saat aplikasi dibuka: ukuran minimum, tema, dan data awal.
Jendela::Jendela() {
    setMinimumSize(320, 420);
    terapkanTema();
    if (!siapkanDataAwal()) peringatan("Data awal tidak dapat disiapkan. Periksa folder data.");
}
// Halaman Login: pilihan peran, isian akun, dan tombol Masuk.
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
    QCheckBox* tampil = kotakTampilSandi({inSandi});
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
