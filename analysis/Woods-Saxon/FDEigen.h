/****************************************************************
  Finite-difference (matrix) eigenvalue solver for the 1-D radial
  Schrodinger equation

     -u''(r)/F + Veff(r) u(r) = E u(r),   u(0) = 0,  u(Rbox) = 0

  F is a constant (e.g. 2 mu / hbar^2). Veff(r) is supplied by the
  derived class (override Veff), the same way RK4.h asks for G().

  Grid        : r_i = i h, i = 0..N, N = Rbox/h. The 3-point second
                difference gives a symmetric tridiagonal H (rows 1..N-1):
                diag 2c + Veff(r_i), off-diag -c, c = 1/(F h^2).
  Eigenvalues : Sturm sequence. The number of negative pivots of (H - E)
                equals the number of eigenvalues below E, which is also
                the node count of the n-th eigenvector. Level n is found
                by bisection on that count: no energy scan, no missed
                level, node label exact.
  Accuracy    : solved on h and h/2, Richardson E = (4 E_{h/2} - E_h)/3,
                error O(h^4). err = |E_{h/2} - E_h|/3 (error of the h/2
                value, a loose upper bound for the extrapolated E).
  Eigenvector : outward / inward recurrence of the same FD equation at
                the FD eigenvalue, joined at the outer turning point (both
                directions stable), normalized int u^2 dr = 1.
  Box size    : for levels below the asymptotic value Vasym, the box is
                enlarged until Rbox >= rTailRef + nDecay/kappa,
                kappa = sqrt(F (Vasym - E)), so the Dirichlet wall does not
                disturb the tail (contamination ~ exp(-nDecay)).

  Usage:
    class MyPot : public FDEigen {
      double Veff(double r) override { ... }
    };
    MyPot p;  p.SetFactor(F);  p.SetStep(0.1);
    vector<FDEigen::Level> lv;  p.Solve(lv);       /// all levels below Vasym

  Ryan Tang, 2026-12 (split from WSMatrix.h)
*****************************************************************/

#ifndef FD_EIGEN_H
#define FD_EIGEN_H

#include <cmath>
#include <vector>
#include <algorithm>

class FDEigen {

public:

  struct Level {
    int    n;          /// level index = number of nodes (r > 0)
    double E;          /// Richardson-extrapolated eigenvalue
    double err;        /// |E_h2 - E_h|/3
    double Eh, Eh2;    /// FD eigenvalues on h and h/2
    double rms;        /// sqrt(<r^2>), Richardson-extrapolated
    double Rbox;       /// box radius used
    std::vector<double> uh, uh2;  /// eigenvectors on h and h/2: u[i] at r = i*h (or i*h/2), int u^2 dr = 1
  };

  FDEigen(){
    F_ = 1.0;
    h_ = 0.1;
    rBoxMin_ = 40;
    rBoxCap_ = 1000;
    rTailRef_ = 0;
    nDecay_ = 12;
    Vasym_ = 0;
  }
  virtual ~FDEigen(){}

  void SetFactor(double F)        { F_ = F; }        /// -u''/F + Veff u = E u
  void SetStep(double h)          { h_ = h; }        /// coarse step; the fine grid is h/2
  void SetBoxRadius(double R)     { rBoxMin_ = R; }  /// minimum box radius [default 40]
  void SetBoxRadiusCap(double R)  { rBoxCap_ = R; }  /// maximum box radius [default 1000]
  void SetTailReference(double r, double nDecay = 12){ rTailRef_ = r; nDecay_ = nDecay; }
  void SetAsymptote(double V)     { Vasym_ = V; }    /// Veff(r -> inf) [default 0]

  double GetFactor() const { return F_; }
  double GetStep()   const { return h_; }
  double GetBoxRadius() const { return rBoxMin_; }

  /// all eigenvalues below Vasym, sorted by n. Returns the number of levels.
  int Solve(std::vector<Level> &out);

  /// regular solution of the same FD equation at a fixed E (no eigenvalue condition),
  /// e.g. a scattering state for E > Vasym:  u[0] = 0, u[1] = 1,
  /// u[i+1] = 2u_i - u_{i-1} + F h^2 (Veff_i - E) u_i,  i = 0..Nb.  Overall scale arbitrary.
  void Integrate(double E, double h, int Nb, std::vector<double> &u);

  /// number of eigenvalues below E of H built from V[0..Nb] (rows 1..Nb-1), c = 1/(F h^2)
  static int SturmCount(const std::vector<double> &V, double c, int Nb, double E);
  /// n-th eigenvalue by bisection in (lo, hi)
  static double Bisect(const std::vector<double> &V, double c, int Nb, int n, double lo, double hi, double tol = 1e-12);
  /// eigenvector at FD eigenvalue E: u[0..Nb], u[0] = u[Nb] = 0, int u^2 dr = 1, u > 0 near r = 0
  static void EigenVector(const std::vector<double> &V, double F, double h, int Nb, double E, std::vector<double> &u);

protected:

  /// effective potential (including centrifugal term), r > 0
  virtual double Veff(double r) = 0;

  /// V[i] = Veff(i*h), i = 1..Nb  (V[0] unused)
  void BuildVeff(double h, int Nb, std::vector<double> &V){
    V.assign(Nb+1, 0.0);
    for( int i = 1; i <= Nb; i++ ) V[i] = Veff(i*h);
  }

private:
  double F_, h_;
  double rBoxMin_, rBoxCap_;
  double rTailRef_, nDecay_;
  double Vasym_;
};


int FDEigen::SturmCount(const std::vector<double> &V, double c, int Nb, double E){
  int count = 0;
  double q = 2*c + V[1] - E;
  if( q < 0 ) count++;
  for( int i = 2; i <= Nb-1; i++ ){
    if( q == 0 ) q = 1e-300;
    q = 2*c + V[i] - E - c*c/q;
    if( q < 0 ) count++;
  }
  return count;
}

double FDEigen::Bisect(const std::vector<double> &V, double c, int Nb, int n, double lo, double hi, double tol){
  for( int it = 0; it < 200 && hi - lo > tol; it++ ){
    double mid = 0.5*(lo+hi);
    if( SturmCount(V, c, Nb, mid) <= n ) lo = mid; else hi = mid;
  }
  return 0.5*(lo+hi);
}

void FDEigen::EigenVector(const std::vector<double> &V, double F, double h, int Nb, double E, std::vector<double> &u){
  /// FD row i: u_{i+1} = 2u_i - u_{i-1} + F h^2 (V_i - E) u_i
  const double Fh2 = F*h*h;

  /// matching index: outer turning point (last i with V_i < E)
  int m = 1;
  for( int i = Nb-1; i >= 1; i-- ) if( V[i] < E ){ m = i; break; }
  if( m < 2 ) m = 2;
  if( m > Nb-2 ) m = Nb-2;

  /// outward 0..m+1
  std::vector<double> uo(Nb+1, 0.0);
  uo[0] = 0; uo[1] = 1;
  for( int i = 1; i <= m; i++ ){
    uo[i+1] = 2*uo[i] - uo[i-1] + Fh2*(V[i]-E)*uo[i];
    if( std::fabs(uo[i+1]) > 1e150 ) for( int k = 0; k <= i+1; k++ ) uo[k] *= 1e-150;
  }
  /// avoid matching on a node
  double umax = 0;
  for( int i = 0; i <= m; i++ ) umax = std::max(umax, std::fabs(uo[i]));
  while( m > 2 && std::fabs(uo[m]) < 1e-6*umax ) m--;

  /// inward Nb..m
  std::vector<double> ui(Nb+1, 0.0);
  ui[Nb] = 0; ui[Nb-1] = 1;
  for( int i = Nb-1; i > m; i-- ){
    ui[i-1] = 2*ui[i] - ui[i+1] + Fh2*(V[i]-E)*ui[i];
    if( std::fabs(ui[i-1]) > 1e150 ) for( int k = i-1; k <= Nb; k++ ) ui[k] *= 1e-150;
  }

  double s = uo[m]/ui[m];
  u.assign(Nb+1, 0.0);
  for( int i = 0; i <= m; i++ ) u[i] = uo[i];
  for( int i = m+1; i <= Nb; i++ ) u[i] = s*ui[i];

  double nrm = 0;
  for( int i = 1; i < Nb; i++ ) nrm += u[i]*u[i];
  nrm = std::sqrt(nrm*h);
  for( int i = 0; i <= Nb; i++ ) u[i] /= nrm;
}

void FDEigen::Integrate(double E, double h, int Nb, std::vector<double> &u){
  std::vector<double> V;
  BuildVeff(h, Nb, V);
  const double Fh2 = F_*h*h;
  u.assign(Nb+1, 0.0);
  if( Nb < 1 ) return;
  u[1] = 1;
  for( int i = 1; i < Nb; i++ ){
    u[i+1] = 2*u[i] - u[i-1] + Fh2*(V[i]-E)*u[i];
    if( std::fabs(u[i+1]) > 1e150 ) for( int k = 0; k <= i+1; k++ ) u[k] *= 1e-150;
  }
}

int FDEigen::Solve(std::vector<Level> &out){

  out.clear();
  const double hC = h_, hF = h_/2;
  const double cC = 1.0/(F_*hC*hC), cF = 1.0/(F_*hF*hF);

  double R = std::max(rBoxMin_, rTailRef_ + 5.0);
  int NC = 0, NF = 0, nb = 0;
  std::vector<double> VC, VF, Ec, Ef;

  for( int iter = 0; iter < 8; iter++ ){
    NC = (int)std::ceil(R/hC);
    R  = NC*hC;
    NF = 2*NC;
    BuildVeff(hC, NC, VC);
    BuildVeff(hF, NF, VF);

    nb = std::min(SturmCount(VC, cC, NC, Vasym_), SturmCount(VF, cF, NF, Vasym_));

    /// Gershgorin: every eigenvalue >= min Veff
    double Vmin = Vasym_;
    for( int i = 1; i <= NF; i++ ) Vmin = std::min(Vmin, VF[i]);
    for( int i = 1; i <= NC; i++ ) Vmin = std::min(Vmin, VC[i]);
    Vmin -= 1.0;

    Ec.assign(nb, 0); Ef.assign(nb, 0);
    double need = 0;
    for( int n = 0; n < nb; n++ ){
      Ec[n] = Bisect(VC, cC, NC, n, Vmin, Vasym_);
      Ef[n] = Bisect(VF, cF, NF, n, Vmin, Vasym_);
      double kap = std::sqrt(F_*std::max(Vasym_ - Ef[n], 1e-300));
      need = std::max(need, rTailRef_ + nDecay_/kap);
    }
    if( need <= R || R >= rBoxCap_ ) break;
    R = std::min(1.2*need, rBoxCap_);
  }

  for( int n = 0; n < nb; n++ ){
    Level s;
    s.n = n;
    s.Rbox = R;
    s.Eh = Ec[n];
    s.Eh2 = Ef[n];
    s.E   = (4*Ef[n] - Ec[n])/3.;
    s.err = std::fabs(Ef[n] - Ec[n])/3.;

    EigenVector(VC, F_, hC, NC, Ec[n], s.uh);
    EigenVector(VF, F_, hF, NF, Ef[n], s.uh2);

    double msC = 0, msF = 0;
    for( int i = 1; i < NC; i++ ){ double r = i*hC; msC += r*r*s.uh[i]*s.uh[i]; }
    for( int i = 1; i < NF; i++ ){ double r = i*hF; msF += r*r*s.uh2[i]*s.uh2[i]; }
    s.rms = std::sqrt( (4*msF*hF - msC*hC)/3. );  /// Richardson on <r^2>

    out.push_back(s);
  }
  return nb;
}

#endif
