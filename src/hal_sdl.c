#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/wait.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include "lvgl/lvgl.h"
#include "hal.h"
#include "ui.h"
#define W 240
static SDL_Window *win; static SDL_Renderer *rd; static SDL_Texture *tex;
static lv_disp_draw_buf_t db; static lv_color_t buf[W * W];
static int mx, my, mdown, bat = 100, pwr;

void hal_localtime(const char *tz, hal_time_t *t) { setenv("TZ", tz, 1); tzset(); time_t n = time(NULL); struct tm l; localtime_r(&n, &l);
  t->y = l.tm_year + 1900; t->mo = l.tm_mon + 1; t->d = l.tm_mday; t->h = l.tm_hour; t->mi = l.tm_min; t->s = l.tm_sec; }
void hal_set_brightness(int p) { int v = 60 + 195 * p / 100; SDL_SetTextureColorMod(tex, v, v, v);
  SDL_RenderClear(rd); SDL_RenderCopy(rd, tex, NULL, NULL); SDL_RenderPresent(rd); }
void hal_beep(void) { putchar(7); fflush(stdout); }
void hal_save(const void *d, int n) { FILE *f = fopen("kos.sav", "wb"); if (f) { fwrite(d, 1, n, f); fclose(f); } }
int hal_load(void *d, int n) { FILE *f = fopen("kos.sav", "rb"); if (!f) return 0; int r = (int)fread(d, 1, n, f); fclose(f); return r; }
static int rdf(const char *p, char *b, int n) { FILE *f = fopen(p, "r"); if (!f) return 0; if (!fgets(b, n, f)) { fclose(f); return 0; } fclose(f); b[strcspn(b, "\n")] = 0; return 1; }
static void ps_poll(void) {  /* bateria y cargador REALES: /sys/class/power_supply */
  static uint32_t last; uint32_t now = SDL_GetTicks(); if (last && now - last < 1000) return; last = now;
  DIR *d = opendir("/sys/class/power_supply"); if (!d) return; struct dirent *e; int ac = 0, chg = 0, cap = -1;
  while ((e = readdir(d))) { if (e->d_name[0] == '.') continue; char p[320], b[64];
    snprintf(p, sizeof p, "/sys/class/power_supply/%s/type", e->d_name); if (!rdf(p, b, sizeof b)) continue;
    if (!strcmp(b, "Battery")) {
      snprintf(p, sizeof p, "/sys/class/power_supply/%s/capacity", e->d_name); if (rdf(p, b, sizeof b)) cap = atoi(b);
      snprintf(p, sizeof p, "/sys/class/power_supply/%s/status", e->d_name); if (rdf(p, b, sizeof b) && !strcmp(b, "Charging")) chg = 1;
    } else if (!strcmp(b, "Mains") || !strcmp(b, "USB")) {
      snprintf(p, sizeof p, "/sys/class/power_supply/%s/online", e->d_name); if (rdf(p, b, sizeof b) && atoi(b) == 1) ac = 1; } }
  closedir(d); if (cap >= 0) bat = cap; pwr = ac || chg; }
int hal_battery(void) { ps_poll(); return bat; }
bool hal_charging(void) { ps_poll(); return pwr; }
void hal_sysinfo(char *o, int n) {  /* datos REALES del equipo donde corre; lectura local, no se envia nada */
  char cpu[96] = "?", l[256]; long kb = 0; FILE *f = fopen("/proc/cpuinfo", "r");
  if (f) { while (fgets(l, sizeof l, f)) if (!strncmp(l, "model name", 10)) { char *c = strchr(l, ':');
      if (c) { strncpy(cpu, c + 2, 95); cpu[95] = 0; cpu[strcspn(cpu, "\n")] = 0; } break; } fclose(f); }
  f = fopen("/proc/meminfo", "r"); if (f) { if (fgets(l, sizeof l, f)) sscanf(l, "MemTotal: %ld", &kb); fclose(f); }
  struct statvfs v; double tot = 0, fr = 0; if (!statvfs("/", &v)) { tot = (double)v.f_blocks * v.f_frsize / 1e9; fr = (double)v.f_bavail * v.f_frsize / 1e9; }
  struct utsname u; uname(&u);
  snprintf(o, n, "CPU: %s\nRAM: %ld MB\nStorage: %.0f GB (%.0f free)\nSystem: %s %s\nArch: %s\nDisplay: 240x240\nBuild: desktop", cpu, kb / 1024, tot, fr, u.sysname, u.release, u.machine); }

/* ===== Bluetooth REAL con BlueZ (bluetoothctl). Todo es asincrono y con timeout: la ventana nunca se congela ===== */
static int nobt; static int sfd = -1, pfd = -1, efd = -1; static pid_t spid, ppid_, epid; static int renamed;
static int kfd = -1; static pid_t kpid; static char lk_addr[18], kbuf[512]; static int lk_state; static uint32_t k_last;
static int spawn(const char *cmd, int *fd, pid_t *pid) {
  int p[2]; if (pipe(p)) return 0; pid_t c = fork(); if (c < 0) { close(p[0]); close(p[1]); return 0; }
  if (c == 0) { setpgid(0, 0); dup2(p[1], 1); dup2(p[1], 2); close(p[0]); close(p[1]); execl("/bin/sh", "sh", "-c", cmd, (char *)NULL); _exit(127); }
  close(p[1]); fcntl(p[0], F_SETFL, O_NONBLOCK); *fd = p[0]; *pid = c; return 1; }
static void reap(int *fd, pid_t *pid) { if (*pid > 0) { kill(-*pid, SIGKILL); waitpid(*pid, NULL, 0); } if (*fd >= 0) close(*fd); *fd = -1; *pid = 0; }
static void alive(int *fd, pid_t *pid) { if (*pid > 0 && waitpid(*pid, NULL, WNOHANG) == *pid) { if (*fd >= 0) close(*fd); *fd = -1; *pid = 0; } }

typedef struct { char name[32], addr[18], oui[24]; int rssi, cid, oui_done; } BD;
static BD bd[24]; static int bn, ll; static char lb[512];
static const struct { int id; const char *n; } CO[] = {{0x004C,"Apple"},{0x0075,"Samsung"},{0x00E0,"Google"},{0x0006,"Microsoft"},{0x012D,"Sony"},{0x027D,"Huawei"},{0x038F,"Xiaomi"},{0x0087,"Garmin"},{0x009E,"Bose"},{0x0171,"Amazon"},{0x0059,"Nordic"},{0x006B,"Polar"}};
static int okaddr(const char *a) { if (strlen(a) != 17) return 0; for (int i = 0; i < 17; i++) if (i % 3 == 2 ? a[i] != ':' : !isxdigit((unsigned char)a[i])) return 0; return 1; }
static int human(const char *n) {  /* "A0001OWU", "SM-G991B", "AA-BB-CC.." son codigos, no nombres */
  if (!*n) return 0; int lo = 0, dg = 0, sp = 0, ds = 0;
  for (; *n; n++) { if (islower((unsigned char)*n)) lo++; else if (isdigit((unsigned char)*n)) dg++; else if (*n == ' ') sp++; else if (*n == '-' || *n == '_' || *n == ':') ds++; }
  if (ds >= 3 && !sp && !lo) return 0; if (!sp && !lo && dg) return 0; return 1; }
static void brand(char *v) {
  static const char *cut[] = {",", "(", " Co.", " Co ", " Inc", " Ltd", " Corp", " Limited", " GmbH", " Technolog", " Electro", " International", " Mobile"};
  for (size_t i = 0; i < sizeof cut / sizeof *cut; i++) { char *p = strstr(v, cut[i]); if (p && p != v) *p = 0; }
  int up = 1; for (char *q = v; *q; q++) if (islower((unsigned char)*q)) up = 0;
  if (up) { int st = 1; for (char *q = v; *q; q++) { *q = st ? (char)toupper((unsigned char)*q) : (char)tolower((unsigned char)*q); st = (*q == ' '); } } }
static void oui_lookup(BD *d) {  /* base de fabricantes IEEE del sistema (paquete ieee-data) */
  d->oui_done = 1; d->oui[0] = 0; if (strtol(d->addr, NULL, 16) & 2) return;  /* direccion aleatoria: sin fabricante */
  char key[9], c[200]; snprintf(key, sizeof key, "%c%c-%c%c-%c%c", toupper((unsigned char)d->addr[0]), toupper((unsigned char)d->addr[1]), toupper((unsigned char)d->addr[3]), toupper((unsigned char)d->addr[4]), toupper((unsigned char)d->addr[6]), toupper((unsigned char)d->addr[7]));
  snprintf(c, sizeof c, "grep -i -m1 '^%s' /usr/share/ieee-data/oui.txt 2>/dev/null", key); FILE *f = popen(c, "r"); if (!f) return;
  char l[200]; if (fgets(l, sizeof l, f)) { char *p = strstr(l, "(hex)"); if (p) { p += 5; while (*p == ' ' || *p == '\t') p++; p[strcspn(p, "\r\n")] = 0; snprintf(d->oui, sizeof d->oui, "%s", p); brand(d->oui); } } pclose(f); }
static void mklabel(BD *d, char *out, int n) {
  if (human(d->name)) { snprintf(out, n, "%s", d->name); return; }
  for (size_t i = 0; i < sizeof CO / sizeof *CO; i++) if (CO[i].id == d->cid) { snprintf(out, n, "%s", CO[i].n); return; }
  if (!d->oui_done) oui_lookup(d); if (d->oui[0]) { snprintf(out, n, "%s", d->oui); return; }
  snprintf(out, n, "Bluetooth %c%c%c%c", d->addr[12], d->addr[13], d->addr[15], d->addr[16]); }
static int bfind(const char *a) { for (int i = 0; i < bn; i++) if (!strcmp(bd[i].addr, a)) return i; if (bn >= 24) return -1;
  memset(&bd[bn], 0, sizeof bd[bn]); snprintf(bd[bn].addr, sizeof bd[bn].addr, "%s", a); bd[bn].cid = -1; return bn++; }
static void bline(const char *s) {
  char c[512]; int k = 0;
  for (int i = 0; s[i] && k < 500; i++) { if (s[i] == 27) { while (s[i] && !isalpha((unsigned char)s[i])) i++; if (!s[i]) break; continue; } if ((unsigned char)s[i] < 32) continue; c[k++] = s[i]; }
  c[k] = 0; char *d = strstr(c, "Device "); if (!d) return; d += 7; if (strlen(d) < 17) return;
  char a[18]; memcpy(a, d, 17); a[17] = 0; if (!okaddr(a)) return; char *rest = d + 17; while (*rest == ' ') rest++;
  int i = bfind(a); if (i < 0) return;
  if (strstr(rest, "RSSI:")) { char *p = strchr(rest, '('); bd[i].rssi = p ? atoi(p + 1) : atoi(strstr(rest, "RSSI:") + 5); }
  else if (strstr(rest, "ManufacturerData")) { char *p = strstr(rest, "0x"); if (p && bd[i].cid < 0) bd[i].cid = (int)strtol(p, NULL, 16); }
  else if (strstr(rest, "Name:") || strstr(rest, "Alias:")) { char *p = strchr(rest, ':'); if (p) { p++; while (*p == ' ') p++; snprintf(bd[i].name, sizeof bd[i].name, "%s", p); } }
  else if (strstr(c, "[NEW]") && *rest) { int mac = 1; for (char *q = rest; *q; q++) if (*q != '-' && !isxdigit((unsigned char)*q)) mac = 0; if (!mac) snprintf(bd[i].name, sizeof bd[i].name, "%s", rest); } }

static void scan_pump(void) {
  if (spid <= 0) return; char c[256]; int n;
  while ((n = (int)read(sfd, c, sizeof c)) > 0) for (int i = 0; i < n; i++) { if (c[i] == '\n') { lb[ll] = 0; bline(lb); ll = 0; } else if (ll < 510) lb[ll++] = c[i]; }
  if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR)) reap(&sfd, &spid); }
static char pb[1024]; static int pstat;
static void pair_pump(void) {
  if (ppid_ <= 0) return; char c[200]; int n;
  while ((n = (int)read(pfd, c, sizeof c - 1)) > 0) { c[n] = 0; size_t l = strlen(pb); if (l + n >= sizeof pb) { memmove(pb, pb + 512, l - 512 + 1); l = strlen(pb); } memcpy(pb + l, c, n + 1); }
  if (strstr(pb, "Pairing successful") || strstr(pb, "AlreadyExists")) { pstat = 2; reap(&pfd, &ppid_); }
  else if (strstr(pb, "Failed to pair")) { pstat = 3; reap(&pfd, &ppid_); }
  else if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR)) { if (pstat == 1) pstat = 3; reap(&pfd, &ppid_); } }
static int cfd = -1; static pid_t cpid; static BD cd[8], cdn[8]; static int cn, cnn; static char cbuf[1536]; static uint32_t c_last, r_last;
void hal_ble_link(const char *a) { if (a && okaddr(a)) snprintf(lk_addr, sizeof lk_addr, "%s", a); else lk_addr[0] = 0; lk_state = 0; r_last = 0; c_last = 0; }
int hal_ble_link_state(void) { return lk_state; }
void hal_ble_forget(const char *a) { lk_addr[0] = 0; lk_state = 0; cn = 0; c_last = 0; if (!a || !okaddr(a)) return; char c[240];
  snprintf(c, sizeof c, "(timeout 10 bluetoothctl disconnect %s; timeout 10 bluetoothctl remove %s) >/dev/null 2>&1 &", a, a); if (system(c)) {} }
static void conn_parse(void) {  /* salida de "bluetoothctl devices Connected": "Device AA:BB:.. Nombre" por linea */
  cnn = 0; char *p = cbuf;
  while (*p && cnn < 8) { char *e = strchr(p, '\n'); if (e) *e = 0; char *d = strstr(p, "Device ");
    if (d) { d += 7; if (strlen(d) >= 17) { char a[18]; memcpy(a, d, 17); a[17] = 0;
        if (okaddr(a)) { BD *b = &cdn[cnn++]; memset(b, 0, sizeof *b); snprintf(b->addr, sizeof b->addr, "%s", a); b->cid = -1;
          char *nm = d + 17; while (*nm == ' ') nm++; snprintf(b->name, sizeof b->name, "%s", nm); b->name[strcspn(b->name, "\r")] = 0; } } }
    if (!e) break; p = e + 1; }
  memcpy(cd, cdn, sizeof cd); cn = cnn; lk_state = 0; for (int i = 0; i < cn; i++) if (lk_addr[0] && !strcmp(cd[i].addr, lk_addr)) lk_state = 1; }
static void conn_pump(void) {  /* cada 3 s pregunta a BlueZ que dispositivos estan conectados (incluye los conectados desde fuera) */
  if (cpid > 0) { char c[256]; int n; while ((n = (int)read(cfd, c, sizeof c - 1)) > 0) { c[n] = 0; size_t l = strlen(cbuf); if (l + n < sizeof cbuf) memcpy(cbuf + l, c, n + 1); }
    if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR)) { conn_parse(); reap(&cfd, &cpid); } return; }
  uint32_t now = SDL_GetTicks(); if (c_last && now - c_last < 3000) return; c_last = now; cbuf[0] = 0;
  spawn("timeout 6 bluetoothctl devices Connected 2>/dev/null", &cfd, &cpid); }
static void keep_pump(void) {  /* si tu dispositivo guardado no esta conectado: confia en el y reconecta cada 12 s, para siempre */
  if (kpid > 0) { char c[128]; int n; while ((n = (int)read(kfd, c, sizeof c)) > 0) {} if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR)) reap(&kfd, &kpid); reap(&cfd, &cpid); return; }
  if (!lk_addr[0] || lk_state) return; uint32_t now = SDL_GetTicks(); if (r_last && now - r_last < 12000) return; r_last = now; char c[300];
  snprintf(c, sizeof c, "timeout 14 sh -c 'bluetoothctl power on; bluetoothctl trust %s; bluetoothctl connect %s' >/dev/null 2>&1", lk_addr, lk_addr); spawn(c, &kfd, &kpid); }
int hal_ble_conn_poll(hal_ble_dev_t *o, int max) { int k = cn < max ? cn : max;
  for (int i = 0; i < k; i++) { char b[32]; mklabel(&cd[i], b, sizeof b); snprintf(o[i].label, sizeof o[i].label, "%.31s", b); snprintf(o[i].addr, sizeof o[i].addr, "%s", cd[i].addr); o[i].rssi = 0; } return k; }
static void ble_pump(void) { if (nobt || SDL_GetTicks() < 3000) return; scan_pump(); pair_pump(); alive(&efd, &epid); conn_pump(); keep_pump(); }

int hal_ble_available(void) {
  if (nobt) return getenv("KOS_SELFTEST") != NULL;  /* herramienta instalada Y adaptador presente */
  if (system("command -v bluetoothctl >/dev/null 2>&1")) return 0;
  DIR *d = opendir("/sys/class/bluetooth"); if (!d) return 0; struct dirent *e; int ok = 0; while ((e = readdir(d))) if (!strncmp(e->d_name, "hci", 3)) ok = 1; closedir(d); return ok; }
void hal_ble_enable(int on) {
  if (nobt) return;
  alive(&efd, &epid); if (epid > 0) return;
  if (on) { renamed = 1; spawn("timeout 12 sh -c 'bluetoothctl power on; bluetoothctl system-alias KeycoreWatch1.0; bluetoothctl pairable on; bluetoothctl discoverable-timeout 120; bluetoothctl discoverable on' >/dev/null 2>&1", &efd, &epid); }
  else { renamed = 0; spawn("timeout 8 sh -c 'bluetoothctl discoverable off; bluetoothctl reset-alias' >/dev/null 2>&1", &efd, &epid); } }
void hal_ble_shutdown(void) {
  reap(&sfd, &spid); reap(&pfd, &ppid_); reap(&efd, &epid); reap(&kfd, &kpid);
  if (renamed) { if (system("timeout 4 sh -c 'bluetoothctl discoverable off; bluetoothctl reset-alias' >/dev/null 2>&1")) {} renamed = 0; } }
void hal_ble_scan_start(void) { if (nobt || spid > 0) return; bn = 0; ll = 0;
  spawn("timeout 4 bluetoothctl power on >/dev/null 2>&1; timeout 15 stdbuf -oL bluetoothctl --timeout 12 scan on 2>&1", &sfd, &spid); }
int hal_ble_scan_poll(hal_ble_dev_t *o, int max, int *done) {
  scan_pump(); *done = spid <= 0;
  int k = bn < max ? bn : max; char base[24][32];
  for (int i = 0; i < k; i++) mklabel(&bd[i], base[i], 32);
  for (int i = 0; i < k; i++) { int c = 0; for (int j = 0; j < i; j++) if (!strcmp(base[j], base[i])) c++;
    if (c) snprintf(o[i].label, sizeof o[i].label, "%.26s %d", base[i], c + 1); else snprintf(o[i].label, sizeof o[i].label, "%s", base[i]);
    snprintf(o[i].addr, sizeof o[i].addr, "%s", bd[i].addr); o[i].rssi = bd[i].rssi; }
  return k; }
void hal_ble_pair(const char *a) {  /* envia la solicitud: el celular muestra su aviso con el nombre KeycoreWatch1.0 */
  if (ppid_ > 0 || !okaddr(a)) return; char c[360];
  snprintf(c, sizeof c, "(echo 'agent NoInputNoOutput'; echo 'default-agent'; echo 'pair %s'; sleep 25; echo quit) | timeout 40 stdbuf -oL bluetoothctl 2>&1", a);
  pb[0] = 0; pstat = 1; if (!spawn(c, &pfd, &ppid_)) pstat = 3; }
int hal_ble_pair_poll(void) { pair_pump(); int r = pstat; if (r >= 2) pstat = 0; return r; }

static void flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) {
  SDL_Rect r = {a->x1, a->y1, a->x2 - a->x1 + 1, a->y2 - a->y1 + 1};
  SDL_UpdateTexture(tex, &r, c, r.w * 4);
  if (lv_disp_flush_is_last(d)) { SDL_RenderClear(rd); SDL_RenderCopy(rd, tex, NULL, NULL); SDL_RenderPresent(rd); static int f1st; if (!f1st) { f1st = 1; printf("KOS: primer cuadro dibujado (%u ms)\n", (unsigned)SDL_GetTicks()); } }
  lv_disp_flush_ready(d); }
static void rd_cb(lv_indev_drv_t *d, lv_indev_data_t *x) { (void)d; x->point.x = mx; x->point.y = my;
  x->state = (mdown && ui_touch()) ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED; }

void ui_face(void), ui_clock(void), ui_stop(void), ui_torch(void), ui_notes(void), ui_cal(void), ui_bt(void), ui_themes(void), ui_settings(void), ui_about(void), ui_keyrun(void), ui_5098(void), ui_blocks(void), ui_calc(void), ui_eco(void), ui_ricochet(void), ui_tremor(void), ui_quad(void);
static uint32_t lvused(void) { lv_mem_monitor_t m; lv_mem_monitor(&m); return m.total_size - m.free_size; }
static uint32_t memtest(void) {
  static const struct { const char *n; void (*f)(void); } L[] = {{"Inicio",ui_face},{"Reloj",ui_clock},{"Cronometro",ui_stop},{"Linterna",ui_torch},{"Notas",ui_notes},{"Calendario",ui_cal},{"Bluetooth",ui_bt},{"Temas",ui_themes},{"Ajustes",ui_settings},{"Acerca de",ui_about},{"KeyRUN",ui_keyrun},{"5098",ui_5098},{"Blocks",ui_blocks},{"Calc",ui_calc},{"Eco",ui_eco},{"Ricochet",ui_ricochet},{"Tremor",ui_tremor},{"Quad",ui_quad}};
  uint32_t worst = 0; const char *wn = "";
  printf("== Memoria de LVGL por pantalla ==\n%-12s %10s %10s\n", "pantalla", "transicion", "estable");
  for (unsigned i = 0; i < sizeof L / sizeof *L; i++) { L[i].f(); uint32_t tr = lvused();
    for (int k = 0; k < 40; k++) { lv_tick_inc(20); lv_timer_handler(); } uint32_t st = lvused();
    printf("%-12s %8u B %8u B\n", L[i].n, (unsigned)tr, (unsigned)st); if (tr > worst) { worst = tr; wn = L[i].n; } }
  printf("PEOR CASO: %u B (%s). Pool del reloj: 39936 B -> %s\n", (unsigned)worst, wn, worst <= 39936 ? "ALCANZA" : "NO ALCANZA"); fflush(stdout); return worst; }
int main(void) {
  signal(SIGPIPE, SIG_IGN); setvbuf(stdout, NULL, _IONBF, 0); nobt = getenv("KOS_NOBT") != NULL;
  SDL_Init(SDL_INIT_VIDEO);
  win = SDL_CreateWindow("Keycore OS 1.0", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W * 2, W * 2, 0);
  rd = SDL_CreateRenderer(win, -1, 0);
  tex = SDL_CreateTexture(rd, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, W, W);
  printf("KOS: SDL listo\n"); lv_init(); printf("KOS: LVGL listo\n"); lv_disp_draw_buf_init(&db, buf, NULL, W * W);
  static lv_disp_drv_t dd; lv_disp_drv_init(&dd); dd.draw_buf = &db; dd.flush_cb = flush; dd.hor_res = W; dd.ver_res = W; lv_disp_drv_register(&dd);
  static lv_indev_drv_t id; lv_indev_drv_init(&id); id.type = LV_INDEV_TYPE_POINTER; id.read_cb = rd_cb; lv_indev_drv_register(&id);
  ui_init(); printf("KOS: ui_init listo\n");
  if (getenv("KOS_SELFTEST")) { uint32_t w = memtest(); printf("SELFTEST %s (peor caso %u B de 39936)\n", w <= 39936 ? "OK" : "FALLO", (unsigned)w); return w <= 39936 ? 0 : 1; }
  uint32_t last = SDL_GetTicks();
  for (;;) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) switch (e.type) {
      case SDL_QUIT: hal_ble_shutdown(); SDL_DestroyTexture(tex); SDL_DestroyRenderer(rd); SDL_DestroyWindow(win); SDL_Quit(); return 0;
      case SDL_MOUSEMOTION: mx = e.motion.x / 2; my = e.motion.y / 2; break;
      case SDL_MOUSEBUTTONDOWN: if (e.button.button == SDL_BUTTON_LEFT) { mdown = 1; mx = e.button.x / 2; my = e.button.y / 2; } break;
      case SDL_MOUSEBUTTONUP: mdown = 0; break;
      case SDL_MOUSEWHEEL: ui_scroll(e.wheel.y); break;
      case SDL_TEXTINPUT: if (!ui_anykey()) ui_text(e.text.text); break;
      case SDL_KEYDOWN: if (ui_anykey()) break; switch (e.key.keysym.sym) {
        case SDLK_ESCAPE: ui_button(); break;
        case SDLK_BACKSPACE: ui_back(); break;
        case SDLK_RETURN: ui_text("\n"); break;
        case SDLK_LEFT: ui_dir(0); break; case SDLK_RIGHT: ui_dir(1); break;
        case SDLK_UP: ui_dir(2); break; case SDLK_DOWN: ui_dir(3); break;
        case SDLK_SPACE: ui_dir(4); break;
        case SDLK_F6: memtest(); break; case SDLK_F2: ui_charge_demo(); break; case SDLK_F3: ui_lock(); break; case SDLK_F5: { lv_mem_monitor_t mm; lv_mem_monitor(&mm); printf("LVGL mem: usado %u B | PICO %u B | pool %u B\n", (unsigned)(mm.total_size - mm.free_size), (unsigned)mm.max_used, (unsigned)mm.total_size); fflush(stdout); } break; case SDLK_F4: ui_touch_toggle(); break; } break; }
    ble_pump();
    uint32_t n = SDL_GetTicks(); lv_tick_inc(n - last); last = n;
    lv_timer_handler(); SDL_Delay(5);
  }
}
