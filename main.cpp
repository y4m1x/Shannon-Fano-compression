#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <cstdlib>

using namespace std;

class BinWriter {
public:
    int k;
    ofstream f;
    unsigned char x; 

    BinWriter(const char *p) : k(0), x(0) {
        f.open(p, ios::binary);

        if (!f.is_open()) {
            cout << "Napaka pri odpiranju datoteke za pisanje!" << endl;
        }
    }

    ~BinWriter() {
        if(k > 0) {
            // Zapišemo preostanek bitov (prazna mesta bodo 0)
            f.write((char*)&x, 1);
        }
        
        if (f.is_open()) {
            f.close();
        }
    }

    void writeByte(unsigned char val) {
        f.write((char*)&val, 1);
    }

    void writeInt(int y) {
        f.write((char*)&y, 4);
    }

    void writeFloat(float y) {
        f.write((char*)&y, 4);
    }

    void writeBit(bool b) {
        if (b == true) {
            x = x | (1 << k);  // Nastavi k-ti bit na 1
        }
        k++;

        if (k == 8) {
            writeByte(x);
            k = 0;
            x = 0;
        }
    }
};

class BinReader {
public:
    int k;
    ifstream f;
    unsigned char x;

    BinReader(const char *p) : k(8), x(0) {
        f.open(p, ios::binary);

        if (!f.is_open()) {
            cout << "Napaka pri odpiranju datoteke za branje!" << endl;
        }
    }

    bool readBit() {
        if (k == 8) {
            f.read((char*)&x, 1);
            k = 0;
        }

        bool b = (x >> k) & 1;
        k++;

        return b;
    }

    unsigned char readByte() {
        unsigned char y;
        f.read((char*)&y, 1);
        return y;
    }

    int readInt() {
        int y;
        f.read((char*)&y, 4);
        return y;
    }

    float readFloat() {
        float y;
        f.read((char*)&y, 4);
        return y;
    }
};

void izracunajFrekvence(const char* pot, int frekvence[256]) {
    // Najprej vse frekvence nastavimo na 0
    for (int i = 0; i < 256; i++) {
        frekvence[i] = 0;
    }

    ifstream vhod(pot, ios::binary);

    if (!vhod.is_open()) {
        cout << "Napaka pri odpiranju vhodne datoteke!" << endl;
        return;
    }

    unsigned char znak;

    while (vhod.read((char*)&znak, 1)) {
        frekvence[znak]++;
    }

    vhod.close();
}

struct Znak {
    unsigned char c;
    int frekvenca;
    vector<bool> koda;
};

vector<Znak> narediSeznam(int frekvence[256]) {
    vector<Znak> seznam;

    for (int i = 0; i < 256; i++) {
        if (frekvence[i] > 0) {
            Znak z;
            z.c = (unsigned char)i;
            z.frekvenca = frekvence[i];

            seznam.push_back(z);
            // npr. AABBBCC  ->  seznam = [{A, 2, {}}, {B, 3, {}}, {C, 1, {}}]
        }
    }

    sort(seznam.begin(), seznam.end(), [](Znak a, Znak b) {
        return a.frekvenca > b.frekvenca;
    });

    return seznam;
    // npr. seznam = [{A, 2, {}}, {B, 3, {}}, {C, 1, {}}]  ->  [{B, 3, {}}, {A, 2, {}}, {C, 1, {}}]
}

void shannonFano(vector<Znak>& seznam, int levo, int desno) {
    if (levo >= desno) {
        return;
    }

    int skupnaVsota = 0;

    for (int i = levo; i <= desno; i++) {
        skupnaVsota = skupnaVsota + seznam[i].frekvenca;
    }

    int vsotaLevo = 0;
    int meja = levo;
    int najmanjsaRazlika = skupnaVsota;

    for (int i = levo; i < desno; i++) {
        vsotaLevo = vsotaLevo + seznam[i].frekvenca;

        int vsotaDesno = skupnaVsota - vsotaLevo;
        int razlika = abs(vsotaLevo - vsotaDesno);

        if (razlika < najmanjsaRazlika) {
            najmanjsaRazlika = razlika;
            meja = i;
        }
    }

    for (int i = levo; i <= meja; i++) {
        seznam[i].koda.push_back(false); // 0
    }

    for (int i = meja + 1; i <= desno; i++) {
        seznam[i].koda.push_back(true); // 1
    }

    shannonFano(seznam, levo, meja);
    shannonFano(seznam, meja + 1, desno);
}

void narediKodirnoTabelo(vector<Znak>& seznam, vector<bool> kode[256]) {
    for (int i = 0; i < seznam.size(); i++) {
        kode[seznam[i].c] = seznam[i].koda;
        // npr. seznam[1] = B, frekvenca 7,  koda 10  ->  kode[66] = {1,0}
    }
}

void kompresiraj(const char* vhodnaPot) {
    int frekvence[256];

    // 1. Izračun frekvenc
    izracunajFrekvence(vhodnaPot, frekvence);

    // 2. Naredimo urejen seznam znakov
    vector<Znak> seznam = narediSeznam(frekvence);

    // 3. Naredimo Shannon-Fano kode
    shannonFano(seznam, 0, seznam.size() - 1);

    // 4. Pripravimo hitro tabelo kod
    vector<bool> kode[256];
    narediKodirnoTabelo(seznam, kode);

    // 5. Odpremo izhodno datoteko
    BinWriter bw("out.bin");

    // 6. Na začetek out.bin zapišemo frekvenčno tabelo
    for (int i = 0; i < 256; i++) {
        bw.writeInt(frekvence[i]);
    }

    // 7. Še enkrat odpremo vhodno datoteko in zapisujemo kode
    ifstream vhod(vhodnaPot, ios::binary);

    if (!vhod.is_open()) {
        cout << "Napaka pri odpiranju vhodne datoteke!" << endl;
        return;
    }

    unsigned char znak;

    int originalBitov = 0;
    int kompresiranihBitov = 0;

    while (vhod.read((char*)&znak, 1)) {
        originalBitov = originalBitov + 8;

        for (int i = 0; i < kode[znak].size(); i++) {
            bw.writeBit(kode[znak][i]);
            kompresiranihBitov = kompresiranihBitov + 1;
        }
    }

    vhod.close();

    cout << "Kompresija koncana. Ustvarjena datoteka: out.bin" << endl;

    if (originalBitov > 0) {
        float razmerje = (float)kompresiranihBitov / originalBitov;
        cout << "Kompresijsko razmerje: " << razmerje << endl;
    }
}

void dekompresiraj(const char* vhodnaPot) {
    int frekvence[256];

    // 1. Odpremo kompresirano datoteko
    BinReader br(vhodnaPot);

    // 2. Preberemo frekvenčno tabelo
    for (int i = 0; i < 256; i++) {
        frekvence[i] = br.readInt();
    }

    // 3. Iz frekvenc ponovno zgradimo Shannon-Fano kode
    vector<Znak> seznam = narediSeznam(frekvence);
    shannonFano(seznam, 0, seznam.size() - 1);

    // 4. Izračunamo, koliko znakov moramo dekompresirati
    int steviloZnakov = 0;

    for (int i = 0; i < 256; i++) {
        steviloZnakov = steviloZnakov + frekvence[i];
    }

    // 5. Odpremo izhodno datoteko
    BinWriter bw("out_d.bin");

    // 6. Beremo bite in sestavljamo kodo
    vector<bool> trenutnaKoda;

    int zapisanihZnakov = 0;

    while (zapisanihZnakov < steviloZnakov) {
        bool bit = br.readBit();
        trenutnaKoda.push_back(bit);

        for (int i = 0; i < seznam.size(); i++) {
            if (seznam[i].koda == trenutnaKoda) {
                bw.writeByte(seznam[i].c);

                trenutnaKoda.clear();
                zapisanihZnakov = zapisanihZnakov + 1;

                break;
            }
        }
    }

    cout << "Dekompresija koncana. Ustvarjena datoteka: out_d.bin" << endl;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cout << "Uporaba: vaja5 <c ali d> <binarna datoteka>" << endl;
        return 1;
    }

    char nacin = argv[1][0];
    const char* pot = argv[2];

    if (nacin == 'c') {
        kompresiraj(pot);
    }
    else if (nacin == 'd') {
        dekompresiraj(pot);
    }
    else {
        cout << "Napacen nacin. Uporabi c za kompresijo ali d za dekompresijo." << endl;
        return 1;
    }

    return 0;
}


// g++ main.cpp -o vaja5
// ./vaja5 c alice.txt
// ./vaja5 d out.bin  