#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MALZEME_SAYISI 8
#define DENEY_SAYISI   9
#define C_SU           4186.0   /* Suyun özgül ısısı (J/kg·K) */

/* ------------------------------------------------------------------------- */
/*  Birim dizileri: değer 1'den küçükse bir alt birime (x1000) geçilir.       */
/* ------------------------------------------------------------------------- */
static const char *const BR_J[]    = {"J", "mJ", "µJ", "nJ"};
static const char *const BR_W[]    = {"W", "mW", "µW", "nW"};
static const char *const BR_KG[]   = {"kg", "g", "mg", "µg"};
static const char *const BR_MM[]   = {"mm", "µm", "nm"};
static const char *const BR_CM3[]  = {"cm³", "mm³"};
static const char *const BR_JK[]   = {"J/K", "mJ/K", "µJ/K", "nJ/K"};
static const char *const BR_S[]    = {"s", "ms", "µs", "ns"};
static const char *const BR_DT[]   = {"°C", "m°C", "µ°C"};
static const char *const BR_SIC[]  = {"°C"};

/* ========================================================================= */
/*  1) GİRDİ YARDIMCILARI                                                    */
/* ========================================================================= */

/* Girdi akışı biterse (EOF) sonsuz döngüye girmeden düzgünce kapanır. */
static void girdiBitti(void)
{
    printf("\n[BİLGİ] Girdi akışı sona erdi. Program kapatılıyor.\n");
    exit(EXIT_SUCCESS);
}

/* Bir satırı okur, satır sonu karakterini siler, uzun satırın kalanını atar. */
static void satirOku(char *tampon, int boy)
{
    size_t uzunluk;

    if (fgets(tampon, boy, stdin) == NULL) {
        girdiBitti();
    }
    uzunluk = strcspn(tampon, "\r\n");
    if (*(tampon + uzunluk) == '\0') {      /* satır sonu yok: satır uzundu */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* kalan karakterleri at */
        }
    }
    *(tampon + uzunluk) = '\0';
}

/* Geçerli bir gerçel sayı girilene kadar sorar (virgül de ondalık ayracı). */
static double sayiOku(const char *istem)
{
    char tampon[128];
    char *son;
    double d;

    while (1) {
        printf("%s", istem);
        satirOku(tampon, (int)sizeof(tampon));
        for (char *p = tampon; *p != '\0'; p++) {
            if (*p == ',') {
                *p = '.';
            }
        }
        d = strtod(tampon, &son);
        if (son == tampon) {
            printf("[UYARI] Geçersiz giriş! Lütfen bir sayı girin.\n");
            continue;
        }
        while (isspace((unsigned char)*son)) {
            son++;
        }
        if (*son != '\0' || !isfinite(d)) {
            printf("[UYARI] Geçersiz giriş! Lütfen yalnızca bir sayı girin.\n");
            continue;
        }
        return d;
    }
}

/*
 * Kütle, uzunluk, alan, hacim, kalınlık ve güç negatif olamaz:
 * negatif değer TERNARY operatör ile mutlak değere çevrilir
 * (if / abs / fabs kullanılmaz). "+ 0.0" işlemi -0.0'ı +0.0 yapar.
 */
static double pozitifSayiOku(const char *istem)
{
    double v = sayiOku(istem);
    int negatifti = (v < 0.0);

    v = (v < 0.0) ? -v : (v + 0.0);
    printf("%s", negatifti ? "  [BİLGİ] Negatif değer girildi; mutlak değeri alındı.\n" : "");
    return v;
}

/* Menü seçimini okur: yalnızca 0-9 arası tam sayı kabul edilir. */
static int menuSecimiOku(void)
{
    char tampon[64];
    char *son;
    long v;

    while (1) {
        printf("Seçiminiz (0-%d): ", DENEY_SAYISI);
        satirOku(tampon, (int)sizeof(tampon));
        v = strtol(tampon, &son, 10);
        if (son != tampon) {
            while (isspace((unsigned char)*son)) {
                son++;
            }
        }
        if (son == tampon || *son != '\0' || v < 0 || v > DENEY_SAYISI) {
            printf("[UYARI] Menü dışı seçim! Lütfen 0 ile %d arasında bir sayı girin.\n",
                   DENEY_SAYISI);
            continue;
        }
        return (int)v;
    }
}

/* Mühendis adı ve laboratuvar sicil numarasını alır. */
static void bilgiAl(char *ad, int adBoy, char *sicil, int sicilBoy)
{
    int gecerli;

    do {
        printf("Mühendisin adı soyadı  : ");
        satirOku(ad, adBoy);
        gecerli = 0;
        for (const char *p = ad; *p != '\0'; p++) {
            if (!isspace((unsigned char)*p)) {
                gecerli = 1;
            }
        }
        if (!gecerli) {
            printf("[UYARI] Ad boş olamaz, lütfen tekrar girin.\n");
        }
    } while (!gecerli);

    do {
        printf("Laboratuvar sicil no   : ");
        satirOku(sicil, sicilBoy);
        gecerli = (*sicil != '\0');
        for (const char *p = sicil; *p != '\0'; p++) {
            if (!isdigit((unsigned char)*p)) {
                gecerli = 0;
            }
        }
        if (!gecerli) {
            printf("[UYARI] Sicil no yalnızca rakamlardan oluşmalı ve boş olmamalıdır.\n");
        }
    } while (!gecerli);
}

/* ========================================================================= */
/*  2) ÇIKTI YARDIMCILARI                                                    */
/* ========================================================================= */

/* UTF-8 metni, karakter sayısına göre (bayta göre değil) boşlukla hizalar. */
static void padYaz(const char *s, int genislik)
{
    int karakter = 0;

    printf("%s", s);
    for (const char *p = s; *p != '\0'; p++) {
        if ((((unsigned char)*p) & 0xC0) != 0x80) {   /* devam baytı değilse */
            karakter++;
        }
    }
    for (int k = karakter; k < genislik; k++) {
        putchar(' ');
    }
}

/*
 * Değeri 2 ondalık basamakla ve birimiyle metne çevirir. Değer 1'den küçükse
 * (ve sıfır değilse) 1000 ile çarpıp bir alt birime geçer (örn. 0.0023 m ->
 * 2.30 mm gibi). "seviye", birim dizisindeki kullanılabilir birim sayısıdır.
 */
static void birimliYaz(char *t, size_t boy, double d, const char *const *br, int seviye)
{
    double mut = (d < 0.0) ? -d : d;
    int k = 0;

    d = d + 0.0;
    while (k < seviye - 1 && mut != 0.0 && mut < 1.0) {
        d *= 1000.0;
        mut *= 1000.0;
        k++;
    }
    d = (d > -0.005 && d < 0.005) ? 0.0 : d;      /* "-0.00" görünmesin */
    snprintf(t, boy, "%.2f %s", d, *(br + k));
}

/* Başlıktaki girdi değerlerini yazar (çok küçük/büyükse bilimsel gösterim). */
static void girdiYaz(char *t, size_t boy, double d)
{
    double mut = (d < 0.0) ? -d : d;

    d = d + 0.0;
    if (mut != 0.0 && (mut < 0.01 || mut >= 1.0e9)) {
        snprintf(t, boy, "%.3e", d);
    } else {
        snprintf(t, boy, "%.2f", d);
    }
}

/* "Deney Tutanağı" başlığı: mühendis bilgisi + deney adı + girdiler. */
static void tutanakBasligi(const char *ad, const char *sicil, int no,
                           const char *deneyAdi, const char *girdiler)
{
    printf("\n========== DENEY TUTANAĞI ==========\n");
    printf("Mühendis : %s\n", ad);
    printf("Sicil No : %s\n", sicil);
    if (strlen(girdiler) > 34) {            /* uzun girdi listesi ikinci satıra */
        printf("Deney %d : %s\n", no, deneyAdi);
        printf("Girdiler : %s\n", girdiler);
    } else {
        printf("Deney %d : %s (%s)\n", no, deneyAdi, girdiler);
    }
    printf("------------------------------------\n");
}

static void ayracYaz(void)
{
    printf("------------------------------------\n");
}

/* Bir malzeme satırı: "Bakır      : <etiket> = <değer>" */
static void satirYaz(const char *ad, const char *etiket, const char *deger, const char *ek)
{
    padYaz(ad, 10);
    printf(" : %s = %s%s\n", etiket, deger, ek);
}

/* ========================================================================= */
/*  3) ORTAK FONKSİYON: en yüksek / en düşük sonuç                           */
/* ========================================================================= */

/*
 * İşaretli değerler karşılaştırılır (-1280, -9000'den büyüktür).
 * Eşitlikte indisi küçük olan malzeme kalır (yalnızca kesin > ve < kullanılır).
 */
static void enBuyukEnKucuk(const double *sonuclar, int n, int *maxIndis, int *minIndis)
{
    *maxIndis = 0;
    *minIndis = 0;
    for (int i = 1; i < n; i++) {
        if (*(sonuclar + i) > *(sonuclar + *maxIndis)) {
            *maxIndis = i;
        }
        if (*(sonuclar + i) < *(sonuclar + *minIndis)) {
            *minIndis = i;
        }
    }
}

/* enBuyukEnKucuk ile bulunan malzemeleri ekrana yazar. */
static void enYuksekEnDusukYaz(const char *const *mal, const double *sonuc,
                               const char *const *br, int seviye)
{
    int mx, mn;
    char t[64];

    enBuyukEnKucuk(sonuc, MALZEME_SAYISI, &mx, &mn);

    birimliYaz(t, sizeof(t), *(sonuc + mx), br, seviye);
    padYaz("En yüksek", 9);
    printf(" : %s (%s)\n", *(mal + mx), t);

    birimliYaz(t, sizeof(t), *(sonuc + mn), br, seviye);
    padYaz("En düşük", 9);
    printf(" : %s (%s)\n", *(mal + mn), t);
}

/* Saniyeyi "dakika : saniye" biçiminde yazar (0.01 s doğrulukla). */
static void dkSnYaz(char *t, size_t boy, double sn)
{
    long long yuzde;

    if (sn >= 1.0e12) {
        snprintf(t, boy, "çok büyük süre");
        return;
    }
    yuzde = llround(sn * 100.0);
    snprintf(t, boy, "%lld dk : %02lld.%02lld sn",
             yuzde / 6000, (yuzde % 6000) / 100, yuzde % 100);
}

/* ========================================================================= */
/*  4) DENEYLER (her biri ayrı fonksiyon; girdiler ve diziler pointer ile)   */
/* ========================================================================= */

/* Bellek ayrılamadığında verilen ortak uyarı. */
static void bellekHatasi(void)
{
    printf("[HATA] Bellek ayrılamadı (calloc NULL döndürdü); deney yapılamadı!\n");
}

/* --- Deney 1: Isı Miktarı  Q = m·c·ΔT ------------------------------------ */
static int deney1(const char *ad, const char *sicil, const char *const *mal,
                  const double *c, const double *m, const double *dT)
{
    char g[160], gm[48], gdt[48], t[64];
    double *sonuc = (double *)calloc(MALZEME_SAYISI, sizeof(double));

    if (sonuc == NULL) {
        bellekHatasi();
        return 0;
    }
    for (int i = 0; i < MALZEME_SAYISI; i++) {
        *(sonuc + i) = (*m) * (*(c + i)) * (*dT);
    }

    girdiYaz(gm, sizeof(gm), *m);
    girdiYaz(gdt, sizeof(gdt), *dT);
    snprintf(g, sizeof(g), "m = %s kg, ΔT = %s °C", gm, gdt);
    tutanakBasligi(ad, sicil, 1, "Isı Miktarı", g);

    for (int i = 0; i < MALZEME_SAYISI; i++) {
        double q = *(sonuc + i);
        birimliYaz(t, sizeof(t), q, BR_J, 4);
        satirYaz(*(mal + i), "Q", t,
                 (q < 0.0) ? "  (cisim ısı verdi)"
                           : ((q > 0.0) ? "  (cisim ısı aldı)" : "  (ısı alışverişi yok)"));
    }
    ayracYaz();
    enYuksekEnDusukYaz(mal, sonuc, BR_J, 4);

    free(sonuc);
    return 1;
}

/* --- Deney 2: Sıcaklık Değişimi  ΔT = Q / (m·c) -------------------------- */
static int deney2(const char *ad, const char *sicil, const char *const *mal,
                  const double *c, const double *Q, const double *m)
{
    char g[160], gq[48], gm[48], t[64];
    double *sonuc = (double *)calloc(MALZEME_SAYISI, sizeof(double));

    if (sonuc == NULL) {
        bellekHatasi();
        return 0;
    }
    for (int i = 0; i < MALZEME_SAYISI; i++) {
        *(sonuc + i) = (*Q) / ((*m) * (*(c + i)));      /* m != 0 garantili */
    }

    girdiYaz(gq, sizeof(gq), *Q);
    girdiYaz(gm, sizeof(gm), *m);
    snprintf(g, sizeof(g), "Q = %s J, m = %s kg", gq, gm);
    tutanakBasligi(ad, sicil, 2, "Sıcaklık Değişimi", g);

    for (int i = 0; i < MALZEME_SAYISI; i++) {
        birimliYaz(t, sizeof(t), *(sonuc + i), BR_DT, 3);
        satirYaz(*(mal + i), "ΔT", t, "");
    }
    ayracYaz();
    enYuksekEnDusukYaz(mal, sonuc, BR_DT, 3);
    printf("%s\n", (*Q > 0.0) ? "Yorum : Q > 0, cisimler ısı aldı ve ısındı."
                              : ((*Q < 0.0) ? "Yorum : Q < 0, cisimler ısı verdi ve soğudu."
                                            : "Yorum : Q = 0, sıcaklık değişmedi."));

    free(sonuc);
    return 1;
}

/* --- Deney 3: Kütle Ölçümü  m = ρ·V --------------------------------------- */
static int deney3(const char *ad, const char *sicil, const char *const *mal,
                  const double *ro, const double *V)
{
    char g[160], gv[48], t[64];
    double *sonuc = (double *)calloc(MALZEME_SAYISI, sizeof(double));

    if (sonuc == NULL) {
        bellekHatasi();
        return 0;
    }
    for (int i = 0; i < MALZEME_SAYISI; i++) {
        *(sonuc + i) = (*(ro + i)) * (*V);
    }

    girdiYaz(gv, sizeof(gv), *V);
    snprintf(g, sizeof(g), "V = %s m³", gv);
    tutanakBasligi(ad, sicil, 3, "Kütle Ölçümü", g);

    for (int i = 0; i < MALZEME_SAYISI; i++) {
        birimliYaz(t, sizeof(t), *(sonuc + i), BR_KG, 4);
        satirYaz(*(mal + i), "m", t, "");
    }
    ayracYaz();
    enYuksekEnDusukYaz(mal, sonuc, BR_KG, 4);

    free(sonuc);
    return 1;
}

/* --- Deney 4: Isı Sığası  C = ρ·V·c  (iki farklı malzeme dizisi) ---------- */
static int deney4(const char *ad, const char *sicil, const char *const *mal,
                  const double *ro, const double *c, const double *V)
{
    char g[160], gv[48], t[64];
    double *sonuc = (double *)calloc(MALZEME_SAYISI, sizeof(double));

    if (sonuc == NULL) {
        bellekHatasi();
        return 0;
    }
    for (int i = 0; i < MALZEME_SAYISI; i++) {
        double kutle = (*(ro + i)) * (*V);              /* önce kütle */
        *(sonuc + i) = kutle * (*(c + i));              /* sonra ısı sığası */
    }

    girdiYaz(gv, sizeof(gv), *V);
    snprintf(g, sizeof(g), "V = %s m³", gv);
    tutanakBasligi(ad, sicil, 4, "Isı Sığası", g);

    for (int i = 0; i < MALZEME_SAYISI; i++) {
        birimliYaz(t, sizeof(t), *(sonuc + i), BR_JK, 4);
        satirYaz(*(mal + i), "C", t, "");
    }
    ayracYaz();
    enYuksekEnDusukYaz(mal, sonuc, BR_JK, 4);

    free(sonuc);
    return 1;
}

/* --- Deney 5: Boyca Uzama  ΔL = L0·α·ΔT,  L = L0 + ΔL --------------------- */
static int deney5(const char *ad, const char *sicil, const char *const *mal,
                  const double *alfa, const double *L0, const double *dT)
{
    char g[160], gl[48], gdt[48], t[64];
    double *sonuc = (double *)calloc(MALZEME_SAYISI, sizeof(double));

    if (sonuc == NULL) {
        bellekHatasi();
        return 0;
    }
    for (int i = 0; i < MALZEME_SAYISI; i++) {
        *(sonuc + i) = (*L0) * (*(alfa + i)) * (*dT) * 1000.0;   /* ΔL (mm) */
    }

    girdiYaz(gl, sizeof(gl), *L0);
    girdiYaz(gdt, sizeof(gdt), *dT);
    snprintf(g, sizeof(g), "L₀ = %s m, ΔT = %s °C", gl, gdt);
    tutanakBasligi(ad, sicil, 5, "Boyca Uzama", g);

    for (int i = 0; i < MALZEME_SAYISI; i++) {
        double dLmm = *(sonuc + i);
        double Lson = (*L0) + dLmm / 1000.0;            /* son boy (m) */
        char son[64];
        birimliYaz(t, sizeof(t), dLmm, BR_MM, 3);
        snprintf(son, sizeof(son), " | L = %.6f m", Lson);
        satirYaz(*(mal + i), "ΔL", t, son);
    }
    ayracYaz();
    enYuksekEnDusukYaz(mal, sonuc, BR_MM, 3);

    free(sonuc);
    return 1;
}

/* --- Deney 6: Hacimce Genleşme  ΔV = V0·(3α)·ΔT --------------------------- */
static int deney6(const char *ad, const char *sicil, const char *const *mal,
                  const double *alfa, const double *V0, const double *dT)
{
    char g[160], gv[48], gdt[48], t[64];
    double *sonuc = (double *)calloc(MALZEME_SAYISI, sizeof(double));

    if (sonuc == NULL) {
        bellekHatasi();
        return 0;
    }
    for (int i = 0; i < MALZEME_SAYISI; i++) {
        double dVm3 = (*V0) * (3.0 * (*(alfa + i))) * (*dT);    /* m³ */
        *(sonuc + i) = dVm3 * 1.0e6;                            /* cm³ */
    }

    girdiYaz(gv, sizeof(gv), *V0);
    girdiYaz(gdt, sizeof(gdt), *dT);
    snprintf(g, sizeof(g), "V₀ = %s m³, ΔT = %s °C", gv, gdt);
    tutanakBasligi(ad, sicil, 6, "Hacimce Genleşme", g);

    for (int i = 0; i < MALZEME_SAYISI; i++) {
        birimliYaz(t, sizeof(t), *(sonuc + i), BR_CM3, 2);
        satirYaz(*(mal + i), "ΔV", t, "");
    }
    ayracYaz();
    enYuksekEnDusukYaz(mal, sonuc, BR_CM3, 2);

    free(sonuc);
    return 1;
}

/* --- Deney 7: Isı İletimi  P = k·A·(T1 - T2) / d -------------------------- */
static int deney7(const char *ad, const char *sicil, const char *const *mal,
                  const double *k, const double *A, const double *d,
                  const double *T1, const double *T2)
{
    char g[320], ga[48], gd[48], g1[48], g2[48], t[64];
    double *sonuc = (double *)calloc(MALZEME_SAYISI, sizeof(double));

    if (sonuc == NULL) {
        bellekHatasi();
        return 0;
    }
    for (int i = 0; i < MALZEME_SAYISI; i++) {
        *(sonuc + i) = (*(k + i)) * (*A) * ((*T1) - (*T2)) / (*d);  /* d != 0 */
    }

    girdiYaz(ga, sizeof(ga), *A);
    girdiYaz(gd, sizeof(gd), *d);
    girdiYaz(g1, sizeof(g1), *T1);
    girdiYaz(g2, sizeof(g2), *T2);
    snprintf(g, sizeof(g), "A = %s m², d = %s m, T₁ = %s °C, T₂ = %s °C", ga, gd, g1, g2);
    tutanakBasligi(ad, sicil, 7, "Isı İletimi", g);

    for (int i = 0; i < MALZEME_SAYISI; i++) {
        birimliYaz(t, sizeof(t), *(sonuc + i), BR_W, 4);
        satirYaz(*(mal + i), "P", t, "");
    }
    ayracYaz();
    enYuksekEnDusukYaz(mal, sonuc, BR_W, 4);
    printf("%s\n", (*T1 > *T2) ? "Yorum : T₁ > T₂, ısı sıcak taraftan soğuk tarafa akar."
                               : ((*T1 < *T2) ? "Yorum : T₁ < T₂, P negatif; ısı T₂ tarafından T₁ tarafına akar."
                                              : "Yorum : T₁ = T₂, sıcaklık farkı yok; ısı akışı olmaz."));

    free(sonuc);
    return 1;
}

/* --- Deney 8: Isıtıcı Süresi  t = m·c·ΔT / P ----------------------------- */
static int deney8(const char *ad, const char *sicil, const char *const *mal,
                  const double *c, const double *m, const double *dT, const double *P)
{
    char g[200], gm[48], gdt[48], gp[48], t[64], dk[64], ek[96];
    double *sonuc = (double *)calloc(MALZEME_SAYISI, sizeof(double));

    if (sonuc == NULL) {
        bellekHatasi();
        return 0;
    }
    for (int i = 0; i < MALZEME_SAYISI; i++) {
        *(sonuc + i) = (*m) * (*(c + i)) * (*dT) / (*P);       /* P != 0 */
    }

    girdiYaz(gm, sizeof(gm), *m);
    girdiYaz(gdt, sizeof(gdt), *dT);
    girdiYaz(gp, sizeof(gp), *P);
    snprintf(g, sizeof(g), "m = %s kg, ΔT = %s °C, P = %s W", gm, gdt, gp);
    tutanakBasligi(ad, sicil, 8, "Isıtıcı Süresi", g);

    for (int i = 0; i < MALZEME_SAYISI; i++) {
        birimliYaz(t, sizeof(t), *(sonuc + i), BR_S, 4);
        dkSnYaz(dk, sizeof(dk), *(sonuc + i));
        snprintf(ek, sizeof(ek), "  [%s]", dk);
        satirYaz(*(mal + i), "t", t, ek);
    }
    ayracYaz();
    enYuksekEnDusukYaz(mal, sonuc, BR_S, 4);

    free(sonuc);
    return 1;
}

/* --- Deney 9: Isıl Denge (Kalorimetre) ------------------------------------ */
static int deney9(const char *ad, const char *sicil, const char *const *mal,
                  const double *c, const double *m1, const double *T1,
                  const double *m2, const double *T2)
{
    char g[320], gm1[48], g1[48], gm2[48], g2[48], t[64];
    double *sonuc = (double *)calloc(MALZEME_SAYISI, sizeof(double));

    if (sonuc == NULL) {
        bellekHatasi();
        return 0;
    }
    for (int i = 0; i < MALZEME_SAYISI; i++) {
        double pay   = (*m1) * (*(c + i)) * (*T1) + (*m2) * C_SU * (*T2);
        double payda = (*m1) * (*(c + i)) + (*m2) * C_SU;      /* > 0 garantili */
        *(sonuc + i) = pay / payda;
    }

    girdiYaz(gm1, sizeof(gm1), *m1);
    girdiYaz(g1, sizeof(g1), *T1);
    girdiYaz(gm2, sizeof(gm2), *m2);
    girdiYaz(g2, sizeof(g2), *T2);
    snprintf(g, sizeof(g), "m₁ = %s kg, T₁ = %s °C, m₂ = %s kg, T₂ = %s °C",
             gm1, g1, gm2, g2);
    tutanakBasligi(ad, sicil, 9, "Isıl Denge (Kalorimetre)", g);

    for (int i = 0; i < MALZEME_SAYISI; i++) {
        birimliYaz(t, sizeof(t), *(sonuc + i), BR_SIC, 1);
        satirYaz(*(mal + i), "T_son", t, "");
    }
    ayracYaz();
    enYuksekEnDusukYaz(mal, sonuc, BR_SIC, 1);
    printf("%s\n", (*T1 > *T2) ? "Yorum : malzeme ısı verdi, su ısı aldı."
                               : ((*T1 < *T2) ? "Yorum : malzeme ısı aldı, su ısı verdi."
                                              : "Yorum : ısı alışverişi olmadı."));

    free(sonuc);
    return 1;
}

/* ========================================================================= */
/*  5) MENÜ VE OTURUM ÖZETİ                                                  */
/* ========================================================================= */

static void menuYaz(void)
{
    printf("\n============== DENEY MENÜSÜ ==============\n");
    printf(" 1. Isı Miktarı Deneyi\n");
    printf(" 2. Sıcaklık Değişimi Deneyi\n");
    printf(" 3. Kütle Ölçüm Deneyi\n");
    printf(" 4. Isı Sığası Deneyi\n");
    printf(" 5. Boyca Uzama Deneyi\n");
    printf(" 6. Hacimce Genleşme Deneyi\n");
    printf(" 7. Isı İletimi Deneyi\n");
    printf(" 8. Isıtıcı Süresi Deneyi\n");
    printf(" 9. Isıl Denge (Kalorimetre) Deneyi\n");
    printf(" 0. Çıkış\n");
    printf("==========================================\n");
}

static void ozetYaz(const char *ad, const char *sicil, const int *sayac,
                    const char *const *deneyAdlari, int toplam)
{
    printf("\n============ OTURUM ÖZETİ ============\n");
    printf("Mühendis : %s\n", ad);
    printf("Sicil No : %s\n", sicil);
    printf("Bu oturumda yapılan deney sayısı : %d\n", toplam);
    for (int i = 1; i <= DENEY_SAYISI; i++) {
        if (*(sayac + i) > 0) {
            printf("  Deney %d - %s : %d kez\n", i, *(deneyAdlari + i), *(sayac + i));
        }
    }
    printf("Programdan çıkılıyor. İyi çalışmalar!\n");
}

/* ========================================================================= */
/*  6) ANA PROGRAM                                                           */
/* ========================================================================= */

int main(void)
{
    /* Malzeme verileri: AYNI İNDİSLİ paralel diziler (0: Alüminyum ... 7: Cam) */
    const char *malzemeler[MALZEME_SAYISI] = {
        "Alüminyum", "Bakır", "Demir", "Gümüş", "Altın", "Kurşun", "Titanyum", "Cam"
    };
    double ozgulIsi[MALZEME_SAYISI]    = {900.0, 385.0, 450.0, 235.0, 129.0, 128.0, 523.0, 840.0};
    double ozkutle[MALZEME_SAYISI]     = {2700.0, 8960.0, 7870.0, 10490.0, 19300.0, 11340.0, 4510.0, 2500.0};
    double uzamaKats[MALZEME_SAYISI]   = {23e-6, 17e-6, 12e-6, 19e-6, 14e-6, 29e-6, 8.6e-6, 9e-6};
    double iletkenlik[MALZEME_SAYISI]  = {237.0, 401.0, 80.0, 429.0, 318.0, 35.0, 22.0, 1.0};

    const char *deneyAdlari[DENEY_SAYISI + 1] = {
        "Çıkış", "Isı Miktarı", "Sıcaklık Değişimi", "Kütle Ölçümü", "Isı Sığası",
        "Boyca Uzama", "Hacimce Genleşme", "Isı İletimi", "Isıtıcı Süresi",
        "Isıl Denge (Kalorimetre)"
    };

    char ad[100];
    char sicil[32];
    int sayac[DENEY_SAYISI + 1] = {0};     /* deney başına yapılma sayısı */
    int toplam = 0;
    int secim;
    int basarili;

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);           /* Türkçe karakterler için */
    SetConsoleCP(CP_UTF8);
#endif

    printf("==========================================================\n");
    printf("      ISIL DENEYLER LABORATUVARI - SİMÜLASYON PROGRAMI\n");
    printf("==========================================================\n");
    bilgiAl(ad, (int)sizeof(ad), sicil, (int)sizeof(sicil));
    printf("\nHoş geldiniz, %s (Sicil No: %s).\n", ad, sicil);

    while (1) {
        double m = 0.0, dT = 0.0, Q = 0.0, V = 0.0, L0 = 0.0, V0 = 0.0;
        double A = 0.0, d = 0.0, T1 = 0.0, T2 = 0.0, P = 0.0, m1 = 0.0, m2 = 0.0;

        menuYaz();
        secim = menuSecimiOku();
        if (secim == 0) {
            break;
        }
        basarili = 0;

        switch (secim) {
        case 1:
            m  = pozitifSayiOku("Cismin kütlesi m (kg)          : ");
            dT = sayiOku("Sıcaklık değişimi ΔT (°C)      : ");
            basarili = deney1(ad, sicil, malzemeler, ozgulIsi, &m, &dT);
            break;

        case 2:
            Q = sayiOku("Verilen ısı Q (J)              : ");
            do {
                m = pozitifSayiOku("Cismin kütlesi m (kg)          : ");
                if (m == 0.0) {
                    printf("[UYARI] Kütle sıfır olamaz (sıfıra bölme)! Lütfen tekrar girin.\n");
                }
            } while (m == 0.0);
            basarili = deney2(ad, sicil, malzemeler, ozgulIsi, &Q, &m);
            break;

        case 3:
            V = pozitifSayiOku("Numune hacmi V (m³)            : ");
            basarili = deney3(ad, sicil, malzemeler, ozkutle, &V);
            break;

        case 4:
            V = pozitifSayiOku("Numune hacmi V (m³)            : ");
            basarili = deney4(ad, sicil, malzemeler, ozkutle, ozgulIsi, &V);
            break;

        case 5:
            L0 = pozitifSayiOku("Çubuğun ilk boyu L0 (m)        : ");
            dT = sayiOku("Sıcaklık değişimi ΔT (°C)      : ");
            basarili = deney5(ad, sicil, malzemeler, uzamaKats, &L0, &dT);
            break;

        case 6:
            V0 = pozitifSayiOku("Cismin ilk hacmi V0 (m³)       : ");
            dT = sayiOku("Sıcaklık değişimi ΔT (°C)      : ");
            basarili = deney6(ad, sicil, malzemeler, uzamaKats, &V0, &dT);
            break;

        case 7:
            A = pozitifSayiOku("Levha alanı A (m²)             : ");
            do {
                d = pozitifSayiOku("Levha kalınlığı d (m)          : ");
                if (d == 0.0) {
                    printf("[UYARI] Kalınlık sıfır olamaz (sıfıra bölme)! Lütfen tekrar girin.\n");
                }
            } while (d == 0.0);
            T1 = sayiOku("Sıcak taraf sıcaklığı T1 (°C)  : ");
            T2 = sayiOku("Soğuk taraf sıcaklığı T2 (°C)  : ");
            basarili = deney7(ad, sicil, malzemeler, iletkenlik, &A, &d, &T1, &T2);
            break;

        case 8:
            m = pozitifSayiOku("Cismin kütlesi m (kg)          : ");
            do {
                dT = sayiOku("İstenen sıcaklık artışı ΔT (°C): ");
                if (dT < 0.0) {
                    printf("[UYARI] Isıtıcı soğutma yapamaz; ΔT negatif olamaz! Tekrar girin.\n");
                }
            } while (dT < 0.0);
            do {
                P = pozitifSayiOku("Isıtıcı gücü P (W)             : ");
                if (P == 0.0) {
                    printf("[UYARI] Güç sıfır olamaz (sıfıra bölme)! Lütfen tekrar girin.\n");
                }
            } while (P == 0.0);
            basarili = deney8(ad, sicil, malzemeler, ozgulIsi, &m, &dT, &P);
            break;

        case 9:
            m1 = pozitifSayiOku("Malzeme kütlesi m1 (kg)        : ");
            T1 = sayiOku("Malzeme sıcaklığı T1 (°C)      : ");
            m2 = pozitifSayiOku("Su kütlesi m2 (kg)             : ");
            T2 = sayiOku("Su sıcaklığı T2 (°C)           : ");
            while (m1 == 0.0 && m2 == 0.0) {
                printf("[UYARI] m1 ve m2 birlikte sıfır olamaz (payda sıfır)! İki değeri tekrar girin.\n");
                m1 = pozitifSayiOku("Malzeme kütlesi m1 (kg)        : ");
                m2 = pozitifSayiOku("Su kütlesi m2 (kg)             : ");
            }
            basarili = deney9(ad, sicil, malzemeler, ozgulIsi, &m1, &T1, &m2, &T2);
            break;

        default:
            break;
        }

        if (basarili) {
            (*(sayac + secim))++;
            toplam++;
        }
    }

    ozetYaz(ad, sicil, sayac, deneyAdlari, toplam);
    return 0;
}
