#include "divisorio.h"
#include "web_page.h"

#include <cmath>
#include <cstdio>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace divisorio {

static const char *const TAG = "divisorio";
static const float TWO_PI_F = 6.28318530718f;

// ------------------------------------------------------------------ web
static std::string req_url(AsyncWebServerRequest *request) {
#ifdef USE_ESP_IDF
  char buf[AsyncWebServerRequest::URL_BUF_SIZE];
  auto ref = request->url_to(buf);
  return std::string(ref.c_str(), ref.size());
#else
  return std::string(request->url().c_str());
#endif
}

bool DivisorioWebHandler::canHandle(AsyncWebServerRequest *request) const {
  if (request->method() != HTTP_GET)
    return false;
  const std::string url = req_url(request);
  return url == "/divisorio" || url == "/divisorio/" || url == "/divisorio/state" || url == "/divisorio/set";
}

static bool get_param(AsyncWebServerRequest *request, const char *name, std::string &out) {
  if (!request->hasParam(name))
    return false;
  auto *p = request->getParam(name);
  if (p == nullptr)
    return false;
  out = std::string(p->value().c_str());
  return true;
}

void DivisorioWebHandler::handleRequest(AsyncWebServerRequest *request) {
  const std::string url = req_url(request);
  if (url == "/divisorio/state") {
    std::string body = this->parent_->state_json();
    request->send(200, "application/json", body.c_str());
    return;
  }
  if (url == "/divisorio/set") {
    std::string v;
    if (get_param(request, "mode", v)) this->parent_->set_mode_by_name(v);
    if (get_param(request, "speed", v)) this->parent_->set_speed(atof(v.c_str()));
    if (get_param(request, "amp", v)) this->parent_->set_amplitude(atof(v.c_str()));
    if (get_param(request, "angle", v)) this->parent_->set_manual_angle(atof(v.c_str()));
    if (get_param(request, "fx", v)) this->parent_->set_welcome_fx(atoi(v.c_str()));
    if (get_param(request, "welcome", v)) this->parent_->trigger_welcome();
    if (get_param(request, "stop", v)) this->parent_->stop_all();
    request->send(200, "application/json", "{\"ok\":true}");
    return;
  }
  request->send(200, "text/html", DIVISORIO_PAGE);
}

// ------------------------------------------------------------------ comandi
void Divisorio::set_mode(Mode m) {
  if (m != this->mode_)
    ESP_LOGI(TAG, "Modalita': %s -> %s", this->get_mode_name(),
             m == Mode::CLOSED ? "Chiuso"
             : m == Mode::OPEN ? "Aperto"
             : m == Mode::WAVE ? "Onda"
             : m == Mode::TRAVELLING_WAVE ? "Onda viaggiante"
                                          : "Manuale");
  this->mode_ = m;
  if (this->frozen_ && this->has_bus_ && !this->simulate_ && this->bus_state_ == BusState::RUN) {
    // ripartenza dopo Stop / Servo liberi: riparto dalla posizione reale
    this->bus_state_ = BusState::BOOT_WAIT;
    this->boot_at_ = millis();
    return;
  }
  this->frozen_ = false;
}

bool Divisorio::set_mode_by_name(const std::string &name) {
  if (name == "Chiuso") this->set_mode(Mode::CLOSED);
  else if (name == "Aperto") this->set_mode(Mode::OPEN);
  else if (name == "Onda") this->set_mode(Mode::WAVE);
  else if (name == "Onda viaggiante") this->set_mode(Mode::TRAVELLING_WAVE);
  else if (name == "Manuale") this->set_mode(Mode::MANUAL);
  else {
    ESP_LOGW(TAG, "Modalita' sconosciuta: %s", name.c_str());
    return false;
  }
  return true;
}

const char *Divisorio::get_mode_name() const {
  switch (this->mode_) {
    case Mode::CLOSED: return "Chiuso";
    case Mode::OPEN: return "Aperto";
    case Mode::WAVE: return "Onda";
    case Mode::TRAVELLING_WAVE: return "Onda viaggiante";
    case Mode::MANUAL: return "Manuale";
  }
  return "?";
}

static const char *const WELCOME_NAMES[] = {"Da sinistra", "Dal centro", "Dai lati", "Domino", "Respiro", "Casuale"};

void Divisorio::trigger_welcome() {
  this->welcome_active_ = true;
  this->welcome_start_ = millis();
  ESP_LOGI(TAG, "Benvenuto: %s", this->get_welcome_fx_name());
}

bool Divisorio::set_welcome_fx_by_name(const std::string &name) {
  for (int k = 0; k < (int) WelcomeFx::COUNT; k++) {
    if (name == WELCOME_NAMES[k]) {
      this->welcome_fx_ = (WelcomeFx) k;
      return true;
    }
  }
  ESP_LOGW(TAG, "Effetto benvenuto sconosciuto: %s", name.c_str());
  return false;
}

const char *Divisorio::get_welcome_fx_name() const { return WELCOME_NAMES[(int) this->welcome_fx_]; }

float Divisorio::welcome_duration_() const {
  switch (this->welcome_fx_) {
    case WelcomeFx::LEFT: return 5.0f;
    case WelcomeFx::CENTER:
    case WelcomeFx::EDGES: return 4.0f;
    case WelcomeFx::DOMINO: return 5.0f;
    case WelcomeFx::BREATH: return 6.0f;
    case WelcomeFx::RANDOM:
    default: return 4.0f;
  }
}

static float clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
static float smooth01(float x) {
  x = clamp01(x);
  return x * x * (3.0f - 2.0f * x);
}
// pseudo-casuale deterministico per listello (identico in JS con Math.imul)
static float slat_hash(int i) {
  uint32_t h = (uint32_t) (i + 1);
  h ^= h >> 16;
  h *= 0x85ebca6bu;
  h ^= h >> 13;
  h *= 0xc2b2ae35u;
  h ^= h >> 16;
  return (float) (h & 0xFFFFFF) / 16777216.0f;
}

// 0..1: quanto il listello i viene "tirato" verso 90 gradi dopo el secondi
float Divisorio::welcome_bump_(int i, float el) const {
  const int n = this->num_slats_;
  const float c = (n - 1) / 2.0f;
  const float w = 2.5f;
  const float dur = this->welcome_duration_();
  switch (this->welcome_fx_) {
    case WelcomeFx::LEFT: {
      const float p = el / dur * (n + 2 * w) - w;
      const float d = ((float) i - p) / w;
      return expf(-d * d);
    }
    case WelcomeFx::CENTER:
    case WelcomeFx::EDGES: {
      float dist = fabsf((float) i - c);
      if (this->welcome_fx_ == WelcomeFx::EDGES) dist = c - dist;
      const float p = el / dur * (c + 2 * w) - w;
      const float d = (dist - p) / w;
      return expf(-d * d);
    }
    case WelcomeFx::DOMINO: {
      // si aprono uno dopo l'altro (2 s), restano aperti, poi si richiudono nello stesso ordine
      const float open_front = el / 2.0f * n;
      const float close_front = (el - 2.8f) / 2.0f * n;
      return smooth01(open_front - i) * (1.0f - smooth01(close_front - i));
    }
    case WelcomeFx::BREATH: {
      // tutti insieme, due respiri lenti
      return 0.5f - 0.5f * cosf(TWO_PI_F * el / 3.0f);
    }
    case WelcomeFx::RANDOM:
    default: {
      const float ti = slat_hash(i) * 2.6f;
      const float d = (el - ti - 0.6f) / 0.45f;
      return expf(-d * d);
    }
  }
}

void Divisorio::stop_all() {
  // Congela ogni listello dove si trova: target = posizione attuale.
  this->frozen_ = true;
  this->welcome_active_ = false;
  for (auto &v : this->velocity_) v = 0;
  ESP_LOGW(TAG, "STOP: tutti i listelli fermi");
}

void Divisorio::set_led_channel(uint8_t ch, float value) {
  if (ch < 5) this->led_[ch] = value < 0 ? 0 : (value > 1 ? 1 : value);
}

// ------------------------------------------------------------------ motore
float Divisorio::base_wave_(int i, float phase) const {
  const float n1 = this->num_slats_ > 1 ? (float) (this->num_slats_ - 1) : 1.0f;
  const float amp = 45.0f * (this->amplitude_ / 100.0f);
  return 45.0f - amp * cosf(TWO_PI_F * (this->cycles_ * (float) i / n1 - phase));
}

float Divisorio::target_angle_(int i, float t_s) const {
  float tgt;
  switch (this->mode_) {
    case Mode::CLOSED: tgt = 0.0f; break;
    case Mode::OPEN: tgt = 90.0f; break;
    case Mode::WAVE: tgt = this->base_wave_(i, 0.0f); break;
    case Mode::TRAVELLING_WAVE: tgt = this->base_wave_(i, this->phase_); break;
    case Mode::MANUAL:
    default: tgt = this->manual_angle_; break;
  }
  if (this->welcome_active_) {
    const float el = (millis() - this->welcome_start_) / 1000.0f;
    // Effetto "a contrasto": i listelli chiusi si aprono, quelli aperti si chiudono.
    // Cosi' il Benvenuto si vede per intero da qualsiasi modalita'.
    const float opp = tgt < 45.0f ? 90.0f : 0.0f;
    tgt = tgt + (opp - tgt) * this->welcome_bump_(i, el);
  }
  if (tgt < 0) tgt = 0;
  if (tgt > 90) tgt = 90;
  return tgt;
}

void Divisorio::setup() {
  this->angle_.assign(this->num_slats_, 0.0f);
  this->velocity_.assign(this->num_slats_, 0.0f);
  // Partenza: come all'accensione reale, tutti chiusi.
  this->handler_ = new DivisorioWebHandler(this);
  web_server_base::global_web_server_base->add_handler(this->handler_);
  this->last_update_ = millis();
  const int n = this->num_slats_;
  this->present_.assign(n, false);
  this->fault_.assign(n, false);
  this->strike_.assign(n, 0);
  this->fault_at_.assign(n, 0);
  if (!this->simulate_ && this->has_bus_) {
    this->bus_state_ = BusState::BOOT_WAIT;  // i servo hanno bisogno di qualche centinaio di ms dopo l'accensione
    this->boot_at_ = millis() + 1500;
    this->frozen_ = true;                    // niente movimento finche' non leggo le posizioni reali
  }
}

void Divisorio::loop() {
  const uint32_t now = millis();
  if (this->has_bus_) {
    if (this->scanning_) {
      this->scan_step_();
      return;  // durante la scansione il bus e' occupato
    }
    if (this->auto_id_) {
      this->auto_id_step_();
      return;
    }
    if (this->bus_state_ == BusState::BOOT_WAIT && (int32_t) (now - this->boot_at_) >= 0)
      this->bus_boot_();
  }
  const uint32_t period = 1000 / this->update_hz_;
  if (now - this->last_update_ < period)
    return;
  const float dt = (now - this->last_update_) / 1000.0f;
  this->last_update_ = now;

  if (this->mode_ == Mode::TRAVELLING_WAVE && !this->frozen_) {
    this->phase_ += this->speed_ / 60.0f * dt;
    if (this->phase_ > 1000.0f) this->phase_ -= 1000.0f;
  }
  if (this->welcome_active_ && (now - this->welcome_start_) > (uint32_t) (this->welcome_duration_() * 1000.0f) + 500)
    this->welcome_active_ = false;

  if (this->frozen_) {
    if (this->has_bus_ && this->bus_state_ == BusState::RUN) this->bus_diag_();
    return;
  }

  // Profilo di moto tipo servo: velocita' e accelerazione limitate.
  const float t_s = now / 1000.0f;
  for (int i = 0; i < this->num_slats_; i++) {
    const float err = this->target_angle_(i, t_s) - this->angle_[i];
    float v_des = err * 4.0f;
    if (v_des > this->max_speed_) v_des = this->max_speed_;
    if (v_des < -this->max_speed_) v_des = -this->max_speed_;
    const float dv_max = this->max_accel_ * dt;
    float dv = v_des - this->velocity_[i];
    if (dv > dv_max) dv = dv_max;
    if (dv < -dv_max) dv = -dv_max;
    this->velocity_[i] += dv;
    this->angle_[i] += this->velocity_[i] * dt;
  }

  if (!this->simulate_ && this->bus_state_ == BusState::RUN) {
    this->write_servos_();
    this->bus_poll_();
  }
}

// ================================================================== bus SCS
// Pacchetto: FF FF ID LEN ISTR PARAM... CHK   LEN = nparam + 2   CHK = ~(ID+LEN+ISTR+PARAM)
// Registri SC: 5 ID | 16 coppia max (permille, EPROM) | 19 condizioni sgancio | 37 coppia residua (%) |
// 38 tempo protezione (10 ms) | 39 soglia sovraccarico (%) | 40 coppia on/off | 42 pos/tempo/vel |
// 48 BLOCCO EPROM (sugli SC non e' il torque limit!) | 56 pos | 58 vel | 60 carico | 62 V | 63 T | 65 stato | 66 moto
static const uint8_t INST_PING = 0x01, INST_READ = 0x02, INST_WRITE = 0x03, INST_SYNC_WRITE = 0x83;
static const uint8_t REG_ID = 5, REG_MAX_TORQUE = 16, REG_UNLOAD = 19, REG_HOLD_TORQUE = 37, REG_PROT_TIME = 38,
                     REG_OVERLOAD = 39, REG_TORQUE_EN = 40, REG_GOAL = 42, REG_LOCK = 48, REG_PRESENT = 56;

void Divisorio::scs_send_(uint8_t id, uint8_t inst, const uint8_t *p, uint8_t n) {
  uint8_t len = n + 2, sum = id + len + inst;
  int k = 0;
  this->tx_[k++] = 0xFF;
  this->tx_[k++] = 0xFF;
  this->tx_[k++] = id;
  this->tx_[k++] = len;
  this->tx_[k++] = inst;
  for (int i = 0; i < n; i++) {
    this->tx_[k++] = p[i];
    sum += p[i];
  }
  this->tx_[k++] = ~sum;
  this->tx_len_ = k;
  uint8_t junk;
  while (this->available()) this->read_byte(&junk);
  this->write_array(this->tx_, k);
  this->flush();
}

// Attende la risposta del servo; scarta l'eventuale eco del pacchetto trasmesso.
int Divisorio::scs_reply_(uint8_t id, uint8_t *data, uint8_t n, uint8_t *err, uint32_t timeout_ms) {
  uint8_t b[96];
  int got = 0;
  const int need = 6 + n;
  const uint32_t t0 = millis();
  while (millis() - t0 < timeout_ms) {
    while (this->available() && got < (int) sizeof(b)) {
      this->read_byte(&b[got++]);
      this->rx_seen_++;
    }
    for (int s = 0; s + need <= got; s++) {
      if (b[s] != 0xFF || b[s + 1] != 0xFF || b[s + 2] != id || b[s + 3] != n + 2) continue;
      if (need == this->tx_len_ && memcmp(b + s, this->tx_, need) == 0) continue;  // eco
      uint8_t sum = b[s + 2] + b[s + 3] + b[s + 4];
      for (int i = 0; i < n; i++) sum += b[s + 5 + i];
      if ((uint8_t) ~sum != b[s + 5 + n]) continue;
      if (err != nullptr) *err = b[s + 4];
      for (int i = 0; i < n; i++) data[i] = b[s + 5 + i];
      return n;
    }
    if (got < need) delayMicroseconds(100);
  }
  return -1;
}

bool Divisorio::scs_ping_(uint8_t id) {
  this->scs_send_(id, INST_PING, nullptr, 0);
  uint8_t e;
  return this->scs_reply_(id, nullptr, 0, &e, 3) == 0;
}

bool Divisorio::scs_read_(uint8_t id, uint8_t addr, uint8_t n, uint8_t *out) {
  uint8_t p[2] = {addr, n};
  this->scs_send_(id, INST_READ, p, 2);
  uint8_t e;
  return this->scs_reply_(id, out, n, &e) == n;
}

bool Divisorio::scs_write_(uint8_t id, uint8_t addr, const uint8_t *d, uint8_t n, bool wait_ack) {
  uint8_t p[40];
  p[0] = addr;
  memcpy(p + 1, d, n);
  this->scs_send_(id, INST_WRITE, p, n + 1);
  if (!wait_ack || id == 0xFE) return true;
  uint8_t e;
  return this->scs_reply_(id, nullptr, 0, &e) == 0;
}
bool Divisorio::scs_write8_(uint8_t id, uint8_t addr, uint8_t v, bool wait_ack) {
  return this->scs_write_(id, addr, &v, 1, wait_ack);
}
bool Divisorio::scs_write16_(uint8_t id, uint8_t addr, uint16_t v) {
  uint8_t d[2] = {(uint8_t) (v >> 8), (uint8_t) v};
  return this->scs_write_(id, addr, d, 2);
}

int Divisorio::angle_to_pos_(float deg) const {
  int p = (int) lroundf(deg / this->deg_per_step_);
  p = this->invert_ ? this->zero_pos_ - p : this->zero_pos_ + p;
  return p < 0 ? 0 : (p > 1023 ? 1023 : p);
}
float Divisorio::pos_to_angle_(int pos) const {
  const int d = this->invert_ ? this->zero_pos_ - pos : pos - this->zero_pos_;
  return d * this->deg_per_step_;
}

static int signed_load(int raw) {
  const int v = raw & 0x3FF;
  return (raw & 0x400) ? -v : v;
}

// All'accensione: chi risponde, posizione reale, coppia on. Il moto riparte da dove sono i listelli.
void Divisorio::bus_boot_() {
  int ok = 0;
  for (int i = 0; i < this->num_slats_; i++) {
    const uint8_t id = this->first_id_ + i;
    uint8_t d[2];
    this->present_[i] = this->scs_read_(id, REG_PRESENT, 2, d);
    if (this->present_[i]) {
      float a = this->pos_to_angle_(d[0] << 8 | d[1]);
      this->angle_[i] = a < 0 ? 0 : (a > 90 ? 90 : a);
      this->scs_write8_(id, REG_TORQUE_EN, 1);
      ok++;
    } else {
      ESP_LOGW(TAG, "Listello %d (ID %d): servo non risponde", i + 1, id);
    }
  }
  ESP_LOGI(TAG, "Bus avviato: %d/%d servo presenti", ok, this->num_slats_);
  this->bus_state_ = BusState::RUN;
  this->frozen_ = false;
}

void Divisorio::write_servos_() {
  // Sync write a tutti: posizione + velocita' (il profilo lo fa gia' il motore, il servo deve solo seguire)
  const int speed = (int) (this->max_speed_ * 1.5f / this->deg_per_step_);
  uint8_t p[2 + 7 * 48];
  int k = 0;
  p[k++] = REG_GOAL;
  p[k++] = 6;
  for (int i = 0; i < this->num_slats_; i++) {
    if (!this->present_[i] || this->fault_[i]) continue;
    const int pos = this->angle_to_pos_(this->angle_[i]);
    p[k++] = this->first_id_ + i;
    p[k++] = pos >> 8;
    p[k++] = pos & 0xFF;
    p[k++] = 0;
    p[k++] = 0;
    p[k++] = speed >> 8;
    p[k++] = speed & 0xFF;
  }
  if (k > 2) this->scs_send_(0xFE, INST_SYNC_WRITE, p, k);
}

// Un servo per ciclo: stato e posizione. Ostacolo = protezione del servo oppure listello in ritardo.
bool Divisorio::bus_diag_() {
  // diagnostica per il servo scelto (5 volte al secondo), anche con i listelli fermi o liberi
  const uint32_t now = millis();
  if (now - this->last_diag_ > 200) {
    this->last_diag_ = now;
    uint8_t d[10];
    if (this->scs_read_(this->diag_id_, REG_PRESENT, 10, d)) {
      this->diag_angle_ = this->pos_to_angle_(d[0] << 8 | d[1]);
      this->diag_load_ = signed_load(d[4] << 8 | d[5]) / 10.0f;
      this->diag_volt_ = d[6] / 10.0f;
      this->diag_temp_ = d[7];
      this->diag_status_ = d[9];
    } else {
      this->diag_angle_ = this->diag_load_ = this->diag_volt_ = this->diag_temp_ = NAN;
      this->diag_status_ = -1;
    }
    return true;
  }
  return false;
}

void Divisorio::bus_poll_() {
  if (this->bus_diag_()) return;
  const uint32_t now = millis();
  const int i = this->poll_idx_;
  this->poll_idx_ = (this->poll_idx_ + 1) % this->num_slats_;
  const uint8_t id = this->first_id_ + i;
  if (this->fault_[i]) {
    if (now - this->fault_at_[i] > 30000) {  // riprova dopo 30 s
      uint8_t d[2];
      if (this->scs_read_(id, REG_PRESENT, 2, d)) {
        this->angle_[i] = this->pos_to_angle_(d[0] << 8 | d[1]);
        this->velocity_[i] = 0;
        this->scs_write8_(id, REG_TORQUE_EN, 1);
        this->fault_[i] = false;
        this->strike_[i] = 0;
        ESP_LOGI(TAG, "Listello %d: riprovo", i + 1);
      } else {
        this->fault_at_[i] = now;
      }
    }
    return;
  }
  if (!this->present_[i]) return;
  uint8_t d[10];
  if (!this->scs_read_(id, REG_PRESENT, 10, d)) return;
  const float real = this->pos_to_angle_(d[0] << 8 | d[1]);
  const bool overload = d[9] & 0x20;
  const float err = fabsf(real - this->angle_[i]);
  // Carico al tetto (duty >= 85% della coppia max) con il listello fuori posizione: spinge contro qualcosa.
  // Nelle accelerazioni normali il tetto dura pochi ms e l'errore resta piccolo, quindi non scatta.
  const float load_pct = fabsf((float) signed_load(d[4] << 8 | d[5])) / 10.0f;
  const bool pushing = load_pct >= 0.85f * this->max_torque_ / 10.0f && err > 4.0f;
  const bool lagging = err > this->obstruction_deg_;
  this->strike_[i] = (lagging || pushing) ? this->strike_[i] + 1 : 0;
  if (overload || this->strike_[i] >= 2) {
    this->scs_write8_(id, REG_TORQUE_EN, 0);  // listello libero: si sposta con un dito
    this->fault_[i] = true;
    this->fault_at_[i] = now;
    ESP_LOGW(TAG, "Listello %d (ID %d): OSTACOLO (%s, reale %.0f° comandato %.0f°, carico %.0f%%) -> coppia tolta, riprovo fra 30 s",
             i + 1, id, overload ? "sovraccarico" : (pushing ? "spinge al massimo" : "in ritardo"), real, this->angle_[i], load_pct);
  }
}

// ---------------------------------------------------------------- messa in servizio
static const uint32_t SCAN_BAUDS[] = {1000000, 500000, 250000, 128000, 115200, 76800, 57600, 38400};

void Divisorio::start_scan(bool all_bauds) {
  if (!this->has_bus_) {
    ESP_LOGW(TAG, "Nessun bus configurato (uart_id)");
    return;
  }
  if (this->bus_baud_ == 0) this->bus_baud_ = this->parent_->get_baud_rate();
  this->found_.clear();
  this->scan_next_ = 0;
  this->scan_all_bauds_ = all_bauds;
  this->scan_baud_idx_ = 0;
  this->rx_seen_ = 0;
  if (all_bauds) {
    this->parent_->set_baud_rate(SCAN_BAUDS[0]);
    this->parent_->load_settings(false);
  }
  this->scanning_ = true;
  ESP_LOGI(TAG, "Scansione bus a %u baud...", (unsigned) this->parent_->get_baud_rate());
}

void Divisorio::scan_step_() {
  for (int k = 0; k < 16 && this->scan_next_ < 254; k++, this->scan_next_++)
    if (this->scs_ping_(this->scan_next_)) this->found_.push_back(this->scan_next_);
  if (this->scan_next_ < 254) return;

  const uint32_t baud = this->parent_->get_baud_rate();
  ESP_LOGI(TAG, "  %u baud: %d servo, %u byte ricevuti dal bus", (unsigned) baud, (int) this->found_.size(),
           (unsigned) this->rx_seen_);
  if (this->scan_all_bauds_ && this->found_.empty() && this->scan_baud_idx_ < 7) {
    this->scan_baud_idx_++;
    this->scan_next_ = 0;
    this->rx_seen_ = 0;
    this->parent_->set_baud_rate(SCAN_BAUDS[this->scan_baud_idx_]);
    this->parent_->load_settings(false);
    return;
  }
  this->scanning_ = false;
  if (this->scan_all_bauds_) {
    if (this->found_.empty()) {
      this->parent_->set_baud_rate(this->bus_baud_);
      this->parent_->load_settings(false);
      ESP_LOGW(TAG, "Nessun servo a nessun baud. 0 byte ricevuti = il segnale non torna (deviatore, cavo DATA, "
                    "alimentazione servo). Byte ricevuti ma nessun servo = disturbi o protocollo diverso.");
    } else if (baud != this->bus_baud_) {
      ESP_LOGW(TAG, "Servo trovati a %u baud: metti baud_rate: %u nel YAML (o cambia il baud dei servo)",
               (unsigned) baud, (unsigned) baud);
    }
  }
  ESP_LOGI(TAG, "Scansione finita: %d servo: %s", (int) this->found_.size(), this->found_text().c_str());
  if (!this->simulate_) {  // riparto rileggendo chi c'e' e dove si trova
    this->bus_state_ = BusState::BOOT_WAIT;
    this->boot_at_ = millis();
    this->frozen_ = true;
  }
}

std::string Divisorio::found_text() const {
  if (this->found_.empty()) return "nessuno";
  std::string s;
  char b[8];
  for (size_t k = 0; k < this->found_.size(); k++) {
    snprintf(b, sizeof(b), k ? ",%d" : "%d", this->found_[k]);
    s += b;
  }
  return s;
}

int Divisorio::fault_count() const {
  int c = 0;
  for (bool f : this->fault_) c += f;
  return c;
}

bool Divisorio::change_id(int old_id, int new_id) {
  if (old_id < 0 || old_id > 253 || new_id < 0 || new_id > 253 || old_id == new_id) return false;
  if (!this->scs_ping_(old_id)) {
    ESP_LOGW(TAG, "Cambio ID: il servo %d non risponde", old_id);
    return false;
  }
  if (this->scs_ping_(new_id)) {
    ESP_LOGW(TAG, "Cambio ID: l'ID %d e' gia' sul bus. Collega un servo alla volta!", new_id);
    return false;
  }
  this->scs_write8_(old_id, REG_LOCK, 0);
  this->scs_write8_(old_id, REG_ID, new_id, false);  // la risposta puo' arrivare col nuovo ID
  delay(20);
  this->scs_write8_(new_id, REG_LOCK, 1);
  if (this->scs_ping_(new_id)) {
    ESP_LOGI(TAG, "Cambio ID: %d -> %d OK. Etichetta il servo!", old_id, new_id);
    return true;
  }
  ESP_LOGE(TAG, "Cambio ID: il servo non risponde con l'ID %d", new_id);
  return false;
}

void Divisorio::goal_(uint8_t id, int pos, int speed) {
  pos = pos < 0 ? 0 : (pos > 1023 ? 1023 : pos);
  uint8_t d[6] = {(uint8_t) (pos >> 8), (uint8_t) pos, 0, 0, (uint8_t) (speed >> 8), (uint8_t) speed};
  this->scs_write_(id, REG_GOAL, d, 6);
}

void Divisorio::set_auto_id(bool on) {
  if (on && !this->has_bus_) return;
  this->auto_id_ = on;
  this->wiggle_step_ = 0;
  if (on) {
    this->frozen_ = true;
    ESP_LOGI(TAG, "Assegnazione automatica ID: collega i servo nuovi uno alla volta. Prossimo ID: %d", this->next_id_);
  } else {
    ESP_LOGI(TAG, "Assegnazione automatica ID finita. Ultimo assegnato: %d", this->last_assigned_);
    this->bus_state_ = BusState::BOOT_WAIT;  // riparto rileggendo chi c'e'
    this->boot_at_ = millis();
  }
}

void Divisorio::auto_id_step_() {
  const uint32_t now = millis();
  // movimento di conferma: 0 -> +30 gradi -> 0, senza bloccare il loop
  if (this->wiggle_step_ > 0) {
    if (now - this->auto_t_ < 450) return;
    this->auto_t_ = now;
    const int zero = this->angle_to_pos_(0), up = this->angle_to_pos_(30);
    const int speed = (int) (120.0f / this->deg_per_step_);
    if (this->wiggle_step_ == 1) this->goal_(this->wiggle_id_, up, speed);
    else if (this->wiggle_step_ == 2) this->goal_(this->wiggle_id_, zero, speed);
    this->wiggle_step_ = this->wiggle_step_ >= 3 ? 0 : this->wiggle_step_ + 1;
    return;
  }
  if (now - this->auto_t_ < 300) return;
  this->auto_t_ = now;
  if (!this->scs_ping_(1)) return;  // nessun servo nuovo sul bus
  while (this->next_id_ <= 253 && this->scs_ping_(this->next_id_)) {
    ESP_LOGW(TAG, "ID %d gia' presente sul bus: lo salto", this->next_id_);
    this->next_id_++;
  }
  if (this->next_id_ > 253) {
    this->set_auto_id(false);
    return;
  }
  const int id = this->next_id_;
  if (!this->change_id(1, id)) return;  // riprovo al giro dopo
  this->apply_safety(id);
  this->scs_write8_(id, REG_TORQUE_EN, 1);
  this->goal_(id, this->angle_to_pos_(0), (int) (120.0f / this->deg_per_step_));
  this->last_assigned_ = id;
  this->next_id_ = id + 1;
  this->wiggle_id_ = id;
  this->wiggle_step_ = 1;
  ESP_LOGI(TAG, ">>> Servo %d pronto: etichettalo e collega il prossimo (sara' il %d)", id, this->next_id_);
}

void Divisorio::apply_safety(int id) {
  this->scs_write8_(id, REG_LOCK, 0);
  this->scs_write16_(id, REG_MAX_TORQUE, this->max_torque_);
  this->scs_write8_(id, REG_OVERLOAD, 50);       // soglia: 50% della coppia max
  this->scs_write8_(id, REG_PROT_TIME, 20);      // per 0,2 s
  this->scs_write8_(id, REG_HOLD_TORQUE, 0);     // dopo la protezione: coppia 0
  this->scs_write8_(id, REG_UNLOAD, 32 | 4 | 1); // sgancio: sovraccarico, temperatura, tensione
  this->scs_write8_(id, REG_LOCK, 1);
  uint8_t d[2];
  if (this->scs_read_(id, REG_MAX_TORQUE, 2, d))
    ESP_LOGI(TAG, "ID %d: coppia max %d permille, protezione 50%%/0,2 s/residua 0", id, d[0] << 8 | d[1]);
  else
    ESP_LOGW(TAG, "ID %d: non risponde", id);
}

void Divisorio::apply_safety_all() {
  if (this->found_.empty()) {
    ESP_LOGW(TAG, "Prima fai la scansione del bus");
    return;
  }
  for (uint8_t id : this->found_) this->apply_safety(id);
  ESP_LOGI(TAG, "Protezioni scritte. Spegni e riaccendi i servo per applicare la coppia max.");
}

void Divisorio::release_all() {
  this->frozen_ = true;
  this->welcome_active_ = false;
  if (this->has_bus_) this->scs_write8_(0xFE, REG_TORQUE_EN, 0, false);  // broadcast
  ESP_LOGW(TAG, "Servo liberi (coppia off). Cambia modalita' per ripartire.");
}

std::string Divisorio::state_json() const {
  std::string s;
  s.reserve(64 + this->num_slats_ * 6);
  char buf[48];
  snprintf(buf, sizeof(buf), "{\"mode\":\"%s\",\"sim\":%s,\"a\":[", this->get_mode_name(),
           this->simulate_ ? "true" : "false");
  s += buf;
  for (int i = 0; i < this->num_slats_; i++) {
    snprintf(buf, sizeof(buf), i ? ",%.1f" : "%.1f", this->angle_.empty() ? 0.0f : this->angle_[i]);
    s += buf;
  }
  snprintf(buf, sizeof(buf), "],\"led\":[%.3f,%.3f,%.3f,%.3f,%.3f]", this->led_[0], this->led_[1],
           this->led_[2], this->led_[3], this->led_[4]);
  s += buf;
  const int wa = this->welcome_active_ ? (int) (millis() - this->welcome_start_) : -1;
  snprintf(buf, sizeof(buf), ",\"sp\":%.2f,\"am\":%.1f,\"ma\":%.1f", this->speed_, this->amplitude_,
           this->manual_angle_);
  s += buf;
  snprintf(buf, sizeof(buf), ",\"ph\":%.4f,\"fr\":%s,\"wa\":%d,\"wf\":%d}", this->phase_, this->frozen_ ? "true" : "false", wa,
           (int) this->welcome_fx_);
  s += buf;
  return s;
}

void Divisorio::dump_config() {
  ESP_LOGCONFIG(TAG, "Divisorio a listelli:");
  ESP_LOGCONFIG(TAG, "  Listelli: %d", this->num_slats_);
  ESP_LOGCONFIG(TAG, "  Simulazione: %s", YESNO(this->simulate_));
  ESP_LOGCONFIG(TAG, "  Velocita' max: %.0f gradi/s", this->max_speed_);
  ESP_LOGCONFIG(TAG, "  Pagina 3D: http://<ip>/divisorio");
  if (this->has_bus_) {
    ESP_LOGCONFIG(TAG, "  Bus SCS: ID %d..%d, zero %d, %.3f gradi/step%s, coppia max %d permille", this->first_id_,
                  this->first_id_ + this->num_slats_ - 1, this->zero_pos_, this->deg_per_step_,
                  this->invert_ ? " (invertito)" : "", this->max_torque_);
  }
}

}  // namespace divisorio
}  // namespace esphome
