#include <QApplication>
#include <QFile>
#include <QIcon>
#include "logic.h"
#include "ui/jendela.h"

int main(int argc, char** argv) {
    QApplication aplikasi(argc, argv);
    aplikasi.setStyle("Fusion");
    folderData = DATA_DIR;      // dari CMakeLists.txt

    Jendela jendela;
    jendela.setWindowTitle("easyClass — Aplikasi Manajemen & Komunikasi Kelas");
    QString pathLogo = QString::fromStdString(folderData + "/logo.png");
    if (QFile::exists(pathLogo)) jendela.setWindowIcon(QIcon(pathLogo));
    jendela.resize(1200, 740);
    jendela.tampilkanLogin();
    jendela.show();
    return aplikasi.exec();
}
