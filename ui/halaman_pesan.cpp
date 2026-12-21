// Halaman Pesan: percakapan antara wali kelas dan wali murid (dipindahkan dari jendela.cpp).
#include "ui/jendela.h"
#include "ui/komponen.h"

// Halaman pesan
// Pesan (guru): daftar kontak wali murid dan pencarian.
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
// Pesan: gelembung satu pesan (kanan = saya, kiri = lawan bicara).
QHBoxLayout* Jendela::buatGelembung(const vector<string>& pesan) {
    bool saya = (pesan[1] == "G") == guru;
    const char* nama = !saya ? "gelembungLawan" : guru ? "gelembungUtama" : "gelembungHijau";
    QLabel* meta = lbl(keQt(pesan[2]), "metaPesan");
    meta->setAlignment(saya ? Qt::AlignRight : Qt::AlignLeft);
    QFrame* g = kotak(nama, vbox({lbl(keQt(pesan[3]), "", true), meta}, 4));
    g->setMaximumWidth(460); g->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    return saya ? hbox({nullptr, g}) : hbox({g, nullptr});
}
// Pesan: validasi dan pengiriman pesan.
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
// Pesan: ruang obrolan, riwayat, dan kolom ketik.
QFrame* Jendela::buatRuangObrolan() {
    if (idSiswa.empty()) {
        QFrame* k = kartu({nullptr, lblTengah("Belum ada kontak.", true), nullptr});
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
        tataPesan->addWidget(lblTengah("Belum ada pesan."));
    }
    tataPesan->addStretch();
    QWidget* isiGulir = new QWidget;
    isiGulir->setObjectName("isiObrolan"); isiGulir->setStyleSheet("#isiObrolan { background: transparent; }"); isiGulir->setLayout(tataPesan);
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
// Pesan: susunan halaman untuk layar lebar dan mobile.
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
