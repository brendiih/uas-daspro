// Warna dan gaya tampilan seluruh aplikasi.
#pragma once
#include <QString>

// Daftar warna yang dipakai tema.
struct Warna {
    QString latar, kartu, lembut, teks, redup, garis;
    QString utama, teksBtn, biruBg, hijau, teksHijauBtn, hijauBg, kuning, kuningBg, merah, merahBg;
    QString sisi, sisiTeks, sisiRedup, sisiAktif, sisiAktifTeks, sisiHover;
};

// Profil > Pengaturan Tampilan: nilai warna tema Gelap dan Terang.
inline Warna pilihWarna(bool gelap) {
    // Urutan nilai sama dengan urutan anggota struct Warna di atas, baris demi baris.
    if (gelap) return {
        "#111113", "#18181B", "#202024", "#F4F4F5", "#A1A1AA", "#27272A",
        "#E4E4E7", "#111113", "#27272A", "#34D399", "#111113", "#122921", "#FBBF24", "#2B2210", "#F87171", "#2C1616",
        "#141417", "#F4F4F5", "#71717A", "#27272A", "#FFFFFF", "rgba(255,255,255,0.06)"};
    return {
        "#F7F7F5", "#FFFFFF", "#F2F2EF", "#18181B", "#63636B", "#E4E4E7",
        "#0A58CA", "#FFFFFF", "#EFF4FF", "#15803D", "#FFFFFF", "#F0FDF4", "#B45309", "#FFFBEB", "#B91C1C", "#FEF2F2",
        "#EFEFED", "#18181B", "#63636B", "#E2E2DF", "#18181B", "rgba(0,0,0,0.04)"};
}

// Gaya (stylesheet) tiap komponen; keterangan ada pada tiap bagian di bawah.
inline const char* CSS_APP =
    // Semua halaman: latar, huruf, dan ukuran label.
    R"(
    QMainWindow, QWidget#latarUtama {
        background: @latar;
        color: @teks;
        font-family: "SF Pro Text", "Inter", "Segoe UI", system-ui, sans-serif;
        font-size: 13px;
    }
    QLabel { color: @teks; background: transparent; border: none; font-weight: 400; }
    QLabel#redup { color: @redup; font-size: 12px; font-weight: 400; }
    QLabel#judul { font-size: 20px; font-weight: 600; }
    QLabel#subjudul { font-size: 14px; font-weight: 600; }
    QLabel#tebal { font-weight: 500; }
    QLabel#angkaStatistik { font-size: 24px; font-weight: 600; }

)"
    // Semua halaman: kartu, kartu statistik, dan baris data.
    R"(    QFrame#kartu, QFrame#kartuStat {
        background: @kartu;
        border: 1px solid @garis;
        border-radius: 12px;
    }
    QFrame#baris {
        background: @lembut;
        border: 1px solid @garis;
        border-radius: 8px;
    }

)"
    // Navigasi: sidebar, navigasi bawah (mobile), dan menu "Lainnya".
    R"(    QFrame#sidebar { background: @sisi; border-right: 1px solid @garis; }
    QFrame#navigasiBawah { background: @sisi; border-top: 1px solid @garis; }
    QPushButton#tabBawah {
        background: transparent; color: @sisiRedup; padding: 10px 3px;
        border-radius: 8px; border: none; font-size: 12px;
    }
    QPushButton#tabBawah:hover { background: @sisiHover; }
    QPushButton#tabBawah:checked { background: @sisiAktif; color: @sisiAktifTeks; }
    QPushButton#tabBawah::menu-indicator { width: 0px; }
    QMenu { background: @kartu; color: @teks; border: 1px solid @garis; }
    QMenu::item { padding: 8px 18px; }
    QMenu::item:selected { background: @lembut; }
    QLabel#merek { color: @sisiTeks; font-size: 16px; font-weight: 600; }
    QListWidget#menu {
        background: transparent;
        border: 0;
        outline: 0;
        color: @sisiRedup;
        font-weight: 500;
        font-size: 13px;
    }
    QListWidget#menu::item {
        padding: 8px 12px;
        border-radius: 8px;
        margin: 2px 0;
    }
    QListWidget#menu::item:hover { background: @sisiHover; color: @sisiTeks; }
    QListWidget#menu::item:selected { background: @sisiAktif; color: @sisiAktifTeks; font-weight: 500; }

)"
    // Login, dialog, Absensi, Pesan, Profil: kolom isian.
    R"(    QLineEdit, QComboBox, QDateEdit, QTextEdit {
        background: @kartu;
        color: @teks;
        border: 1px solid @garis;
        border-radius: 8px;
        padding: 8px 12px;
        min-height: 20px;
    }
    QLineEdit:disabled { background: @lembut; color: @redup; }
    QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QTextEdit:focus {
        border: 1px solid @utama;
    }

)"
    // Semua halaman: tombol utama, hijau, lembut, dan merah.
    R"(    QPushButton {
        background: @utama;
        color: @teksBtn;
        border: 1px solid transparent;
        border-radius: 8px;
        padding: 8px 16px;
        font-weight: 500;
        font-size: 13px;
    }
    QPushButton#hijau { background: @hijau; color: @teksHijauBtn; }
    QPushButton:disabled, QPushButton#lembut:disabled, QPushButton#hijau:disabled, QPushButton#merah:disabled { background: @lembut; color: @redup; border: 1px solid @garis; }
    QPushButton#lembut { background: @lembut; color: @teks; border: 1px solid @garis; }
    QPushButton#merah { background: @merahBg; color: @merah; border: 1px solid transparent; }

)"
    // Absensi: tombol status Hadir/Sakit/Izin/Alpa.
    R"(    QPushButton#seg, QPushButton#segHadir, QPushButton#segSakit, QPushButton#segIzin, QPushButton#segAlpa {
        border-radius: 8px;
        padding: 4px 12px;
        font-weight: 500;
        font-size: 12px;
        min-height: 20px;
    }
    QPushButton#seg { background: @kartu; color: @redup; border: 1px solid @garis; }
    QPushButton#segHadir { background: @hijauBg; color: @hijau; border: 1px solid @hijau; }
    QPushButton#segSakit { background: @biruBg; color: @utama; border: 1px solid @utama; }
    QPushButton#segIzin { background: @kuningBg; color: @kuning; border: 1px solid @kuning; }
    QPushButton#segAlpa { background: @merahBg; color: @merah; border: 1px solid @merah; }

)"
    // Pesan: daftar kontak.
    R"(    QPushButton#kontak, QPushButton#kontakAktif {
        text-align: left;
        padding: 8px 12px;
        border-radius: 8px;
        font-weight: 500;
    }
    QPushButton#kontak { background: transparent; color: @teks; border: 1px solid transparent; }
    QPushButton#kontak:hover { background: @lembut; }
    QPushButton#kontakAktif { background: @lembut; color: @teks; border: 1px solid @garis; }

)"
    // Absensi, Pesan, Profil: avatar.
    R"(    QLabel#avatarUtama { background: @lembut; color: @teks; font-weight: 500; border: 1px solid @garis; }
    QLabel#avatarHijau { background: @hijauBg; color: @hijau; font-weight: 500; border: 1px solid @garis; }

)"
    // Pesan: area obrolan dan gelembung pesan.
    R"(    QFrame#areaObrolan { background: @lembut; border: 1px solid @garis; border-radius: 8px; }
    QFrame#gelembungUtama { background: @utama; border: none; border-radius: 12px; border-bottom-right-radius: 4px; }
    QFrame#gelembungHijau { background: @hijau; border: none; border-radius: 12px; border-bottom-right-radius: 4px; }
    QFrame#gelembungLawan { background: @kartu; border: 1px solid @garis; border-radius: 12px; border-bottom-left-radius: 4px; }
    QFrame#gelembungUtama QLabel { color: @teksBtn; }
    QFrame#gelembungHijau QLabel { color: @teksHijauBtn; }
    QFrame#gelembungLawan QLabel#metaPesan { color: @redup; }
    QLabel#metaPesan { font-size: 11px; }

)"
    // Semua halaman: lencana status.
    R"(    QLabel#lencanaBiru, QLabel#lencanaHijau, QLabel#lencanaKuning, QLabel#lencanaMerah {
        border-radius: 6px;
        padding: 4px 8px;
        font-weight: 500;
        font-size: 11px;
    }
    QLabel#lencanaBiru { background: @biruBg; color: @utama; }
    QLabel#lencanaHijau { background: @hijauBg; color: @hijau; }
    QLabel#lencanaKuning { background: @kuningBg; color: @kuning; }
    QLabel#lencanaMerah { background: @merahBg; color: @merah; }

)"
    // Data Siswa, Kehadiran, Ringkasan: tabel. Juga batang persentase dan area gulir.
    R"(    QTableWidget {
        background: @kartu;
        border: 1px solid @garis;
        border-radius: 8px;
        gridline-color: @garis;
    }
    QHeaderView::section {
        background: @lembut;
        color: @redup;
        border: 0;
        border-bottom: 1px solid @garis;
        padding: 8px 12px;
        font-weight: 500;
        font-size: 12px;
    }
    QProgressBar { background: @garis; border: 0; border-radius: 4px; height: 8px; text-align: center; }
    QProgressBar::chunk { background: @hijau; border-radius: 4px; }
    QScrollArea { border: 0; background: transparent; }

)"
    // Login: panel sisi kiri.
    R"(    QFrame#panelHero { background: #141417; }
    QLabel#heroJudul { font-size: 32px; font-weight: 600; color: #F4F4F5; }
    QLabel#heroIsi { font-size: 14px; color: #A1A1AA; }
)";

// Seluruh aplikasi: mengganti penanda warna pada gaya dengan warna tema terpilih.
inline QString tema(const Warna& w) {
    QString aturan = CSS_APP;
    aturan.replace("@teksBtn", w.teksBtn).replace("@teksHijauBtn", w.teksHijauBtn);
    aturan.replace("@sisiAktifTeks", w.sisiAktifTeks).replace("@sisiAktif", w.sisiAktif);
    aturan.replace("@sisiTeks", w.sisiTeks).replace("@sisiRedup", w.sisiRedup).replace("@sisiHover", w.sisiHover);
    aturan.replace("@biruBg", w.biruBg).replace("@hijauBg", w.hijauBg);
    aturan.replace("@kuningBg", w.kuningBg).replace("@merahBg", w.merahBg);
    aturan.replace("@latar", w.latar).replace("@kartu", w.kartu).replace("@lembut", w.lembut);
    aturan.replace("@teks", w.teks).replace("@redup", w.redup).replace("@garis", w.garis);
    aturan.replace("@utama", w.utama).replace("@hijau", w.hijau);
    aturan.replace("@kuning", w.kuning).replace("@merah", w.merah).replace("@sisi", w.sisi);
    return aturan;
}
