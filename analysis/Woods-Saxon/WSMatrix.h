/****************************************************************
  Eigen-energies and wave functions for a Woods-Saxon potential
  with spin-orbit and Coulomb, by the matrix (finite-difference) method.

  Radial equation, u(r) = r R(r), F = 2 mu / hbar^2:
     -u''/F + Veff(r) u = E u,   u(0) = 0,  u(Rbox) = 0
  The eigenvalue problem is solved by the generic FDEigen class (FDEigen.h):
  Sturm-sequence bisection, h and h/2 with Richardson extrapolation,
  box enlarged per (L,J) so that Rbox >= rCut + 12/kappa. This class
  supplies Veff(r) and does the physics on top of the eigenvectors.

  ANC         : u(r) = (ANC/kappa) W_{-eta,L+1/2}(2 kappa r) for r >= rCut,
                i.e. ANC is the coefficient of W/(kappa r) in u/r (same
                definition as Raphael/boundState.py). Evaluated at
                rCut = r0 (A^{1/3} + Aa^{1/3}) + 5 a0, Richardson-extrapolated
                over h, h/2. ANCspread = max relative deviation of ANC(r) over
                [rCut, rCut+4 fm]: a check that the tail is Whittaker.
                Neutrons use the same formula with eta = 0.
  Whittaker W : Numerov integration of the bound Coulomb equation inward from
                large r, started from the asymptotic series (inward is the
                growing direction, so it is stable).

  API compatible with the RK4 version (WS.h): same setters, CalWSEnergies()
  signature and output vectors. uTorr, eTorr, maxLoop, dKE are ignored.

  Original RK4 version: Ryan Tang 2019-1-31. Matrix version 2026-12.
*****************************************************************/

#ifndef WS_MATRIX_H
#define WS_MATRIX_H

#include <stdio.h>
#include <string>
#include <stdlib.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include "../Cleopatra/constant.h"
#include "FDEigen.h"

using namespace std;

class WoodsSaxon : public FDEigen {

public:
  WoodsSaxon();
  ~WoodsSaxon(){}

  ///=== output (sorted by energy)
  vector<double> energy;
  vector<int>    Lvalue;
  vector<double> Jvalue;
  vector<string> orbString;
  vector<double> errorE;
  vector<double> UatMaxdist;      /// kept for compatibility, always 0
  vector<double> UatMaxdistratio; /// kept for compatibility, always 0
  vector<int>    nodeValue;       /// number of nodes (r > 0)
  vector<double> rmsValue;        /// sqrt(<r^2>) [fm]
  vector<double> kapvalue;        /// kappa = sqrt(2 mu |E|)/hbarc [fm^-1]
  vector<double> etavalue;        /// Sommerfeld parameter (0 for neutron)
  vector<double> ANCvalue;        /// coefficient of W/(kappa r) in u/r [fm^-1/2]
  vector<double> ANCspread;       /// max |ANC(r)/ANC(rCut) - 1| over [rCut, rCut+4 fm]
  vector<double> RboxValue;       /// box radius used for the state [fm]
  vector<vector<double>> wfU;     /// u(r_i), r_i = i*hFine, int u^2 dr = 1
  double hFine;                   /// grid step of wfU

  ///=== output grid (used by CalWaveFunction / SaveWaveFunction), also sets the solver step h = dr.
  ///    The solver box is at least max(SetBoxRadius [40 fm], rStart + nStep*dr), see FDEigen.
  double rStart; /// in fm
  double dr;     /// in fm
  int nStep;
  vector<double> sol; /// u(r) on the output grid of the last CalWaveFunction()

  void SetRange(double xStart, double xEnd, int Step){ rStart = xStart; nStep = Step; dr = (xEnd - xStart)/Step; }
  void SetRange2(double xStart, double dx, int Step){ rStart = xStart; nStep = Step; dr = dx; }
  void SetBoundaryCondition(double, double){} /// not needed by the matrix method
  int    GetNStep()  { return nStep; }
  double GetrStart() { return rStart; }
  double Getdr()     { return dr; }
  vector<double> GetSolution() { return sol; }

  //===== Normal declaration
  void SetNucleus(float A, float Z);
  void SetA(float A);
  void SetAa(float Aa) { this->Aa = Aa; }  /// projectile mass number for rCut
  void SetZ(float Z);
  void IsNeutron(){ this->mu = mn * A / (A+1); isNeutron = true;}
  void IsProton() { this->mu = mp * A / (A+1); isNeutron = false;}
  void SetWSPars(double V0, double r0, double a0, double VSO, double rSO, double aSO, double rc);

  void SetEnergy(double en) { this->T = en; }
  void SetAngularMomentum( int L, double J ) { this->L = L; this->J = J; }

  int CalWSEnergies(bool useBarrier , int maxL , double uTorr, double eTorr , int maxLoop, double dKE , bool debug );

  //====== indivuial parameter
  void SetV0(double v0) { this->V0 = v0 ;}
  void Setr0(double r0) { this->r0 = r0 ; this->R0  = r0  * pow(A, 1./3);}
  void SetR0(double R0) { this->R0 = R0 ; this->r0  = R0  / pow(A, 1./3);}
  void Seta0(double a0) { this->a0 = a0 ;}

  void SetVSO(double vso) { this->VSO = vso ;}
  void SetrSO(double rso) { this->rSO = rso ; this->RSO  = rSO  * pow(A, 1./3);}
  void SetRSO(double Rso) { this->RSO = Rso ; this->rSO  = RSO  / pow(A, 1./3); }
  void SetaSO(double aso) { this->aSO = aso ;}

  void Setrc(double rc) { this->rc = rc ; this->Rc  = rc  * pow(A, 1./3);}
  void SetRc(double Rc) { this->Rc = Rc ; this->rc  = Rc  / pow(A, 1./3);}

  void SetMass(double mass){ this->mu = mass; }

  //======== Get parameter
  double GetV0() { return V0; }
  double GetR0() { return R0; }
  double Getr0() { return r0; }
  double Geta0() { return a0; }

  double GetVSO() { return VSO; }
  double GetRSO() { return RSO; }
  double GetrSO() { return rSO; }
  double GetaSO() { return aSO; }

  double GetRc() { return Rc; }
  double Getrc() { return rc; }

  double GetMass() { return mu;}
  float  GetZ()    { return Z; }
  float  GetN()    { return N; }
  float  GetA()    { return A; }
  //======= other calculations
  void CalRadius();
  void CalN();

  double CoulombBarrier(int L);
  double FreeWaveNumber(double Energy);

  double RMSRadius(double * radialWF);
  vector<double> CalMomentumWF(double * radialWF, int L);

  void ClearVector();

  void PrintWSParas();
  void PrintEnergyLevels();
  void PrintWaveFunction();

  double UAt(int ID, double r); /// u(r) of state ID (linear interpolation of wfU)
  vector<double> CalWaveFunction(int ID, double scale = 1, double offsetY = 0); /// R(r) = u/r on the output grid

  void SaveWaveFunction(string saveFileName);
  void SavePotential(string saveFileName);

  /// W_{-eta,L+1/2}(2 kap r_i), r_i = i*h, for i = iMin..iMax (standard normalization,
  /// W -> e^{-z/2} z^{-eta}). Returns false if the asymptotic start was not reached.
  static bool WhittakerOnGrid(double kap, double eta, int L, double h, int iMin, int iMax, vector<double> &W);

private:

  float A, Z, N; /// mass number, charge, neutron number
  float Aa;      /// projectile mass number (rCut = r0(A^{1/3}+Aa^{1/3})+5a0)
  double mu;     /// reduced mass

  /// energy in MeV, distance in fm
  double V0, R0, a0, r0;
  double VSO, RSO, aSO, rSO;
  double Rc, rc;
  int L;
  double J;
  double T;
  double LS;  /// <l.s>

  bool isNeutron;

  double SphericalBessel(double x, int L );

  double RCut(){ return r0*(pow(A,1.0/3.0) + pow(Aa,1.0/3.0)) + 5.0*a0; }
  double Eta(double kap){ return isNeutron ? 0.0 : Z*ee*mu/(hbarc*hbarc*kap); }

  //============= Potential (spin-orbit term uses the current LS)
  double Pot(double r){
    double WSCentral = V0/(1+exp((r-R0)/a0));
    /// spin-orbit: -LS*VSO * e^x/(1+e^x)^2 /(aSO r), x=(r-RSO)/aSO.
    /// e^x/(1+e^x)^2 is even in x -> use e^{-|x|} (no overflow at large r)
    double SO = 0;
    if( VSO != 0 && LS != 0 ){
      double ex = exp(-fabs((r-RSO)/aSO));
      SO = - LS * VSO * ex / pow(1+ex, 2) / aSO / r ;
    }
    double Vc = 0;
    if( !isNeutron ){
      if( r > Rc ){
        Vc = Z * ee / r;
      }else{
        Vc = Z * ee * (3*Rc*Rc - r*r)/(2*Rc*Rc*Rc);
      }
    }
    return WSCentral + SO + Vc;
  }

  //============= effective potential for FDEigen (current L, LS)
  double Veff(double r) override {
    return Pot(r) + L*(L+1)/(GetFactor()*r*r);
  }

  /// ANC = kappa u(r)/W(r) at r = iCut*h, and over a window; returns false on failure
  bool CalANC(const vector<double> &u, double h, int Nb, double Efd, int Lq, int iCut, int iEnd, vector<double> &anc);

};


WoodsSaxon::WoodsSaxon(){

  A = 16;
  Aa = 1;
  N =  8;
  Z =  8;

  V0 = -47;
  r0 =  1.25;
  a0 =  0.67;

  VSO = -47;
  rSO =  1.25;
  aSO =  0.67;

  rc = 1.25;

  R0  = r0  * pow(A, 1./3);
  RSO = rSO * pow(A, 1./3);
  Rc  = rc  * pow(A, 1./3);

  L = 0;
  J = 1./2;

  T = -4;
  LS = 0;

  mu = mn * A / (A+1);
  isNeutron = true;

  rStart = 0.0001;
  dr = 0.1;
  nStep = 200;
  hFine = dr/2;

  sol.clear();
}

void WoodsSaxon::SetNucleus(float A, float Z){
  this->A = A;
  this->Z = Z;
  this->N = A-Z;
}

void WoodsSaxon::SetA(float A){ this->A = A; }
void WoodsSaxon::SetZ(float Z){ this->Z = Z; }
void WoodsSaxon::CalN(){ this->N = this->A-this->Z; }

void WoodsSaxon::SetWSPars(double V0, double r0, double a0, double VSO, double rSO, double aSO, double rc = 0){
  this->V0 = V0;
  this->r0 = r0;
  this->a0 = a0;

  this->VSO = VSO;
  this->rSO = rSO;
  this->aSO = aSO;

  this->rc = rc;

  CalRadius();
}

void WoodsSaxon::CalRadius(){
  this->R0  = r0  * pow(A, 1./3.);
  this->RSO = rSO * pow(A, 1./3.);
  this->Rc  = rc  * pow(A, 1./3.);
}

void WoodsSaxon::ClearVector(){
  energy.clear();
  Lvalue.clear();
  Jvalue.clear();
  orbString.clear();
  errorE.clear();
  UatMaxdist.clear();
  UatMaxdistratio.clear();
  nodeValue.clear();
  rmsValue.clear();
  kapvalue.clear();
  etavalue.clear();
  ANCvalue.clear();
  ANCspread.clear();
  RboxValue.clear();
  wfU.clear();
  sol.clear();
}

//==================== Whittaker W_{-eta, L+1/2}(2 kap r)
/// asymptotic series W ~ e^{-z/2} z^{-eta} sum_n (L+1+eta)_n (eta-L)_n / (n! (-z)^n)  (DLMF 13.19.3)
static bool WhittakerAsymLog(double eta, int L, double z, double &logW){
  double sum = 1, term = 1, prev = 1e300;
  for( int n = 1; n < 400; n++ ){
    term *= (L + n + eta)*(eta - L + n - 1)/(n*(-z));
    sum += term;
    if( fabs(term) < 1e-16*fabs(sum) ){
      if( sum <= 0 ) return false;
      logW = -z/2 - eta*log(z) + log(sum);
      return true;
    }
    if( fabs(term) > prev ) return false;  /// divergent part reached before convergence
    prev = fabs(term);
  }
  return false;
}

bool WoodsSaxon::WhittakerOnGrid(double kap, double eta, int L, double h, int iMin, int iMax, vector<double> &W){
  W.assign(iMax - iMin + 1, 0.0);
  if( kap <= 0 || iMin < 1 || iMax < iMin ) return false;

  /// start index M: asymptotic series converged at r_{M-1} and r_M
  long M = iMax + 2;
  double lw1 = 0, lw0 = 0;
  while( true ){
    if( WhittakerAsymLog(eta, L, 2*kap*(M-1)*h, lw1) && WhittakerAsymLog(eta, L, 2*kap*M*h, lw0) ) break;
    M = max(M + 10, (long)(M*1.3));
    if( M > 20000000 ) return false;
  }

  /// Numerov for u'' = Q u, Q = kap^2 + 2 eta kap / r + L(L+1)/r^2, f = 1 - h^2 Q /12
  ///   f_{i-1} u_{i-1} = (12 - 10 f_i) u_i - f_{i+1} u_{i+1}
  auto f = [&](long i){ double r = i*h; return 1.0 - h*h*(kap*kap + 2*eta*kap/r + L*(L+1)/(r*r))/12.0; };

  double logScale = lw0;     /// W_i = w_i * exp(logScale)
  double wp = 1.0;           /// w_{i+1}
  double w  = exp(lw1 - lw0);/// w_i, i = M-1
  double fp = f(M), fi = f(M-1);
  for( long i = M-1; i >= iMin; i-- ){
    if( i <= iMax ) W[i - iMin] = w*exp(logScale);
    if( i == iMin ) break;
    double fm = f(i-1);
    double wm = ((12 - 10*fi)*w - fp*wp)/fm;
    wp = w; w = wm; fp = fi; fi = fm;
    if( fabs(w) > 1e100 ){ w *= 1e-100; wp *= 1e-100; logScale += 100*log(10.0); }
  }
  return true;
}

bool WoodsSaxon::CalANC(const vector<double> &u, double h, int Nb, double Efd, int Lq, int iCut, int iEnd, vector<double> &anc){
  anc.clear();
  if( Efd >= 0 || iCut < 1 || iEnd > Nb-1 || iEnd < iCut ) return false;
  double kap = sqrt(2.0*mu*(-Efd))/hbarc;
  vector<double> W;
  if( !WhittakerOnGrid(kap, Eta(kap), Lq, h, iCut, iEnd, W) ) return false;
  for( int i = iCut; i <= iEnd; i++ ){
    double w = W[i-iCut];
    if( !(fabs(w) > 1e-300) || !isfinite(w) ) return false;
    anc.push_back(kap*u[i]/w);
  }
  return true;
}

//================  the potential parameters are global values
int WoodsSaxon::CalWSEnergies(bool useBarrier = false, int maxL = 7, double uTorr = 500, double eTorr = 1e-6, int maxLoop = 100, double dKE = 0.2, bool debug = false){

  (void)uTorr; (void)eTorr; (void)maxLoop; (void)dKE;  /// not used by the matrix method

  ClearVector();

  const double hC = dr;
  hFine = dr/2;
  const double rCut = RCut();
  const char * orbLetter = "spdfghijklmnoqrtu";  /// same letters as the RK4 version (L=7 -> j); data files match on these

  /// solver setup: -u''/F + Veff u = E u, box >= max(user box, output range), tail ref = rCut
  const double rBoxUser = GetBoxRadius();
  SetFactor(2*mu/(hbarc*hbarc));
  SetStep(hC);
  SetAsymptote(0.0);
  SetTailReference(rCut, 12.0);
  SetBoxRadius(max(rBoxUser, rStart + nStep*dr));

  if( debug ) printf("max-L : %d, h : %.4f fm, rCut : %.3f fm, Rbox >= %.1f fm\n", maxL, hC, rCut, GetBoxRadius());

  struct Level { double E, err, kap, eta, anc, spread, rms, Rbox; int L, n; double J; vector<double> u; };
  vector<Level> lv;

  for( int Lq = 0 ; Lq <= maxL; Lq++ ){
    for( double Jq = Lq + 0.5 ;  Jq >= fabs(Lq - 0.5) ; Jq = Jq - 1. ){

      if( VSO == 0. &&  Jq < Lq + 0.5 ) continue;

      SetAngularMomentum(Lq, Jq);
      LS = (Jq*(Jq+1) - Lq*(Lq+1) - 0.75)/2.;

      vector<FDEigen::Level> fd;
      Solve(fd);

      for( FDEigen::Level &q : fd ){
        Level s;
        s.L = Lq; s.J = Jq; s.n = q.n; s.Rbox = q.Rbox;
        s.E   = q.E;
        s.err = q.err;
        s.rms = q.rms;
        s.kap = s.E < 0 ? sqrt(2*mu*(-s.E))/hbarc : 0;
        s.eta = s.kap > 0 ? Eta(s.kap) : 0;
        s.u.swap(q.uh2);

        /// ANC on both grids at the same radii (coarse i <-> fine 2i), then Richardson
        const int NC = (int)q.uh.size() - 1;
        const int NF = (int)s.u.size() - 1;
        s.anc = 0; s.spread = -1;
        int iCutC = (int)ceil(rCut/hC);
        int iEndC = min(iCutC + (int)round(4.0/hC), (int)floor((q.Rbox - 6.0/max(s.kap,1e-6))/hC));
        if( iEndC < iCutC ) iEndC = iCutC;
        if( iEndC > NC-1 ) iEndC = NC-1;
        vector<double> ancC, ancF;
        bool okC = CalANC(q.uh, hC, NC, q.Eh, Lq, iCutC, iEndC, ancC);
        bool okF = CalANC(s.u, hFine, NF, q.Eh2, Lq, 2*iCutC, 2*iEndC, ancF);
        if( okC && okF ){
          vector<double> anc;
          for( int k = 0; k <= iEndC - iCutC; k++ ) anc.push_back((4*ancF[2*k] - ancC[k])/3.);
          s.anc = anc[0];
          s.spread = 0;
          for( size_t k = 1; k < anc.size(); k++ ) s.spread = max(s.spread, fabs(anc[k]/anc[0] - 1));
        }
        if( debug ) printf("   %d%c%d/2 : E = %12.6f (h: %.6f, h/2: %.6f), Rbox %.1f, ANC %.5e (spread %.1e)\n",
                           q.n, orbLetter[min(Lq,16)], (int)(2*Jq), s.E, q.Eh, q.Eh2, q.Rbox, s.anc, s.spread);
        lv.push_back(s);
      }
    } /// end of J-loop
  } /// end of L-loop

  SetBoxRadius(rBoxUser);

  ///================== sort by energy
  vector<int> idx(lv.size());
  for( size_t i = 0; i < idx.size(); i++ ) idx[i] = i;
  stable_sort(idx.begin(), idx.end(), [&](int a, int b){ return lv[a].E < lv[b].E; });

  for( size_t k = 0; k < idx.size(); k++ ){
    Level &s = lv[idx[k]];
    char buffer[100];
    snprintf(buffer, sizeof(buffer), "%d%c%d/2", s.n, orbLetter[min(s.L,16)], (int)round(2*s.J));

    double Eout = s.E;
    if( useBarrier ){
      SetAngularMomentum(s.L, s.J);
      LS = (s.J*(s.J+1) - s.L*(s.L+1) - 0.75)/2.;
      Eout -= CoulombBarrier(s.L);
    }

    energy.push_back(Eout);
    Lvalue.push_back(s.L);
    Jvalue.push_back(s.J);
    orbString.push_back(buffer);
    errorE.push_back(s.err);
    UatMaxdist.push_back(0);
    UatMaxdistratio.push_back(0);
    nodeValue.push_back(s.n);
    rmsValue.push_back(s.rms);
    kapvalue.push_back(s.kap);
    etavalue.push_back(s.eta);
    ANCvalue.push_back(s.anc);
    ANCspread.push_back(s.spread);
    RboxValue.push_back(s.Rbox);
    wfU.push_back(s.u);
  }

  return 0;
}


double WoodsSaxon::FreeWaveNumber(double Energy){
  if( Energy < 0 ) return -404;
  return sqrt(2*mn*Energy)/hbarc;
}

double WoodsSaxon::CoulombBarrier(int L){

  if( L == 0 ) return 0;

  ///finding the zero crossing point of derivative
  double step = 0.1;
  double rMax = R0;
  double t1 = 100, t2 = -1000;
  bool isFound = false;
  for( float r = R0; r < 20 * R0; r += step ) {
    t1 = Pot(r) + pow( hbarc, 2) * L *(L + 1.) / pow(r,2) / 2 / mu;
    if( t1 > t2 ) t2 = t1;
    if( t1 < t2 ) {
      rMax = r;
      isFound = true;
      break;
    }
  }

  double barrier = 0;
  if( isFound ) {
    barrier = Pot(rMax) + pow( hbarc, 2) * L *(L + 1.) / pow(rMax,2) / 2 / mu;
    if( barrier < 0 ) barrier = 0;
  }
  return  barrier;
}


void WoodsSaxon::PrintEnergyLevels(){
  printf("================ result (matrix method, h = %.4f fm, Richardson h/h2)\n", dr);
  /// err(E) = |E_h - E_h/2|/3: error of the h/2 value, a loose upper bound for the extrapolated E
  printf("  | %8s,  %12s | %12s | %9s | %7s | %13s | %9s\n", "orbital", "E [MeV]", "err(E) [keV]", "rms [fm]", "Rbox", "ANC [fm-1/2]", "ANCspread");
  for( int i = 0; i < (int) energy.size() ; i++){
    printf("%2d| %8s,  %12.6f | %12.4E | %9.4f | %7.1f | %13.5e | %9.1e\n", i, orbString[i].c_str(), energy[i], errorE[i]*1000.,
           rmsValue[i], RboxValue[i], ANCvalue[i], ANCspread[i]);
  }
  printf("  ANC: u(r) = ANC/kappa * W_{-eta,L+1/2}(2 kappa r) at rCut = %.3f fm, int u^2 dr = 1\n", RCut());
}

void WoodsSaxon::PrintWSParas(){
  printf("================ Woods-Saxon parameters \n");
  printf(" Reduced Mass : %f MeV/c2\n", mu);
  printf("  A: %4.0f, N: %4.0f, dr:%5.3f fm, nStep: %3d, range: %5.3f fm \n", A, N, dr, nStep, dr * nStep);
  printf("-------------------------------\n");
  printf(" V0: %8.4f MeV,  R0: %8.4f(%4.2f) fm,  a0: %8.4f fm \n", V0,   R0,  r0 , a0);
  printf("VSO: %8.4f MeV, RS0: %8.4f(%4.2f) fm, aS0: %8.4f fm \n", VSO,  RSO, rSO, aSO);
  printf("  Z: %8.0f,      Rc: %8.4f(%4.2f) fm\n", Z, Rc, rc);
  printf("================================\n");
}

void WoodsSaxon::PrintWaveFunction(){
  printf("=================== energy : %f MeV, L: %d, J: %.0f/2 \n", T, L, 2*J);
  for( int i = 0 ; i < (int)sol.size() ; i++){
    double r = rStart + i * dr;
    if( i%50 == 0 ) printf("%12.4f, %12.4f\n", r, sol[i]);
  }
}

double WoodsSaxon::UAt(int ID, double r){
  if( ID < 0 || ID >= (int)wfU.size() || r <= 0 ) return 0;
  const vector<double> &u = wfU[ID];
  double x = r/hFine;
  int i = (int)floor(x);
  if( i >= (int)u.size()-1 ) return 0;
  double t = x - i;
  return (1-t)*u[i] + t*u[i+1];
}

vector<double> WoodsSaxon::CalWaveFunction(int ID, double scale, double offsetY){

  vector<double> haha;
  if( ID < 0 || ID >= (int)orbString.size() ) return haha;

  SetEnergy(energy[ID]);
  SetAngularMomentum(Lvalue[ID], Jvalue[ID]);
  LS = (J*(J+1) - L*(L+1) - 0.75)/2.;

  sol.clear();
  for( int j = 0; j < nStep; j++ ){
    double r = rStart + j*dr;
    double u = UAt(ID, r);
    sol.push_back(u);
    haha.push_back( r > 0 ? u/r : 0 );
  }
  if( nStep > 1 ) haha[0] = (L == 0) ? haha[1] : 0;

  for( int j = 0; j < nStep; j++) haha[j] = scale*haha[j] + offsetY;
  return haha;
}

void WoodsSaxon::SaveWaveFunction(string saveFileName){

  printf("-----------------------------------------------\n");
  printf(" save radial functions in %s \n", saveFileName.c_str());

  FILE * paraOut = fopen (saveFileName.c_str(), "w");
  fprintf(paraOut, "#  V0: %6.2f MeV,  R0: %6.2f fm,  a0: %6.2f fm\n", V0,  R0, a0);
  fprintf(paraOut, "# VSO: %6.2f MeV, RSO: %6.2f fm, aSO: %6.2f fm\n", VSO, RSO, aSO);
  fprintf(paraOut, "#  dr: %5.3f fm, nStep: %3d \n", dr, nStep);
  fprintf(paraOut, "#==================================================================\n");

  int nOrbital = orbString.size();
  vector<vector<double>> rad(nOrbital);

  fprintf(paraOut,"#%7s, ", "r[fm]");
  for( int i = 0; i < nOrbital; i++){
    rad[i] = CalWaveFunction(i, 1, 0);  /// R(r) = u/r, int u^2 dr = 1
    fprintf(paraOut, "%6s(%7.3f), ", orbString[i].c_str(), energy[i]);
  }
  fprintf(paraOut,"%8s, ", "k[MeV/c]");
  fprintf(paraOut, "\n");

  ///-------- Calculate wave function in momentum space
  vector<vector<double>> wfK;
  for(  int i = 0 ; i < nOrbital ; i++){
    wfK.push_back( CalMomentumWF(rad[i].data(), Lvalue[i]) );
    printf("   %2d | %12.4f MeV  | %12.4f fm \n", i, energy[i] , rmsValue[i]);
  }

  for( int j = 0; j < nStep; j++){
    fprintf(paraOut, "%8.2f, ", rStart + j * dr);
    for( int i = 0; i < nOrbital ; i ++ ) fprintf(paraOut, "%15.6f, ", rad[i][j] );
    fprintf(paraOut, "%8.2f, ", j*0.01 * 197.327);
    for( int i = 0; i < nOrbital ; i ++ ) fprintf(paraOut, "%15.6f, ", wfK[i][j] );
    fprintf(paraOut, "\n");
  }

  fclose(paraOut);
}

void WoodsSaxon::SavePotential(string saveFileName){

  printf("-----------------------------------------------\n");
  printf(" save potential functions in %s \n", saveFileName.c_str());

  FILE * paraOut = fopen (saveFileName.c_str(), "w");
  fprintf(paraOut, "#  V0: %6.2f MeV,  R0: %6.2f fm,  a0: %6.2f fm\n", V0,  R0, a0);
  fprintf(paraOut, "# VSO: %6.2f MeV, RSO: %6.2f fm, aSO: %6.2f fm\n", VSO, RSO, aSO);
  fprintf(paraOut, "#  dr: %5.3f fm, nStep: %3d,  rstart: %f \n", dr, nStep, rStart);
  fprintf(paraOut, "#   L: %d, J : %.1f, LS: %5.3f \n", L, J, LS);
  fprintf(paraOut, "#  ee: %f, Z: %.1f, Rc: %f \n", ee, Z, Rc);
  fprintf(paraOut, "#  mu: %f, T: %f\n", mu, energy.empty() ? T : energy.back());
  fprintf(paraOut, "#==================================================================\n");

  fprintf(paraOut,"#%7s, ", "r[fm]");
  fprintf(paraOut,"%15s, %15s, %15s, %15s, ", "Total", "Central", "SO", "Coulomb");
  fprintf(paraOut, "\n");

  for( int j = 0; j < nStep; j++){
    double r = rStart + j * dr;
    double WSCentral = V0/(1+exp((r-R0)/a0));
    double ex = exp(-fabs((r-RSO)/aSO));
    double SO = - LS * VSO * ex / pow(1+ex, 2) / aSO / r ;
    double Vc = 0;
    if( !isNeutron ){
      Vc = ( r > Rc ) ? Z * ee / r : Z * ee * (3*Rc*Rc - r*r)/(2*Rc*Rc*Rc);
    }
    fprintf(paraOut, "%8.2f, %15.6f, %15.6f, %15.6f, %15.6f\n", r, Pot(r), WSCentral, SO, Vc);
  }

  fclose(paraOut);
}

double WoodsSaxon::SphericalBessel(double x, int L ){

  if( x == 0.0 ) return L == 0 ? 1.0 : 0.0;

  double fs = 0;
  double fc = 0;
  switch (L) {
    case 0 : fs =      1.0                                             ; fc =       0.0                                         ; break;
    case 1 : fs =      1.0                                             ; fc =      -1.0                                         ; break;
    case 2 : fs =      3. -        x*x                                 ; fc =      -3.0                                         ; break;
    case 3 : fs =     15. -     6.*x*x                                 ; fc =     -15. +        x*x                             ; break;
    case 4 : fs =    105. -    45.*x*x +       pow(x,4)                ; fc =    -105. +    10.*x*x                             ; break;
    case 5 : fs =    945. -   420.*x*x +   15.*pow(x,4)                ; fc =    -945. +   105.*x*x -      pow(x,4)             ; break;
    case 6 : fs =  10395. -  4725.*x*x +  210.*pow(x,4) -     pow(x,6) ; fc =  -10395. +  1260.*x*x -  21.*pow(x,4)             ; break;
    case 7 : fs = 135135. - 62370.*x*x + 3150.*pow(x,4) - 28.*pow(x,6) ; fc = -135135. + 17325.*x*x - 378.*pow(x,4) + pow(x,6)  ; break;
  }

  return fs * sin(x) / pow(x,L+1) + fc * cos(x) / pow(x,L);
}

double WoodsSaxon::RMSRadius(double * radialWF){
  double rms = 0;
  double norm = 0;
  for( int i = 1 ; i < nStep ; i++ ){
    double r = rStart + (i ) * dr;
    rms += pow(radialWF[i] * r * r, 2);
    norm += pow(radialWF[i] * r, 2);
  }
  return sqrt(rms / norm);
}

vector<double> WoodsSaxon::CalMomentumWF(double * radialWF, int L){
  vector<double> mont;
  for( int k = 0; k < nStep; k ++){
    double integral = 0;
    for( int j = 1; j < nStep ; j ++){
      double r = rStart + j * dr;
      integral += SphericalBessel(k*r*0.01, L) * radialWF[j] * r * r;
    }
    mont.push_back( 0.797884560803 * integral ); /// the coef is sqrt(2/pi); NOTE: no *dr, kept as in the RK4 version
  }
  return mont;
}

#endif
