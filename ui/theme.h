#pragma once
#include <QString>

struct Warna {
    QString latar, kartu, lembut, teks, redup, garis;
    QString utama, teksBtn, biruBg, hijau, teksHijauBtn, hijauBg, kuning, kuningBg, merah, merahBg;
    QString sisi, sisiTeks, sisiRedup, sisiAktif, sisiAktifTeks, sisiHover;
};

inline Warna pilihWarna(bool gelap) {
    Warna w;
    if (gelap) {
        // Apple HIG-inspired Dark Graphite + high-contrast primary button text
        w.latar         = "#111113";
        w.kartu         = "#18181B";
        w.lembut        = "#202024";
        w.teks          = "#F4F4F5";
        w.redup         = "#A1A1AA";
        w.garis         = "#27272A";
        w.utama         = "#E4E4E7";
        w.teksBtn     = "#111113";
        w.biruBg     = "#27272A";
        w.hijau         = "#34D399";
        w.teksHijauBtn  = "#111113";
        w.hijauBg     = "#122921";
        w.kuning        = "#FBBF24";
        w.kuningBg    = "#2B2210";
        w.merah         = "#F87171";
        w.merahBg     = "#2C1616";
        w.sisi          = "#141417";
        w.sisiTeks      = "#F4F4F5";
        w.sisiRedup     = "#71717A";
        w.sisiAktif     = "#27272A";
        w.sisiAktifTeks = "#FFFFFF";
        w.sisiHover     = "rgba(255,255,255,0.06)";
    } else {
        // Apple HIG-inspired Light Unified Chrome + single slate-blue accent
        w.latar         = "#F7F7F5";
        w.kartu         = "#FFFFFF";
        w.lembut        = "#F2F2EF";
        w.teks          = "#18181B";
        w.redup         = "#63636B";
        w.garis         = "#E4E4E7";
        w.utama         = "#0A58CA";
        w.teksBtn     = "#FFFFFF";
        w.biruBg     = "#EFF4FF";
        w.hijau         = "#15803D";
        w.teksHijauBtn  = "#FFFFFF";
        w.hijauBg     = "#F0FDF4";
        w.kuning        = "#B45309";
        w.kuningBg    = "#FFFBEB";
        w.merah         = "#B91C1C";
        w.merahBg     = "#FEF2F2";
        w.sisi          = "#EFEFED";
        w.sisiTeks      = "#18181B";
        w.sisiRedup     = "#63636B";
        w.sisiAktif     = "#E2E2DF";
        w.sisiAktifTeks = "#18181B";
        w.sisiHover     = "rgba(0,0,0,0.04)";
    }
    return w;
}

inline const char* CSS_APP = R"(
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

    QFrame#kartu, QFrame#kartuStat {
        background: @kartu;
        border: 1px solid @garis;
        border-radius: 12px;
    }
    QFrame#baris {
        background: @lembut;
        border: 1px solid @garis;
        border-radius: 8px;
    }

    QFrame#sidebar { background: @sisi; border-right: 1px solid @garis; }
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

    QLineEdit, QComboBox, QDateEdit, QTextEdit {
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

    QPushButton {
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

    QPushButton#seg, QPushButton#segHadir, QPushButton#segSakit, QPushButton#segIzin, QPushButton#segAlpa {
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

    QPushButton#kontak, QPushButton#kontakAktif {
        text-align: left;
        padding: 8px 12px;
        border-radius: 8px;
        font-weight: 500;
    }
    QPushButton#kontak { background: transparent; color: @teks; border: 1px solid transparent; }
    QPushButton#kontak:hover { background: @lembut; }
    QPushButton#kontakAktif { background: @lembut; color: @teks; border: 1px solid @garis; }

    QLabel#avatarUtama { background: @lembut; color: @teks; font-weight: 500; border: 1px solid @garis; }
    QLabel#avatarHijau { background: @hijauBg; color: @hijau; font-weight: 500; border: 1px solid @garis; }

    QFrame#areaObrolan { background: @lembut; border: 1px solid @garis; border-radius: 8px; }
    QFrame#gelembungUtama { background: @utama; border: none; border-radius: 12px; border-bottom-right-radius: 4px; }
    QFrame#gelembungHijau { background: @hijau; border: none; border-radius: 12px; border-bottom-right-radius: 4px; }
    QFrame#gelembungLawan { background: @kartu; border: 1px solid @garis; border-radius: 12px; border-bottom-left-radius: 4px; }
    QFrame#gelembungUtama QLabel#teksPutih { color: @teksBtn; }
    QFrame#gelembungUtama QLabel#metaPutih { color: @teksBtn; font-size: 11px; }
    QFrame#gelembungHijau QLabel#teksPutih { color: @teksHijauBtn; }
    QFrame#gelembungHijau QLabel#metaPutih { color: @teksHijauBtn; font-size: 11px; }
    QLabel#teksPutih { color: @teksBtn; }
    QLabel#metaPutih { color: @teksBtn; font-size: 11px; }

    QLabel#lencanaBiru, QLabel#lencanaHijau, QLabel#lencanaKuning, QLabel#lencanaMerah {
        border-radius: 6px;
        padding: 4px 8px;
        font-weight: 500;
        font-size: 11px;
    }
    QLabel#lencanaBiru { background: @biruBg; color: @utama; }
    QLabel#lencanaHijau { background: @hijauBg; color: @hijau; }
    QLabel#lencanaKuning { background: @kuningBg; color: @kuning; }
    QLabel#lencanaMerah { background: @merahBg; color: @merah; }

    QTableWidget {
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

    QFrame#panelHero { background: #141417; }
    QLabel#heroJudul { font-size: 32px; font-weight: 600; color: #F4F4F5; }
    QLabel#heroIsi { font-size: 14px; color: #A1A1AA; }
)";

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
