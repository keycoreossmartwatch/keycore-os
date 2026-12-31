#pragma once
#include <stdint.h>
#include "lvgl/lvgl.h"
#include "hal.h"
#include "ui.h"
LV_FONT_DECLARE(kf12) LV_FONT_DECLARE(kf14) LV_FONT_DECLARE(kf16) LV_FONT_DECLARE(kf28) LV_FONT_DECLARE(kf48)
LV_FONT_DECLARE(kic32) LV_FONT_DECLARE(kic20)
typedef struct { int16_t y; int8_t m, d, t; char n[20]; } Ev;
typedef struct { char note[256]; int al_h, al_m, al_on, bri, lang, tz, th, wp, pin, pin_on, done, ist, best, ble, nev, launcher, touch; char bt_addr[18], bt_name[32]; int bt_maxm; Ev ev[16]; int eco_best, ric_best, trm_best, qd_best; } Save;
typedef struct { const char *n, *tz; } Zone;
extern Save sv; extern const uint32_t THEMES[8], WPC[6][2]; extern const Zone ZN[]; extern const int NZ;
extern lv_obj_t *page, *g_ta, *l1; extern lv_timer_t *tick; extern void (*gdir)(int); extern int al_fired, in_pong, busy;
#define FG lv_color_hex(0xFFFFFF)
#define BG lv_color_hex(0x000000)
#define PANEL lv_color_hex(0x1C1F26)
#define ACC lv_color_hex(THEMES[sv.th])
/* idiomas: EN ES FR PT RU ID DE */
#define STR_LIST \
X(S_LANG,"Language","Idioma","Langue","Idioma","Язык","Bahasa","Sprache") \
X(S_TZ,"Time zone","Zona horaria","Fuseau horaire","Fuso horário","Часовой пояс","Zona waktu","Zeitzone") \
X(S_FIN,"Finish","Finalizar","Terminer","Concluir","Готово","Selesai","Fertig") \
X(S_NEXT,"Next","Siguiente","Suivant","Seguinte","Далее","Lanjut","Weiter") \
X(S_BRI,"Brightness","Brillo","Luminosité","Brilho","Яркость","Kecerahan","Helligkeit") \
X(S_CLOCK,"Clock","Reloj","Horloge","Relógio","Часы","Jam","Uhr") \
X(S_STOPW,"Stopwatch","Cronómetro","Chronomètre","Cronómetro","Секундомер","Stopwatch","Stoppuhr") \
X(S_TORCH,"Torch","Linterna","Lampe","Lanterna","Фонарик","Senter","Taschenlampe") \
X(S_NOTES,"Notes","Notas","Notes","Notas","Заметки","Catatan","Notizen") \
X(S_CAL,"Calendar","Calendario","Calendrier","Calendário","Календарь","Kalender","Kalender") \
X(S_SET,"Settings","Ajustes","Réglages","Definições","Настройки","Pengaturan","Einstellungen") \
X(S_THEMES,"Themes","Temas","Thèmes","Temas","Темы","Tema","Designs") \
X(S_WALL,"Wallpaper","Fondo","Fond d'écran","Fundo","Обои","Wallpaper","Hintergrund") \
X(S_ICONS,"Icons","Iconos","Icônes","Ícones","Иконки","Ikon","Symbole") \
X(S_ALARM,"Alarm","Alarma","Alarme","Alarme","Будильник","Alarm","Wecker") \
X(S_SETAL,"Set alarm","Poner alarma","Régler l'alarme","Definir alarme","Поставить будильник","Atur alarm","Wecker stellen") \
X(S_CANCELAL,"Cancel alarm","Quitar alarma","Annuler l'alarme","Cancelar alarme","Отменить будильник","Batalkan alarm","Wecker aus") \
X(S_ENTERPIN,"Enter PIN","Introduce el PIN","Saisissez le PIN","Introduza o PIN","Введите PIN","Masukkan PIN","PIN eingeben") \
X(S_NEWPIN,"New PIN","Nuevo PIN","Nouveau PIN","Novo PIN","Новый PIN","PIN baru","Neuer PIN") \
X(S_WRONG,"Wrong PIN","PIN incorrecto","PIN incorrect","PIN incorreto","Неверный PIN","PIN salah","Falscher PIN") \
X(S_OFF,"Off","Apagado","Désactivé","Desligado","Выкл","Mati","Aus") \
X(S_ON,"On","Activado","Activé","Ligado","Вкл","Hidup","An") \
X(S_RESET,"Factory reset","Restablecer","Réinitialiser","Repor","Сброс","Reset pabrik","Zurücksetzen") \
X(S_CHG,"Charging","Cargando","En charge","A carregar","Зарядка","Mengisi daya","Lädt") \
X(S_ADD,"Add","Añadir","Ajouter","Adicionar","Добавить","Tambah","Hinzufügen") \
X(S_SAVE,"Save","Guardar","Enregistrer","Guardar","Сохранить","Simpan","Speichern") \
X(S_EVENT,"Event","Evento","Événement","Evento","Событие","Acara","Termin") \
X(S_BDAY,"Birthday","Cumpleaños","Anniversaire","Aniversário","День рождения","Ulang tahun","Geburtstag") \
X(S_STARTSTOP,"Start / Stop","Iniciar / Parar","Début / Stop","Iniciar / Parar","Старт / Стоп","Mulai / Henti","Start / Stopp") \
X(S_RST,"Reset","Reiniciar","Réinit.","Repor","Сброс","Reset","Reset") \
X(S_WAKE,"Wake up!","¡Despierta!","Réveillez-vous !","Acorde!","Подъём!","Bangun!","Aufwachen!") \
X(S_READ,"Read locally. Nothing is sent.","Lectura local. No se envía nada.","Lecture locale. Rien n'est envoyé.","Leitura local. Nada é enviado.","Только локально. Ничего не отправляется.","Dibaca lokal. Tidak ada yang dikirim.","Nur lokal gelesen. Nichts wird gesendet.") \
X(S_STOPBTN,"Stop","Detener","Arrêter","Parar","Стоп","Stop","Stopp") \
X(S_LOADING,"Loading","Cargando","Chargement","A carregar","Загрузка","Memuat","Lädt") \
X(S_R1,"Restarting buffers","Reiniciando búferes","Réinitialisation des tampons","A reiniciar buffers","Сброс буферов","Mengatur ulang buffer","Puffer werden zurückgesetzt") \
X(S_R2,"Clearing settings","Borrando ajustes","Effacement des réglages","A limpar definições","Очистка настроек","Menghapus pengaturan","Einstellungen werden gelöscht") \
X(S_R3,"Restoring defaults","Restaurando valores","Restauration des valeurs","A restaurar predefinições","Восстановление настроек","Memulihkan default","Standardwerte werden geladen") \
X(S_R4,"Verifying storage","Verificando almacenamiento","Vérification du stockage","A verificar armazenamento","Проверка памяти","Memeriksa penyimpanan","Speicher wird geprüft") \
X(S_R5,"Preparing setup","Preparando instalación","Préparation de l'installation","A preparar instalação","Подготовка установки","Menyiapkan instalasi","Einrichtung wird vorbereitet") \
X(S_PLAY,"Play","Jugar","Jouer","Jogar","Играть","Main","Spielen") \
X(S_BEST,"Best","Récord","Record","Recorde","Рекорд","Terbaik","Rekord") \
X(S_SCORE,"Score","Puntaje","Score","Pontos","Очки","Skor","Punkte") \
X(S_PIECES,"Blocks","Bloques","Blocs","Blocos","Блоки","Blok","Blöcke") \
X(S_GAMEEND,"FINISH","FIN","TERMINÉ","FIM","КОНЕЦ","SELESAI","ENDE") \
X(S_SCAN,"Scan","Buscar","Rechercher","Procurar","Поиск","Cari","Suchen") \
X(S_SCANNING,"Scanning...","Buscando...","Recherche...","A procurar...","Поиск...","Mencari...","Suche...") \
X(S_NODEV,"No devices","Sin dispositivos","Aucun appareil","Sem dispositivos","Нет устройств","Tidak ada perangkat","Keine Geräte") \
X(S_BTREQ,"Accept the request on your phone","Acepta la solicitud en tu móvil","Acceptez la demande sur votre téléphone","Aceite o pedido no telemóvel","Подтвердите запрос на телефоне","Terima permintaan di ponsel","Bestätige die Anfrage am Handy") \
X(S_BTOK,"Paired","Emparejado","Associé","Emparelhado","Сопряжено","Terhubung","Gekoppelt") \
X(S_BTFAIL,"Pairing failed","Falló el emparejamiento","Échec de l'appairage","Falha no emparelhamento","Не удалось сопрячь","Gagal memasangkan","Kopplung fehlgeschlagen") \
X(S_BTNA,"Bluetooth unavailable","Bluetooth no disponible","Bluetooth indisponible","Bluetooth indisponível","Bluetooth недоступен","Bluetooth tidak tersedia","Bluetooth nicht verfügbar") \
X(S_VISIBLE,"Visible as","Visible como","Visible sous","Visível como","Виден как","Terlihat sebagai","Sichtbar als") \
X(S_YES,"Yes","Sí","Oui","Sim","Да","Ya","Ja") \
X(S_NO,"No","No","Non","Não","Нет","Tidak","Nein") \
X(S_SURE,"Are you sure?","¿Estás seguro?","Êtes-vous sûr ?","Tem a certeza?","Вы уверены?","Apakah Anda yakin?","Sind Sie sicher?") \
X(S_SUREPAIR,"Connect to %s?","¿Conectar con %s?","Se connecter à %s ?","Ligar a %s?","Подключиться к %s?","Hubungkan ke %s?","Mit %s verbinden?") \
X(S_SURERESET,"All data will be erased. Continue?","Se borrarán todos los datos. ¿Continuar?","Toutes les données seront effacées. Continuer ?","Todos os dados serão apagados. Continuar?","Все данные будут удалены. Продолжить?","Semua data akan dihapus. Lanjutkan?","Alle Daten werden gelöscht. Fortfahren?") \
X(S_OPEN,"Open","Abrir","Ouvrir","Abrir","Открыть","Buka","Öffnen") \
X(S_CLASSIC,"Classic","Clásico","Classique","Clássico","Классический","Klasik","Klassisch") \
X(S_LAUNCHER,"Launcher","Lanzador","Lanceur","Lançador","Лаунчер","Peluncur","Launcher") \
X(S_TOUCH,"Touch","Táctil","Tactile","Tátil","Сенсор","Sentuh","Touch") \
X(S_SUREDISC,"Disconnect %s for good?","¿Desconectar %s para siempre?","Déconnecter %s définitivement ?","Desligar %s para sempre?","Отключить %s навсегда?","Putuskan %s selamanya?","%s dauerhaft trennen?") \
X(S_CONNECTED,"Connected","Conectado","Connecté","Ligado","Подключено","Terhubung","Verbunden") \
X(S_DIST,"Distance","Distancia","Distance","Distância","Расстояние","Jarak","Entfernung") \
X(S_ANY,"Any","Sin límite","Illimitée","Sem limite","Любая","Bebas","Beliebig") \
X(S_ABOUT,"About device","Acerca del dispositivo","À propos de l'appareil","Sobre o dispositivo","Об устройстве","Tentang perangkat","Über das Gerät") \
X(S_NOICONS,"App logos can't be chosen with Keycore Default. Turn it off and select Classic to choose them.","No se pueden elegir los logos de las apps con Keycore Default. Desactívalo y elige Clásico para poder elegirlos.","Les logos des applis ne peuvent pas être choisis avec Keycore Default. Désactivez-le et choisissez Classique.","Não é possível escolher os logótipos das apps com o Keycore Default. Desative-o e escolha Clássico.","Логотипы приложений нельзя выбрать в Keycore Default. Отключите его и выберите Классический.","Logo aplikasi tidak dapat dipilih dengan Keycore Default. Nonaktifkan dan pilih Klasik.","App-Logos lassen sich mit Keycore Default nicht wählen. Deaktivieren Sie es und wählen Sie Klassisch.")
enum {
#define X(id, ...) id,
STR_LIST
#undef X
N_STR };
extern const char *TX[N_STR][7];
#define T(id) TX[id][sv.lang]
lv_obj_t *new_page(void); lv_obj_t *mk_label(lv_obj_t *p, const lv_font_t *f, lv_color_t c);
void title(lv_obj_t *p, const char *t); lv_obj_t *btn(lv_obj_t *p, const char *t, int w, lv_event_cb_t cb);
void setf(lv_obj_t *l, const char *f, ...); void save(void); void kos_time(hal_time_t *t); void kos_defaults(void);
void kos_rect(lv_draw_ctx_t *c, const lv_area_t *o, int x, int y, int w, int h, lv_color_t col, int r);
const char *gl(int cp); lv_obj_t *icon(lv_obj_t *p, int id); lv_obj_t *icon_s(lv_obj_t *p, int id, int style); void gest_on(void);
typedef struct wheel wheel_t;
wheel_t *wheel_new(lv_obj_t *p, int w, int rows, int x, int y, const char *const *items, int n, int sel, int wrap, void (*cb)(int, void *), void *ud);
int wheel_sel(wheel_t *w); void wheel_reset(void); void wheel_nudge(int d);
void numtab(char (*buf)[8], const char **p, int from, int n, const char *fmt);
void ui_face(void); void ui_pad(int mode); void ui_wiz(int s); void ui_settings(void); void ui_themes(void); void ui_reset(void);
void ui_clock(void); void ui_stop(void); void ui_torch(void); void ui_notes(void); void ui_cal(void); void ui_pong(void); void ui_bt(void);
void ui_keyrun(void); void ui_5098(void); void ui_blocks(void);
void ui_confirm(const char *msg, void (*yes)(void));
void ui_notice(const char *msg); void ui_bt_dist(void); void ui_about(void); void ui_logo_button(lv_obj_t *p);
