#pragma once

#include <cmath>
#include <string>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace divisorio {

enum class Mode : uint8_t { CLOSED = 0, OPEN, WAVE, TRAVELLING_WAVE, MANUAL };

// Effetti del Benvenuto (stesso ordine nella pagina web)
enum class WelcomeFx : uint8_t { LEFT = 0, CENTER, EDGES, DOMINO, BREATH, RANDOM, COUNT };

class Divisorio;

// Serve la pagina 3D (/divisorio) e lo stato in JSON (/divisorio/state).
class DivisorioWebHandler : public AsyncWebHandler {
 public:
  explicit DivisorioWebHandler(Divisorio *parent) : parent_(parent) {}
  bool canHandle(AsyncWebServerRequest *request) const override;
  void handleRequest(AsyncWebServerRequest *request) override;
  bool isRequestHandlerTrivial() const override { return false; }

 protected:
  Divisorio *parent_;
};

// Stato del bus servo (fase hardware)
enum class BusState : uint8_t { OFF = 0, BOOT_WAIT, RUN };

class Divisorio : public Component, public uart::UARTDevice {
 public:
  // ---- configurazione (da YAML) ----
  void set_num_slats(int n) { this->num_slats_ = n; }
  void set_simulate(bool s) { this->simulate_ = s; }
  void set_max_speed(float s) { this->max_speed_ = s; }
  void set_update_hz(int hz) { this->update_hz_ = hz; }
  void set_first_id(int id) { this->first_id_ = id; }
  void set_zero_position(int p) { this->zero_pos_ = p; }
  void set_degrees_per_step(float d) { this->deg_per_step_ = d; }
  void set_invert(bool inv) { this->invert_ = inv; }
  void set_max_torque(int permille) { this->max_torque_ = permille; }
  void set_obstruction_degrees(float d) { this->obstruction_deg_ = d; }
  void set_has_bus(bool b) { this->has_bus_ = b; }

  // ---- messa in servizio / banco ----
  void start_scan(bool all_bauds = false);    // scansione ID 0..253 (non bloccante); all_bauds = prova tutti i baud
  bool change_id(int old_id, int new_id);     // UN servo alla volta sul bus
  // Assegnazione automatica: ogni servo nuovo (ID 1) che compare sul bus riceve next_id, protezioni e un movimento di conferma
  void set_auto_id(bool on);
  bool is_auto_id() const { return this->auto_id_; }
  void set_next_id(int id) { this->next_id_ = id; }
  int get_next_id() const { return this->next_id_; }
  int get_last_assigned() const { return this->last_assigned_; }
  void apply_safety_all();                    // coppia max + protezioni su tutti i servo trovati
  void apply_safety(int id);
  void release_all();                         // coppia off su tutti (listelli liberi)
  void set_diag_id(int id) { this->diag_id_ = id; }
  int get_diag_id() const { return this->diag_id_; }
  float diag_angle() const { return this->diag_angle_; }
  float diag_load() const { return this->diag_load_; }
  float diag_voltage() const { return this->diag_volt_; }
  float diag_temperature() const { return this->diag_temp_; }
  int diag_status() const { return this->diag_status_; }
  std::string found_text() const;
  int fault_count() const;
  int found_count() const { return (int) this->found_.size(); }

  // ---- comandi (da Home Assistant / lambda) ----
  void set_mode(Mode m);
  bool set_mode_by_name(const std::string &name);
  void set_speed(float cycles_per_min) { this->speed_ = cycles_per_min; }   // onde al minuto
  void set_amplitude(float pct) { this->amplitude_ = pct; }                // 0..100 %
  void set_manual_angle(float deg) { this->manual_angle_ = deg; }          // 0..90
  void set_cycles(float c) { this->cycles_ = c; }                          // onde lungo il divisorio
  void trigger_welcome();
  void set_welcome_fx(int fx) { if (fx >= 0 && fx < (int) WelcomeFx::COUNT) this->welcome_fx_ = (WelcomeFx) fx; }
  bool set_welcome_fx_by_name(const std::string &name);
  const char *get_welcome_fx_name() const;
  void stop_all();
  void set_led_channel(uint8_t ch, float value);  // 0=R 1=G 2=B 3=CW 4=WW, valori 0..1

  // ---- stato ----
  Mode get_mode() const { return this->mode_; }
  const char *get_mode_name() const;
  int get_num_slats() const { return this->num_slats_; }
  float get_speed() const { return this->speed_; }
  float get_amplitude() const { return this->amplitude_; }
  float get_manual_angle() const { return this->manual_angle_; }
  bool is_simulated() const { return this->simulate_; }
  std::string state_json() const;

  // ---- Component ----
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::WIFI - 1.0f; }

 protected:
  float target_angle_(int i, float t_s) const;
  float base_wave_(int i, float phase) const;
  float welcome_bump_(int i, float el) const;
  float welcome_duration_() const;
  void write_servos_();

  // ---- protocollo SCS (Feetech serie SC, big-endian) ----
  void scs_send_(uint8_t id, uint8_t inst, const uint8_t *p, uint8_t n);
  int scs_reply_(uint8_t id, uint8_t *data, uint8_t n, uint8_t *err, uint32_t timeout_ms = 6);
  bool scs_ping_(uint8_t id);
  bool scs_read_(uint8_t id, uint8_t addr, uint8_t n, uint8_t *out);
  bool scs_write_(uint8_t id, uint8_t addr, const uint8_t *d, uint8_t n, bool wait_ack = true);
  bool scs_write8_(uint8_t id, uint8_t addr, uint8_t v, bool wait_ack = true);
  bool scs_write16_(uint8_t id, uint8_t addr, uint16_t v);
  int angle_to_pos_(float deg) const;
  float pos_to_angle_(int pos) const;
  void bus_boot_();
  void bus_poll_();
  bool bus_diag_();
  void scan_step_();
  void auto_id_step_();
  void goal_(uint8_t id, int pos, int speed);

  bool has_bus_{false};
  BusState bus_state_{BusState::OFF};
  uint32_t boot_at_{0};
  int first_id_{1};
  int zero_pos_{358};          // posizione servo a 0 gradi (listello chiuso)
  float deg_per_step_{0.293f}; // da misurare a banco
  bool invert_{false};
  int max_torque_{300};        // per mille
  float obstruction_deg_{15.0f};

  std::vector<bool> present_;  // per listello: servo risponde
  std::vector<bool> fault_;    // per listello: ostacolo, coppia tolta
  std::vector<uint8_t> strike_;
  std::vector<uint32_t> fault_at_;
  int poll_idx_{0};

  bool scanning_{false};
  bool auto_id_{false};
  int next_id_{2};
  int last_assigned_{0};
  uint32_t auto_t_{0};
  int wiggle_step_{0};
  uint8_t wiggle_id_{0};
  bool scan_all_bauds_{false};
  int scan_baud_idx_{0};
  uint32_t rx_seen_{0};
  uint32_t bus_baud_{0};
  int scan_next_{0};
  std::vector<uint8_t> found_;

  int diag_id_{1};
  uint32_t last_diag_{0};
  float diag_angle_{NAN}, diag_load_{NAN}, diag_volt_{NAN}, diag_temp_{NAN};
  int diag_status_{-1};

  uint8_t tx_[256];
  int tx_len_{0};

  int num_slats_{24};
  bool simulate_{true};
  float max_speed_{60.0f};   // gradi/s
  float max_accel_{240.0f};  // gradi/s^2
  int update_hz_{50};

  Mode mode_{Mode::WAVE};
  float speed_{6.0f};        // onde al minuto (onda viaggiante)
  float amplitude_{100.0f};  // %
  float manual_angle_{45.0f};
  float cycles_{1.5f};
  bool frozen_{false};

  float phase_{0.0f};        // fase accumulata dell'onda viaggiante (cicli)
  bool welcome_active_{false};
  WelcomeFx welcome_fx_{WelcomeFx::CENTER};
  uint32_t welcome_start_{0};

  std::vector<float> angle_;
  std::vector<float> velocity_;
  float led_[5]{0, 0, 0, 0, 0};

  uint32_t last_update_{0};
  DivisorioWebHandler *handler_{nullptr};
};

}  // namespace divisorio
}  // namespace esphome
