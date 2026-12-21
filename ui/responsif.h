#pragma once

// Jendela potret atau sempit memakai susunan mobile.
inline bool layarMobile(int lebar, int tinggi) {
    return lebar < tinggi || lebar < 960;
}

inline int kolomStatistik(int lebar, bool mobile) {
    if (mobile) return 2;
    return lebar >= 1200 ? 5 : 3;
}
