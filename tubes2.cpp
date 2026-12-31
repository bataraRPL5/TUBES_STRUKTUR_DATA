// SISTEM PEMESANAN LAUNDRY
// Tugas Besar Algoritma dan Struktur Data
//
// Struktur data yang digunakan:
//   1. Array dan Pointer : daftar layanan + harga per kg
//   2. Single Linked List: data seluruh pesanan
//   3. Queue             : antrian cucian (FIFO)
//   4. Stack             : riwayat pesanan selesai, untuk undo
//                          (LIFO)
//
// Fitur: CRUD, Search, Antrian, Undo, Statistik.
// Fitur tambahan: penyimpanan data ke file
// (laundry_data.txt). Data dimuat otomatis saat program
// dibuka dan disimpan otomatis setiap ada perubahan.
//
// Catatan desain: queue dan stack hanya menyimpan ID
// pesanan (bukan pointer ke pesanan) supaya aman saat
// sebuah pesanan dihapus dari linked list.

#include <iostream>
#include <string>
#include <limits>
#include <iomanip>
#include <cctype>
#include <fstream>   // baca/tulis file
#include <sstream>   // memecah teks per baris
#include <vector>
using namespace std;

// 1. ARRAY DAN POINTER - daftar layanan

// Satu jenis layanan laundry beserta harga per kg
struct Layanan {
    string nama;    // nama layanan
    double harga;   // harga per kg (Rp)
};

// Jumlah layanan tetap, maka cocok memakai array
const int JML_LAYANAN = 3;

// Array statis berisi seluruh layanan yang tersedia
Layanan daftarLayanan[JML_LAYANAN] = {
    {"Cuci Kering",  6000},
    {"Cuci Setrika", 8000},
    {"Setrika Saja", 5000}
};

// 2. SINGLE LINKED LIST - data pesanan

// Node linked list: satu node mewakili satu pesanan
struct Pesanan {
    int      id;        // ID unik pesanan
    string   nama;      // nama pelanggan
    string   hp;        // nomor HP pelanggan
    int      layanan;   // indeks pada array daftarLayanan
    double   berat;     // berat cucian (kg)
    double   total;     // total harga = berat * harga per kg
    bool     selesai;   // false = antri, true = selesai
    Pesanan* next;      // pointer ke pesanan berikutnya
};

// Pointer ke pesanan pertama (awal list)
Pesanan* head = nullptr;

// Deklarasi awal, didefinisikan di bagian penyimpanan file
void simpanData();

// 3. QUEUE - antrian pesanan (FIFO), dibuat dengan linked list

// Node queue/stack: hanya menyimpan ID pesanan
struct NodeId {
    int     id;
    NodeId* next;
};

// Depan antrian (yang akan diproses berikutnya)
NodeId* qFront = nullptr;
// Belakang antrian (tempat pesanan baru masuk)
NodeId* qRear  = nullptr;

// Enqueue: memasukkan ID ke belakang antrian
void enqueue(int id) {
    NodeId* baru = new NodeId{id, nullptr};
    if (qRear == nullptr) {     // antrian masih kosong
        qFront = qRear = baru;
    } else {
        qRear->next = baru;
        qRear = baru;
    }
}

// Dequeue: mengambil ID dari depan antrian.
// Mengembalikan -1 jika antrian kosong.
int dequeue() {
    if (qFront == nullptr) return -1;
    NodeId* hapus = qFront;
    int id = hapus->id;
    qFront = qFront->next;
    if (qFront == nullptr) qRear = nullptr;
    delete hapus;
    return id;
}

// Menyisipkan ID ke DEPAN antrian (dipakai oleh undo).
// Inilah alasan antrian dibuat dengan linked list:
// penyisipan di depan mudah dilakukan.
void sisipDepanAntrian(int id) {
    NodeId* baru = new NodeId{id, qFront};
    qFront = baru;
    if (qRear == nullptr) qRear = baru;
}

// Menghapus ID tertentu dari antrian
// (dipakai saat pesanan dihapus)
void hapusDariAntrian(int id) {
    NodeId* prev = nullptr;
    NodeId* cur  = qFront;
    while (cur != nullptr && cur->id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) return;     // tidak ada di antrian
    if (prev == nullptr) qFront = cur->next;
    else prev->next = cur->next;
    if (cur == qRear) qRear = prev; // elemen terakhir dihapus
    delete cur;
}

// 4. STACK - riwayat pesanan selesai (LIFO)

// Puncak stack (pesanan yang terakhir selesai)
NodeId* topStack = nullptr;

// Push: menaruh ID di puncak stack
void push(int id) {
    topStack = new NodeId{id, topStack};
}

// Pop: mengambil ID dari puncak stack.
// Mengembalikan -1 jika stack kosong.
int pop() {
    if (topStack == nullptr) return -1;
    NodeId* hapus = topStack;
    int id = hapus->id;
    topStack = topStack->next;
    delete hapus;
    return id;
}

// Menghapus ID tertentu dari stack
// (dipakai saat pesanan dihapus)
void hapusDariStack(int id) {
    NodeId* prev = nullptr;
    NodeId* cur  = topStack;
    while (cur != nullptr && cur->id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) return;
    if (prev == nullptr) topStack = cur->next;
    else prev->next = cur->next;
    delete cur;
}

// FUNGSI BANTU: input dan tampilan

// Membuang sisa karakter pada buffer input
void bersihkanInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Membaca bilangan bulat, mengulang sampai input valid
int bacaInt(const string& prompt) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x) {
            bersihkanInput();
            return x;
        }
        cout << "  Input harus berupa angka bulat.\n";
        bersihkanInput();
    }
}

// Membaca bilangan desimal positif, mengulang sampai valid
double bacaBerat(const string& prompt) {
    double x;
    while (true) {
        cout << prompt;
        if (cin >> x && x > 0) {
            bersihkanInput();
            return x;
        }
        cout << "  Berat harus berupa angka > 0.\n";
        bersihkanInput();
    }
}

// Membaca satu baris teks yang tidak boleh kosong
string bacaTeks(const string& prompt) {
    string s;
    while (true) {
        cout << prompt;
        getline(cin, s);
        if (!s.empty()) return s;
        cout << "  Input tidak boleh kosong.\n";
    }
}

// Mengubah string menjadi huruf kecil
// (untuk pencarian tanpa peduli huruf kapital)
string kecil(string s) {
    for (size_t i = 0; i < s.size(); i++)
        s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

// Menampilkan daftar layanan dari array
void tampilLayanan() {
    cout << "  Daftar layanan:\n";
    for (int i = 0; i < JML_LAYANAN; i++) {
        cout << "   " << i + 1 << ". "
             << left << setw(14) << daftarLayanan[i].nama
             << "Rp" << fixed << setprecision(0)
             << daftarLayanan[i].harga << "/kg\n";
    }
}

// Meminta pengguna memilih layanan.
// Mengembalikan indeks array (mulai dari 0).
int pilihLayanan() {
    tampilLayanan();
    int p;
    do {
        p = bacaInt("  Pilih layanan (1-"
                    + to_string(JML_LAYANAN) + "): ");
    } while (p < 1 || p > JML_LAYANAN);
    return p - 1;
}

// Menampilkan satu pesanan dalam satu baris
void tampilPesanan(const Pesanan* p) {
    cout << "  [" << p->id << "] "
         << left << setw(14) << p->nama
         << setw(14) << p->hp
         << setw(14) << daftarLayanan[p->layanan].nama
         << fixed << setprecision(1) << right
         << setw(5) << p->berat << " kg  "
         << "Rp" << setprecision(0) << setw(7) << p->total
         << "  " << (p->selesai ? "Selesai" : "Antri")
         << "\n";
}

// CRUD + SEARCH pada linked list

// Mencari pesanan berdasarkan ID.
// Mengembalikan nullptr jika tidak ada.
Pesanan* cariID(int id) {
    for (Pesanan* p = head; p != nullptr; p = p->next)
        if (p->id == id) return p;
    return nullptr;
}

// CREATE: menambah pesanan baru di akhir list
// dan memasukkannya ke antrian
void tambahPesanan() {
    cout << "\nTambah Pesanan\n";
    int id;
    while (true) {
        id = bacaInt("  ID pesanan        : ");
        if (id <= 0) {
            cout << "  ID harus lebih dari 0.\n";
        } else if (cariID(id) != nullptr) {
            cout << "  ID sudah dipakai, gunakan ID lain.\n";
        } else {
            break;
        }
    }

    Pesanan* baru = new Pesanan;
    baru->id      = id;
    baru->nama    = bacaTeks("  Nama pelanggan    : ");
    baru->hp      = bacaTeks("  No. HP            : ");
    baru->layanan = pilihLayanan();
    baru->berat   = bacaBerat("  Berat (kg)        : ");
    baru->total   = baru->berat
                    * daftarLayanan[baru->layanan].harga;
    baru->selesai = false;
    baru->next    = nullptr;

    // Sisipkan di akhir linked list
    if (head == nullptr) {
        head = baru;
    } else {
        Pesanan* p = head;
        while (p->next != nullptr) p = p->next;
        p->next = baru;
    }

    enqueue(id);    // pesanan baru langsung masuk antrian
    cout << "  Pesanan ditambahkan. Total: Rp"
         << fixed << setprecision(0) << baru->total << "\n";
    simpanData();
}

// READ: menampilkan seluruh pesanan
void tampilSemua() {
    cout << "\nSemua Pesanan\n";
    if (head == nullptr) {
        cout << "  (belum ada pesanan)\n";
        return;
    }
    for (Pesanan* p = head; p != nullptr; p = p->next)
        tampilPesanan(p);
}

// UPDATE: mengubah data pesanan berdasarkan ID
void ubahPesanan() {
    cout << "\nUbah Pesanan\n";
    Pesanan* p = cariID(bacaInt("  ID pesanan yang diubah: "));
    if (p == nullptr) {
        cout << "  Pesanan tidak ditemukan.\n";
        return;
    }

    tampilPesanan(p);
    cout << "  1. Nama  2. No. HP  3. Layanan  4. Berat\n";
    int pilih = bacaInt("  Yang diubah (1-4): ");
    switch (pilih) {
        case 1: p->nama = bacaTeks("  Nama baru: "); break;
        case 2: p->hp = bacaTeks("  No. HP baru: "); break;
        case 3: p->layanan = pilihLayanan(); break;
        case 4: p->berat = bacaBerat("  Berat baru (kg): ");
                break;
        default:
            cout << "  Pilihan tidak valid.\n";
            return;
    }
    // Hitung ulang total harga karena data bisa berubah
    p->total = p->berat * daftarLayanan[p->layanan].harga;
    cout << "  Data diperbarui.\n";
    simpanData();
}

// DELETE: menghapus pesanan dari list, antrian, dan stack
void hapusPesanan() {
    cout << "\nHapus Pesanan\n";
    int id = bacaInt("  ID pesanan yang dihapus: ");

    Pesanan* prev = nullptr;
    Pesanan* cur  = head;
    while (cur != nullptr && cur->id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) {
        cout << "  Pesanan tidak ditemukan.\n";
        return;
    }

    // Lepas node dari linked list
    if (prev == nullptr) head = cur->next;
    else prev->next = cur->next;
    delete cur;

    // ID juga harus hilang dari antrian dan riwayat
    hapusDariAntrian(id);
    hapusDariStack(id);
    cout << "  Pesanan dihapus.\n";
    simpanData();
}

// SEARCH: mencari berdasarkan ID atau nama pelanggan
void cariPesanan() {
    cout << "\nCari Pesanan\n"
         << "  1. Berdasarkan ID\n"
         << "  2. Berdasarkan nama\n";
    int pilih = bacaInt("  Pilih (1-2): ");
    if (pilih == 1) {
        Pesanan* p = cariID(bacaInt("  ID: "));
        if (p) tampilPesanan(p);
        else cout << "  Tidak ditemukan.\n";
    } else if (pilih == 2) {
        string kunci =
            kecil(bacaTeks("  Nama (boleh sebagian): "));
        bool ada = false;
        for (Pesanan* p = head; p != nullptr; p = p->next) {
            if (kecil(p->nama).find(kunci) != string::npos) {
                tampilPesanan(p);
                ada = true;
            }
        }
        if (!ada) cout << "  Tidak ditemukan.\n";
    } else {
        cout << "  Pilihan tidak valid.\n";
    }
}

// ANTRIAN (QUEUE) DAN UNDO (STACK)

// Menampilkan isi antrian dari depan ke belakang
void lihatAntrian() {
    cout << "\nAntrian Cucian (depan -> belakang)\n";
    if (qFront == nullptr) {
        cout << "  (antrian kosong)\n";
        return;
    }
    int no = 1;
    for (NodeId* n = qFront; n != nullptr; n = n->next) {
        Pesanan* p = cariID(n->id);
        cout << " " << no++ << ".";
        if (p) tampilPesanan(p);
    }
}

// Memproses pesanan di depan antrian:
// dequeue, tandai selesai, lalu push ke stack
void prosesBerikutnya() {
    cout << "\nProses Pesanan Berikutnya\n";
    int id = dequeue();
    if (id == -1) {
        cout << "  Antrian kosong.\n";
        return;
    }

    Pesanan* p = cariID(id);
    p->selesai = true;
    push(id);   // simpan ke riwayat agar bisa di-undo
    cout << "  Pesanan selesai diproses: ";
    tampilPesanan(p);
    simpanData();
}

// Undo: pesanan yang terakhir selesai dikembalikan
// ke DEPAN antrian
void undoSelesai() {
    cout << "\nUndo Pesanan Selesai\n";
    int id = pop();
    if (id == -1) {
        cout << "  Belum ada riwayat pesanan selesai.\n";
        return;
    }

    Pesanan* p = cariID(id);
    p->selesai = false;
    sisipDepanAntrian(id);  // jadi yang pertama diproses lagi
    cout << "  Dikembalikan ke depan antrian: ";
    tampilPesanan(p);
    simpanData();
}

// Menampilkan riwayat pesanan selesai (puncak stack dulu)
void lihatRiwayat() {
    cout << "\nRiwayat Selesai (terbaru -> terlama)\n";
    if (topStack == nullptr) {
        cout << "  (riwayat kosong)\n";
        return;
    }
    for (NodeId* n = topStack; n != nullptr; n = n->next) {
        Pesanan* p = cariID(n->id);
        if (p) tampilPesanan(p);
    }
}

// STATISTIK

// Menghitung dan menampilkan statistik dasar
// dari seluruh pesanan
void statistik() {
    cout << "\nStatistik\n";
    if (head == nullptr) {
        cout << "  (belum ada data)\n";
        return;
    }

    int total = 0;                      // jumlah pesanan
    int perLayanan[JML_LAYANAN] = {0};  // jumlah per layanan
    double pendapatan = 0;              // total pendapatan
    double jmlBerat = 0;                // total berat
    Pesanan* minP = head;               // berat terkecil
    Pesanan* maxP = head;               // berat terbesar

    for (Pesanan* p = head; p != nullptr; p = p->next) {
        total++;
        perLayanan[p->layanan]++;
        pendapatan += p->total;
        jmlBerat   += p->berat;
        if (p->berat < minP->berat) minP = p;
        if (p->berat > maxP->berat) maxP = p;
    }

    cout << "  Total pesanan     : " << total << "\n";
    for (int i = 0; i < JML_LAYANAN; i++)
        cout << "  - " << left << setw(13)
             << daftarLayanan[i].nama << ": "
             << perLayanan[i] << " pesanan\n";
    cout << "  Total pendapatan  : Rp" << fixed
         << setprecision(0) << pendapatan << "\n";
    cout << "  Rata-rata berat   : " << setprecision(2)
         << jmlBerat / total << " kg\n";
    cout << "  Berat minimum     : " << minP->berat
         << " kg (" << minP->nama << ")\n";
    cout << "  Berat maksimum    : " << maxP->berat
         << " kg (" << maxP->nama << ")\n";
}

// FITUR TAMBAHAN: PENYIMPANAN FILE
// Format file (satu baris per data, dipisah tanda "|"):
//   P|id|nama|hp|indeksLayanan|berat|selesai = satu pesanan
//   Q|id = isi antrian, dari depan ke belakang
//   S|id = isi stack, dari puncak ke dasar

const string FILE_DATA = "laundry_data.txt";

// Mengganti tanda "|" pada teks agar format file aman
string bersih(string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] == '|') s[i] = '/';
    return s;
}

// Menyimpan seluruh pesanan, antrian, dan stack ke file
void simpanData() {
    ofstream f(FILE_DATA.c_str());
    if (!f) {
        cout << "  Peringatan: data gagal disimpan.\n";
        return;
    }

    for (Pesanan* p = head; p != nullptr; p = p->next)
        f << "P|" << p->id << "|" << bersih(p->nama) << "|"
          << bersih(p->hp) << "|" << p->layanan << "|"
          << p->berat << "|" << (p->selesai ? 1 : 0) << "\n";
    for (NodeId* n = qFront; n != nullptr; n = n->next)
        f << "Q|" << n->id << "\n";
    for (NodeId* n = topStack; n != nullptr; n = n->next)
        f << "S|" << n->id << "\n";
}

// Memuat data dari file saat program dimulai.
// Baris yang rusak dilewati.
void muatData() {
    ifstream f(FILE_DATA.c_str());
    if (!f) return;         // file belum ada: data kosong

    vector<int> riwayat;    // ID stack, puncak ke dasar
    Pesanan* tail = nullptr;    // ujung list
    int jumlah = 0;
    string baris;

    while (getline(f, baris)) {
        if (baris.size() < 3 || baris[1] != '|') continue;
        char tipe = baris[0];
        stringstream ss(baris.substr(2));
        vector<string> kolom;
        string k;
        while (getline(ss, k, '|')) kolom.push_back(k);

        try {
            if (tipe == 'P' && kolom.size() == 6) {
                int id = stoi(kolom[0]);
                int lay = stoi(kolom[3]);
                double berat = stod(kolom[4]);
                // Validasi data sebelum dipakai
                if (id <= 0 || cariID(id) != nullptr)
                    continue;
                if (lay < 0 || lay >= JML_LAYANAN
                    || berat <= 0)
                    continue;

                Pesanan* baru = new Pesanan;
                baru->id = id;
                baru->nama = kolom[1];
                baru->hp = kolom[2];
                baru->layanan = lay;
                baru->berat = berat;
                // Total dihitung ulang dari berat dan harga
                baru->total =
                    berat * daftarLayanan[lay].harga;
                baru->selesai = (kolom[5] == "1");
                baru->next = nullptr;
                if (tail == nullptr) head = baru;
                else tail->next = baru;
                tail = baru;
                jumlah++;
            } else if (tipe == 'Q' && kolom.size() == 1) {
                int id = stoi(kolom[0]);
                Pesanan* p = cariID(id);
                if (p != nullptr && !p->selesai)
                    enqueue(id);
            } else if (tipe == 'S' && kolom.size() == 1) {
                int id = stoi(kolom[0]);
                Pesanan* p = cariID(id);
                if (p != nullptr && p->selesai)
                    riwayat.push_back(id);
            }
        } catch (...) {
            continue;       // baris tidak terbaca, lewati
        }
    }

    // Stack disimpan dari puncak ke dasar,
    // jadi di-push dari belakang
    for (int i = (int)riwayat.size() - 1; i >= 0; i--)
        push(riwayat[i]);

    if (jumlah > 0)
        cout << "Data dimuat dari file: "
             << jumlah << " pesanan.\n";
}

// MENU UTAMA

// Membebaskan seluruh memori sebelum program berakhir
void bebaskanMemori() {
    while (head != nullptr) {
        Pesanan* h = head;
        head = head->next;
        delete h;
    }
    while (dequeue() != -1) {}
    while (pop() != -1) {}
}

int main() {
    muatData();     // muat data tersimpan (jika ada)
    int pilih;
    do {
        cout << "\nSISTEM PEMESANAN LAUNDRY\n"
             << "  1. Tambah pesanan\n"
             << "  2. Lihat semua pesanan\n"
             << "  3. Ubah pesanan\n"
             << "  4. Hapus pesanan\n"
             << "  5. Cari pesanan\n"
             << "  6. Proses pesanan berikutnya\n"
             << "  7. Undo pesanan selesai\n"
             << "  8. Lihat antrian\n"
             << "  9. Lihat riwayat selesai\n"
             << " 10. Statistik\n"
             << "  0. Keluar\n";
        pilih = bacaInt("Pilih menu: ");

        switch (pilih) {
            case 1:  tambahPesanan();     break;
            case 2:  tampilSemua();       break;
            case 3:  ubahPesanan();       break;
            case 4:  hapusPesanan();      break;
            case 5:  cariPesanan();       break;
            case 6:  prosesBerikutnya();  break;
            case 7:  undoSelesai();       break;
            case 8:  lihatAntrian();      break;
            case 9:  lihatRiwayat();      break;
            case 10: statistik();         break;
            case 0:
                simpanData();
                cout << "Data disimpan. Terima kasih.\n";
                break;
            default:
                cout << "Menu tidak valid.\n";
        }
    } while (pilih != 0);

    bebaskanMemori();
    return 0;
}