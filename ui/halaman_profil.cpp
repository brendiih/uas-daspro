// Halaman Profil: akun, password, tema, dan tentang aplikasi (dipindahkan dari jendela.cpp).
#include "ui/jendela.h"
#include "ui/komponen.h"

// Halaman profil
// Profil: mengosongkan isian yang belum disimpan.
void Jendela::bersihkanDrafProfil() {
    drafProfil.clear();
    for (QString& teks : drafSandi) teks.clear();
}
// Profil > Informasi Akun: lihat dan ubah data.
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
            if (kelasBaru != kelas && (!tmpAbsen.empty() || !tmpKet.empty()) && !tanya(this, "Pindah kelas", "Buang absensi yang belum disimpan?")) return;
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
// Profil > Keamanan & Password: ganti password.
void Jendela::profilSandi(QVBoxLayout* isi) {
    isi->addLayout(header("Ubah Password", "Minimal 6 karakter, tanpa koma."));
    const char* label[] = {"Password Saat Ini", "Password Baru", "Konfirmasi Password Baru"};
    vector<QLineEdit*> kolom;
    for (int i = 0; i < 3; i++) {
        kolom.push_back(input(drafSandi[i])); kolom.back()->setEchoMode(QLineEdit::Password);
        connect(kolom.back(), &QLineEdit::textChanged, this, [this, i](const QString& t) { drafSandi[i] = t; });
        isi->addWidget(lbl(label[i], "tebal")); isi->addWidget(kolom.back());
    }
    isi->addWidget(kotakTampilSandi(kolom));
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
// Profil > Pengaturan Tampilan: kartu contoh tema Terang/Gelap.
QFrame* Jendela::buatKartuTema(const QString& judul, bool untukGelap) {
    bool dipakai = (gelap == untukGelap);
    Warna contoh = pilihWarna(untukGelap);
    QFrame* sampel = new QFrame;
    sampel->setStyleSheet("background:" + contoh.latar + "; border:1px solid " + contoh.garis + "; border-radius:8px;");
    sampel->setFixedHeight(70);
    auto bidang = [](const QString& gaya, int lebar) {
        QFrame* f = new QFrame;
        f->setStyleSheet(gaya + " border-radius:4px;");
        f->setFixedSize(lebar, 24);
        return f;
    };
    sampel->setLayout(hbox({bidang("background:" + contoh.utama + "; border:none;", 34),
                            bidang("background:" + contoh.kartu + "; border:1px solid " + contoh.garis + ";", 44), nullptr}, 8));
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
// Profil: menu kiri dan isi submenu yang dipilih.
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
        // Profil > Tentang Aplikasi: versi, mata kuliah, dan tim pengembang.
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
