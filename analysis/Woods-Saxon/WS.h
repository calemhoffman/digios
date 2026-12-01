
/****************************************************************
  Eigen-energies for Wood-Saxon potential with Spin-Orbital.
  Using Rungu-Kuttan-4 method to solve the wavefunction numerically

  When the energy is not eigen-energyies, the wavefunction is diverge. 
  So, by checking the wavefunction at far-away, the eigen-energy can be found.
  
  Made by Ryan Tang (email: goluckyryan@gmail.com) 2019-1-31
*****************************************************************/

#include <stdio.h>
#include <string>
#include <stdlib.h> ///for atoi, atof
#include <cmath>
#include <vector> 
#include "RK4.h"
#include "../Cleopatra/constant.h"

using namespace std;

class WoodsSaxon : public RKFourth{

public:
  WoodsSaxon();
  ~WoodsSaxon(){}

  ///=== output
  vector<double> energy;
  vector<int>    Lvalue;
  vector<double> Jvalue;
  vector<string> orbString;
  vector<double> UatMaxdist; 
  vector<double> errorE; 
  vector<double> UatMaxdistratio;
  vector<double> ANCvalue;  /// asymptotic norm coeff of W/(k r)  (matches boundState.py)
  vector<double> kapvalue;  /// k = sqrt(2*mu*|E|)/hbarc for each state

  //===== Normal declaration
  void SetNucleus(float A, float Z);
  void SetA(float A);
  void SetAa(float Aa) { this->Aa = Aa; }  /// projectile mass number for the tail-patch radius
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

  void SetMass(double mass);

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

  vector<double> CalWaveFunction(int ID, double scale = 1, double offsetY = 0);

  void SaveWaveFunction(string saveFileName);
  void SavePotential(string saveFileName);

private:

  float A, Z, N; /// mass number, charge, neutron number
  float Aa;      /// projectile mass number (patch radius r0(A^{1/3}+Aa^{1/3})+5a0)
  double mu; /// nucleon mass;

  /// energy in MeV, distance in fm
  double V0, R0, a0, r0;
  double VSO, RSO, aSO, rSO;
  double Rc, rc;
  int L;
  double J;
  double T;
  double LS;  /// spin-orbital  factor

  bool isNeutron;

  double SphericalBessel(double x, int L );


  //=============== The G-function, d^2u/dr^2 = G(u,r)
  virtual double G(double r, double y, double dy){
    return (2*mu/pow(hbarc,2))*(Pot(r)-T)*y + L*(L+1)*y/pow(r,2);
  }

  //============= Potential
  double Pot(double r){
    /// Wood-Saxon
    double WSCentral = V0/(1+exp((r-R0)/a0));
    /// spin-orbital 
    /// spin-orbital  (VSO is the positive SO magnitude; -LS*VSO*surf pushes
    /// j=l+1/2 deeper than j=l-1/2, the standard shell-model ordering)
    double SO = - LS * VSO * exp((r-RSO)/aSO) / pow(1+exp((r-RSO)/aSO), 2) / aSO/ r ;
    /// Coulomb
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

  //============= derivative of the Potential
  double dPot(double r){
    ///derivative of Wood-Saxon
    double dWSCentral = - V0 * exp((r-R0)/a0) / pow(1+exp((r-R0)/a0), 2) / a0;
    ///derivative of spin-orbital
    double dSO = LS * VSO * pow(1./cosh((r-RSO)/2./aSO),2) * ( aSO + r * tanh((r-RSO)/2./aSO) ) / 4 / aSO/ aSO / r / r;
    ///derivative of Coulomb
    double dVc = 0;
    if( !isNeutron ){
      if( r > Rc ){
        dVc = - Z * ee / r / r;
      }else{
        dVc = -Z * ee * r / Rc / Rc ; 
      }
    }
    return dWSCentral + dSO + dVc;
  }

  //=============== Whittaker tail + level-search helpers (Whittaker/ANC port)
  double WhittakerW(int kapWsign, double kap, double etaPhys, int L, double r);
  static void CubicRoots(double a3, double a2, double a1, double a0, vector<double>& roots);
  void TailPatch(int idx, double &Cu, double &kap, double &etaPhys, double &Wcut);

  int  glN_;      /// Gauss-Laguerre order (nodes/weights recomputed when L or eta_phys changes)
  int  glL_;
  double glEta_;  /// eta_phys the GL nodes/weights were computed for (alpha = L+eta_phys)
  double glX_[200], glW_[200];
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

  R0  = r0  * pow(A, 1./3);
  RSO = rSO * pow(A, 1./3);
  Rc  = rc  * pow(A, 1./3);

  L = 0;
  J = 1./2;

  T = -4;
  LS = 0;

  isNeutron = true;

  glN_ = 0;
  glL_ = -1;
  glEta_ = -1;

  sol.clear();

}

void WoodsSaxon::SetNucleus(float A, float Z){
  this->A = A;
  this->Z = Z;
  this->N = A-Z;
}

void WoodsSaxon::SetA(float A){
  this->A = A;
}

void WoodsSaxon::SetZ(float Z){
  this->Z = Z;
}

void WoodsSaxon::CalN(){
  this->N = this->A-this->Z;
}

void WoodsSaxon::SetWSPars(double V0, double r0, double a0, double VSO, double rSO, double aSO, double rc = 0){
  this->V0 = V0;
  this->r0 = r0;
  this->a0 = a0;
  
  this->VSO = VSO;
  this->rSO = rSO;
  this->aSO = aSO;

  this->rc = rc;

  this->R0  = r0  * pow(A, 1./3.);
  this->RSO = rSO * pow(A, 1./3.);
  this->Rc  = rc  * pow(A, 1./3.);
}

void WoodsSaxon::CalRadius(){
  this->R0  = r0  * pow(A, 1./3.);
  this->RSO = rSO * pow(A, 1./3.);
  this->Rc  = rc  * pow(A, 1./3.);
}

void WoodsSaxon::ClearVector(){
  energy.clear();
  orbString.clear();
  UatMaxdist.clear();
  errorE.clear();
  UatMaxdistratio.clear();
  sol.clear();
}

void WoodsSaxon::SetMass(double mass){
  this->mu = mass;
}
  
//================  the potential parameters are global values
int WoodsSaxon::CalWSEnergies(bool useBarrier = false, int maxL = 7, double uTorr = 500, double eTorr = 1e-6, int maxLoop = 100, double dKE = 0.2, bool debug = false){

  ///debug = 1;

  energy.clear();
  orbString.clear();
  UatMaxdist.clear();
  errorE.clear();
  UatMaxdistratio.clear();
  
  double u = 0;
  double u2 = 0;
  double uOld = 0;
  double uOld2 = 0;

  // if( 1 < A && A < 40 ) maxL = 7;
  // if( 1 < N && (N < 20 || Z < 20) ) maxL = 3;

  printf("max-L : %d, uTorr : %.0f, eTorr : %.3e, maxLoop : %d, dKE : %.2f\n", maxL, uTorr, eTorr, maxLoop, dKE);

  double KEstart = V0 + 2.; ///assume the 1st eigen state is 2 MeV above the well depth

  for( int L = 0 ; L <= maxL; L++ ){

    string orbital;
    if( L == 0 ) orbital = "s";
    if( L == 1 ) orbital = "p";
    if( L == 2 ) orbital = "d";
    if( L == 3 ) orbital = "f";
    if( L == 4 ) orbital = "g";
    if( L == 5 ) orbital = "h";
    if( L == 6 ) orbital = "i";
    if( L == 7 ) orbital = "j";
    if( L == 8 ) orbital = "k";

    for( float J = L + 0.5 ;  J >= abs(L - 0.5) ; J = J - 1. ){

      SetAngularMomentum(L, J);

      if( VSO == 0. &&  J < L + 0.5 ) continue;

      LS = (J*(J+1) - L*(L+1) - 0.5*(1.5))/2.;
      if( debug ) printf(" ----------------  L = %d , J = %3.1f | LS : %f \n", L, J, LS); 
      int nValue = 0;

      vector<double> epts, upnts;   /// rolling (E, u(rmax)) samples for the 4-pt cubic

      for( double KE = KEstart ; KE < 0 ; KE = KE + dKE ){ /// the KE is not kinetic energy, just a name

        SetEnergy(KE);
        SolveRK4(0);

        u = GetLastPoint();
        u2 = GetPoint(nStep - 30);

        epts.push_back(KE);
        upnts.push_back(u);

        ///check crossing point: need a sign change between the last two samples
        if( epts.size() >= 2 && u * upnts[upnts.size()-2] < 0 ) {

          ///--- 4-point cubic zero-crossing: fit the last 4 (E,u) samples, take the
          ///--- real root inside the bracketing interval, then polish by bisection.
          double epts4[4], upnts4[4];
          int nb = (int)epts.size();
          for( int q = 0; q < 4; q++ ){ epts4[q] = epts[nb-4+q]; upnts4[q] = upnts[nb-4+q]; }

          double e1 = epts4[2], e2 = epts4[3];   /// sign-changing bracket
          double w = upnts[nb-1], wr = 0;
          double e, de;
          int loop = 0;

          if( debug ) printf(" ====  KE-cross : E %f -> %f,  u %f -> %f\n", e1, e2, upnts4[2], upnts4[3]);

          /// Lagrange cubic through the 4 points -> coefficients of p(E) = sum_q y_q L_q(E),
          /// L_q(E) = prod_{j!=q}(E - x_j)/prod_{j!=q}(x_q - x_j).  Expand each numerator.
          double c3=0, c2=0, c1=0, c0=0;
          for( int q = 0; q < 4; q++ ){
            double ax[3]; int m=0;
            for( int j = 0; j < 4; j++ ) if( j != q ) ax[m++] = epts4[j];
            double aa=ax[0], bb=ax[1], cc=ax[2];
            double den = (epts4[q]-aa)*(epts4[q]-bb)*(epts4[q]-cc);
            double n3 =  1.0;
            double n2 = -(aa+bb+cc);
            double n1 =  aa*bb + aa*cc + bb*cc;
            double n0 = -(aa*bb*cc);
            c3 += upnts4[q]*n3/den;
            c2 += upnts4[q]*n2/den;
            c1 += upnts4[q]*n1/den;
            c0 += upnts4[q]*n0/den;
          }

          /// cubic root inside [e1,e2] (fallback: midpoint)
          vector<double> rts;
          CubicRoots(c3, c2, c1, c0, rts);
          double eCand = 0.5*(e1+e2);
          for( int q = 0; q < (int)rts.size(); q++ ){
            if( rts[q] > e1 && rts[q] < e2 ){ eCand = rts[q]; break; }
          }

          /// bisection polish (cubic start keeps it inside the bracket)
          double b1 = e1, b2 = e2;
          do{
            loop++;
            e  = 0.5*(b1+b2);
            de = abs(e-b1);
            SetEnergy(e);
            SolveRK4(0);
            w  = GetLastPoint();
            wr = w/GetMaxSolution();
            if( loop > maxLoop ) break;
            if( debug ) printf("         %3d|  %9.2E< e = %9.2E< %9.2E | de = %.2E (eTorr:%.1E) | w : %9.2E\n", loop, b1, e, b2, de, eTorr, w);
            if( upnts4[3] * w < 0 ) b1 = e;   /// u2 (at e2) sign
            else if( upnts4[2] * w < 0 ) b2 = e;
          }while( de > eTorr );

          char buffer[100];
          int nn = sprintf(buffer, "%d%s%d/2", nValue, orbital.c_str(), J > L ? 2*L+1 : 2*L-1);

          Lvalue.push_back(L);
          Jvalue.push_back(J);
          string temp = buffer;
          orbString.push_back(temp);
          if( useBarrier ) {
            double barrier = CoulombBarrier(L);
            if( debug ) printf(" J=%3.1f, L = %d,  barrier = %f \n", J, L, barrier); 
            energy.push_back(e - barrier);
          }else{
            energy.push_back(e);
          }
          UatMaxdist.push_back(w);
          errorE.push_back(de);
          UatMaxdistratio.push_back(wr); /// It seems that wRatio is useless

          if( (0 < loop && loop < maxLoop) || (abs(w) < uTorr && de < eTorr && wr < 0.01)) nValue++;

          if( debug ) printf(" %s : %12.6f (Last u = %f ), loop %d, de %f, wr %f \n", temp.c_str(),  e, w , loop, de, wr);
        }

        uOld = u;
        uOld2 = u2;

      } /// end of KE-loop
    } /// end of J-loop
  } /// end of L-loop
  
  //==================sorting energy, dubble sort
  int i, j ;
  bool swapped;
  int size = energy.size();
  for (i = 0; i < size-1; i++) { 
    swapped = false; 
    for (j = 0; j < size-i-1; j++) { 
      if (energy[j] > energy[j+1]) { 
        double temp = energy[j+1];
        energy[j+1] = energy[j];
        energy[j] = temp;

        string tempstr = orbString[j+1];
        orbString[j+1] = orbString[j];
        orbString[j] = tempstr;

        temp = UatMaxdist[j+1];
        UatMaxdist[j+1] = UatMaxdist[j];
        UatMaxdist[j] = temp;
            
        temp = errorE[j+1];
        errorE[j+1] = errorE[j];
        errorE[j] = temp;
            
        temp = UatMaxdistratio[j+1];
        UatMaxdistratio[j+1] = UatMaxdistratio[j];
        UatMaxdistratio[j] = temp;

        temp = Jvalue[j+1];
        Jvalue[j+1] = Jvalue[j];
        Jvalue[j] = temp;

        int tempInt = Lvalue[j+1];
        Lvalue[j+1] = Lvalue[j];
        Lvalue[j] = tempInt;

        swapped = true; 
      } 
    } 

    /// If no two elements were swapped by inner loop, then break 
    if (swapped == false) break; 
  } 

  ///Erase incorrect energy
  for( int i = energy.size() - 1 ; i >=0  ; i--){
    ///printf("%s, energy: %f, UatMaxdist : |%f|,  uTorr :  %f \n", orbString[i].c_str(), energy[i],  UatMaxdist[i], uTorr); 
    ///if( UatMaxdist[i] > uTorr || UatMaxdist[i] < -uTorr || errorE[i] > eTorr){
    if( abs(UatMaxdist[i]) > uTorr || errorE[i] > eTorr){

      Lvalue.erase(Lvalue.begin() + i);
      Jvalue.erase(Jvalue.begin() + i);
      orbString.erase(orbString.begin() + i);
      energy.erase(energy.begin() + i);
      UatMaxdist.erase(UatMaxdist.begin() + i);
      errorE.erase(errorE.begin() + i);
      UatMaxdistratio.erase(UatMaxdistratio.begin() + i);

    }
  }

  ///================== Whittaker tail patch + ANC (protons only)
  /// Match boundState.py: patch u(r) >= rCut with C_u * W_{-eta,L+1/2}(2 k r),
  /// re-normalize int u^2 dr = 1, and report the coefficient of W/(k r):
  ///   ANC = k * C_u / sqrt(nrm)      (k = sqrt(2 mu |E|)/hbarc)
  ANCvalue.clear();
  kapvalue.clear();
  if( Z > 0 ){
    for( int i = 0; i < (int)energy.size(); i++ ){
      double Cu = 0, kap = 0, etaPhys = 0, Wcut = 0;
      TailPatch(i, Cu, kap, etaPhys, Wcut);
      if( Cu != 0 && fabs(Wcut) > 1e-12 ){
        /// post-patch norm: int u^2 dr = 1  (trapezoid, full range)
        double nrm = 0;
        for( int j = 1; j <= nStep; j++ ){
          double r0_ = rStart + (j-1)*dr, r1_ = rStart + j*dr;
          nrm += 0.5*(sol[j-1]*sol[j-1] + sol[j]*sol[j])*(r1_-r0_);
        }
        double nrmS = sqrt(nrm);
        for( int j = 0; j < nStep+1; j++ ) sol[j] /= nrmS;
        double anc = kap * Cu / nrmS;
        ANCvalue.push_back(anc);
        kapvalue.push_back(kap);
        printf(" %s :  k = %.6f fm^-1,  eta = %.4f,  ANC(W/k r) = %.6e   (int u^2 dr = 1)\n",
               orbString[i].c_str(), kap, etaPhys, anc);
      }else if( Cu != 0 ){
        /// Whittaker tail numerically ill-conditioned (|W| <= 1e-12 at rCut,
        /// eta_phys >> 1 near threshold): the coefficient is not meaningful
        ANCvalue.push_back(-1);
        kapvalue.push_back(kap);
        printf(" %s :  k = %.6f fm^-1 (near threshold, |W|=%.1e),  ANC not computed\n",
               orbString[i].c_str(), kap, fabs(Wcut));
      }else{
        ANCvalue.push_back(0);
        kapvalue.push_back(0);
        printf(" %s :  tail patch failed (no grid point >= rCut)\n", orbString[i].c_str());
      }
    }
  }
  return 0;
}


double FreeWaveNumber(double Energy){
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

    ///using tracing method
    t1 = Pot(r) + pow( hbarc, 2) * L *(L + 1.) / pow(r,2) / 2 / mu;
    if( t1 > t2 ) t2 = t1;

    ///printf(" r : %f fm | t1 : %f | t2 : %f \n", r, t1 , t2);
    if( t1 < t2 ) {
      rMax = r;
      isFound = true;
      break;
    }
  }

  double barrier = 0;

  if( isFound ) {
    ///rMax = rMax + t1 / t2 * step; // when using 1st derivative
    barrier = Pot(rMax) + pow( hbarc, 2) * L *(L + 1.) / pow(rMax,2) / 2 / mu;
    if( barrier < 0 ) barrier = 0;
    ///printf(" max position = %f fm | %f  \n", rMax, barrier);
  }else{
    ///printf("max position not found for L = %d \n", L);
  }
  
  return  barrier;
  
}


void WoodsSaxon::PrintEnergyLevels(){
  double rMax = rStart + dr * nStep;
  char uMaxStr[100];
  int nn = sprintf(uMaxStr, "U(%.0ffm)", rMax);
  char uRatioStr[100];
  nn = sprintf(uRatioStr, "U(%.0ffm)/UMax", rMax);

  printf("================ result\n");
  printf("  | %8s,  %12s | %12s | %12s | %12s\n", "orbital", "E [MeV]", "err(E) [keV]", uMaxStr,  uRatioStr);  
  for( int i = 0; i < (int) energy.size() ; i++){
    printf("%2d| %8s,  %12.6f | %12.4E | %12.4f | %12f\n",i, orbString[i].c_str(), energy[i], errorE[i]*1000., UatMaxdist[i], UatMaxdistratio[i]);  
  }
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

  for( int i = 0 ; i < nStep ; i++){
    double r = rStart + i * dr;
    if( i%50 == 0 ) printf("%12.4f, %12.4f\n", r, sol[i]);
  
  }

}

vector<double> WoodsSaxon::CalWaveFunction(int ID, double scale, double offsetY){

  vector<double> haha;

  if( ID < 0 || ID >= orbString.size() ) return haha;

  sol.clear();
  SetEnergy(energy[ID]);
  SetAngularMomentum(Lvalue[ID], Jvalue[ID]);

  LS = (J*(J+1) - L*(L+1) - 0.5*(1.5))/2.;

  SolveRK4(false);

  double norm = 0;
  bool setZero = false;
  for( int j = 0; j < nStep; j++) {
    double r = rStart + (j ) * dr;
    if( !setZero ) {
      haha.push_back(sol[j]/r);
    }else{
      haha.push_back(0);
    }
    
    if( dr*j < 15.  ) { /// wave function for > 15 fm should zero
      norm += pow(haha[j] * r, 2);
    }else{
      if( abs(haha[j-1]) > abs(haha[j]) ) {
        norm += pow(haha[j] * r, 2);
      }else{
        setZero = true;
      }
    }
  }
  if( L == 0 ) {
    haha[0] = haha[1];
  }else{
    haha[0] = 0;
  }
  norm = sqrt(norm*dr);

  for( int j = 0; j < nStep; j++) {
    haha[j] = scale*haha[j]/norm + offsetY;
  }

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

  ///------ recaluclate the orbital.
  int nOrbital = orbString.size();
  double rad[nOrbital][nStep];

  fprintf(paraOut,"#%7s, ", "r[fm]");

  double norm[nOrbital] ;
  
  for( int i = 0; i < nOrbital; i++){

    sol.clear();
    SetEnergy(energy[i]);
    SetAngularMomentum(Lvalue[i], Jvalue[i]);
        
    LS = (J*(J+1) - L*(L+1) - 0.5*(1.5))/2.;

    SolveRK4(0);
    ///PrintWSParas();
    ///PrintWaveFunction();
    
    norm[i] = 0;
    bool setZero = false;
    for( int j = 0; j < nStep; j++) {
      double r = rStart + (j ) * dr;
      if( !setZero ) {
        rad[i][j] = sol[j]/r;
      }else{
        rad[i][j] = 0;
      }
      
      if( dr*j < 15.  ) { /// wave function for > 15 fm should zero
        norm[i] += pow(rad[i][j] * r, 2);
      }else{
        if( abs(rad[i][j-1]) > abs(rad[i][j]) ) {
          norm[i] += pow(rad[i][j] * r, 2);
        }else{
          setZero = true;
        }
      }
    }
    if( L == 0 ) {
      rad[i][0] = rad[i][1];
    }else{
      rad[i][0] = 0;
    }
    norm[i] = sqrt(norm[i]*dr);
    fprintf(paraOut, "%6s(%7.3f), ", orbString[i].c_str(), T);

  }

  fprintf(paraOut,"%8s, ", "k[MeV/c]");
  fprintf(paraOut, "\n");

  ///--------- normalize the wave function
  for( int i = 0 ; i < nOrbital ; i++){
    for( int j = 0; j < nStep; j++) {
      rad[i][j] = rad[i][j]/norm[i];
    }
  }

  ///-------- Calculate wave function in momentum space
  vector<vector<double>> wfK;
  for(  int i = 0 ; i < nOrbital ; i++){
      int L = Lvalue[i];
      vector<double> temp = CalMomentumWF(rad[i], L);
      wfK.push_back(temp);

      printf("   %2d | %12.4f MeV  | %12.4f fm \n", i, energy[i] , RMSRadius(rad[i])); 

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
  fprintf(paraOut, "#  mu: %f, T: %f\n", mu, energy.back());
  fprintf(paraOut, "#==================================================================\n");


  fprintf(paraOut,"#%7s, ", "r[fm]");
  fprintf(paraOut,"%15s, %15s, %15s, %15s, ", "Total", "Central", "SO", "Coulomb");
  fprintf(paraOut, "\n");
  
  
  for( int j = 0; j < nStep; j++){

    double r = rStart + j * dr;
    fprintf(paraOut, "%8.2f, ", r );

    double WSCentral = V0/(1+exp((r-R0)/a0));
    /// spin-orbital
    double SO = - LS * VSO * exp((r-RSO)/aSO) / pow(1+exp((r-RSO)/aSO), 2) / aSO/ r ;
    /// Coulomb
    double Vc = 0;
    if( !isNeutron ){
      if( r > Rc ){
        Vc = Z * ee / r;
      }else{
        Vc = Z * ee * (3*Rc*Rc - r*r)/(2*Rc*Rc*Rc);
      }
    }

    fprintf(paraOut, "%15.6f, %15.6f, %15.6f, %15.6f", Pot(r), WSCentral, SO, Vc);

    fprintf(paraOut, "\n");
  }
  
  
  fclose(paraOut);


}

double WoodsSaxon::SphericalBessel(double x, int L ){

  if( x == 0.0 ) {
    return L == 0 ? 1.0 : 0.0;
  }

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

  ///printf(" rms : %f , norm : %f \n", rms, norm);
  
  rms = sqrt(rms / norm);

  return rms;

}


vector<double> WoodsSaxon::CalMomentumWF(double * radialWF, int L){

  vector < double> mont;
  mont.clear();

  //TODO fast -fouirer transform??

  for( int k = 0; k < nStep; k ++){

    double integral = 0;
    
    for( int j = 1; j < nStep ; j ++){ 
      double r = rStart + j * dr;
      integral += SphericalBessel(k*r*0.01, L) * radialWF[j] * r * r;
    }

    mont.push_back( 0.797884560803 * integral); /// the coef is sqrt(2/pi)
    
  }

  return mont;
}

//==================== Whittaker W_{-eta,L+1/2}(2 k r) via U(a,b,z) integral
// U(a,b,z) = z^{-a}/Gamma(a) * int_0^inf e^{-x} x^{a-1} (1+x/z)^{b-a-1} dx  (DLMF 13.2.4.2)
// evaluated with generalized Gauss-Laguerre (alpha = a-1 = L+eta); nodes/weights
// depend only on alpha => cached per (L, eta_phys) in (glX_, glW_).
static void gaussLaguerreCache(int n, double alpha, double *x, double *w){
  double A[200*200] = {0}, V[200*200] = {0};
  for(int i=0;i<n;i++){ A[i*200+i]=2.0*i+1.0+alpha; V[i*200+i]=1.0; }
  for(int i=0;i<n-1;i++){ double off=-sqrt((i+1.0)*(i+1.0+alpha)); A[i*200+i+1]=off; A[(i+1)*200+i]=off; }
  for(int it=0; it<400; it++){
    double off=0.0;
    for(int p=0;p<n;p++) for(int q=p+1;q<n;q++) off+=A[p*200+q]*A[p*200+q];
    if (off < 1e-16) break;
    for(int p=0;p<n;p++){
      for(int q=p+1;q<n;q++){
        double apq=A[p*200+q];
        if (fabs(apq) < 1e-300) continue;
        double app=A[p*200+p], aqq=A[q*200+q];
        double theta=(aqq-app)/(2.0*apq);
        double t=(theta>=0?1.0:-1.0)/(fabs(theta)+sqrt(theta*theta+1.0));
        double c=1.0/sqrt(t*t+1.0), s=t*c;
        for(int k=0;k<n;k++){ double akp=A[k*200+p],akq=A[k*200+q]; A[k*200+p]=c*akp-s*akq; A[k*200+q]=s*akp+c*akq; }
        for(int k=0;k<n;k++){ double apk=A[p*200+k],aqk=A[q*200+k]; A[p*200+k]=c*apk-s*aqk; A[q*200+k]=s*apk+c*aqk; }
        for(int k=0;k<n;k++){ double vkp=V[k*200+p],vkq=V[k*200+q]; V[k*200+p]=c*vkp-s*vkq; V[k*200+q]=s*vkp+c*vkq; }
      }
    }
  }
  for(int i=0;i<n;i++){ x[i]=A[i*200+i]; w[i]=exp(lgamma(alpha+1.0))*V[i]*V[i]; }
}

double WoodsSaxon::WhittakerW(int kapWsign, double kap, double etaPhys, int L, double r){
  /// W_{kapW, mu}(z) = e^{-z/2} z^{mu+1/2} U(a,b,z),  a = mu-kapW+1/2, b = 1+2mu
  /// bound state: kapW = -etaPhys, mu = L+1/2  =>  a = L+1+etaPhys > 0, z = 2 k r > 0
  const int N = 200;
  double kapW = (kapWsign < 0) ? -etaPhys : etaPhys;
  double mu = L + 0.5;
  double z = 2.0*kap*r;
  double a = mu - kapW + 0.5;   /// = L+1+etaPhys
  double b = 1.0 + 2.0*mu;      /// = 2(L+1)
  if( glL_ != L || fabs(etaPhys - glEta_) > 1e-9 ){
    gaussLaguerreCache(N, a-1.0, glX_, glW_);
    glN_ = N; glL_ = L; glEta_ = etaPhys;
  }
  double mu0 = exp(lgamma(a));   /// Gamma(a)
  double sum = 0;
  for( int i = 0; i < glN_; i++ ) sum += (glW_[i]/mu0)*pow(1.0 + glX_[i]/z, b-a-1.0);
  return exp(-z/2.0)*pow(z, mu+0.5)*sum*pow(z, -a);
}

void WoodsSaxon::CubicRoots(double a3, double a2, double a1, double a0, vector<double>& roots){
  /// real roots of a3 x^3 + a2 x^2 + a1 x + a0 = 0  (Cardano, trigonometric for 3 real)
  roots.clear();
  if( fabs(a3) < 1e-300 ){
    if( fabs(a2) < 1e-300 ){
      if( fabs(a1) > 1e-300 ) roots.push_back(-a0/a1);
      return;
    }
    double D = a1*a1 - 4.0*a2*a0;
    if( D < -1e-300 ) return;
    if( D < 0 ) D = 0;
    double s = sqrt(D);
    roots.push_back((-a1+s)/(2.0*a2));
    if( s > 1e-300 ) roots.push_back((-a1-s)/(2.0*a2));
    return;
  }
  a2/=a3; a1/=a3; a0/=a3;
  double p = a1 - a2*a2/3.0;
  double q = 2.0*a2*a2*a2/27.0 - a2*a1/3.0 + a0;
  double off = -a2/3.0;
  double D = q*q/4.0 + p*p*p/27.0;
  if( D > 1e-300 ){
    double sD = sqrt(D);
    double u = cbrt(-q/2.0 + sD), v = cbrt(-q/2.0 - sD);
    roots.push_back(u + v + off);
  }else if( D < -1e-300 ){
    double m = 2.0*sqrt(-p/3.0);
    double th = acos( fmax(-1.0, fmin(1.0, 3.0*q/(p*m))) );
    for( int k = 0; k < 3; k++ ) roots.push_back(m*cos((th+2.0*3.14159265358979323846*k)/3.0) + off);
  }else{
    if( fabs(p) < 1e-300 ){ roots.push_back(off); return; }
    double u = cbrt(-q/2.0);
    roots.push_back(2.0*u + off);
    roots.push_back(-u + off);
  }
}

void WoodsSaxon::TailPatch(int idx, double &Cu, double &kap, double &etaPhys, double &Wcut){
  /// re-integrate state idx, then for r >= rCut replace u with C_u * W (matches boundState.py)
  Cu = 0; kap = 0; etaPhys = 0; Wcut = 0;
  if( idx < 0 || idx >= (int)energy.size() ) return;

  sol.clear();
  SetEnergy(energy[idx]);
  SetAngularMomentum(Lvalue[idx], Jvalue[idx]);
  LS = (J*(J+1) - L*(L+1) - 0.5*(1.5))/2.;
  SolveRK4(0);

  double E = energy[idx];
  if( E >= 0 ) return;
  kap = sqrt(2.0*mu*(-E))/hbarc;
  etaPhys = Z*ee*kap/(-2.0*E);   /// > 0 for bound state

  /// patch radius: rCut = r0 (A^{1/3} + Aa^{1/3}) + 5 a0  (matches boundState.py)
  double rCut = r0*(pow(A,1.0/3.0) + pow(Aa,1.0/3.0)) + 5.0*a0;
  rCut = min(rCut, rStart + (nStep-1)*dr);

  int rIdx = (int)ceil((rCut - rStart)/dr);
  if( rIdx < 1 ) rIdx = 1;
  if( rIdx >= nStep+1 ) return;   /// no grid point beyond rCut

  double rP = rStart + rIdx*dr;
  double Wp = WhittakerW(-1, kap, etaPhys, Lvalue[idx], rP);
  Wcut = Wp;
  if( Wp == 0 || !isfinite(Wp) ) return;

  Cu = sol[rIdx]/Wp;   /// C_u: coefficient of standard W in u(r)

  for( int j = rIdx; j < nStep+1; j++ ){
    double r = rStart + j*dr;
    sol[j] = Cu*WhittakerW(-1, kap, etaPhys, Lvalue[idx], r);
  }
}




