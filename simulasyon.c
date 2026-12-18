#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOPLAM_RAM 1024

typedef struct Blok {
    int baslangic;
    int boyut;
    int bos_mu;
    char surec_adi[20];
    struct Blok *sonraki;
} Blok;

Blok *ram_basi = NULL;

void rami_baslat() {
    ram_basi = (Blok *)malloc(sizeof(Blok));
    if (ram_basi == NULL) {
        fprintf(stderr, "Sistem belleği ayrılamadı!\n");
        exit(EXIT_FAILURE);
    }
    ram_basi->baslangic = 0;
    ram_basi->boyut = TOPLAM_RAM;
    ram_basi->bos_mu = 1;
    strcpy(ram_basi->surec_adi, "BOŞ");
    ram_basi->sonraki = NULL;
}

void bosluklari_birlestir() {
    Blok *gecici = ram_basi;
    while (gecici != NULL && gecici->sonraki != NULL) {
        if (gecici->bos_mu == 1 && gecici->sonraki->bos_mu == 1) {
            Blok *silinecek = gecici->sonraki;
            gecici->boyut += silinecek->boyut;
            gecici->sonraki = silinecek->sonraki;
            free(silinecek);
        } else {
            gecici = gecici->sonraki;
        }
    }
}

void bellek_ayir(const char *surec_adi, int istenen_boyut, int algoritma) {
    Blok *secilen = NULL;
    Blok *gecici = ram_basi;

    while (gecici != NULL) {
        if (gecici->bos_mu == 1 && gecici->boyut >= istenen_boyut) {
            if (algoritma == 1) {
                secilen = gecici;
                break;
            } else if (algoritma == 2) {
                if (secilen == NULL || gecici->boyut < secilen->boyut) {
                    secilen = gecici;
                }
            } else if (algoritma == 3) {
                if (secilen == NULL || gecici->boyut > secilen->boyut) {
                    secilen = gecici;
                }
            }
        }
        gecici = gecici->sonraki;
    }

    if (secilen == NULL) {
        printf("[HATA] %s (%d MB) için yeterli bitişik boş alan yok! (Reddedildi)\n",
               surec_adi, istenen_boyut);
        return;
    }

    if (secilen->boyut > istenen_boyut) {
        Blok *yeni_bos = (Blok *)malloc(sizeof(Blok));
        yeni_bos->baslangic = secilen->baslangic + istenen_boyut;
        yeni_bos->boyut = secilen->boyut - istenen_boyut;
        yeni_bos->bos_mu = 1;
        strcpy(yeni_bos->surec_adi, "BOŞ");
        yeni_bos->sonraki = secilen->sonraki;

        secilen->boyut = istenen_boyut;
        secilen->sonraki = yeni_bos;
    }

    secilen->bos_mu = 0;
    strcpy(secilen->surec_adi, surec_adi);
    printf("[BAŞARILI] %s (%d MB) -> Adres %d konumuna yerleştirildi.\n",
           surec_adi, istenen_boyut, secilen->baslangic);
}

void bellek_serbest_birak(const char *surec_adi) {
    Blok *gecici = ram_basi;
    int bulundu = 0;

    while (gecici != NULL) {
        if (gecici->bos_mu == 0 && strcmp(gecici->surec_adi, surec_adi) == 0) {
            gecici->bos_mu = 1;
            strcpy(gecici->surec_adi, "BOŞ");
            bulundu = 1;
            printf("[TEMİZLENDİ] %s bellekten çıkarıldı.\n", surec_adi);
        }
        gecici = gecici->sonraki;
    }

    if (!bulundu) {
        printf("[UYARI] %s isimli süreç RAM'de bulunamadı.\n", surec_adi);
    } else {
        bosluklari_birlestir();
    }
}

void bellek_sikistir() {
    Blok *gecici = ram_basi;
    Blok *yeni_liste = NULL, *son = NULL;
    int guncel_adres = 0;
    int toplam_bos = 0;

    while (gecici != NULL) {
        Blok *sonraki = gecici->sonraki;
        if (gecici->bos_mu == 0) {
            gecici->baslangic = guncel_adres;
            guncel_adres += gecici->boyut;
            gecici->sonraki = NULL;

            if (yeni_liste == NULL) yeni_liste = son = gecici;
            else { son->sonraki = gecici; son = gecici; }
        } else {
            toplam_bos += gecici->boyut;
            free(gecici);
        }
        gecici = sonraki;
    }

    if (toplam_bos > 0) {
        Blok *tek_bos = (Blok *)malloc(sizeof(Blok));
        tek_bos->baslangic = guncel_adres;
        tek_bos->boyut = toplam_bos;
        tek_bos->bos_mu = 1;
        strcpy(tek_bos->surec_adi, "BOŞ");
        tek_bos->sonraki = NULL;

        if (yeni_liste == NULL) yeni_liste = tek_bos;
        else son->sonraki = tek_bos;
    }

    ram_basi = yeni_liste;
    printf("[COMPACTION] Bellek sıkıştırıldı! Tüm boşluklar tek parça (%d MB) yapıldı.\n", toplam_bos);
}

void ram_durumu_goster() {
    Blok *gecici = ram_basi;
    int toplam_bos = 0;
    int en_buyuk_bos = 0;

    printf("\n==================== RAM HARİTASI ====================\n| ");
    while (gecici != NULL) {
        printf("[%s: %dMB (%d-%d)] | ",
               gecici->surec_adi, gecici->boyut,
               gecici->baslangic, gecici->baslangic + gecici->boyut - 1);

        if (gecici->bos_mu == 1) {
            toplam_bos += gecici->boyut;
            if (gecici->boyut > en_buyuk_bos) {
                en_buyuk_bos = gecici->boyut;
            }
        }
        gecici = gecici->sonraki;
    }
    printf("\n======================================================\n");

    double dis_parcalanma = 0.0;
    if (toplam_bos > 0) {
        dis_parcalanma = (1.0 - ((double)en_buyuk_bos / toplam_bos)) * 100.0;
    }

    printf("Toplam Boş Alan: %d MB | En Büyük Tek Parça Boşluk: %d MB\n", toplam_bos, en_buyuk_bos);
    printf("Dış Parçalanma (External Fragmentation) Oranı: %%%.2f\n\n", dis_parcalanma);
}

void sistemi_kapat() {
    Blok *gecici = ram_basi;
    while (gecici != NULL) {
        Blok *sil = gecici;
        gecici = gecici->sonraki;
        free(sil);
    }
}

int main() {
    int secim, algoritma, boyut;
    char ad[20];

    printf("Algoritma Seçin (1: First Fit, 2: Best Fit, 3: Worst Fit): ");
    scanf("%d", &algoritma);
    if (algoritma < 1 || algoritma > 3) algoritma = 1;

    rami_baslat();

    while (1) {
        printf("1. Süreç Ekle (Tahsis)\n");
        printf("2. Süreç Çıkar (Serbest Bırak)\n");
        printf("3. Bellek Sıkıştır (Compaction)\n");
        printf("4. RAM Haritasını Göster\n");
        printf("0. Çıkış\nSeçiminiz: ");
        scanf("%d", &secim);

        if (secim == 0) break;
        else if (secim == 1) {
            printf("Süreç Adı (örn: P1): "); scanf("%s", ad);
            printf("İstenen Boyut (MB): "); scanf("%d", &boyut);
            bellek_ayir(ad, boyut, algoritma);
            ram_durumu_goster();
        } else if (secim == 2) {
            printf("Çıkarılacak Süreç Adı: "); scanf("%s", ad);
            bellek_serbest_birak(ad);
            ram_durumu_goster();
        } else if (secim == 3) {
            bellek_sikistir();
            ram_durumu_goster();
        } else if (secim == 4) {
            ram_durumu_goster();
        }
    }

    sistemi_kapat();
    return 0;
}
