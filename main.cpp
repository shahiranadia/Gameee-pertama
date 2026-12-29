#include "raylib.h"
#include <ctime>
#include <cmath>

// ==== FUNGSI BANTU MULAI ====
const int JUMLAH_MAKANAN = 2;   // paling banyak 2 makanan di arena

// tahap badan: 0 = normal (berat 0-12), 1 = gendut (13-25), 2 = gendut banget (26-38)
int hitungTahap(int berat)
{
    if (berat >= 26) return 2;
    if (berat >= 13) return 1;
    return 0;
}

// pengali skor ikut tahap badan: x1, x2, x3
int hitungPengali(int berat)
{
    return hitungTahap(berat) + 1;
}

const char* namaTahap(int berat)
{
    int tahap = hitungTahap(berat);
    if (tahap == 2) return "GENDUT BANGET";
    if (tahap == 1) return "GENDUT";
    return "NORMAL";
}

// munculin makanan baru sampai jumlahnya 1 atau 2 (diacak)
// jenis: 0 apel, 1 burger, 2 minuman
void munculkanMakanan(int jenis[], int kolomM[], int barisM[], bool ada[],
                      int kolomOrang, int barisOrang, int jumlahKolom, int jumlahBaris)
{
    int target = GetRandomValue(1, 2);

    int jumlahAda = 0;
    for (int i = 0; i < JUMLAH_MAKANAN; i++)
    {
        if (ada[i]) jumlahAda++;
    }

    for (int i = 0; i < JUMLAH_MAKANAN && jumlahAda < target; i++)
    {
        if (ada[i]) continue;

        // cari petak kosong (bukan petak manusia, bukan petak makanan lain)
        int k = 0;
        int b = 0;
        bool dapat = false;
        while (!dapat)
        {
            k = GetRandomValue(0, jumlahKolom - 1);
            b = GetRandomValue(0, jumlahBaris - 1);
            dapat = true;
            if (k == kolomOrang && b == barisOrang) dapat = false;
            for (int j = 0; j < JUMLAH_MAKANAN; j++)
            {
                if (ada[j] && kolomM[j] == k && barisM[j] == b) dapat = false;
            }
        }

        // pilih jenis: apel 45%, burger 30%, minuman 25%
        int acak = GetRandomValue(0, 99);
        int jenisBaru = 2;
        if (acak < 45) jenisBaru = 0;
        else if (acak < 75) jenisBaru = 1;

        jenis[i] = jenisBaru;
        kolomM[i] = k;
        barisM[i] = b;
        ada[i] = true;
        jumlahAda++;
    }
}
// ==== FUNGSI BANTU SELESAI ====

int main()
{
    // ukuran jendela dan arena (satuan piksel layar)
    const int lebarLayar = 1200;
    const int tinggiLayar = 675;
    const int ukuranPetak = 64;
    const int jumlahKolom = 18;
    const int jumlahBaris = 9;
    const int arenaX = 0;    // pojok kiri atas arena, pas di garis kotak lantai
    const int arenaY = 51;
    const int batasMeledak = 38;       // berat maksimal, di angka ini mulai hitung mundur
    const float jedaMeledak = 4.0f;    // lama nahan napas sebelum meledak (detik)

    // skala gambar (berapa kali dibesarin)
    const float skalaManusia = 4.0f;   // gambar 16x16 jadi 96x96
    const float skalaMakanan = 3.0f;   // gambar 16x16 jadi 48x48

    // area klik tombol menu (sama persis kayak posisi di gambar menu)
    Rectangle tombolMulai = {408, 330, 384, 96};
    Rectangle tombolKeluar = {408, 450, 384, 96};

    // area klik tombol di layar game over
    Rectangle tombolUlang = {408, 400, 384, 96};
    Rectangle tombolMenu = {408, 520, 384, 96};

    // warna
    Color warnaLedak1 = {255, 120, 0, 255};
    Color warnaLedak2 = {255, 235, 60, 255};

    // status program
    int layar = 0;
    bool keluar = false;
    bool perluReset = false;

    // data manusia (posisi dihitung per petak, bukan per piksel)
    int kolom = 8;
    int baris = 4;
    int arah = 3;          // 0 atas (W), 1 bawah (S), 2 kiri (A), 3 kanan (D)
    float timer = 0;       // ngitung waktu sejak langkah terakhir
    float jeda = 0.15f;    // makin besar makin lambat (ikut berat)

    // skor dan berat
    int skor = 0;
    int berat = 0;

    // data makanan
    int jenisMakanan[JUMLAH_MAKANAN];
    int kolomMakanan[JUMLAH_MAKANAN];
    int barisMakanan[JUMLAH_MAKANAN];
    bool adaMakanan[JUMLAH_MAKANAN];
    for (int i = 0; i < JUMLAH_MAKANAN; i++)
    {
        jenisMakanan[i] = 0;
        kolomMakanan[i] = 0;
        barisMakanan[i] = 0;
        adaMakanan[i] = false;
    }

    // animasi meledak
    float ledakTimer = 0;
    float tungguTimer = 0;   // ngitung 4 detik nahan napas

    InitWindow(lebarLayar, tinggiLayar, "Boom Belly");
    SetExitKey(KEY_NULL);   // ESC nggak nutup game, dipakai buat balik ke menu
    SetTargetFPS(60);
    SetRandomSeed((unsigned int)time(NULL));

    // gambar menu
    Texture2D latarMenu = LoadTexture("gambar/latar_menu.png");
    Texture2D mulaiBiasa = LoadTexture("gambar/tombol_mulai.png");
    Texture2D mulaiSorot = LoadTexture("gambar/tombol_mulai_hover.png");
    Texture2D keluarBiasa = LoadTexture("gambar/tombol_keluar.png");
    Texture2D keluarSorot = LoadTexture("gambar/tombol_keluar_hover.png");

    // gambar game over
    Texture2D latarOver = LoadTexture("gambar/latar_gameover.png");
    Texture2D ulangBiasa = LoadTexture("gambar/tombol_ulang.png");
    Texture2D ulangSorot = LoadTexture("gambar/tombol_ulang_hover.png");
    Texture2D menuBiasa = LoadTexture("gambar/tombol_menu.png");
    Texture2D menuSorot = LoadTexture("gambar/tombol_menu_hover.png");

    // gambar game
    Texture2D latarGame = LoadTexture("gambar/latar_game.png");
    Texture2D manusia[3];
    manusia[0] = LoadTexture("gambar/manusia_normal.png");
    manusia[1] = LoadTexture("gambar/manusia_gendut.png");
    manusia[2] = LoadTexture("gambar/manusia_gendutbanget.png");
    for (int i = 0; i < 3; i++)
    {
        SetTextureFilter(manusia[i], TEXTURE_FILTER_POINT);
    }
    Texture2D gambarMakanan[3];
    gambarMakanan[0] = LoadTexture("gambar/apel.png");
    gambarMakanan[1] = LoadTexture("gambar/burger.png");
    gambarMakanan[2] = LoadTexture("gambar/minuman.png");

    // biar pikselnya tajam waktu dibesarin

    for (int i = 0; i < 3; i++)
    {
        SetTextureFilter(gambarMakanan[i], TEXTURE_FILTER_POINT);
    }

    Texture2D ledakan[7];
    ledakan[0] = LoadTexture("gambar/ledak1.png");
    ledakan[1] = LoadTexture("gambar/ledak2.png");
    ledakan[2] = LoadTexture("gambar/ledak3.png");
    ledakan[3] = LoadTexture("gambar/ledak4.png");
    ledakan[4] = LoadTexture("gambar/ledak5.png");
    ledakan[5] = LoadTexture("gambar/ledak6.png");
    ledakan[6] = LoadTexture("gambar/ledak7.png");
    for (int i = 0; i < 7; i++) SetTextureFilter(ledakan[i], TEXTURE_FILTER_POINT);

    Texture2D ngomong[6];
    ngomong[0] = LoadTexture("gambar/ngomong.png");
    ngomong[1] = LoadTexture("gambar/ngomong1.png");
    ngomong[2] = LoadTexture("gambar/ngomong2.png");
    ngomong[3] = LoadTexture("gambar/ngomong3.png");
    ngomong[4] = LoadTexture("gambar/ngomong4.png");
    ngomong[5] = LoadTexture("gambar/ngomong5.png");
    for (int i = 0; i < 6; i++) SetTextureFilter(ngomong[i], TEXTURE_FILTER_POINT);

    while (!WindowShouldClose() && !keluar)
    {
        Vector2 mouse = GetMousePosition();
        bool diMulai = CheckCollisionPointRec(mouse, tombolMulai);
        bool diKeluar = CheckCollisionPointRec(mouse, tombolKeluar);
        bool diUlang = CheckCollisionPointRec(mouse, tombolUlang);
        bool diMenu = CheckCollisionPointRec(mouse, tombolMenu);

        // ---------- RESET (tiap mulai atau main lagi) ----------
        if (perluReset)
        {
            kolom = 8;
            baris = 4;
            arah = 3;
            timer = 0;
            skor = 0;
            berat = 0;
            ledakTimer = 0;
            tungguTimer = 0;
            for (int i = 0; i < JUMLAH_MAKANAN; i++) adaMakanan[i] = false;
            munculkanMakanan(jenisMakanan, kolomMakanan, barisMakanan, adaMakanan,
                             kolom, baris, jumlahKolom, jumlahBaris);
            perluReset = false;
        }

        // ---------- UPDATE ----------
        if (layar == 0)
        {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                if (diMulai)
                {
                    layar = 1;
                    perluReset = true;
                }
                if (diKeluar)
                {
                    keluar = true;
                }
            }
        }
        else if (layar == 1)
        {
            // belok
            if (IsKeyPressed(KEY_W)) arah = 0;
            if (IsKeyPressed(KEY_S)) arah = 1;
            if (IsKeyPressed(KEY_A)) arah = 2;
            if (IsKeyPressed(KEY_D)) arah = 3;

            if (IsKeyPressed(KEY_ESCAPE)) layar = 0;

            // makin berat, makin lama jeda antar langkah
            jeda = 0.15f + berat * 0.01f;

            // jalan satu petak tiap "jeda" detik
            timer = timer + GetFrameTime();
            if (timer >= jeda)
            {
                timer = 0;
                if (arah == 0) baris = baris - 1;
                if (arah == 1) baris = baris + 1;
                if (arah == 2) kolom = kolom - 1;
                if (arah == 3) kolom = kolom + 1;

                // tembus ke sisi seberang kalau lewat tepi
                if (baris < 0) baris = jumlahBaris - 1;
                if (baris >= jumlahBaris) baris = 0;
                if (kolom < 0) kolom = jumlahKolom - 1;
                if (kolom >= jumlahKolom) kolom = 0;

                // cek apakah nginjak makanan
                for (int i = 0; i < JUMLAH_MAKANAN; i++)
                {
                    if (adaMakanan[i] && kolomMakanan[i] == kolom && barisMakanan[i] == baris)
                    {
                        // apel: berat +1, 10 poin | minuman: +2, 20 poin | burger: +3, 40 poin
                        int tambahBerat = 1;
                        int poin = 10;
                        if (jenisMakanan[i] == 1) { tambahBerat = 3; poin = 40; }
                        if (jenisMakanan[i] == 2) { tambahBerat = 2; poin = 20; }

                        adaMakanan[i] = false;

                        if (berat + tambahBerat >= batasMeledak)
                        {
                            // suapan terakhir: berat mentok di batas, nahan napas dulu
                            // 4 detik baru meledak, suapan ini nggak dapat poin
                            berat = batasMeledak;
                            layar = 4;
                            tungguTimer = 0;
                        }
                        else
                        {
                            // poin dikali pengali tahap badan SEBELUM nambah berat
                            skor = skor + poin * hitungPengali(berat);
                            berat = berat + tambahBerat;
                        }

                        munculkanMakanan(jenisMakanan, kolomMakanan, barisMakanan, adaMakanan,
                                         kolom, baris, jumlahKolom, jumlahBaris);
                    }
                }
            }
        }
        else if (layar == 4)
        {
            // badan udah mentok: diem gemetar 4 detik, habis itu meledak
            if (IsKeyPressed(KEY_ESCAPE))
            {
                layar = 0;
            }
            else
            {
                tungguTimer = tungguTimer + GetFrameTime();
                if (tungguTimer >= jedaMeledak)
                {
                    layar = 2;
                    ledakTimer = 0;
                }
            }
        }
        else if (layar == 2)
        {
            // animasi meledak, habis itu game over
            ledakTimer = ledakTimer + GetFrameTime();
            if (ledakTimer >= 1.4f) layar = 3;
        }
        else if (layar == 3)
        {
            // main lagi: klik tombol ULANG atau tekan ENTER
            if (IsKeyPressed(KEY_ENTER) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && diUlang))
            {
                layar = 1;
                perluReset = true;
            }
            // balik ke menu: klik tombol MENU atau tekan ESC
            else if (IsKeyPressed(KEY_ESCAPE) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && diMenu))
            {
                layar = 0;
            }
        }

        // ---------- GAMBAR ----------
        BeginDrawing();

        if (layar == 0)
        {
            DrawTexture(latarMenu, 0, 0, WHITE);

            if (diMulai) DrawTexture(mulaiSorot, 408, 330, WHITE);
            else DrawTexture(mulaiBiasa, 408, 330, WHITE);

            if (diKeluar) DrawTexture(keluarSorot, 408, 450, WHITE);
            else DrawTexture(keluarBiasa, 408, 450, WHITE);
        }
        else if (layar == 3)
        {
            DrawTexture(latarOver, 0, 0, WHITE);

            // angka skor di dalam papan (tulisan SKOR-nya udah ada di gambar)
            const char* teksSkor = TextFormat("%d", skor);
            int lebarSkor = MeasureText(teksSkor, 64);
            DrawText(teksSkor, (lebarLayar - lebarSkor) / 2, 272, 64, Color{255, 235, 194, 255});

            if (diUlang) DrawTexture(ulangSorot, 408, 400, WHITE);
            else DrawTexture(ulangBiasa, 408, 400, WHITE);

            if (diMenu) DrawTexture(menuSorot, 408, 520, WHITE);
            else DrawTexture(menuBiasa, 408, 520, WHITE);
        }
        else
        {
            // latar lantai
            DrawTexture(latarGame, 0, 0, WHITE);

            // makanan (digambar di tengah petaknya)
            for (int i = 0; i < JUMLAH_MAKANAN; i++)
            {
                if (adaMakanan[i])
                {
                    Texture2D gambar = gambarMakanan[jenisMakanan[i]];
                    float lebar = gambar.width * skalaMakanan;
                    float tinggi = gambar.height * skalaMakanan;
                    float x = arenaX + kolomMakanan[i] * ukuranPetak + (ukuranPetak - lebar) / 2;
                    float y = arenaY + barisMakanan[i] * ukuranPetak + (ukuranPetak - tinggi) / 2;
                    DrawTextureEx(gambar, Vector2{x, y}, 0.0f, skalaMakanan, WHITE);
                }
            }

            // titik tengah petak manusia
            int pusatX = arenaX + kolom * ukuranPetak + ukuranPetak / 2;
            int pusatY = arenaY + baris * ukuranPetak + ukuranPetak / 2;

            if (layar == 1 || layar == 4)
            {
                int tahap = hitungTahap(berat);
                Texture2D gambar = manusia[tahap];

                // lompat: naik turun tiap langkah, makin gendut makin pendek
                float lompat = 0;
                if (layar == 1)
                {
                   float tinggiLompat = 28.0f - tahap * 6.0f;
                  lompat = sinf(PI * timer / jeda) * tinggiLompat;
                }

                // pas nahan napas: badan gemetar dan kedip merah (sementara)
                int getarX = 0;
                int getarY = 0;
                Color warnaBadan = WHITE;
                if (layar == 4)
                 {   
                    getarX = GetRandomValue(-1, 1);
                    getarY = GetRandomValue(-1, 1);
                    if ((int)(tungguTimer * 8) % 2 == 0) warnaBadan = Color{255, 110, 110, 255};
                }

                float lebar = gambar.width * skalaManusia;
                float tinggi = gambar.height * skalaManusia;
                Rectangle sumber = {0, 0, (float)gambar.width, (float)gambar.height};
                Rectangle tujuan = {pusatX - lebar / 2 + getarX, pusatY - tinggi / 2 - lompat + getarY, lebar, tinggi};
                DrawTexturePro(gambar, sumber, tujuan, Vector2{0, 0}, 0.0f, warnaBadan);
            }   

            if (layar == 4)
            {
                // 6 gambar dibagi rata selama 4 detik
                int f = (int)(tungguTimer / (jedaMeledak / 6));
                if (f > 5) f = 5;

                float skalaNgomong = 3.0f;
                float x = pusatX + 25;
                float y = pusatY - 40 - ngomong[f].height * skalaNgomong;

                // biar nggak keluar layar
                if (x + ngomong[f].width * skalaNgomong > lebarLayar) x = pusatX - 20 - ngomong[f].width * skalaNgomong;
                if (y < arenaY) y = arenaY;

                DrawTextureEx(ngomong[f], Vector2{x, y}, 0.0f, skalaNgomong, WHITE);
            }

            if (layar == 2)
            {
                int frame = (int)(ledakTimer / 0.2f);
                if (frame > 6) frame = 6;

            
                float skalaLedak = manusia[2].width * skalaManusia / ledakan[0].width;
                float x = pusatX - ledakan[frame].width * skalaLedak / 2;
                float y = pusatY - ledakan[frame].height * skalaLedak / 2;
                DrawTextureEx(ledakan[frame], Vector2{x, y}, 0.0f, skalaLedak, WHITE);
            }

            // tulisan di strip atas
            DrawText(TextFormat("SKOR: %d", skor), 20, 12, 28, WHITE);
            DrawText(TextFormat("BERAT: %d/%d   %s   x%d", berat, batasMeledak,
                                namaTahap(berat), hitungPengali(berat)), 330, 12, 28, WHITE);
        }

        EndDrawing();
    }

    UnloadTexture(latarMenu);
    UnloadTexture(mulaiBiasa);
    UnloadTexture(mulaiSorot);
    UnloadTexture(keluarBiasa);
    UnloadTexture(keluarSorot);
    UnloadTexture(latarOver);
    UnloadTexture(ulangBiasa);
    UnloadTexture(ulangSorot);
    UnloadTexture(manusia[0]);
    UnloadTexture(manusia[1]);
    UnloadTexture(manusia[2]);
    UnloadTexture(menuBiasa);
    UnloadTexture(menuSorot);
    UnloadTexture(latarGame);

    for (int i = 0; i < 7; i++) UnloadTexture(ledakan[i]);
    for (int i = 0; i < 6; i++) UnloadTexture(ngomong[i]);

    for (int i = 0; i < 3; i++)
    {
        UnloadTexture(gambarMakanan[i]);
    }
    CloseWindow();

    return 0;
}