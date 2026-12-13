#pragma once
// Panel meter (board C, 13c5a8.pdf PDF p.29): DC follower + rectifier into a 1 mA
// moving-coil meter, switch "signal levels / control volts".
// Control mode: centre zero, full scale +-1 V (Handbook). Signal mode: left zero,
// full scale for 4 Vpp (Handbook). Both referred to the source voltage through one pin.
namespace monza {

class Meter {
 public:
  void prepare(double fs);
  void reset();
  void setControlMode(bool on) { control_ = on; }
  bool controlMode() const { return control_; }
  void process(float vcol);
  // Needle position: -1..1 in control mode, 0..1 in signal mode (slightly beyond = end stop).
  float needle() const { return static_cast<float>(pos_); }

 private:
  double fs_ = 192000.0;
  bool control_ = false;
  double rect_ = 0.0, rectA_ = 0.0;
  double pos_ = 0.0, vel_ = 0.0;
  double w_ = 0.0, zeta_ = 0.6;
};

}  // namespace monza
