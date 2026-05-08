#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// DJB2 HASH ALGORITMASI
unsigned long hash(unsigned char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c;
    return hash;
}

// KULLANICI KAYIT KISMI
typedef struct {
    char username[50];
    unsigned long pin_hash;
    int games_won;
    int games_lost;
} UserRecord;

// OYUNUN ANLIK DURUMU
typedef struct {
    int game_id;
    char username[50];
    int board[8][8];
    int current_turn; // 1 Siyah (Oyuncu), 2 Beyaz (Bilgisayar)
    unsigned long checksum;
} GameState;

UserRecord currentUser;
GameState currentGame;

// CHECKSUM HESABI (ANTI-CHEAT)
unsigned long calculate_checksum() {
    char buffer[2048];
    char temp[20]; //
    strcpy(buffer, "");

    sprintf(temp, "%d", currentGame.game_id);
    strcat(buffer, temp);
    strcat(buffer, currentGame.username);
    sprintf(temp, "%d", currentGame.current_turn);
    strcat(buffer, temp);

    for(int i=0; i<8; i++) {
        for(int j=0; j<8; j++) {
            sprintf(temp, "%d", currentGame.board[i][j]);
            strcat(buffer, temp);
        }
    }
    return hash((unsigned char*)buffer);
}

// 8 yon icin kordinat degisimleri
int dx[] = {-1, -1, -1, 0, 0, 1, 1, 1};
int dy[] = {-1, 0, 1, -1, 1, -1, 0, 1};

// Hamle kontrolu ve cevrilecek tas sayisini bulma
int check_move(int r, int c, int player, int apply) {
    if (r < 0 || r >= 8 || c < 0 || c >= 8) {
        return 0;
    }

    if (currentGame.board[r][c] != 0) return 0;

    int opponent = (player == 1) ? 2 : 1;
    int total_flipped = 0;

    for (int dir = 0; dir < 8; dir++) {
        int r_step = r + dx[dir];
        int c_step = c + dy[dir];
        int flipped_in_dir = 0;

        while (r_step >= 0 && r_step < 8 && c_step >= 0 && c_step < 8 && currentGame.board[r_step][c_step] == opponent) {
            flipped_in_dir++;
            r_step += dx[dir];
            c_step += dy[dir];
        }

        if (flipped_in_dir > 0 && r_step >= 0 && r_step < 8 && c_step >= 0 && c_step < 8 && currentGame.board[r_step][c_step] == player) {
            total_flipped += flipped_in_dir;
            if (apply) {
                int curr_r = r + dx[dir];
                int curr_c = c + dy[dir];
                for (int step = 0; step < flipped_in_dir; step++) {
                    currentGame.board[curr_r][curr_c] = player;
                    curr_r += dx[dir];
                    curr_c += dy[dir];
                }
            }
        }
    }

    if (apply && total_flipped > 0) {
        currentGame.board[r][c] = player;
    }

    return total_flipped;
}

// GREEDY AI HAMLELERI
void computer_move() {
    int max_flips = 0;
    int best_r = -1, best_c = -1;

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            int flips = check_move(i, j, 2, 0);
            if (flips > max_flips) {
                max_flips = flips;
                best_r = i;
                best_c = j;
            }
        }
    }

    if (best_r != -1) {
        check_move(best_r, best_c, 2, 1);
        printf("Bilgisayar (W) %d, %d konumuna oynadi.\n", best_r, best_c);
    } else {
        printf("Bilgisayar pas gecti.\n");
    }
}

void print_board() {
    printf("\n  0 1 2 3 4 5 6 7\n");
    for (int i = 0; i < 8; i++) {
        printf("%d ", i);
        for (int j = 0; j < 8; j++) {
            if (currentGame.board[i][j] == 1) printf("B ");
            else if (currentGame.board[i][j] == 2) printf("W ");
            else printf(". ");
        }
        printf("\n");
    }
    printf("\n");
}

void init_game() {
    currentGame.game_id = time(NULL);
    strcpy(currentGame.username, currentUser.username);
    for(int i=0; i<8; i++)
        for(int j=0; j<8; j++)
            currentGame.board[i][j] = 0;

    currentGame.board[3][3] = 2; // W
    currentGame.board[3][4] = 1; // B
    currentGame.board[4][3] = 1; // B
    currentGame.board[4][4] = 2; // W

    currentGame.current_turn = 1; // Sıra siyahtan baslayaacak.
}


// OYUNU KAYDETME
void save_game(int append) {
    if (append) {
        currentGame.game_id = time(NULL);
    }
    currentGame.checksum = calculate_checksum();

    FILE *f;
    if (append) {
        // Save As (Farkli Kaydet) islemi
        f = fopen("saved_games.dat", "ab");
        fwrite(&currentGame, sizeof(GameState), 1, f);
    } else {
        // Uzerine Yazma islemi
        f = fopen("saved_games.dat", "r+b");

        if (f == NULL) f = fopen("saved_games.dat", "w+b");

        int found = 0;
        GameState temp;

        while (fread(&temp, sizeof(GameState), 1, f)) {
            if (temp.game_id == currentGame.game_id) {
                // Kaydi bulduk, bir adim geri gidip uzerine yaziyoruz
                fseek(f, -sizeof(GameState), SEEK_CUR);
                fwrite(&currentGame, sizeof(GameState), 1, f);
                found = 1;
                break;
            }
        }

        // Eger dosya okundu ama bizim oyunumuz bulunamadiysa, sona ekleyecegiz
        if (!found) {
            fseek(f, 0, SEEK_END);
            fwrite(&currentGame, sizeof(GameState), 1, f);
        }
    }
    fclose(f);
    printf("Oyun basariyla kaydedildi.\n");
}

void login_system() {
    int choice;
    printf("1. Giris Yap\n2. Kayit Ol\nSeciminiz: ");
    scanf("%d", &choice);

    if (choice == 2) {
        char uname[50];
        printf("Kullanici adi: ");
        scanf("%49s", uname);

        FILE *f_check = fopen("accounts.dat", "rb");
        if (f_check != NULL) {
            UserRecord temp;
            while (fread(&temp, sizeof(UserRecord), 1, f_check)) {
                if (strcmp(temp.username, uname) == 0) {
                    printf("Bu kullanici adi alinmis, lutfen farkli bir isim seciniz.\n");
                    fclose(f_check);
                    login_system();
                    return;
                }
            }
            fclose(f_check);
        }

        strcpy(currentUser.username, uname);
        char pin[10];

        while(1) {
            printf("4 Haneli PIN: ");
            scanf("%9s", pin);

            if (strlen(pin) == 4) {
                int is_num = 1;
                for(int i = 0; i < 4; i++) {
                    if(pin[i] < '0' || pin[i] > '9') is_num = 0;
                }
                if(is_num)

                    break;
            }
            printf("Hatali giris. Lutfen sadece 4 haneli RAKAM giriniz.\n");
        }

        FILE *f = fopen("accounts.dat", "ab");
        currentUser.pin_hash = hash((unsigned char*)pin);
        currentUser.games_won = 0;
        currentUser.games_lost = 0;
        fwrite(&currentUser, sizeof(UserRecord), 1, f);
        fclose(f);
        printf("Kayit islemi basarili, lutfen giris yapiniz.\n");
        login_system();
    } else {
        char uname[50], pin[10];
        printf("Kullanici adi: ");
        scanf("%49s", uname);

        int attempts = 0;
        while (attempts < 3) {
            printf("PIN: ");
            scanf("%9s", pin);
            unsigned long entered_hash = hash((unsigned char*)pin);

            FILE *f = fopen("accounts.dat", "rb");
            int found = 0;
            if (f) {
                while (fread(&currentUser, sizeof(UserRecord), 1, f)) {
                    if (strcmp(currentUser.username, uname) == 0 && currentUser.pin_hash == entered_hash) {
                        found = 1;
                        break;
                    }
                }
                fclose(f);
            }
            if (found) {
                printf("Giris basarili! Hos geldiniz, %s\n", currentUser.username);
                return;
            } else {
                printf("Yanlis PIN. ");
                attempts++;
            }
        }
        printf("\n3 basarisiz deneme. Sistem kapatiliyor.\n");
        exit(0);
    }
}
//MAIN KISMI
int main() {
    srand(time(NULL));
    printf("--- REVERSI (OTHELLO) ---\n");
    login_system();

    int menu;
    printf("1. Yeni Oyun\n2. Oyun Yukle\nSeciminiz: ");
    scanf("%d", &menu);

    if (menu == 1) {
        init_game();
    } else {
        FILE *f = fopen("saved_games.dat", "rb");
        if (f == NULL) {
            printf("Kayitli oyun dosyasi bulunamadi, yeni oyun baslatiliyor.\n");
            init_game();
        } else {
            GameState temp;
            int found_any = 0;
            printf("Kayitli Oyunlariniz:\n");
            while(fread(&temp, sizeof(GameState), 1, f)) {
                if(strcmp(temp.username, currentUser.username) == 0) {
                    printf("GameID: %d, Sira: %d\n", temp.game_id, temp.current_turn);
                    found_any = 1;
                }
            }
            fclose(f);

            if (!found_any) {
                printf("Hesabiniza kayitli oyun bulunamadi, yeni oyun baslatiliyor.\n");
                init_game();
            } else {
                int load_id;
                printf("Yuklemek istediginiz Oyunun ID: ");
                scanf("%d", &load_id);

                f = fopen("saved_games.dat", "rb");
                int loaded = 0;
                while(fread(&currentGame, sizeof(GameState), 1, f)) {
                    if(currentGame.game_id == load_id) {
                        if(calculate_checksum() != currentGame.checksum) {
                            printf("Hata: Kayit dosyasi bozulmus veya hile tespiti!\n");
                            exit(1);
                        }
                        loaded = 1;
                        break;
                    }
                }
                fclose(f);

                if (!loaded) {
                    printf("Gecersiz GameID. Yeni oyun baslatiliyor...\n");
                    init_game();
                } else {
                    printf("Oyun basariyla yuklendi.\n");
                }
            }
        }
    }

    while (1) {
        print_board();

        int can_player_move = 0;
        int can_computer_move = 0;

        for(int i=0; i<8; i++) {
            for(int j=0; j<8; j++) {
                if(check_move(i, j, 1, 0)) can_player_move = 1;
                if(check_move(i, j, 2, 0)) can_computer_move = 1;
            }
        }

        if(!can_player_move && !can_computer_move) {
            printf("\nIki tarafin da hamlesi kalmadi. Oyun sona erdi!\n");
            int b_count = 0, w_count = 0;
            for(int i=0; i<8; i++){
                for(int j=0; j<8; j++){
                    if(currentGame.board[i][j] == 1) b_count++;
                    else if(currentGame.board[i][j] == 2) w_count++;
                }
            }
            printf("SKOR TABLOSU ---> Siyah (Siz): %d, Beyaz (Bilgisayar): %d\n", b_count, w_count);
            if(b_count > w_count) printf("Tebrikler, oyunu kazandiniz!\n");
            else if(w_count > b_count) printf("Oyunu bilgisayar kazandi.\n");
            else printf("Oyun berabere sonuclandi.\n");
            break;
        }

        if (currentGame.current_turn == 1) {
            if(!can_player_move) {
                printf("Gecerli hamleniz bulunmamaktadir. Sira bilgisayara geciyor...\n");
                currentGame.current_turn = 2;
                continue;
            }

            int r, c;
            printf("Sira sizde (Siyah). Satir ve sutun giriniz (-1 -1 kaydetmek icin): ");
            scanf("%d %d", &r, &c);

           if (r == -1) {
                int s_menu;
                printf("1. Kaydet (Uzerine yaz)\n2. Farkli Kaydet (Save As)\n3. Cikis Yap\nSeciminiz: ");
                scanf("%d", &s_menu);

                if (s_menu == 1) {
                    save_game(0);
                    continue; // Kayit sonrasi donguyu basa sar ve oyuna devam et
                }
                else if (s_menu == 2) {
                    save_game(1);
                    continue; //  Kayit sonrasi donguyu basa sar ve oyuna devam et
                }
                else {
                    printf("Oyundan cikiliyor...\n");
                    break; // Sadece cikis secilirse donguyu tamamen kir
                }
            }

            if (check_move(r, c, 1, 1)) {
                currentGame.current_turn = 2;
            } else {
                printf("Gecersiz hamle, lutfen tekrar deneyiniz.\n");
            }
        } else {
            if(!can_computer_move) {
                printf("Bilgisayarin gecerli hamlesi bulunmamaktadir. Sira size geciyor...\n");
                currentGame.current_turn = 1;
                continue;
            }
            computer_move();
            currentGame.current_turn = 1;
        }
    }

    return 0;
}
