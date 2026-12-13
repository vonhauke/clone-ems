#include "monza/matrix.h"

#include <algorithm>
#include <cmath>

namespace monza {

namespace {
using R = RowSrc;
using C = ColDst;

// Layout 2: Synthi A/AKS (confirmed by photo) and VCS3 Mk2 (deduced, not photo-confirmed).
const MatrixLayout kSynthi = {
    "Synthi / VCS3 Mk2",
    {R::OutCh1, R::OutCh2, R::Osc1, R::Osc2, R::Osc3Square, R::Osc3Tri, R::Noise, R::In1,
     R::In2, R::Filter, R::Trapezoid, R::EnvSignal, R::Ring, R::Reverb, R::JoyX, R::JoyY},
    {C::Out1, C::Meter, C::Out2, C::EnvIn, C::RingA, C::RingB, C::ReverbIn, C::FilterIn,
     C::Osc1CV, C::Osc2CV, C::Osc3CV, C::DecayCV, C::ReverbMixCV, C::FilterCV,
     C::Out1LevelCV, C::Out2LevelCV},
    {"Out 1", "Out 2", "Osc 1", "Osc 2", "Osc 3 sq", "Osc 3 tri", "Noise", "In 1", "In 2",
     "Filter", "Trapezoid", "Env sig", "Ring", "Reverb", "Stick X", "Stick Y"},
    {"Out 1", "Meter", "Out 2", "Env in", "Ring A", "Ring B", "Rev in", "Filt in", "Osc1 f",
     "Osc2 f", "Osc3 f", "Decay", "Rev mix", "Filt f", "Out1 lev", "Out2 lev"}};

// Layout 1: VCS3 Mk1 ("Putney" photos, Cloney). Rows 1-4 and columns A-C differ.
const MatrixLayout kMk1 = {
    "VCS3 Mk1",
    {R::Osc1Sine, R::Osc1Ramp, R::Osc2Square, R::Osc2Tri, R::Osc3Square, R::Osc3Tri, R::Noise,
     R::In1, R::In2, R::Filter, R::Trapezoid, R::EnvSignal, R::Ring, R::Reverb, R::JoyX,
     R::JoyY},
    {C::Meter, C::Out1, C::Out2, C::EnvIn, C::RingA, C::RingB, C::ReverbIn, C::FilterIn,
     C::Osc1CV, C::Osc2CV, C::Osc3CV, C::DecayCV, C::ReverbMixCV, C::FilterCV,
     C::Out1LevelCV, C::Out2LevelCV},
    {"Osc1 sin", "Osc1 saw", "Osc2 sq", "Osc2 tri", "Osc 3 sq", "Osc 3 tri", "Noise", "In 1",
     "In 2", "Filter", "Trapezoid", "Env sig", "Ring", "Reverb", "Stick X", "Stick Y"},
    {"Meter", "Out 1", "Out 2", "Env in", "Ring A", "Ring B", "Rev in", "Filt in", "Osc1 f",
     "Osc2 f", "Osc3 f", "Decay", "Rev mix", "Filt f", "Out1 lev", "Out2 lev"}};

constexpr int N = kMatrixSize;
}  // namespace

const MatrixLayout& matrixLayout(LayoutId id) { return id == LayoutId::Mk1 ? kMk1 : kSynthi; }

int rowOf(const MatrixLayout& l, RowSrc s) {
  for (int r = 0; r < N; ++r) if (l.rows[r] == s) return r;
  return -1;
}
int colOf(const MatrixLayout& l, ColDst d) {
  for (int c = 0; c < N; ++c) if (l.cols[c] == d) return c;
  return -1;
}

PinMatrix::PinMatrix() {
  for (int i = 0; i < N; ++i) { rs_[i] = 300.0; rin_[i] = 10000.0; }
}

void PinMatrix::setPin(int r, int c, PinType t) {
  if (r < 0 || r >= N || c < 0 || c >= N || pins_[r][c] == t) return;
  pins_[r][c] = t;
  dirty_ = true;
}

void PinMatrix::clearPins() {
  for (auto& row : pins_) for (auto& p : row) p = PinType::None;
  dirty_ = true;
}

bool PinMatrix::rowHasPin(int r) const {
  for (int c = 0; c < N; ++c) if (pins_[r][c] != PinType::None) return true;
  return false;
}

void PinMatrix::setSourceResistance(int r, double ohms) {
  ohms = std::max(ohms, 1.0);
  if (std::abs(ohms - rs_[r]) <= 1e-4 * rs_[r]) return;
  rs_[r] = ohms;
  if (rowHasPin(r)) dirty_ = true;
}

void PinMatrix::setInputResistance(int c, double ohms) {
  rin_[c] = std::max(ohms, 1.0);
  dirty_ = true;
}

void PinMatrix::setPinValues(const PinValues& v) { values_ = v; dirty_ = true; }

void PinMatrix::setTolerance(const Tolerance& t) {
  if (t.seed() == tol_.seed() && t.amount() == tol_.amount()) return;
  tol_ = t;
  dirty_ = true;
}

double PinMatrix::pinResistance(int r, int c) const {
  const PinType t = pins_[r][c];
  const uint64_t key = tolkey::kPin + static_cast<uint64_t>(t) * 256 + r * 16 + c;
  switch (t) {
    case PinType::White: return values_.white * tol_.scale(key, values_.whiteTol);
    case PinType::Red: return values_.red * tol_.scale(key, values_.redTol);
    case PinType::Green: return values_.green * tol_.scale(key, values_.greenTol);
    default: return 0.0;
  }
}

// Nodal analysis. Row node r: (vr - E_r)/Rs_r + sum_c Gp_rc (vr - vc) = 0.
// Column node c: vc/Rin_c + sum_r Gp_rc (vc - vr) = 0.
// Eliminating the row nodes leaves a 16 x 16 symmetric system A vc = B E.
void PinMatrix::solve(double out[N][N]) const {
  double gp[N][N]{};
  double gs[N], d[N];
  for (int r = 0; r < N; ++r) {
    gs[r] = 1.0 / rs_[r];
    d[r] = gs[r];
    for (int c = 0; c < N; ++c) {
      if (pins_[r][c] != PinType::None) gp[r][c] = 1.0 / pinResistance(r, c);
      d[r] += gp[r][c];
    }
  }
  double a[N][N], b[N][N];
  for (int c = 0; c < N; ++c) {
    for (int k = 0; k < N; ++k) {
      double s = 0.0;
      for (int r = 0; r < N; ++r) s += gp[r][c] * gp[r][k] / d[r];
      a[c][k] = -s;
    }
    double colSum = 1.0 / rin_[c];
    for (int r = 0; r < N; ++r) colSum += gp[r][c];
    a[c][c] += colSum;
    for (int r = 0; r < N; ++r) b[c][r] = gp[r][c] * gs[r] / d[r];
  }
  // Gaussian elimination with partial pivoting, 16 right-hand sides.
  for (int i = 0; i < N; ++i) {
    int p = i;
    for (int k = i + 1; k < N; ++k) if (std::abs(a[k][i]) > std::abs(a[p][i])) p = k;
    if (p != i) {
      for (int j = 0; j < N; ++j) { std::swap(a[i][j], a[p][j]); std::swap(b[i][j], b[p][j]); }
    }
    for (int k = i + 1; k < N; ++k) {
      const double f = a[k][i] / a[i][i];
      if (f == 0.0) continue;
      for (int j = i; j < N; ++j) a[k][j] -= f * a[i][j];
      for (int j = 0; j < N; ++j) b[k][j] -= f * b[i][j];
    }
  }
  for (int i = N - 1; i >= 0; --i) {
    for (int j = 0; j < N; ++j) {
      double s = b[i][j];
      for (int k = i + 1; k < N; ++k) s -= a[i][k] * out[k][j];
      out[i][j] = s / a[i][i];
    }
  }
  for (int c = 0; c < N; ++c)
    for (int r = 0; r < N; ++r)
      if (std::abs(out[c][r]) < 1e-12) out[c][r] = 0.0;
}

void PinMatrix::rebuildActive() {
  nActiveRows_ = nActiveCols_ = 0;
  for (int r = 0; r < N; ++r) {
    bool any = false;
    for (int c = 0; c < N && !any; ++c) any = target_[c][r] != 0.0 || cur_[c][r] != 0.0f;
    if (any) activeRows_[nActiveRows_++] = r;
  }
  for (int c = 0; c < N; ++c) {
    bool any = false;
    for (int r = 0; r < N && !any; ++r) any = target_[c][r] != 0.0 || cur_[c][r] != 0.0f;
    if (any) activeCols_[nActiveCols_++] = c;
  }
}

void PinMatrix::solveNow() {
  solve(target_);
  for (int c = 0; c < N; ++c)
    for (int r = 0; r < N; ++r) { cur_[c][r] = static_cast<float>(target_[c][r]); inc_[c][r] = 0.0f; }
  rampLeft_ = 0;
  dirty_ = false;
  rebuildActive();
}

void PinMatrix::beginBlock(int nSamples) {
  if (!dirty_) return;
  solve(target_);
  dirty_ = false;
  if (nSamples <= 0) { solveNow(); return; }
  for (int c = 0; c < N; ++c)
    for (int r = 0; r < N; ++r)
      inc_[c][r] = static_cast<float>((target_[c][r] - cur_[c][r]) / nSamples);
  rampLeft_ = nSamples;
  rebuildActive();
}

void PinMatrix::process(const float* vth, float* vcol) {
  for (int c = 0; c < N; ++c) vcol[c] = 0.0f;
  for (int i = 0; i < nActiveCols_; ++i) {
    const int c = activeCols_[i];
    float acc = 0.0f;
    for (int j = 0; j < nActiveRows_; ++j) {
      const int r = activeRows_[j];
      acc += cur_[c][r] * vth[r];
    }
    vcol[c] = acc;
  }
  if (rampLeft_ > 0) {
    if (--rampLeft_ == 0) {
      for (int c = 0; c < N; ++c)
        for (int r = 0; r < N; ++r) cur_[c][r] = static_cast<float>(target_[c][r]);
      rebuildActive();
    } else {
      for (int i = 0; i < nActiveCols_; ++i)
        for (int j = 0; j < nActiveRows_; ++j)
          cur_[activeCols_[i]][activeRows_[j]] += inc_[activeCols_[i]][activeRows_[j]];
    }
  }
}

}  // namespace monza
